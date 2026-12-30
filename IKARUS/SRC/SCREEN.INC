-- SCREEN.INC - packets for iserver: picture, colours, sound, keyboard and mouse
-- needs PROTOCOL.INC, MATHS.INC, WORLD.INC, TBSOUND.INC and TBMOUSE.INC
--
-- All packets of a picture are put together as they go over the link, two bytes for the
-- length, then the packet. PROC sender gives them to the link with one output while the next
-- picture is already calculated. MURMEL does the same.

VAL screen.words IS (wide * high) / 4 :
[screen.words]INT screen :           -- what the PC shows
[high]INT run.count :                -- what has changed on each line: so many parts
[high][10][2]INT run :               -- first word on the screen, one behind the last

--{{{  protocols
VAL max.frame IS 72000 :
PROTOCOL FRAME IS INT; INT; INT; INT; INT::[]BYTE :
                                     -- packets, which of them asks if there is a key, for the
                                     -- key and for the mouse (-1: none), bytes. No packets:
                                     -- the end
PROTOCOL EVENTS IS INT; INT; INT; INT; INT :
                                     -- a key waits, key, mouse x (0 .. 639), y, buttons
[max.frame]BYTE frame :
INT frame.size, packets, peek.at, key.at, mouse.at :
BOOL on.way :                        -- there are answers to come
--}}}
--{{{  events
BOOL have.mouse :
INT key.waits :
INT key :                            -- like getch: a letter, or 300 + scan code. -1: none
INT mouse.x, mouse.y, buttons :
--}}}
--{{{  places in the video memory behind the picture
VAL video     IS #A0000000 :
VAL dac.place IS #FA00 :             -- 768 bytes for the colours
VAL dos.place IS #FE00 :             -- names of files
--}}}

