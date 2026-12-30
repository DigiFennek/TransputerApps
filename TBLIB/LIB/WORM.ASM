; the first part is booted with one length byte, it loads the second part behind itself
MAGIC = 0x54420000
VALUE = 0x00112233          ; what a fresh transputer has to give back
TICKS = 800                 ; of 64 us
LINKIN = 1
LEN = 2
PARENT = 3
ID = 4
EXPECT = 5
WHICH = 6
TMP = 7
DEAD = 8
CHILDREN = 24
MEM = 9
PB = 10
ROUTE = 16
CMD = 17
ARG0 = 18
ARG1 = 19
ARG2 = 20
ARG3 = 21
SIDE = 40
PRIMARY:
  ajw 250
  stl TMP
  stl TMP
  stl LINKIN
  mint
  stlf
  mint
  sthf
  clrhalterr
  testerr
  ldc 0
  stl TMP
P1:                         ; links, event and timer queues: words 0 to 10
  mint
  ldl TMP
  mint
  wsub
  stnl 0
  ldl TMP
  adc 1
  stl TMP
  ldl TMP
  eqc 11
  cj P1
  mint
  sttimer
  ldlp LEN
  ldl LINKIN
  ldc 4
  in
  ldc PEND-P2
  ldpi
P2:
  ldl LINKIN
  ldl LEN
  in
PEND:
SECOND:
  ldl LINKIN                ; number of the link to the parent
  mint
  xor
  ldc 2
  shr
  adc -4
  stl PARENT
  ldc 0
  stl ID
  ldc 0
  stl CHILDREN
; how much memory? double the size until an address appears twice
  ldc 4096
  stl MEM
M1:
  ldc 0x5A5A1234
  mint
  ldnlp 1024
  stnl 0
  ldc 0x25C3789A
  ldl MEM
  mint
  bsub
  ldnlp 1024
  stnl 0
  mint
  ldnlp 1024
  ldnl 0
  ldc 0x5A5A1234
  diff
  eqc 0
  cj MDONE
  ldl MEM
  mint
  bsub
  ldnlp 1024
  ldnl 0
  ldc 0x25C3789A
  diff
  eqc 0
  cj MDONE
  ldl MEM
  ldc 1
  shl
  stl MEM
  ldl MEM
  eqc 0x4000000
  cj M1
MDONE:
MAIN:
  ldl PARENT
  stl EXPECT
  call RECV
  ldl ROUTE
  eqc 1
  cj RELAY
  ldl CMD
  eqc 1
  cj N1
; 1: tell the number, asks for memory and type
  ldl ARG0
  stl ID
  ldl MEM
  stl ARG0
  ldc 0
  ldpi
T1:
  stl ARG1
  ldl PARENT
  stl ARG2
  j REPLY
N1:
  ldl CMD
  eqc 2
  cj N2
; 2: who is at link ARG0? ARG1: 0 nobody, 1 known, 2 fresh
  ldl ARG0
  mint
  wsub
  stl SIDE+1
  ldc PSEND-L1
  ldlp SIDE
  startp
L1:
  ldtimer
  ldc TICKS
  sum
  stl DEAD
  talt
  mint
  ldnlp 4
  ldc 1
  enbc
  mint
  ldnlp 5
  ldc 1
  enbc
  mint
  ldnlp 6
  ldc 1
  enbc
  mint
  ldnlp 7
  ldc 1
  enbc
  ldl DEAD
  ldc 1
  enbt
  taltwt
  mint
  ldnlp 4
  ldc 1
  ldc G0-GE
  disc
  mint
  ldnlp 5
  ldc 1
  ldc G1-GE
  disc
  mint
  ldnlp 6
  ldc 1
  ldc G2-GE
  disc
  mint
  ldnlp 7
  ldc 1
  ldc G3-GE
  disc
  ldl DEAD
  ldc 1
  ldc GT-GE
  dist
  altend
GE:
G0:
  ldc 0
  j GX
G1:
  ldc 1
  j GX
G2:
  ldc 2
  j GX
G3:
  ldc 3
GX:
  stl WHICH
  ldl WHICH
  ldl ARG0
  diff
  cj GANSWER
; our own question comes back on another link: they are connected with each other
  ldlp PB
  ldl WHICH
  mint
  wsub
  ldnlp 4
  ldc 14
  in
  ldl ID
  ldc 8
  shl
  ldl WHICH
  or
  ldc MAGIC
  or
  stl ARG2
  ldc 1
  stl ARG1
  j REPLY
GANSWER:
  ldlp ARG2
  ldl WHICH
  mint
  wsub
  ldnlp 4
  ldc 4
  in
  ldc 2
  stl ARG1
  ldl ARG2
  ldc VALUE
  diff
  cj REPLY
  ldc 1
  stl ARG1
  j REPLY
GT:                         ; nobody took it: give up
  ldl SIDE+1
  resetch
  stl TMP
  ldc 0
  stl ARG1
  j REPLY
N2:
  ldl CMD
  eqc 3
  cj N3
