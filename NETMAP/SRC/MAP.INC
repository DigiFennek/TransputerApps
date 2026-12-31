-- MAP.INC - paints the map and answers mouse and keyboard
-- needs LETTERS, LOOK, LIST, ARRANGE, GRID and from TBLIB: TBVGA, TBVESA, TBMOUSE, TBPOINT, TBEXIT
--
-- The picture is painted in bands of 32 lines, each time from scratch. Only bands that can
-- have changed are painted, and only what is new goes to the PC. The pointer of the mouse is
-- never in the picture, see TBPOINT.INC
--
-- The mouse comes first: everything that takes longer is done in small parts, and between
-- them breathe looks at the mouse and at the keyboard. It moves the pointer at once and only
-- remembers clicks and keys for later.

VAL band.high IS 32 :
VAL max.wide  IS 800 :
VAL max.high  IS 600 :
VAL head.high IS 24 :                -- lines above the map and below it
VAL foot.high IS 62 :

--{{{  colours: ramps of 8 steps, so all edges are soft
VAL c.paper   IS 0 :                 -- paper to edge of a road
VAL c.edge    IS 7 :
VAL c.fast    IS 8 :                 -- edge to road
VAL c.slow    IS 16 :
VAL c.dark    IS 24 :                -- not measured
VAL c.way     IS 32 :                -- the way to the root
VAL c.memory  IS 40 :                -- town to letters, five of them
VAL c.bar     IS 80 :                -- head and foot to letters
VAL c.sign    IS 88 :                -- white to letters
VAL c.shadow  IS 96 :
VAL c.grid    IS 97 :
VAL c.chosen  IS 98 :
VAL c.black   IS 99 :
VAL c.white   IS 100 :
VAL c.case    IS 101 :               -- the PC
VAL c.seam    IS 102 :
VAL c.screen  IS 103 :
VAL c.green   IS 104 :
VAL c.hot     IS 112 :               -- red to white letters, both ends of the chosen link
--}}}
VAL blink.time IS 4688 :             -- 300 ms in ticks of 64 microseconds
VAL slow.rate IS 1200 :              -- less than this is another colour. 20 Mbit/s: 1700

--{{{  PROC set.colours
PROC set.colours ()
  VAL ramps IS [[[60, 58, 52], [22, 17, 14]], [[22, 17, 14], [63, 51, 14]], [[22, 17, 14], [63, 63, 63]],
                [[22, 17, 14], [38, 38, 38]], [[22, 17, 14], [60, 12,  8]],
                [[50, 50, 48], [ 6,  6,  8]], [[43, 56, 34], [ 6,  8,  4]], [[37, 52, 61], [ 4,  7, 12]],
                [[61, 45, 43], [12,  5,  5]], [[52, 44, 61], [ 8,  4, 12]],
                [[12, 18, 24], [60, 60, 56]], [[63, 63, 63], [ 8,  8, 10]]] :
  [3]INT rgb :
  SEQ
    SEQ r = 0 FOR SIZE ramps
      SEQ i = 0 FOR 8
        SEQ
          SEQ k = 0 FOR 3
            rgb[k] := ((ramps[r][0][k] * (7 - i)) + (ramps[r][1][k] * i)) / 7
          tb.colour ((r * 8) + i, rgb)
    SEQ i = 0 FOR 8
      tb.colour (c.hot + i, [56 + i, 8 + ((55 * i) / 7), 6 + ((57 * i) / 7)])
    tb.colour (c.shadow, [48, 45, 39])
    tb.colour (c.grid, [56, 55, 50])
    tb.colour (c.chosen, [60, 12, 8])
    tb.colour (c.black, [4, 4, 5])
    tb.colour (c.white, [63, 63, 63])
    tb.colour (c.case, [54, 51, 44])
    tb.colour (c.seam, [36, 33, 27])
    tb.colour (c.screen, [4, 10, 6])
    tb.colour (c.green, [18, 58, 24])
:
--}}}
--{{{  INT FUNCTION memory.class
INT FUNCTION memory.class (VAL INT kilobytes)
  INT n :
  VALOF
    IF
      kilobytes < 128
        n := 0
      kilobytes < 1024
        n := 1
      kilobytes < 4096
        n := 2
      kilobytes < 16384
        n := 3
      TRUE
        n := 4
    RESULT n
:
--}}}
--{{{  PROC add.size
PROC add.size ([]BYTE line, INT length, VAL INT kilobytes)
  IF
    (kilobytes >= 1024) AND ((kilobytes \ 1024) = 0)
      SEQ
        add.int (line, length, kilobytes / 1024, 0)
        add (line, length, " MB")
    TRUE
      SEQ
        add.int (line, length, kilobytes, 0)
        add (line, length, " KB")
:
--}}}