--{{{  PROC sender
PROC sender (CHAN OF SP fs, ts, CHAN OF FRAME frames, CHAN OF EVENTS events)
  CHAN OF ANY to.server RETYPES ts :
  [max.frame]BYTE bytes :
  INT count, peek.number, key.number, mouse.number, size :
  INT waits, code, x, y, down.keys :
  BOOL going :
  SEQ
    going := TRUE
    x := 320
    y := 100
    down.keys := 0
    WHILE going
      SEQ
        frames ? count; peek.number; key.number; mouse.number; size::bytes
        IF
          count = 0
            going := FALSE
          TRUE
            SEQ
              waits := 0
              code := -1
              PAR
                to.server ! [bytes FROM 0 FOR size]
                --{{{  the answers
                [512]BYTE answer :
                INT16 length :
                SEQ i = 0 FOR count
                  SEQ
                    fs ? length::answer
                    IF
                      i = peek.number
                        IF
                          (answer[3] = answer[5]) AND (answer[4] = answer[6])
                            waits := 0
                          TRUE
                            waits := 1
                      i = key.number
                        code := (INT answer[2]) \/ ((INT answer[3]) << 8)
                      i = mouse.number
                        VAL [dos.interrupt.regs.size]BYTE regs IS [answer FROM 2 FOR dos.interrupt.regs.size] :
                        SEQ
                          down.keys := (INT regs[dos.interrupt.regs.bx]) /\ 7
                          x := tb.word (regs, dos.interrupt.regs.cx)
                          y := tb.word (regs, dos.interrupt.regs.dx)
                      TRUE
                        SKIP
                --}}}
              events ! waits; code; x; y; down.keys
:
--}}}
--{{{  PROC start.frame
PROC start.frame ()
  SEQ
    frame.size := 0
    packets := 0
    peek.at := -1
    key.at := -1
    mouse.at := -1
:
--}}}
--{{{  PROC wait.events
PROC wait.events (CHAN OF EVENTS events)
  -- until the PC has done everything. Then the keyboard and the mouse are known
  IF
    on.way
      INT code :
      SEQ
        events ? key.waits; code; mouse.x; mouse.y; buttons
        on.way := FALSE
        IF
          code < 0
            SKIP
          ((code /\ #FF) = 0) OR ((code /\ #FF) = #E0)
            key := 300 + (code >> 8)
          ((code /\ #FF) >= (INT 'a')) AND ((code /\ #FF) <= (INT 'z'))
            key := (code /\ #FF) - 32
          TRUE
            key := code /\ #FF
    TRUE
      SKIP
:
--}}}
--{{{  PROC ship
PROC ship (CHAN OF FRAME frames, CHAN OF EVENTS events)
  -- off with it, as soon as the last one is through
  IF
    packets = 0
      SKIP
    TRUE
      SEQ
        wait.events (events)
        frames ! packets; peek.at; key.at; mouse.at; frame.size::frame
        on.way := TRUE
        start.frame ()
:
--}}}
--{{{  PROC add.interrupt
PROC add.interrupt (VAL INT number, ax, bx, cx, dx, es)
  VAL size IS 4 + dos.interrupt.regs.size :
  --{{{  PROC set
  PROC set (VAL INT place, value)
    SEQ
      frame[(frame.size + 6) + place] := BYTE (value /\ #FF)
      frame[(frame.size + 7) + place] := BYTE ((value >> 8) /\ #FF)
  :
  --}}}
  SEQ
    SEQ i = 0 FOR size + 2
      frame[frame.size + i] := 0(BYTE)
    frame[frame.size] := BYTE size
    frame[frame.size + 2] := 50(BYTE)        -- sp.msdos
    frame[frame.size + 3] := 2(BYTE)         -- call.interrupt
    frame[frame.size + 4] := BYTE number
    set (dos.interrupt.regs.ax, ax)
    set (dos.interrupt.regs.bx, bx)
    set (dos.interrupt.regs.cx, cx)
    set (dos.interrupt.regs.dx, dx)
    set (dos.interrupt.regs.es, es)
    frame.size := frame.size + (size + 2)
    packets := packets + 1
:
--}}}
--{{{  PROC add.block
PROC add.block (VAL INT address, VAL []BYTE bytes)
  -- into the memory of the PC, an even number, at most 1014
  VAL n IS SIZE bytes :
  VAL head IS [(8 + n) \/ (50 << 16), address, n] :
  VAL [12]BYTE h RETYPES head :
  SEQ
    [frame FROM frame.size FOR 10] := [h FROM 0 FOR 10]
    [frame FROM frame.size + 10 FOR n] := bytes
    frame.size := frame.size + (10 + n)
    packets := packets + 1
:
--}}}
--{{{  PROC add.port
PROC add.port (VAL INT port, value)
  VAL head IS [6 \/ ((50 \/ (4 << 8)) << 16), port \/ (value << 16)] :
  VAL [8]BYTE h RETYPES head :
  SEQ
    [frame FROM frame.size FOR 8] := h
    frame.size := frame.size + 8
    packets := packets + 1
:
--}}}
--{{{  PROC add.questions
PROC add.questions (VAL BOOL centre)
  -- is there a key, which one, where is the mouse. centre: put it into the middle before
  SEQ
    IF
      key.waits <> 0
        SEQ
          key.at := packets
          add.interrupt (#16, 0, 0, 0, 0, 0)
      TRUE
        SKIP
    --{{{  first and last place in the buffer of the BIOS
    peek.at := packets
    VAL head IS [8 \/ ((50 \/ (1 << 8)) << 16), #0040001A, 4] :
    VAL [12]BYTE h RETYPES head :
    SEQ
      [frame FROM frame.size FOR 10] := [h FROM 0 FOR 10]
      frame.size := frame.size + 10
      packets := packets + 1
    --}}}
    IF
      have.mouse
        SEQ
          IF
            centre
              add.interrupt (#33, #04, 0, 320, 100, 0)
            TRUE
              SKIP
          mouse.at := packets
          add.interrupt (#33, #03, 0, 0, 0, 0)
      TRUE
        SKIP
:
--}}}
--{{{  PROC add.sound
PROC add.sound (VAL INT most)
  INT n :
  SEQ
    n := 0
    WHILE (n < most) AND (tb.waiting > 0)
      SEQ
        add.port (#388, tb.queue[tb.first][0])
        add.port (#389, tb.queue[tb.first][1])
        tb.first := (tb.first + 1) \ tb.queue.size
        tb.waiting := tb.waiting - 1
        n := n + 1
:
--}}}
--{{{  PROC add.colour
PROC add.colour (VAL INT number, red, green, blue)
  add.interrupt (#10, #1010, number, (green << 8) \/ blue, red << 8, 0)
:
--}}}
--{{{  PROC add.palette
PROC add.palette (VAL [768]BYTE p, VAL INT level, full, VAL BOOL menu)
  -- all colours, level / full of their brightness. In the menu the last one is white
  [768]BYTE dac :
  SEQ
    SEQ i = 0 FOR 256
      VAL at IS 3 * i :
      SEQ
        dac[at]     := BYTE ((((INT p[at + 2]) * level) / full) >> 2)
        dac[at + 1] := BYTE ((((INT p[at + 1]) * level) / full) >> 2)
        dac[at + 2] := BYTE ((((INT p[at]) * level) / full) >> 2)
    IF
      menu
        SEQ i = 765 FOR 3
          dac[i] := BYTE (((255 * level) / full) >> 2)
      TRUE
        SKIP
    add.block (video + dac.place, dac)
    add.interrupt (#10, #1012, 0, 256, dac.place, #A000)
:
--}}}
--{{{  PROC fade
PROC fade (CHAN OF FRAME frames, CHAN OF EVENTS events, VAL [768]BYTE p, VAL BOOL menu, VAL INT steps)
  -- fadePalette: from black, with steps < 0 to black. Each step took the PC 8 milliseconds
  VAL ticks IS 125 * size.of (steps) :
  TIMER clock :
  INT start, now, gone :
  BOOL going :
  SEQ
    clock ? start
    going := TRUE
    WHILE going
      SEQ
        clock ? now
        gone := smaller (now MINUS start, ticks)
        going := gone < ticks
        IF
          steps > 0
            add.palette (p, gone, ticks, menu)
          TRUE
            add.palette (p, ticks - gone, ticks, menu)
        ship (frames, events)
        wait.events (events)
:
--}}}
--{{{  PROC clear.runs
PROC clear.runs ()
  SEQ y = 0 FOR high
    run.count[y] := 0
:
--}}}
--{{{  PROC add.runs
PROC add.runs (CHAN OF FRAME frames, CHAN OF EVENTS events)
  -- everything that has changed. Parts that are close together go in one packet: each one
  -- costs as much time as 160 bytes
  VAL gap IS 41 :
  VAL most IS 253 :                  -- words in a packet
  INT from, to :
  --{{{  PROC out
  PROC out ()
    SEQ
      IF
        (frame.size + 2200) > max.frame
          ship (frames, events)
        TRUE
          SKIP
      VAL []BYTE bytes RETYPES [screen FROM from FOR to - from] :
      add.block (video + (from * 4), bytes)
  :
  --}}}
  SEQ
    from := -1
    to := -1
    SEQ y = 0 FOR high
      SEQ i = 0 FOR run.count[y]
        VAL first IS run[y][i][0] :
        VAL last IS run[y][i][1] :
        IF
          (from >= 0) AND (((first - to) < gap) AND ((last - from) <= most))
            to := last
          TRUE
            SEQ
              IF
                from >= 0
                  out ()
                TRUE
                  SKIP
              from := first
              to := last
    IF
      from >= 0
        out ()
      TRUE
        SKIP
:
--}}}
--{{{  PROC show.canvas
PROC show.canvas (CHAN OF FRAME frames, CHAN OF EVENTS events, VAL BOOL pointer, VAL INT dark, light)
  -- title or menu, with the pointer of the mouse in these colours
  VAL row IS wide / 4 :
  [row]INT line :
  SEQ
    clear.runs ()
    SEQ y = 0 FOR high
      INT from, to :
      SEQ
        VAL [row]INT dots RETYPES [canvas FROM y * wide FOR wide] :
        line := dots
        IF
          pointer
            []BYTE dots RETYPES line :
            tb.pointer (dots, 0, y, mouse.x / 2, mouse.y, dark, light)
          TRUE
            SKIP
        from := -1
        to := 0
        SEQ x = 0 FOR row
          IF
            line[x] = screen[(y * row) + x]
              SKIP
            TRUE
              SEQ
                IF
                  from < 0
                    from := x
                  TRUE
                    SKIP
                to := x + 1
        IF
          from < 0
            SKIP
          TRUE
            SEQ
              [screen FROM y * row FOR row] := line
              run[y][0][0] := (y * row) + from
              run[y][0][1] := (y * row) + to
              run.count[y] := 1
    add.runs (frames, events)
:
--}}}
--{{{  PROC put.runs
PROC put.runs (VAL []INT words)
  -- u.runs of a worker, into the screen
  VAL row IS wide / 4 :
  INT at :
  SEQ
    at := 1
    WHILE at < (SIZE words)
      INT place, n, y, k :
      SEQ
        place := words[at] /\ #FFFF
        n := words[at] >> 16
        [screen FROM place FOR n] := [words FROM at + 1 FOR n]
        y := place / row
        k := run.count[y]
        run[y][k][0] := place
        run[y][k][1] := place + n
        run.count[y] := k + 1
        at := (at + 1) + n
:
--}}}
