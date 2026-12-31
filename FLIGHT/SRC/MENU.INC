-- MENU.INC - the menu over the picture
-- needs GRAPHICS.INC, FLYER.INC, COCKPIT.INC, TBFONT.INC and TBMENU.INC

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
VAL menu.text IS ["BACK TO FLIGHT ESC", "VIEW COCKPIT     V", "SOUND            M",
                  "TRANSPUTERS      T", "MOUSE FLIES       ", "PULL FOR NOSE UP  ",
                  "NEW START         ", "KEYS              ",
                  "QUIT              "] :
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

VAL menu.left IS 32 :                -- the page with the keys, in pixels
VAL menu.wide IS 96 :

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
--{{{  the menu as pixels
VAL menu.rows IS 100 :
[2][menu.rows][row.bytes]BYTE menu.dots :      -- like the picture: the even pixels, then the odd ones
--}}}
--{{{  PROC open.menu
PROC open.menu ()
  -- the picture has 160 x 100 large pixels
  SEQ
    tb.menu.start ("FLIGHT", hud.black, hud.white, hud.text)
    SEQ i = 0 FOR SIZE menu.text
      tb.menu.add (menu.text[i], 0, tb.menu.plain)         -- the keys work without the menu, too
    tb.menu.font := tb.font.tiny
    tb.menu.open (2 * row.bytes, menu.rows, 1, 8)
:
--}}}
--{{{  PROC paint.menu
PROC paint.menu ([picture.size]BYTE screen, VAL INT view, VAL BOOL sound, show, mouse, invert)
  VAL views IS ["COCKPIT", "TOWER  ", "BEHIND "] :
  VAL noses IS ["UP  ", "DOWN"] :
  INT y, count :
  SEQ
    tb.menu.set (l.sound, sound)
    tb.menu.set (l.transputers, show)
    tb.menu.set (l.mouse, mouse)
    tb.menu.write (l.view, 5, views[view])
    tb.menu.write (l.nose, 14, noses[INT invert])
    --{{{  only the lines that have changed are painted again
    tb.menu.changed (y, count)
    WHILE count > 0
      SEQ
        SEQ j = y FOR count
          [2 * row.bytes]BYTE line :
          SEQ
            tb.menu.paint (line, 0, j)
            SEQ i = tb.menu.x / 2 FOR tb.menu.wide / 2
              SEQ
                menu.dots[0][j][i] := line[2 * i]
                menu.dots[1][j][i] := line[(2 * i) + 1]
        tb.menu.changed (y, count)
    --}}}
    VAL at IS tb.menu.x / 2 :
    VAL long IS tb.menu.wide / 2 :
    SEQ h = 0 FOR 2
      SEQ j = tb.menu.y FOR tb.menu.high
        [screen FROM (((h * yScreenWide) + j) * row.bytes) + at FOR long] := [menu.dots[h][j] FROM at FOR long]
:
--}}}
--{{{  PROC paint.keys
PROC paint.keys ([picture.size]BYTE screen)
  SEQ
    bar (screen, menu.left - 4, 1, menu.wide + 8, 74, hud.edge)
    bar (screen, menu.left - 2, 2, menu.wide + 4, 72, hud.black)
    text (screen, 72, 4, "KEYS", hud.text)
    SEQ i = 0 FOR SIZE keys.text
      VAL y IS 13 + (i * 6) :
      SEQ
        text (screen, menu.left + 4, y, [keys.text[i] FROM 0 FOR 13], hud.white)
        text (screen, menu.left + 52, y, [keys.text[i] FROM 13 FOR 10], hud.green)
:
--}}}
--{{{  PROC use.menu
PROC use.menu (VAL [n.orders]INT orders, INT page, chosen)
  -- keys and mouse while the menu is open. chosen: a line or -1
  VAL pressed IS orders[o.pressed] :
  VAL place IS orders[o.mouse] :
  INT line :
  SEQ
    chosen := -1
    line := tb.menu.none
    IF
      page = menu.keys
        IF
          (pressed /\ ((key.menu \/ key.back) \/ (key.choose \/ key.click))) <> 0
            page := menu.open
          TRUE
            SKIP
      TRUE
        SEQ
          IF
            place < 0
              SKIP                   -- there is no mouse
            TRUE
              VAL left IS INT ((pressed /\ key.click) <> 0) :
              VAL right IS INT ((orders[o.keys] /\ key.right.button) <> 0) :
              tb.menu.point ((place /\ #FFFF) / 2, (place >> 16) / 2, left + (2 * right), line)
          IF
            line <> tb.menu.none
              SKIP
            (pressed /\ (key.menu \/ key.back)) <> 0
              line := tb.menu.esc
            (pressed /\ key.choose) <> 0
              tb.menu.press (#1C, line)
            (pressed /\ key.dive) <> 0
              tb.menu.press (#48, line)
            (pressed /\ key.climb) <> 0
              tb.menu.press (#50, line)
            TRUE
              SKIP
          IF
            line >= 0
              chosen := line
            line = tb.menu.none
              SKIP
            TRUE
              page := menu.closed
:
--}}}
