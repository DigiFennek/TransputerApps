-- FINE.INC - draws the picture in 640 x 480, a part of PAINTER.OCC. Needs FINEPICS.OCC
--
-- The game thinks in a coarse grid of 320 x 200: places of the texts, squares and lines of the
-- menus. Here they get their places in the picture. The way back is logical in SCREEN.INC

--{{{  colours in fine.palette
VAL f.white  IS 0 :                  -- 13 tones
VAL f.black  IS 13 :
VAL f.wood   IS 26 :                 -- light, dark, last move, chosen: 6 tones, 6 in light shadow, 6 in shadow
VAL f.other  IS 134 :                -- p.cursor and all that follow it
VAL f.mixed  IS 147 :                -- between ink and paper, for the edges of the letters
VAL f.groove IS 187 :                -- edge of the line of the last move, like f.wood: light, dark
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
INT FUNCTION f.colour (VAL INT colour) IS f.other + colour :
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
--{{{  the last move: a line of brass in the wood
-- It begins with a point and ends in a ring around the piece. Point and
-- ring are lists of pixels, made once. The line has a span for each row of the board
VAL way.point  IS 6 :                -- radius at the beginning
VAL way.ring   IS 25 :               -- radius at the end
VAL way.near   IS 6 :                -- nothing is farther from the middle of the line
VAL way.most   IS 1100 :             -- pixels in a list

INT way.from, way.to :               -- squares, -1: there is no line
INT way.x, way.y :                   -- middle of the first square
INT way.dx, way.dy :                 -- from there to the middle of the other one
INT way.sum, way.long :              -- length * length, length * 8
INT way.top, way.end :               -- rows with a span
[f.board][2]INT way.span :           -- first pixel of a row, and the one after the last
[64]BOOL way.here :                  -- squares it touches
[2][way.most]INT way.list :          -- point, ring: place in the picture from the corner of the
                                     -- square, * 2, + 1: metal, otherwise its dark edge
[2]INT way.many :

--{{{  PROC f.way.start
PROC f.way.start ()
  SEQ
    way.from := -1
    way.to := -1
    way.top := 0
    way.end := 0
    SEQ i = 0 FOR 64
      way.here[i] := FALSE
    --{{{  point and ring
    way.many[0] := 0
    way.many[1] := 0
    SEQ j = 0 FOR f.side
      SEQ i = 0 FOR f.side
        -- in half pixels, from the middle of the pixel to the middle of the square
        VAL x IS ((2 * i) + 1) - f.side :
        VAL y IS ((2 * j) + 1) - f.side :
        VAL far IS (x * x) + (y * y) :
        INT list, metal :
        SEQ
          list := -1
          metal := 0
          IF
            far < (4 * ((way.point + 1) * (way.point + 1)))
              SEQ
                list := 0
                IF
                  far < (4 * (way.point * way.point))
                    metal := 1
                  TRUE
                    SKIP
            (far > (4 * ((way.ring - 3) * (way.ring - 3)))) AND (far < (4 * ((way.ring + 1) * (way.ring + 1))))
              SEQ
                list := 1
                IF
                  (far > (4 * ((way.ring - 2) * (way.ring - 2)))) AND (far < (4 * (way.ring * way.ring)))
                    metal := 1
                  TRUE
                    SKIP
            TRUE
              SKIP
          IF
            (list < 0) OR (way.many[list /\ 1] = way.most)
              SKIP
            TRUE
              SEQ
                way.list[list][way.many[list]] := (((j * x.size) + i) * 2) + metal
                way.many[list] := way.many[list] + 1
    --}}}
:
--}}}
--{{{  PROC f.way.measure
PROC f.way.measure (VAL INT from, to)
  INT x0, x1, reach, bit :
  SEQ
    way.x := (f.edge + (f.side / 2)) + ((from /\ 7) * f.side)
    way.y := (f.edge + (f.side / 2)) + ((from >> 3) * f.side)
    way.dx := ((to /\ 7) - (from /\ 7)) * f.side
    way.dy := ((to >> 3) - (from >> 3)) * f.side
    way.sum := (way.dx * way.dx) + (way.dy * way.dy)
    --{{{  square root
    way.long := 0
    bit := 4096
    WHILE bit > 0
      INT try :
      SEQ
        try := way.long + bit
        IF
          (try * try) <= (way.sum * 64)
            way.long := try
          TRUE
            SKIP
        bit := bit >> 1
    --}}}
    --{{{  spans
    x0 := way.x
    x1 := way.x + way.dx
    IF
      x0 > x1
        SEQ
          x1 := x0
          x0 := way.x + way.dx
      TRUE
        SKIP
    way.top := way.y - f.edge
    way.end := way.top + way.dy
    IF
      way.dy = 0
        SEQ
          way.top := way.top - way.near
          way.end := way.end + way.near
          SEQ r = way.top FOR way.end - way.top
            SEQ
              way.span[r][0] := x0
              way.span[r][1] := x1
      TRUE
        SEQ
          IF
            way.dy < 0
              SEQ
                way.end := way.top
                way.top := way.top + way.dy
            TRUE
              SKIP
          -- how far it reaches to both sides in a row
          reach := ((way.near * way.long) / (8 * (way.end - way.top))) + 1
          SEQ r = way.top FOR way.end - way.top
            INT x, a, b :
            SEQ
              x := way.x + ((((r + f.edge) - way.y) * way.dx) / way.dy)
              a := x - reach
              b := x + reach
              IF
                a < (x0 - way.near)
                  a := x0 - way.near
                TRUE
                  SKIP
              IF
                b > (x1 + way.near)
                  b := x1 + way.near
                TRUE
                  SKIP
              way.span[r][0] := a
              way.span[r][1] := b
    --}}}
    --{{{  squares
    way.here[from] := TRUE
    way.here[to] := TRUE
    SEQ r = way.top FOR way.end - way.top
      VAL row IS (r / f.side) * 8 :
      VAL a IS (way.span[r][0] - f.edge) / f.side :
      VAL b IS ((way.span[r][1] - 1) - f.edge) / f.side :
      SEQ c = a FOR (b - a) + 1
        way.here[row + c] := TRUE
    --}}}
:
--}}}
--{{{  PROC f.way.touch
PROC f.way.touch ()
  SEQ r = way.top FOR way.end - way.top
    touch (way.span[r][0], f.edge + r, way.span[r][1] - way.span[r][0], 1)
:
--}}}
--{{{  PROC f.way.new
PROC f.way.new (VAL [64]BYTE marks, VAL BOOL covered, [64]BOOL again)
  -- marks: the new ones. again: these squares have to be painted again
  INT from, to :
  SEQ
    from := -1
    to := -1
    SEQ i = 0 FOR 64
      VAL mark IS INT marks[i] :
      SEQ
        again[i] := FALSE
        IF
          (mark /\ (k.from \/ k.last)) = 0
            SKIP
          (mark /\ k.from) <> 0
            from := i
          TRUE
            to := i
    IF
      (from = way.from) AND (to = way.to)
        SKIP
      TRUE
        SEQ
          again := way.here
          IF
            covered
              SKIP
            TRUE
              f.way.touch ()
          SEQ i = 0 FOR 64
            way.here[i] := FALSE
          way.top := 0
          way.end := 0
          way.from := from
          way.to := to
          IF
            (from < 0) OR (to < 0)
              SKIP
            TRUE
              SEQ
                f.way.measure (from, to)
                SEQ i = 0 FOR 64
                  again[i] := again[i] OR way.here[i]
                IF
                  covered
                    SKIP
                  TRUE
                    f.way.touch ()
:
--}}}
--{{{  PROC f.way.paint
PROC f.way.paint (VAL INT n, x, y, odd, wood)
  -- its part in square n at (x, y). wood: what is there now, see f.wood
  VAL now   IS f.wood + (wood * 18) :
  VAL brass IS (f.wood + ((2 + odd) * 18)) - now :
  VAL edge  IS (f.groove + (odd * 18)) - now :
  INT top, end :
  SEQ
    --{{{  point and ring
    INT list :
    SEQ
      list := -1
      IF
        n = way.from
          list := 0
        n = way.to
          list := 1
        TRUE
          SKIP
      IF
        list < 0
          SKIP
        TRUE
          VAL corner IS (y * x.size) + x :
          SEQ i = 0 FOR way.many[list]
            VAL pixel IS way.list[list][i] :
            BYTE on IS picture[corner + (pixel >> 1)] :
            IF
              (pixel /\ 1) = 0
                on := BYTE ((INT on) + edge)
              TRUE
                on := BYTE ((INT on) + brass)
    --}}}
    --{{{  rows of the line in this square
    top := y - f.edge
    end := top + f.side
    IF
      top < way.top
        top := way.top
      TRUE
        SKIP
    IF
      end > way.end
        end := way.end
      TRUE
        SKIP
    IF
      end < top
        end := top
      TRUE
        SKIP
    --}}}
    SEQ r = top FOR end - top
      INT a, b :
      SEQ
        a := way.span[r][0]
        b := way.span[r][1]
        IF
          a < x
            a := x
          TRUE
            SKIP
        IF
          b > (x + f.side)
            b := x + f.side
          TRUE
            SKIP
        IF
          a >= b
            SKIP
          TRUE
            --{{{  from pixel to pixel
            on IS [picture FROM ((r + f.edge) * x.size) + a FOR b - a] :
            -- half pixels, from the middle of a pixel to the beginning of the line
            VAL px IS (2 * (a - way.x)) + 1 :
            VAL py IS (2 * ((r + f.edge) - way.y)) + 1 :
            -- along: where on the line, times its length. It begins in the point, ends in the ring
            VAL first IS (5 * way.long) / 4 :
            VAL last  IS (2 * way.sum) - (6 * way.long) :
            -- 1/8192 pixels
            VAL wide IS 13000 :            -- half of the metal
            VAL step IS ((2 * 32768) * way.dy) / way.long :
            INT along, side :
            SEQ
              along := (px * way.dx) + (py * way.dy)
              side := (((px * way.dy) - (py * way.dx)) * 32768) / way.long
              SEQ i = 0 FOR b - a
                SEQ
                  IF
                    (along < first) OR (along > last)
                      SKIP
                    TRUE
                      INT far :
                      SEQ
                        far := side
                        IF
                          far < 0
                            far := -far
                          TRUE
                            SKIP
                        IF
                          far > (wide + 8192)
                            SKIP
                          TRUE
                            --{{{  metal or edge, but the metal of point and ring stays
                            INT old :
                            SEQ
                              old := INT on[i]
                              IF
                                (old >= now) AND (old < (now + 18))
                                  IF
                                    far <= wide
                                      on[i] := BYTE (old + brass)
                                    TRUE
                                      on[i] := BYTE (old + edge)
                                (far <= wide) AND (old >= f.groove)
                                  on[i] := BYTE (old + (brass - edge))
                                TRUE
                                  SKIP
                            --}}}
                  along := along + (2 * way.dx)
                  side := side + step
            --}}}
:
--}}}
--}}}
--{{{  PROC f.paint
PROC f.paint (VAL INT n)
  -- a square, without touch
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
      TRUE
        wood := odd
    --{{{  wood
    SEQ j = 0 FOR f.side
      VAL from IS (((wood << 6) + ((j + (n * 41)) /\ 63)) << 7) + ((n * 23) /\ 63) :
      [picture FROM ((y + j) * x.size) + x FOR f.side] := [f.planks FROM from FOR f.side]
    --}}}
    IF
      way.here[n]
        f.way.paint (n, x, y, odd, wood)
      TRUE
        SKIP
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
      frame := -1                    -- none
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
        frame >= 0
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
--{{{  PROC f.square
PROC f.square (VAL INT n)
  SEQ
    touch (f.edge + ((n /\ 7) * f.side), f.edge + ((n >> 3) * f.side), f.side, f.side)
    f.paint (n)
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
    f.text (54, 338, p.dim, p.panel, "ENTER MAKES THE BOX MOVE NOW")
    SEQ i = 0 FOR SIZE help.colour
      SEQ
        f.area (54, 360 + (i * 21), 72, 16, (p.cell + 1) + i)
        f.text (142, 360 + (i * 21), p.text, p.panel, help.colour[i])
    f.text (54, 428, p.dim, p.panel, "MASTER = LOAD IN PERCENT")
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
PROC f.question.line (VAL INT i, paper, VAL []BYTE string.key, string.what)
  VAL y IS f.y (ask.top + (i * ask.step)) :
  SEQ
    f.area (f.x (ask.left), y, 308, f.y (ask.top + ((i + 1) * ask.step)) - y, paper)
    f.text (100, y + 7, p.gold, paper, string.key)
    f.text (188, y + 7, p.text, paper, string.what)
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
