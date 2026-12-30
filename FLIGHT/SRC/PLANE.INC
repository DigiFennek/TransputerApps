-- PLANE.INC - the plane from outside: two engines, the wing on top of the fuselage
-- It is a part of create.scenery in DATABASE.INC, needs AddPoly.
--
-- 1/10 metres, X to the right, Y up, Z ahead. It stands on its wheels at (0, 0, 0)

--{{{  PROC piece
PROC piece (VAL INT z0, VAL [4]INT a, VAL INT z1, VAL [4]INT b, VAL INT sides, top, VAL BOOL rear, front)
  -- between two rectangles: a at z0 behind, b at z1 in front. left, right, low, high
  SEQ
    AddPoly ([a[0], a[2], z0,  b[0], b[2], z1,  b[0], b[3], z1,  a[0], a[3], z0], sides, 3, 30000, 0)
    AddPoly ([a[1], a[2], z0,  a[1], a[3], z0,  b[1], b[3], z1,  b[1], b[2], z1], sides, 3, 30000, 0)
    AddPoly ([a[0], a[3], z0,  b[0], b[3], z1,  b[1], b[3], z1,  a[1], a[3], z0], top, 3, 30000, 0)
    AddPoly ([a[0], a[2], z0,  a[1], a[2], z0,  b[1], b[2], z1,  b[0], b[2], z1], sides, 3, 30000, 0)
    IF
      rear
        AddPoly ([a[0], a[2], z0,  a[0], a[3], z0,  a[1], a[3], z0,  a[1], a[2], z0], sides, 3, 30000, 0)
      TRUE
        SKIP
    IF
      front
        AddPoly ([b[1], b[2], z1,  b[1], b[3], z1,  b[0], b[3], z1,  b[0], b[2], z1], sides, 3, 30000, 0)
      TRUE
        SKIP
:
--}}}
--{{{  PROC stripe
PROC stripe (VAL INT z0, z1, low, high, surface)
  -- on both sides of the cabin
  SEQ
    AddPoly ([-10, low, z0,  -10, low, z1,  -10, high, z1,  -10, high, z0], surface, 3, 30000, 0)
    AddPoly ([10, low, z0,  10, high, z0,  10, high, z1,  10, low, z1], surface, 3, 30000, 0)
:
--}}}
--{{{  PROC fuselage
PROC fuselage ()
  SEQ
    --{{{  tail, cabin, windscreen, nose
    piece (-85, [-2, 2, 20, 27], -25, [-9, 9, 8, 27], marble, marble, TRUE, FALSE)
    piece (-25, [-9, 9, 8, 27], 38, [-9, 9, 8, 27], marble, marble, FALSE, FALSE)
    piece (38, [-9, 9, 8, 27], 54, [-8, 8, 9, 19], marble, asphalt, FALSE, FALSE)
    piece (54, [-8, 8, 9, 19], 76, [-3, 3, 11, 16], marble, roof, FALSE, TRUE)
    stripe (-20, 36, 18, 23, asphalt)
    stripe (-25, 38, 11, 15, roof)
    --}}}
    --{{{  wing with red tips
    piece (-9, [-84, 84, 27, 31], 12, [-84, 84, 27, 31], marble, marble, TRUE, TRUE)
    piece (-9, [-99, -84, 27, 31], 12, [-99, -84, 27, 31], roof, roof, TRUE, TRUE)
    piece (-9, [84, 99, 27, 31], 12, [84, 99, 27, 31], roof, roof, TRUE, TRUE)
    --}}}
    --{{{  fin
    AddPoly ([-3, 26, -86,  -3, 26, -62,  -3, 62, -80,  -3, 62, -94], roof, 3, 30000, 0)
    AddPoly ([3, 26, -86,  3, 62, -94,  3, 62, -80,  3, 26, -62], roof, 3, 30000, 0)
    AddPoly ([3, 26, -62,  3, 62, -80,  -3, 62, -80,  -3, 26, -62], roof, 3, 30000, 0)
    AddPoly ([-3, 26, -86,  -3, 62, -94,  3, 62, -94,  3, 26, -86], roof, 3, 30000, 0)
    AddPoly ([-3, 62, -94,  -3, 62, -80,  3, 62, -80,  3, 62, -94], roof, 3, 30000, 0)
    --}}}
    piece (-90, [-32, 32, 39, 41], -75, [-32, 32, 39, 41], marble, marble, TRUE, TRUE)
    --{{{  engines and wheels
    SEQ i = 0 FOR 2
      VAL e IS (i * 56) - 28 :
      VAL w IS (i * 34) - 17 :
      VAL s IS (i * 18) - 9 :
      SEQ
        piece (-8, [e - 4, e + 4, 22, 27], 26, [e - 4, e + 4, 19, 28], marble, marble, TRUE, TRUE)
        piece (-4, [w - 2, w + 2, 0, 8], 4, [w - 2, w + 2, 0, 8], asphalt, asphalt, TRUE, TRUE)
        -- strut
        AddPoly ([s, 9, 0,  s, 13, 0,  w, 6, 0,  w, 3, 0], asphalt, 3, 30000, 0)
        AddPoly ([w, 3, 0,  w, 6, 0,  s, 13, 0,  s, 9, 0], asphalt, 3, 30000, 0)
    piece (49, [-2, 2, 0, 9], 56, [-2, 2, 0, 9], asphalt, asphalt, TRUE, TRUE)
    --}}}
:
--}}}
--{{{  PROC propellers
PROC propellers (VAL INT position)
  -- a bar with two sides. Each picture shows another position
  VAL along IS [[0, 14], [12, 7], [12, -7]] :
  VAL across IS [[2, 0], [1, -2], [-1, -2]] :
  VAL a IS along[position] :
  VAL b IS across[position] :
  SEQ i = 0 FOR 2
    VAL x IS (i * 56) - 28 :
    VAL y IS 23 :
    SEQ
      AddPoly ([x - (a[0] + b[0]), y - (a[1] + b[1]), 28,  x + (a[0] - b[0]), y + (a[1] - b[1]), 28,
                x + (a[0] + b[0]), y + (a[1] + b[1]), 28,  x - (a[0] - b[0]), y - (a[1] - b[1]), 28],
               asphalt, 3, 30000, 0)
      AddPoly ([x - (a[0] - b[0]), y - (a[1] - b[1]), 28,  x + (a[0] + b[0]), y + (a[1] + b[1]), 28,
                x + (a[0] - b[0]), y + (a[1] - b[1]), 28,  x - (a[0] + b[0]), y - (a[1] + b[1]), 28],
               asphalt, 3, 30000, 0)
:
--}}}
--{{{  PROC ground.10
PROC ground.10 (VAL INT x0, z0, x1, z1)
  -- like ground, but in 1/10 metres
  AddPoly ([x0, 0, z0,  x0, 0, z1,  x1, 0, z1,  x1, 0, z0], asphalt, 2, 6000, -30)
:
--}}}
--{{{  PROC shadow
PROC shadow ()
  SEQ
    ground.10 (-9, -88, 9, 74)
    ground.10 (-99, -9, 99, 12)
    ground.10 (-32, -90, 32, -75)
:
--}}}
