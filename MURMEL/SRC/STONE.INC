-- STONE.INC - calculates the picture of the cells, needs PROTOCOL.INC, NOISE.INC
--
-- The camera looks straight down, so there is no search for what a ray hits: it is always the
-- cell below. From there one more ray goes to the sun. Each of the 4 or 16 rays of a pixel
-- goes to another point of the sun, that makes the soft edges of the shadows.

--{{{  colours, red green blue 0 .. 1
VAL [colours][3]REAL32 gem IS [[0.95(REAL32), 0.16(REAL32), 0.12(REAL32)], [0.15(REAL32), 0.45(REAL32), 1.0(REAL32)], [0.1(REAL32), 0.8(REAL32), 0.25(REAL32)],
                               [1.0(REAL32), 0.8(REAL32), 0.08(REAL32)], [0.8(REAL32), 0.2(REAL32), 0.95(REAL32)], [0.05(REAL32), 0.85(REAL32), 0.9(REAL32)],
                               [1.0(REAL32), 0.48(REAL32), 0.05(REAL32)], [0.95(REAL32), 0.95(REAL32), 0.95(REAL32)]] :
VAL [2][3]REAL32 marble IS [[0.80(REAL32), 0.70(REAL32), 0.56(REAL32)], [0.66(REAL32), 0.56(REAL32), 0.44(REAL32)]] :
VAL REAL32 screen.light IS 27.96(REAL32) :          -- white is 27.96 of 31
--}}}
--{{{  dots of the open stones like on dice, the middle is 0
VAL REAL32 dot.step IS 0.125(REAL32) :
VAL dots IS [[0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0],
             [-1,-1, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0],
             [-1,-1, 0,0, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0],
             [-1,-1, 1,1, -1,1, 1,-1, 0,0, 0,0, 0,0, 0,0],
             [-1,-1, 1,1, -1,1, 1,-1, 0,0, 0,0, 0,0, 0,0],
             [-1,-1, 1,1, -1,1, 1,-1, -1,0, 1,0, 0,0, 0,0],
             [-1,-1, 1,1, -1,1, 1,-1, -1,0, 1,0, 0,0, 0,0],
             [-1,-1, 1,1, -1,1, 1,-1, -1,0, 1,0, 0,-1, 0,1]] :
--}}}
--{{{  pattern for colours in between, -0.45 .. 0.45
VAL [16]REAL32 pattern IS [-0.422(REAL32), 0.028(REAL32), -0.309(REAL32), 0.141(REAL32),
                           0.253(REAL32), -0.197(REAL32), 0.366(REAL32), -0.084(REAL32),
                           -0.253(REAL32), 0.197(REAL32), -0.366(REAL32), 0.084(REAL32),
                           0.422(REAL32), -0.028(REAL32), 0.309(REAL32), -0.141(REAL32)] :
--}}}
--{{{  PROC sky
PROC sky (VAL REAL32 dx, dy, dz, REAL32 red, green, blue)
  -- what is above the field: blue, light at the horizon, and a window with a cross
  REAL32 h :
  SEQ
    h := 1.0(REAL32) - dz
    IF
      h > 1.0(REAL32)
        h := 1.0(REAL32)
      TRUE
        SKIP
    h := h * h
    red := 0.20(REAL32) + (0.62(REAL32) * h)
    green := 0.34(REAL32) + (0.50(REAL32) * h)
    blue := 0.62(REAL32) + (0.30(REAL32) * h)
    IF
      dz > 0.3(REAL32)
        REAL32 x, y :
        SEQ
          h := 1.0(REAL32) / dz
          x := ABS ((dx * h) + 0.70(REAL32))
          y := ABS ((dy * h) + 0.89(REAL32))
          IF
            ((x < 0.56(REAL32)) AND (y < 0.56(REAL32))) AND ((x > 0.05(REAL32)) AND (y > 0.05(REAL32)))
              SEQ
                red := 1.25(REAL32)
                green := 1.22(REAL32)
                blue := 1.12(REAL32)
            TRUE
              SKIP
      TRUE
        SKIP
:
--}}}
--{{{  PROC paint.tile
PROC paint.tile (VAL [map.size]INT map, VAL [fine.size]BYTE fine, VAL INT tile, n, [tile.size]BYTE out)
  -- n x n rays for each pixel
  VAL REAL32 one IS 1.0(REAL32) :
  VAL REAL32 zero IS 0.0(REAL32) :
  VAL number IS tile / per.cell :
  VAL cx IS number \ field.x :
  VAL cy IS number / field.x :
  VAL at IS ((cy + 1) * row) + (cx + 1) :
  VAL part IS tile /\ (per.cell - 1) :
  VAL left IS (part /\ 1) * tile.x :         -- in the cell
  VAL high IS (part >> 1) * tile.y :
  VAL word IS map[at] :
  VAL kind IS word /\ #FF :
  VAL detail IS (word >> 8) /\ #FF :
  VAL open IS (word >> 16) /\ #FF :
  --{{{  the neighbours
  VAL kw IS map[at - 1] /\ #FF :
  VAL ke IS map[at + 1] /\ #FF :
  VAL kn IS map[at - row] /\ #FF :
  VAL ks IS map[at + row] /\ #FF :
  VAL knw IS map[at - (row + 1)] /\ #FF :
  VAL BOOL w IS kw >= k.stone :
  VAL BOOL e IS ke >= k.stone :
  VAL BOOL no IS kn >= k.stone :
  VAL BOOL so IS ks >= k.stone :
  VAL BOOL nw IS knw >= k.stone :
  VAL BOOL icy IS (kind = k.ice) OR ((kind = k.hole) AND ((kw = k.ice) OR (ke = k.ice))) :
  --}}}
  REAL32 red, green, blue :          -- sum of the rays
  REAL32 step, share :
  REAL32 a0, a1, a2 :                -- colour of the material at this pixel
  REAL32 b0, b1, b2 :                -- at this ray
  REAL32 shade :                     -- it is darker next to a stone
  REAL32 u, v, nx, ny, nz, gloss :
  [tile.x]REAL32 shade.col :
  [tile.y]REAL32 shade.line :
  BOOL sunny :
  --{{{  PROC bevel
  PROC bevel (VAL REAL32 distance, VAL REAL32 per.width, REAL32 value)
    -- 1 at the edge, 0 inside
    SEQ
      value := one - (distance * per.width)
      IF
        value < zero
          value := zero
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC lit
  PROC lit ()
    -- light of the sun and from around on a surface with the direction n, colour b
    REAL32 l :
    SEQ
      nz := one - ((nx * nx) + (ny * ny))
      IF
        nz > zero
          nz := SQRT (nz)
        TRUE
          nz := zero
      l := 0.36(REAL32) + (0.10(REAL32) * nz)
      IF
        sunny
          REAL32 s :
          SEQ
            s := ((nx * sun.x) + (ny * sun.y)) + (nz * sun.z)
            IF
              s > zero
                l := l + (0.78(REAL32) * s)
              TRUE
                SKIP
        TRUE
          SKIP
      IF
        gloss > zero
          REAL32 t, r, g, b :
          SEQ
            t := nz + nz
            sky (t * nx, t * ny, (t * nz) - one, r, g, b)
            l := l * (one - gloss)
            red := red + ((b0 * l) + (r * gloss))
            green := green + ((b1 * l) + (g * gloss))
            blue := blue + ((b2 * l) + (b * gloss))
        TRUE
          SEQ
            red := red + (b0 * l)
            green := green + (b1 * l)
            blue := blue + (b2 * l)
  :
  --}}}
  --{{{  PROC sun
  PROC sun (VAL INT i, j, spot)
    -- does the ray to the sun hit a stone? Only the neighbours left and above can be in the way
    REAL32 hx, hy :                  -- at this height it leaves the cell
    SEQ
      hx := lean.x
      hy := lean.y
      IF
        n > 1
          VAL s IS (((i * 7) + (j * 5)) + spot) /\ 15 :
          SEQ
            hx := hx + (((REAL32 ROUND (s /\ 3)) - 1.5(REAL32)) * 0.05(REAL32))
            hy := hy + (((REAL32 ROUND (s >> 2)) - 1.5(REAL32)) * 0.05(REAL32))
        TRUE
          SKIP
      hx := u / hx
      hy := v / hy
      IF
        hx < hy
          sunny := NOT (((hx < top) AND w) OR ((hy < top) AND nw))
        TRUE
          sunny := NOT (((hy < top) AND no) OR ((hx < top) AND nw))
  :
  --}}}
  --{{{  PROC stone
  PROC stone ()
    VAL BOOL all IS kind <> k.wall :         -- walls grow together
    REAL32 width, ax, ay, d, x, y :
    SEQ
      width := 11.1(REAL32)
      IF
        all
          SKIP
        TRUE
          width := 6.67(REAL32)
      --{{{  round edges
      ax := zero
      ay := zero
      IF
        all OR (kw <> k.wall)
          SEQ
            bevel (u, width, d)
            ax := -d
        TRUE
          SKIP
      IF
        all OR (ke <> k.wall)
          SEQ
            bevel (one - u, width, d)
            ax := ax + d
        TRUE
          SKIP
      IF
        all OR (kn <> k.wall)
          SEQ
            bevel (v, width, d)
            ay := -d
        TRUE
          SKIP
      IF
        all OR (ks <> k.wall)
          SEQ
            bevel (one - v, width, d)
            ay := ay + d
        TRUE
          SKIP
      --}}}
      IF
        ((ax * ax) + (ay * ay)) >= one
          SEQ                                -- beside the corner
            red := red + 0.22(REAL32)
            green := green + 0.19(REAL32)
            blue := blue + 0.15(REAL32)
        TRUE
          SEQ
            nx := ax * 0.92(REAL32)
            ny := ay * 0.92(REAL32)
            sunny := TRUE
            x := u - 0.5(REAL32)
            y := v - 0.5(REAL32)
            d := (x * x) + (y * y)
            CASE kind
              k.wall
                SEQ
                  gloss := 0.10(REAL32)
                  b0 := a0
                  b1 := a1
                  b2 := a2
              k.bump
                --{{{  red, with a white ring
                SEQ
                  gloss := 0.12(REAL32)
                  b0 := 0.80(REAL32)
                  b1 := 0.10(REAL32)
                  b2 := 0.08(REAL32)
                  IF
                    d < 0.1225(REAL32)
                      SEQ
                        nx := x * 2.3(REAL32)
                        ny := y * 2.3(REAL32)
                        IF
                          d > 0.0576(REAL32)
                            SEQ
                              b0 := 0.88(REAL32)
                              b1 := 0.88(REAL32)
                              b2 := 0.88(REAL32)
                          TRUE
                            SKIP
                    TRUE
                      SKIP
                --}}}
              ELSE
                --{{{  a golden lid in a ring of steel, below it a gem with dots
                SEQ
                  gloss := 0.16(REAL32)
                  b0 := 0.17(REAL32)
                  b1 := 0.18(REAL32)
                  b2 := 0.22(REAL32)
                  IF
                    d >= 0.16(REAL32)
                      SKIP
                    d > 0.1156(REAL32)
                      REAL32 g :
                      SEQ
                        d := SQRT (d)
                        g := ((d - 0.37(REAL32)) * 26.0(REAL32)) / d
                        nx := x * g
                        ny := y * g
                        b0 := 0.75(REAL32)
                        b1 := 0.76(REAL32)
                        b2 := 0.80(REAL32)
                        gloss := 0.45(REAL32)
                    TRUE
                      REAL32 lid :
                      SEQ
                        lid := (REAL32 ROUND (all.open - open)) * 0.085(REAL32)
                        IF
                          d < (lid * lid)
                            SEQ
                              nx := x * 2.2(REAL32)
                              ny := y * 2.2(REAL32)
                              b0 := 1.0(REAL32)
                              b1 := 0.70(REAL32)
                              b2 := 0.22(REAL32)
                              gloss := 0.24(REAL32)
                          TRUE
                            BOOL dot :
                            REAL32 dx, dy :
                            SEQ
                              nx := x * 2.4(REAL32)
                              ny := y * 2.4(REAL32)
                              gloss := 0.10(REAL32)
                              b0 := (gem[detail][0] * 1.15(REAL32)) + 0.05(REAL32)
                              b1 := (gem[detail][1] * 1.15(REAL32)) + 0.05(REAL32)
                              b2 := (gem[detail][2] * 1.15(REAL32)) + 0.05(REAL32)
                              dot := FALSE
                              SEQ i = 0 FOR detail + 1
                                SEQ
                                  dx := x - ((REAL32 ROUND dots[detail][2 * i]) * dot.step)
                                  dy := y - ((REAL32 ROUND dots[detail][(2 * i) + 1]) * dot.step)
                                  dot := dot OR (((dx * dx) + (dy * dy)) < 0.0021(REAL32))
                              IF
                                NOT dot
                                  SKIP
                                detail = 7
                                  SEQ
                                    b0 := 0.05(REAL32)
                                    b1 := 0.05(REAL32)
                                    b2 := 0.05(REAL32)
                                TRUE
                                  SEQ
                                    b0 := 1.1(REAL32)
                                    b1 := 1.1(REAL32)
                                    b2 := 1.1(REAL32)
                --}}}
            lit ()
  :
  --}}}
  --{{{  PROC path
  PROC path (VAL INT i, j, spot, VAL REAL32 r, g, b)
    -- boards, and what is beside them: r g b
    REAL32 x, y, ax, ay, d, best, s :
    INT arm :                        -- 0 none, 1 left and right, 2 up and down, 3 the middle
    SEQ
      x := u - 0.5(REAL32)
      y := v - 0.5(REAL32)
      ax := ABS (x)
      ay := ABS (y)
      best := one
      arm := 0
      d := zero
      IF
        (((detail /\ 1) <> 0) AND (x < zero)) OR (((detail /\ 2) <> 0) AND (x > zero))
          SEQ
            best := ay
            d := y
            arm := 1
        TRUE
          SKIP
      IF
        ((((detail /\ 4) <> 0) AND (y < zero)) OR (((detail /\ 8) <> 0) AND (y > zero))) AND (ax < best)
          SEQ
            best := ax
            d := x
            arm := 2
        TRUE
          SKIP
      IF
        (arm = 0) AND (((ax * ax) + (ay * ay)) < 0.09(REAL32))
          SEQ
            arm := 3
            best := zero
        TRUE
          SKIP
      IF
        (arm = 0) OR (best > half.way)
          SEQ
            red := red + r
            green := green + g
            blue := blue + b
        TRUE
          SEQ
            s := (best * 3.333(REAL32)) - 0.7(REAL32)
            IF
              s > zero
                SEQ
                  s := s * 2.7(REAL32)
                  IF
                    d < zero
                      s := -s
                    TRUE
                      SKIP
              TRUE
                s := zero
            nx := zero
            ny := zero
            CASE arm
              1
                SEQ
                  ny := s
                  s := u * 4.0(REAL32)
              2
                SEQ
                  nx := s
                  s := v * 4.0(REAL32)
              ELSE
                s := 0.5(REAL32)
            s := s - (REAL32 TRUNC (INT TRUNC s))
            b0 := a0 * shade
            b1 := a1 * shade
            b2 := a2 * shade
            IF
              s < 0.09(REAL32)
                SEQ
                  b0 := b0 * 0.5(REAL32)
                  b1 := b1 * 0.5(REAL32)
                  b2 := b2 * 0.5(REAL32)
              TRUE
                SKIP
            gloss := zero
            sun (i, j, spot)
            lit ()
  :
  --}}}
  --{{{  PROC ground
  PROC ground (VAL INT i, j, spot)
    -- floor, ice, slope and hole
    REAL32 d :
    BOOL deep :
    SEQ
      nx := zero
      ny := zero
      b0 := a0
      b1 := a1
      b2 := a2
      gloss := zero
      deep := FALSE
      sun (i, j, spot)
      IF
        icy
          gloss := 0.18(REAL32)
        TRUE
          --{{{  joints between the tiles, and the edge above the nothing
          SEQ
            IF
              kw = k.void
                SEQ
                  bevel (u, 11.1(REAL32), d)
                  nx := -(d * 0.65(REAL32))
              u < 0.022(REAL32)
                nx := 0.32(REAL32)
              TRUE
                SKIP
            IF
              ke = k.void
                SEQ
                  bevel (one - u, 11.1(REAL32), d)
                  nx := nx + (d * 0.65(REAL32))
              u > 0.978(REAL32)
                nx := -0.32(REAL32)
              TRUE
                SKIP
            IF
              kn = k.void
                SEQ
                  bevel (v, 11.1(REAL32), d)
                  ny := -(d * 0.65(REAL32))
              v < 0.022(REAL32)
                ny := 0.32(REAL32)
              TRUE
                SKIP
            IF
              ks = k.void
                SEQ
                  bevel (one - v, 11.1(REAL32), d)
                  ny := ny + (d * 0.65(REAL32))
              v > 0.978(REAL32)
                ny := -0.32(REAL32)
              TRUE
                SKIP
          --}}}
      CASE kind
        k.hole
          --{{{  a round edge, inside it is dark. The sun only gets to the lower right
          REAL32 x, y :
          SEQ
            x := u - 0.5(REAL32)
            y := v - 0.5(REAL32)
            d := (x * x) + (y * y)
            IF
              d >= 0.1764(REAL32)
                SKIP
              d > (pit * pit)
                SEQ
                  nx := -(x + x)
                  ny := -(y + y)
                  b0 := b0 * 0.8(REAL32)
                  b1 := b1 * 0.8(REAL32)
                  b2 := b2 * 0.8(REAL32)
              TRUE
                REAL32 q :
                SEQ
                  deep := TRUE
                  q := (x * 0.6(REAL32)) + (y * 0.8(REAL32))
                  IF
                    q > zero
                      q := 0.02(REAL32) + ((q * q) * 1.6(REAL32))
                    TRUE
                      q := 0.02(REAL32)
                  red := red + (q * 0.9(REAL32))
                  green := green + (q * 0.75(REAL32))
                  blue := blue + (q * 0.6(REAL32))
          --}}}
        k.slope
          --{{{  arrows
          REAL32 p, c :
          SEQ
            IF
              detail = 0
                SEQ
                  p := one - u
                  c := v
              detail = 1
                SEQ
                  p := u
                  c := v
              detail = 2
                SEQ
                  p := one - v
                  c := u
              TRUE
                SEQ
                  p := v
                  c := u
            c := ABS (c - 0.5(REAL32))
            p := (p + c) * 2.0(REAL32)
            p := p - (REAL32 TRUNC (INT TRUNC p))
            b0 := b0 * 0.62(REAL32)
            b1 := b1 * 0.62(REAL32)
            b2 := b2 * 0.62(REAL32)
            IF
              (p < 0.42(REAL32)) AND (c <= 0.42(REAL32))
                SEQ
                  b0 := b0 + 0.40(REAL32)
                  b1 := b1 + 0.24(REAL32)
              TRUE
                SKIP
          --}}}
        ELSE
          SKIP
      IF
        deep
          SKIP
        TRUE
          SEQ
            b0 := b0 * shade
            b1 := b1 * shade
            b2 := b2 * shade
            lit ()
  :
  --}}}
  SEQ
    step := one / (REAL32 ROUND (cell * n))
    share := screen.light / (REAL32 ROUND (n * n))
    IF
      kind >= k.bump
        SKIP
      TRUE
        VAL REAL32 x IS (REAL32 ROUND ((cx * cell) + left)) * 0.03125(REAL32) :
        VAL REAL32 y IS (REAL32 ROUND ((cy * cell) + high)) * 0.03125(REAL32) :
        SEQ
          --{{{  hills
          make.hills (0, (x * 3.0(REAL32)) + 7.0(REAL32), (y * 3.0(REAL32)) + 3.0(REAL32), 0.09375(REAL32))
          make.hills (1, (x * 11.0(REAL32)) + 1.0(REAL32), (y * 11.0(REAL32)) + 5.0(REAL32), 0.34375(REAL32))
          IF
            (kind = k.void) OR (kind = k.path)
              make.hills (2, (x * 0.7(REAL32)) + 9.0(REAL32), (y * 0.7(REAL32)) + 2.0(REAL32), 0.021875(REAL32))
            TRUE
              SKIP
          --}}}
          --{{{  less light next to the stones
          REAL32 a, q :
          SEQ
            SEQ i = 0 FOR tile.x
              SEQ
                a := ((REAL32 ROUND (left + i)) + 0.5(REAL32)) * 0.03125(REAL32)
                shade.col[i] := one
                IF
                  w
                    SEQ
                      bevel (a, 3.333(REAL32), q)
                      shade.col[i] := one - ((q * q) * 0.35(REAL32))
                  TRUE
                    SKIP
                IF
                  e
                    SEQ
                      bevel (one - a, 3.333(REAL32), q)
                      shade.col[i] := shade.col[i] * (one - ((q * q) * 0.35(REAL32)))
                  TRUE
                    SKIP
            SEQ i = 0 FOR tile.y
              SEQ
                a := ((REAL32 ROUND (high + i)) + 0.5(REAL32)) * 0.03125(REAL32)
                shade.line[i] := one
                IF
                  no
                    SEQ
                      bevel (a, 3.333(REAL32), q)
                      shade.line[i] := one - ((q * q) * 0.35(REAL32))
                  TRUE
                    SKIP
                IF
                  so
                    SEQ
                      bevel (one - a, 3.333(REAL32), q)
                      shade.line[i] := shade.line[i] * (one - ((q * q) * 0.35(REAL32)))
                  TRUE
                    SKIP
          --}}}
    SEQ py = 0 FOR tile.y
      SEQ px = 0 FOR tile.x
        VAL x IS left + px :                 -- in the cell
        VAL y IS high + py :
        VAL sx IS (cx * cell) + x :          -- on the screen
        VAL sy IS (cy * cell) + y :
        VAL spot IS ((sx * 3) + (sy * 5)) /\ 7 :
        REAL32 n1, n2 :
        REAL32 void0, void1, void2 :
        SEQ
          red := zero
          green := zero
          blue := zero
          --{{{  material: it does not change within a pixel
          IF
            kind >= k.bump
              SKIP
            TRUE
              SEQ
                noise (0, px, py, n1)
                noise (1, px, py, n2)
          IF
            (kind = k.void) OR (kind = k.path)
              --{{{  the nothing: clouds and stars
              REAL32 g :
              SEQ
                noise (2, px, py, g)
                g := g * g
                void0 := 0.03(REAL32) + ((g * n1) * 0.10(REAL32))
                void1 := 0.03(REAL32) + (g * 0.07(REAL32))
                void2 := 0.08(REAL32) + (g * 0.22(REAL32))
                IF
                  chance[(chance[sx /\ 255] + sy) /\ 255] > 252
                    SEQ
                      void0 := void0 + 0.55(REAL32)
                      void1 := void1 + 0.55(REAL32)
                      void2 := void2 + 0.55(REAL32)
                  TRUE
                    SKIP
              --}}}
            TRUE
              SKIP
          IF
            kind = k.wall
              REAL32 g :
              SEQ
                g := (0.395(REAL32) + (0.5(REAL32) * n1)) + (0.45(REAL32) * n2)
                a0 := 0.36(REAL32) * g
                a1 := 0.45(REAL32) * g
                a2 := 0.60(REAL32) * g
            icy
              REAL32 g :
              SEQ
                g := (0.74(REAL32) + (0.22(REAL32) * n1)) + (0.14(REAL32) * n2)
                IF
                  (ABS (n1 - 0.5(REAL32))) < 0.012(REAL32)
                    g := g + 0.14(REAL32)           -- a crack
                  TRUE
                    SKIP
                a0 := 0.60(REAL32) * g
                a1 := 0.82(REAL32) * g
                a2 := 0.95(REAL32) * g
            kind = k.path
              REAL32 g :
              SEQ
                g := (0.86(REAL32) + (0.18(REAL32) * n1)) + (0.12(REAL32) * n2)
                a0 := 0.72(REAL32) * g
                a1 := 0.50(REAL32) * g
                a2 := 0.27(REAL32) * g
            kind = k.thin
              --{{{  burnt clay with cracks
              REAL32 g :
              SEQ
                g := (0.80(REAL32) + (0.22(REAL32) * n1)) + (0.16(REAL32) * n2)
                IF
                  (ABS (n1 - 0.5(REAL32))) < 0.035(REAL32)
                    g := g * 0.45(REAL32)
                  (ABS (n2 - 0.5(REAL32))) < 0.03(REAL32)
                    g := g * 0.7(REAL32)
                  TRUE
                    SKIP
                a0 := 0.80(REAL32) * g
                a1 := 0.45(REAL32) * g
                a2 := 0.30(REAL32) * g
              --}}}
            kind < k.wall
              VAL m IS marble[(cx + cy) /\ 1] :
              REAL32 g :
              SEQ
                g := (0.86(REAL32) + (0.18(REAL32) * n1)) + (0.12(REAL32) * n2)
                a0 := m[0] * g
                a1 := m[1] * g
                a2 := m[2] * g
            TRUE
              SKIP
          --}}}
          shade := shade.col[px] * shade.line[py]
          IF
            kind = k.void
              SEQ
                red := void0 * screen.light
                green := void1 * screen.light
                blue := void2 * screen.light
            TRUE
              SEQ
                --{{{  the rays
                SEQ j = 0 FOR n
                  SEQ i = 0 FOR n
                    SEQ
                      u := ((REAL32 ROUND ((x * n) + i)) + 0.5(REAL32)) * step
                      v := ((REAL32 ROUND ((y * n) + j)) + 0.5(REAL32)) * step
                      IF
                        kind >= k.stone
                          stone ()
                        kind = k.path
                          path (i, j, spot, void0, void1, void2)
                        TRUE
                          ground (i, j, spot)
                --}}}
                red := red * share
                green := green * share
                blue := blue * share
          put.colour (fine, red, green, blue, pattern[((y /\ 3) << 2) \/ (x /\ 3)], out[(py * tile.x) + px])
:
--}}}
