-- MIRROR.INC - the ball: a ray for each pixel, it is reflected and then goes from cell to cell
-- until it hits a stone, the floor or the sky. Needs STONE.INC

--{{{  colours of the stones from the side
VAL [3][3]REAL32 side.colour IS [[0.36(REAL32), 0.45(REAL32), 0.60(REAL32)], [0.85(REAL32), 0.12(REAL32), 0.10(REAL32)], [0.34(REAL32), 0.33(REAL32), 0.34(REAL32)]] :
--}}}
--{{{  PROC reflect
PROC reflect (VAL [map.size]INT map, VAL REAL32 bx, by, nx, ny, nz, REAL32 red, green, blue)
  -- bx, by: the ball, in cells. n: direction of its surface here
  VAL REAL32 zero IS 0.0(REAL32) :
  VAL REAL32 one IS 1.0(REAL32) :
  REAL32 dx, dy, dz, px, py, pz, per.x, per.y, next.x, next.y, down, t :
  INT cx, cy, sx, sy, at, left :
  BOOL going, across :
  SEQ
    t := nz + nz
    dx := t * nx
    dy := t * ny
    dz := (t * nz) - one
    px := bx + (radius * nx)
    py := by + (radius * ny)
    pz := radius + (radius * nz)
    cx := (INT TRUNC (px + 1.0(REAL32))) - 1
    cy := (INT TRUNC (py + 1.0(REAL32))) - 1
    --{{{  to the next cell left or right, up or down
    IF
      dx > 0.0001(REAL32)
        SEQ
          per.x := one / dx
          next.x := ((REAL32 ROUND (cx + 1)) - px) * per.x
          sx := 1
      dx < (-0.0001(REAL32))
        SEQ
          per.x := (-one) / dx
          next.x := (px - (REAL32 ROUND cx)) * per.x
          sx := -1
      TRUE
        SEQ
          per.x := 10000.0(REAL32)
          next.x := 10000.0(REAL32)
          sx := 1
    IF
      dy > 0.0001(REAL32)
        SEQ
          per.y := one / dy
          next.y := ((REAL32 ROUND (cy + 1)) - py) * per.y
          sy := 1
      dy < (-0.0001(REAL32))
        SEQ
          per.y := (-one) / dy
          next.y := (py - (REAL32 ROUND cy)) * per.y
          sy := -1
      TRUE
        SEQ
          per.y := 10000.0(REAL32)
          next.y := 10000.0(REAL32)
          sy := 1
    --}}}
    down := 1.0E+6(REAL32)                   -- there it hits the floor
    IF
      dz < zero
        down := (-pz) / dz
      TRUE
        SKIP
    at := ((cy + 1) * row) + (cx + 1)
    left := 40
    going := (at > row) AND (at < (map.size - row))
    IF
      going
        SKIP
      TRUE
        sky (dx, dy, one, red, green, blue)
    WHILE going
      SEQ
        across := next.x < next.y
        IF
          across
            t := next.x
          TRUE
            t := next.y
        IF
          down <= t
            --{{{  the floor
            VAL kind IS map[at] /\ #FF :
            REAL32 x, y, u, v :
            SEQ
              going := FALSE
              u := px + (dx * down)
              v := py + (dy * down)
              x := u - (REAL32 ROUND cx)
              y := v - (REAL32 ROUND cy)
              IF
                kind = k.void
                  SEQ
                    red := 0.05(REAL32)
                    green := 0.05(REAL32)
                    blue := 0.14(REAL32)
                (kind = k.hole) AND ((((x - 0.5(REAL32)) * (x - 0.5(REAL32))) + ((y - 0.5(REAL32)) * (y - 0.5(REAL32)))) < 0.17(REAL32))
                  SEQ
                    red := 0.03(REAL32)
                    green := 0.03(REAL32)
                    blue := 0.03(REAL32)
                TRUE
                  REAL32 l, g, hx, hy :
                  SEQ
                    --{{{  in the shadow of a stone, or of the ball itself?
                    l := 1.12(REAL32)
                    hx := x / lean.x
                    hy := y / lean.y
                    IF
                      ((hx < top) AND (hy < top)) AND ((map[at - (row + 1)] /\ #FF) >= k.stone)
                        l := 0.46(REAL32)
                      ((hx < top) AND (hx < hy)) AND ((map[at - 1] /\ #FF) >= k.stone)
                        l := 0.46(REAL32)
                      ((hy < top) AND (hy <= hx)) AND ((map[at - row] /\ #FF) >= k.stone)
                        l := 0.46(REAL32)
                      TRUE
                        SKIP
                    u := u - bx
                    v := v - by
                    g := ((u * u) + (v * v)) * 1.6(REAL32)
                    IF
                      g > one
                        g := one
                      TRUE
                        SKIP
                    u := u - (radius * lean.x)
                    v := v - (radius * lean.y)
                    IF
                      ((u * u) + (v * v)) < 0.173(REAL32)
                        l := 0.46(REAL32)
                      TRUE
                        SKIP
                    l := l * (0.25(REAL32) + (0.75(REAL32) * g))
                    --}}}
                    CASE kind
                      k.ice
                        SEQ
                          red := 0.60(REAL32) * l
                          green := 0.82(REAL32) * l
                          blue := 0.95(REAL32) * l
                      k.path, k.slope, k.thin
                        SEQ
                          red := 0.75(REAL32) * l
                          green := 0.52(REAL32) * l
                          blue := 0.25(REAL32) * l
                      ELSE
                        VAL m IS marble[(cx + cy) /\ 1] :
                        SEQ
                          red := m[0] * l
                          green := m[1] * l
                          blue := m[2] * l
            --}}}
          TRUE
            REAL32 z :
            SEQ
              IF
                across
                  SEQ
                    next.x := next.x + per.x
                    cx := cx + sx
                    at := at + sx
                TRUE
                  SEQ
                    next.y := next.y + per.y
                    cy := cy + sy
                    at := at + (sy * row)
              z := pz + (dz * t)
              left := left - 1
              IF
                (((cx < 0) OR (cx >= field.x)) OR ((cy < 0) OR (cy >= field.y))) OR (((z > top) AND (dz >= zero)) OR (left = 0))
                  SEQ
                    going := FALSE
                    IF
                      dz < zero
                        SEQ
                          red := 0.05(REAL32)
                          green := 0.05(REAL32)
                          blue := 0.14(REAL32)
                      TRUE
                        sky (dx, dy, dz, red, green, blue)
                (z < top) AND ((map[at] /\ #FF) >= k.stone)
                  --{{{  a stone from the side
                  VAL word IS map[at] :
                  REAL32 l :
                  SEQ
                    going := FALSE
                    l := 0.5(REAL32)
                    IF
                      across AND (sx > 0)
                        l := 1.05(REAL32)
                      (NOT across) AND (sy > 0)
                        l := 1.2(REAL32)
                      TRUE
                        SKIP
                    l := l * (0.45(REAL32) + (0.69(REAL32) * z))
                    IF
                      (word >> 16) <> 0
                        VAL g IS gem[(word >> 8) /\ #FF] :
                        SEQ
                          red := g[0] * l
                          green := g[1] * l
                          blue := g[2] * l
                      TRUE
                        VAL c IS side.colour[(word /\ #FF) - k.stone] :
                        SEQ
                          red := c[0] * l
                          green := c[1] * l
                          blue := c[2] * l
                  --}}}
                TRUE
                  SKIP
:
--}}}
--{{{  PROC paint.ball
PROC paint.ball (VAL [map.size]INT map, VAL [fine.size]BYTE fine, VAL [ball.words]INT order,
                 VAL INT me, workers, [most.up]BYTE out, INT size)
  -- the pixels are dealt like cards: colour and how much of it, 0 .. 4
  VAL [ball.words]REAL32 o RETYPES order :
  VAL REAL32 bx IS o[1] :
  VAL REAL32 by IS o[2] :
  VAL REAL32 r IS o[3] * 32.0(REAL32) :     -- in pixels, it gets smaller when the ball falls down
  VAL REAL32 light IS o[4] * screen.light :
  VAL REAL32 zero IS 0.0(REAL32) :
  VAL REAL32 one IS 1.0(REAL32) :
  INT left, high, i :
  REAL32 mx, my, per.r :
  SEQ
    mx := bx * 32.0(REAL32)
    my := by * 32.0(REAL32)
    left := (INT TRUNC (mx + 64.0(REAL32))) - (64 + (ball.x / 2))
    high := (INT TRUNC (my + 64.0(REAL32))) - (64 + (ball.x / 2))
    per.r := one / r
    size := 0
    i := me
    WHILE i < ball.size
      REAL32 nx, ny, nz, d, cover :
      INT x, y, much :
      SEQ
        x := left + (i \ ball.x)
        y := high + (i / ball.x)
        i := i + workers
        nx := (((REAL32 ROUND x) + 0.5(REAL32)) - mx) * per.r
        ny := (((REAL32 ROUND y) + 0.5(REAL32)) - my) * per.r
        d := (nx * nx) + (ny * ny)
        d := SQRT (d)
        cover := ((o[8] - d) * r) + 0.5(REAL32)         -- o[8] < 1: it sinks, the floor cuts it
        IF
          cover <= zero
            much := 0
          cover >= one
            much := 4
          TRUE
            much := INT ROUND (cover * 4.0(REAL32))
        out[size + 1] := BYTE much
        IF
          much = 0
            out[size] := 0(BYTE)
          TRUE
            REAL32 red, green, blue, f, a :
            SEQ
              IF
                d > 0.995(REAL32)
                  SEQ
                    nx := (nx * 0.995(REAL32)) / d
                    ny := (ny * 0.995(REAL32)) / d
                TRUE
                  SKIP
              nz := one - ((nx * nx) + (ny * ny))
              nz := SQRT (nz)
              reflect (map, bx, by, nx, ny, nz, red, green, blue)
              f := one - nz
              f := 0.90(REAL32) - ((f * (f * f)) * 0.45(REAL32))
              --{{{  a blue band and two blue dots, they show how it rolls
              a := ABS (((nx * o[5]) + (ny * o[6])) + (nz * o[7]))
              IF
                (a < 0.15(REAL32)) OR (a > 0.93(REAL32))
                  REAL32 l :
                  SEQ
                    l := ((nx * sun.x) + (ny * sun.y)) + (nz * sun.z)
                    IF
                      l < zero
                        l := 0.35(REAL32)
                      TRUE
                        l := 0.35(REAL32) + (0.75(REAL32) * l)
                    f := f * 0.25(REAL32)
                    red := (red * f) + (0.05(REAL32) * l)
                    green := (green * f) + (0.42(REAL32) * l)
                    blue := (blue * f) + (0.80(REAL32) * l)
                TRUE
                  SEQ
                    red := red * f
                    green := green * f
                    blue := blue * f
              --}}}
              put.colour (fine, red * light, green * light, blue * light,
                          pattern[((y /\ 3) << 2) \/ (x /\ 3)], out[size])
        size := size + 2
:
--}}}
