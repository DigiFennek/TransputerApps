-- TBVESA.INC - pictures with 256 colours in any size, through iserver
-- needs TBEXIT.INC, TBVGA.INC, hostio.inc, msdos.inc, hostio.lib and msdos.lib, and the channels fs and ts
-- Mode, bank switching and long blocks after PCVGA.OCC by Stefan
--
--   tb.screen.open (640, 480, ok)      while the PC still shows text
--   tb.colour (number, rgb)            see TBVGA.INC, 0 .. 63 for red, green and blue
--   tb.screen.write (x, y, pixels)     a part of one line
--   tb.screen.area (x, y, wide, pixels)
--   tb.screen.close ()                back to text. tb.exit does it too, see TBEXIT.INC
--
-- Many small parts, one after the other, without a wait for the PC after each of them:
--
--   CHAN OF BOOL posted :
--   PAR
--     tb.screen.answers (posted)
--     SEQ
--       ... tb.screen.post (posted, x, y, pixels)      as often as you like
--       posted ! FALSE                                 the end: now wait for the last answers
--
-- In between nothing else may use fs and ts, no keyboard and no mouse. After the PAR all is
-- as usual.
--
-- Sizes: 320 x 200 is the usual VGA mode, the others need a VESA BIOS: 640 x 400,
-- 640 x 480, 800 x 600, 1024 x 768, 1280 x 1024. Not every card has all of them.

--{{{  state
INT tb.wide, tb.high :               -- size of the picture
INT tb.pitch :                       -- bytes from one line to the next in the video memory
INT tb.window, tb.window.step :      -- bytes that can be seen at once, and the steps of the
                                     -- card for the next window
INT tb.window.number :               -- 0 or 1: the one that can be written
INT tb.window.now :                  -- which part it shows, -1: not known
INT32 tb.window.at :                 -- its address in the PC
--}}}

