-- MENU.INC - the menu over the picture
-- needs VOXEL.INC, TBFONT.INC and TBMENU.INC

VAL menu.closed IS 0 :
VAL menu.open   IS 1 :
VAL menu.keys   IS 2 :               -- the page with the keys

VAL l.back        IS 0 :
VAL l.sound       IS 1 :
VAL l.transputers IS 2 :
VAL l.rows        IS 3 :
VAL l.mouse       IS 4 :
VAL l.nose        IS 5 :
VAL l.start       IS 6 :
VAL l.keys        IS 7 :
VAL l.quit        IS 8 :
VAL menu.text IS ["BACK TO FLIGHT ESC", "SOUND            M", "TRANSPUTERS      T",
                  "ROWS 100         R", "MOUSE FLIES       ", "PULL FOR CLIMB    ",
                  "NEW START         ", "KEYS              ",
                  "QUIT              "] :
VAL keys.text IS ["MOUSE        FLIES    ", "LEFT BUTTON  FASTER   ", "RIGHT        SLOWER   ",
                  "W OR UP      DIVE     ", "Y OR DOWN    CLIMB    ", "A S ARROWS   TURN     ",
                  "2            FASTER   ", "1            SLOWER   ", "R            ROWS     ",
                  "T            WHO DRAWS", "M            SOUND    "] :

VAL menu.left IS 32 :                -- the page with the keys, in pixels of 160 x 100
VAL menu.wide IS 96 :

--{{{  PROC paint.bar
PROC paint.bar ([]BYTE screen, VAL INT shift, x, y, wide, high, colour)
  -- whole rows, x and wide have to be even. shift = 0: 200 rows
  [row.bytes]BYTE row :
  VAL long IS wide / 2 :
  VAL half.size IS (max.rows >> shift) * row.bytes :
  VAL twice IS 1 - shift :
  SEQ
    SEQ i = 0 FOR long
      row[i] := BYTE colour
    SEQ j = y << twice FOR high << twice
      SEQ half = 0 FOR 2
        [screen FROM ((half * half.size) + (j * row.bytes)) + (x / 2) FOR long] := [row FROM 0 FOR long]
:
--}}}
--{{{  PROC paint.text
PROC paint.text ([]BYTE screen, VAL INT shift, x, y, VAL []BYTE string, VAL INT colour)
  -- the tiny letters of TBFONT
  VAL half.size IS (max.rows >> shift) * row.bytes :
  VAL twice IS 1 - shift :
  SEQ n = 0 FOR SIZE string
    VAL c IS INT string[n] :
    INT bits :
    SEQ
      IF
        c >= (INT 'A')
          bits := tb.letters.tiny[(c - (INT 'A')) + 10]
        c >= (INT '0')
          bits := tb.letters.tiny[c - (INT '0')]
        TRUE
          bits := 0
      SEQ r = 0 FOR 5
        SEQ i = 0 FOR 3
          IF
            ((bits >> (14 - ((r * 3) + i))) /\ 1) <> 0
              VAL px IS (x + (n * 4)) + i :
              VAL at IS ((px /\ 1) * half.size) + (px >> 1) :
              SEQ j = (y + r) << twice FOR 1 << twice
                screen[at + (j * row.bytes)] := BYTE colour
            TRUE
              SKIP
:
--}}}
--{{{  PROC show.stick
PROC show.stick ([]BYTE screen, VAL INT shift, VAL REAL32 x, y)
  -- where the mouse holds the stick. x to the right, y pulled
  VAL half.size IS (max.rows >> shift) * row.bytes :
  VAL twice IS 1 - shift :
  --{{{  PROC dots
  PROC dots (VAL INT left, top, wide, high, colour)
    SEQ j = top << twice FOR high << twice
      SEQ i = left FOR wide
        screen[(((i /\ 1) * half.size) + (j * row.bytes)) + (i >> 1)] := BYTE colour
  :
  --}}}
  SEQ
    dots (143, 76, 15, 1, hud.edge)
    dots (143, 90, 15, 1, hud.edge)
    dots (143, 77, 1, 13, hud.edge)
    dots (157, 77, 1, 13, hud.edge)
    dots (149 + (INT ROUND (x * 5.0(REAL32))), 82 + (INT ROUND (y * 5.0(REAL32))), 2, 2, hud.sight)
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
    tb.menu.start ("VOXEL", hud.back, hud.sight, hud.text)
    SEQ i = 0 FOR SIZE menu.text
      tb.menu.add (menu.text[i], 0, tb.menu.plain)         -- the keys work without the menu, too
    tb.menu.font := tb.font.tiny
    tb.menu.open (2 * row.bytes, menu.rows, 1, 8)
:
--}}}
--{{{  PROC paint.menu
PROC paint.menu ([]BYTE screen, VAL INT shift, VAL BOOL sound, show, mouse, invert)
  VAL rows IS ["200", "100"] :
  VAL noses IS ["CLIMB", "DIVE "] :
  INT y, count :
  SEQ
    tb.menu.set (l.sound, sound)
    tb.menu.set (l.transputers, show)
    tb.menu.set (l.mouse, mouse)
    tb.menu.write (l.rows, 5, rows[shift])
    tb.menu.write (l.nose, 9, noses[INT invert])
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
    VAL half.size IS (max.rows >> shift) * row.bytes :
    VAL twice IS 1 - shift :
    SEQ h = 0 FOR 2
      SEQ j = tb.menu.y << twice FOR tb.menu.high << twice
        [screen FROM ((h * half.size) + (j * row.bytes)) + at FOR long] := [menu.dots[h][j >> twice] FROM at FOR long]
:
--}}}
--{{{  PROC paint.keys
PROC paint.keys ([]BYTE screen, VAL INT shift)
  SEQ
    paint.bar (screen, shift, menu.left - 4, 4, menu.wide + 8, 91, hud.edge)
    paint.bar (screen, shift, menu.left - 2, 5, menu.wide + 4, 89, hud.back)
    paint.text (screen, shift, 72, 7, "KEYS", hud.text)
    SEQ i = 0 FOR SIZE keys.text
      VAL y IS 14 + (i * 7) :
      SEQ
        paint.text (screen, shift, menu.left + 4, y, [keys.text[i] FROM 0 FOR 13], hud.sight)
        paint.text (screen, shift, menu.left + 56, y, [keys.text[i] FROM 13 FOR 9], hud.mark)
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
