-- MENU.INC - ESC: the menu, meanwhile the game stands still. Needs PAINTER.INC, TBESC.INC and TBMENU.INC

--{{{  PROC look.menu
PROC look.menu ()
  -- does the player want it? Then it stays until it is closed
  VAL left  IS 40 :
  VAL top   IS 62 :
  VAL wide  IS 158 :
  VAL high  IS 70 :
  VAL c.back IS c.first + 5 :        -- nearly black
  VAL lines IS ["BACK TO GAME     ESC", "SOUND              M", "PICTURES PER SEC   T", "QUIT                "] :
  [high][wide]BYTE below :           -- what the menu covers
  INT old.wish, line, now :
  BOOL open, old.sound, old.speed :
  TIMER clock :
  --{{{  PROC bar
  PROC bar (VAL INT x, y, w, h, colour)
    SEQ j = y FOR h
      SEQ i = (j * x.size) + x FOR w
        picture[i] := BYTE colour
  :
  --}}}
  --{{{  PROC word
  PROC word (VAL INT x, y, colour, VAL []BYTE string)
    -- like text, but only on the screen
    SEQ i = 0 FOR SIZE string
      INT c :
      SEQ
        c := INT string[i]
        IF
          (c >= (INT 'A')) AND (c <= (INT 'Z'))
            c := (c - (INT 'A')) + 10
          TRUE
            c := -1
        IF
          c < 0
            SKIP
          TRUE
            SEQ r = 0 FOR 7
              SEQ b = 0 FOR 5
                IF
                  ((font[c][r] >> (4 - b)) /\ 1) <> 0
                    picture[(((y + r) * x.size) + x) + ((i * 6) + b)] := BYTE colour
                  TRUE
                    SKIP
  :
  --}}}
  --{{{  PROC paint
  PROC paint ()
    SEQ
      bar (left, top, wide, high, c.gold)
      bar (left + 1, top + 1, wide - 2, high - 2, c.back)
      word (left + 58, top + 6, c.gold, "CHIPMAN")
      SEQ i = 0 FOR SIZE lines
        VAL y IS (top + 18) + (i * 12) :
        IF
          i = line
            SEQ
              bar (left + 6, y, wide - 12, 11, c.gold)
              word (left + 26, y + 2, c.back, lines[i])
          TRUE
            word (left + 26, y + 2, c.text, lines[i])
      --{{{  boxes: what is on
      SEQ i = 1 FOR 2
        VAL y IS (top + 19) + (i * 12) :
        VAL on IS ((i = 1) AND sound) OR ((i = 2) AND show.speed) :
        INT ink :
        SEQ
          ink := c.text
          IF
            i = line
              ink := c.back
            TRUE
              SKIP
          SEQ j = y FOR 9
            tb.menu.box ([picture FROM j * x.size FOR x.size], 0, j, left + 12, y, 9, on, ink, -1)
      --}}}
      touch (left, top, wide, high)
  :
  --}}}
  IF
    want.menu
      SEQ
        old.wish := wish
        line := 0
        SEQ j = 0 FOR high
          below[j] := [picture FROM ((top + j) * x.size) + left FOR wide]
        paint ()
        want.menu := FALSE
        last.pressed := 0
        open := TRUE
        WHILE open AND running
          SEQ
            old.sound := sound
            old.speed := show.speed
            show ()                          -- the music goes on
            CASE last.pressed
              #48                            -- up
                SEQ
                  line := (line + 3) /\ 3
                  paint ()
              #50                            -- down
                SEQ
                  line := (line + 1) /\ 3
                  paint ()
              #1C, #39                       -- Enter, space
                CASE line
                  0
                    open := FALSE
                  1
                    switch.sound := TRUE
                  2
                    show.speed := NOT show.speed
                  3
                    running := FALSE
              ELSE
                SKIP
            last.pressed := 0
            IF
              (sound <> old.sound) OR (show.speed <> old.speed)
                paint ()
              TRUE
                SKIP
            IF
              want.menu                      -- ESC again
                open := FALSE
              TRUE
                SKIP
            want.menu := FALSE
            clock ? now
            clock ? AFTER now PLUS (ticks.per.second / 50)
        wish := old.wish
        SEQ j = 0 FOR high
          [picture FROM ((top + j) * x.size) + left FOR wide] := below[j]
        touch (left, top, wide, high)
        show ()
    TRUE
      SKIP
:
--}}}
