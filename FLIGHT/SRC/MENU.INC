-- MENU.INC - the menu over the picture
-- needs GRAPHICS.INC, FLYER.INC, COCKPIT.INC and TBMENU.INC

VAL menu.closed IS 0 :
VAL menu.open   IS 1 :
VAL menu.keys   IS 2 :               -- the page with the keys

VAL l.back        IS 0 :
VAL l.view        IS 1 :
VAL l.sound       IS 2 :
VAL l.transputers IS 3 :
VAL l.mouse       IS 4 :
VAL l.nose        IS 5 :
VAL l.start       IS 6 :
VAL l.keys        IS 7 :
VAL l.quit        IS 8 :
VAL menu.text IS ["BACK TO FLIGHT   ESC", "VIEW               V", "SOUND              M",
                  "TRANSPUTERS        T", "MOUSE FLIES         ", "PULL FOR            ",
                  "NEW START           ", "KEYS                ",
                  "QUIT                "] :
VAL keys.text IS ["MOUSE        STICK     ",
                  "LEFT BUTTON  MORE POWER",
                  "RIGHT        LESS POWER",
                  "W OR UP      NOSE DOWN ",
                  "Y OR DOWN    NOSE UP   ",
                  "A S ARROWS   TURN      ",
                  "2 AND 1      POWER     ",
                  "V            VIEW      ",
                  "T            WHO DRAWS ",
                  "M            SOUND     "] :

VAL menu.left IS 32 :                -- the lines, in pixels
VAL menu.wide IS 96 :
VAL menu.top  IS 10 :
VAL menu.step IS 7 :

--{{{  PROC bar
PROC bar ([picture.size]BYTE screen, VAL INT x, y, wide, high, colour)
  -- like area, but fast: whole rows. x and wide have to be even
  [row.bytes]BYTE row :
  VAL long IS wide / 2 :
  SEQ
    SEQ i = 0 FOR long
      row[i] := BYTE colour
    SEQ j = y FOR high
      SEQ half = 0 FOR 2
        [screen FROM (((half * yScreenWide) + j) * row.bytes) + (x / 2) FOR long] := [row FROM 0 FOR long]
:
--}}}
--{{{  PROC paint.menu
PROC paint.menu ([picture.size]BYTE screen, VAL INT page, selected, view, VAL BOOL sound, show, mouse, invert)
  VAL views IS ["COCKPIT", "TOWER  ", "BEHIND "] :
  VAL column IS menu.left + 54 :     -- of the values
  --{{{  PROC box
  PROC box (VAL INT line, VAL BOOL on)
    -- on or off, in front of the text
    VAL size IS 6 :
    [size]BYTE dots :
    SEQ r = 0 FOR size
      SEQ
        SEQ i = 0 FOR size
          dots[i] := 0(BYTE)
        tb.menu.box (dots, 0, r, 0, 0, size, on, 1, -1)
        SEQ i = 0 FOR size
          VAL px IS (menu.left + 5) + i :
          VAL y IS (menu.top + (line * menu.step)) + r :
          IF
            dots[i] = 0(BYTE)
              SKIP
            TRUE
              screen[((((px /\ 1) * yScreenWide) + y) * row.bytes) + (px >> 1)] := BYTE hud.white
  :
  --}}}
  SEQ
    bar (screen, menu.left - 4, 1, menu.wide + 8, 74, hud.edge)
    bar (screen, menu.left - 2, 2, menu.wide + 4, 72, hud.black)
    IF
      page = menu.keys
        SEQ
          text (screen, 72, 4, "KEYS", hud.text)
          SEQ i = 0 FOR SIZE keys.text
            VAL y IS 13 + (i * 6) :
            SEQ
              text (screen, menu.left + 4, y, [keys.text[i] FROM 0 FOR 13], hud.white)
              text (screen, menu.left + 52, y, [keys.text[i] FROM 13 FOR 10], hud.green)
      TRUE
        SEQ
          text (screen, 68, 4, "FLIGHT", hud.text)
          bar (screen, menu.left, menu.top + (selected * menu.step), menu.wide, menu.step, hud.edge)
          SEQ i = 0 FOR SIZE menu.text
            text (screen, menu.left + 14, (menu.top + (i * menu.step)) + 1, menu.text[i], hud.white)
          text (screen, column, (menu.top + (l.view * menu.step)) + 1, views[view], hud.green)
          box (l.sound, sound)
          box (l.transputers, show)
          box (l.mouse, mouse)
          IF
            invert
              text (screen, column, (menu.top + (l.nose * menu.step)) + 1, "NOSE DOWN", hud.green)
            TRUE
              text (screen, column, (menu.top + (l.nose * menu.step)) + 1, "NOSE UP", hud.green)
:
--}}}
--{{{  PROC use.menu
PROC use.menu (VAL [n.orders]INT orders, INT page, selected, place, chosen)
  -- keys and mouse while the menu is open. chosen: a line or -1
  VAL pressed IS orders[o.pressed] :
  VAL now IS orders[o.mouse] :
  INT line :
  SEQ
    chosen := -1
    IF
      now < 0
        line := -1
      TRUE
        line := tb.menu.line ((now /\ #FFFF) / 2, (now >> 16) / 2, menu.left, menu.top, menu.wide, menu.step, SIZE menu.text)
    IF
      (pressed /\ (key.menu \/ key.back)) <> 0
        IF
          page = menu.keys
            page := menu.open
          TRUE
            page := menu.closed
      page = menu.keys
        IF
          (pressed /\ (key.choose \/ key.click)) <> 0
            page := menu.open
          TRUE
            SKIP
      (pressed /\ key.click) <> 0
        IF
          line < 0
            page := menu.closed      -- beside the menu
          TRUE
            SEQ
              selected := line
              chosen := line
      (pressed /\ key.choose) <> 0
        chosen := selected
      (pressed /\ key.dive) <> 0
        selected := (selected + ((SIZE menu.text) - 1)) \ (SIZE menu.text)
      (pressed /\ key.climb) <> 0
        selected := (selected + 1) \ (SIZE menu.text)
      (line >= 0) AND ((place >= 0) AND (now <> place))
        selected := line             -- the mouse moves
      TRUE
        SKIP
    place := now
:
--}}}
