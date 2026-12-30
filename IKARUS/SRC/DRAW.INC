-- DRAW.INC - GRAPHICS.C and TEXTURE.C for one worker
-- needs PROTOCOL.INC
--
-- A worker only has every n-th line of the picture. For each shape it goes along the edges
-- like the original, but it jumps from one of its lines to the next. The pixels are the same.

--{{{  store
VAL pool.words IS 19456 :            -- 76 KB: with this the program fits into 128 KB
[pool.words]INT pool :
INT pool.base :                      -- its address
INT workers, me, lines :             -- lines: how many I have
INT shares :                         -- the scenery is split into so many parts
[high + 2]INT next.mine :            -- the first of my lines that is not above this one
[high]INT line.at :                  -- address of my lines
[texture.max][3]INT texture :        -- address, width, height. Width 0: not there
[4]INT ink :
INT ink.at, ink.colour :
--}}}
--{{{  PROC address.of
PROC address.of (VAL []INT words, INT address)
  ASM
    LDL words
    LDL address
    STNL 0
:
--}}}
--{{{  PROC move
PROC move (VAL INT from, to, bytes)
  -- addresses
  ASM
    LDL from
    LDL to
    LDL bytes
    MOVE
:
--}}}
--{{{  PROC start.drawing
PROC start.drawing (VAL INT number, count)
  -- I am this one of so many
  SEQ
    address.of (pool, pool.base)
    address.of (ink, ink.at)
    ink.colour := -1
    workers := count
    me := number
    lines := 0
    SEQ y = 0 FOR high
      line.at[y] := 0
    INT y :
    SEQ
      y := me
      WHILE y < high
        SEQ
          line.at[y] := pool.base PLUS (lines * wide)
          lines := lines + 1
          y := y + workers
    INT next :
    SEQ
      next := 10000
      next.mine[high] := next
      next.mine[high + 1] := next
      SEQ i = 1 FOR high
        VAL y IS high - i :
        SEQ
          IF
            (y \ workers) = me
              next := y
            TRUE
              SKIP
          next.mine[y] := next
    SEQ i = 0 FOR texture.max
      texture[i][1] := 0
:
--}}}
--{{{  PROC span
PROC span (VAL INT a, b, y, colour)
  -- scanLine: from a to b or from b to a. y is one of my lines
  INT x, size :
  SEQ
    x := a
    size := (b - a) + 1
    IF
      size <= 0
        SEQ
          x := b
          size := 2 - size
      TRUE
        SKIP
    IF
      x < 0
        SEQ
          size := size + x
          x := 0
      TRUE
        SKIP
    IF
      (x + size) > wide
        size := wide - x
      TRUE
        SKIP
    IF
      size <= 0
        SKIP
      (colour < #100) OR (((colour /\ #100) = 0) = ((colour /\ #200) = 0))
        --{{{  solid, or metallic: bright and dark lines
        INT c, at :
        SEQ
          at := line.at[y] PLUS x
          IF
            colour < #200
              c := colour /\ #FF
            (y /\ #10) <> 0
              c := (colour /\ #FF) + (y /\ #F)
            TRUE
              c := (colour /\ #FF) + (15 - (y /\ #F))
          IF
            c = ink.colour
              SKIP
            TRUE
              VAL w IS c TIMES #01010101 :
              SEQ
                ink[0] := w
                ink[1] := w
                ink[2] := w
                ink[3] := w
                ink.colour := c
          IF
            size <= 16
              move (ink.at, at, size)
            TRUE
              INT done :
              SEQ
                move (ink.at, at, 16)
                done := 16
                WHILE (done + done) < size
                  SEQ
                    move (at, at PLUS done, done)
                    done := done + done
                move (at, at PLUS done, size - done)
        --}}}
      TRUE
        --{{{  every second pixel: a colour, or darker
        INT at :
        SEQ
          at := (line.at[y] PLUS x) PLUS ((x + y) /\ 1)
          SEQ i = 0 FOR size / 2
            INT place :
            SEQ
              place := at PLUS (i + i)
              IF
                (colour /\ #100) <> 0
                  ASM
                    LDL colour
                    LDL place
                    SB
                TRUE
                  ASM
                    LDL place
                    LB
                    LDC #F7
                    AND
                    LDL place
                    SB
        --}}}
:
--}}}
--{{{  scan: a position with 6 bits behind the point, back to pixels
VAL big  IS #400000 :
VAL big6 IS big / 64 :
--}}}
--{{{  PROC draw.poly
PROC draw.poly (VAL []INT points, VAL INT top, lowest, VAL BOOL same, VAL INT first.colour, second.colour)
  -- fillPoly: second.colour is for the edges. All points are on the screen, top is the highest
  -- one, lowest the last line. same: both colours are the same, and not every second pixel.
  -- The slope of an edge is only calculated if one of my lines needs it
  VAL [][4]BYTE b RETYPES points :
  VAL last IS (SIZE points) - 1 :
  INT next1, at1, y1, div1, from1, start1, slope1 :
  INT next2, at2, y2, div2, from2, start2, slope2 :
  BOOL known1, known2, going :
  INT sy, ey, x, x2, x3, left :
  SEQ
    ey := INT b[top][2]
    sy := next.mine[ey]
    going := sy > ey
    IF
      going
        --{{{  go down to the edges that cross my first line
        INT y :
        SEQ
          left := last - 1
          at1 := top
          next1 := top + 1
          IF
            next1 > last
              next1 := 0
            TRUE
              SKIP
          y := ey
          y1 := INT b[next1][2]
          WHILE (y1 < sy) AND (y1 >= y)
            SEQ
              y := y1
              at1 := next1
              IF
                next1 = last
                  next1 := 0
                TRUE
                  next1 := next1 + 1
              y1 := INT b[next1][2]
              left := left - 1
          going := y1 >= y
          div1 := (y1 - y) + 1
          from1 := y
          at2 := top
          next2 := top - 1
          IF
            next2 < 0
              next2 := last
            TRUE
              SKIP
          y := ey
          y2 := INT b[next2][2]
          WHILE (y2 < sy) AND (y2 >= y)
            SEQ
              y := y2
              at2 := next2
              IF
                next2 = 0
                  next2 := last
                TRUE
                  next2 := next2 - 1
              y2 := INT b[next2][2]
              left := left - 1
          going := going AND (y2 >= y)
          div2 := (y2 - y) + 1
          from2 := y
          known1 := FALSE
          known2 := FALSE
          IF
            from1 > from2
              sy := from1
            TRUE
              sy := from2
        --}}}
      TRUE
        SKIP
    IF
      going
        ey := sy
      TRUE
        --{{{  start at the top
        SEQ
          next1 := top
          next2 := top
          sy := ey
          y1 := ey
          y2 := ey
          x2 := points[top] /\ #FFFF
          x3 := x2
          left := last + 1
          going := TRUE
        --}}}
    WHILE going
      SEQ
        --{{{  next edges
        IF
          ey = y1
            SEQ
              at1 := next1
              IF
                next1 = last
                  next1 := 0
                TRUE
                  next1 := next1 + 1
              y1 := INT b[next1][2]
              div1 := (y1 - ey) + 1
              from1 := sy
              known1 := FALSE
              left := left - 1
          TRUE
            SKIP
        IF
          ey = y2
            SEQ
              at2 := next2
              IF
                next2 = 0
                  next2 := last
                TRUE
                  next2 := next2 - 1
              y2 := INT b[next2][2]
              div2 := (y2 - ey) + 1
              from2 := sy
              known2 := FALSE
              left := left - 1
          TRUE
            SKIP
        --}}}
        --{{{  down to the next corner
        IF
          y1 < y2
            ey := y1
          TRUE
            ey := y2
        IF
          (ey > sy) AND (next.mine[sy] <= ey)
            INT y :
            SEQ
              --{{{  slopes
              IF
                known1
                  SKIP
                TRUE
                  SEQ
                    known1 := TRUE
                    x := points[at1] /\ #FFFF
                    slope1 := ((points[next1] /\ #FFFF) - x) * 64
                    IF
                      (div1 = 0) OR (slope1 = 0)
                        slope1 := 0
                      div1 = 1
                        SKIP
                      TRUE
                        slope1 := slope1 / div1
                    start1 := (x * 64) + big
              IF
                known2
                  SKIP
                TRUE
                  SEQ
                    known2 := TRUE
                    x := points[at2] /\ #FFFF
                    slope2 := ((points[next2] /\ #FFFF) - x) * 64
                    IF
                      (div2 = 0) OR (slope2 = 0)
                        slope2 := 0
                      div2 = 1
                        SKIP
                      TRUE
                        slope2 := slope2 / div2
                    start2 := (x * 64) + big
              --}}}
              y := next.mine[sy]
              WHILE y < ey
                SEQ
                  VAL s1 IS start1 + (slope1 * (y - from1)) :
                  VAL s2 IS start2 + (slope2 * (y - from2)) :
                  VAL xa IS ((s1 + slope1) >> 6) - big6 :
                  VAL xb IS ((s2 + slope2) >> 6) - big6 :
                  SEQ
                    IF
                      y > sy
                        SEQ
                          x2 := (s1 >> 6) - big6
                          x3 := (s2 >> 6) - big6
                      TRUE
                        SKIP
                    IF
                      same
                        --{{{  all in one
                        INT low, up :
                        SEQ
                          IF
                            x2 < xa
                              SEQ
                                low := x2
                                up := xa
                            TRUE
                              SEQ
                                low := xa
                                up := x2
                          IF
                            x3 < low
                              low := x3
                            x3 > up
                              up := x3
                            TRUE
                              SKIP
                          IF
                            xb < low
                              low := xb
                            xb > up
                              up := xb
                            TRUE
                              SKIP
                          span (low, up, y, first.colour)
                        --}}}
                      TRUE
                        SEQ
                          span (x2, x3, y, first.colour)
                          span (x3, xb, y, second.colour)
                          span (xa, x2, y, second.colour)
                  y := y + workers
              IF
                y = ey
                  SEQ
                    x2 := ((start1 + (slope1 * (ey - from1))) >> 6) - big6
                    x3 := ((start2 + (slope2 * (ey - from2))) >> 6) - big6
                TRUE
                  SKIP
              sy := ey
          ey > sy
            sy := ey
          TRUE
            SKIP
        --}}}
        IF
          next.mine[sy] = sy
            SEQ
              IF
                known1
                  SKIP
                TRUE
                  SEQ
                    known1 := TRUE
                    x := points[at1] /\ #FFFF
                    slope1 := ((points[next1] /\ #FFFF) - x) * 64
                    IF
                      (div1 = 0) OR (slope1 = 0)
                        slope1 := 0
                      div1 = 1
                        SKIP
                      TRUE
                        slope1 := slope1 / div1
                    start1 := (x * 64) + big
              IF
                known2
                  SKIP
                TRUE
                  SEQ
                    known2 := TRUE
                    x := points[at2] /\ #FFFF
                    slope2 := ((points[next2] /\ #FFFF) - x) * 64
                    IF
                      (div2 = 0) OR (slope2 = 0)
                        slope2 := 0
                      div2 = 1
                        SKIP
                      TRUE
                        slope2 := slope2 / div2
                    start2 := (x * 64) + big
              span (((start1 + (slope1 * ((sy + 1) - from1))) >> 6) - big6, x2, sy, second.colour)
              span (x3, ((start2 + (slope2 * ((sy + 1) - from2))) >> 6) - big6, sy, second.colour)
          TRUE
            SKIP
        going := (left > 0) AND (next.mine[sy] <= lowest)
:
--}}}
--{{{  PROC draw.line
PROC draw.line (VAL INT xa, ya, xb, yb, colour)
  -- all y have to be on the screen
  INT x1, y1, x2, y2, y, slope :
  SEQ
    IF
      ya > yb
        SEQ
          x1 := xb
          y1 := yb
          x2 := xa
          y2 := ya
      TRUE
        SEQ
          x1 := xa
          y1 := ya
          x2 := xb
          y2 := yb
    y := next.mine[y1]
    IF
      y > y2
        SKIP
      TRUE
        SEQ
          slope := ((x2 - x1) * 64) / ((y2 - y1) + 1)
          x1 := (x1 * 64) + big
          WHILE y <= y2
            SEQ
              VAL k IS y - y1 :
              span (((x1 + (slope * k)) >> 6) - big6, ((x1 + (slope * (k + 1))) >> 6) - big6, y, colour)
              y := y + workers
:
--}}}
--{{{  PROC draw.lines
PROC draw.lines (VAL []INT points, VAL INT colour)
  -- polyLine, closed
  INT from :
  SEQ
    from := points[(SIZE points) - 1]
    SEQ i = 0 FOR SIZE points
      VAL to IS points[i] :
      SEQ
        draw.line (from /\ #FFFF, from >> 16, to /\ #FFFF, to >> 16, colour)
        from := to
:
--}}}
--{{{  PROC draw.circle
PROC draw.circle (VAL INT x, y, d, colour)
  VAL r IS d >> 1 :
  INT a, b, error :
  --{{{  PROC row
  PROC row (VAL INT reach, line)
    IF
      (line < 0) OR (line >= high)
        SKIP
      next.mine[line] <> line
        SKIP
      TRUE
        INT x1, x2 :
        SEQ
          x1 := x - reach
          x2 := x + reach
          IF
            x1 < 0
              x1 := 0
            TRUE
              SKIP
          IF
            x2 >= wide
              x2 := wide - 1
            TRUE
              SKIP
          IF
            (x1 < (wide - 1)) AND (x2 >= 0)
              span (x1, x2, line, colour)
            TRUE
              SKIP
  :
  --}}}
  SEQ
    a := 0
    b := r
    error := 1 - r
    IF
      (((x + r) < 0) OR ((x - r) >= wide)) OR (((y + r) < 0) OR ((y - r) >= high))
        SKIP
      TRUE
        WHILE a <= b
          SEQ
            row (a, y - b)
            row (a, y + b)
            row (b, y - a)
            row (b, y + a)
            a := a + 1
            IF
              error >= 0
                SEQ
                  b := b - 1
                  error := error - (b + b)
              TRUE
                SKIP
            error := error + ((a + a) + 1)
:
--}}}
--{{{  PROC draw.texture
PROC draw.texture (VAL []INT points, VAL INT number)
  -- mapPoly: four points, they may be outside. Colour 0 is transparent
  VAL map IS texture[number][0] :
  VAL map.wide IS texture[number][1] :
  VAL map.high IS texture[number][2] :
  VAL mw IS map.wide << 16 :
  VAL mh IS map.high << 16 :
  VAL corner.x IS [0, 0, mw, mw] :
  VAL corner.y IS [0, mh, mh, 0] :
  [4]INT px, py :
  INT next1, next2, y1, y2 :
  [3]INT at1, at2, step1, step2 :    -- x on the screen, x and y in the texture. 16 bits
                                     -- behind the point
  --{{{  INT FUNCTION slope
  INT FUNCTION slope (VAL INT from, to, div)
    INT s :
    VALOF
      IF
        div = 0
          s := 0
        div = 1
          s := to MINUS from
        TRUE
          s := (to MINUS from) / div
      RESULT s
  :
  --}}}
  --{{{  PROC edge
  PROC edge (VAL INT active, next, [3]INT at, step)
    VAL div IS (py[next] - py[active]) + 1 :
    SEQ
      at[0] := px[active] << 16
      step[0] := slope (at[0], px[next] << 16, div)
      at[1] := corner.x[active]
      step[1] := slope (at[1], corner.x[next], div)
      at[2] := corner.y[active]
      step[2] := slope (at[2], corner.y[next], div)
      y1 := py[active]
      IF
        y1 < 0
          SEQ
            SEQ i = 0 FOR 3
              at[i] := at[i] PLUS (step[i] TIMES (- y1))
            y1 := 0
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC scan
  PROC scan (VAL INT y)
    VAL k IS (y - y1) + 1 :
    INT x1, x2, u, v, du, dv, u2, v2, div :
    SEQ
      x1 := down (at1[0] PLUS (step1[0] TIMES k), 16)
      x2 := down (at2[0] PLUS (step2[0] TIMES k), 16)
      IF
        x1 > x2
          INT h :
          SEQ
            h := x1
            x1 := x2
            x2 := h
            u := at2[1] PLUS (step2[1] TIMES k)
            v := at2[2] PLUS (step2[2] TIMES k)
            u2 := at1[1] PLUS (step1[1] TIMES k)
            v2 := at1[2] PLUS (step1[2] TIMES k)
        TRUE
          SEQ
            u := at1[1] PLUS (step1[1] TIMES k)
            v := at1[2] PLUS (step1[2] TIMES k)
            u2 := at2[1] PLUS (step2[1] TIMES k)
            v2 := at2[2] PLUS (step2[2] TIMES k)
      IF
        (x1 >= wide) OR (x2 < 0)
          SKIP
        TRUE
          SEQ
            div := (x2 - x1) + 1
            du := (u2 MINUS u) / div
            dv := (v2 MINUS v) / div
            IF
              x1 < 0
                SEQ
                  u := u PLUS (du TIMES (- x1))
                  v := v PLUS (dv TIMES (- x1))
                  x1 := 0
              TRUE
                SKIP
            IF
              x2 >= wide
                x2 := wide - 1
              TRUE
                SKIP
            VAL line IS line.at[y] PLUS x1 :
            SEQ i = 0 FOR (x2 - x1) + 1
              INT place, c :
              SEQ
                u := u PLUS du
                v := v PLUS dv
                place := (map PLUS ((v >> 16) TIMES map.wide)) PLUS (u >> 16)
                ASM
                  LDL place
                  LB
                  STL c
                IF
                  c = 0
                    SKIP
                  TRUE
                    ASM
                      LDL c
                      LDL line
                      LDL i
                      BSUB
                      SB
  :
  --}}}
  SEQ
    SEQ i = 0 FOR 4
      SEQ
        px[i] := ((points[i] /\ #FFFF) >< #8000) - #8000
        py[i] := ((points[i] >> 16) >< #8000) - #8000
    next1 := 0
    SEQ i = 1 FOR 3
      IF
        py[i] < py[next1]
          next1 := i
        TRUE
          SKIP
    next2 := next1
    y1 := py[next1]
    y2 := y1
    SEQ i = 0 FOR 4
      SEQ
        IF
          y2 = py[next1]
            INT active :
            SEQ
              active := next1
              next1 := (next1 + 1) /\ 3
              edge (active, next1, at1, step1)
          TRUE
            SKIP
        IF
          y2 = py[next2]
            INT active :
            SEQ
              active := next2
              next2 := (next2 - 1) /\ 3
              edge (active, next2, at2, step2)
          TRUE
            SKIP
        IF
          py[next1] < py[next2]
            y2 := py[next1]
          TRUE
            y2 := py[next2]
        IF
          y2 >= high
            y2 := high - 1
          TRUE
            SKIP
        IF
          y1 < y2
            INT y :
            SEQ
              y := next.mine[y1]
              WHILE y < y2
                SEQ
                  scan (y)
                  y := y + workers
              SEQ k = 0 FOR 3
                SEQ
                  at1[k] := at1[k] PLUS (step1[k] TIMES (y2 - y1))
                  at2[k] := at2[k] PLUS (step2[k] TIMES (y2 - y1))
              y1 := y2
          TRUE
            SKIP
:
--}}}
--{{{  PROC draw.shapes
PROC draw.shapes (VAL []INT shapes)
  VAL [][4]BYTE b RETYPES shapes :
  INT at :
  SEQ
    at := 0
    WHILE at < (SIZE shapes)
      INT size :
      SEQ
        size := INT b[at][1]
        IF
          next.mine[INT b[at][2]] > (INT b[at][3])
            SKIP                             -- none of my lines
          TRUE
            VAL colour IS shapes[at + 1] :
            VAL []INT points IS [shapes FROM at + 2 FOR size] :
            VAL kind IS INT b[at][0] :
            IF
              kind = s.same
                draw.poly (points, 0, INT b[at][3], TRUE, colour /\ #FFFF, colour /\ #FFFF)
              kind = s.poly
                draw.poly (points, 0, INT b[at][3], FALSE, colour /\ #FFFF, colour >> 16)
              kind = s.line
                draw.lines (points, colour /\ #FFFF)
              kind = s.texture
                IF
                  texture[colour][1] > 0
                    draw.texture (points, colour)
                  TRUE
                    SKIP
              kind = s.dot
                VAL x IS points[0] /\ #FFFF :
                span (x, x, points[0] >> 16, colour)
              TRUE
                draw.circle (((points[0] /\ #FFFF) >< #8000) - #8000, ((points[0] >> 16) >< #8000) - #8000,
                             points[1] /\ #FFFF, colour)
        at := (at + 2) + size
:
--}}}