; 3: ARG1 bytes for link ARG0
  ldlp ARG2
  ldl ARG0
  mint
  wsub
  ldl ARG1
  out
  j REPLY
N3:
  ldl CMD
  eqc 4
  cj N4
; 4: ARG1 bytes for address ARG0, here and in all transputers of the tree behind. They
; follow after the packet, nobody answers
  ldlp ROUTE
  stl PB
  ldc 32
  stl PB+1
  call SPREAD
  ldl ARG0
  ldl PARENT
  mint
  wsub
  ldnlp 4
  ldl ARG1
  in
  ldl ARG0
  stl PB
  ldl ARG1
  stl PB+1
  call SPREAD
  j MAIN
N4:
  ldl CMD
  eqc 5
  cj N5
; 5: bit n of ARG0: there is a child at link n
  ldl ARG0
  stl CHILDREN
  j REPLY
N5:
  ldl CMD
  eqc 6
  cj N6
; 6: sum of ARG1 words from address ARG0
  ldc 0
  stl TMP
C1:
  ldl ARG0
  ldnl 0
  ldl TMP
  sum
  stl TMP
  ldl ARG0
  ldnlp 1
  stl ARG0
  ldl ARG1
  adc -1
  stl ARG1
  ldl ARG1
  eqc 0
  cj C1
  ldl TMP
  stl ARG0
  j REPLY
N6:
; 7: leave the worm. ARG0: workspace, ARG1: code, ARG2: address of the parameters,
; ARG3: link to the parent of the program.
; First answer, then wait for the byte that starts all of them
; Nobody knows the error flag of the FPU after power on, and no reset clears it. The first
; fpchkerr of the program would carry it to the error flag. Only a T8 gets here
  fptesterr
  ldl ARG3
  mint
  wsub
  ldnlp 4
  ldl ARG2
  stnl 0
  ldl ARG3
  mint
  wsub
  ldl ARG2
  stnl 1
  ldl ID
  ldl ARG2
  stnl 4
  ldlp ROUTE
  ldl PARENT
  mint
  wsub
  ldc 32
  out
  ldlp PB+2
  ldl PARENT
  mint
  wsub
  ldnlp 4
  ldc 1
  in
  ldlp PB+2
  stl PB
  ldc 1
  stl PB+1
  call SPREAD
  ldl ARG1
  ldl ARG0
  gajw
  rev
  gcall
REPLY:
  ldlp ROUTE
  ldl PARENT
  mint
  wsub
  ldc 32
  out
  j MAIN
RELAY:                      ; for a transputer behind one of our links
  ldl ROUTE
  ldc 3
  and
  stl EXPECT
  ldl ROUTE
  ldc 2
  shr
  stl ROUTE
  ldlp ROUTE
  ldl EXPECT
  mint
  wsub
  ldc 32
  out
  call RECV
  j REPLY
; sends PB+1 bytes from address PB to all children
SPREAD:
  .frame 4
  ldc 0
  stl WHICH
S1:
  ldl CHILDREN
  ldl WHICH
  shr
  ldc 1
  and
  cj S2
  ldl PB
  ldl WHICH
  mint
  wsub
  ldl PB+1
  out
S2:
  ldl WHICH
  adc 1
  stl WHICH
  ldl WHICH
  eqc 4
  cj S1
  ret
  .frame 0
; second process: a poke and a peek
PSEND:
  ldc PDATA-L2
  ldpi
L2:
  ldl 1
  ldc 14
  out
  stopp
PDATA:
  .byte 0
  .word 0x80000400
  .word VALUE
  .byte 1
  .word 0x80000400
; wait for 32 bytes from link EXPECT and answer the questions of others
RECV:
  ajw -1                    ; altwt needs word 0, there is the return address
  .frame 5
R0:
  alt
  mint
  ldnlp 4
  ldc 1
  enbc
  mint
  ldnlp 5
  ldc 1
  enbc
  mint
  ldnlp 6
  ldc 1
  enbc
  mint
  ldnlp 7
  ldc 1
  enbc
  altwt
  mint
  ldnlp 4
  ldc 1
  ldc F0-FE
  disc
  mint
  ldnlp 5
  ldc 1
  ldc F1-FE
  disc
  mint
  ldnlp 6
  ldc 1
  ldc F2-FE
  disc
  mint
  ldnlp 7
  ldc 1
  ldc F3-FE
  disc
  altend
FE:
F0:
  ldc 0
  j FX
F1:
  ldc 1
  j FX
F2:
  ldc 2
  j FX
F3:
  ldc 3
FX:
  stl WHICH
  ldl WHICH
  ldl EXPECT
  diff
  cj MATCH
  ldlp PB
  ldl WHICH
  mint
  wsub
  ldnlp 4
  ldc 14
  in
  ldl ID
  ldc 8
  shl
  ldl WHICH
  or
  ldc MAGIC
  or
  stl TMP
  ldlp TMP
  ldl WHICH
  mint
  wsub
  ldc 4
  out
  j R0
MATCH:
  ldlp ROUTE
  ldl WHICH
  mint
  wsub
  ldnlp 4
  ldc 32
  in
  ajw 1
  ret
