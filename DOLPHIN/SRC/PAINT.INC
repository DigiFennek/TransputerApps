-- PAINT.INC - paints one line of the level
--
-- Careful: the compiler can leave a REAL32 on the stack of the floating point unit while a
-- function is called, and the function destroys it. So the result of a function that
-- calculates with REAL32 always goes into a variable or an abbreviation of its own first.
--
-- needs PROTOCOL.INC, LEVEL.INC, NOISE.INC and SINE.INC

--{{{  what is the same for all lines
[world.x]REAL32 floor :              -- where the ground begins
[world.x]REAL32 reef :               -- and the dark hills far away in the water
[world.x]REAL32 hill :               -- and those behind the sea
[world.x]REAL32 ice.top, ice.low :   -- the roof of ice, a hole if low is above top
VAL weeds IS world.x / 7 :
[weeds]REAL32 weed.x, weed.base, weed.high, weed.bend :
VAL corals IS world.x / 38 :
[corals]REAL32 coral.x, coral.base, coral.size :
[corals]INT coral.colour :
[corals]BOOL coral.fan :
VAL raster IS [[-0.441(REAL32), 0.088(REAL32), -0.324(REAL32), 0.206(REAL32)], [0.324(REAL32), -0.147(REAL32), 0.441(REAL32), -0.029(REAL32)],
               [-0.265(REAL32), 0.265(REAL32), -0.382(REAL32), 0.147(REAL32)], [0.5(REAL32), 0.029(REAL32), 0.382(REAL32), -0.088(REAL32)]] :
--}}}

