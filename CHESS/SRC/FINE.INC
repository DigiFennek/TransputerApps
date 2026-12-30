-- FINE.INC - draws the picture in 640 x 480, a part of PAINTER.OCC. Needs FINEPICS.OCC
--
-- The game thinks in the old picture of 320 x 200 pixels: places of the texts, squares and
-- lines of the menus. Here they get their places in the big picture, see fine.logical

--{{{  colours in fine.palette
VAL f.white  IS 0 :                  -- 13 tones
VAL f.black  IS 13 :
VAL f.wood   IS 26 :                 -- light, dark, last, chosen: 6 tones, 6 in light shadow, 6 in shadow
VAL f.other  IS 134 :                -- p.cursor and all that follow it
VAL f.mixed  IS 147 :                -- between ink and paper, for the edges of the letters
--}}}
--{{{  places
VAL f.side   IS 56 :                 -- a square
VAL f.edge   IS 16 :                 -- left of the board and above it
VAL f.board  IS 8 * f.side :
VAL f.panel  IS 479 :                -- texts begin here, 20 letters
--}}}

[640]BYTE f.row :
[(6 * 64) * 128]BYTE f.planks :         -- the wood in its six colours, wide enough for any place
[6 * (f.side * f.side)]BYTE f.pieces :
[6 * f.side][2]INT f.span :          -- first pixel of a row, and the one after the last
[fine.letters]INT f.font :
BOOL f.turned :

