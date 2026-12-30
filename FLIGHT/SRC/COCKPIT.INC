-- COCKPIT.INC - instruments and messages
-- needs GRAPHICS.INC and FLYER.INC

--{{{  font 3 x 5: digits, then A to Z
VAL font IS [#7B6F, #2C97, #73E7, #72CF, #5BC9, #79CF, #79EF, #7249, #7BEF, #7BCF,
               #7BED, #6BAE, #7927, #6B6E, #79A7, #79A4, #796F, #5BED, #7497, #126F,
               #5BAD, #4927, #5FED, #7B6D, #7B6F, #7BE4, #7B79, #7BAD, #79CF, #7492,
               #5B6F, #5B6A, #5BFD, #5AAD, #5A92, #72A7] :
--}}}

--{{{  PROC plot
PROC plot ([picture.size]BYTE screen, VAL INT x, y, colour)
  screen[((x /\ 1) * (yScreenWide * row.bytes)) + ((y * row.bytes) + (x >> 1))] := BYTE colour
:
--}}}
--{{{  PROC area
PROC area ([picture.size]BYTE screen, VAL INT x, y, wide, high, colour)
  SEQ j = y FOR high
    SEQ i = x FOR wide
      plot (screen, i, j, colour)
:
--}}}
--{{{  PROC char
PROC char ([picture.size]BYTE screen, VAL INT x, y, code, size, colour)
  SEQ r = 0 FOR 5
    VAL bits IS (font[code] >> ((4 - r) * 3)) /\ 7 :
    SEQ i = 0 FOR 3
      IF
        ((bits >> (2 - i)) /\ 1) <> 0
          area (screen, x + (i * size), y + (r * size), size, size, colour)
        TRUE
          SKIP
:
--}}}
--{{{  PROC text
PROC text ([picture.size]BYTE screen, VAL INT x, y, VAL []BYTE string, VAL INT colour)
  SEQ i = 0 FOR SIZE string
    VAL c IS INT string[i] :
    IF
      c >= (INT 'A')
        char (screen, x + (i * 4), y, (c - (INT 'A')) + 10, 1, colour)
      c >= (INT '0')
        char (screen, x + (i * 4), y, c - (INT '0'), 1, colour)
      TRUE
        SKIP
:
--}}}
--{{{  PROC number
PROC number ([picture.size]BYTE screen, VAL INT x, y, digits, value, size, colour)
  INT v :
  SEQ
    IF
      value < 0
        v := 0
      TRUE
        v := value
    SEQ i = 0 FOR digits
      SEQ
        char (screen, x + (((digits - 1) - i) * (4 * size)), y, v \ 10, size, colour)
        v := v / 10
:
--}}}
--{{{  PROC title
PROC title ([picture.size]BYTE screen, VAL INT y, VAL []BYTE string, VAL INT colour)
  -- centred in the view, with a shadow
  VAL x IS xCentre - ((SIZE string) * 2) :
  SEQ
    text (screen, x + 1, y + 1, string, hud.black)
    text (screen, x, y, string, colour)
:
--}}}
--{{{  PROC init.panel
PROC init.panel ([picture.size]BYTE panel)
  -- everything that never changes
  SEQ
    area (panel, 0, viewRows, xScreenWide, yScreenWide - viewRows, hud.panel)
    area (panel, 0, viewRows, xScreenWide, 1, hud.edge)
    SEQ i = 0 FOR 4
      VAL well IS [[3, 28], [35, 24], [98, 17], [119, 37]] :
      SEQ
        area (panel, well[i][0], 79, well[i][1], 19, hud.edge)
        area (panel, well[i][0], 79, well[i][1] - 1, 18, hud.dark)
        area (panel, well[i][0] + 1, 80, well[i][1] - 2, 17, hud.black)
    area (panel, 62, 78, 3, 21, hud.black)             -- climb
    plot (panel, 61, 88, hud.white)
    text (panel, 6, 81, "KMH", hud.text)
    text (panel, 38, 81, "POWER", hud.text)
    text (panel, 101, 81, "HDG", hud.text)
    text (panel, 122, 81, "ALT M", hud.text)
:
--}}}
--{{{  PROC show.stick
PROC show.stick ([picture.size]BYTE screen, VAL REAL32 x, y)
  -- where the mouse holds the stick. x to the right, y pulled
  VAL i IS INT ROUND (x * 6.0(REAL32)) :
  VAL j IS INT ROUND (y * 6.0(REAL32)) :
  SEQ
    area (screen, 143, 59, 15, 1, hud.edge)
    area (screen, 143, 73, 15, 1, hud.edge)
    area (screen, 143, 59, 1, 15, hud.edge)
    area (screen, 157, 59, 1, 15, hud.edge)
    plot (screen, 150, 66, hud.edge)
    area (screen, 149 + i, 66 + j, 2, 1, hud.white)
    area (screen, 149 + i, 65 + j, 2, 1, hud.white)
:
--}}}
--{{{  PROC cockpit
PROC cockpit ([picture.size]BYTE screen, VAL [picture.size]BYTE panel, VAL REAL32 speed, high, heading,
              nose, sr, cr, climb, throttle, VAL INT fps, message, VAL BOOL show, VAL INT cpu.ms)
  SEQ
    --{{{  panel
    SEQ half = 0 FOR 2
      VAL from IS ((half * yScreenWide) + viewRows) * row.bytes :
      VAL long IS (yScreenWide - viewRows) * row.bytes :
      [screen FROM from FOR long] := [panel FROM from FOR long]
    --}}}
    number (screen, 5, 87, 3, INT ROUND (speed * 3.6(REAL32)), 2, hud.white)
    number (screen, 122, 87, 4, INT ROUND high, 2, hud.white)
    number (screen, 101, 89, 3, (INT TRUNC (heading * 57.29578(REAL32))) \ 360, 1, hud.white)
    --{{{  frames per second or milliseconds
    IF
      show
        number (screen, 144, 81, 3, cpu.ms, 1, hud.red)
      TRUE
        number (screen, 148, 81, 2, fps, 1, hud.green)
    --}}}
    --{{{  power
    VAL n IS INT ROUND (throttle * 20.0(REAL32)) :
    SEQ i = 0 FOR 20
      IF
        i < n
          area (screen, 37 + i, 94 - (i >> 1), 1, (i >> 1) + 2, hud.green)
        TRUE
          plot (screen, 37 + i, 95, hud.edge)
    --}}}
    --{{{  climb: one pixel for each metre per second
    INT c :
    SEQ
      c := INT ROUND climb
      IF
        c > 9
          c := 9
        c < (-9)
          c := -9
        TRUE
          SKIP
      IF
        c >= 0
          area (screen, 62, 88 - c, 3, c + 1, hud.white)
        TRUE
          area (screen, 62, 88, 3, 1 - c, hud.red)
    --}}}
    --{{{  artificial horizon
    VAL s IS INT ROUND (sr * 256.0(REAL32)) :
    VAL c IS INT ROUND (cr * 256.0(REAL32)) :
    VAL p IS INT ROUND (nose * 6000.0(REAL32)) :
    VAL half IS [3, 5, 7, 8, 8, 9, 9, 10, 10, 10, 10, 10, 10, 10, 9, 9, 8, 8, 7, 5, 3] :
    SEQ j = 0 FOR 21
      VAL y IS j - 10 :
      VAL w IS half[j] :
      INT v :
      SEQ
        v := ((y * c) - (w * s)) - p
        SEQ i = 80 - w FOR (2 * w) + 1
          SEQ
            IF
              v > 128
                plot (screen, i, 88 + y, hud.brown)
              v < (-128)
                plot (screen, i, 88 + y, hud.blue)
              TRUE
                plot (screen, i, 88 + y, hud.white)
            v := v + s
    area (screen, 74, 88, 4, 1, hud.text)
    area (screen, 83, 88, 4, 1, hud.text)
    plot (screen, 80, 88, hud.text)
    --}}}
    --{{{  message
    CASE message
      m.ready
        SEQ
          title (screen, 8, "PRESS 2 FOR POWER", hud.text)
          title (screen, 17, "ESC FOR MENU", hud.white)
      m.pull
        title (screen, 8, "PULL UP", hud.text)
      m.stall
        title (screen, 8, "STALL", hud.red)
      m.landed
        title (screen, 8, "WELCOME BACK", hud.green)
      m.crash
        title (screen, 8, "CRASH", hud.red)
      m.temple
        title (screen, 8, "SEULEN BONUS", hud.text)
      m.back
        title (screen, 8, "TURN BACK", hud.text)
      ELSE
        SKIP
    --}}}
:
--}}}
