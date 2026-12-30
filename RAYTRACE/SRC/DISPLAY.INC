-- DISPLAY.INC - screen, keyboard and mouse of the PC through iserver
-- needs PALETTE.INC, TBVGA.INC, TBVESA.INC, TBMOUSE.INC and TBESC.INC

--{{{  protocols to and from the painter
VAL block.size IS 1008 :             -- 63 cells of 16 pixels, fits into one packet

PROTOCOL EVENTS IS INT; INT :        -- one of these, value
VAL e.none  IS 0 :
VAL e.key   IS 1 :                   -- scan code, + #80 when it is released
VAL e.mouse IS 2 :                   -- x \/ (y << 11) \/ (buttons << 22)

PROTOCOL BLOCKS
  CASE
    b.pixels;  INT; INT; INT::[]BYTE   -- x, y, pixels, maybe more than one line
    b.idle
    b.quit
:
--}}}

--{{{  PROC set.colours
PROC set.colours ()
  SEQ i = 0 FOR c.all
    VAL c IS palette[i] :
    tb.colour (i, [c >> 16, (c >> 8) /\ #FF, c /\ #FF])
:
--}}}
--{{{  PROC display
PROC display (CHAN OF EVENTS ask, CHAN OF BLOCKS blocks)
  -- the screen is already open
  VAL pause IS 625 :                 -- 40 ms: so long only pixels, then keyboard and mouse
  VAL e.pixels IS 0 :                -- why the pixels have stopped: it is time to look
  VAL e.idle IS 1 :
  VAL e.quit IS 3 :
  INT now, buttons :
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
            key := code
            IF
              code < #80
                tb.escape (code)     -- five times: the end, the painter may be busy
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
    set.colours ()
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
          e.quit
            running := FALSE
:
--}}}
