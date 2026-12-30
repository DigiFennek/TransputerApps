-- DISPLAY.INC - screen, keyboard and mouse of the PC through iserver
-- needs PROTOCOL.INC, TBVGA.INC, TBVESA.INC, TBMOUSE.INC and TBESC.INC

--{{{  protocols to and from the painter
VAL block.size IS 500 :              -- fits into one packet

PROTOCOL EVENTS IS INT; INT :        -- one of these, value
VAL e.none  IS 0 :
VAL e.key   IS 1 :                   -- scan code
VAL e.mouse IS 2 :                   -- x \/ (y << 11) \/ (buttons << 22)

PROTOCOL BLOCKS
  CASE
    b.pixels;  INT; INT; INT::[]BYTE   -- x, y, pixels of one line
    b.idle
    b.colours; INT                     -- another palette
    b.quit
:
--}}}

--{{{  PROC set.colours
PROC set.colours (VAL INT which)
  -- six colours for each palette, everything in between is mixed
  VAL points IS [[[ 1,  3, 22], [ 6, 24, 52], [58, 62, 63], [63, 45,  6], [40, 10,  4], [ 8,  2, 16]],
                 [[ 6,  0,  2], [40,  4,  2], [63, 28,  0], [63, 60, 20], [63, 63, 58], [34, 16,  8]],
                 [[ 0, 10, 10], [ 0, 38, 30], [40, 63, 34], [63, 63, 52], [54, 22, 50], [16,  4, 34]],
                 [[ 6,  6,  8], [24, 24, 28], [46, 46, 50], [63, 63, 63], [42, 42, 46], [20, 20, 24]]] :
  VAL between IS c.many / 6 :
  [3]INT rgb :
  SEQ
    SEQ p = 0 FOR 6
      SEQ i = 0 FOR between
        SEQ
          SEQ k = 0 FOR 3
            rgb[k] := ((points[which][p][k] * (between - i)) + (points[which][(p + 1) \ 6][k] * i)) / between
          tb.colour (c.first + ((p * between) + i), rgb)
    tb.colour (c.inside, [0, 0, 0])
    tb.colour (c.white, [63, 63, 63])
    tb.colour (c.black, [2, 2, 4])
    tb.colour (c.gold, [63, 50, 16])
:
--}}}
--{{{  PROC display
PROC display (CHAN OF EVENTS ask, CHAN OF BLOCKS blocks)
  -- the screen is already open
  VAL pause IS 390 :                 -- 25 ms: so long only pixels, then keyboard and mouse
  VAL e.pixels IS 0 :                -- why the pixels have stopped: it is time to look
  VAL e.idle IS 1 :
  VAL e.colours IS 2 :
  VAL e.quit IS 3 :
  INT which, now, buttons :
  INT code, last.code, key, place, last.place, event :
  BYTE value, result :
  BOOL running, mouse, asked :       -- asked: the painter still has to answer
  TIMER clock :
  --{{{  PROC look
  PROC look ()
    -- keyboard and mouse
    SEQ
      dos.port.read (fs, ts, #60(INT16), value, result)
      code := INT value
      IF
        code = last.code
          SKIP
        TRUE
          SEQ
            last.code := code
            IF
              code < #80
                SEQ
                  key := code
                  tb.escape (code)   -- five times: the end, the painter may be busy
              TRUE
                SKIP
      IF
        mouse
          INT x, y :
          SEQ
            tb.mouse.look (x, y, buttons)
            place := (x \/ (y << 11)) \/ (buttons << 22)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC tell
  PROC tell ()
    -- the painter wants to know what is new, then it sends something
    IF
      key >= 0
        SEQ
          ask ! e.key; key
          key := -1
      place <> last.place
        SEQ
          last.place := place
          ask ! e.mouse; place
      TRUE
        ask ! e.none; 0
  :
  --}}}
  --{{{  PROC pixels
  PROC pixels (CHAN OF BOOL posted)
    -- blocks from the painter to the PC, without a wait for each answer
    [block.size]BYTE block :
    INT x, y, size, start :
    BOOL going :
    SEQ
      clock ? start
      event := e.pixels
      going := TRUE
      WHILE going
        SEQ
          IF
            asked
              SKIP
            TRUE
              tell ()
          asked := TRUE
          going := FALSE
          ALT
            blocks ? CASE
              b.pixels; x; y; size::block
                SEQ
                  asked := FALSE
                  tb.screen.post (posted, x, y, [block FROM 0 FOR size])
                  clock ? now
                  going := (now MINUS start) < pause
              b.idle
                SEQ
                  asked := FALSE
                  event := e.idle
              b.colours; which
                SEQ
                  asked := FALSE
                  event := e.colours
              b.quit
                SEQ
                  asked := FALSE
                  event := e.quit
            clock ? AFTER start PLUS pause
              SKIP                   -- the painter is busy, but the keyboard does not wait
      posted ! FALSE
  :
  --}}}
  SEQ
    set.colours (0)
    tb.mouse.find (tb.wide, tb.high, mouse)
    last.code := #9C                 -- forget the Enter key
    code := last.code
    key := -1
    asked := FALSE
    place := -1
    last.place := -1
    tb.escape.start ()
    running := TRUE
    WHILE running
      SEQ
        CHAN OF BOOL posted :
        PAR
          tb.screen.answers (posted)
          pixels (posted)
        -- all answers are there, now other questions may follow
        CASE event
          e.pixels
            look ()
          e.idle
            SEQ
              look ()
              tb.interrupt (#21(INT16), #0C00, 0, 0, 0)      -- empty the keyboard buffer
              IF
                (key < 0) AND (place = last.place)
                  SEQ
                    clock ? now
                    clock ? AFTER now PLUS 100
                TRUE
                  SKIP
          e.colours
            set.colours (which)
          e.quit
            running := FALSE
:
--}}}
