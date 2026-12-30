-- SCENES.INC - where are the balls at which time? Needs PROTOCOL.INC and snglmath.lib
--
-- A new scene is a new PROC here and a line in make.scene. The transputers do not know
-- scenes, they only get the balls.

VAL scenes IS 3 :
VAL REAL32 turn IS 6.2831853(REAL32) :

--{{{  PROC hop
PROC hop (VAL REAL32 time, REAL32 height)
  -- a jump takes the time 1 and is 1 high
  REAL32 t :
  SEQ
    t := time - (REAL32 TRUNC (INT TRUNC time))        -- time is never negative
    height := (4.0(REAL32) * t) * (1.0(REAL32) - t)
:
--}}}
--{{{  PROC make.scene
PROC make.scene (VAL INT which, VAL REAL32 time, [scene.size]INT scene)
  -- fills in the balls. time in seconds
  INT n :
  --{{{  PROC add
  PROC add (VAL REAL32 x, y, z, radius, mirror, VAL [3]REAL32 colour)
    IF
      n < max.balls
        SEQ
          [b.size]REAL32 ball RETYPES [scene FROM s.head + (n * b.size) FOR b.size] :
          SEQ
            ball[b.x] := x
            ball[b.y] := y
            ball[b.z] := z
            ball[b.radius] := radius
            ball[b.mirror] := mirror
            ball[b.red] := colour[0]
            ball[b.green] := colour[1]
            ball[b.blue] := colour[2]
          n := n + 1
      TRUE
        SKIP
  :
  --}}}
  VAL REAL32 chrome IS 0.85(REAL32) :
  VAL silver IS [0.78(REAL32), 0.80(REAL32), 0.85(REAL32)] :
  --{{{  PROC jumping
  PROC jumping ()
    -- a chrome ball, five coloured ones jump around it
    VAL paint IS [[0.95(REAL32), 0.12(REAL32), 0.08(REAL32)], [0.10(REAL32), 0.75(REAL32), 0.20(REAL32)],
                  [0.12(REAL32), 0.30(REAL32), 0.95(REAL32)], [0.98(REAL32), 0.75(REAL32), 0.05(REAL32)],
                  [0.85(REAL32), 0.20(REAL32), 0.75(REAL32)]] :
    REAL32 a, s, c, h :
    SEQ
      add (0.0(REAL32), 1.25(REAL32), 0.0(REAL32), 1.25(REAL32), chrome, silver)
      SEQ i = 0 FOR 5
        VAL REAL32 number IS REAL32 ROUND i :
        SEQ
          a := (number * (turn / 5.0(REAL32))) + (time * 0.5(REAL32))
          s := SIN (a)
          c := COS (a)
          hop ((time * 0.8(REAL32)) + (number * 0.37(REAL32)), h)
          add (2.5(REAL32) * c, 0.5(REAL32) + (1.7(REAL32) * h), 2.5(REAL32) * s, 0.5(REAL32), 0.12(REAL32), paint[i])
  :
  --}}}
  --{{{  PROC carousel
  PROC carousel ()
    -- ten balls ride around on a wave
    REAL32 a, s, c, h, up :
    [3]REAL32 colour :
    SEQ
      s := SIN (time)
      add (0.0(REAL32), 1.9(REAL32) + (0.2(REAL32) * s), 0.0(REAL32), 1.0(REAL32), 0.88(REAL32), silver)
      SEQ i = 0 FOR 10
        VAL REAL32 number IS REAL32 ROUND i :
        SEQ
          SEQ k = 0 FOR 3
            SEQ
              a := ((number / 10.0(REAL32)) - ((REAL32 ROUND k) / 3.0(REAL32))) * turn
              c := COS (a)
              colour[k] := 0.5(REAL32) + (0.45(REAL32) * c)
          a := (number * (turn / 10.0(REAL32))) + (time * 0.7(REAL32))
          s := SIN (a)
          c := COS (a)
          up := (a * 3.0(REAL32)) + time
          h := SIN (up)
          add (2.3(REAL32) * c, 1.3(REAL32) + (0.8(REAL32) * h), 2.3(REAL32) * s, 0.38(REAL32), 0.15(REAL32), colour)
  :
  --}}}
  --{{{  PROC juggler
  PROC juggler ()
    -- a figure of balls throws three of chrome. In memory of the first famous animation
    -- with ray tracing on a home computer, 1986
    VAL red   IS [0.90(REAL32), 0.10(REAL32), 0.08(REAL32)] :
    VAL skin  IS [0.95(REAL32), 0.68(REAL32), 0.50(REAL32)] :
    VAL hair  IS [0.25(REAL32), 0.12(REAL32), 0.05(REAL32)] :
    VAL eyes  IS [0.10(REAL32), 0.20(REAL32), 0.90(REAL32)] :
    VAL REAL32 dull IS 0.05(REAL32) :
    REAL32 bob, wave, hand, phase, p, x, y, h :
    --{{{  PROC limb
    PROC limb (VAL [4]REAL32 from, to, VAL REAL32 side, up.from, up.to, VAL INT many)
      -- a row of balls, x y z radius. side: -1 or 1
      REAL32 part, rest :
      SEQ i = 0 FOR many
        SEQ
          part := (REAL32 ROUND i) / (REAL32 ROUND (many - 1))
          rest := 1.0(REAL32) - part
          add (side * ((from[0] * rest) + (to[0] * part)),
               ((from[1] + up.from) * rest) + ((to[1] + up.to) * part),
               (from[2] * rest) + (to[2] * part), (from[3] * rest) + (to[3] * part), dull, skin)
    :
    --}}}
    SEQ
      wave := SIN (time * turn)
      bob := 0.06(REAL32) * wave
      SEQ i = 0 FOR 2
        VAL REAL32 side IS REAL32 ROUND ((i * 2) - 1) :
        VAL REAL32 none IS 0.0(REAL32) :
        SEQ
          hand := SIN ((time * turn) + side)
          hand := bob + (0.12(REAL32) * hand)
          limb ([0.38(REAL32), 0.12(REAL32), 0.0(REAL32), 0.12(REAL32)],
                [0.42(REAL32), 0.95(REAL32), -0.18(REAL32), 0.15(REAL32)], side, none, bob * 0.5(REAL32), 4)
          limb ([0.40(REAL32), 1.15(REAL32), -0.12(REAL32), 0.16(REAL32)],
                [0.22(REAL32), 1.70(REAL32), 0.0(REAL32), 0.19(REAL32)], side, bob * 0.5(REAL32), bob, 3)
          limb ([0.55(REAL32), 2.75(REAL32), 0.0(REAL32), 0.15(REAL32)],
                [0.85(REAL32), 2.25(REAL32), -0.10(REAL32), 0.12(REAL32)], side, bob, bob, 3)
          limb ([0.88(REAL32), 2.20(REAL32), -0.35(REAL32), 0.11(REAL32)],
                [0.80(REAL32), 2.30(REAL32), -0.85(REAL32), 0.10(REAL32)], side, bob, hand, 3)
      add (0.0(REAL32), 2.0(REAL32) + bob, 0.0(REAL32), 0.38(REAL32), 0.1(REAL32), red)
      add (0.0(REAL32), 2.45(REAL32) + bob, 0.0(REAL32), 0.46(REAL32), 0.1(REAL32), red)
      add (0.0(REAL32), 2.95(REAL32) + bob, 0.0(REAL32), 0.14(REAL32), dull, skin)
      add (0.0(REAL32), 3.3(REAL32) + bob, 0.0(REAL32), 0.32(REAL32), dull, skin)
      add (0.0(REAL32), 3.4(REAL32) + bob, 0.07(REAL32), 0.31(REAL32), dull, hair)
      add (-0.12(REAL32), 3.36(REAL32) + bob, -0.28(REAL32), 0.06(REAL32), dull, eyes)
      add (0.12(REAL32), 3.36(REAL32) + bob, -0.28(REAL32), 0.06(REAL32), dull, eyes)
      --{{{  chrome balls: a high way there, a low way back
      SEQ i = 0 FOR 3
        SEQ
          phase := (time * 0.6(REAL32)) + ((REAL32 ROUND i) / 3.0(REAL32))
          phase := phase - (REAL32 TRUNC (INT TRUNC phase))
          IF
            phase < 0.75(REAL32)
              SEQ
                p := phase / 0.75(REAL32)
                x := (1.6(REAL32) * p) - 0.8(REAL32)
                h := 2.2(REAL32)
            TRUE
              SEQ
                p := (phase - 0.75(REAL32)) * 4.0(REAL32)
                x := 0.8(REAL32) - (1.6(REAL32) * p)
                h := 0.5(REAL32)
          y := ((4.0(REAL32) * p) * (1.0(REAL32) - p)) * h
          add (x, 2.5(REAL32) + y, -0.85(REAL32), 0.3(REAL32), chrome, silver)
      --}}}
  :
  --}}}
  SEQ
    n := 0
    CASE which
      0
        jumping ()
      1
        carousel ()
      ELSE
        juggler ()
    scene[s.balls] := n
:
--}}}
--{{{  PROC make.camera
PROC make.camera (VAL REAL32 angle, height, away, look.at, VAL INT high, [scene.size]INT scene)
  -- it stands beside the middle and looks at the height look.at above the middle
  REAL32 s, c, x, z, size, ay, flat :
  [3]REAL32 eye RETYPES [scene FROM s.eye FOR 3] :
  [3]REAL32 right RETYPES [scene FROM s.right FOR 3] :
  [3]REAL32 up RETYPES [scene FROM s.up FOR 3] :
  [3]REAL32 ahead RETYPES [scene FROM s.ahead FOR 3] :
  REAL32 focus RETYPES scene[s.focus] :
  SEQ
    s := SIN (angle)
    c := COS (angle)
    eye[0] := away * s
    eye[1] := height
    eye[2] := -(away * c)
    -- ahead: from the eye to the middle
    ay := look.at - height
    size := (away * away) + (ay * ay)
    size := SQRT (size)
    flat := away / size
    ay := ay / size
    x := -(flat * s)
    z := flat * c
    ahead[0] := x
    ahead[1] := ay
    ahead[2] := z
    right[0] := c
    right[1] := 0.0(REAL32)
    right[2] := s
    up[0] := ay * s
    up[1] := flat
    up[2] := -(ay * c)
    focus := 1.45(REAL32) * (REAL32 ROUND high)
:
--}}}
