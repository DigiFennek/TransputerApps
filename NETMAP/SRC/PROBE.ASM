; PROBE.ASM - looks at one transputer and measures its links. It runs on T4 and T8
;
; The worm of TBLIB lies in every transputer. Its order "start" jumps to ENTRY, and when the
; probe is ready it jumps back into the worm: nothing has to be loaded again.
; The worm waits for one byte before it jumps. That is the first byte of the next packet, so
; the probe reads the other 31. The packet is the question, see below.
; The root calls CORE for itself, in the same way as the worm calls ENTRY.
;
; What has to be measured runs with high priority, there the clock counts microseconds.
MODE = 3                    ; 1: who are you, 2: send and receive, 3: receive and send,
                            ; 4: error flag on, 5: off. That is the light of this transputer,
                            ; 6: a wire from this transputer to itself
LINK = 4
LEN = 5                     ; bytes in each direction
BUF = 6                     ; room for them, on the chip
EXT = 7                     ; 8 kilobytes of memory outside of the chip
OTHER = 8                   ; 6: the link at the other end
FLAG = 1
R = 10                      ; the results: 6 words
RX = 20
OX = 21
T = 22
X = 23
SIDE1 = 32                  ; workspaces for two small processes that send
SIDE2 = 44
H = 64                      ; workspace of the part with high priority
RET = 1
OLDW = 2
CHANS = 8                   ; the worm writes the links to the parent here
OPLDDEVID = 0x17C
ENTRY:
  stl RET
  stl OLDW
  ldlp H+2
  adc 1
  ldl CHANS
  ldc 31
  in
  ldc 0
  stl H+FLAG
  ldl H+MODE
  eqc 3
  cj S1
  ldl OLDW                  ; the one that only listens has to answer first
  ldnlp 16
  ldl CHANS+1
  ldc 32
  out
S1:
  ldc HI-L1
  ldpi
L1:
  stl H-1
  ldlp H
  runp
S2:
  ldl H+FLAG
  cj S2
  ldl H+MODE
  eqc 3
  cj S3
  ldl RET                   ; behind the answer of the worm, see REPLY in WORM.ASM: 9 bytes
  adc 9
  stl RET
  j S4
S3:
  ldlp H+R
  ldl OLDW
  ldnlp 18
  ldc 24
  move
S4:
; the flag belongs to the part with low priority, so it is done here. The worm has switched
; halt on error off: the transputer goes on
  ldl H+MODE
  eqc 4
  cj S5
  seterr
S5:
  ldl H+MODE
  eqc 5
  cj S6
  testerr
S6:
  ldl RET
  ldl OLDW
  gajw
  rev
  gcall
HI:
  ldc 0
  ldc 0
CORE:
  stl RX
  stl OX
  ldl MODE
  eqc 1
  cj C2
; the type: a T414 does not know lddevid and does nothing, a T800 copies Creg to Breg, all
; others give their number and 0 is in Breg
  ldc 2
  ldc 1
  ldc 0
  lddevid
  stl R
  stl R+1
  ldc 0
  stl R+2
  ldl R+1
  eqc 2
  cj C1
; T800C and T800D: infinity REM infinity should not be a number. The T800C says infinity
  ldc 0x7F800000
  stl X
  ldlp X
  fpldnlsn
  ldlp X
  fpldnlsn
  fpremfirst
  eqc 0
  cj F2
F1:
  fpremstep
  cj F1
F2:
  ldlp X
  fpstnlsn
  fptesterr
  stl T
  ldl X
  ldc 0x7F800000
  diff
  eqc 0
  stl R+2
C1:
; the clock: a shift by n takes n + 2 cycles
  ldtimer
  stl T
  ldc 1
  ldc 20000
  shl
  stl X
  ldtimer
  ldl T
  diff
  stl R+3
; the memory: 1024 words from outside to outside
  ldl EXT
  ldl EXT
  ldnlp 1024
  ldtimer
  stl T
  ldc 4096
  move
  ldtimer
  ldl T
  diff
  stl R+4
  j DONE
C2:
  ldl MODE
  eqc 2
  cj C3
  ldtimer
  stl T
  ldl BUF
  mint
  ldl LINK
  bcnt
  bsub
  ldl LEN
  out
  ldtimer
  ldl T
  diff
  stl R
  ldtimer
  stl T
  ldl BUF
  mint
  ldl LINK
  bcnt
  bsub
  ldnlp 4
  ldl LEN
  in
  ldtimer
  ldl T
  diff
  stl R+1
  j DONE
C3:
  ldl MODE
  eqc 3
  cj C6
  ldl BUF
  mint
  ldl LINK
  bcnt
  bsub
  ldnlp 4
  ldl LEN
  in
  ldl BUF
  mint
  ldl LINK
  bcnt
  bsub
  ldl LEN
  out
  j DONE
C6:
  ldl MODE
  eqc 6
  cj DONE
  ldl BUF
  stl SIDE1+1
  mint
  ldl LINK
  bcnt
  bsub
  stl SIDE1+2
  ldl LEN
  stl SIDE1+3
  ldtimer
  stl T
  ldc SEND-Q1
  ldlp SIDE1
  startp
Q1:
  ldl BUF
  mint
  ldl OTHER
  bcnt
  bsub
  ldnlp 4
  ldl LEN
  in
  ldtimer
  ldl T
  diff
  stl R
  ldl BUF
  stl SIDE2+1
  mint
  ldl OTHER
  bcnt
  bsub
  stl SIDE2+2
  ldl LEN
  stl SIDE2+3
  ldtimer
  stl T
  ldc SEND-Q2
  ldlp SIDE2
  startp
Q2:
  ldl BUF
  mint
  ldl LINK
  bcnt
  bsub
  ldnlp 4
  ldl LEN
  in
  ldtimer
  ldl T
  diff
  stl R+1
  j DONE
SEND:
  ldl 1
  ldl 2
  ldl 3
  out
  stopp
DONE:
  ldl RX
  cj FIN
  ldl RX
  ldl OX
  gajw
  rev
  gcall
FIN:
  ldc 1
  stl FLAG
  stopp