--{{{  PROC tb.vesa
PROC tb.vesa (VAL INT ax, bx, cx, dx, VAL INT es, di, BOOL ok)
  -- a call of the VESA BIOS
  [dos.interrupt.regs.size]BYTE regs.in, regs.out :
  BYTE carry, result :
  --{{{  PROC set
  PROC set (VAL INT place, value)
    SEQ
      regs.in[place] := BYTE (value /\ #FF)
      regs.in[place + 1] := BYTE ((value >> 8) /\ #FF)
  :
  --}}}
  SEQ
    SEQ i = 0 FOR dos.interrupt.regs.size
      regs.in[i] := 0(BYTE)
    set (dos.interrupt.regs.ax, ax)
    set (dos.interrupt.regs.bx, bx)
    set (dos.interrupt.regs.cx, cx)
    set (dos.interrupt.regs.dx, dx)
    set (dos.interrupt.regs.es, es)
    set (dos.interrupt.regs.di, di)
    dos.call.interrupt (fs, ts, #10(INT16), regs.in, carry, regs.out, result)
    ok := (result = spr.ok) AND ((regs.out[0] = #4F(BYTE)) AND (regs.out[1] = 0(BYTE)))
:
--}}}
--{{{  PROC tb.screen.mode
PROC tb.screen.mode (VAL INT wide, high, INT mode, BOOL ok)
  -- which mode has this size, and can the card do it? Only while the PC shows text
  -- The BIOS writes its answer into the memory of the PC. A place that nobody needs: the
  -- third text page, it is in the video memory
  VAL sizes IS [[640, 400, #100], [640, 480, #101], [800, 600, #103], [1024, 768, #105], [1280, 1024, #107]] :
  VAL page.segment IS #B800 :
  VAL page.offset  IS #2000 :
  [40]BYTE info :
  INT size, grain, segment :
  BYTE result :
  --{{{  INT FUNCTION word
  INT FUNCTION word (VAL INT place)
    INT n :
    VALOF
      n := (INT info[place]) \/ ((INT info[place + 1]) << 8)
      RESULT n
  :
  --}}}
  SEQ
    ok := FALSE
    mode := 0
    tb.wide := wide
    tb.high := high
    tb.pitch := wide
    tb.window := 65536
    tb.window.step := 1
    tb.window.number := 0
    tb.window.now := -1
    tb.window.at := #A0000000(INT32)
    IF
      (wide = 320) AND (high = 200)
        SEQ
          mode := #13
          tb.window.now := 0
          ok := TRUE
      TRUE
        SEQ
          SEQ i = 0 FOR SIZE sizes
            IF
              (sizes[i][0] = wide) AND (sizes[i][1] = high)
                mode := sizes[i][2]
              TRUE
                SKIP
          IF
            mode = 0
              SKIP
            TRUE
              tb.vesa (#4F01, 0, mode, 0, page.segment, page.offset, ok)
          IF
            ok
              --{{{  what does the card say?
              SEQ
                dos.receive.block (fs, ts, (INT32 ((page.segment << 16) \/ page.offset)), size, info, result)
                ok := (result = spr.ok) AND ((word (0) /\ 1) <> 0)
                -- a window has to be present and writable: bits 0 and 2
                segment := word (8)
                IF
                  ((INT info[2]) /\ 5) = 5
                    SKIP
                  ((INT info[3]) /\ 5) = 5
                    SEQ
                      tb.window.number := 1
                      segment := word (10)
                  TRUE
                    ok := FALSE
                size := word (6)
                grain := word (4)
                IF
                  (size = 0) OR (size > 64)
                    size := 64
                  TRUE
                    SKIP
                IF
                  (grain = 0) OR (grain > size)
                    grain := size
                  TRUE
                    SKIP
                tb.window := size * 1024
                tb.window.step := size / grain
                tb.window.at := INT32 (segment << 16)
                IF
                  word (16) >= wide
                    tb.pitch := word (16)
                  TRUE
                    SKIP
              --}}}
            TRUE
              SKIP
:
--}}}
--{{{  PROC tb.screen.open
PROC tb.screen.open (VAL INT wide, high, BOOL ok)
  -- if it is not ok, the PC still shows text
  INT mode :
  SEQ
    tb.screen.mode (wide, high, mode, ok)
    IF
      NOT ok
        SKIP
      mode = #13
        tb.interrupt (#10(INT16), #0013, 0, 0, 0)
      TRUE
        tb.vesa (#4F02, mode, 0, 0, 0, 0, ok)
    IF
      ok
        SEQ
          tb.exit.remove (tb.exit.screen)
          tb.exit.text (tb.exit.screen)
      TRUE
        SKIP
:
--}}}
--{{{  PROC tb.screen.close
PROC tb.screen.close ()
  -- back to text
  SEQ
    tb.interrupt (#10(INT16), #0003, 0, 0, 0)
    tb.exit.remove (tb.exit.screen)
:
--}}}
--{{{  PROC tb.screen.rows
PROC tb.screen.rows (VAL INT place, step, wide, high, VAL []BYTE pixels)
  -- to any place of the video memory, over the borders of windows and packets: high rows
  -- of wide pixels, from one to the next there are step bytes in the video memory.
  -- The packets do not wait for their answers, these are read in parallel. That is twice as
  -- fast. At the end all answers are there, so any other question to iserver may follow
  VAL most IS 1014 :                         -- iserver takes 1024 bytes: 2 length, 8 head
  VAL most.packets IS 32 :                   -- on the way at once
  --{{{  PROC next
  PROC next (INT y, x, n)
    -- n pixels fit into the next packet, then y and x go on. 
    INT offset :
    SEQ
      offset := (place + ((y * step) + x)) \ tb.window
      n := wide - x
      IF
        n > most
          n := most
        TRUE
          SKIP
      IF
        n > (tb.window - offset)
          n := tb.window - offset
        TRUE
          SKIP
      x := x + n
      IF
        x = wide
          SEQ
            x := 0
            y := y + 1
        TRUE
          SKIP
  :
  --}}}
  INT y, x, window, packets, next.y, next.x, n :
  BOOL ok, more :
  SEQ
    y := 0
    x := 0
    WHILE (y < high) AND (wide > 0)
      SEQ
        window := (place + ((y * step) + x)) / tb.window
        IF
          window = tb.window.now
            SKIP
          TRUE
            SEQ
              tb.vesa (#4F05, tb.window.number, 0, window * tb.window.step, 0, 0, ok)
              tb.window.now := window
        --{{{  how many packets for this window?
        packets := 0
        next.y := y
        next.x := x
        more := TRUE
        WHILE more
          SEQ
            next (next.y, next.x, n)
            packets := packets + 1
            more := (next.y < high) AND (packets < most.packets)
            IF
              more
                more := ((place + ((next.y * step) + next.x)) / tb.window) = window
              TRUE
                SKIP
        --}}}
        VAL INT count IS packets :
        PAR
          --{{{  the packets
          [most + 8]BYTE packet :
          INT from, offset, size, address :
          SEQ
            packet[0] := 50(BYTE)              -- the tag of msdos.lib
            packet[1] := dos.send.block.tag
            SEQ i = 0 FOR count
              SEQ
                from := (y * wide) + x
                offset := (place + ((y * step) + x)) \ tb.window
                address := (INT tb.window.at) + offset
                next (y, x, size)
                packet[2] := BYTE (address /\ #FF)
                packet[3] := BYTE ((address >> 8) /\ #FF)
                packet[4] := BYTE ((address >> 16) /\ #FF)
                packet[5] := BYTE ((address >> 24) /\ #FF)
                packet[6] := BYTE (size /\ #FF)
                packet[7] := BYTE (size >> 8)
                [packet FROM 8 FOR size] := [pixels FROM from FOR size]
                ts ! (INT16 (size + 8))::packet
          --}}}
          --{{{  the answers
          [512]BYTE answer :
          INT16 length :
          SEQ i = 0 FOR count
            fs ? length::answer
          --}}}
:
--}}}
--{{{  PROC tb.screen.send
PROC tb.screen.send (VAL INT place, VAL []BYTE pixels)
  -- to any place of the video memory, over the borders of windows and packets
  tb.screen.rows (place, SIZE pixels, SIZE pixels, 1, pixels)
:
--}}}
--{{{  PROC tb.screen.write
PROC tb.screen.write (VAL INT x, y, VAL []BYTE pixels)
  -- a part of one line
  tb.screen.send ((y * tb.pitch) + x, pixels)
:
--}}}
--{{{  PROC tb.screen.area
PROC tb.screen.area (VAL INT x, y, wide, VAL []BYTE pixels)
  -- a rectangle, line by line. The more lines at once, the faster
  VAL high IS (SIZE pixels) / wide :
  IF
    wide = tb.pitch
      tb.screen.send ((y * tb.pitch) + x, [pixels FROM 0 FOR high * wide])
    TRUE
      tb.screen.rows ((y * tb.pitch) + x, tb.pitch, wide, high, pixels)
:
--}}}
--{{{  PROC tb.screen.post
PROC tb.screen.post (CHAN OF BOOL posted, VAL INT x, y, VAL []BYTE pixels)
  -- like tb.screen.write, but tb.screen.answers has to run in parallel and reads the answers
  VAL most IS 1014 :
  INT from, size, place, window, offset :
  SEQ
    from := 0
    WHILE from < (SIZE pixels)
      SEQ
        place := ((y * tb.pitch) + x) + from
        window := place / tb.window
        offset := place \ tb.window
        IF
          window = tb.window.now
            SKIP
          TRUE
            --{{{  the next window, the BIOS call of tb.vesa
            VAL position IS window * tb.window.step :
            [dos.interrupt.regs.size + 4]BYTE packet :
            SEQ
              SEQ i = 0 FOR SIZE packet
                packet[i] := 0(BYTE)
              packet[0] := 50(BYTE)            -- the tag of msdos.lib
              packet[1] := dos.call.interrupt.tag
              packet[2] := #10(BYTE)
              packet[4 + dos.interrupt.regs.ax] := #05(BYTE)
              packet[5 + dos.interrupt.regs.ax] := #4F(BYTE)
              packet[4 + dos.interrupt.regs.bx] := BYTE tb.window.number
              packet[4 + dos.interrupt.regs.dx] := BYTE (position /\ #FF)
              packet[5 + dos.interrupt.regs.dx] := BYTE ((position >> 8) /\ #FF)
              posted ! TRUE
              ts ! (INT16 (SIZE packet))::packet
              tb.window.now := window
            --}}}
        size := (SIZE pixels) - from
        IF
          size > most
            size := most
          TRUE
            SKIP
        IF
          size > (tb.window - offset)
            size := tb.window - offset
          TRUE
            SKIP
        VAL address IS (INT tb.window.at) + offset :
        [most + 8]BYTE packet :
        SEQ
          packet[0] := 50(BYTE)
          packet[1] := dos.send.block.tag
          packet[2] := BYTE (address /\ #FF)
          packet[3] := BYTE ((address >> 8) /\ #FF)
          packet[4] := BYTE ((address >> 16) /\ #FF)
          packet[5] := BYTE ((address >> 24) /\ #FF)
          packet[6] := BYTE (size /\ #FF)
          packet[7] := BYTE (size >> 8)
          [packet FROM 8 FOR size] := [pixels FROM from FOR size]
          posted ! TRUE
          ts ! (INT16 (size + 8))::packet
        from := from + size
:
--}}}
--{{{  PROC tb.screen.answers
PROC tb.screen.answers (CHAN OF BOOL posted)
  -- reads the answers to tb.screen.post. TRUE: one more packet, FALSE: that was all.
  -- It ends when all answers are there
  VAL most.packets IS 32 :                   -- on the way at once
  [512]BYTE answer :
  INT16 length :
  INT open :
  BOOL more :
  SEQ
    open := 0
    more := TRUE
    WHILE more OR (open > 0)
      PRI ALT
        (open > 0) & fs ? length::answer
          open := open - 1
        (more AND (open < most.packets)) & posted ? more
          IF
            more
              open := open + 1
            TRUE
              SKIP
:
--}}}
