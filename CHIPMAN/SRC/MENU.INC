-- MENU.INC - ESC: the menu, meanwhile the game stands still. Needs PAINTER.INC, TBESC.INC and TBMENU.INC

--{{{  PROC look.menu
PROC look.menu ()
  -- does the player want it? Then it stays until it is closed
  VAL c.back IS c.first + 5 :        -- nearly black
  VAL l.back  IS 0 :                 -- the lines
  VAL l.sound IS 1 :
  VAL l.speed IS 2 :
  VAL l.quit  IS 3 :
  [100][200]BYTE below :             -- what the menu covers
  INT old.wish, line, now :
  BOOL open :
  TIMER clock :
  --{{{  PROC paint
  PROC paint ()
    -- the lines that have changed
    INT y, count :
    SEQ
      tb.menu.changed (y, count)
      WHILE count > 0
        SEQ
          SEQ j = y FOR count
            tb.menu.paint ([picture FROM j * x.size FOR x.size], 0, j)
          touch (tb.menu.x, y, tb.menu.wide, count)
          tb.menu.changed (y, count)
  :
  --}}}
  IF
    want.menu
      SEQ
        old.wish := wish
        tb.menu.start ("CHIPMAN", c.back, c.text, c.gold)
        tb.menu.add ("BACK TO GAME     ESC", 0, tb.menu.plain)
        tb.menu.add ("SOUND              M", 0, tb.menu.off)       -- PROC show looks at M and T
        tb.menu.add ("PICTURES PER SEC   T", 0, tb.menu.off)
        tb.menu.add ("QUIT                ", 0, tb.menu.plain)
        tb.menu.open (x.size, y.size, 1, 13)
        SEQ j = 0 FOR tb.menu.high
          [below[j] FROM 0 FOR tb.menu.wide] := [picture FROM ((tb.menu.y + j) * x.size) + tb.menu.x FOR tb.menu.wide]
        want.menu := FALSE
        last.pressed := 0
        open := TRUE
        WHILE open AND running
          SEQ
            tb.menu.set (l.sound, sound)
            tb.menu.set (l.speed, show.speed)
            paint ()
            show ()                          -- the music goes on
            tb.menu.press (last.pressed, line)
            CASE line
              l.back, tb.menu.esc
                open := FALSE
              l.sound
                switch.sound := TRUE
              l.speed
                show.speed := NOT show.speed
              l.quit
                running := FALSE
              ELSE
                SKIP
            last.pressed := 0
            want.menu := FALSE
            clock ? now
            clock ? AFTER now PLUS (ticks.per.second / 50)
        wish := old.wish
        SEQ j = 0 FOR tb.menu.high
          [picture FROM ((tb.menu.y + j) * x.size) + tb.menu.x FOR tb.menu.wide] := [below[j] FROM 0 FOR tb.menu.wide]
        touch (tb.menu.x, tb.menu.y, tb.menu.wide, tb.menu.high)
        show ()
    TRUE
      SKIP
:
--}}}
