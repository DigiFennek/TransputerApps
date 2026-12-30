-- DATABASE.INC - the scenery as polygons
-- needs GRAPHICS.INC, MATHS.INC and WORLD.INC. PLANE.INC contains the plane
--
-- Every worker creates the whole scenery but keeps only its own polygons.
-- This way the work is shared equally, wherever the plane flies.

--{{{  stored polygon, all REAL32 except the first three
VAL t.size   IS 0 :
VAL t.shade  IS 1 :                  -- ramp and level in the colour table
VAL t.layer  IS 2 :
VAL t.range  IS 3 :                  -- invisible beyond this distance
VAL t.abcd   IS 4 :                  -- plane, > 0 in front
VAL t.centre IS 8 :
VAL t.radius IS 11 :
VAL t.points IS 12 :
VAL t.max    IS t.points + (5 * 3) :
VAL maxPolys IS 410 :                -- per worker, enough for everything if there are three
--}}}

--{{{  parts of the list: all polygons before parts[...]
VAL p.scenery IS 0 :
VAL p.plane   IS 1 :
VAL p.props   IS 2 :                 -- three positions of the propellers
VAL p.shadow  IS 5 :
VAL n.parts   IS 6 :
--}}}

--{{{  PROC shine
PROC shine (VAL [4]REAL32 abcd, VAL REAL32 x, y, z, VAL INT brighter, INT level)
  -- light from the evening sun
  REAL32 light :
  SEQ
    light := ((abcd[0] * x) + (abcd[1] * y)) + (abcd[2] * z)
    IF
      light < 0.0(REAL32)
        light := light * 0.3(REAL32)
      TRUE
        SKIP
    level := (INT ROUND (7.0(REAL32) + (light * 23.0(REAL32)))) + brighter
    IF
      level < 0
        level := 0
      level > (levels - 1)
        level := levels - 1
      TRUE
        SKIP
:
--}}}

