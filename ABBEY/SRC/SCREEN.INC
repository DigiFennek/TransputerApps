-- SCREEN.INC - screen and keyboard of the PC through iserver
-- needs PROTOCOL.INC, TBVESA.INC, TBSOUND.INC and the TBESC.INC
--
-- Taken from DOLPHIN. Mode #150 is 320 x 200 with 256 colours and the whole memory of the
-- card. The room is there three times. One is shown, the others wait: only what has moved is
-- sent to the next one, then the card shows that. Nothing flickers.

VAL screens IS 3 :
VAL dac.place IS (screens * world.y) * world.x :     -- behind them, for the colours

--{{{  jobs: what has to be sent
VAL j.pixels  IS 0 :                 -- place in the video memory, y, x, length
VAL j.bank    IS 1 :                 -- number
VAL j.start   IS 2 :                 -- x, y: the screen begins here
VAL j.key     IS 3 :                 -- ask for the keyboard
VAL j.flush   IS 4 :                 -- empty the keyboard buffer
VAL j.dac     IS 5 :                 -- place, first byte in dac.bytes, length
VAL j.colours IS 6 :                 -- first colour, how many, place
VAL j.sound   IS 7 :                 -- the next register of the sound card, part 0 or 1
VAL j.shift   IS 8 :                 -- ask the BIOS for Shift and Ctrl
VAL j.mouse   IS 9 :                 -- ask for the mouse, only in the menu
VAL kinds.of.jobs IS 10 :
VAL max.jobs  IS 900 :
[max.jobs][5]INT jobs :
INT n.jobs :
BOOL packing :
INT bank :                           -- of the video memory, -1: not known
[768]BYTE dac.bytes :
--}}}
--{{{  keyboard
[128]BOOL down, hit :                -- hit: pressed since the last tick
INT last.code :
BOOL shifted :                       -- Shift or Ctrl is down. The BIOS knows it for sure, at the
                                     -- port the release can be missed if two keys move at once
BOOL running, switch.sound, show.speed :
BOOL menu :
BOOL mouse :                         -- there is one
INT menu.key :                       -- the key that was pressed in the menu, -1: none
--}}}

