-- TEMPLE.INC - renders the temple and the panel, needs PROTOCOL.INC and PALETTE.INC
--
-- The camera looks from the south onto the temple: a point at height z is z pixels
-- further up on the screen. For each pixel four rays go down until they hit something,
-- then a second ray looks for the sun. All sizes are in pixels.

--{{{  PROC builder
PROC builder (VAL INT id, workers, CHAN OF PLAN plans, CHAN OF LINES out)
  --{{{  constants
  VAL s    IS REAL32 ROUND cell :
  VAL half IS 0.5(REAL32) * s :
  VAL x0   IS REAL32 ROUND left.edge :
  VAL y0   IS REAL32 ROUND top.edge :
  VAL x1   IS x0 + (REAL32 ROUND (cell * cells.x)) :
  VAL y1   IS y0 + (REAL32 ROUND (cell * cells.y)) :
  VAL lx   IS -0.60(REAL32) :        -- direction to the sun
  VAL ly   IS 0.30(REAL32) :
  VAL lz   IS 0.742(REAL32) :
  VAL zero IS 0.0(REAL32) :
  VAL one  IS 1.0(REAL32) :
  VAL air    IS 0 :
  VAL ground IS 1 :
  VAL roof   IS 2 :
  VAL marble IS 3 :
  VAL dark   IS 4 :
  VAL gold   IS 5 :
  VAL unknown IS 255(BYTE) :
  --}}}
  [walls]BYTE plan :
  [32 * 1024]BYTE known :            -- number in the palette for 15 bit colours
  REAL32 nx, ny, nz :                -- which way the surface looks
  REAL32 red, green, blue :

  --{{{  REAL32 FUNCTION size.of
  REAL32 FUNCTION size.of (VAL REAL32 a)
    REAL32 result :
    VALOF
      IF
        a < zero
          result := zero - a
        TRUE
          result := a
      RESULT result
  :
  --}}}
  --{{{  INT FUNCTION floor.of
  INT FUNCTION floor.of (VAL REAL32 a)
    -- a > -1000
    INT result :
    VALOF
      result := (INT TRUNC (a + 1000.0(REAL32))) - 1000
      RESULT result
  :
  --}}}
  --{{{  REAL32 FUNCTION noise
  REAL32 FUNCTION noise (VAL INT a, b)
    INT h :
    REAL32 result :
    VALOF
      SEQ
        h := ((a * 73) + (b * 151)) * (((a * 7) + (b * 13)) + 1021)
        h := h >< (h >> 7)
        result := (REAL32 ROUND (h /\ 255)) * 0.0039216(REAL32)
      RESULT result
  :
  --}}}
  --{{{  PROC normal
  PROC normal (VAL REAL32 along, across, up, VAL BOOL level)
    SEQ
      nz := up
      IF
        level
          SEQ
            nx := along
            ny := across
        TRUE
          SEQ
            nx := across
            ny := along
  :
  --}}}
  --{{{  PROC wall
  PROC wall (VAL REAL32 u, v, z, VAL BOOL level, VAL BYTE kind, INT material)
    -- u: from corner to corner, v: across, level: from west to east
    VAL a IS size.of (v) :
    REAL32 side :
    SEQ
      material := air
      IF
        v < zero
          side := -1.0(REAL32)
        TRUE
          side := one
      IF
        kind = (BYTE w.gate)
          IF
            (a < 0.7(REAL32)) AND (z < 6.0(REAL32))
              VAL t IS u / 2.75(REAL32) :
              IF
                ((t - (REAL32 TRUNC (INT TRUNC t))) > 0.55(REAL32)) OR (z > 5.2(REAL32))
                  SEQ
                    normal (zero, one, zero, TRUE)
                    material := gold
                TRUE
                  SKIP
            TRUE
              SKIP
        z >= 6.0(REAL32)
          --{{{  beam and roof
          IF
            a > (2.9(REAL32) - ((z - 6.0(REAL32)) * 1.1(REAL32)))
              SKIP
            z < 6.7(REAL32)
              SEQ
                normal (zero, side, 0.2(REAL32), level)
                material := marble
            TRUE
              SEQ
                normal (zero, 0.62(REAL32) * side, 0.78(REAL32), level)
                material := roof
          --}}}
        z < one
          --{{{  step
          IF
            a > 2.9(REAL32)
              SKIP
            TRUE
              SEQ
                IF
                  z > 0.5(REAL32)
                    normal (zero, 0.6(REAL32) * side, 0.9(REAL32), level)
                  TRUE
                    normal (zero, 0.6(REAL32) * side, 0.2(REAL32), level)
                material := marble
          --}}}
        a < 0.7(REAL32)
          SEQ
            normal (zero, one, zero, TRUE)
            material := dark
        TRUE
          --{{{  small columns on both sides
          VAL r IS 1.45(REAL32) :
          VAL n IS REAL32 ROUND (INT TRUNC (u / 5.5(REAL32))) :
          VAL t IS (u - (n * 5.5(REAL32))) - 2.75(REAL32) :
          VAL w IS v - (side * 1.4(REAL32)) :
          IF
            ((t * t) + (w * w)) < (r * r)
              SEQ
                normal (t / r, w / r, zero, level)
                material := marble
            TRUE
              SKIP
          --}}}
  :
  --}}}
  --{{{  PROC look
  PROC look (VAL REAL32 x, y, z, INT material)
    -- what is at this place? Only called near the lines between the cells
    INT i, j :
    REAL32 du, dv :
    SEQ
      material := air
      --{{{  next corner (i, j), distance du, dv
      VAL a IS (x - x0) + half :
      VAL b IS (y - y0) + half :
      SEQ
        i := floor.of (a / s)
        j := floor.of (b / s)
        du := (a - (s * (REAL32 ROUND i))) - half
        dv := (b - (s * (REAL32 ROUND j))) - half
      --}}}
      IF
        ((i < 0) OR (i > cells.x)) OR ((j < 0) OR (j > cells.y))
          SKIP
        TRUE
          VAL adu IS size.of (du) :
          VAL adv IS size.of (dv) :
          SEQ
            --{{{  column at the corner
            IF
              z < one
                IF
                  (adu < 3.2(REAL32)) AND (adv < 3.2(REAL32))
                    SEQ
                      normal (du * 0.21875(REAL32), dv * 0.21875(REAL32), 0.7(REAL32), TRUE)
                      material := marble
                  TRUE
                    SKIP
              z >= 7.0(REAL32)
                IF
                  (adu < 2.9(REAL32)) AND (adv < 2.9(REAL32))
                    SEQ
                      IF
                        z > 7.9(REAL32)
                          normal (zero, zero, one, TRUE)
                        TRUE
                          REAL32 a, b :
                          SEQ
                            a := zero
                            b := zero
                            IF
                              adu > 2.4(REAL32)
                                IF
                                  du < zero
                                    a := -1.0(REAL32)
                                  TRUE
                                    a := one
                              TRUE
                                SKIP
                            IF
                              dv > 2.4(REAL32)
                                b := one
                              TRUE
                                SKIP
                            normal (a, b, 0.3(REAL32), TRUE)
                      material := marble
                  TRUE
                    SKIP
              TRUE
                VAL r IS 2.5(REAL32) - (z * 0.06(REAL32)) :
                IF
                  ((du * du) + (dv * dv)) < (r * r)
                    SEQ
                      normal (du / r, dv / r, 0.1(REAL32), TRUE)
                      material := marble
                  TRUE
                    SKIP
            --}}}
            --{{{  walls that end at this corner
            IF
              (material = air) AND (adv < 3.0(REAL32))
                IF
                  (du >= zero) AND (i < cells.x)
                    VAL kind IS plan[size.v + ((i * (cells.y + 1)) + j)] :
                    IF
                      kind <> (BYTE w.none)
                        wall (du, dv, z, TRUE, kind, material)
                      TRUE
                        SKIP
                  (du < zero) AND (i > 0)
                    VAL kind IS plan[size.v + (((i - 1) * (cells.y + 1)) + j)] :
                    IF
                      kind <> (BYTE w.none)
                        wall (s + du, dv, z, TRUE, kind, material)
                      TRUE
                        SKIP
                  TRUE
                    SKIP
              TRUE
                SKIP
            IF
              (material = air) AND (adu < 3.0(REAL32))
                IF
                  (dv >= zero) AND (j < cells.y)
                    IF
                      plan[(i * cells.y) + j] <> (BYTE w.none)
                        wall (dv, du, z, FALSE, BYTE w.wall, material)
                      TRUE
                        SKIP
                  (dv < zero) AND (j > 0)
                    IF
                      plan[(i * cells.y) + (j - 1)] <> (BYTE w.none)
                        wall (s + dv, du, z, FALSE, BYTE w.wall, material)
                      TRUE
                        SKIP
                  TRUE
                    SKIP
              TRUE
                SKIP
            --}}}
  :
  --}}}
  --{{{  BOOL FUNCTION on.line
  BOOL FUNCTION on.line (VAL REAL32 a)
    -- a: distance from the edge. Can there be a wall or a column?
    REAL32 d :
    VALOF
      SEQ
        d := a - (s * (REAL32 ROUND (floor.of (a / s))))
      RESULT (d < 3.5(REAL32)) OR (d > (s - 3.5(REAL32)))
  :
  --}}}
  --{{{  PROC ray
  PROC ray (VAL REAL32 sx, sy)
    INT material :
    REAL32 y, z, lit, r, g, b :
    VAL BOOL x.on IS on.line (sx - x0) :
    SEQ
      --{{{  down to the first surface
      material := air
      z := 8.25(REAL32)
      IF
        x.on
          SKIP
        TRUE
          REAL32 d :
          SEQ
            d := (sy - y0) - (s * (REAL32 ROUND (floor.of ((sy - y0) / s))))
            IF
              (d >= 3.5(REAL32)) AND ((d + 8.25(REAL32)) <= (s - 3.5(REAL32)))
                z := zero            -- nothing can be there
              TRUE
                SKIP
      WHILE (z > zero) AND (material = air)
        SEQ
          y := sy + z
          IF
            x.on OR on.line (y - y0)
              look (sx, y, z, material)
            TRUE
              SKIP
          IF
            material = air
              z := z - 0.5(REAL32)
            TRUE
              SKIP
      IF
        material = air
          SEQ
            material := ground
            y := sy
            z := zero
            normal (zero, zero, one, TRUE)
        TRUE
          SKIP
      --}}}
      REAL32 n1, n2, n3 :
      REAL32 d, ambient, warm, bright, ax, ay, az :
      INT shade :
      SEQ
        n1 := nx
        n2 := ny
        n3 := nz
        d := ((n1 * lx) + (n2 * ly)) + (n3 * lz)
        ambient := (0.42(REAL32) + (0.16(REAL32) * n3)) + (0.13(REAL32) * n2)
        --{{{  up to the sun
        lit := one
        IF
          d > zero
            SEQ
              shade := air
              ax := sx + lx
              ay := y + ly
              az := z + lz
              WHILE (az <= 8.2(REAL32)) AND (shade = air)
                SEQ
                  IF
                    on.line (ax - x0) OR on.line (ay - y0)
                      look (ax, ay, az, shade)
                    TRUE
                      SKIP
                  ax := ax + lx
                  ay := ay + ly
                  az := az + lz
              IF
                shade <> air
                  lit := zero
                TRUE
                  SKIP
          TRUE
            d := zero
        --}}}
        d := d * lit
        --{{{  colour of the material
        CASE material
          ground
            VAL gx IS sx - x0 :
            VAL gy IS y - y0 :
            VAL i IS floor.of (gx / 5.5(REAL32)) :
            VAL j IS floor.of (gy / 5.5(REAL32)) :
            VAL n IS noise (i + 40, j + 40) :
            IF
              ((gx > zero) AND (sx < x1)) AND ((gy > zero) AND (y < y1))
                --{{{  tiles
                VAL ci IS floor.of (gx / s) :
                VAL cj IS floor.of (gy / s) :
                VAL BOOL odd IS ((i + j) /\ 1) = 1 :
                SEQ
                  IF
                    ((ci = nest.x) OR (ci = (nest.x + 1))) AND (cj = nest.y)
                      IF
                        odd
                          SEQ
                            r := 0.40(REAL32)
                            g := 0.12(REAL32)
                            b := 0.12(REAL32)
                        TRUE
                          SEQ
                            r := 0.50(REAL32)
                            g := 0.17(REAL32)
                            b := 0.14(REAL32)
                    odd
                      SEQ
                        r := 0.13(REAL32)
                        g := 0.25(REAL32)
                        b := 0.36(REAL32)
                    TRUE
                      SEQ
                        r := 0.17(REAL32)
                        g := 0.32(REAL32)
                        b := 0.42(REAL32)
                  bright := 0.88(REAL32) + (0.24(REAL32) * n)
                  IF
                    ((gx - ((REAL32 ROUND i) * 5.5(REAL32))) < 0.715(REAL32)) OR
                    ((gy - ((REAL32 ROUND j) * 5.5(REAL32))) < 0.715(REAL32))
                      bright := bright * 0.72(REAL32)
                    TRUE
                      SKIP
                --}}}
              TRUE
                --{{{  steps around the temple
                REAL32 o, t :
                INT step :
                SEQ
                  o := zero
                  IF
                    sx < x0
                      o := x0 - sx
                    sx > x1
                      o := sx - x1
                    TRUE
                      SKIP
                  IF
                    (y - y1) > o
                      o := y - y1
                    (y0 - y) > o
                      o := y0 - y
                    TRUE
                      SKIP
                  t := o * 0.25(REAL32)
                  step := INT TRUNC t
                  bright := (0.62(REAL32) - (0.04(REAL32) * (REAL32 ROUND step))) + (0.05(REAL32) * n)
                  IF
                    (t - (REAL32 ROUND step)) < 0.7(REAL32)
                      bright := bright + 0.14(REAL32)
                    TRUE
                      SKIP
                  r := 0.80(REAL32)
                  g := 0.74(REAL32)
                  b := 0.64(REAL32)
                --}}}
          roof
            REAL32 w :
            SEQ
              IF
                size.of (n1) > 0.1(REAL32)
                  w := y / 2.2(REAL32)
                TRUE
                  w := sx / 2.2(REAL32)
              w := w - (REAL32 ROUND (INT TRUNC w))
              IF
                w < 0.35(REAL32)
                  bright := 0.80(REAL32)
                TRUE
                  bright := one
              r := 0.80(REAL32)
              g := 0.36(REAL32)
              b := 0.20(REAL32)
          marble
            SEQ
              bright := 0.95(REAL32) + (0.08(REAL32) * noise ((INT TRUNC (sx * 0.7(REAL32))) + 9,
                                                               (INT TRUNC ((y * 0.7(REAL32)) + z)) + 9))
              r := 0.95(REAL32)
              g := 0.88(REAL32)
              b := 0.75(REAL32)
          dark
            SEQ
              bright := one
              r := 0.20(REAL32)
              g := 0.12(REAL32)
              b := 0.13(REAL32)
          ELSE
            SEQ
              bright := one
              r := one
              g := 0.74(REAL32)
              b := 0.22(REAL32)
        --}}}
        -- warm light, cool shadows
        warm := 0.75(REAL32) * d
        red   := red + ((r * bright) * ((ambient * 0.90(REAL32)) + (warm * 1.12(REAL32))))
        green := green + ((g * bright) * ((ambient * 0.95(REAL32)) + warm))
        blue  := blue + ((b * bright) * ((ambient * 1.12(REAL32)) + (warm * 0.82(REAL32))))
  :
  --}}}
  --{{{  PROC panel
  PROC panel (VAL REAL32 x, y)
    -- the front of a temple, x = 0 .. 94
    VAL middle IS 47.0(REAL32) :
    VAL ax IS size.of (x - middle) :
    REAL32 q :
    PROC add (VAL REAL32 r, g, b, bright)
      SEQ
        red := red + (r * bright)
        green := green + (g * bright)
        blue := blue + (b * bright)
    :
    PROC stone (VAL REAL32 bright)
      add (0.95(REAL32), 0.88(REAL32), 0.75(REAL32), bright)
    :
    IF
      y < 30.0(REAL32)
        --{{{  gable
        VAL top IS 3.0(REAL32) + (ax * 0.5(REAL32)) :
        IF
          (y > top) AND (ax < 46.5(REAL32))
            IF
              y < (top + 1.4(REAL32))
                add (0.86(REAL32), 0.40(REAL32), 0.22(REAL32), one)
              y < (top + 3.0(REAL32))
                stone (1.05(REAL32))
              y > 27.5(REAL32)
                stone (0.95(REAL32))
              (y < (top + 4.2(REAL32))) OR (y > 26.6(REAL32))
                stone (0.45(REAL32))
              TRUE
                stone (0.66(REAL32))
          TRUE
            VAL k IS y / 300.0(REAL32) :
            add (0.10(REAL32) + k, 0.13(REAL32) + k, 0.26(REAL32) + k, one)
        --}}}
      y < 43.0(REAL32)
        --{{{  beam
        IF
          ax > 46.5(REAL32)
            add (0.05(REAL32), 0.05(REAL32), 0.10(REAL32), one)
          (y < 31.0(REAL32)) OR ((y >= 41.0(REAL32)) AND (y < 42.0(REAL32)))
            stone (0.55(REAL32))
          y < 41.0(REAL32)
            stone (0.86(REAL32))
          TRUE
            stone (0.95(REAL32))
        --}}}
      y > 188.0(REAL32)
        --{{{  steps
        VAL t IS (y - 188.0(REAL32)) * 0.25(REAL32) :
        VAL n IS REAL32 ROUND (INT TRUNC t) :
        IF
          (t - n) < 0.3(REAL32)
            stone (one - (0.05(REAL32) * n))
          TRUE
            stone (0.74(REAL32) - (0.05(REAL32) * n))
        --}}}
      TRUE
        --{{{  columns, dark inside
        REAL32 d, w :
        BOOL inside :
        SEQ
          inside := TRUE
          IF
            x < middle
              d := x - 6.5(REAL32)
            TRUE
              d := x - 87.5(REAL32)
          IF
            (y < 49.0(REAL32)) OR (y > 183.0(REAL32))
              SEQ
                IF
                  y < 49.0(REAL32)
                    w := 6.4(REAL32) - ((y - 43.0(REAL32)) * 0.2(REAL32))
                  TRUE
                    w := 5.4(REAL32) + ((y - 183.0(REAL32)) * 0.2(REAL32))
                IF
                  size.of (d) < w
                    SEQ
                      inside := FALSE
                      q := 0.95(REAL32) - (0.125(REAL32) * ((d / w) + one))
                      IF
                        (y > 47.8(REAL32)) AND (y < 49.0(REAL32))
                          q := q * 0.6(REAL32)
                        (y > 183.0(REAL32)) AND (y < 184.0(REAL32))
                          q := q * 0.65(REAL32)
                        TRUE
                          SKIP
                      stone (q)
                  TRUE
                    SKIP
            TRUE
              VAL t IS d / (5.0(REAL32) + ((y - 43.0(REAL32)) * 0.006(REAL32))) :
              IF
                size.of (t) < one
                  VAL t2 IS t * t :
                  VAL depth IS one - (t2 * (0.5(REAL32) + (0.35(REAL32) * t2))) :
                  VAL flute IS (t * (2.3(REAL32) + (0.9(REAL32) * t2))) + 8.0(REAL32) :
                  REAL32 light :
                  SEQ
                    inside := FALSE
                    light := (depth * 0.70(REAL32)) - (t * 0.62(REAL32))
                    IF
                      light < zero
                        light := zero
                      TRUE
                        SKIP
                    q := 0.34(REAL32) + (0.72(REAL32) * light)
                    IF
                      (flute - (REAL32 ROUND (INT TRUNC flute))) < 0.28(REAL32)
                        q := q * 0.74(REAL32)
                      TRUE
                        SKIP
                    stone (q)
                TRUE
                  SKIP
          IF
            NOT inside
              SKIP
            y < 47.0(REAL32)
              add (0.05(REAL32), 0.04(REAL32), 0.09(REAL32), one)
            TRUE
              add (0.085(REAL32), 0.07(REAL32), 0.16(REAL32), one)
        --}}}
  :
  --}}}
  --{{{  INT FUNCTION level.of
  INT FUNCTION level.of (VAL REAL32 sum)
    -- 0 .. 31, sum: of four rays
    REAL32 t :
    VALOF
      SEQ
        t := sum * 0.25(REAL32)
        IF
          t > one
            t := one
          TRUE
            SKIP
      RESULT INT TRUNC (31.99(REAL32) * (t * (1.4(REAL32) - (0.4(REAL32) * t))))
  :
  --}}}
  --{{{  PROC find.colour
  PROC find.colour (VAL INT r, g, b, BYTE number)
    -- next colour in the palette. It is sorted by green, so we can stop early
    VAL key IS (((r << 5) \/ g) << 5) \/ b :
    IF
      known[key] <> unknown
        number := known[key]
      TRUE
        INT best, chosen, up, down :
        VAL r2 IS (r << 1) + 1 :
        VAL g2 IS (g << 1) + 1 :
        VAL b2 IS (b << 1) + 1 :
        PROC try (VAL INT n, INT next, VAL INT step, stop)
          VAL dg IS (palette[n][1] - g2) * (palette[n][1] - g2) :
          SEQ
            IF
              dg >= best
                next := stop         -- all others are even further away
              TRUE
                VAL dr IS palette[n][0] - r2 :
                VAL db IS palette[n][2] - b2 :
                VAL d IS dg + ((dr * dr) + (db * db)) :
                SEQ
                  next := n + step
                  IF
                    d < best
                      SEQ
                        best := d
                        chosen := n
                    TRUE
                      SKIP
        :
        SEQ
          best := 100000
          chosen := 0
          up := 0
          WHILE (up < temple.colours) AND (palette[up][1] < g2)
            up := up + 1
          down := up - 1
          WHILE (up < temple.colours) OR (down >= 0)
            SEQ
              IF
                up < temple.colours
                  INT n :
                  SEQ
                    n := up
                    try (n, up, 1, temple.colours)
                TRUE
                  SKIP
              IF
                down >= 0
                  INT n :
                  SEQ
                    n := down
                    try (n, down, -1, -1)
                TRUE
                  SKIP
          number := BYTE chosen
          known[key] := number
  :
  --}}}

  [x.size]BYTE line :
  INT turn, y :
  SEQ
    SEQ i = 0 FOR SIZE known
      known[i] := unknown
    WHILE TRUE
      SEQ
        plans ? plan
        turn := id
        WHILE turn < y.size
          SEQ
            --{{{  the middle first, then one line below, one above, ...
            IF
              (turn /\ 1) = 0
                y := (y.size / 2) + (turn / 2)
              TRUE
                y := ((y.size / 2) - 1) - (turn / 2)
            --}}}
            SEQ x = 0 FOR x.size
              SEQ
                red := zero
                green := zero
                blue := zero
                SEQ k = 0 FOR 4
                  VAL px IS (REAL32 ROUND x) + (0.25(REAL32) + (0.5(REAL32) * (REAL32 ROUND (k /\ 1)))) :
                  VAL py IS (REAL32 ROUND y) + (0.25(REAL32) + (0.5(REAL32) * (REAL32 ROUND (k >> 1)))) :
                  IF
                    x < field.x
                      ray (px, py)
                    TRUE
                      panel (px - (REAL32 ROUND field.x), py)
                find.colour (level.of (red), level.of (green), level.of (blue), line[x])
            out ! y; line
            turn := turn + workers
:
--}}}
