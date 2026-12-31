-- GRID.INC - puts the transputers on a square grid, so that most links go to the next place
-- needs TBNET.INC and ARRANGE.INC
--
-- 1. Rows and columns: many boxes are wired like a table. Then the same link of each one
--    goes to the right, and another one goes down. All pairs of links, all sizes of the
--    table and all transputers for the first corner are tried.
-- 2. If that is not perfect: begin with one, and always add the one that has the most
--    neighbours at a free place. Then take a part of the map away and build it again, many
--    times. It stays if it is not worse.
--
-- n transputers in a square grid can not have more than 2n - 2 SQRT n neighbours. When this
-- is reached nothing can be better, and the search ends.

VAL grid.line IS 10 :                -- 8 columns, and a wall at both sides
VAL grid.cells IS 110 :              -- 9 rows and a wall above and below

--{{{  PROC grid.map
PROC grid.map (VAL [][r.size]INT roads, VAL INT found, start, wide, high,
               [tb.max][2]INT place, INT half.x, half.y, near, pairs, pc)
  -- near: how many pairs are neighbours, of all pairs with a link between them. -1: there is
  -- not enough room
  -- pc: on which side of the root is the PC? 0: right, 1: below, 2: left, 3: above. -1: there
  -- is no room for it. Its place is behind the last transputer
  VAL wall IS -2 :
  VAL free IS -1 :
  VAL ways IS [1, grid.line, -1, -grid.line] :
  [tb.max][4]INT to :                -- the other end of each link, or -1
  [tb.max][4]INT list :              -- the same without gaps
  [tb.max]INT lists :
  [grid.cells]INT at :               -- who is in this cell?
  [tb.max]INT cell :
  INT random, cols, rows, limit :

  --{{{  PROC dice
  PROC dice (INT n, VAL INT below)
    SEQ
      random := (random TIMES 1103515245) PLUS 12345
      n := ((random >> 16) /\ #7FFF) \ below
  :
  --}}}
  --{{{  PROC clear
  PROC clear ()
    SEQ
      SEQ c = 0 FOR grid.cells
        at[c] := wall
      SEQ y = 0 FOR rows
        SEQ x = 0 FOR cols
          at[(((y + 1) * grid.line) + 1) + x] := free
  :
  --}}}
  --{{{  PROC set.links
  PROC set.links ()
    -- two wires between the same two count only once
    SEQ
      pairs := 0
      SEQ i = 0 FOR found
        SEQ
          lists[i] := 0
          to[i] := [-1, -1, -1, -1]
      SEQ i = 0 FOR SIZE roads
        VAL a IS roads[i][r.a] :
        VAL b IS roads[i][r.b] :
        BOOL new :
        SEQ
          new := TRUE
          SEQ k = 0 FOR lists[a]
            new := new AND (list[a][k] <> b)
          IF
            new
              SEQ
                pairs := pairs + 1
                to[a][roads[i][r.la]] := b
                to[b][roads[i][r.lb]] := a
                list[a][lists[a]] := b
                lists[a] := lists[a] + 1
                list[b][lists[b]] := a
                lists[b] := lists[b] + 1
            TRUE
              SKIP
      -- the most neighbours that are possible: 2n - 2 SQRT n
      limit := 0
      WHILE (limit * limit) < (4 * found)
        limit := limit + 1
      limit := (2 * found) - limit
      IF
        pairs < limit
          limit := pairs
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC count.near
  PROC count.near (INT sum)
    SEQ
      sum := 0
      SEQ i = 0 FOR found
        SEQ k = 0 FOR lists[i]
          INT d :
          SEQ
            d := cell[list[i][k]] - cell[i]
            IF
              (d = 1) OR (d = grid.line)
                sum := sum + 1
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC table
  PROC table (INT best)
    -- rows and columns. best: how many neighbours, those who do not fit have no cell
    [grid.cells]INT g :
    [tb.max]INT used :
    INT stamp, best.key, w, sum, key, off.x, off.y :
    SEQ
      SEQ c = 0 FOR grid.cells
        g[c] := -1
      SEQ i = 0 FOR found
        used[i] := 0
      stamp := 0
      best := 0
      best.key := MOSTNEG INT
      SEQ h = 1 FOR rows
        SEQ
          w := ((found + h) - 1) / h
          IF
            w > cols
              SKIP
            TRUE
              SEQ
                SEQ c = 0 FOR grid.cells
                  g[c] := -1
                SEQ pair = 0 FOR 16
                  VAL right IS pair >> 2 :
                  VAL down  IS pair /\ 3 :
                  IF
                    right = down
                      SKIP
                    TRUE
                      SEQ first = 0 FOR found
                        SEQ
                          stamp := stamp + 1
                          sum := 0
                          SEQ y = 1 FOR h
                            VAL line IS y * grid.line :
                            SEQ c = line + 1 FOR w
                              INT left, up, n :
                              SEQ
                                left := g[c - 1]
                                up := g[c - grid.line]
                                n := -1
                                IF
                                  left >= 0
                                    n := to[left][right]
                                  TRUE
                                    SKIP
                                IF
                                  n < 0
                                    SKIP
                                  used[n] = stamp
                                    n := -1
                                  TRUE
                                    SKIP
                                IF
                                  (n < 0) AND (up >= 0)
                                    SEQ
                                      n := to[up][down]
                                      IF
                                        n < 0
                                          SKIP
                                        used[n] = stamp
                                          n := -1
                                        TRUE
                                          SKIP
                                  TRUE
                                    SKIP
                                IF
                                  c = (grid.line + 1)
                                    n := first
                                  TRUE
                                    SKIP
                                g[c] := n
                                IF
                                  n < 0
                                    SKIP
                                  TRUE
                                    SEQ
                                      used[n] := stamp
                                      SEQ k = 0 FOR lists[n]
                                        VAL m IS list[n][k] :
                                        IF
                                          (m = left) OR (m = up)
                                            sum := sum + 1
                                          TRUE
                                            SKIP
                          --{{{  the best one until now?
                          -- of the same quality that one with the better shape
                          key := (2 * w) - (3 * h)
                          IF
                            key < 0
                              key := -key
                            TRUE
                              SKIP
                          key := (sum * 64) - key
                          IF
                            key > best.key
                              SEQ
                                best.key := key
                                best := sum
                                SEQ i = 0 FOR found
                                  cell[i] := -1
                                off.x := (cols - w) / 2
                                off.y := (rows - h) / 2
                                SEQ y = 1 FOR h
                                  SEQ x = 1 FOR w
                                    VAL n IS g[(y * grid.line) + x] :
                                    IF
                                      n < 0
                                        SKIP
                                      TRUE
                                        cell[n] := ((y + off.y) * grid.line) + (x + off.x)
                            TRUE
                              SKIP
                          --}}}
  :
  --}}}
  --{{{  PROC build
  PROC build ()
    -- finds a cell for each one that has none
    INT left, best, best.n, best.c, value, luck :
    SEQ
      clear ()
      left := found
      SEQ i = 0 FOR found
        IF
          cell[i] >= 0
            SEQ
              at[cell[i]] := i
              left := left - 1
          TRUE
            SKIP
      IF
        left = found
          INT i, x, y :
          SEQ
            dice (i, found)
            dice (x, cols)
            dice (y, rows)
            cell[i] := (((y + 1) * grid.line) + 1) + x
            at[cell[i]] := i
            left := left - 1
        TRUE
          SKIP
      WHILE left > 0
        SEQ
          best := MOSTNEG INT
          SEQ i = 0 FOR found
            IF
              cell[i] >= 0
                SKIP
              TRUE
                [4]INT there :
                INT n :
                SEQ
                  n := 0
                  SEQ k = 0 FOR lists[i]
                    VAL c IS cell[list[i][k]] :
                    IF
                      c < 0
                        SKIP
                      TRUE
                        SEQ
                          there[n] := c
                          n := n + 1
                  SEQ k = 0 FOR n
                    SEQ w = 0 FOR 4
                      VAL c IS there[k] + ways[w] :
                      IF
                        at[c] <> free
                          SKIP
                        TRUE
                          SEQ
                            -- good: next to those it has a link with. Bad: far away from
                            -- them, or next to others
                            value := (-8) * n
                            SEQ m = 0 FOR 4
                              IF
                                at[c + ways[m]] >= 0
                                  value := value - 4
                                TRUE
                                  SKIP
                            SEQ m = 0 FOR n
                              VAL d IS there[m] - c :
                              IF
                                ((d = 1) OR (d = (-1))) OR ((d = grid.line) OR (d = (-grid.line)))
                                  value := value + 28
                                TRUE
                                  SKIP
                            dice (luck, 6)
                            value := value + luck
                            IF
                              value > best
                                SEQ
                                  best := value
                                  best.n := i
                                  best.c := c
                              TRUE
                                SKIP
          IF
            best = (MOSTNEG INT)
              --{{{  nobody has a free place next to a neighbour: the nearest one
              INT goal, d :
              SEQ
                best.n := -1
                SEQ i = 0 FOR found
                  IF
                    cell[i] >= 0
                      SKIP
                    TRUE
                      SEQ k = 0 FOR lists[i]
                        IF
                          cell[list[i][k]] >= 0
                            SEQ
                              best.n := i
                              goal := cell[list[i][k]]
                          TRUE
                            SKIP
                best := MOSTPOS INT
                SEQ c = 0 FOR grid.cells
                  IF
                    at[c] <> free
                      SKIP
                    TRUE
                      INT dx, dy :
                      SEQ
                        dx := (c \ grid.line) - (goal \ grid.line)
                        dy := (c / grid.line) - (goal / grid.line)
                        d := (dx * dx) + (dy * dy)
                        IF
                          d < best
                            SEQ
                              best := d
                              best.c := c
                          TRUE
                            SKIP
              --}}}
            TRUE
              SKIP
          cell[best.n] := best.c
          at[best.c] := best.n
          left := left - 1
  :
  --}}}
  --{{{  PROC improve
  PROC improve ()
    [tb.max]INT old, key :
    INT new, middle, many, luck, rounds, starts :
    SEQ
      build ()                       -- those who did not fit into the table
      count.near (near)
      starts := 6
      WHILE (starts > 0) AND (near < limit)
        SEQ
          starts := starts - 1
          old := cell
          SEQ i = 0 FOR found
            cell[i] := -1
          build ()
          count.near (new)
          IF
            new > near
              near := new
            TRUE
              cell := old
      rounds := 3400 / found
      WHILE (rounds > 0) AND (near < limit)
        SEQ
          rounds := rounds - 1
          old := cell
          --{{{  take away what is around one of them
          dice (middle, found)
          middle := cell[middle]
          many := found / 2
          IF
            many > 2
              SEQ
                dice (luck, many - 2)
                many := luck + 2
            TRUE
              many := 1
          SEQ i = 0 FOR found
            INT dx, dy :
            SEQ
              dx := (cell[i] \ grid.line) - (middle \ grid.line)
              dy := (cell[i] / grid.line) - (middle / grid.line)
              IF
                dx < 0
                  dx := -dx
                TRUE
                  SKIP
              IF
                dy < 0
                  dy := -dy
                TRUE
                  SKIP
              dice (luck, 30)
              key[i] := ((dx + dy) * 20) + luck
          SEQ m = 0 FOR many
            INT best :
            SEQ
              best := 0
              SEQ i = 1 FOR found - 1
                IF
                  key[i] < key[best]
                    best := i
                  TRUE
                    SKIP
              key[best] := MOSTPOS INT
              cell[best] := -1
          --}}}
          build ()
          count.near (new)
          IF
            new >= near
              near := new
            TRUE
              cell := old
  :
  --}}}
  --{{{  PROC set.places
  PROC set.places ()
    -- the grid as big as possible, and the root to the upper left
    INT low.x, low.y, high.x, high.y, step.x, step.y, x, y, w, h, room.x, room.y :
    SEQ
      low.x := 99
      low.y := 99
      high.x := 0
      high.y := 0
      SEQ i = 0 FOR found
        SEQ
          x := cell[i] \ grid.line
          y := cell[i] / grid.line
          IF
            x < low.x
              low.x := x
            TRUE
              SKIP
          IF
            x > high.x
              high.x := x
            TRUE
              SKIP
          IF
            y < low.y
              low.y := y
            TRUE
              SKIP
          IF
            y > high.y
              high.y := y
            TRUE
              SKIP
      w := (high.x - low.x) + 1
      h := (high.y - low.y) + 1
      VAL root.x IS (cell[0] \ grid.line) - low.x :
      VAL root.y IS (cell[0] / grid.line) - low.y :
      VAL turn.x IS (2 * root.x) > (w - 1) :
      VAL turn.y IS (2 * root.y) > (h - 1) :
      SEQ
        --{{{  room for the PC
        room.x := 0
        room.y := 0
        pc := -1
        IF
          found = tb.max
            SKIP
          ((root.x = 0) OR (root.x = (w - 1))) AND (((wide - 98) / w) >= 92)
            SEQ
              pc := 2
              room.x := 66
          ((root.y = 0) OR (root.y = (h - 1))) AND (((high - 70) / h) >= 50)
            SEQ
              pc := 3
              room.y := 50
          TRUE
            -- a free place next to the root
            SEQ k = 0 FOR 4
              VAL c IS cell[0] + ways[k] :
              BOOL empty :
              SEQ
                empty := ((((c \ grid.line) >= low.x) AND ((c \ grid.line) <= high.x)) AND
                          (((c / grid.line) >= low.y) AND ((c / grid.line) <= high.y)))
                SEQ i = 0 FOR found
                  empty := empty AND (cell[i] <> c)
                IF
                  empty
                    IF
                      ((k /\ 1) = 0) AND turn.x
                        pc := 2 - k
                      ((k /\ 1) = 1) AND turn.y
                        pc := 4 - k
                      TRUE
                        pc := k
                  TRUE
                    SKIP
        --}}}
      step.x := (wide - (32 + room.x)) / w
      IF
        step.x > 130
          step.x := 130
        TRUE
          SKIP
      step.y := (high - (20 + room.y)) / h
      IF
        step.y > 110
          step.y := 110
        TRUE
          SKIP
      half.x := (step.x - 30) / 2
      IF
        half.x > 35
          half.x := 35
        TRUE
          SKIP
      IF
        step.y >= 74
          half.y := 22
        TRUE
          half.y := 16
      VAL turn.x IS (2 * ((cell[0] \ grid.line) - low.x)) > (w - 1) :
      VAL turn.y IS (2 * ((cell[0] / grid.line) - low.y)) > (h - 1) :
      SEQ i = 0 FOR found
        SEQ
          x := (cell[i] \ grid.line) - low.x
          y := (cell[i] / grid.line) - low.y
          IF
            turn.x
              x := (w - 1) - x
            TRUE
              SKIP
          IF
            turn.y
              y := (h - 1) - y
            TRUE
              SKIP
          place[i][0] := (((wide - ((w - 1) * step.x)) + ((5 * room.x) / 6)) / 2) + (x * step.x)
          place[i][1] := (((high - ((h - 1) * step.y)) + room.y) / 2) + (y * step.y)
      --{{{  the PC
      CASE pc
        0, 1, 2, 3
          VAL far.x IS half.x + 52 :
          VAL far.y IS half.y + 43 :
          SEQ
            IF
              pc = 1
                y := step.y
              TRUE
                y := far.y
            IF
              (pc = 3) AND (room.y = 0)
                y := step.y
              TRUE
                SKIP
            place[found][0] := place[0][0] + ([1, 0, -1, 0][pc] * far.x)
            place[found][1] := place[0][1] + ([0, 1, 0, -1][pc] * y)
        ELSE
          SKIP
      --}}}
  :
  --}}}

  SEQ
    random := start
    cols := (wide - 32) / 92
    IF
      cols > (grid.line - 2)
        cols := grid.line - 2
      TRUE
        SKIP
    rows := (high - 20) / 50
    IF
      rows > ((grid.cells / grid.line) - 2)
        rows := (grid.cells / grid.line) - 2
      TRUE
        SKIP
    set.links ()
    near := -1
    pc := -1
    IF
      (cols * rows) < found
        SKIP
      TRUE
        SEQ
          table (near)
          improve ()
          set.places ()
:
--}}}
