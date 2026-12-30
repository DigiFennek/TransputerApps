-- ISERVER.INC - VGA with 256 colours and keyboard of the PC through iserver
-- needs PROTOCOL.INC, hostio, msdos, TBSOUND.INC, TBESC.INC, MUSIC.INC and the variables of GAME.INC

--{{{  PROC interrupt
PROC interrupt (VAL INT16 number, VAL INT ax, bx, cx, dx)
  [dos.interrupt.regs.size]BYTE regs.in, regs.out :
  BYTE carry, result :
  SEQ
    SEQ i = 0 FOR dos.interrupt.regs.size
      regs.in[i] := 0(BYTE)
    regs.in[0]  := BYTE (ax /\ #FF)
    regs.in[1]  := BYTE (ax >> 8)
    regs.in[4]  := BYTE (bx /\ #FF)
    regs.in[5]  := BYTE (bx >> 8)
    regs.in[8]  := BYTE (cx /\ #FF)
    regs.in[9]  := BYTE (cx >> 8)
    regs.in[12] := BYTE (dx /\ #FF)
    regs.in[13] := BYTE (dx >> 8)
    dos.call.interrupt (fs, ts, number, regs.in, carry, regs.out, result)
:
--}}}
--{{{  PROC key.event
PROC key.event (VAL INT code)
  -- code from the keyboard port: below #80 a key was pressed, above it was released.
  -- A short tap can be over before we look: then only the release is seen
  VAL key IS code /\ #7F :
  BOOL pressed :
  SEQ
    pressed := FALSE
    IF
      code = last.code
        SKIP
      code < #80
        SEQ
          pressed := TRUE
          down[key] := TRUE
      TRUE
        SEQ
          pressed := NOT down[key]
          down[key] := FALSE
    last.code := code
    IF
      pressed
        SEQ
          last.pressed := key
          tb.escape (key)                    -- five times: the end
      TRUE
        SKIP
    IF
      pressed
        CASE key
          #4D, #20               -- right, D
            wish := 0
          #50, #1F               -- down, S
            wish := 1
          #4B, #1E               -- left, A
            wish := 2
          #48, #11               -- up, W
            wish := 3
          #14                    -- T
            show.speed := NOT show.speed
          #32                    -- M
            switch.sound := TRUE
          #01                    -- ESC
            want.menu := TRUE
          ELSE
            SKIP
      TRUE
        SKIP
:
--}}}
--{{{  PROC show
PROC show ()
  -- Sends all changed areas to the PC and asks for the keyboard. The library waits for
  -- the reply of iserver after every packet. Here the packets are built by hand and sent
  -- without waiting, the replies are collected at the same time.
  -- The sound travels with it.
  -- Packets: see MSDOSC.C in the source of iserver, at least 6 bytes, even length
  VAL sp.msdos       IS 50(BYTE) :
  VAL send.block     IS 0(BYTE) :
  VAL call.interrupt IS 2(BYTE) :
  VAL port.read      IS 5(BYTE) :
  VAL none           IS 0(BYTE) :
  VAL most.sound     IS 10 :                 -- registers with each picture
  INT n.sound, code :
  SEQ
    --{{{  what does the sound need?
    IF
      switch.sound
        sound.on.off ()
      sound
        music.tick ()
      TRUE
        SKIP
    n.sound := tb.waiting
    IF
      n.sound > most.sound
        n.sound := most.sound
      TRUE
        SKIP
    --}}}
    PAR
      --{{{  send
      [8 + x.size]BYTE packet :
      SEQ
        packet[0] := sp.msdos
        packet[1] := send.block
        packet[4] := #00(BYTE)               -- address A000:offset
        packet[5] := #A0(BYTE)
        SEQ i = 0 FOR n.areas
          VAL x    IS areas[i][0] :
          VAL y    IS areas[i][1] :
          VAL wide IS areas[i][2] :
          VAL high IS areas[i][3] :
          SEQ
            packet[6] := BYTE (wide /\ #FF)
            packet[7] := BYTE (wide >> 8)
            SEQ j = y FOR high
              VAL at IS (j * x.size) + x :
              SEQ
                packet[2] := BYTE (at /\ #FF)
                packet[3] := BYTE (at >> 8)
                [packet FROM 8 FOR wide] := [picture FROM at FOR wide]
                ts ! INT16 (8 + ((wide + 1) /\ (~ 1)))::packet
        SEQ i = 0 FOR n.sound
          SEQ part = 0 FOR 2
            SEQ
              tb.sound.packet (part, packet)
              ts ! 6(INT16)::packet
        VAL keyboard IS [sp.msdos, port.read, #60(BYTE), #00(BYTE), none, none] :
        ts ! 6(INT16)::keyboard
        --{{{  empty the keyboard buffer: interrupt #21, ax = #0C00
        [4 + dos.interrupt.regs.size]BYTE dos :
        SEQ
          SEQ i = 0 FOR SIZE dos
            dos[i] := none
          dos[0] := sp.msdos
          dos[1] := call.interrupt
          dos[2] := #21(BYTE)
          dos[5] := #0C(BYTE)
          ts ! INT16 (SIZE dos)::dos
        --}}}
      --}}}
      --{{{  collect the replies
      [512]BYTE reply :
      INT16 length :
      SEQ
        SEQ i = 0 FOR n.areas
          SEQ j = 0 FOR areas[i][3]
            fs ? length::reply
        SEQ i = 0 FOR 2 * n.sound
          fs ? length::reply
        fs ? length::reply
        code := INT reply[1]
        fs ? length::reply
      --}}}
    key.event (code)                         -- after all replies: ESC may end the program
    n.areas := 0
:
--}}}