--{{{  PROC create.scenery
PROC create.scenery (VAL INT id, workers, [maxPolys][t.max]INT tree, [n.parts]INT parts)

  [noise.size * noise.size]BYTE noise :
  [grid.size][grid.size]INT height :
  INT number, seed, count :

  --{{{  PROC AddPoly
  PROC AddPoly (VAL []INT poly, VAL INT surface, layer, range, brighter)
    -- poly: x, y, z of 3 to 5 points in 1/10 metres, clockwise from the front
    SEQ
      IF
        ((number \ workers) = id) AND (count < maxPolys)
          SEQ
            []INT t IS tree[count] :
            VAL size IS (SIZE poly) / 3 :
            [4]REAL32 abcd RETYPES [t FROM t.abcd FOR 4] :
            [3]REAL32 centre RETYPES [t FROM t.centre FOR 3] :
            REAL32 radius RETYPES t[t.radius] :
            REAL32 far RETYPES t[t.range] :
            [5][3]REAL32 p RETYPES [t FROM t.points FOR 15] :
            SEQ
              t[t.size] := size
              t[t.layer] := layer
              far := REAL32 ROUND range
              SEQ i = 0 FOR size
                SEQ k = 0 FOR 3
                  p[i][k] := (REAL32 ROUND poly[(i * 3) + k]) / 10.0(REAL32)
              --{{{  plane through the first three points
              REAL32 n :
              SEQ
                abcd[0] := ((p[0][Y] * (p[1][Z] - p[2][Z])) + (p[1][Y] * (p[2][Z] - p[0][Z]))) +
                           (p[2][Y] * (p[0][Z] - p[1][Z]))
                abcd[1] := ((p[0][Z] * (p[1][X] - p[2][X])) + (p[1][Z] * (p[2][X] - p[0][X]))) +
                           (p[2][Z] * (p[0][X] - p[1][X]))
                abcd[2] := ((p[0][X] * (p[1][Y] - p[2][Y])) + (p[1][X] * (p[2][Y] - p[0][Y]))) +
                           (p[2][X] * (p[0][Y] - p[1][Y]))
                n := root (((abcd[0] * abcd[0]) + (abcd[1] * abcd[1])) + (abcd[2] * abcd[2]))
                SEQ k = 0 FOR 3
                  abcd[k] := abcd[k] / n
                abcd[3] := -(((abcd[0] * p[0][X]) + (abcd[1] * p[0][Y])) + (abcd[2] * p[0][Z]))
              --}}}
              --{{{  centre and radius
              SEQ
                SEQ k = 0 FOR 3
                  SEQ
                    centre[k] := 0.0(REAL32)
                    SEQ i = 0 FOR size
                      centre[k] := centre[k] + p[i][k]
                    centre[k] := centre[k] / (REAL32 ROUND size)
                radius := 0.0(REAL32)
                SEQ i = 0 FOR size
                  VAL x IS p[i][X] - centre[X] :
                  VAL y IS p[i][Y] - centre[Y] :
                  VAL z IS p[i][Z] - centre[Z] :
                  VAL r IS ((x * x) + (y * y)) + (z * z) :
                  IF
                    r > radius
                      radius := r
                    TRUE
                      SKIP
                radius := root (radius)
              --}}}
              --{{{  light from the evening sun
              INT level :
              SEQ
                shine (abcd, light.x, light.y, light.z, brighter, level)
                t[t.shade] := (surface * ramp.size) + (level * 4)
              --}}}
            count := count + 1
        TRUE
          SKIP
      number := number + 1
  :
  --}}}
  --{{{  PROC random
  PROC random (VAL INT range, INT value)
    SEQ
      seed := (seed TIMES 1103515245) PLUS 12345
      value := ((seed >> 16) /\ #7FFF) \ range
  :
  --}}}

  --{{{  PROC mountains
  PROC mountains ()
    --{{{  PROC triangle
    PROC triangle (VAL INT x1, y1, z1, x2, y2, z2, x3, y3, z3)
      VAL top IS (y1 + y2) + y3 :
      INT surface, shift :
      SEQ
        shift := ((x1 + z2) + (y3 * 5)) /\ 3
        IF
          top = 0
            SKIP
          TRUE
            SEQ
              IF
                top < 900
                  surface := grass
                top < 2300
                  surface := rock
                TRUE
                  surface := snow
              AddPoly ([x1 * 10, y1 * 10, z1 * 10, x2 * 10, y2 * 10, z2 * 10, x3 * 10, y3 * 10, z3 * 10],
                       surface, 3, 30000, shift - 1)
    :
    --}}}
    SEQ j = 0 FOR grid.size - 1
      SEQ i = 0 FOR grid.size - 1
        VAL x0 IS (i - (grid.size / 2)) * grid.step :
        VAL z0 IS (j - (grid.size / 2)) * grid.step :
        VAL x1 IS x0 + grid.step :
        VAL z1 IS z0 + grid.step :
        SEQ
          triangle (x0, height[j][i], z0, x0, height[j + 1][i], z1, x1, height[j + 1][i + 1], z1)
          triangle (x0, height[j][i], z0, x1, height[j + 1][i + 1], z1, x1, height[j][i + 1], z0)
  :
  --}}}
  --{{{  PROC ground
  PROC ground (VAL INT x0, z0, x1, z1, surface, layer, range, brighter)
    -- rectangle on the ground
    AddPoly ([x0 * 10, 0, z0 * 10, x0 * 10, 0, z1 * 10, x1 * 10, 0, z1 * 10, x1 * 10, 0, z0 * 10],
             surface, layer, range, brighter)
  :
  --}}}
  --{{{  PROC house
  PROC house (VAL INT x, z, wide, long, high, top, walls, range)
    -- all sizes in 1/10 metres, the ridge of the roof runs from south to north
    VAL x0 IS x - wide :
    VAL x1 IS x + wide :
    VAL z0 IS z - long :
    VAL z1 IS z + long :
    VAL e  IS wide / 4 :             -- the roof is a bit wider
    VAL h  IS high - (((top - high) * e) / wide) :
    SEQ
      AddPoly ([x0, 0, z0,  x0, high, z0,  x, top, z0,  x1, high, z0,  x1, 0, z0], walls, 3, range, 0)
      AddPoly ([x1, 0, z1,  x1, high, z1,  x, top, z1,  x0, high, z1,  x0, 0, z1], walls, 3, range, 0)
      AddPoly ([x0, 0, z1,  x0, high, z1,  x0, high, z0,  x0, 0, z0], walls, 3, range, 0)
      AddPoly ([x1, 0, z0,  x1, high, z0,  x1, high, z1,  x1, 0, z1], walls, 3, range, 0)
      AddPoly ([x0 - e, h, z1 + e,  x, top, z1 + e,  x, top, z0 - e,  x0 - e, h, z0 - e], roof, 3, range, 0)
      AddPoly ([x1 + e, h, z0 - e,  x, top, z0 - e,  x, top, z1 + e,  x1 + e, h, z1 + e], roof, 3, range, 0)
  :
  --}}}
  --{{{  PROC box
  PROC box (VAL INT x, z, wide, low, high, surface, top.surface, range)
    VAL x0 IS x - wide :
    VAL x1 IS x + wide :
    VAL z0 IS z - wide :
    VAL z1 IS z + wide :
    SEQ
      AddPoly ([x0, low, z0,  x0, high, z0,  x1, high, z0,  x1, low, z0], surface, 3, range, 0)
      AddPoly ([x1, low, z1,  x1, high, z1,  x0, high, z1,  x0, low, z1], surface, 3, range, 0)
      AddPoly ([x0, low, z1,  x0, high, z1,  x0, high, z0,  x0, low, z0], surface, 3, range, 0)
      AddPoly ([x1, low, z0,  x1, high, z0,  x1, high, z1,  x1, low, z1], surface, 3, range, 0)
      AddPoly ([x0, high, z0,  x0, high, z1,  x1, high, z1,  x1, high, z0], top.surface, 3, range, 0)
  :
  --}}}
  --{{{  PROC tree.at
  PROC tree.at (VAL INT x, z, size)
    -- a fir with three sides
    VAL a IS size / 3 :
    VAL b IS size / 5 :
    SEQ
      AddPoly ([x - a, 0, z - b,  x, size, z,  x + a, 0, z - b], grass, 3, 1800, -8)
      AddPoly ([x + a, 0, z - b,  x, size, z,  x, 0, z + a], grass, 3, 1800, -5)
      AddPoly ([x, 0, z + a,  x, size, z,  x - a, 0, z - b], grass, 3, 1800, -9)
  :
  --}}}
  --{{{  PROC airfield
  PROC airfield ()
    SEQ
      --{{{  runway
      ground (-runway.wide, -runway.long, runway.wide, runway.long, asphalt, 1, 30000, 1)
      ground (runway.wide, -80, 95, -50, asphalt, 1, 30000, 1)         -- taxiway
      ground (70, -260, 150, 60, asphalt, 0, 30000, -3)                -- apron
      SEQ i = 0 FOR 13
        ground (-1, (i * 100) - 615, 1, (i * 100) - 575, marble, 2, 1500, 12)
      SEQ i = 0 FOR 3
        SEQ
          ground ((i * 6) + 4, -738, (i * 6) + 7, -708, marble, 2, 1500, 12)
          ground (-((i * 6) + 7), -738, -((i * 6) + 4), -708, marble, 2, 1500, 12)
          ground ((i * 6) + 4, 708, (i * 6) + 7, 738, marble, 2, 1500, 12)
          ground (-((i * 6) + 7), 708, -((i * 6) + 4), 738, marble, 2, 1500, 12)
      ground (-runway.wide, -runway.long, 1 - runway.wide, runway.long, marble, 2, 1200, 12)
      ground (runway.wide - 1, -runway.long, runway.wide, runway.long, marble, 2, 1200, 12)
      --}}}
      --{{{  tower and hangars
      box (1700, 200, 40, 0, 240, marble, roof, 5000)
      box (1700, 200, 65, 240, 300, water, roof, 5000)
      house (1900, -400, 160, 200, 100, 160, wood, 5000)
      house (1900, -1100, 160, 200, 100, 160, wood, 5000)
      house (1900, -1800, 160, 200, 100, 160, wood, 5000)
      --}}}
  :
  --}}}
  --{{{  PROC lake
  PROC lake ()
    -- two halves, five corners at most
    SEQ
      AddPoly ([-9000, 0, 4000,  -9800, 0, 9000,  -8200, 0, 14500,  -5200, 0, 17000,  -3000, 0, 14000],
               water, 0, 30000, 2)
      AddPoly ([-9000, 0, 4000,  -3000, 0, 14000,  -2600, 0, 8800,  -4200, 0, 4600,  -6400, 0, 3000],
               water, 0, 30000, 2)
  :
  --}}}
  --{{{  PROC temple
  PROC temple ()
    -- the TEMPEL of 1993, with the original coordinates
    --{{{  PROC part
    PROC part (VAL []INT poly, VAL INT surface, range, brighter)
      [15]INT p :
      SEQ
        SEQ i = 0 FOR (SIZE poly) / 3
          SEQ
            p[i * 3] := (temple.x * 10) + (poly[i * 3] / 10)
            p[(i * 3) + 1] := (hill.high * 10) + (poly[(i * 3) + 1] / 10)
            p[(i * 3) + 2] := (temple.z * 10) + (poly[(i * 3) + 2] / 10)
        AddPoly ([p FROM 0 FOR SIZE poly], surface, 3, range, brighter)
    :
    --}}}
    SEQ
      --{{{  hill
      VAL round IS [[10, 0], [7, 7], [0, 10], [-7, 7], [-10, 0], [-7, -7], [0, -10], [7, -7], [10, 0]] :
      SEQ i = 0 FOR 8
        VAL a IS round[i] :
        VAL b IS round[i + 1] :
        VAL hx IS hill.x * 10 :
        VAL hz IS hill.z * 10 :
        VAL hy IS hill.high * 10 :
        SEQ
          AddPoly ([hx + (a[0] * hill.foot), 0, hz + (a[1] * hill.foot),
                    hx + (a[0] * hill.top), hy, hz + (a[1] * hill.top),
                    hx + (b[0] * hill.top), hy, hz + (b[1] * hill.top),
                    hx + (b[0] * hill.foot), 0, hz + (b[1] * hill.foot)], grass, 3, 30000, 0)
          AddPoly ([hx, hy, hz,
                    hx + (b[0] * hill.top), hy, hz + (b[1] * hill.top),
                    hx + (a[0] * hill.top), hy, hz + (a[1] * hill.top)], grass, 3, 30000, 0)
      --}}}
      --{{{  Dach
      part ([250, 2750, 250,  250, 3000, 250,  3000, 4250, 250,  5750, 3000, 250,  5750, 2750, 250],
            marble, 30000, 0)
      part ([5750, 2750, 8750,  5750, 3000, 8750,  3000, 4250, 8750,  250, 3000, 8750,  250, 2750, 8750],
            marble, 30000, 0)
      part ([250, 3000, 8750,  3000, 4250, 8750,  3000, 4250, 250,  250, 3000, 250], roof, 30000, 0)
      part ([5750, 3000, 250,  3000, 4250, 250,  3000, 4250, 8750,  5750, 3000, 8750], roof, 30000, 0)
      part ([250, 2750, 250,  5750, 2750, 250,  5750, 2750, 8750,  250, 2750, 8750], marble, 30000, 3)
      part ([250, 2750, 8750,  250, 3000, 8750,  250, 3000, 250,  250, 2750, 250], marble, 30000, 0)
      part ([5750, 2750, 250,  5750, 3000, 250,  5750, 3000, 8750,  5750, 2750, 8750], marble, 30000, 0)
      --}}}
      --{{{  Stufe 2
      part ([250, 500, 250,  250, 500, 8750,  5750, 500, 8750,  5750, 500, 250], marble, 30000, 0)
      part ([250, 250, 250,  250, 250, 8750,  250, 500, 8750,  250, 500, 250], marble, 5000, 0)
      part ([5750, 250, 250,  5750, 500, 250,  5750, 500, 8750,  5750, 250, 8750], marble, 5000, 0)
      part ([250, 250, 250,  250, 500, 250,  5750, 500, 250,  5750, 250, 250], marble, 5000, 0)
      part ([5750, 250, 8750,  5750, 500, 8750,  250, 500, 8750,  250, 250, 8750], marble, 5000, 0)
      --}}}
      --{{{  Stufe 1
      part ([0, 250, 0,  0, 250, 9000,  6000, 250, 9000,  6000, 250, 0], marble, 5000, -3)
      part ([0, 0, 0,  0, 0, 9000,  0, 250, 9000,  0, 250, 0], marble, 5000, -3)
      part ([6000, 0, 0,  6000, 250, 0,  6000, 250, 9000,  6000, 0, 9000], marble, 5000, -3)
      part ([0, 0, 0,  0, 250, 0,  6000, 250, 0,  6000, 0, 0], marble, 5000, -3)
      part ([6000, 0, 9000,  6000, 250, 9000,  0, 250, 9000,  0, 0, 9000], marble, 5000, -3)
      --}}}
      --{{{  Seulen
      SEQ y = 0 FOR 7
        SEQ x = 0 FOR 2
          VAL ax IS (x * 4500) + 750 :
          VAL ay IS (y * 1250) + 750 :
          VAL side IS [[-100, -250], [100, -250], [250, -100], [250, 100],
                       [100, 250], [-100, 250], [-250, 100], [-250, -100], [-100, -250]] :
          SEQ i = 0 FOR 8
            VAL a IS side[i] :
            VAL b IS side[i + 1] :
            part ([ax + a[0], 500, ay + a[1],  ax + a[0], 2750, ay + a[1],
                   ax + b[0], 2750, ay + b[1],  ax + b[0], 500, ay + b[1]], marble, 3500, 2)
      --}}}
  :
  --}}}
  --{{{  PROC village
  PROC village ()
    INT dx, dz, size :
    SEQ
      --{{{  chalets
      SEQ i = 0 FOR 7
        SEQ
          random (900, dx)
          random (900, dz)
          house ((4500 + ((i \ 3) * 1100)) + dx, ((i / 3) * 1500) - (2500 - dz), 60, 80, 55, 95, wood, 3000)
      --}}}
      --{{{  firs
      SEQ i = 0 FOR 36
        SEQ
          random (3600, dx)
          random (26000, dz)
          random (90, size)
          IF
            (i /\ 1) = 0
              tree.at (-(dx + 900), dz - 13000, size + 130)
            TRUE
              tree.at (dx + 2700, dz - 14500, size + 130)
      --}}}
  :
  --}}}

  #INCLUDE "plane.inc"

  SEQ
    make.noise (noise)
    make.mountains (noise, height)
    number := 0
    count := 0
    seed := 77
    mountains ()
    lake ()
    airfield ()
    temple ()
    village ()
    parts[p.scenery] := count
    fuselage ()
    parts[p.plane] := count
    SEQ i = 0 FOR 3
      SEQ
        propellers (i)
        parts[p.props + i] := count
    shadow ()
    parts[p.shadow] := count
:
--}}}