--{{{  REAL32 FUNCTION rough
REAL32 FUNCTION rough (VAL REAL32 x, y)
  -- the surface[lev] of the rocks, 0 .. 1.85
  REAL32 big, middle, small :
  VALOF
    SEQ
      big := noise (x * 0.0526(REAL32), y * 0.0667(REAL32))
      middle := noise (x * 0.125(REAL32), (y * 0.143(REAL32)) + 9.0(REAL32))
      small := noise (x * 0.294(REAL32), (y * 0.323(REAL32)) + 31.0(REAL32))
    RESULT (big + (middle * 0.55(REAL32))) + (small * 0.3(REAL32))
:
--}}}
--{{{  INT FUNCTION step
INT FUNCTION step (VAL REAL32 value, VAL INT most)
  -- a whole number from 0 to most
  INT n :
  VALOF
    IF
      value <= 0.0(REAL32)
        n := 0
      value >= (REAL32 ROUND most)
        n := most
      TRUE
        n := INT TRUNC value
    RESULT n
:
--}}}
--{{{  REAL32 FUNCTION ellipse
REAL32 FUNCTION ellipse (VAL REAL32 x, y, rx, ry)
  -- 1 is the edge
  REAL32 result :
  VALOF
    VAL a IS x / rx :
    VAL b IS y / ry :
    result := SQRT ((a * a) + (b * b))
    RESULT result
:
--}}}
--{{{  PROC start.paint
PROC start.paint ()
  SEQ
    --{{{  ground and hills
    INT p, wrap :
    SEQ
      p := 0
      wrap := world.x
      IF
        lev = time
          wrap := half                       -- the same place twice
        TRUE
          SKIP
      SEQ i = 0 FOR world.x
        VAL x IS REAL32 ROUND (i \ wrap) :
        VAL w1 IS wave (x * 0.0263(REAL32), 3) :
        VAL w2 IS wave (x * 0.111(REAL32), 5) :
        VAL w3 IS wave (x * 0.0111(REAL32), 9) :
        VAL w4 IS wave (x * 0.0476(REAL32), 11) :
        VAL w5 IS wave (x * 0.0143(REAL32), 23) :
        VAL w6 IS wave (x * 0.0588(REAL32), 24) :
        SEQ
          IF
            i >= ground[lev][p + 1][0]
              p := p + 1
            TRUE
              SKIP
          INT x0, y0, x1, y1 :
          SEQ
            x0 := ground[lev][p][0]
            y0 := ground[lev][p][1]
            x1 := ground[lev][p + 1][0]
            y1 := ground[lev][p + 1][1]
            floor[i] := (((REAL32 ROUND y0) + (((REAL32 ROUND (y1 - y0)) * (REAL32 ROUND (i - x0))) /
                        (REAL32 ROUND (x1 - x0)))) + ((w1 - 0.5(REAL32)) * 22.0(REAL32))) +
                        ((w2 - 0.5(REAL32)) * 5.0(REAL32))
          reef[i] := (250.0(REAL32) + ((w3 - 0.5(REAL32)) * 150.0(REAL32))) +
                     ((w4 - 0.5(REAL32)) * 26.0(REAL32))
          hill[i] := ((REAL32 ROUND (surface[lev] - 6)) - (w5 * 30.0(REAL32))) -
                     (w6 * 5.0(REAL32))
    --}}}
    IF
      lev = sea
        SEQ i = 0 FOR world.x                -- no land far and wide, and it is deep
          SEQ
            hill[i] := REAL32 ROUND world.y
            reef[i] := reef[i] + 70.0(REAL32)
      TRUE
        SKIP
    IF
      lev = machine
        SEQ i = 0 FOR world.x                -- no land, and old towers far away
          VAL w1 IS wave (REAL32 ROUND (i / 37), 61) :
          VAL w2 IS wave (REAL32 ROUND (i / 12), 62) :
          SEQ
            hill[i] := REAL32 ROUND world.y
            reef[i] := (330.0(REAL32) - (w1 * 170.0(REAL32))) - (w2 * 16.0(REAL32))
      TRUE
        SKIP
    IF
      lev = time
        SEQ i = 0 FOR world.x
          --{{{  a volcano, long ago it was higher
          VAL d IS ABS (REAL32 ROUND ((i \ half) - 330)) :
          REAL32 high :
          SEQ
            high := 74.0(REAL32) - (d * 0.62(REAL32))
            IF
              high > 58.0(REAL32)
                high := 58.0(REAL32)
              TRUE
                SKIP
            IF
              i >= half
                high := high * 0.45(REAL32)
              TRUE
                SKIP
            IF
              high > 0.0(REAL32)
                hill[i] := hill[i] - high
              TRUE
                SKIP
          --}}}
      TRUE
        SKIP
    IF
      lev = city
        --{{{  flat floors. Far away there are more columns, in the water and on land
        SEQ i = 0 FOR world.x
          VAL x IS REAL32 ROUND i :
          VAL w1 IS wave (x * 0.013(REAL32), 51) :
          VAL w2 IS wave (REAL32 ROUND (i / 44), 52) :
          VAL w3 IS wave (REAL32 ROUND (i / 11), 53) :
          VAL w4 IS wave (x * 0.3(REAL32), 54) :
          INT p :
          SEQ
            p := 0
            WHILE i >= ground[city][p + 1][0]
              p := p + 1
            VAL x0 IS ground[city][p][0] :
            VAL y0 IS ground[city][p][1] :
            VAL x1 IS ground[city][p + 1][0] :
            VAL y1 IS ground[city][p + 1][1] :
            floor[i] := REAL32 ROUND (y0 + (((y1 - y0) * (i - x0)) / (x1 - x0)))
            reef[i] := 318.0(REAL32) + (w1 * 40.0(REAL32))
            IF
              ((i \ 44) < 15) AND (w2 > 0.3(REAL32))
                reef[i] := (300.0(REAL32) - (w2 * 120.0(REAL32))) + (w4 * 5.0(REAL32))
              TRUE
                SKIP
            IF
              ((i > 480) AND (i < 700)) AND (((i \ 11) < 4) AND (w3 > 0.25(REAL32)))
                hill[i] := hill[i] - (7.0(REAL32) + (w3 * 17.0(REAL32)))
              TRUE
                SKIP
        --}}}
      TRUE
        SKIP
    IF
      lev = ice
        --{{{  the roof, what hangs down from it, holes
        SEQ i = 0 FOR world.x
          VAL x IS REAL32 ROUND i :
          VAL w1 IS wave (x * 0.021(REAL32), 31) :
          VAL w2 IS wave (x * 0.037(REAL32), 32) :
          VAL w3 IS wave (x * 0.19(REAL32), 33) :
          VAL w4 IS wave (x * 0.083(REAL32), 34) :
          INT near :                         -- pixels to the next hole
          SEQ
            hill[i] := REAL32 ROUND world.y
            ice.top[i] := (131.0(REAL32) - (w1 * 13.0(REAL32))) - (w4 * 3.0(REAL32))
            ice.low[i] := (156.0(REAL32) + (w2 * 26.0(REAL32))) + (w4 * 8.0(REAL32))
            SEQ k = 0 FOR SIZE keels
              VAL d IS (x - (REAL32 ROUND keels[k][0])) / (REAL32 ROUND keels[k][1]) :
              VAL q IS 1.0(REAL32) - (d * d) :
              IF
                q > 0.0(REAL32)
                  ice.low[i] := ice.low[i] + (((REAL32 ROUND keels[k][2]) - 175.0(REAL32)) * q)
                TRUE
                  SKIP
            IF
              w3 > 0.62(REAL32)                     -- small icicles that stay
                ice.low[i] := ice.low[i] + ((w3 - 0.62(REAL32)) * 60.0(REAL32))
              TRUE
                SKIP
            near := 1000
            SEQ k = 0 FOR SIZE holes
              INT d :
              SEQ
                d := holes[k][0] - i
                IF
                  d < (i - holes[k][1])
                    d := i - holes[k][1]
                  TRUE
                    SKIP
                IF
                  d < near
                    near := d
                  TRUE
                    SKIP
            IF
              near < 0
                ice.low[i] := -1000.0(REAL32)
              near < 40                      -- thinner at the edge
                VAL most IS 150.0(REAL32) + (((REAL32 ROUND (near * near)) * 0.05(REAL32)) + (w4 * 5.0(REAL32))) :
                IF
                  ice.low[i] > most
                    ice.low[i] := most
                  TRUE
                    SKIP
              TRUE
                SKIP
        --}}}
      TRUE
        SKIP
    --{{{  weeds
    SEQ i = 0 FOR weeds
      VAL n IS REAL32 ROUND i :
      VAL r IS wave (n, 77) :
      VAL aside IS wave (n, 78) :
      REAL32 patch :
      SEQ
        weed.x[i] := ((n + 0.5(REAL32)) * 7.0(REAL32)) + ((aside - 0.5(REAL32)) * 5.0(REAL32))
        weed.base[i] := floor[(i * 7) + 3]
        weed.bend[i] := r * 6.0(REAL32)
        patch := wave (weed.x[i] * 0.0167(REAL32), 50)
        IF
          ((patch > 0.5(REAL32)) AND ((weed.base[i] > 190.0(REAL32)) AND ((lev < ice) AND (lev <> ice)))) AND (((i * 7) + 20) < cliff.x[lev])
            weed.high[i] := 14.0(REAL32) + ((r * 60.0(REAL32)) * patch)
          (lev = time) AND (((i * 7) < (half - 30)) AND (patch > 0.33(REAL32)))
            SEQ
              weed.high[i] := 24.0(REAL32) + ((r * 90.0(REAL32)) * patch)
              SEQ s = 0 FOR SIZE shell.at[time]      -- not in front of the sprouts
                VAL d IS (i * 7) - shell.at[time][s][0] :
                IF
                  (d > (-26)) AND (d < 24)
                    weed.high[i] := 0.0(REAL32)
                  TRUE
                    SKIP
          TRUE
            weed.high[i] := 0.0(REAL32)
    --}}}
    --{{{  corals
    SEQ i = 0 FOR corals
      VAL n IS REAL32 ROUND i :
      VAL r IS wave (n, 93) :
      VAL aside IS wave (n, 92) :
      VAL here IS wave (n, 91) :
      VAL kind IS wave (n, 95) :
      SEQ
        coral.x[i] := ((n + 0.5(REAL32)) * 38.0(REAL32)) + ((aside - 0.5(REAL32)) * 18.0(REAL32))
        coral.base[i] := floor[INT TRUNC coral.x[i]] + 4.0(REAL32)
        coral.size[i] := 13.0(REAL32) + (r * 15.0(REAL32))
        coral.fan[i] := r > 0.42(REAL32)
        IF
          (kind > 0.5(REAL32)) AND (lev <> ice)     -- there they look like flowers of ice
            coral.colour[i] := c.coral
          TRUE
            coral.colour[i] := c.coral + 8
        IF
          ((here < 0.35(REAL32)) OR (coral.base[i] < 195.0(REAL32))) OR (((i * 38) + 40) > cliff.x[lev])
            coral.size[i] := 0.0(REAL32)
          lev = machine
            coral.size[i] := 0.0(REAL32)
          TRUE
            SKIP
        SEQ s = 0 FOR SIZE shell.at[0]
          IF
            (lev >= city) AND ((ABS (coral.x[i] - (REAL32 ROUND shell.at[lev][s][0]))) < 40.0(REAL32))
              coral.size[i] := 0.0(REAL32)          -- nothing in front of the bowls
            (lev = time) AND (coral.x[i] > 610.0(REAL32))
              coral.size[i] := 0.0(REAL32)          -- and nothing lives today
            TRUE
              SKIP
    --}}}
:
--}}}
--{{{  PROC paint.cave
PROC paint.cave (VAL INT y, [world.x]BYTE line)
  -- everything is rock but the tunnels. The colours: see LEVEL.INC, light in the cave
  VAL yr IS REAL32 ROUND y :
  VAL dots IS raster[y /\ 3] :
  VAL dots.y IS raster[(y + 2) /\ 3] :
  [SIZE tunnels]INT near :
  INT n.near :
  SEQ
    --{{{  tunnels that are near this line
    n.near := 0
    SEQ t = 0 FOR SIZE tunnels
      INT top, low :
      SEQ
        top := tunnels[t][1]
        low := tunnels[t][3]
        IF
          top > low
            SEQ
              top := tunnels[t][3]
              low := tunnels[t][1]
          TRUE
            SKIP
        IF
          (y > (top - (tunnels[t][4] + 50))) AND (y < (low + (tunnels[t][4] + 50)))
            SEQ
              near[n.near] := t
              n.near := n.near + 1
          TRUE
            SKIP
    --}}}
    SEQ i = 0 FOR world.x
      VAL x IS REAL32 ROUND i :
      REAL32 edge :                          -- so far into the rock
      INT shade :
      SEQ
        --{{{  how far is the next tunnel?
        edge := 50.0(REAL32)
        SEQ k = 0 FOR n.near
          VAL [5]INT tunnel IS tunnels[near[k]] :
          VAL x0 IS REAL32 ROUND tunnel[0] :
          VAL y0 IS REAL32 ROUND tunnel[1] :
          VAL dx IS (REAL32 ROUND tunnel[2]) - x0 :
          VAL dy IS (REAL32 ROUND tunnel[3]) - y0 :
          REAL32 t, ax, ay :
          SEQ
            t := (((x - x0) * dx) + ((yr - y0) * dy)) / ((dx * dx) + (dy * dy))
            IF
              t < 0.0(REAL32)
                t := 0.0(REAL32)
              t > 1.0(REAL32)
                t := 1.0(REAL32)
              TRUE
                SKIP
            ax := x - (x0 + (dx * t))
            ay := yr - (y0 + (dy * t))
            t := SQRT ((ax * ax) + (ay * ay)) - (REAL32 ROUND tunnel[4])
            IF
              t < edge
                edge := t
              TRUE
                SKIP
        --}}}
        --{{{  rock or water, and how bright
        shade := 1
        IF
          edge < (-19.0(REAL32))
            shade := 0
          edge > 45.0(REAL32)
            SKIP
          TRUE
            VAL big IS noise (x * 0.0455(REAL32), yr * 0.0455(REAL32)) :
            VAL long IS noise (x * 0.143(REAL32), (yr * 0.04(REAL32)) + 20.0(REAL32)) :
            SEQ
              edge := (edge + ((big - 0.5(REAL32)) * 22.0(REAL32))) + ((long - 0.5(REAL32)) * 13.0(REAL32))
              IF
                edge < 0.0(REAL32)
                  shade := 0
                TRUE
                  VAL h IS rough (x, yr) :
                  VAL next IS rough (x + 2.0(REAL32), yr + 2.0(REAL32)) :
                  REAL32 light :
                  SEQ
                    light := ((((next - h) * 9.0(REAL32)) + ((h - 0.9(REAL32)) * 1.2(REAL32))) + 3.7(REAL32)) - (edge * 0.085(REAL32))
                    IF
                      edge < 2.5(REAL32)
                        light := light + 1.4(REAL32)
                      TRUE
                        SKIP
                    shade := 1 + step (light + dots[i /\ 3], 5)
        --}}}
        --{{{  which lamp?
        INT lx, ly :
        SEQ
          lx := (i + (INT ROUND ((dots.y[(i + 1) /\ 3] + 0.5(REAL32)) * 80.0(REAL32)))) / lamp.x
          ly := (y + (INT ROUND ((dots[(i + (y >> 2)) /\ 3] + 0.5(REAL32)) * 67.0(REAL32)))) / lamp.y
          line[i] := BYTE (((c.lamps + shade) + (shades * (lx \ lamps.x))) + ((shades * lamps.x) * (ly \ lamps.y)))
        --}}}
:
--}}}
--{{{  PROC paint.machine
PROC paint.machine (VAL INT y, [world.x]BYTE line)
  -- the cores and their links, in front of everything
  VAL dots IS raster[y /\ 3] :
  VAL yr IS REAL32 ROUND y :
  --{{{  INT FUNCTION glow
  INT FUNCTION glow (VAL INT n)
    INT c :
    VALOF
      IF
        n < 26
          c := c.glow + n
        TRUE
          c := c.weed + (n - 26)
      RESULT c
  :
  --}}}
  SEQ
    --{{{  the glow around them
    SEQ n = 0 FOR cores
      VAL cx IS core.x0 + ((n \ cores.x) * core.dx) :
      VAL cy IS core.y0 + ((n / cores.x) * core.dy) :
      IF
        ((y - cy) < 34) AND ((cy - y) < 34)
          SEQ i = cx - 44 FOR 89
            VAL q IS ellipse (REAL32 ROUND (i - cx), REAL32 ROUND (y - cy), 44.0(REAL32), 34.0(REAL32)) :
            IF
              (dots[i /\ 3] + 0.5(REAL32)) < ((1.0(REAL32) - q) * 0.9(REAL32))
                line[i] := BYTE (glow (n))
              TRUE
                SKIP
        TRUE
          SKIP
    --}}}
    --{{{  links
    SEQ k = 0 FOR SIZE links
      VAL a IS links[k][0] :
      VAL b IS links[k][1] :
      VAL ax IS core.x0 + ((a \ cores.x) * core.dx) :
      VAL ay IS core.y0 + ((a / cores.x) * core.dy) :
      VAL bx IS core.x0 + ((b \ cores.x) * core.dx) :
      VAL by IS core.y0 + ((b / cores.x) * core.dy) :
      INT near :
      IF
        ay = by
          VAL d IS y - ay :
          IF
            (d >= (-3)) AND (d <= 3)
              SEQ i = ax FOR bx - ax
                SEQ
                  near := a
                  IF
                    (i + i) > (ax + bx)
                      near := b
                    TRUE
                      SKIP
                  IF
                    d = (-3)
                      line[i] := BYTE ((c.coral + 8) + 5)
                    d = 3
                      line[i] := BYTE ((c.coral + 8) + 1)
                    ((i \ 26) < 3) AND ((d = (-2)) OR (d = 2))
                      line[i] := BYTE ((c.coral + 8) + 4)
                    TRUE
                      line[i] := BYTE (glow (near))
            TRUE
              SKIP
        (y >= ay) AND (y < by)
          SEQ
            near := a
            IF
              (y + y) > (ay + by)
                near := b
              TRUE
                SKIP
            SEQ d = -3 FOR 7
              IF
                d = (-3)
                  line[ax + d] := BYTE ((c.coral + 8) + 5)
                d = 3
                  line[ax + d] := BYTE ((c.coral + 8) + 1)
                ((y \ 26) < 3) AND ((d = (-2)) OR (d = 2))
                  line[ax + d] := BYTE ((c.coral + 8) + 4)
                TRUE
                  line[ax + d] := BYTE (glow (near))
        TRUE
          SKIP
    --}}}
    --{{{  the cores: a case with pins and a window that shines
    SEQ n = 0 FOR cores
      VAL cx IS core.x0 + ((n \ cores.x) * core.dx) :
      VAL cy IS core.y0 + ((n / cores.x) * core.dy) :
      VAL dy IS y - cy :
      INT high :
      SEQ
        high := dy
        IF
          high < 0
            high := -high
          TRUE
            SKIP
        IF
          high <= 15
            SEQ i = cx - 20 FOR 41
              VAL dx IS i - cx :
              VAL old IS noise ((REAL32 ROUND i) * 0.21(REAL32), yr * 0.21(REAL32)) :
              INT wide, base :
              REAL32 light :
              SEQ
                wide := dx
                IF
                  wide < 0
                    wide := -wide
                  TRUE
                    SKIP
                base := c.rock
                IF
                  n = 0
                    base := c.coral + 8      -- the root is gold
                  TRUE
                    SKIP
                light := (3.4(REAL32) + ((old - 0.5(REAL32)) * 3.0(REAL32))) + dots[i /\ 3]
                IF
                  (wide <= 17) AND (high <= 12)
                    IF
                      (wide <= 9) AND (high <= 6)
                        IF
                          ((dy = 0) OR (dy = 1)) AND (((dx + 8) >= 0) AND ((((dx + 8) / 3) < 5) AND (((dx + 8) \ 3) < 2)))
                            IF               -- its number, written with five bits
                              ((n >> (4 - ((dx + 8) / 3))) /\ 1) = 1
                                line[i] := BYTE c.rock
                              TRUE
                                line[i] := BYTE (c.window + n)
                          TRUE
                            line[i] := BYTE (c.window + n)
                      (wide <= 11) AND (high <= 8)
                        line[i] := BYTE base
                      (dy = (-12)) OR (dx = (-17))
                        line[i] := BYTE (base + 7)
                      (dy = 12) OR (dx = 17)
                        line[i] := BYTE (base + 1)
                      TRUE
                        line[i] := BYTE (base + step (light, 7))
                  ((wide > 17) AND ((high <= 10) AND (((dy + 40) /\ 3) = 1))) OR
                    ((high > 12) AND ((wide <= 14) AND (((dx + 40) /\ 3) = 1)))
                    line[i] := BYTE ((c.coral + 8) + 5)
                  TRUE
                    SKIP
          TRUE
            SKIP
    --}}}
:
--}}}
--{{{  PROC paint.line
PROC paint.line (VAL INT y, [world.x]BYTE line)
  VAL yr IS REAL32 ROUND y :
  VAL below IS yr - (REAL32 ROUND surface[lev]) :
  VAL dots IS raster[y /\ 3] :
  REAL32 depth :
  --{{{  BOOL FUNCTION streak
  BOOL FUNCTION streak (VAL INT i, VAL REAL32 x)
    -- a bright line of a current?
    BOOL result :
    VALOF
      SEQ
        result := FALSE
        SEQ z = 0 FOR zones
          IF
            ((i >= current[lev][z][0]) AND (i < current[lev][z][2])) AND
              ((y >= current[lev][z][1]) AND (y < current[lev][z][3]))
              VAL n IS noise (x * 0.0167(REAL32), yr * 0.43(REAL32)) :
              REAL32 rare :                            -- it begins and ends softly
              SEQ
                rare := 0.56(REAL32)
                IF
                  (i - current[lev][z][0]) < 64
                    rare := rare + ((REAL32 ROUND (64 - (i - current[lev][z][0]))) * 0.005(REAL32))
                  (current[lev][z][2] - i) < 64
                    rare := rare + ((REAL32 ROUND (64 - (current[lev][z][2] - i))) * 0.005(REAL32))
                  TRUE
                    SKIP
                result := result OR (n > rare)
            TRUE
              SKIP
      RESULT result
  :
  --}}}

  --{{{  INT FUNCTION phase
  INT FUNCTION phase (VAL REAL32 x)
    -- the rays of light come from the upper left
    INT n :
    VALOF
      VAL s IS (x - (below * 0.45(REAL32))) + 400.0(REAL32) :
      VAL w IS wave (s * 0.0244(REAL32), 30) :
      n := (INT TRUNC (8.0(REAL32) * ((s * 0.0156(REAL32)) + (1.6(REAL32) * w)))) /\ 7
      RESULT n
  :
  --}}}
  --{{{  PROC look
  PROC look (VAL INT i, BOOL solid, rock, cave, REAL32 down)
    -- what is here? down: so far below its upper edge
    VAL x IS REAL32 ROUND i :
    SEQ
      down := yr - floor[i]
      solid := down > 0.0(REAL32)
      rock := FALSE
      cave := FALSE
      IF
        solid
          SKIP
        lev = machine
          rock := solid
        lev = time
          SEQ n = 0 FOR SIZE barriers
            VAL mx IS REAL32 ROUND barriers[n][0] :
            IF
              ((ABS (x - mx)) < 60.0(REAL32)) AND ((y > (barriers[n][1] - 20)) AND (y < (barriers[n][2] + 20)))
                VAL edge IS noise (x * 0.055(REAL32), (yr * 0.055(REAL32)) + 13.0(REAL32)) :
                VAL fine IS noise (x * 0.16(REAL32), yr * 0.16(REAL32)) :
                VAL rag IS ((edge - 0.5(REAL32)) * 20.0(REAL32)) + ((fine - 0.5(REAL32)) * 8.0(REAL32)) :
                IF
                  ((yr + rag) > (REAL32 ROUND barriers[n][1])) AND (((yr + rag) < (REAL32 ROUND barriers[n][2])) AND
                    (((ABS (x - mx)) + (rag * 0.7(REAL32))) < ((REAL32 ROUND barriers[n][3]) + ((yr - 100.0(REAL32)) * 0.03(REAL32)))))
                    rock := TRUE
                  TRUE
                    SKIP
              TRUE
                SKIP
        lev = city
          SEQ
            SEQ n = 0 FOR SIZE walls
              IF
                ((i >= walls[n][0]) AND (i < walls[n][2])) AND ((y >= walls[n][1]) AND (y < walls[n][3]))
                  rock := TRUE
                TRUE
                  SKIP
            SEQ n = 0 FOR SIZE gables
              IF
                ((y >= gables[n][1]) AND (y < gables[n][2])) AND
                  ((ABS (x - (REAL32 ROUND gables[n][0]))) < ((REAL32 ROUND (y - gables[n][1])) * 3.1(REAL32)))
                  rock := TRUE
                TRUE
                  SKIP
        lev = ice
          IF
            (yr < ice.top[i]) OR (yr > (ice.low[i] + 9.0(REAL32)))
              SKIP
            TRUE
              VAL rag IS noise (x * 0.071(REAL32), yr * 0.071(REAL32)) :
              IF
                yr < (ice.low[i] + ((rag - 0.5(REAL32)) * 17.0(REAL32)))
                  SEQ
                    solid := TRUE
                    down := yr - ice.top[i]
                TRUE
                  SKIP
        lev = sea
          IF
            (i > 850) AND ((i < 1180) AND (yr < 300.0(REAL32)))
              --{{{  the island, below it a tunnel
              VAL dx IS x - (REAL32 ROUND pillar.x[lev]) :
              VAL edge IS noise (x * 0.0385(REAL32), (yr * 0.0385(REAL32)) + 9.0(REAL32)) :
              VAL fine IS noise (x * 0.111(REAL32), yr * 0.111(REAL32)) :
              VAL rag IS ((edge - 0.5(REAL32)) * 34.0(REAL32)) + ((fine - 0.5(REAL32)) * 12.0(REAL32)) :
              VAL peak IS wave (x * 0.0526(REAL32), 17) :
              VAL top IS (18.0(REAL32) + ((dx * dx) * 0.0105(REAL32))) + (peak * 34.0(REAL32)) :
              VAL half IS 132.0(REAL32) - ((ABS (yr - 190.0(REAL32))) * 0.16(REAL32)) :
              rock := ((yr > top) AND ((yr + (rag * 0.6(REAL32))) < 266.0(REAL32))) AND (((ABS (dx)) + rag) < half)
              --}}}
            TRUE
              SKIP
        (i > (pillar.x[lev] - 110)) AND (i < (pillar.x[lev] + 110))
          --{{{  the pillar
          VAL dx IS x - (REAL32 ROUND pillar.x[lev]) :
          VAL edge IS noise (x * 0.0714(REAL32), (yr * 0.0714(REAL32)) + 40.0(REAL32)) :
          VAL half IS (14.0(REAL32) + ((yr - 108.0(REAL32)) * 0.24(REAL32))) + ((edge - 0.5(REAL32)) * 20.0(REAL32)) :
          VAL peak IS wave (x * 0.143(REAL32), 17) :
          VAL hole IS ellipse (dx - 2.0(REAL32), yr - 312.0(REAL32), 95.0(REAL32), 38.0(REAL32)) :
          VAL rag IS noise (x * 0.0385(REAL32), yr * 0.0385(REAL32)) :
          IF
            (ABS (dx)) > half
              SKIP
            yr < (102.0(REAL32) + (peak * 14.0(REAL32)))
              SKIP
            (hole + ((rag - 0.5(REAL32)) * 0.5(REAL32))) < 1.0(REAL32)
              SKIP
            TRUE
              rock := TRUE
          --}}}
        (i > 740) AND ((i < 1020) AND (y > 200))
          --{{{  the arch
          VAL rough IS noise (x * 0.0385(REAL32), yr * 0.0385(REAL32)) :
          VAL rag IS (rough - 0.5(REAL32)) * 0.5(REAL32) :
          VAL outside IS ellipse (x - 880.0(REAL32), yr - 330.0(REAL32), 120.0(REAL32), 104.0(REAL32)) :
          VAL inside IS ellipse (x - 876.0(REAL32), yr - 344.0(REAL32), 150.0(REAL32), 50.0(REAL32)) :
          IF
            ((outside + (rag * 0.8(REAL32))) < 1.0(REAL32)) AND ((inside + rag) > 1.0(REAL32))
              rock := TRUE
            TRUE
              SKIP
          --}}}
        (i > 400) AND ((i < 490) AND (y > 226))
          VAL edge IS noise (x * 0.0667(REAL32), yr * 0.0667(REAL32)) :
          rock := (ABS (x - 440.0(REAL32))) < ((((yr - 222.0(REAL32)) * 0.34(REAL32)) + 8.0(REAL32)) + ((edge - 0.5(REAL32)) * 22.0(REAL32)))
        TRUE
          SKIP
      IF
        ((lev = bay) AND (i > 1030)) AND ((y > 220) AND (y < 350))
          VAL edge IS ellipse (x - 1165.0(REAL32), yr - 285.0(REAL32), 120.0(REAL32), 44.0(REAL32)) :
          VAL rag IS noise (x * 0.0385(REAL32), yr * 0.0385(REAL32)) :
          IF
            (edge + ((rag - 0.5(REAL32)) * 0.35(REAL32))) < 1.0(REAL32)
              cave := solid
            TRUE
              SKIP
        TRUE
          SKIP
      IF
        cave
          solid := FALSE
        lev = machine
          rock := solid
        rock
          solid := TRUE
        solid AND (lev = city)
          rock := down > 5.0(REAL32)
        solid
          IF
            i > cliff.x[lev]
              rock := down > 3.0(REAL32)
            TRUE
              VAL thick IS wave (x * 0.0909(REAL32), 21) :
              rock := down > (10.0(REAL32) + (thick * 16.0(REAL32)))
        TRUE
          SKIP
  :
  --}}}

  SEQ
    IF
      y < surface[lev]
        --{{{  sky, clouds and hills
        VAL high IS yr / (REAL32 ROUND surface[lev]) :
        SEQ i = 0 FOR world.x
          VAL x IS REAL32 ROUND i :
          VAL dot IS dots[i /\ 3] :
          IF
            lev = machine
              VAL star IS noise ((x * 0.83(REAL32)) + 11.0(REAL32), (yr * 0.83(REAL32)) + 5.0(REAL32)) :
              IF
                star > 0.965(REAL32)
                  line[i] := BYTE (c.foam + 1)
                TRUE
                  line[i] := 0(BYTE)
            yr > hill[i]
              line[i] := BYTE (c.hills + step (((yr - hill[i]) * 0.125(REAL32)) + dot, 1))
            TRUE
              REAL32 cloud, big, middle, small :
              SEQ
                big := noise (x * 0.0156(REAL32), yr * 0.05(REAL32))
                middle := noise (x * 0.04(REAL32), (yr * 0.111(REAL32)) + 7.0(REAL32))
                small := noise (x * 0.111(REAL32), (yr * 0.25(REAL32)) + 3.0(REAL32))
                cloud := ((big * 0.6(REAL32)) + (middle * 0.3(REAL32))) + (small * 0.14(REAL32))
                cloud := (cloud - 0.55(REAL32)) * 3.4(REAL32)
                IF
                  cloud > 1.0(REAL32)
                    cloud := 1.0(REAL32)
                  TRUE
                    SKIP
                cloud := cloud * (1.25(REAL32) - high)
                IF
                  lev = ice
                    --{{{  no clouds, but northern lights: two curtains, and stars
                    VAL w1 IS wave (x * 0.0105(REAL32), 41) :
                    VAL w2 IS wave (x * 0.0171(REAL32), 42) :
                    VAL s1 IS noise ((x * 0.125(REAL32)) + (yr * 0.02(REAL32)), 3.5(REAL32)) :
                    VAL s2 IS noise (x * 0.055(REAL32), (yr * 0.02(REAL32)) + 8.0(REAL32)) :
                    VAL star IS noise ((x * 0.83(REAL32)) + 11.0(REAL32), (yr * 0.83(REAL32)) + 5.0(REAL32)) :
                    VAL t1 IS ((58.0(REAL32) + (w1 * 48.0(REAL32))) - yr) :
                    VAL t2 IS ((22.0(REAL32) + (w2 * 50.0(REAL32))) - yr) :
                    REAL32 e1, e2 :
                    SEQ
                      --{{{  sharp below, soft above
                      e1 := 1.0(REAL32) - (t1 / 62.0(REAL32))
                      IF
                        t1 < 0.0(REAL32)
                          e1 := 1.0(REAL32) + (t1 / 7.0(REAL32))
                        TRUE
                          SKIP
                      e2 := 0.7(REAL32) - (t2 / 60.0(REAL32))
                      IF
                        t2 < 0.0(REAL32)
                          e2 := 0.7(REAL32) + (t2 / 9.0(REAL32))
                        TRUE
                          SKIP
                      IF
                        e1 < 0.0(REAL32)
                          e1 := 0.0(REAL32)
                        TRUE
                          SKIP
                      IF
                        e2 < 0.0(REAL32)
                          e2 := 0.0(REAL32)
                        TRUE
                          SKIP
                      --}}}
                      cloud := ((e1 * e1) * (0.25(REAL32) + (s1 * 0.95(REAL32)))) + ((e2 * s2) * 0.6(REAL32))
                      IF
                        (star > 0.975(REAL32)) AND (cloud < 0.3(REAL32))
                          cloud := 0.95(REAL32)
                        cloud > 1.0(REAL32)
                          cloud := 1.0(REAL32)
                        TRUE
                          SKIP
                    --}}}
                  TRUE
                    SKIP
                IF
                  (cloud + (dot * 0.1(REAL32))) > 0.06(REAL32)
                    line[i] := BYTE (c.cloud + step ((cloud * 8.0(REAL32)) + dot, 7))
                  TRUE
                    line[i] := BYTE (c.sky + step ((high * 15.9(REAL32)) + dot, 15))
        --}}}
      TRUE
        --{{{  water
        SEQ
          depth := (SQRT (below / (REAL32 ROUND (world.y - surface[lev]))) * 10.2(REAL32)) + 0.3(REAL32)
          SEQ i = 0 FOR world.x
            REAL32 d :
            SEQ
              d := depth + (dots[i /\ 3] * 0.95(REAL32))
              IF
                yr > reef[i]
                  d := d + 1.6(REAL32)
                TRUE
                  SKIP
              IF
                streak (i, REAL32 ROUND i)
                  INT n :
                  SEQ
                    n := ((i >> 3) + (y * 5)) /\ 7
                    IF
                      y < 230                          -- the upper one goes to the right
                        n := 7 - n
                      TRUE
                        SKIP
                    line[i] := BYTE ((c.water + (step (d - 3.2(REAL32), 11) * 8)) + n)
                TRUE
                  line[i] := BYTE ((c.water + (step (d, 11) * 8)) + phase (REAL32 ROUND i))
        --}}}
    --{{{  weeds
    SEQ n = 0 FOR weeds
      IF
        weed.high[n] > 0.0(REAL32)
          VAL t IS (weed.base[n] - yr) / weed.high[n] :
          IF
            (t > (-0.1(REAL32))) AND (t < 1.0(REAL32))
              VAL s IS sine ((yr * 0.111(REAL32)) + weed.bend[n]) :
              VAL at IS weed.x[n] + ((s * 3.0(REAL32)) * t) :
              VAL half IS 1.9(REAL32) - (1.2(REAL32) * t) :
              SEQ k = 0 FOR 5
                VAL i IS ((INT ROUND at) - 2) + k :
                VAL dx IS (REAL32 ROUND i) - at :
                IF
                  (ABS (dx)) < half
                    REAL32 bright :
                    SEQ
                      bright := (2.0(REAL32) + (t * 4.0(REAL32))) + dots[i /\ 3]
                      IF
                        dx < 0.0(REAL32)
                          bright := bright + 1.5(REAL32)
                        TRUE
                          SKIP
                      line[i] := BYTE (c.weed + step (bright, 7))
                  TRUE
                    SKIP
            TRUE
              SKIP
        TRUE
          SKIP
    --}}}
    --{{{  rings of time
    IF
      lev = time
        SEQ n = 0 FOR 2 * (SIZE rings)
          VAL at IS rings[n / 2][0] + ((n /\ 1) * half) :
          VAL dy IS y - rings[n / 2][1] :
          IF
            (dy <= (ring.y + 6)) AND (dy >= (-(ring.y + 6)))
              SEQ i = at - 20 FOR 41
                VAL dx IS i - at :
                VAL q IS ellipse (REAL32 ROUND dx, REAL32 ROUND dy, REAL32 ROUND ring.x, REAL32 ROUND ring.y) :
                IF
                  (q > 0.86(REAL32)) AND (q < 1.16(REAL32))
                    line[i] := BYTE (c.glitter + (((dy + 64) + (((dx + 32) * 2) * (INT (dy > 0)))) /\ 7))
                  (q < 0.86(REAL32)) AND ((((i * 3) + (y * 5)) /\ 7) = 0)
                    line[i] := BYTE (c.glitter + (((dy + 64) >> 2) /\ 7))
                  TRUE
                    SKIP
            TRUE
              SKIP
      TRUE
        SKIP
    --}}}
    --{{{  columns of the city, the dolphin swims in front of them
    IF
      lev = city
        SEQ n = 0 FOR SIZE columns
          VAL at IS columns[n][0] :
          VAL top IS columns[n][1] :
          IF
            y < (top - 4)
              SKIP
            TRUE
              SEQ i = at - 13 FOR 26
                VAL d IS i - at :
                VAL x IS REAL32 ROUND i :
                VAL t IS (REAL32 ROUND d) / 9.0(REAL32) :
                VAL rag IS wave ((x * 0.21(REAL32)) + (REAL32 ROUND n), 56) :
                VAL old IS noise (x * 0.16(REAL32), yr * 0.11(REAL32)) :
                INT half :
                REAL32 light :
                SEQ
                  half := 8
                  light := (5.6(REAL32) - (4.2(REAL32) * (ABS (t + 0.35(REAL32))))) + ((old - 0.5(REAL32)) * 2.4(REAL32))
                  IF
                    ((d + 40) /\ 3) = 0
                      light := light - 1.5(REAL32)            -- flutes
                    TRUE
                      SKIP
                  IF
                    ((y - top) \ 34) = 33
                      light := light - 1.8(REAL32)
                    TRUE
                      SKIP
                  IF
                    columns[n][2] = 0
                      IF
                        yr < ((REAL32 ROUND (top - 3)) + (rag * 16.0(REAL32)))
                          half := -1
                        TRUE
                          SKIP
                    y < top
                      half := -1
                    y < (top + 4)
                      SEQ
                        half := 12
                        light := 5.2(REAL32) - (2.0(REAL32) * (ABS (t)))
                    y < (top + 9)
                      SEQ
                        half := 10
                        light := 4.0(REAL32) - (2.2(REAL32) * (ABS (t)))
                    TRUE
                      SKIP
                  IF
                    yr > (floor[at] - 6.0(REAL32))
                      SEQ
                        half := 11
                        light := 4.6(REAL32) - (2.0(REAL32) * (ABS (t)))
                    TRUE
                      SKIP
                  IF
                    (d >= (-half)) AND (d <= half)
                      line[i] := BYTE (c.weed + step (light + dots[i /\ 3], 7))
                    TRUE
                      SKIP
      TRUE
        SKIP
    --}}}
    --{{{  corals
    SEQ n = 0 FOR corals
      VAL size IS coral.size[n] :
      VAL up IS coral.base[n] - yr :
      IF
        (size > 0.0(REAL32)) AND ((up > (-2.0(REAL32))) AND (up < size))
          VAL left IS INT TRUNC (coral.x[n] - size) :
          SEQ i = left FOR INT TRUNC (size + size)
            VAL x IS REAL32 ROUND i :
            VAL dx IS x - coral.x[n] :
            VAL q IS SQRT ((dx * dx) + (up * up)) / size :
            IF
              coral.fan[n]
                VAL slope IS (dx / (((ABS (dx)) + (ABS (up))) + 0.01(REAL32))) * 1.57(REAL32) :
                VAL round IS sine (slope * 4.0(REAL32)) :
                VAL rag IS noise (x * 0.2(REAL32), yr * 0.2(REAL32)) :
                VAL arms IS sine ((slope * (9.0(REAL32) + (q * 7.0(REAL32)))) + (rag * 2.2(REAL32))) :
                IF
                  (up > 0.0(REAL32)) AND ((q < (1.0(REAL32) - (0.25(REAL32) * (ABS (round))))) AND (arms > (-0.35(REAL32))))
                    line[i] := BYTE (coral.colour[n] + step ((2.2(REAL32) + (q * 4.5(REAL32))) + dots[i /\ 3], 7))
                  TRUE
                    SKIP
              q < 0.8(REAL32)
                VAL s1 IS sine (yr * 1.1(REAL32)) :
                VAL s2 IS sine ((x * 1.3(REAL32)) + (2.0(REAL32) * s1)) :
                VAL shade IS ((q * 0.6(REAL32)) + ((dx / size) * 0.35(REAL32))) + 0.1(REAL32) :
                line[i] := BYTE (coral.colour[n] + step (((6.6(REAL32) - (7.0(REAL32) * (ABS (shade)))) +
                           (1.5(REAL32) * s2)) + dots[i /\ 3], 7))
              TRUE
                SKIP
        TRUE
          SKIP
    --}}}
    --{{{  rocks and sand
    INT tint :
    BOOL solid, rock, cave :
    REAL32 down :
    SEQ i = 0 FOR world.x
      VAL x IS REAL32 ROUND i :
      VAL dot IS dots[i /\ 3] :
      SEQ
        look (i, solid, rock, cave, down)
        IF
          solid
            SEQ
              IF
                y < surface[lev]
                  tint := 0
                TRUE
                  VAL n IS noise (x * 0.05(REAL32), yr * 0.05(REAL32)) :
                  tint := 8 * step (((below * 0.0133(REAL32)) + (dot * 0.7(REAL32))) + (n * 0.9(REAL32)), 3)
              IF
                rock AND (lev = city)
                  --{{{  blocks of marble
                  VAL row IS y / 13 :
                  VAL i1 IS i + ((row /\ 1) * 15) :
                  VAL h IS rough (x, yr) :
                  VAL next IS rough (x + 2.0(REAL32), yr + 2.0(REAL32)) :
                  VAL each IS wave (REAL32 ROUND ((i1 / 30) + (row * 37)), 55) :
                  REAL32 light :
                  SEQ
                    light := (3.3(REAL32) + (each * 1.7(REAL32))) + (((next - h) * 6.0(REAL32)) + ((h - 0.9(REAL32)) * 1.5(REAL32)))
                    IF
                      ((y \ 13) = 0) OR ((i1 \ 30) = 0)
                        light := light - 2.6(REAL32)
                      ((y \ 13) = 1) OR ((i1 \ 30) = 1)
                        light := light + 1.3(REAL32)
                      TRUE
                        SKIP
                    line[i] := BYTE ((c.rock + tint) + step (light + dot, 7))
                  --}}}
                rock
                  VAL h IS rough (x, yr) :
                  VAL next IS rough (x + 2.0(REAL32), yr + 2.0(REAL32)) :
                  VAL light IS (((next - h) * 1.5(REAL32)) + ((h - 0.9(REAL32)) * 0.15(REAL32))) + 0.45(REAL32) :
                  line[i] := BYTE ((c.rock + tint) + step ((light * 8.0(REAL32)) + (dot * 0.8(REAL32)), 7))
                TRUE
                  VAL thick IS wave (x * 0.167(REAL32), 60) :
                  IF
                    ((lev <> ice) AND (y > (surface[lev] + 8))) AND (down < (3.0(REAL32) + (thick * 3.0(REAL32))))
                      --{{{  light that comes through the waves
                      INT number :
                      VAL n IS noise (x * 0.077(REAL32), yr * 0.2(REAL32)) :
                      SEQ
                        number := (INT TRUNC ((x * 0.2(REAL32)) + (5.0(REAL32) * n))) /\ 7
                        IF
                          y > 290
                            number := number + 8
                          TRUE
                            SKIP
                        line[i] := BYTE (c.caustic + number)
                      --}}}
                    TRUE
                      VAL small IS noise (x * 0.2(REAL32), yr * 0.4(REAL32)) :
                      VAL big IS noise (x * 0.0588(REAL32), yr * 0.25(REAL32)) :
                      VAL light IS ((6.3(REAL32) - (down * 0.28(REAL32))) +
                                   ((small - 0.5(REAL32)) * 2.6(REAL32))) +
                                   ((big - 0.5(REAL32)) * 2.0(REAL32)) :
                      line[i] := BYTE ((c.sand + tint) + step (light + dot, 7))
          cave
            line[i] := BYTE ((c.water + (step (10.5(REAL32) + dot, 11) * 8)) + phase (x))
          (y >= (surface[lev] - 1)) AND (y < (surface[lev] + 2))
            VAL w IS wave (x * 0.0526(REAL32), 70) :
            VAL n IS (INT TRUNC ((x * 0.25(REAL32)) + (4.0(REAL32) * w))) + ((y - (surface[lev] - 1)) * 3) :
            line[i] := BYTE (c.glitter + (n /\ 7))
          TRUE
            SKIP
    --}}}
    IF
      lev = machine
        paint.machine (y, line)
      TRUE
        SKIP
:
--}}}
