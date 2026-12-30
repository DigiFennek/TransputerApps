-- TBMOUSE.INC - the mouse of the PC, interrupt #33 through iserver
-- needs hostio.inc, msdos.inc, hostio.lib and msdos.lib, and the channels fs and ts
--
-- The driver never shows its own pointer: it would draw into the same picture as the
-- program. TBPOINT.INC paints one. Any size of the picture will do, see tb.mouse.find.

--{{{  PROC tb.mouse.call
PROC tb.mouse.call (VAL INT ax, cx, dx, [dos.interrupt.regs.size]BYTE regs.out)
  [dos.interrupt.regs.size]BYTE regs.in :
  BYTE carry, result :
  SEQ
    SEQ i = 0 FOR dos.interrupt.regs.size
      regs.in[i] := 0(BYTE)
    regs.in[dos.interrupt.regs.ax]     := BYTE (ax /\ #FF)
    regs.in[dos.interrupt.regs.ax + 1] := BYTE (ax >> 8)
    regs.in[dos.interrupt.regs.cx]     := BYTE (cx /\ #FF)
    regs.in[dos.interrupt.regs.cx + 1] := BYTE (cx >> 8)
    regs.in[dos.interrupt.regs.dx]     := BYTE (dx /\ #FF)
    regs.in[dos.interrupt.regs.dx + 1] := BYTE (dx >> 8)
    dos.call.interrupt (fs, ts, #33(INT16), regs.in, carry, regs.out, result)
:
--}}}
--{{{  state
-- The driver does not know the VESA modes and may count in letters of 8 pixels. So it gets
-- a range that is 8 times finer than the picture. It has to tell the place, not the steps:
-- without a captured mouse DOSBox puts the pointer where the one of the PC is, and the
-- steps outside of the window are lost
VAL tb.mouse.fine IS 8 :
INT tb.mouse.wide, tb.mouse.high :   -- size of the picture
INT tb.mouse.x, tb.mouse.y :         -- where it is
BOOL tb.mouse.held :                 -- steps never end at the edge of the window, see
INT tb.mouse.good :                  -- tb.mouse.judge. So many answers in a row looked held
--}}}
--{{{  INT FUNCTION tb.word
INT FUNCTION tb.word (VAL [dos.interrupt.regs.size]BYTE regs, VAL INT place)
  -- a register of 16 bits with its sign
  INT n :
  VALOF
    SEQ
      n := (INT regs[place]) \/ ((INT regs[place + 1]) << 8)
      IF
        n > 32767
          n := n - 65536
        TRUE
          SKIP
    RESULT n
:
--}}}
--{{{  PROC tb.mouse.limit
PROC tb.mouse.limit (INT value, VAL INT size)
  IF
    value < 0
      value := 0
    value >= size
      value := size - 1
    TRUE
      SKIP
:
--}}}
--{{{  PROC tb.mouse.find
PROC tb.mouse.find (VAL INT wide, high, BOOL found)
  -- is there a driver? Call it after the mode is set. wide, high: size of the picture
  -- Without a driver the interrupt may point to nowhere, so have a look at it first
  [dos.interrupt.regs.size]BYTE regs :
  [4]BYTE vector :
  INT size :
  BYTE result :
  SEQ
    found := FALSE
    tb.mouse.wide := wide
    tb.mouse.high := high
    tb.mouse.x := wide / 2
    tb.mouse.y := high / 2
    tb.mouse.held := TRUE
    tb.mouse.good := 0
    dos.receive.block (fs, ts, #CC(INT32), size, vector, result)      -- 4 * #33
    IF
      (result = spr.ok) AND ((vector[2] <> 0(BYTE)) OR (vector[3] <> 0(BYTE)))
        SEQ
          tb.mouse.call (#00, 0, 0, regs)
          found := (regs[0] = #FF(BYTE)) AND (regs[1] = #FF(BYTE))
      TRUE
        SKIP
    IF
      NOT found
        SKIP
      wide = 320
        SEQ
          tb.mouse.call (#07, 0, 639, regs)            -- the driver counts columns twice
          tb.mouse.call (#08, 0, high - 1, regs)
      TRUE
        SEQ
          tb.mouse.call (#07, 0, (wide * tb.mouse.fine) - 1, regs)
          tb.mouse.call (#08, 0, (high * tb.mouse.fine) - 1, regs)
          tb.mouse.call (#0F, 1, 1, regs)              -- one step of the mouse is one pixel
          tb.mouse.call (#04, (wide / 2) * tb.mouse.fine, (high / 2) * tb.mouse.fine, regs)
:
--}}}
--{{{  PROC tb.mouse.look
PROC tb.mouse.look (INT x, y, buttons)
  -- buttons: 1 left, 2 right
  [dos.interrupt.regs.size]BYTE regs :
  SEQ
    tb.mouse.call (#03, 0, 0, regs)
    buttons := (INT regs[dos.interrupt.regs.bx]) /\ 3
    IF
      tb.mouse.wide = 320
        SEQ
          tb.mouse.x := tb.word (regs, dos.interrupt.regs.cx) / 2
          tb.mouse.y := tb.word (regs, dos.interrupt.regs.dx)
      TRUE
        SEQ
          tb.mouse.x := tb.word (regs, dos.interrupt.regs.cx) / tb.mouse.fine
          tb.mouse.y := tb.word (regs, dos.interrupt.regs.dx) / tb.mouse.fine
    tb.mouse.limit (tb.mouse.x, tb.mouse.wide)
    tb.mouse.limit (tb.mouse.y, tb.mouse.high)
    x := tb.mouse.x
    y := tb.mouse.y
:
--}}}
--{{{  steps instead of a place, for games
-- The driver counts steps, and with each question its pointer goes back to the middle.
-- But no program can move the pointer of Windows. So the steps end where the window ends,
-- until DOSBox holds the mouse: with autolock=true after any click, with autolock=false
-- after a click with the middle button. Ctrl F10 lets it go. The program can only see if
-- it is held and tell the player what to do
--{{{  PROC tb.mouse.judge
PROC tb.mouse.judge (VAL INT x, y, dx, dy)
  -- The pointer was in the middle, then there were steps, now it is at x, y. A mouse that is
  -- held went there step by step. Another one jumped to where the pointer of Windows is
  INT a, b, c, d :
  SEQ
    a := x - ((tb.mouse.wide / 2) + dx)
    b := y - ((tb.mouse.high / 2) + dy)
    c := dx
    d := dy
    IF
      a < 0
        a := -a
      TRUE
        SKIP
    IF
      b < 0
        b := -b
      TRUE
        SKIP
    IF
      c < 0
        c := -c
      TRUE
        SKIP
    IF
      d < 0
        d := -d
      TRUE
        SKIP
    IF
      (c + d) = 0
        SKIP                                 -- nothing has moved, so nobody knows
      (a > (c + 16)) OR (b > (d + 16))
        SEQ
          tb.mouse.held := FALSE
          tb.mouse.good := 0
      tb.mouse.good < 12                     -- it may just cross the middle
        tb.mouse.good := tb.mouse.good + 1
      TRUE
        tb.mouse.held := TRUE
:
--}}}
--{{{  PROC tb.mouse.centre
PROC tb.mouse.centre ()
  -- once before the first tb.mouse.steps, and again after tb.mouse.look
  [dos.interrupt.regs.size]BYTE regs :
  SEQ
    IF
      tb.mouse.wide = 320
        tb.mouse.call (#04, 320, tb.mouse.high / 2, regs)
      TRUE
        tb.mouse.call (#04, (tb.mouse.wide / 2) * tb.mouse.fine, (tb.mouse.high / 2) * tb.mouse.fine, regs)
    tb.mouse.call (#0B, 0, 0, regs)          -- forget the old steps
:
--}}}
--{{{  PROC tb.mouse.steps
PROC tb.mouse.steps (INT dx, dy, buttons)
  -- steps since the last call. tb.mouse.held tells if DOSBox holds the mouse
  [dos.interrupt.regs.size]BYTE regs :
  INT x, y :
  SEQ
    tb.mouse.look (x, y, buttons)
    tb.mouse.call (#0B, 0, 0, regs)
    dx := tb.word (regs, dos.interrupt.regs.cx)
    dy := tb.word (regs, dos.interrupt.regs.dx)
    IF
      tb.mouse.wide = 320
        tb.mouse.call (#04, 320, tb.mouse.high / 2, regs)
      TRUE
        tb.mouse.call (#04, (tb.mouse.wide / 2) * tb.mouse.fine, (tb.mouse.high / 2) * tb.mouse.fine, regs)
    tb.mouse.judge (x, y, dx, dy)
:
--}}}
--}}}