--{{{  PROC job
PROC job (VAL INT kind, a, b, c, d)
  IF
    n.jobs < max.jobs
      SEQ
        jobs[n.jobs][0] := kind
        jobs[n.jobs][1] := a
        jobs[n.jobs][2] := b
        jobs[n.jobs][3] := c
        jobs[n.jobs][4] := d
        n.jobs := n.jobs + 1
    TRUE
      SKIP
:
--}}}
--{{{  PROC need.bank
PROC need.bank (VAL INT place)
  VAL new IS place >> 16 :
  IF
    new = bank
      SKIP
    TRUE
      SEQ
        bank := new
        job (j.bank, new, 0, 0, 0)
:
--}}}
--{{{  parts of lines, sorted by banks: to change the bank costs as much as many pixels
VAL banks IS 32 :
[max.jobs][4]INT parts :             -- place in the bank, y, x, length
[max.jobs]INT next.part :
[banks]INT first.part :              -- of each bank, -1: none
INT n.parts :
--}}}
--{{{  PROC add.part
PROC add.part (VAL INT number, at, y, x, length)
  IF
    n.parts < max.jobs
      SEQ
        [4]INT part IS parts[n.parts] :
        SEQ
          part[0] := at
          part[1] := y
          part[2] := x
          part[3] := length
        next.part[n.parts] := first.part[number]
        first.part[number] := n.parts
        n.parts := n.parts + 1
    TRUE
      SKIP
:
--}}}
--{{{  PROC send.pixels
PROC send.pixels (VAL INT screen, x, y, length)
  -- a part of one line, at most 1000 pixels. flush.pixels makes jobs of it
  VAL place IS (((screen * world.y) + y) * world.x) + x :
  VAL at IS place /\ #FFFF :
  VAL room IS #10000 - at :
  IF
    (length <= room) AND (n.parts < max.jobs)
      --{{{  add.part, but without a call: a hundred times for each picture
      INT n :
      SEQ
        n := n.parts
        n.parts := n + 1
        next.part[n] := first.part[place >> 16]
        first.part[place >> 16] := n
        [4]INT part IS parts[n] :
        SEQ
          part[0] := at
          part[1] := y
          part[2] := x
          part[3] := length
      --}}}
    length <= room
      SKIP
    TRUE
      SEQ
        add.part (place >> 16, at, y, x, room)
        add.part ((place >> 16) + 1, 0, y, x + room, length - room)
:
--}}}
--{{{  PROC flush.pixels
PROC flush.pixels ()
  SEQ
    SEQ b = 0 FOR banks
      INT p :
      SEQ
        p := first.part[b]
        IF
          p >= 0
            SEQ
              need.bank (b << 16)
              first.part[b] := -1
              WHILE p >= 0
                SEQ
                  IF
                    n.jobs < max.jobs
                      SEQ
                        jobs[n.jobs][0] := j.pixels
                        [jobs[n.jobs] FROM 1 FOR 4] := parts[p]
                        n.jobs := n.jobs + 1
                    TRUE
                      SKIP
                  p := next.part[p]
          TRUE
            SKIP
    n.parts := 0
:
--}}}
--{{{  PROC send.colours
PROC send.colours (VAL INT first, number)
  -- the colours are in dac.bytes from 3 * first
  VAL place IS dac.place + (3 * first) :
  SEQ
    IF
      packing                                -- PROC pack looks after the banks
        SKIP
      TRUE
        need.bank (place)
    job (j.dac, place /\ #FFFF, 3 * first, 3 * number, 0)
    job (j.colours, first, number, place /\ #FFFF, 0)
:
--}}}
--{{{  PROC key.event
PROC key.event (VAL INT code)
  -- code from the keyboard port: below #80 a key was pressed, above it was released
  VAL key IS code /\ #7F :
  IF
    code = last.code
      SKIP
    TRUE
      SEQ
        last.code := code
        down[key] := code < #80
        IF
          code >= #80
            SKIP
          TRUE
            BOOL fifth :
            SEQ
              hit[key] := TRUE
              -- not tb.escape: PROC sender uses fs and ts at the same time. So the game
              -- stops, sender too, and ROOT.OCC ends the program
              tb.escape.count (key, fifth)
              IF
                fifth
                  running := FALSE
                TRUE
                  SKIP
              IF
                menu
                  menu.key := key
                TRUE
                  CASE key
                    #01                      -- ESC
                      SEQ
                        menu := TRUE
                        menu.key := -1
                    #14                      -- T
                      show.speed := NOT show.speed
                    #32                      -- M
                      switch.sound := TRUE
                    -- the release of the opposite key may have been missed
                    #4B
                      down[#4D] := FALSE
                    #4D
                      down[#4B] := FALSE
                    #48
                      down[#50] := FALSE
                    #50
                      down[#48] := FALSE
                    #20                      -- D: show how it goes. So W, A, S, D do not run
                      ask.demo := NOT demo
                    #13, #26, #31, #30, #10  -- R L N B Q: as in the menu, see the main loop
                      menu.key := key
                    ELSE
                      SKIP
:
--}}}
--{{{  the fast way
-- iserver needs a packet for each part of a line, more than a hundred for each picture.
-- To send them one after the other keeps the root busy. In the game all packets of a
-- picture are put together in one row of bytes, as they go over the link: two bytes for
-- the length, then the packet. PROC sender gives it to the link with one single output
-- while the next picture is calculated, and gets all the replies with one single input.
-- How long the replies are is measured by PROC show before.
VAL max.frame   IS 18000 :
VAL max.answers IS 5000 :
PROTOCOL BYTES IS INT; INT::[]BYTE : -- number, bytes
[kinds.of.jobs]INT reply.size :
[max.frame]BYTE frame.bytes :
INT frame.size, answer.size :
[16]INT key.at :                     -- places of the keyboard replies
INT shift.at :                       -- place of the answer about Shift and Ctrl
INT mouse.at :                       -- about the mouse, -1: not asked
INT n.keys :
--{{{  PROC sender
PROC sender (CHAN OF SP fs, ts, CHAN OF BYTES pictures, answers)
  CHAN OF ANY to.server RETYPES ts :
  CHAN OF ANY from.server RETYPES fs :
  [max.frame]BYTE bytes :
  [max.answers]BYTE answer :
  INT expected, n :
  BOOL going :
  SEQ
    going := TRUE
    WHILE going
      SEQ
        pictures ? expected; n::bytes
        IF
          n = 0
            going := FALSE
          TRUE
            SEQ
              PAR
                to.server ! [bytes FROM 0 FOR n]
                from.server ? [answer FROM 0 FOR expected]
              answers ! 0; expected::answer
:
--}}}
--{{{  PROC pack
PROC pack (VAL [world.y][world.x]BYTE world)
  -- first the parts of lines of send.pixels, then all jobs and some sound become bytes
  [46]BYTE zero :
  --{{{  PROC video
  PROC video (VAL INT number, ax, bx, cx, dx, es)
    -- an interrupt
    VAL size IS 4 + dos.interrupt.regs.size :
    --{{{  PROC set
    PROC set (VAL INT place, value)
      SEQ
        frame.bytes[(frame.size + 6) + place] := BYTE (value /\ #FF)
        frame.bytes[(frame.size + 7) + place] := BYTE ((value >> 8) /\ #FF)
    :
    --}}}
    SEQ
      [frame.bytes FROM frame.size FOR size + 2] := [zero FROM 0 FOR size + 2]
      frame.bytes[frame.size] := BYTE size
      frame.bytes[frame.size + 2] := 50(BYTE)
      frame.bytes[frame.size + 3] := 2(BYTE)
      frame.bytes[frame.size + 4] := BYTE number
      set (dos.interrupt.regs.ax, ax)
      set (dos.interrupt.regs.bx, bx)
      set (dos.interrupt.regs.cx, cx)
      set (dos.interrupt.regs.dx, dx)
      set (dos.interrupt.regs.es, es)
      frame.size := frame.size + (size + 2)
  :
  --}}}
  --{{{  PROC set.bank
  PROC set.bank (VAL INT number)
    IF
      number = bank
        SKIP
      TRUE
        SEQ
          bank := number
          video (#10, #4F05, 0, 0, number, 0)
          answer.size := answer.size + reply.size[j.bank]
  :
  --}}}
  --{{{  PROC block
  PROC block (VAL INT place, VAL []BYTE bytes)
    VAL n IS SIZE bytes :
    VAL even IS (n + 1) /\ (~ 1) :
    -- length of the packet, sp.msdos, send.block, address A000:place, length of the bytes
    VAL head IS [(8 + even) \/ (50 << 16), place \/ (#A000 << 16), n] :
    VAL [12]BYTE h RETYPES head :
    SEQ
      [frame.bytes FROM frame.size FOR 10] := [h FROM 0 FOR 10]
      [frame.bytes FROM frame.size + 10 FOR n] := bytes
      frame.size := frame.size + (10 + even)
  :
  --}}}
  --{{{  PROC small
  PROC small (VAL INT command, port, value)
    VAL head IS [6 \/ ((50 \/ (command << 8)) << 16), port \/ (value << 16)] :
    VAL [8]BYTE h RETYPES head :
    SEQ
      [frame.bytes FROM frame.size FOR 8] := h
      frame.size := frame.size + 8
  :
  --}}}
  SEQ
    SEQ i = 0 FOR SIZE zero
      zero[i] := 0(BYTE)
    frame.size := 0
    answer.size := 0
    n.keys := 0
    mouse.at := -1
    --{{{  parts of lines
    SEQ b = 0 FOR banks
      INT p :
      SEQ
        p := first.part[b]
        IF
          p < 0
            SKIP
          TRUE
            SEQ
              first.part[b] := -1
              set.bank (b)
              WHILE p >= 0
                SEQ
                  IF
                    frame.size < (max.frame - 3000)
                      VAL [4]INT part IS parts[p] :
                      SEQ
                        block (part[0], [world[part[1]] FROM part[2] FOR part[3]])
                        answer.size := answer.size + reply.size[j.pixels]
                    TRUE
                      SKIP                   -- never seen, but then some pixels are missing
                  p := next.part[p]
    n.parts := 0
    --}}}
    SEQ i = 0 FOR n.jobs
      VAL kind IS jobs[i][0] :
      VAL a IS jobs[i][1] :
      VAL b IS jobs[i][2] :
      VAL c IS jobs[i][3] :
      SEQ
        CASE kind
          j.start
            video (#10, #4F07, 0, a, b, 0)
          j.key
            SEQ
              small (5, #60, 0)
              key.at[n.keys] := answer.size + 3
              n.keys := n.keys + 1
          j.shift
            SEQ
              shift.at := answer.size + (4 + dos.interrupt.regs.ax)
              video (#16, #0200, 0, 0, 0, 0)
          j.mouse
            SEQ
              mouse.at := answer.size + 4
              video (#33, #0003, 0, 0, 0, 0)
          j.flush
            video (#21, #0C00, 0, 0, 0, 0)
          j.dac
            SEQ
              set.bank (dac.place >> 16)
              block (a, [dac.bytes FROM b FOR c])
          j.colours
            video (#10, #1012, a, b, c, #A000)
        answer.size := answer.size + reply.size[kind]
    n.jobs := 0
    --{{{  sound
    VAL most.sound IS 10 :                   -- registers with each picture
    INT n :
    SEQ
      n := 0
      WHILE (n < most.sound) AND (tb.waiting > 0)
        [1024]BYTE packet :
        SEQ
          SEQ part = 0 FOR 2
            SEQ
              tb.sound.packet (part, packet)
              small (INT packet[1], (INT packet[2]) \/ ((INT packet[3]) << 8), INT packet[4])
              answer.size := answer.size + reply.size[j.sound]
          n := n + 1
    --}}}
:
--}}}
--}}}
--{{{  PROC show
PROC show (VAL [world.y][world.x]BYTE world)
  -- Sends all jobs. The library waits for the reply of iserver after every packet. Here
  -- the packets are built by hand and sent without waiting, the replies are collected at
  -- the same time. The sound travels with it.
  -- Packets: see MSDOSC.C in the source of iserver, at least 6 bytes, even length
  VAL sp.msdos       IS 50(BYTE) :
  VAL send.block     IS 0(BYTE) :
  VAL call.interrupt IS 2(BYTE) :
  VAL port.read      IS 5(BYTE) :
  VAL none           IS 0(BYTE) :
  VAL most.sound     IS 10 :                 -- registers with each picture
  INT n.sound :
  SEQ
    n.sound := tb.waiting
    IF
      n.sound > most.sound
        n.sound := most.sound
      TRUE
        SKIP
    PAR
      --{{{  send
      [1024]BYTE packet :
      [4 + dos.interrupt.regs.size]BYTE regs, no.regs :
      --{{{  PROC video
      PROC video (VAL INT ax, bx, cx, dx, es)
        -- interrupt #10
        --{{{  PROC set
        PROC set (VAL INT place, value)
          SEQ
            regs[4 + place] := BYTE (value /\ #FF)
            regs[5 + place] := BYTE ((value >> 8) /\ #FF)
        :
        --}}}
        SEQ
          regs := no.regs
          regs[0] := sp.msdos
          regs[1] := call.interrupt
          regs[2] := #10(BYTE)
          set (dos.interrupt.regs.ax, ax)
          set (dos.interrupt.regs.bx, bx)
          set (dos.interrupt.regs.cx, cx)
          set (dos.interrupt.regs.dx, dx)
          set (dos.interrupt.regs.es, es)
          ts ! INT16 (SIZE regs)::regs
      :
      --}}}
      --{{{  PROC block
      PROC block (VAL INT place, VAL []BYTE bytes)
        VAL n IS SIZE bytes :
        SEQ
          -- sp.msdos, send.block, the address A000:place, the length
          [2]INT head RETYPES [packet FROM 0 FOR 8] :
          SEQ
            head[0] := (place << 16) \/ ((INT sp.msdos) \/ ((INT send.block) << 8))
            head[1] := (n << 16) \/ #A000
          [packet FROM 8 FOR n] := bytes
          ts ! INT16 (8 + ((n + 1) /\ (~ 1)))::packet
      :
      --}}}
      SEQ
        SEQ i = 0 FOR SIZE no.regs
          no.regs[i] := none
        SEQ i = 0 FOR n.jobs
          VAL a IS jobs[i][1] :
          VAL b IS jobs[i][2] :
          VAL c IS jobs[i][3] :
          VAL d IS jobs[i][4] :
          CASE jobs[i][0]
            j.pixels
              block (a, [world[b] FROM c FOR d])
            j.bank
              video (#4F05, 0, 0, a, 0)
            j.start
              video (#4F07, 0, a, b, 0)
            j.key
              VAL keyboard IS [sp.msdos, port.read, #60(BYTE), #00(BYTE), none, none] :
              ts ! 6(INT16)::keyboard
            j.shift
              --{{{  interrupt #16, ax = #0200
              SEQ
                regs := no.regs
                regs[0] := sp.msdos
                regs[1] := call.interrupt
                regs[2] := #16(BYTE)
                regs[5] := #02(BYTE)
                ts ! INT16 (SIZE regs)::regs
              --}}}
            j.flush
              --{{{  interrupt #21, ax = #0C00
              SEQ
                SEQ k = 0 FOR SIZE regs
                  regs[k] := none
                regs[0] := sp.msdos
                regs[1] := call.interrupt
                regs[2] := #21(BYTE)
                regs[5] := #0C(BYTE)
                ts ! INT16 (SIZE regs)::regs
              --}}}
            j.dac
              block (a, [dac.bytes FROM b FOR c])
            j.colours
              video (#1012, a, b, c, #A000)
            j.sound                          -- only to measure the reply: selects register 0
              VAL select IS [sp.msdos, dos.port.write.tag, #88(BYTE), #03(BYTE), none, none] :
              ts ! 6(INT16)::select
        SEQ i = 0 FOR n.sound
          SEQ part = 0 FOR 2
            SEQ
              tb.sound.packet (part, packet)
              ts ! 6(INT16)::packet
      --}}}
      --{{{  collect the replies
      [512]BYTE reply :
      INT16 length :
      SEQ
        SEQ i = 0 FOR n.jobs
          SEQ
            fs ? length::reply
            reply.size[jobs[i][0]] := (INT length) + 2
            IF
              jobs[i][0] = j.key
                key.event (INT reply[1])
              TRUE
                SKIP
        SEQ i = 0 FOR 2 * n.sound
          fs ? length::reply
      --}}}
    n.jobs := 0
:
--}}}
--{{{  PROC open.screen
PROC open.screen (BOOL ok)
  SEQ
    n.jobs := 0
    packing := FALSE
    n.parts := 0
    SEQ b = 0 FOR banks
      first.part[b] := -1
    bank := -1
    tb.exit.text (tb.exit.screen)            -- tb.clean brings the text back
    tb.vesa (#4F02, #150, 0, 0, 0, 0, ok)
    IF
      ok
        [dos.interrupt.regs.size]BYTE regs :
        SEQ
          tb.vesa (#4F06, 0, world.x, 0, 0, 0, ok)     -- so long is a line in the memory
          tb.mouse.find (world.x, world.y, mouse)
          IF
            mouse
              SEQ                            -- finer: some modes only count in steps of 8
                tb.mouse.call (#07, 0, (world.x * tb.mouse.fine) - 1, regs)
                tb.mouse.call (#08, 0, (world.y * tb.mouse.fine) - 1, regs)
                tb.mouse.call (#04, (world.x / 2) * tb.mouse.fine, (world.y / 2) * tb.mouse.fine, regs)
            TRUE
              SKIP
      TRUE
        SKIP
:
--}}}
