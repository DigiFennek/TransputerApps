-- DISPLAY.INC - screen, keyboard and mouse of the PC through iserver
-- needs SCREEN.INC, TBVGA.INC, TBVESA.INC, TBSOUND.INC, SLIDE.INC, TBMOUSE.INC, TBESC.INC, hostio and msdos

--{{{  PROC pc.display
PROC pc.display (VAL BOOL fine, CHAN OF INT ask, CHAN OF LINES lines, CHAN OF INT keys)
  -- the screen is already open. fine: 640 x 480, otherwise 320 x 200
  #INCLUDE "tbsound.inc"
  #INCLUDE "slide.inc"
  #INCLUDE "tbmouse.inc"
  #INCLUDE "tbesc.inc"

  INT last.code :
  BOOL running :

  --{{{  PROC read.keyboard
  PROC read.keyboard ()
    -- the keyboard port: a new code below #80 is a key that was just pressed
    BYTE value, result :
    INT code :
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
              code >= #80
                SKIP
              TRUE
                tb.escape (code)               -- five times: the end
            IF
              code >= #80
                SKIP
              code = #32                     -- M
                slide.on.off ()
              code = key.f1
                keys ! key.help
              TRUE
                keys ! code
  :
  --}}}

  BOOL mouse :                       -- there is one
  INT last.mouse, last.buttons :
  INT news :                         -- for the painter, 0: nothing

  --{{{  PROC read.mouse
  PROC read.mouse ()
    -- the painter gets every movement, the game only the buttons
    INT x, y, buttons, place, now, game.x, game.y :
    IF
      mouse
        SEQ
          tb.mouse.look (x, y, buttons)
          logical (fine, x, y, game.x, game.y)       -- the game only knows 320 x 200
          place := (game.y << 9) \/ game.x
          IF
            (buttons /\ 1) > (last.buttons /\ 1)
              keys ! mouse.press \/ place
            (buttons /\ 1) < (last.buttons /\ 1)
              keys ! mouse.release \/ place
            (buttons /\ 2) > (last.buttons /\ 2)
              keys ! mouse.right \/ place
            TRUE
              SKIP
          last.buttons := buttons
          now := (mouse.any \/ ((buttons /\ 1) << 19)) \/ ((y << 10) \/ x)
          IF
            now <> last.mouse
              SEQ
                news := now
                last.mouse := now
            TRUE
              SKIP
      TRUE
        SKIP
  :
  --}}}

  VAL block.size IS x.most :
  VAL often  IS 30 :                 -- 2 ms: as long as a piece can be heard
  VAL seldom IS 390 :                -- 25 ms: otherwise. Then keyboard and mouse
  INT at, size, last.look :
  TIMER clock :
  INT now :

  --{{{  PROC picture.lines
  PROC picture.lines (CHAN OF BOOL posted)
    -- lines from the painter to the PC, without a wait for each answer. at, size: the
    -- last message, if size is 0 it was something else
    [block.size]BYTE block :
    INT start, long :
    BOOL going :
    SEQ
      clock ? start
      IF
        sliding OR (noise <> 0)
          long := often
        TRUE
          long := seldom
      going := TRUE
      WHILE going
        SEQ
          IF
            sound
              ask ! news \/ sound.is.on
            TRUE
              ask ! news
          news := 0
          lines ? at; size::block
          IF
            size = 0
              going := FALSE
            TRUE
              SEQ
                tb.screen.post (posted, at \ tb.wide, at / tb.wide, [block FROM 0 FOR size])
                clock ? now
                going := (now MINUS start) < long
      posted ! FALSE
  :
  --}}}
  SEQ
    last.code := #9C                 -- forget the Enter key
    tb.escape.start ()
    running := TRUE
    start.slide ()
    IF
      fine
        [fine.many][3]INT rgb :
        SEQ
          fine.colours (rgb)
          SEQ i = 0 FOR fine.many
            tb.colour (i, rgb[i])
      TRUE
        SEQ i = 0 FOR colours
          tb.colour (i, palette[i])
    tb.mouse.find (tb.wide, tb.high, mouse)
    last.mouse := 0
    last.buttons := 0
    news := 0
    clock ? last.look
    WHILE running
      SEQ
        CHAN OF BOOL posted :
        PAR
          tb.screen.answers (posted)
          picture.lines (posted)
        -- all answers are there, now other questions may follow
        slide.on ()
        IF
          (size = 0) AND (at > 0)
            IF
              (at /\ noise.switch) <> 0
                slide.on.off ()
              TRUE
                slide (at)
          size = 0
            --{{{  nothing to do: do not keep the links busy
            SEQ
              read.keyboard ()
              read.mouse ()
              clock ? last.look
              tb.interrupt (#21(INT16), #0C00, 0, 0, 0)      -- empty the keyboard buffer
              IF
                news = 0
                  SEQ
                    clock ? now
                    clock ? AFTER now PLUS 100
                TRUE
                  SKIP                       -- the mouse is in a hurry
              IF
                at < 0               -- the game is over and everything is painted
                  running := FALSE
                TRUE
                  SKIP
            --}}}
          TRUE
            SEQ
              clock ? now
              IF
                (now MINUS last.look) >= seldom
                  SEQ
                    read.keyboard ()
                    read.mouse ()
                    clock ? last.look
                TRUE
                  SKIP
    tb.clean ()                      -- silence and text
    so.write.string.nl (fs, ts, "Thank you for the game.")
    tb.exit ()
:
--}}}
