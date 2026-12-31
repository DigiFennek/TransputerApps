-- ARRANGE.INC - finds a place on the map for each transputer
-- needs TBNET.INC
--
-- 1. Springs: between any two transputers there is a spring, as long as the way from one to
--    the other. Everything moves until the springs are content.
-- 2. The places of the map are a grid, every second row is moved by half a place. Each
--    transputer takes the nearest free one, the outermost first.
-- 3. Then two places are exchanged at random, again and again. If the map gets better it
--    stays like that: fewer crossings, short roads, and no road through another transputer.
--
-- The same number for the start gives the same map.

VAL max.roads IS tb.max * 2 :
VAL r.a    IS 0 :                    -- a road: from transputer a, link la, to b, link lb
VAL r.la   IS 1 :
VAL r.b    IS 2 :
VAL r.lb   IS 3 :
VAL r.lane IS 4 :                    -- 0: the only one between a and b, or in the middle. -1, 1: beside it
VAL r.size IS 5 :

--{{{  PROC find.roads
PROC find.roads (VAL [][n.size]INT net, [max.roads][r.size]INT roads, INT count, between)
  -- one line for each wire. First those between two transputers, then those from a transputer
  -- to itself
  INT before, all :
  SEQ
    count := 0
    SEQ i = 0 FOR SIZE net
      SEQ k = 0 FOR 4
        VAL wire IS net[i][n.wires + k] :
        IF
          (wire < 0) OR ((wire >> 2) <= i)
            SKIP
          TRUE
            SEQ
              --{{{  how many are there between the two?
              before := 0
              all := 0
              SEQ m = 0 FOR 4
                VAL w IS net[i][n.wires + m] :
                IF
                  (w < 0) OR ((w >> 2) <> (wire >> 2))
                    SKIP
                  TRUE
                    SEQ
                      all := all + 1
                      IF
                        m < k
                          before := before + 1
                        TRUE
                          SKIP
              --}}}
              roads[count] := [i, k, wire >> 2, wire /\ 3, (2 * before) - (all - 1)]
              count := count + 1
    between := count
    SEQ i = 0 FOR SIZE net
      SEQ k = 0 FOR 4
        VAL wire IS net[i][n.wires + k] :
        IF
          ((wire < 0) OR ((wire >> 2) <> i)) OR ((wire /\ 3) < k)
            SKIP
          TRUE
            SEQ
              roads[count] := [i, k, i, wire /\ 3, 0]
              count := count + 1
:
--}}}
--{{{  PROC arrange
PROC arrange (VAL [][r.size]INT roads, VAL INT found, start, wide, high,
              [tb.max][2]INT place, INT half.x, half.y)
  -- place: the middle of each transputer in a map of wide x high pixels
  -- half.x, half.y: half the size of a transputer, so that there is room between them
  VAL X IS 0 :
  VAL Y IS 1 :
  VAL max.spots IS 100 :
  VAL count IS SIZE roads :
  [tb.max][tb.max]BYTE far :         -- steps from one to the other
  [tb.max][8]INT mine :              -- the roads of each transputer
  [tb.max]INT mines :
  [max.spots]INT who :               -- who is at this place of the grid? -1: nobody
  [max.roads]INT ax, ay, bx, by :    -- both ends of each road, for a quick look
  [tb.max]INT px, py :               -- the same as place
  [tb.max]INT where :                -- spot of the grid
  INT random, cols, rows, step.x, step.y, near.x, near.y, spots :

  --{{{  PROC dice
  PROC dice (INT n, VAL INT below)
    SEQ
      random := (random TIMES 1103515245) PLUS 12345
      n := ((random >> 16) /\ #7FFF) \ below
  :
  --}}}
  --{{{  PROC spot
  PROC spot (VAL INT s, INT x, y)
    SEQ
      x := (step.x / 2) + ((s \ cols) * step.x)
      y := (step.y / 2) + ((s / cols) * step.y)
      IF
        ((s / cols) /\ 1) = 1
          x := x + (step.x / 2)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC distances
  PROC distances ()
    INT way, first :
    SEQ
      SEQ i = 0 FOR found
        SEQ
          mines[i] := 0
          SEQ j = 0 FOR found
            far[i][j] := 50(BYTE)
          far[i][i] := 0(BYTE)
      SEQ i = 0 FOR count
        VAL a IS roads[i][r.a] :
        VAL b IS roads[i][r.b] :
        IF
          a = b
            SKIP
          TRUE
            SEQ
              far[a][b] := 1(BYTE)
              far[b][a] := 1(BYTE)
              mine[a][mines[a]] := i
              mines[a] := mines[a] + 1
              mine[b][mines[b]] := i
              mines[b] := mines[b] + 1
      SEQ k = 0 FOR found
        SEQ i = 0 FOR found
          SEQ
            first := INT far[i][k]
            IF
              first >= 50
                SKIP
              TRUE
                SEQ j = 0 FOR found
                  SEQ
                    way := first + (INT far[k][j])
                    IF
                      way < (INT far[i][j])
                        far[i][j] := BYTE way
                      TRUE
                        SKIP
  :
  --}}}
  --{{{  PROC springs
  PROC springs ()
    -- afterwards the places are in pixels of the map, but not in the grid
    [tb.max]REAL32 x, y :
    [51]REAL32 weight, length :
    REAL32 ax, ay, w, dx, dy, v, t, here.x, here.y :
    INT n, low.x, low.y, high.x, high.y :
    SEQ
      SEQ i = 1 FOR 50
        SEQ
          length[i] := REAL32 ROUND i
          weight[i] := 1.0(REAL32) / (length[i] * length[i])
          length[i] := length[i] * 100.0(REAL32)
      SEQ i = 0 FOR found
        SEQ
          dice (n, 400)
          x[i] := REAL32 ROUND n
          dice (n, 300)
          y[i] := REAL32 ROUND n
      SEQ round = 0 FOR 30
        SEQ i = 0 FOR found
          SEQ
            ax := 0.0(REAL32)
            ay := 0.0(REAL32)
            w := 0.0(REAL32)
            here.x := x[i]
            here.y := y[i]
            SEQ j = 0 FOR found
              IF
                i = j
                  SKIP
                TRUE
                  SEQ
                    n := INT far[i][j]
                    v := weight[n]
                    dx := here.x - x[j]
                    dy := here.y - y[j]
                    t := ((dx * dx) + (dy * dy)) + 1.0(REAL32)
                    t := SQRT (t)
                    t := length[n] / t
                    ax := ax + (v * (x[j] + (dx * t)))
                    ay := ay + (v * (y[j] + (dy * t)))
                    w := w + v
            IF
              found > 1
                SEQ
                  x[i] := ax / w
                  y[i] := ay / w
              TRUE
                SKIP
      --{{{  as big as the map
      low.x := MOSTPOS INT
      low.y := MOSTPOS INT
      high.x := MOSTNEG INT
      high.y := MOSTNEG INT
      SEQ i = 0 FOR found
        SEQ
          place[i][X] := INT TRUNC x[i]
          place[i][Y] := INT TRUNC y[i]
          IF
            place[i][X] < low.x
              low.x := place[i][X]
            TRUE
              SKIP
          IF
            place[i][X] > high.x
              high.x := place[i][X]
            TRUE
              SKIP
          IF
            place[i][Y] < low.y
              low.y := place[i][Y]
            TRUE
              SKIP
          IF
            place[i][Y] > high.y
              high.y := place[i][Y]
            TRUE
              SKIP
      high.x := high.x - low.x
      high.y := high.y - low.y
      IF
        high.x < 1
          high.x := 1
        TRUE
          SKIP
      IF
        high.y < 1
          high.y := 1
        TRUE
          SKIP
      SEQ i = 0 FOR found
        SEQ
          place[i][X] := (step.x / 2) + (((place[i][X] - low.x) * (wide - step.x)) / high.x)
          place[i][Y] := (step.y / 2) + (((place[i][Y] - low.y) * (high - step.y)) / high.y)
      --}}}
  :
  --}}}
  --{{{  PROC distance
  PROC distance (VAL INT x, y, INT d)
    -- without a sign, both together
    INT a, b :
    SEQ
      a := x
      b := y
      IF
        a < 0
          a := -a
        TRUE
          SKIP
      IF
        b < 0
          b := -b
        TRUE
          SKIP
      d := a + b
  :
  --}}}
  --{{{  PROC settle
  PROC settle ()
    -- each one takes the nearest free place of the grid
    [tb.max]BOOL done :
    INT best, best.d, d, x, y, goal :
    SEQ
      SEQ s = 0 FOR spots
        who[s] := -1
      SEQ i = 0 FOR found
        done[i] := FALSE
      SEQ k = 0 FOR found
        SEQ
          best := 0
          best.d := -1
          SEQ i = 0 FOR found
            IF
              done[i]
                SKIP
              TRUE
                SEQ
                  distance (place[i][X] - (wide / 2), place[i][Y] - (high / 2), d)
                  IF
                    d > best.d
                      SEQ
                        best.d := d
                        best := i
                    TRUE
                      SKIP
          goal := 0
          best.d := MOSTPOS INT
          SEQ s = 0 FOR spots
            IF
              who[s] >= 0
                SKIP
              TRUE
                SEQ
                  spot (s, x, y)
                  x := x - place[best][X]
                  y := y - place[best][Y]
                  d := (x * x) + (y * y)
                  IF
                    d < best.d
                      SEQ
                        best.d := d
                        goal := s
                    TRUE
                      SKIP
          who[goal] := best
          done[best] := TRUE
          spot (goal, place[best][X], place[best][Y])
  :
  --}}}
  --{{{  PROC put
  PROC put (VAL INT i, s)
    -- transputer i moves to spot s, and its roads with it
    INT x, y, k :
    SEQ
      spot (s, x, y)
      where[i] := s
      px[i] := x
      py[i] := y
      SEQ m = 0 FOR mines[i]
        SEQ
          k := mine[i][m]
          IF
            roads[k][r.a] = i
              SEQ
                ax[k] := x
                ay[k] := y
            TRUE
              SEQ
                bx[k] := x
                by[k] := y
  :
  --}}}
  --{{{  PROC add.road
  PROC add.road (VAL INT i, INT cost)
    -- how bad is this road? 10 for each crossing, 40 for each transputer it runs through,
    -- 12 for each place it is long
    VAL from.x IS ax[i] :
    VAL from.y IS ay[i] :
    VAL to.x IS bx[i] :
    VAL to.y IS by[i] :
    VAL dx IS to.x - from.x :
    VAL dy IS to.y - from.y :
    INT low.x, high.x, low.y, high.y, n, cx, cy, ex, ey, x, y :
    SEQ
      --{{{  the frame around it, and the length
      low.x := from.x
      high.x := to.x
      IF
        dx < 0
          SEQ
            low.x := to.x
            high.x := from.x
        TRUE
          SKIP
      low.y := from.y
      high.y := to.y
      IF
        dy < 0
          SEQ
            low.y := to.y
            high.y := from.y
        TRUE
          SKIP
      VAL w IS high.x - low.x :
      VAL h IS high.y - low.y :
      SEQ
        IF
          w > h
            n := w + (h / 2)
          TRUE
            n := h + (w / 2)
        cost := cost + ((12 * n) / step.x)
        n := (h * near.x) + (w * near.y)
      --}}}
      --{{{  crossings
      -- roads that begin or end at the same place do not count
      SEQ j = 0 FOR count
        SEQ
          cy := ay[j]
          ey := by[j]
          IF
            (cy <= low.y) AND (ey <= low.y)
              SKIP
            (cy >= high.y) AND (ey >= high.y)
              SKIP
            TRUE
              SEQ
                cx := ax[j]
                ex := bx[j]
                IF
                  (cx <= low.x) AND (ex <= low.x)
                    SKIP
                  (cx >= high.x) AND (ex >= high.x)
                    SKIP
                  TRUE
                    INT s, t :
                    SEQ
                      -- on different sides of this road?
                      s := (dx * (cy - from.y)) - (dy * (cx - from.x))
                      t := (dx * (ey - from.y)) - (dy * (ex - from.x))
                      IF
                        ((s >= 0) AND (t >= 0)) OR ((s <= 0) AND (t <= 0))
                          SKIP
                        TRUE
                          SEQ
                            ex := ex - cx
                            ey := ey - cy
                            s := (ex * (from.y - cy)) - (ey * (from.x - cx))
                            t := (ex * (to.y - cy)) - (ey * (to.x - cx))
                            IF
                              ((s >= 0) AND (t >= 0)) OR ((s <= 0) AND (t <= 0))
                                SKIP
                              TRUE
                                cost := cost + 10
      --}}}
      --{{{  through a transputer?
      low.x := low.x - near.x
      high.x := high.x + near.x
      low.y := low.y - near.y
      high.y := high.y + near.y
      SEQ k = 0 FOR found
        SEQ
          y := py[k]
          IF
            (y < low.y) OR (y > high.y)
              SKIP
            TRUE
              SEQ
                x := px[k]
                IF
                  (x < low.x) OR (x > high.x)
                    SKIP
                  (k = roads[i][r.a]) OR (k = roads[i][r.b])
                    SKIP
                  TRUE
                    INT s :
                    SEQ
                      s := (dx * (y - from.y)) - (dy * (x - from.x))
                      IF
                        (s < n) AND (s > (-n))
                          cost := cost + 40
                        TRUE
                          SKIP
      --}}}
  :
  --}}}
  --{{{  PROC add.others
  PROC add.others (VAL INT k, INT cost)
    -- roads that run through transputer k
    VAL x IS px[k] :
    VAL y IS py[k] :
    VAL left  IS x - near.x :
    VAL right IS x + near.x :
    VAL above IS y - near.y :
    VAL under IS y + near.y :
    INT cx, cy, ex, ey, w, h, s :
    SEQ i = 0 FOR count
      SEQ
        cy := ay[i]
        ey := by[i]
        IF
          (cy < above) AND (ey < above)
            SKIP
          (cy > under) AND (ey > under)
            SKIP
          TRUE
            SEQ
              cx := ax[i]
              ex := bx[i]
              IF
                (cx < left) AND (ex < left)
                  SKIP
                (cx > right) AND (ex > right)
                  SKIP
                (roads[i][r.a] = k) OR (roads[i][r.b] = k)
                  SKIP
                TRUE
                  SEQ
                    w := ex - cx
                    h := ey - cy
                    s := (h * (cx - x)) - (w * (cy - y))
                    IF
                      w < 0
                        w := -w
                      TRUE
                        SKIP
                    IF
                      h < 0
                        h := -h
                      TRUE
                        SKIP
                    w := (h * near.x) + (w * near.y)
                    IF
                      (s < w) AND (s > (-w))
                        cost := cost + 40
                      TRUE
                        SKIP
  :
  --}}}
  --{{{  PROC improve
  PROC improve (VAL INT tries)
    INT from, to, n, m, old, new, luck :
    --{{{  PROC cost
    PROC cost (VAL INT limit, INT sum)
      -- everything that has to do with these two. If it is more than the limit, it does not
      -- matter how much
      SEQ
        sum := 0
        add.others (n, sum)
        IF
          m < 0
            SKIP
          TRUE
            add.others (m, sum)
        SEQ k = 0 FOR mines[n]
          IF
            sum > limit
              SKIP
            TRUE
              add.road (mine[n][k], sum)
        IF
          m < 0
            SKIP
          TRUE
            SEQ k = 0 FOR mines[m]
              IF
                sum > limit
                  SKIP
                TRUE
                  add.road (mine[m][k], sum)
    :
    --}}}
    SEQ try = 0 FOR tries
      SEQ
        dice (from, spots)
        dice (to, spots)
        --{{{  mostly to a place beside a neighbour, that is more likely to be good
        n := who[from]
        IF
          (n < 0) OR ((try /\ 3) = 3)
            SKIP
          mines[n] = 0
            SKIP
          TRUE
            INT k, col, row :
            SEQ
              dice (k, mines[n])
              k := mine[n][k]
              IF
                roads[k][r.a] = n
                  k := where[roads[k][r.b]]
                TRUE
                  k := where[roads[k][r.a]]
              dice (col, 3)
              col := ((k \ cols) + col) - 1
              dice (row, 3)
              row := ((k / cols) + row) - 1
              IF
                ((col < 0) OR (col >= cols)) OR ((row < 0) OR (row >= rows))
                  to := from
                TRUE
                  to := (row * cols) + col
        --}}}
        IF
          (from = to) OR (n < 0)
            SKIP
          TRUE
            SEQ
              m := who[to]
              cost (MOSTPOS INT, old)
              dice (luck, 20)        -- at the beginning it may get a little worse
              old := old + ((luck * (tries - try)) / tries)
              put (n, to)
              IF
                m < 0
                  SKIP
                TRUE
                  put (m, from)
              cost (old, new)
              IF
                new <= old
                  SEQ
                    who[to] := n
                    who[from] := m
                TRUE
                  SEQ
                    put (n, from)
                    IF
                      m < 0
                        SKIP
                      TRUE
                        put (m, to)
  :
  --}}}

  SEQ
    random := start
    --{{{  the grid: a quarter more places than transputers
    VAL needed IS ((5 * found) + 3) / 4 :
    SEQ
      cols := 1
      WHILE (cols * cols) < needed
        cols := cols + 1
      rows := ((needed + cols) - 1) / cols
    spots := cols * rows
    step.x := (2 * wide) / ((2 * cols) + 1)
    step.y := high / rows
    half.x := (step.x / 2) - 12
    IF
      half.x > 35
        half.x := 35
      TRUE
        SKIP
    IF
      step.y >= 74
        half.y := 22                 -- three lines of text
      TRUE
        half.y := 16                 -- two
    near.x := half.x + 4
    near.y := half.y + 3
    --}}}
    distances ()
    springs ()
    settle ()
    SEQ s = 0 FOR spots
      IF
        who[s] >= 0
          put (who[s], s)
        TRUE
          SKIP
    IF
      found > 33                     -- otherwise it would take too long
        improve (50000 / found)
      TRUE
        improve (45 * found)
    SEQ i = 0 FOR found
      place[i] := [px[i], py[i]]
    --{{{  the root belongs to the top
    -- With an even number of rows the map is turned around, otherwise the grid does not fit
    IF
      place[0][Y] <= (high / 2)
        SKIP
      TRUE
        SEQ i = 0 FOR found
          SEQ
            place[i][Y] := (rows * step.y) - place[i][Y]
            IF
              (rows /\ 1) = 0
                place[i][X] := (((2 * cols) + 1) * (step.x / 2)) - place[i][X]
              TRUE
                SKIP
    --}}}
:
--}}}
--{{{  BOOL FUNCTION is.free
BOOL FUNCTION is.free (VAL INT ax, ay, bx, by, VAL [tb.max][2]INT place, VAL INT found, a, b, near.x, near.y)
  -- does this line keep away from all transputers but a and b?
  BOOL ok :
  VALOF
    INT dx, dy, room, s, x, y :
    SEQ
      ok := TRUE
      dx := bx - ax
      dy := by - ay
      room := 0
      IF
        dx < 0
          room := (-dx) * near.y
        TRUE
          room := dx * near.y
      IF
        dy < 0
          room := room + ((-dy) * near.x)
        TRUE
          room := room + (dy * near.x)
      SEQ k = 0 FOR found
        SEQ
          x := place[k][0]
          y := place[k][1]
          IF
            (k = a) OR (k = b)
              SKIP
            ((ax < (x - near.x)) AND (bx < (x - near.x))) OR ((ax > (x + near.x)) AND (bx > (x + near.x)))
              SKIP
            ((ay < (y - near.y)) AND (by < (y - near.y))) OR ((ay > (y + near.y)) AND (by > (y + near.y)))
              SKIP
            TRUE
              SEQ
                s := (dx * (y - ay)) - (dy * (x - ax))
                IF
                  (s < room) AND (s > (-room))
                    ok := FALSE
                  TRUE
                    SKIP
    RESULT ok
:
--}}}
--{{{  PROC find.bend
PROC find.bend (VAL INT ax, ay, bx, by, VAL [tb.max][2]INT place, VAL INT found, a, b,
                VAL INT near.x, near.y, wide, low, high, INT mx, my, BOOL bend)
  -- if there is a transputer on the straight way, the road gets a bend. The nearest
  -- place that is good for both halves
  INT long, dx, dy, side :
  SEQ
    mx := (ax + bx) / 2
    my := (ay + by) / 2
    bend := FALSE
    IF
      is.free (ax, ay, bx, by, place, found, a, b, near.x, near.y)
        SKIP
      TRUE
        SEQ
          dx := bx - ax
          dy := by - ay
          long := INT ROUND SQRT (REAL32 ROUND ((dx * dx) + (dy * dy)))
          side := 32
          WHILE (side < 200) AND (NOT bend)
            SEQ
              SEQ part = 0 FOR 6
                IF
                  bend
                    SKIP
                  TRUE
                    VAL d IS [side, -side][part /\ 1] :
                    VAL at IS [8, 5, 11][part >> 1] :          -- where on the road, in 1/16
                    INT x, y :
                    SEQ
                      x := (ax + ((dx * at) / 16)) - ((dy * d) / long)
                      y := (ay + ((dy * at) / 16)) + ((dx * d) / long)
                      IF
                        ((x < 6) OR (x > (wide - 6))) OR ((y < low) OR (y > high))
                          SKIP
                        is.free (ax, ay, x, y, place, found, a, b, near.x, near.y) AND
                        is.free (x, y, bx, by, place, found, a, b, near.x, near.y)
                          SEQ
                            mx := x
                            my := y
                            bend := TRUE
                        TRUE
                          SKIP
              side := side + 6
:
--}}}