--{{{  PROC map
PROC map (VAL INT wide, high, VAL [tb.max][n.size]INT all, VAL INT found, VAL [][i.size]INT info,
          VAL [][4]INT rate, VAL INT problem)
  VAL net IS [all FROM 0 FOR found] :
  VAL X IS 0 :
  VAL Y IS 1 :
  VAL map.high IS high - (head.high + foot.high) :
  VAL foot IS high - foot.high :
  VAL [2][94][font.high]INT fonts IS [font.small, font.bold] :
  VAL small IS 0 :
  VAL bold  IS 1 :

  [max.wide * max.high]BYTE picture :          -- what the PC shows, without the pointer
  [band.high * max.wide]BYTE band :
  INT top :                                    -- first line of the band
  [max.roads][r.size]INT roads :
  INT count, between, half.x, half.y :         -- between: without those from one to itself
  INT port.road, port.end :                    -- the chosen link, and which end. -1: none
  [tb.max][2]INT place :
  [max.roads][2][2]INT sign :                  -- the numbers of the links at both ends
  [max.roads][2]INT middle :                   -- where a road has a bend
  [max.roads]BOOL bend :
  [max.roads][2]INT loop :                     -- where a wire back to the same one is painted
  [tb.max]BOOL on.way :                        -- on the way from the chosen one to the root
  INT chosen, shown, start :                   -- shown: details in the foot. -1: nobody
  BOOL busy :
  BOOL grid :                                  -- a square grid, long roads are cut
  [max.roads][2]INT side :                     -- where a cut road leaves: 0: right, 1: below, 2: left,
                                               -- 3: above. -1: not cut
  INT host.link, pc :                          -- the PC is on this side of the root. 4: somewhere,
                                               -- -1: no room for it, only a sign
  [2]INT host.sign, host.middle :
  BOOL host.bend :
  INT x, y, buttons :                          -- the mouse
  --{{{  what breathe has seen
  BOOL live, mouse, clicked :
  INT click.x, click.y :
  INT key, last.code :                         -- key: scan code, 0: none
  INT looked :                                 -- when
  --}}}
  [(max.high / band.high) + 1][2]INT dirty :   -- the part of each band that has to be painted
  VAL foot.lines IS 7 :
  VAL foot.parts IS ((foot.high + foot.lines) - 1) / foot.lines :
  INT foot.part :                              -- the next part of the foot to paint, foot.parts: ready

  --{{{  painting into the band
  --{{{  PROC fill
  PROC fill (VAL INT x, y, w, h, colour)
    INT from, to :
    SEQ
      from := y - top
      to := from + h
      IF
        from < 0
          from := 0
        TRUE
          SKIP
      IF
        to > band.high
          to := band.high
        TRUE
          SKIP
      IF
        (to > from) AND (((w > 0) AND (x >= 0)) AND ((x + w) <= wide))
          INT done, n :
          SEQ
            --{{{  one line, twice as much with each step
            []BYTE line IS [band FROM (from * wide) + x FOR w] :
            SEQ
              line[0] := BYTE colour
              done := 1
              WHILE done < w
                SEQ
                  n := w - done
                  IF
                    n > done
                      n := done
                    TRUE
                      SKIP
                  [line FROM done FOR n] := [line FROM 0 FOR n]
                  done := done + n
            --}}}
            SEQ j = from + 1 FOR (to - from) - 1
              [band FROM (j * wide) + x FOR w] := [band FROM (from * wide) + x FOR w]
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC text
  PROC text (VAL INT x, y, colour, which, VAL []BYTE string)
    -- colour: the first of a ramp, that is what is behind the letters
    VAL step IS 7 + which :
    VAL all IS colour TIMES #01010101 :
    IF
      ((y + font.high) <= top) OR (y >= (top + band.high))
        SKIP
      TRUE
        SEQ i = 0 FOR SIZE string
          VAL c IS (INT string[i]) - 33 :
          VAL at IS x + (i * step) :
          IF
            ((c < 0) OR (c >= 94)) OR ((at < 0) OR ((at + 8) > wide))
              SKIP
            TRUE
              SEQ j = 0 FOR font.high
                VAL line IS (y + j) - top :
                INT dots, to :
                IF
                  (line < 0) OR (line >= band.high)
                    SKIP
                  TRUE
                    SEQ
                      dots := fonts[which][c][j]
                      IF
                        dots = 0
                          SKIP
                        TRUE
                          -- 4 bits for each pixel become 8 bits, four pixels at once
                          [2]INT eight :
                          SEQ
                            to := dots /\ #FFFF
                            to := (to \/ (to << 8)) /\ #00FF00FF
                            eight[0] := ((to \/ (to << 4)) /\ #07070707) PLUS all
                            to := dots >> 16
                            to := (to \/ (to << 8)) /\ #00FF00FF
                            eight[1] := ((to \/ (to << 4)) /\ #07070707) PLUS all
                            VAL [8]BYTE pixels RETYPES eight :
                            [band FROM (line * wide) + at FOR 8] := pixels
  :
  --}}}
  --{{{  PROC stroke
  PROC stroke (VAL INT ax, ay, bx, by, VAL REAL32 thick, VAL INT colour)
    -- a line with soft edges. colour: 0: edge of a road on the paper, or the ramp of a road
    --{{{  PROC dot
    PROC dot (VAL INT at, level)
      INT old :
      SEQ
        old := INT band[at]
        IF
          level = 7
            band[at] := BYTE (colour + 7)
          level = 0
            SKIP
          colour = 0
            IF
              (old < level) OR (old = c.grid)
                band[at] := BYTE level
              TRUE
                SKIP
          (old = c.edge) OR ((old > colour) AND (old < (colour + level)))
            band[at] := BYTE (colour + level)
          TRUE
            SKIP
    :
    --}}}
    --{{{  PROC run
    PROC run (VAL INT a0, b0, a1, b1, VAL BOOL flat)
      -- a goes from a0 to a1, step by step. flat: a is x, else a is y
      VAL full IS colour + 7 :
      INT slope, half, from, to, b, low, high, first, last :
      SEQ
        slope := 0
        IF
          a1 > a0
            slope := ((b1 - b0) * 65536) / (a1 - a0)
          TRUE
            SKIP
        VAL REAL32 s IS (REAL32 ROUND slope) / 65536.0(REAL32) :
        REAL32 r :
        SEQ
          r := SQRT (1.0(REAL32) + (s * s))
          half := INT ROUND ((r * thick) * 32768.0(REAL32))
        from := a0
        to := a1
        --{{{  only what is in the band
        IF
          NOT flat
            SEQ
              IF
                from < top
                  from := top
                TRUE
                  SKIP
              IF
                to >= (top + band.high)
                  to := top + (band.high - 1)
                TRUE
                  SKIP
          slope = 0
            SKIP
          TRUE
            INT p, q :
            SEQ
              p := a0 + (((((top - 1) - b0) * 65536) - half) / slope)
              q := a0 + (((((top + band.high) - b0) * 65536) + half) / slope)
              IF
                slope < 0
                  SEQ
                    p := a0 + (((((top - 1) - b0) * 65536) - half) / slope)
                    q := a0 + (((((top + band.high) - b0) * 65536) + half) / slope)
                    INT t :
                    SEQ
                      t := p
                      p := q
                      q := t
                TRUE
                  SKIP
              IF
                (p - 1) > from
                  from := p - 1
                TRUE
                  SKIP
              IF
                (q + 1) < to
                  to := q + 1
                TRUE
                  SKIP
        --}}}
        IF
          to >= from
            SEQ
              b := ((b0 * 65536) + 32768) + (slope * (from - a0))
              SEQ a = from FOR (to - from) + 1
                SEQ
                  low := b - half
                  high := b + half
                  first := low >> 16
                  last := high >> 16
                  --{{{  both edges
                  IF
                    first = last
                      SKIP
                    TRUE
                      SEQ e = 0 FOR 2
                        INT k, level :
                        SEQ
                          -- how much of this pixel?
                          IF
                            e = 0
                              SEQ
                                k := first
                                level := (((65536 - (low /\ #FFFF)) * 7) + 32768) >> 16
                            TRUE
                              SEQ
                                k := last
                                level := (((high /\ #FFFF) * 7) + 32768) >> 16
                          IF
                            NOT flat
                              dot (((a - top) * wide) + k, level)
                            (k < top) OR (k >= (top + band.high))
                              SKIP
                            TRUE
                              dot (((k - top) * wide) + a, level)
                  --}}}
                  --{{{  what is between them
                  first := first + 1
                  IF
                    flat
                      SEQ
                        IF
                          first < top
                            first := top
                          TRUE
                            SKIP
                        IF
                          last > (top + band.high)
                            last := top + band.high
                          TRUE
                            SKIP
                        IF
                          last > first
                            INT to :
                            SEQ
                              to := ((first - top) * wide) + a
                              SEQ k = 0 FOR last - first
                                SEQ
                                  band[to] := BYTE full
                                  to := to + wide
                          TRUE
                            SKIP
                    last > first
                      VAL to IS ((a - top) * wide) + first :
                      SEQ k = to FOR last - first
                        band[k] := BYTE full
                    TRUE
                      SKIP
                  --}}}
                  b := b + slope
          TRUE
            SKIP
    :
    --}}}
    INT dx, dy, low, high :
    SEQ
      dx := bx - ax
      dy := by - ay
      low := ay
      high := by
      IF
        ay > by
          SEQ
            low := by
            high := ay
        TRUE
          SKIP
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
      IF
        ((high + 6) < top) OR ((low - 6) >= (top + band.high))
          SKIP
        ((dx = 0) OR (dy = 0)) AND ((thick = 7.0(REAL32)) OR (thick = 4.4(REAL32)))
          --{{{  most roads of the grid: rectangles look the same and are much faster
          INT left, w, h :
          SEQ
            left := ax
            IF
              bx < ax
                left := bx
              TRUE
                SKIP
            w := dx + 1
            h := dy + 1
            IF
              (colour = 0) AND (dx = 0)
                fill (left - 3, low, 7, h, c.edge)
              colour = 0
                fill (left, low - 3, w, 7, c.edge)
              dx = 0
                SEQ
                  fill (left - 2, low, 5, h, colour + 5)
                  fill (left - 1, low, 3, h, colour + 7)
              TRUE
                SEQ
                  fill (left, low - 2, w, 5, colour + 5)
                  fill (left, low - 1, w, 3, colour + 7)
          --}}}
        (dx >= dy) AND (ax <= bx)
          run (ax, ay, bx, by, TRUE)
        dx >= dy
          run (bx, by, ax, ay, TRUE)
        ay <= by
          run (ay, ax, by, bx, FALSE)
        TRUE
          run (by, bx, ay, ax, FALSE)
  :
  --}}}
  --}}}
  --{{{  roads
  --{{{  INT FUNCTION road.colour
  INT FUNCTION road.colour (VAL INT there, back)
    INT colour :
    VALOF
      IF
        (there = 0) OR (back = 0)
          colour := c.dark
        (there < slow.rate) OR (back < slow.rate)
          colour := c.slow
        TRUE
          colour := c.fast
      RESULT colour
  :
  --}}}
  --{{{  PROC ends
  PROC ends (VAL [r.size]INT road, INT ax, ay, bx, by)
    -- wires between the same two transputers run side by side
    VAL lane IS road[r.lane] * 6 :
    INT dx, dy :
    SEQ
      ax := place[road[r.a]][X]
      ay := place[road[r.a]][Y]
      bx := place[road[r.b]][X]
      by := place[road[r.b]][Y]
      dx := bx - ax
      dy := by - ay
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
      IF
        lane = 0
          SKIP
        dx > dy
          SEQ
            ay := ay + lane
            by := by + lane
        TRUE
          SEQ
            ax := ax + lane
            bx := bx + lane
  :
  --}}}
  --{{{  PROC paint.cut
  PROC paint.cut (VAL INT i, e, colour)
    -- a cut road: only a short piece
    VAL who IS roads[i][2 * e] :
    VAL other IS roads[i][2 - (2 * e)] :
    INT ax, ay, bx, by, long :
    SEQ
      ax := sign[i][e][X]
      ay := sign[i][e][Y]
      long := 27
      IF
        other < 10
          long := 20
        TRUE
          SKIP
      CASE side[i][e]
        0
          SEQ
            bx := ax + long
            by := ay
            ax := place[who][X]
        1
          SEQ
            bx := ax
            by := ay + 11
            ay := place[who][Y]
        2
          SEQ
            bx := ax - long
            by := ay
            ax := place[who][X]
        3
          SEQ
            bx := ax
            by := ay - 11
            ay := place[who][Y]
      IF
        bx < 4
          bx := 4
        bx > (wide - 5)
          bx := wide - 5
        TRUE
          SKIP
      stroke (ax, ay, bx, by, 7.0(REAL32), 0)
      stroke (ax, ay, bx, by, 4.4(REAL32), colour)
  :
  --}}}
  --{{{  PROC paint.goal
  PROC paint.goal (VAL INT i, e)
    -- the number of the transputer at the other end of a cut road
    VAL other IS roads[i][2 - (2 * e)] :
    [12]BYTE line :
    INT n, w, x, y :
    SEQ
      n := 0
      add.int (line, n, other, 0)
      w := (n * 8) + 2
      x := sign[i][e][X] + 6
      y := sign[i][e][Y] - 6
      IF
        side[i][e] = 2
          x := sign[i][e][X] - (5 + w)
        TRUE
          SKIP
      INT colour :
      SEQ
        colour := c.bar
        IF
          i = port.road
            colour := c.hot
          TRUE
            SKIP
        fill (x, y, w, 13, colour)
        text (x + 1, y, colour, bold, [line FROM 0 FOR n])
  :
  --}}}
  --{{{  PROC paint.loop
  PROC paint.loop (VAL INT i, colour)
    -- a wire from a transputer to itself, on the free map. The first corner is in loop
    VAL who IS roads[i][r.a] :
    VAL ax IS loop[i][X] :
    INT by, ay :
    SEQ
      IF
        loop[i][Y] < place[who][Y]
          SEQ
            ay := place[who][Y] - (half.y - 2)
            by := ay - 21
        TRUE
          SEQ
            ay := place[who][Y] + (half.y - 2)
            by := ay + 22
      SEQ pass = 0 FOR 2
        VAL REAL32 thick IS [6.0(REAL32), 3.4(REAL32)][pass] :
        VAL ramp IS [0, colour][pass] :
        SEQ
          stroke (ax, ay, ax, by, thick, ramp)
          stroke (ax, by, ax + 20, by, thick, ramp)
          stroke (ax + 20, by, ax + 20, ay, thick, ramp)
  :
  --}}}
  --{{{  PROC paint.road
  PROC paint.road (VAL INT i, VAL BOOL way)
    INT ax, ay, bx, by, colour :
    VAL a IS roads[i][r.a] :
    VAL b IS roads[i][r.b] :
    SEQ
      ends (roads[i], ax, ay, bx, by)
      colour := road.colour (rate[a][roads[i][r.la]], rate[b][roads[i][r.lb]])
      IF
        way OR (i = port.road)
          colour := c.way
        TRUE
          SKIP
      IF
        side[i][0] >= 0
          SEQ e = 0 FOR 2
            paint.cut (i, e, colour)
        a = b
          paint.loop (i, colour)
        TRUE
          SEQ pass = 0 FOR 2
            VAL REAL32 thick IS [7.0(REAL32), 4.4(REAL32)][pass] :
            VAL ramp IS [0, colour][pass] :
            IF
              bend[i]
                SEQ
                  stroke (ax, ay, middle[i][X], middle[i][Y], thick, ramp)
                  stroke (middle[i][X], middle[i][Y], bx, by, thick, ramp)
              TRUE
                stroke (ax, ay, bx, by, thick, ramp)
  :
  --}}}
  --{{{  BOOL FUNCTION is.way
  BOOL FUNCTION is.way (VAL INT i)
    -- does the way from the chosen transputer to the root use this road?
    VAL a IS roads[i][r.a] :
    VAL b IS roads[i][r.b] :
    BOOL yes :
    VALOF
      yes := (on.way[a] AND on.way[b]) AND
             (((net[b][n.parent] = a) AND (net[b][n.link] = roads[i][r.la])) OR
              ((net[a][n.parent] = b) AND (net[a][n.link] = roads[i][r.lb])))
      RESULT yes
  :
  --}}}
  --{{{  PROC set.cuts
  PROC set.cuts (VAL INT near)
    -- in the grid a road to somebody who is not next to it is cut. It gets a side where there is
    -- no other road, and best where there is nobody at all
    VAL ways IS [[1, 0], [0, 1], [-1, 0], [0, -1]] :
    [tb.max][4]INT next :                      -- who is there? -1: nobody
    [tb.max][4]BOOL used :
    --{{{  PROC toward
    PROC toward (VAL INT a, b, INT w)
      -- in which direction is b, if they are next to each other? Otherwise -1
      SEQ
        w := -1
        SEQ k = 0 FOR 4
          IF
            next[a][k] = b
              w := k
            TRUE
              SKIP
    :
    --}}}
    SEQ
      --{{{  who is next to whom?
      SEQ i = 0 FOR found
        SEQ
          next[i] := [-1, -1, -1, -1]
          used[i] := [FALSE, FALSE, FALSE, FALSE]
          SEQ w = 0 FOR 4
            INT best :
            SEQ
              best := near
              SEQ j = 0 FOR found
                VAL dx IS place[j][X] - place[i][X] :
                VAL dy IS place[j][Y] - place[i][Y] :
                VAL ahead IS (dx * ways[w][X]) + (dy * ways[w][Y]) :
                VAL beside IS (dx * ways[w][Y]) + (dy * ways[w][X]) :
                IF
                  ((ahead > 0) AND (beside = 0)) AND (ahead <= best)
                    SEQ
                      best := ahead
                      next[i][w] := j
                  TRUE
                    SKIP
      --}}}
      IF
        host.link < 0
          SKIP
        TRUE
          --{{{  the PC takes one side of the root
          INT w :
          SEQ
            w := pc
            IF
              pc < 0
                w := 2                         -- the sign is at the left
              TRUE
                next[0][w] := -1
            used[0][w] := pc >= 0
            IF
              pc < 0
                SKIP
              TRUE
                SEQ i = 1 FOR found - 1
                  IF
                    next[i][(w + 2) /\ 3] = 0
                      next[i][(w + 2) /\ 3] := -1
                    TRUE
                      SKIP
          --}}}
      SEQ i = 0 FOR count
        INT w :
        SEQ
          toward (roads[i][r.a], roads[i][r.b], w)
          side[i] := [w, w]
          IF
            w >= 0
              SEQ
                used[roads[i][r.a]][w] := TRUE
                used[roads[i][r.b]][(w + 2) /\ 3] := TRUE
            TRUE
              SKIP
      SEQ i = 0 FOR count
        IF
          side[i][0] >= 0
            side[i] := [-1, -1]
          TRUE
            SEQ e = 0 FOR 2
              VAL a IS roads[i][2 * e] :
              VAL b IS roads[i][2 - (2 * e)] :
              INT best, value, dx, dy :
              SEQ
                best := MOSTNEG INT
                dx := place[b][X] - place[a][X]
                dy := place[b][Y] - place[a][Y]
                SEQ w = 0 FOR 4
                  IF
                    used[a][w]
                      SKIP
                    TRUE
                      SEQ
                        -- it leaves the map on the far side, like the sea on a map of the world
                        value := -((dx * ways[w][X]) + (dy * ways[w][Y]))
                        IF
                          next[a][w] < 0
                            value := value + 10000
                          TRUE
                            SKIP
                        IF
                          value > best
                            SEQ
                              best := value
                              side[i][e] := w
                          TRUE
                            SKIP
                --{{{  the sign
                VAL w IS side[i][e] :
                INT shift :
                SEQ
                  used[a][w] := TRUE
                  shift := 0                   -- somebody is opposite: room for both
                  IF
                    next[a][w] < 0
                      IF
                        (w /\ 1) = 1
                          shift := -9
                        TRUE
                          SKIP
                    TRUE
                      shift := [-9, 7, 9, -26][w]
                  sign[i][e][X] := place[a][X] + (ways[w][X] * (half.x + 7))
                  sign[i][e][Y] := place[a][Y] + (ways[w][Y] * (half.y + 8))
                  IF
                    (w /\ 1) = 0
                      sign[i][e][Y] := sign[i][e][Y] + shift
                    TRUE
                      sign[i][e][X] := sign[i][e][X] + shift
                --}}}
  :
  --}}}
  --{{{  PROC set.signs
  PROC set.signs ()
    -- where a road leaves the transputer
    INT ax, ay, bx, by, dx, dy, w, h, t :
    SEQ i = 0 FOR between
      SEQ
        ends (roads[i], ax, ay, bx, by)
        IF
          grid
            bend[i] := FALSE
          TRUE
            find.bend (ax, ay, bx, by, place, found + (INT (pc >= 0)), roads[i][r.a], roads[i][r.b], half.x + 5, half.y + 5,
                       wide, head.high + 6, foot - 6, middle[i][X], middle[i][Y], bend[i])
        SEQ e = 0 FOR [2, 0][INT (side[i][0] >= 0)]
          SEQ
            dx := bx - ax
            dy := by - ay
            IF
              bend[i]
                SEQ
                  dx := middle[i][X] - ax
                  dy := middle[i][Y] - ay
              TRUE
                SKIP
            w := dx
            h := dy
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
            -- t: part of the road below the transputer, in 1/4096
            IF
              (w * (half.y + 9)) > (h * (half.x + 7))
                t := ((half.x + 7) * 4096) / w
              h > 0
                t := ((half.y + 9) * 4096) / h
              TRUE
                t := 0
            sign[i][e][X] := ax + ((dx * t) / 4096)
            sign[i][e][Y] := ay + ((dy * t) / 4096)
            IF
              (dx = 0) AND (h < ((2 * half.y) + 29))
                -- one above the other: side by side, there is not enough room
                IF
                  dy > 0
                    sign[i][e][X] := ax - 6
                  TRUE
                    sign[i][e][X] := ax + 6
              TRUE
                SKIP
            --{{{  now from the other end
            t := ax
            ax := bx
            bx := t
            t := ay
            ay := by
            by := t
            --}}}
  :
  --}}}
  --{{{  PROC set.loops
  PROC set.loops ()
    -- of four corners the one that is far away from all signs of this transputer
    INT best, near, d, x, y :
    SEQ i = between FOR count - between
      VAL who IS roads[i][r.a] :
      SEQ
        bend[i] := FALSE
        best := -1
        SEQ c = 0 FOR 4
          SEQ
            x := place[who][X] + [-29, 9, -29, 9][c]
            y := place[who][Y] + ([-1, -1, 1, 1][c] * (half.y + 8))
            near := 9999
            IF
              ((y - 18) < head.high) OR ((y + 18) > foot)
                near := 0                      -- there is no room
              TRUE
                SKIP
            SEQ k = 0 FOR i
              SEQ e = 0 FOR 2
                IF
                  roads[k][2 * e] = who
                    INT dx, dy :
                    SEQ
                      dx := sign[k][e][X] - (x + 10)
                      dy := sign[k][e][Y] - y
                      d := (dx * dx) + (dy * dy)
                      IF
                        d < near
                          near := d
                        TRUE
                          SKIP
                  TRUE
                    SKIP
            IF
              near > best
                SEQ
                  best := near
                  loop[i] := [x, y]
                  sign[i][0] := [x, y]
                  sign[i][1] := [x + 20, y]
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC paint.sign
  PROC paint.sign (VAL [2]INT at, VAL INT number, VAL BOOL hot)
    IF
      hot
        SEQ
          fill (at[X] - 7, at[Y] - 8, 15, 17, c.sign)
          fill (at[X] - 6, at[Y] - 7, 13, 15, c.hot)
          text (at[X] - 4, at[Y] - 6, c.hot, bold, [BYTE (number + (INT '0'))])
      TRUE
        SEQ
          fill (at[X] - 5, at[Y] - 6, 11, 13, c.edge)
          fill (at[X] - 4, at[Y] - 5, 9, 11, c.sign)
          text (at[X] - 3, at[Y] - 6, c.sign, small, [BYTE (number + (INT '0'))])
  :
  --}}}
  --}}}
  --{{{  the PC
  --{{{  PROC set.host
  PROC set.host ()
    -- where the link to the PC leaves the root. If there is no room for the PC, at the left
    INT dx, dy, w, h, t :
    SEQ
      host.bend := FALSE
      dx := -100
      dy := 0
      IF
        pc < 0
          SKIP
        TRUE
          SEQ
            IF
              grid
                SKIP
              TRUE
                find.bend (place[0][X], place[0][Y], place[found][X], place[found][Y], place, found, 0, 0,
                           half.x + 5, half.y + 5, wide, head.high + 6, foot - 6,
                           host.middle[X], host.middle[Y], host.bend)
            IF
              host.bend
                SEQ
                  dx := host.middle[X] - place[0][X]
                  dy := host.middle[Y] - place[0][Y]
              TRUE
                SEQ
                  dx := place[found][X] - place[0][X]
                  dy := place[found][Y] - place[0][Y]
      w := dx
      h := dy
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
      IF
        (w * (half.y + 9)) > (h * (half.x + 7))
          t := ((half.x + 7) * 4096) / w
        h > 0
          t := ((half.y + 9) * 4096) / h
        TRUE
          t := 0
      host.sign[X] := place[0][X] + ((dx * t) / 4096)
      host.sign[Y] := place[0][Y] + ((dy * t) / 4096)
  :
  --}}}
  --{{{  PROC paint.host
  PROC paint.host ()
    -- the road to the PC. Nobody has measured it
    VAL ax IS place[0][X] :
    VAL ay IS place[0][Y] :
    SEQ pass = 0 FOR 2
      VAL REAL32 thick IS [7.0(REAL32), 4.4(REAL32)][pass] :
      VAL ramp IS [0, c.dark][pass] :
      IF
        pc < 0
          stroke (ax, ay, host.sign[X] - 20, ay, thick, ramp)
        host.bend
          SEQ
            stroke (ax, ay, host.middle[X], host.middle[Y], thick, ramp)
            stroke (host.middle[X], host.middle[Y], place[found][X], place[found][Y], thick, ramp)
        TRUE
          stroke (ax, ay, place[found][X], place[found][Y], thick, ramp)
  :
  --}}}
  --{{{  PROC paint.pc
  PROC paint.pc ()
    -- an IBM PC: monitor, system unit with two drives and keyboard. 48 x 40 pixels
    --{{{  PROC box
    PROC box (VAL INT x, y, w, h, colour)
      SEQ
        fill (x, y, w, h, c.edge)
        fill (x + 1, y + 1, w - 2, h - 2, colour)
    :
    --}}}
    IF
      pc < 0
        SEQ
          fill (host.sign[X] - 23, host.sign[Y] - 6, 18, 13, c.bar)
          text (host.sign[X] - 22, host.sign[Y] - 6, c.bar, bold, "PC")
          paint.sign (host.sign, host.link, port.road = max.roads)
      TRUE
        VAL left IS place[found][X] - 24 :
        VAL up   IS place[found][Y] - 20 :
        SEQ
          fill (left + 12, up + 3, 30, 20, c.shadow)
          fill (left + 3, up + 23, 48, 13, c.shadow)
          --{{{  monitor
          box (left + 9, up, 30, 21, c.case)
          box (left + 12, up + 3, 20, 15, c.screen)
          fill (left + 34, up + 4, 3, 2, c.seam)
          fill (left + 34, up + 8, 3, 2, c.seam)
          -- A>
          fill (left + 16, up + 6, 1, 1, c.green)
          fill (left + 15, up + 7, 1, 4, c.green)
          fill (left + 17, up + 7, 1, 4, c.green)
          fill (left + 16, up + 8, 1, 1, c.green)
          fill (left + 19, up + 7, 1, 1, c.green)
          fill (left + 20, up + 8, 1, 1, c.green)
          fill (left + 19, up + 9, 1, 1, c.green)
          fill (left + 22, up + 10, 3, 1, c.green)
          --}}}
          --{{{  system unit
          box (left, up + 20, 48, 13, c.case)
          fill (left + 3, up + 23, 8, 3, c.bar + 1)
          fill (left + 3, up + 29, 18, 1, c.seam)
          fill (left + 3, up + 27, 18, 1, c.seam)
          SEQ i = 0 FOR 2
            VAL at IS left + (23 + (i * 12)) :
            SEQ
              fill (at, up + 22, 11, 9, c.black)
              fill (at + 1, up + 26, 9, 1, c.seam)
              fill (at + 4, up + 25, 3, 3, c.seam)
          --}}}
          --{{{  keyboard
          box (left + 3, up + 34, 42, 7, c.case)
          fill (left + 6, up + 36, 26, 1, c.seam)
          fill (left + 6, up + 38, 26, 1, c.seam)
          fill (left + 34, up + 36, 8, 1, c.seam)
          fill (left + 34, up + 38, 8, 1, c.seam)
          --}}}
          paint.sign (host.sign, host.link, port.road = max.roads)
  :
  --}}}
  --}}}
  --{{{  PROC paint.town
  PROC paint.town (VAL INT i)
    VAL colour IS c.memory + (8 * memory.class (info[i][i.memory])) :
    VAL left IS place[i][X] - half.x :
    VAL up   IS place[i][Y] - half.y :
    VAL w IS 2 * half.x :
    VAL h IS 2 * half.y :
    [20]BYTE line :
    INT n :
    IF
      ((up + (h + 4)) < top) OR ((up - 3) >= (top + band.high))
        SKIP
      TRUE
        SEQ
          fill (left + 3, up + 3, w, h, c.shadow)
          IF
            i = chosen
              fill (left - 3, up - 3, w + 6, h + 6, c.chosen)
            on.way[i] OR ((port.road >= 0) AND ((port.road < count) AND
                          ((roads[port.road][r.a] = i) OR (roads[port.road][r.b] = i))))
              fill (left - 1, up - 1, w + 2, h + 2, c.chosen)
            TRUE
              SKIP
          fill (left, up, w, h, c.edge)
          fill (left + 1, up + 1, w - 2, h - 2, colour)
          n := 0
          add.int (line, n, i, 0)
          VAL three IS half.y >= 21 :
          INT gap :
          SEQ
            gap := h / 2
            IF
              three
                gap := (h - 2) / 3
              TRUE
                SKIP
            text (left + 4, up + 1, colour, bold, [line FROM 0 FOR n])
            IF
              (i = 0) AND three
                text ((left + w) - 32, up + 1, colour, small, "root")
              TRUE
                SKIP
            n := 0
            add.name (line, n, info[i])
            text (left + 4, up + gap, colour, small, [line FROM 0 FOR n])
            n := 0
            add.size (line, n, info[i][i.memory])
            IF
              three
                text (left + 4, up + (2 * gap), colour, small, [line FROM 0 FOR n])
              TRUE
                SEQ                            -- short: 128K
                  line[n - 3] := line[n - 2]
                  n := n - 2
                  text ((left + w) - (3 + (n * 7)), up + 2, colour, small, [line FROM 0 FOR n])
  :
  --}}}
  --{{{  head and foot
  --{{{  PROC paint.head
  PROC paint.head ()
    VAL types IS [414, 425, 400, 800, 801, 805, 0] :
    [120]BYTE line :
    INT n, many, sum :
    SEQ
      fill (0, 0, wide, head.high, c.bar)
      n := 0
      add.int (line, n, found, 0)
      add (line, n, " transputers:")
      SEQ t = 0 FOR SIZE types
        SEQ
          many := 0
          SEQ i = 0 FOR found
            IF
              info[i][i.type] = types[t]
                many := many + 1
              TRUE
                SKIP
          IF
            many = 0
              SKIP
            TRUE
              SEQ
                add (line, n, "  ")
                add.int (line, n, many, 0)
                add (line, n, " x T")
                IF
                  types[t] = 0
                    add (line, n, "???")
                  TRUE
                    add.int (line, n, types[t], 0)
      sum := 0
      many := 0
      SEQ i = 0 FOR found
        SEQ
          sum := sum + info[i][i.memory]
          many := many + info[i][i.clock]
      add (line, n, "   ")
      add.int (line, n, (many + 5) / 10, 0)
      add (line, n, " MHz   ")
      IF
        sum < 10240
          add.size (line, n, sum)
        TRUE
          SEQ
            add.tenths (line, n, (sum * 10) / 1024)
            add (line, n, " MB")
      text (8, 5, c.bar, bold, [line FROM 0 FOR n])
  :
  --}}}
  --{{{  PROC paint.legend
  PROC paint.legend ()
    -- nobody is chosen: what do the colours mean, and which keys are there?
    [120]BYTE line :
    INT n, at, last, next, many, low, high :
    BOOL slow, dark :
    SEQ
      --{{{  all sizes of memory, the smallest first
      at := 8
      last := -1
      many := 1
      WHILE many > 0
        SEQ
          next := MOSTPOS INT
          many := 0
          SEQ i = 0 FOR found
            VAL size IS info[i][i.memory] :
            IF
              size <= last
                SKIP
              size < next
                SEQ
                  next := size
                  many := 1
              size = next
                many := many + 1
              TRUE
                SKIP
          last := next
          IF
            (many > 0) AND (at < (wide - 130))
              SEQ
                fill (at, foot + 7, 18, 11, c.memory + (8 * memory.class (next)))
                n := 0
                add.int (line, n, many, 0)
                add (line, n, " x ")
                add.size (line, n, next)
                text (at + 24, foot + 6, c.bar, small, [line FROM 0 FOR n])
                at := (at + 44) + (n * 7)
            TRUE
              SKIP
      --}}}
      --{{{  the roads
      low := MOSTPOS INT
      high := 0
      slow := FALSE
      dark := FALSE
      SEQ i = 0 FOR count
        SEQ e = 0 FOR 2
          VAL r IS rate[roads[i][2 * e]][roads[i][(2 * e) + 1]] :
          SEQ
            slow := slow OR ((r > 0) AND (r < slow.rate))
            dark := dark OR (r = 0)
            IF
              r > high
                high := r
              TRUE
                SKIP
            IF
              (r > 0) AND (r < low)
                low := r
              TRUE
                SKIP
      n := 0
      add.int (line, n, count, 0)
      add (line, n, " links")
      IF
        high > 0
          SEQ
            add (line, n, ", ")
            add.rate (line, n, low)
            add (line, n, " to ")
            add.rate (line, n, high)
            add (line, n, " MB/s in each direction")
        TRUE
          SKIP
      fill (8, foot + 27, 18, 5, c.fast + 7)
      text (32, foot + 23, c.bar, small, [line FROM 0 FOR n])
      at := 52 + (n * 7)
      IF
        slow
          SEQ
            fill (at, foot + 27, 18, 5, c.slow + 7)
            text (at + 24, foot + 23, c.bar, small, "below 1.20")
            at := at + 114
        TRUE
          SKIP
      IF
        dark
          SEQ
            fill (at, foot + 27, 18, 5, c.dark + 7)
            text (at + 24, foot + 23, c.bar, small, "not measured")
            at := at + 128
        TRUE
          SKIP
      IF
        IF i = 0 FOR count
          side[i][0] >= 0
            SEQ
              fill (at + 11, foot + 27, 26, 5, c.fast + 7)
              paint.sign ([at + 5, foot + 30], 1, FALSE)
              fill (at + 11, foot + 24, 18, 13, c.bar)
              text (at + 12, foot + 24, c.bar, bold, "23")
              text (at + 44, foot + 23, c.bar, small, "goes on at No 23")
        TRUE
          SKIP
      --}}}
      IF
        busy
          text (8, foot + 42, c.bar, bold, "Looking for another map ...")
        problem = 1
          text (8, foot + 42, c.bar, bold, "There are more than 64 transputers")
        problem = 2
          text (8, foot + 42, c.bar, bold, "Some transputers are too far away from the root")
        problem = 3
          text (8, foot + 42, c.bar, bold, "A transputer does not answer any more, the map may not be complete")
        TRUE
          text (8, foot + 42, c.bar, small, "Click a transputer or a link, or cursor keys and 0 to 3   N: another map   ESC: end")
  :
  --}}}
  --{{{  PROC paint.details
  PROC paint.details (VAL INT i)
    [140]BYTE line :
    INT n, at :
    SEQ
      n := 0
      add (line, n, "No ")
      add.int (line, n, i, 0)
      text (8, foot + 5, c.bar, bold, [line FROM 0 FOR n])
      at := 24 + (n * 8)
      --{{{  type, memory and the way to the root
      n := 0
      add.name (line, n, info[i])
      add (line, n, " MHz   ")
      add.size (line, n, info[i][i.memory])
      IF
        info[i][i.cycles] > 0
          SEQ
            add (line, n, " with ")
            add.tenths (line, n, info[i][i.cycles])
            add (line, n, " cycles")
        TRUE
          SKIP
      IF
        i = 0
          add (line, n, "   the root, at the PC")
        TRUE
          INT to :
          SEQ
            add (line, n, "   way: ")
            add.int (line, n, i, 0)
            to := i
            WHILE to <> 0
              SEQ
                to := net[to][n.parent]
                add (line, n, "-")
                add.int (line, n, to, 0)
      text (at, foot + 5, c.bar, small, [line FROM 0 FOR n])
      --}}}
      SEQ k = 0 FOR 4
        VAL wire IS net[i][n.wires + k] :
        SEQ
          n := 0
          add (line, n, "link ")
          add.int (line, n, k, 0)
          CASE wire
            w.host
              add (line, n, "  PC")
            w.open
              add (line, n, "  open")
            w.unknown
              add (line, n, "  not known")
            ELSE
              SEQ
                add (line, n, "  No ")
                add.int (line, n, wire >> 2, 0)
                add (line, n, " link ")
                add.int (line, n, wire /\ 3, 0)
                IF
                  rate[i][k] = 0
                    SKIP
                  TRUE
                    SEQ
                      WHILE n < 22
                        add (line, n, " ")
                      add (line, n, "out ")
                      add.rate (line, n, rate[i][k])
                      add (line, n, "  in ")
                      add.rate (line, n, rate[wire >> 2][wire /\ 3])
                      add (line, n, " MB/s")
          text (8 + ((k /\ 1) * (wide / 2)), foot + (23 + ((k >> 1) * 18)), c.bar, small, [line FROM 0 FOR n])
  :
  --}}}
  --{{{  PROC paint.port
  PROC paint.port ()
    -- both ends of the chosen link
    [140]BYTE line :
    INT n :
    IF
      port.road = max.roads
        SEQ
          n := 0
          add (line, n, "No 0 link ")
          add.int (line, n, host.link, 0)
          add (line, n, "  -  PC")
          text (8, foot + 5, c.bar, bold, [line FROM 0 FOR n])
      TRUE
        VAL road IS roads[port.road] :
        VAL a IS road[2 * port.end] :
        VAL la IS road[(2 * port.end) + 1] :
        VAL b IS road[2 - (2 * port.end)] :
        VAL lb IS road[3 - (2 * port.end)] :
        SEQ
          n := 0
          add (line, n, "No ")
          add.int (line, n, a, 0)
          add (line, n, " link ")
          add.int (line, n, la, 0)
          add (line, n, "  -  No ")
          add.int (line, n, b, 0)
          add (line, n, " link ")
          add.int (line, n, lb, 0)
          text (8, foot + 5, c.bar, bold, [line FROM 0 FOR n])
          SEQ e = 0 FOR 2
            VAL i IS [a, b][e] :
            VAL k IS [la, lb][e] :
            SEQ
              n := 0
              add (line, n, "No ")
              add.int (line, n, i, 0)
              add (line, n, "  ")
              add.name (line, n, info[i])
              add (line, n, " MHz  ")
              add.size (line, n, info[i][i.memory])
              IF
                rate[i][k] = 0
                  SKIP
                TRUE
                  SEQ
                    WHILE n < 32
                      add (line, n, " ")
                    add (line, n, "sends ")
                    add.rate (line, n, rate[i][k])
                    add (line, n, " MB/s")
              text (8, foot + (23 + (e * 18)), c.bar, small, [line FROM 0 FOR n])
  :
  --}}}
  --}}}
  --{{{  PROC send
  PROC send (CHAN OF BOOL posted, VAL INT x0, y0, n)
    -- a part of a line of the picture, with the pointer
    [max.wide]BYTE pixels :
    SEQ
      [pixels FROM 0 FOR n] := [picture FROM (y0 * wide) + x0 FOR n]
      tb.pointer ([pixels FROM 0 FOR n], x0, y0, x, y, c.black, c.white)
      tb.screen.post (posted, x0, y0, [pixels FROM 0 FOR n])
  :
  --}}}
  VAL max.parts IS 40 :
  --{{{  PROC compare
  PROC compare (VAL []BYTE new.line, []BYTE old.line, [max.parts][2]INT parts, INT many)
    -- which parts of this line are new? They are copied, too. The size is a multiple of 16.
    -- Less than 100 old bytes are sent with the others: one more packet takes longer
    VAL []INT new RETYPES new.line :
    []INT old RETYPES old.line :
    INT first, last, i :
    SEQ
      many := 0
      first := -1
      last := 0
      i := 0
      WHILE i < (SIZE new)
        SEQ
          IF
            VAL [4]INT a IS [new FROM i FOR 4] :
            VAL [4]INT b IS [old FROM i FOR 4] :
            (((a[0] >< b[0]) \/ (a[1] >< b[1])) \/ ((a[2] >< b[2]) \/ (a[3] >< b[3]))) = 0
              SKIP
            TRUE
              SEQ k = i FOR 4
                IF
                  new[k] = old[k]
                    SKIP
                  TRUE
                    SEQ
                      old[k] := new[k]
                      IF
                        first < 0
                          first := k
                        TRUE
                          SKIP
                      last := k
          i := i + 4
          IF
            (first >= 0) AND (((i - last) > 24) OR (i = (SIZE new)))
              SEQ
                parts[many] := [first, (last - first) + 1]
                many := many + 1
                first := -1
            TRUE
              SKIP
  :
  --}}}
  --{{{  PROC move.pointer
  PROC move.pointer (VAL INT old.x, old.y)
    -- the lines of the old and of the new place again. Mostly they are the same
    [2][4]INT part :                           -- x, y, width, height
    INT parts :
    CHAN OF BOOL posted :
    SEQ
      part[0] := [old.x, old.y, tb.arrow.x, tb.arrow.y]
      part[1] := [x, y, tb.arrow.x, tb.arrow.y]
      parts := 2
      VAL dx IS x - old.x :
      VAL dy IS y - old.y :
      IF
        ((dx > (-24)) AND (dx < 24)) AND ((dy > (-tb.arrow.y)) AND (dy < tb.arrow.y))
          SEQ
            parts := 1
            part[0][2] := tb.arrow.x + dx
            part[0][3] := tb.arrow.y + dy
            IF
              dx < 0
                SEQ
                  part[0][0] := x
                  part[0][2] := tb.arrow.x - dx
              TRUE
                SKIP
            IF
              dy < 0
                SEQ
                  part[0][1] := y
                  part[0][3] := tb.arrow.y - dy
              TRUE
                SKIP
        TRUE
          SKIP
      PAR
        tb.screen.answers (posted)
        SEQ
          SEQ p = 0 FOR parts
            SEQ j = part[p][1] FOR part[p][3]
              INT n :
              SEQ
                n := wide - part[p][0]
                IF
                  n > part[p][2]
                    n := part[p][2]
                  TRUE
                    SKIP
                IF
                  (j < high) AND (n > 0)
                    send (posted, part[p][0], j, n)
                  TRUE
                    SKIP
          posted ! FALSE
  :
  --}}}
  --{{{  PROC breathe
  PROC breathe (VAL INT ticks)
    -- looks at mouse and keyboard, if the last time was so many ticks of 64 microseconds ago
    TIMER clock :
    INT now, code, old.x, old.y, old.buttons :
    BYTE value, result :
    SEQ
      clock ? now
      IF
        live AND ((now MINUS looked) >= ticks)
          SEQ
            IF
              mouse
                SEQ
                  old.x := x
                  old.y := y
                  old.buttons := buttons
                  tb.mouse.look (x, y, buttons)
                  IF
                    (x = old.x) AND (y = old.y)
                      SKIP
                    TRUE
                      move.pointer (old.x, old.y)
                  IF
                    ((buttons /\ 1) = 0) OR ((old.buttons /\ 1) <> 0)
                      SKIP
                    TRUE
                      SEQ
                        clicked := TRUE
                        click.x := x
                        click.y := y
              TRUE
                SKIP
            dos.port.read (fs, ts, #60(INT16), value, result)
            code := INT value
            IF
              code = last.code
                SKIP
              TRUE
                SEQ
                  last.code := code
                  IF
                    code < 128                 -- otherwise somebody lets it go
                      key := code
                    TRUE
                      SKIP
                  tb.interrupt (#21(INT16), #0C00, 0, 0, 0)    -- empty the keyboard buffer
            clock ? looked
        TRUE
          SKIP
  :
  --}}}
  VAL paint.ticks IS 250 :                     -- 16 ms from one look to the next while painting
  --{{{  PROC send.lines
  PROC send.lines (VAL INT first, lines, from, to)
    -- these lines of the band to the PC, if they are new. Columns: from and to are
    -- multiples of 16
    CHAN OF BOOL posted :
    PAR
      tb.screen.answers (posted)
      SEQ
        SEQ line = first FOR lines
          [max.parts][2]INT parts :            -- first word and number of words
          INT many :
          SEQ
            compare ([band FROM ((line - top) * wide) + from FOR to - from],
                     [picture FROM (line * wide) + from FOR to - from], parts, many)
            SEQ i = 0 FOR many
              send (posted, from + (parts[i][0] * 4), line, parts[i][1] * 4)
        posted ! FALSE
  :
  --}}}
  --{{{  PROC mark
  PROC mark (VAL INT x0, y0, x1, y1)
    -- this part of the map has to be painted
    VAL last IS (foot - 1) / band.high :
    INT from, to :
    SEQ
      from := y0 / band.high
      to := y1 / band.high
      IF
        y0 < 0
          from := 0
        TRUE
          SKIP
      IF
        to > last
          to := last
        TRUE
          SKIP
      IF
        to >= from
          SEQ b = from FOR (to - from) + 1
            SEQ
              IF
                x0 < dirty[b][0]
                  dirty[b][0] := x0
                TRUE
                  SKIP
              IF
                x1 > dirty[b][1]
                  dirty[b][1] := x1
                TRUE
                  SKIP
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC mark.chosen
  PROC mark.chosen ()
    -- everything that is red
    --{{{  PROC around
    PROC around (VAL [2]INT a, b, VAL INT room)
      INT x0, y0, x1, y1 :
      SEQ
        x0 := a[X]
        x1 := b[X]
        IF
          x0 > x1
            SEQ
              x0 := b[X]
              x1 := a[X]
          TRUE
            SKIP
        y0 := a[Y]
        y1 := b[Y]
        IF
          y0 > y1
            SEQ
              y0 := b[Y]
              y1 := a[Y]
          TRUE
            SKIP
        mark (x0 - room, y0 - room, x1 + room, y1 + room)
    :
    --}}}
    SEQ
      SEQ i = 0 FOR found
        IF
          on.way[i] OR (i = chosen)
            mark (place[i][X] - (half.x + 5), place[i][Y] - (half.y + 5), place[i][X] + (half.x + 5), place[i][Y] + (half.y + 5))
          TRUE
            SKIP
      SEQ i = 0 FOR count
        VAL a IS roads[i][r.a] :
        VAL b IS roads[i][r.b] :
        SEQ
          IF
            i = port.road
              SEQ e = 0 FOR 2
                VAL t IS roads[i][2 * e] :
                mark (place[t][X] - (half.x + 5), place[t][Y] - (half.y + 5), place[t][X] + (half.x + 5), place[t][Y] + (half.y + 5))
            TRUE
              SKIP
          IF
            NOT ((i = port.road) OR is.way (i))
              SKIP
            (side[i][0] >= 0) OR (a = b)
              SEQ e = 0 FOR 2
                around (sign[i][e], sign[i][e], 32)
            bend[i]
              SEQ
                around (place[a], middle[i], 12)
                around (middle[i], place[b], 12)
            TRUE
              around (place[a], place[b], 12)
      IF
        port.road = max.roads
          around (host.sign, host.sign, 28)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC paint
  PROC paint ()
    -- the marked parts of the map
    SEQ b = 0 FOR ((foot - 1) / band.high) + 1
      IF
        dirty[b][0] >= dirty[b][1]
          SKIP
        TRUE
          INT lines, from, to :
          SEQ
            top := b * band.high
            lines := foot - top
            IF
              lines > band.high
                lines := band.high
              TRUE
                SKIP
            --{{{  the columns
            from := dirty[b][0]
            to := dirty[b][1]
            IF
              from < 0
                from := 0
              TRUE
                from := (from / 16) * 16
            to := ((to + 15) / 16) * 16
            IF
              to > wide
                to := wide
              TRUE
                SKIP
            dirty[b] := [MOSTPOS INT, 0]
            --}}}
            --{{{  paint the band
            fill (0, top, wide, band.high, c.paper)
            SEQ i = 1 FOR (wide / 80) - 1
              fill (i * 80, top, 1, band.high, c.grid)
            SEQ i = 0 FOR (high / 80) + 1
              fill (0, head.high + (i * 80), wide, 1, c.grid)
            IF
              host.link >= 0
                paint.host ()
              TRUE
                SKIP
            SEQ i = 0 FOR count
              SEQ
                IF
                  is.way (i)
                    SKIP
                  TRUE
                    paint.road (i, FALSE)
                breathe (paint.ticks)
            SEQ i = 0 FOR count
              IF
                is.way (i)
                  paint.road (i, TRUE)
                TRUE
                  SKIP
            SEQ i = 0 FOR found
              SEQ
                paint.town (i)
                breathe (paint.ticks)
            SEQ i = 0 FOR count
              SEQ
                SEQ e = 0 FOR 2
                  SEQ
                    IF
                      side[i][e] >= 0
                        paint.goal (i, e)
                      TRUE
                        SKIP
                    paint.sign (sign[i][e], roads[i][(2 * e) + 1], i = port.road)
                breathe (paint.ticks)
            IF
              host.link >= 0
                paint.pc ()
              TRUE
                SKIP
            IF
              top < head.high
                paint.head ()
              TRUE
                SKIP
            --}}}
            SEQ part = 0 FOR (lines + 7) / 8
              VAL first IS part * 8 :
              INT n :
              SEQ
                n := lines - first
                IF
                  n > 8
                    n := 8
                  TRUE
                    SKIP
                send.lines (top + first, n, from, to)
                breathe (paint.ticks)
  :
  --}}}
  --{{{  PROC paint.foot
  PROC paint.foot ()
    -- the next part of the foot: some lines of it
    INT first, lines :
    SEQ
      first := foot.part * foot.lines
      lines := foot.high - first
      IF
        lines > foot.lines
          lines := foot.lines
        TRUE
          SKIP
      top := foot + first
      fill (0, top, wide, lines, c.bar)
      IF
        busy
          paint.legend ()
        shown >= 0
          paint.details (shown)
        port.road >= 0
          paint.port ()
        TRUE
          paint.legend ()
      send.lines (top, lines, 0, wide)
      foot.part := foot.part + 1
  :
  --}}}
  --{{{  PROC paint.all
  PROC paint.all ()
    SEQ
      mark (0, 0, wide, high)
      paint ()
      foot.part := 0
  :
  --}}}
  --{{{  PROC choose
  PROC choose (VAL INT i, road, end)
    -- a transputer, or a link, or -1, -1
    INT at :
    SEQ
      mark.chosen ()                           -- that was red until now
      chosen := i
      shown := i
      port.road := road
      port.end := end
      SEQ k = 0 FOR found
        on.way[k] := FALSE
      IF
        i < 0
          SKIP
        TRUE
          SEQ
            at := i
            WHILE at <> 0
              SEQ
                on.way[at] := TRUE
                at := net[at][n.parent]
            on.way[0] := TRUE
      mark.chosen ()
      foot.part := 0
      WHILE foot.part < foot.parts                      -- the foot first, it is fast
        SEQ
          paint.foot ()
          breathe (paint.ticks)
      paint ()
  :
  --}}}
  --{{{  PROC below
  PROC below (VAL INT x, y, INT who)
    -- which transputer is at this place? -1: none
    SEQ
      who := -1
      SEQ i = 0 FOR found
        VAL dx IS x - place[i][X] :
        VAL dy IS y - place[i][Y] :
        IF
          ((dx >= (-half.x)) AND (dx < half.x)) AND ((dy >= (-half.y)) AND (dy < half.y))
            who := i
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC find.port
  PROC find.port (VAL INT x, y, INT road, end)
    -- which link is at this place? Its sign, the number of the other end, or the road.
    -- road: -1: none, max.roads: the one to the PC
    --{{{  PROC beside
    PROC beside (VAL INT ax, ay, bx, by, INT part)
      -- part: 0 to 256: next to this line, and how far from a. -1: not on it
      VAL dx IS bx - ax :
      VAL dy IS by - ay :
      VAL long IS (dx * dx) + (dy * dy) :
      VAL along IS ((x - ax) * dx) + ((y - ay) * dy) :
      VAL off IS ((x - ax) * dy) - ((y - ay) * dx) :
      SEQ
        part := -1
        IF
          (long = 0) OR ((along < 0) OR (along > long))
            SKIP
          TRUE
            VAL REAL32 far IS REAL32 ROUND off :
            IF
              (far * far) <= (36.0(REAL32) * (REAL32 ROUND long))
                part := along / ((long / 256) + 1)
              TRUE
                SKIP
    :
    --}}}
    INT part, best :
    SEQ
      road := -1
      end := 0
      --{{{  signs, the nearest one
      best := 170
      SEQ i = 0 FOR count
        SEQ e = 0 FOR 2
          INT dx, dy, d :
          SEQ
            dx := x - sign[i][e][X]
            dy := y - sign[i][e][Y]
            --{{{  the number of the other end belongs to it
            IF
              (side[i][e] < 0) OR ((dy < (-7)) OR (dy > 7))
                SKIP
              (side[i][e] = 2) AND ((dx < 0) AND (dx > (-27)))
                dx := 0
              (side[i][e] <> 2) AND ((dx > 0) AND (dx < 27))
                dx := 0
              TRUE
                SKIP
            --}}}
            d := (dx * dx) + (dy * dy)
            IF
              d < best
                SEQ
                  best := d
                  road := i
                  end := e
              TRUE
                SKIP
      VAL dx IS x - host.sign[X] :
      VAL dy IS y - host.sign[Y] :
      IF
        (host.link >= 0) AND (((dx * dx) + (dy * dy)) < best)
          road := max.roads
        TRUE
          SKIP
      --}}}
      IF
        road >= 0
          SKIP
        TRUE
          --{{{  the roads
          SEQ i = 0 FOR between
            IF
              side[i][0] >= 0
                SKIP
              TRUE
                INT ax, ay, bx, by, second :
                SEQ
                  ends (roads[i], ax, ay, bx, by)
                  second := -1
                  IF
                    bend[i]
                      SEQ
                        beside (ax, ay, middle[i][X], middle[i][Y], part)
                        beside (middle[i][X], middle[i][Y], bx, by, second)
                    TRUE
                      SEQ
                        beside (ax, ay, bx, by, part)
                        IF
                          part > 128
                            SEQ
                              second := part
                              part := -1
                          TRUE
                            SKIP
                  IF
                    second >= 0
                      SEQ
                        road := i
                        end := 1
                    part >= 0
                      SEQ
                        road := i
                        end := 0
                    TRUE
                      SKIP
          --}}}
  :
  --}}}
  --{{{  PROC neighbour
  PROC neighbour (VAL INT right, down, INT who)
    -- the nearest one in this direction
    INT best :
    IF
      chosen < 0
        who := 0
      TRUE
        SEQ
          best := MOSTPOS INT
          who := chosen
          SEQ i = 0 FOR found
            VAL dx IS place[i][X] - place[chosen][X] :
            VAL dy IS place[i][Y] - place[chosen][Y] :
            VAL ahead IS (dx * right) + (dy * down) :
            INT side :
            SEQ
              side := (dx * down) + (dy * right)
              IF
                side < 0
                  side := -side
                TRUE
                  SKIP
              IF
                (ahead > 0) AND ((ahead + (side * 2)) < best)
                  SEQ
                    best := ahead + (side * 2)
                    who := i
                TRUE
                  SKIP
  :
  --}}}
  --{{{  PROC draw
  PROC draw ()
    -- places for everything. If grid is TRUE and there is no room for it, it gets FALSE
    INT near, pairs :
    SEQ
      SEQ i = 0 FOR count
        side[i] := [-1, -1]
      IF
        grid
          SEQ
            grid.map ([roads FROM 0 FOR between], found, start, wide, map.high - 12, place, half.x, half.y, near, pairs, pc)
            grid := near >= 0
        TRUE
          SKIP
      IF
        grid
          SKIP
        TRUE
          VAL more IS INT ((host.link >= 0) AND (found < tb.max)) :
          [max.roads][r.size]INT all.roads :
          SEQ
            pc := (5 * more) - 1
            all.roads := roads
            IF
              more = 1                         -- the PC gets a place like a transputer
                all.roads[between] := [0, host.link, found, 0, 0]
              TRUE
                SKIP
            arrange ([all.roads FROM 0 FOR between + more], found + more, start, wide, map.high - 12, place, half.x, half.y)
      SEQ i = 0 FOR found + (INT (pc >= 0))
        place[i][Y] := place[i][Y] + (head.high + 6)
      set.host ()
      IF
        grid
          set.cuts (150)
        TRUE
          SKIP
      set.signs ()
      IF
        grid
          SKIP                                 -- there they are cut like others
        TRUE
          set.loops ()
  :
  --}}}
  --{{{  PROC serve
  PROC serve ()
    -- until ESC
    TIMER clock :
    INT now, code, who, over, broken, lit, next :
    BOOL running :
    --{{{  PROC pick
    PROC pick (VAL INT i, road, end)
      -- chooses transputer i. Its light goes on first, because the picture takes a while
      SEQ
        IF
          (lit < 0) OR (broken <> 0)
            SKIP
          TRUE
            error.light (all, lit, FALSE, broken)
        IF
          (i < 0) OR (broken <> 0)
            SKIP
          TRUE
            error.light (all, i, TRUE, broken)
        lit := i
        choose (i, road, end)
        clock ? next
    :
    --}}}
    --{{{  PROC pick.number
    PROC pick.number (VAL INT k)
      -- link k of the chosen transputer, or of the one whose link is chosen
      INT i :
      SEQ
        i := chosen
        IF
          (port.road >= 0) AND (port.road < count)
            i := roads[port.road][2 * port.end]
          port.road = max.roads
            i := 0
          TRUE
            SKIP
        IF
          i < 0
            SKIP
          net[i][n.wires + k] = w.host
            pick (-1, max.roads, 0)
          IF r = 0 FOR count
            IF e = 0 FOR 2
              (roads[r][2 * e] = i) AND (roads[r][(2 * e) + 1] = k)
                pick (-1, r, e)
          TRUE
            SKIP
    :
    --}}}
    SEQ
      tb.mouse.find (wide, high, mouse)
      last.code := #9C                         -- forget the Enter key
      key := 0
      clicked := FALSE
      buttons := 0
      clock ? looked
      live := TRUE
      broken := 0                              -- 3: somebody does not answer
      IF
        problem = 3
          broken := 3
        TRUE
          SKIP
      lit := -1                                -- whose error light is on?
      clock ? next
      running := TRUE
      WHILE running
        SEQ
          breathe (150)
          --{{{  keyboard
          code := key
          IF
            code = 0
              SKIP
            TRUE
              SEQ
                key := 0
                who := -2
                CASE code
                  #01
                    running := FALSE
                  #48
                    neighbour (0, -1, who)
                  #50
                    neighbour (0, 1, who)
                  #4B
                    neighbour (-1, 0, who)
                  #4D
                    neighbour (1, 0, who)
                  #0F                          -- Tab: the next number
                    who := (chosen + 1) \ found
                  #39, #0E                     -- space or Backspace: nobody
                    IF
                      (chosen >= 0) OR (port.road >= 0)
                        pick (-1, -1, 0)
                      TRUE
                        SKIP
                  #0B
                    pick.number (0)
                  #02, #03, #04
                    pick.number (code - 1)
                  #31                          -- N
                    SEQ
                      busy := TRUE
                      foot.part := 0
                      WHILE foot.part < foot.parts
                        paint.foot ()
                      IF                       -- grid and springs, one after the other
                        grid
                          SKIP
                        TRUE
                          start := start + 1
                      grid := NOT grid
                      draw ()
                      busy := FALSE
                      paint.all ()
                  ELSE
                    SKIP
                IF
                  (who = (-2)) OR (who = chosen)
                    SKIP
                  TRUE
                    pick (who, -1, 0)
          --}}}
          --{{{  a click
          IF
            clicked AND running
              INT road, end :
              SEQ
                clicked := FALSE
                below (click.x, click.y, who)
                road := -1
                end := 0
                IF
                  who >= 0
                    SKIP
                  TRUE
                    find.port (click.x, click.y, road, end)
                IF
                  (who = chosen) AND ((road = port.road) AND ((road < 0) OR (end = port.end)))
                    SKIP
                  TRUE
                    pick (who, road, end)
            TRUE
              SKIP
          --}}}
          --{{{  the foot tells about the one below the pointer
          below (x, y, over)
          IF
            NOT mouse
              over := shown
            over < 0
              over := chosen
            TRUE
              SKIP
          IF
            over = shown
              SKIP
            TRUE
              SEQ
                shown := over
                foot.part := 0
          IF
            foot.part < foot.parts
              paint.foot ()
            TRUE
              SKIP
          --}}}
          --{{{  the error light of the chosen one flashes
          clock ? now
          IF
            broken <> 0
              SKIP
            (lit >= 0) AND ((now MINUS next) >= 0)
              SEQ
                error.light (all, lit, FALSE, broken)
                lit := -1
                next := now PLUS blink.time
            ((lit < 0) AND (chosen >= 0)) AND ((now MINUS next) >= 0)
              SEQ
                error.light (all, chosen, TRUE, broken)
                lit := chosen
                next := now PLUS blink.time
            TRUE
              SKIP
          --}}}
          IF
            foot.part < foot.parts
              SKIP
            TRUE
              clock ? AFTER now PLUS 150
      IF
        (lit >= 0) AND (broken = 0)
          error.light (all, lit, FALSE, broken)
        TRUE
          SKIP
  :
  --}}}
  SEQ
    start := 23247                  -- a good map for 28 transputers, found by trying many
    busy := FALSE
    port.road := -1
    port.end := 0
    x := wide
    y := high
    find.roads (net, roads, count, between)
    host.link := -1
    SEQ k = 0 FOR 4
      IF
        net[0][n.wires + k] = w.host
          host.link := k
        TRUE
          SKIP
    grid := TRUE
    draw ()
    chosen := -1
    shown := -1
    live := FALSE
    SEQ i = 0 FOR found
      on.way[i] := FALSE
    SEQ b = 0 FOR SIZE dirty
      dirty[b] := [MOSTPOS INT, 0]
    BOOL ok :
    SEQ
      tb.exit.start ()
      tb.screen.open (wide, high, ok)
      IF
        ok
          SEQ
            set.colours ()
            SEQ i = 0 FOR wide
              picture[i] := BYTE c.paper
            SEQ j = 1 FOR high - 1
              [picture FROM j * wide FOR wide] := [picture FROM 0 FOR wide]
            paint.all ()
            x := wide / 2
            y := high / 2
            serve ()
            tb.clean ()
        TRUE
          so.write.string.nl (fs, ts, "The graphics card can not show the map. For the list: netmap.btl list")
:
--}}}