--{{{  INT FUNCTION f.x, f.y
INT FUNCTION f.x (VAL INT x) IS f.edge + ((((x - 4) * 7) + 2) / 3) :
INT FUNCTION f.y (VAL INT y) IS f.edge + ((((y - 4) * 7) + 2) / 3) :
--}}}
--{{{  INT FUNCTION f.colour
INT FUNCTION f.colour (VAL INT colour)
  INT c :
  VALOF
    IF
      colour >= p.cursor
        c := f.other + (colour - p.cursor)
      TRUE
        c := f.black
    RESULT c
:
--}}}
--{{{  PROC f.area
PROC f.area (VAL INT x, y, wide, high, colour)
  -- colour: from PANEL.INC
  VAL BYTE c IS BYTE (f.colour (colour)) :
  SEQ
    touch (x, y, wide, high)
    SEQ i = 0 FOR wide
      f.row[i] := c
    SEQ j = y FOR high
      [picture FROM (j * x.size) + x FOR wide] := [f.row FROM 0 FOR wide]
:
--}}}
--{{{  PROC f.text
PROC f.text (VAL INT x, y, colour, paper, VAL []BYTE string)
  -- 8 x 16 pixels for each character
  INT ink, back :
  [4]BYTE tone :
  SEQ
    f.area (x, y, (SIZE string) * 8, 16, paper)
    --{{{  colours of the edges
    IF
      colour = p.text
        ink := 0
      colour = p.gold
        ink := 1
      colour = p.dim
        ink := 2
      TRUE
        ink := 3
    IF
      paper = p.panel
        back := 0
      paper = p.edge
        back := 1
      TRUE
        back := 2 + (paper - (p.cell + 1))
    tone[0] := BYTE (f.colour (paper))
    tone[1] := BYTE (f.mixed + (2 * ((ink * 5) + back)))
    tone[2] := BYTE ((f.mixed + 1) + (2 * ((ink * 5) + back)))
    tone[3] := BYTE (f.colour (colour))
    --}}}
    SEQ i = 0 FOR SIZE string
      INT c :
      SEQ
        letter.of (string[i], c)
        IF
          c < 0
            SKIP
          TRUE
            SEQ r = 0 FOR 16
              VAL at IS (((y + r) * x.size) + x) + (i * 8) :
              INT bits :
              SEQ
                bits := (f.font[(c * 8) + (r >> 1)] >> ((r /\ 1) << 4)) /\ #FFFF
                IF
                  bits = 0
                    SKIP
                  TRUE
                    SEQ b = 0 FOR 8
                      SEQ
                        picture[(at + 7) - b] := tone[bits /\ 3]
                        bits := bits >> 2
:
--}}}
--{{{  PROC f.square
PROC f.square (VAL INT n)
  VAL col IS n /\ 7 :
  VAL row IS n >> 3 :
  VAL x IS f.edge + (col * f.side) :
  VAL y IS f.edge + (row * f.side) :
  VAL mark IS INT marks[n] :
  VAL odd IS (col + row) /\ 1 :
  VAL code IS INT pieces[n] :
  INT wood :
  SEQ
    IF
      (mark /\ k.chosen) <> 0
        wood := 4 + odd
      (mark /\ k.last) <> 0
        wood := 2 + odd
      TRUE
        wood := odd
    touch (x, y, f.side, f.side)
    --{{{  wood
    SEQ j = 0 FOR f.side
      VAL from IS (((wood << 6) + ((j + (n * 41)) /\ 63)) << 7) + ((n * 23) /\ 63) :
      [picture FROM ((y + j) * x.size) + x FOR f.side] := [f.planks FROM from FOR f.side]
    --}}}
    IF
      (code = 0) OR (n = dragged)
        SKIP
      TRUE
        --{{{  piece and shadow
        VAL kind IS (code /\ 7) - 1 :
        VAL ramp IS (f.white + ((code >> 3) * f.black)) - 1 :
        SEQ j = 0 FOR f.side
          VAL a IS f.span[(kind * f.side) + j][0] :
          VAL wide IS f.span[(kind * f.side) + j][1] - a :
          IF
            wide = 0
              SKIP
            TRUE
              VAL shape IS [f.pieces FROM (((kind * f.side) + j) * f.side) + a FOR wide] :
              on IS [picture FROM (((y + j) * x.size) + x) + a FOR wide] :
              SEQ i = 0 FOR wide
                VAL tone IS INT shape[i] :
                IF
                  tone = 0
                    SKIP
                  tone < 14
                    on[i] := BYTE (ramp + tone)
                  TRUE
                    on[i] := BYTE ((INT on[i]) + ((tone - 13) * 6))
        --}}}
    --{{{  frames
    INT frame :
    SEQ
      frame := 0
      IF
        (mark /\ k.cursor) <> 0
          frame := p.cursor
        (mark /\ k.idea) <> 0
          frame := p.gold
        (mark /\ k.check) <> 0
          frame := p.check
        TRUE
          SKIP
      IF
        frame <> 0
          SEQ
            f.area (x, y, f.side, 3, frame)
            f.area (x, (y + f.side) - 3, f.side, 3, frame)
            f.area (x, y, 3, f.side, frame)
            f.area ((x + f.side) - 3, y, 3, f.side, frame)
        TRUE
          SKIP
    IF
      (mark /\ k.target) = 0
        SKIP
      code = 0
        --{{{  a dot
        VAL half IS [2, 4, 5, 6, 6, 7, 7, 7, 7, 6, 6, 5, 4, 2] :
        SEQ j = 0 FOR SIZE half
          f.area ((x + 28) - half[j], (y + 21) + j, 2 * half[j], 1, p.target)
        --}}}
      TRUE
        --{{{  the four corners
        SEQ j = 0 FOR 11
          SEQ
            f.area (x + 3, (y + 3) + j, 11 - j, 1, p.target)
            f.area ((x + 42) + j, (y + 3) + j, 11 - j, 1, p.target)
            f.area (x + 3, (y + 52) - j, 11 - j, 1, p.target)
            f.area ((x + 42) + j, (y + 52) - j, 11 - j, 1, p.target)
        --}}}
    --}}}
:
--}}}
--{{{  PROC f.lift
PROC f.lift (VAL INT code)
  -- the picture of a piece for the pointer, without its shadow
  VAL kind IS (code /\ 7) - 1 :
  VAL ramp IS (f.white + ((code >> 3) * f.black)) - 1 :
  SEQ i = 0 FOR f.side * f.side
    VAL tone IS INT f.pieces[(kind * (f.side * f.side)) + i] :
    IF
      (tone = 0) OR (tone >= 14)
        carried[i] := #FF(BYTE)
      TRUE
        carried[i] := BYTE (ramp + tone)
:
--}}}
--{{{  PROC f.labels
PROC f.labels ()
  -- A .. H and 1 .. 8 at the edge of the board
  SEQ i = 0 FOR 8
    [1]BYTE file, rank :
    SEQ
      IF
        f.turned
          SEQ
            file[0] := BYTE ((INT 'H') - i)
            rank[0] := BYTE ((INT '1') + i)
        TRUE
          SEQ
            file[0] := BYTE ((INT 'A') + i)
            rank[0] := BYTE ((INT '8') - i)
      f.text ((f.edge + 24) + (i * f.side), f.edge + f.board, p.dim, p.edge, file)
      f.text (4, (f.edge + 20) + (i * f.side), p.dim, p.edge, rank)
:
--}}}
--{{{  PROC f.help.line
PROC f.help.line (VAL INT i, paper)
  VAL y IS f.y (help.top + (i * help.step)) :
  SEQ
    f.area (f.x (help.left), y, 396, 21, paper)
    f.text (54, y + 3, p.gold, paper, help.keys[i])
    f.text (166, y + 3, p.text, paper, help.what[i])
:
--}}}
--{{{  PROC f.help
PROC f.help ()
  SEQ
    f.area (30, 26, 420, 428, p.gold)
    f.area (32, 28, 416, 424, p.panel)
    f.text (54, 38, p.gold, p.panel, "TRANSPUTER CHESS")
    f.text (54, 324, p.dim, p.panel, "ENTER MAKES THE BOX MOVE NOW")
    SEQ i = 0 FOR SIZE help.colour
      SEQ
        f.area (54, 353 + (i * 22), 72, 16, (p.cell + 1) + i)
        f.text (142, 353 + (i * 22), p.text, p.panel, help.colour[i])
    f.text (54, 424, p.dim, p.panel, "MASTER = LOAD IN PERCENT")
:
--}}}
--{{{  PROC f.question
PROC f.question (VAL [20]BYTE string)
  SEQ
    f.area (77, 170, 328, 140, p.gold)
    f.area (79, 172, 324, 136, p.panel)
    f.text (100, 188, p.text, p.panel, string)
:
--}}}
--{{{  PROC f.question.line
PROC f.question.line (VAL INT i, paper)
  VAL y IS f.y (ask.top + (i * ask.step)) :
  SEQ
    f.area (f.x (ask.left), y, 308, f.y (ask.top + ((i + 1) * ask.step)) - y, paper)
    f.text (100, y + 7, p.gold, paper, ask.keys[i])
    f.text (188, y + 7, p.text, paper, ask.what[i])
:
--}}}
--{{{  PROC f.icon
PROC f.icon (VAL INT paper, ink)
  SEQ
    f.area (618, 5, 19, 23, paper)
    SEQ i = 0 FOR 3
      f.area (621, 9 + (i * 6), 13, 2, ink)
:
--}}}
--{{{  PROC f.cell
PROC f.cell (VAL INT x, y, wide, high, kind, VAL [4]BYTE name)
  SEQ
    f.area (x, y, wide - 2, high - 2, p.cell + kind)
    IF
      columns > 3
        SKIP                         -- only the colour
      kind = 0
        f.area (x + 22, (y + (high / 2)) - 2, 8, 2, p.edge)
      TRUE
        f.text (x + 9, y + 4, p.ink, p.cell + kind, name)
:
--}}}
