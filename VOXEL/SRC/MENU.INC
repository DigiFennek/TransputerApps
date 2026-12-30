-- MENU.INC - the menu over the picture
-- needs VOXEL.INC and TBMENU.INC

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
VAL menu.text IS ["BACK TO FLIGHT   ESC", "SOUND              M", "TRANSPUTERS        T",
                  "ROWS               R", "MOUSE FLIES         ", "PULL FOR            ",
                  "NEW START           ", "KEYS                ",
                  "QUIT                "] :
VAL keys.text IS ["MOUSE        FLIES    ", "LEFT BUTTON  FASTER   ", "RIGHT        SLOWER   ",
                  "W OR UP      DIVE     ", "Y OR DOWN    CLIMB    ", "A S ARROWS   TURN     ",
                  "2            FASTER   ", "1            SLOWER   ", "R            ROWS     ",
                  "T            WHO DRAWS", "M            SOUND    "] :

VAL menu.left IS 32 :                -- the lines, in pixels of 160 x 100
VAL menu.wide IS 96 :
VAL menu.top  IS 16 :
VAL menu.step IS 8 :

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
  -- letters of 3 x 5 pixels: digits, then A to Z
  VAL font IS [#7B6F, #2C97, #73E7, #72CF, #5BC9, #79CF, #79EF, #7249, #7BEF, #7BCF,
               #7BED, #6BAE, #7927, #6B6E, #79A7, #79A4, #796F, #5BED, #7497, #126F,
               #5BAD, #4927, #5FED, #7B6D, #7B6F, #7BE4, #7B79, #7BAD, #79CF, #7492,
               #5B6F, #5B6A, #5BFD, #5AAD, #5A92, #72A7] :
  VAL half.size IS (max.rows >> shift) * row.bytes :
  VAL twice IS 1 - shift :
  SEQ n = 0 FOR SIZE string
    VAL c IS INT string[n] :
    INT bits :
    SEQ
      IF
        c >= (INT 'A')
          bits := font[(c - (INT 'A')) + 10]
        c >= (INT '0')
          bits := font[c - (INT '0')]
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
--{{{  PROC paint.menu
PROC paint.menu ([]BYTE screen, VAL INT shift, page, selected, VAL BOOL sound, show, mouse, invert)
  VAL rows IS ["200", "100"] :
  VAL column IS menu.left + 54 :     -- of the values
  --{{{  PROC box
  PROC box (VAL INT line, VAL BOOL on)
    -- on or off, in front of the text
    VAL size IS 7 :
    VAL half.size IS (max.rows >> shift) * row.bytes :
    VAL twice IS 1 - shift :
    [size]BYTE dots :
    SEQ r = 0 FOR size
      SEQ
        SEQ i = 0 FOR size
          dots[i] := 0(BYTE)
        tb.menu.box (dots, 0, r, 0, 0, size, on, 1, -1)
        SEQ i = 0 FOR size
          VAL px IS (menu.left + 4) + i :
          VAL at IS ((px /\ 1) * half.size) + (px >> 1) :
          IF
            dots[i] = 0(BYTE)
              SKIP
            TRUE
              SEQ j = (((menu.top + (line * menu.step)) + 1) + r) << twice FOR 1 << twice
                screen[at + (j * row.bytes)] := BYTE hud.sight
  :
  --}}}
  SEQ
    paint.bar (screen, shift, menu.left - 4, 4, menu.wide + 8, 87, hud.edge)
    paint.bar (screen, shift, menu.left - 2, 5, menu.wide + 4, 85, hud.back)
    IF
      page = menu.keys
        SEQ
          paint.text (screen, shift, 72, 7, "KEYS", hud.text)
          SEQ i = 0 FOR SIZE keys.text
            VAL y IS 14 + (i * 7) :
            SEQ
              paint.text (screen, shift, menu.left + 4, y, [keys.text[i] FROM 0 FOR 13], hud.sight)
              paint.text (screen, shift, menu.left + 56, y, [keys.text[i] FROM 13 FOR 9], hud.mark)
      TRUE
        SEQ
          paint.text (screen, shift, 70, 8, "VOXEL", hud.text)
          paint.bar (screen, shift, menu.left, menu.top + (selected * menu.step), menu.wide, menu.step + 1, hud.edge)
          SEQ i = 0 FOR SIZE menu.text
            paint.text (screen, shift, menu.left + 14, (menu.top + (i * menu.step)) + 2, menu.text[i], hud.sight)
          paint.text (screen, shift, column, (menu.top + (l.rows * menu.step)) + 2, rows[shift], hud.mark)
          box (l.sound, sound)
          box (l.transputers, show)
          box (l.mouse, mouse)
          IF
            invert
              paint.text (screen, shift, column, (menu.top + (l.nose * menu.step)) + 2, "DIVE", hud.mark)
            TRUE
              paint.text (screen, shift, column, (menu.top + (l.nose * menu.step)) + 2, "CLIMB", hud.mark)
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
