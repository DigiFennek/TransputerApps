-- FLYER.INC - flight model, wind and autopilot from CHOPPER.C and IKARUS2.C
-- needs MATHS.INC and CHANCE.INC

--{{{  a helicopter
VAL h.number   IS 0 :
VAL h.state    IS 1 :                -- of the autopilot, see below
VAL h.timer    IS 2 :
VAL h.want     IS 3 :                -- power it should have
VAL h.dir.x    IS 4 :                -- stick
VAL h.dir.y    IS 5 :
VAL h.power    IS 6 :
VAL h.speed    IS 7 :
VAL h.climb    IS 8 :
VAL h.fuel     IS 9 :
VAL h.crash    IS 10 :               -- 1: it has hit something
VAL h.x        IS 11 :               -- in its area
VAL h.y        IS 12 :
VAL h.z        IS 13 :
VAL h.ax       IS 14 :               -- area
VAL h.az       IS 15 :
VAL h.a        IS 16 :               -- angles x, y, z of what you see
VAL h.b        IS 17 :
VAL h.c        IS 18 :
VAL h.ma       IS 19 :               -- and of the movement
VAL h.mb       IS 20 :
VAL h.mc       IS 21 :
VAL h.tx       IS 22 :               -- target
VAL h.ty       IS 23 :
VAL h.tz       IS 24 :
VAL h.tax      IS 25 :
VAL h.taz      IS 26 :
VAL h.land     IS 27 :               -- height of the ground below it
VAL h.touch    IS 28 :               -- height of the nearest contact point
VAL h.touches  IS 29 :               -- how many are near
VAL h.home.ax  IS 30 :               -- the order of the file
VAL h.home.az  IS 31 :
VAL h.home.x   IS 32 :
VAL h.home.y   IS 33 :
VAL h.home.z   IS 34 :
VAL h.home.a   IS 35 :
VAL h.home.b   IS 36 :
VAL h.home.c   IS 37 :
VAL h.size     IS 38 :
VAL fliers.max IS 4 :
[fliers.max][h.size]INT fly :        -- number 0 is the player
INT fliers :
--}}}
--{{{  states
VAL parking IS 0 :
VAL flying  IS 1 :
VAL landing IS 2 :
VAL idle    IS 3 :
--}}}
--{{{  settings, the menu changes them
INT complexity, view.mode, winds :
BOOL cockpit.on, easy, dynamic, dots, clouds, pilot.on, land.me, collision, sound.on :
VAL very.sparse  IS 0 :
VAL sparse       IS 1 :
VAL complex      IS 2 :
VAL very.complex IS 3 :
VAL front.view IS 0 :
VAL left.view  IS 1 :
VAL right.view IS 2 :
VAL back.view  IS 3 :
VAL tower.view IS 4 :
VAL spot.view  IS 5 :
VAL areas IS 50 :                    -- in both directions
VAL view.wide  IS 3 :                -- so many areas in each direction
--}}}
INT wind.angle, wind.new.angle, wind.power, wind.speed :

--{{{  PROC int.root
PROC int.root (VAL INT n, INT root)
  -- intRoot, step by step to the nearest
  INT a, q :
  SEQ
    a := #2000
    root := #4000
    WHILE a > 0
      SEQ
        q := root * root
        IF
          q = n
            a := 0
          q < n
            root := root + a
          TRUE
            root := root - a
        a := a >> 1
:
--}}}
--{{{  PROC arc.sine
PROC arc.sine (VAL INT s, INT angle)
  -- intArcSin: looks for it in the table
  INT a, step :
  SEQ
    a := 1800
    step := 512
    WHILE step > 0
      SEQ
        IF
          sine (a) > s
            a := a + step
          sine (a - 1) > s
            step := 0
          TRUE
            a := a - step
        step := step >> 1
    angle := minmax (1800 - a, -900, 900)
:
--}}}
--{{{  INT FUNCTION adjust
INT FUNCTION adjust (VAL INT angle)
  INT a :
  VALOF
    IF
      angle >= 3600
        a := angle - 3600
      angle < 0
        a := angle + 3600
      TRUE
        a := angle
    RESULT a
:
--}}}
--{{{  INT FUNCTION between
INT FUNCTION between (VAL INT a, b)
  -- from angle a to angle b, the shorter way
  INT d :
  VALOF
    SEQ
      d := adjust (b) - adjust (a)
      IF
        d <= (-1800)
          d := d + 3600
        d >= 1800
          d := d - 3600
        TRUE
          SKIP
    RESULT d
:
--}}}
--{{{  PROC follow
PROC follow (INT angle, VAL INT new, flow)
  -- followAngle: the bigger flow, the slower
  INT d, step :
  SEQ
    d := between (angle, new)
    step := d / bigger (1, flow)
    IF
      d > 0
        angle := adjust ((step + 1) + angle)
      d < 0
        angle := adjust ((step - 1) + angle)
      TRUE
        SKIP
:
--}}}
--{{{  PROC adjust.area
PROC adjust.area (INT x, z, area.x, area.z)
  VAL half IS area.wide / 2 :
  SEQ
    IF
      z > half
        SEQ
          z := z - area.wide
          area.z := area.z + 1
      z < (- half)
        SEQ
          z := z + area.wide
          area.z := area.z - 1
      TRUE
        SKIP
    IF
      x > half
        SEQ
          x := x - area.wide
          area.x := area.x + 1
      x < (- half)
        SEQ
          x := x + area.wide
          area.x := area.x - 1
      TRUE
        SKIP
:
--}}}
--{{{  PROC reset.flier
PROC reset.flier ([h.size]INT f)
  -- back home
  SEQ
    f[h.state] := parking
    f[h.want] := 0
    f[h.dir.x] := 0
    f[h.dir.y] := 0
    f[h.power] := 0
    f[h.speed] := 0
    f[h.climb] := 0
    f[h.fuel] := 30000
    f[h.crash] := 0
    f[h.timer] := 0
    f[h.x] := f[h.home.x]
    f[h.y] := f[h.home.y]
    f[h.z] := f[h.home.z]
    f[h.ax] := f[h.home.ax]
    f[h.az] := f[h.home.az]
    SEQ i = 0 FOR 3
      INT a :
      SEQ
        a := f[h.home.a + i]
        f[h.a + i] := a
        f[h.ma + i] := a
        a := f[h.home.x + i]
        f[h.tx + i] := a
    f[h.tax] := f[h.home.ax]
    f[h.taz] := f[h.home.az]
    f[h.land] := 0
    f[h.touch] := 0
    f[h.touches] := 0
:
--}}}
--{{{  PROC check.wind
PROC check.wind ()
  INT n, most :
  SEQ
    CASE winds
      0
        most := 2
      1
        most := 10
      ELSE
        most := 30
    chance (1000, n)
    IF
      n = 0
        chance (3600, wind.new.angle)
      TRUE
        SKIP
    chance (100, n)
    IF
      n = 0
        chance (most, wind.power)
      TRUE
        SKIP
    follow (wind.angle, wind.new.angle, 30)
    IF
      wind.speed < wind.power
        wind.speed := wind.speed + 1
      wind.speed > wind.power
        wind.speed := wind.speed - 1
      TRUE
        SKIP
:
--}}}
--{{{  PROC simulate
PROC simulate ([h.size]INT f)
  -- simulateChopper: one tick of the PC, 18 in a second
  SEQ
    IF
      f[h.y] <= f[h.land]                    -- no steering on the ground
        SEQ
          f[h.dir.x] := 0
          f[h.dir.y] := 0
      TRUE
        SKIP
    f[h.dir.x] := minmax (f[h.dir.x], -20, 80)
    f[h.dir.y] := minmax (f[h.dir.y], -150, 150)
    f[h.want] := minmax (f[h.want], 600, 800)
    IF
      f[h.touches] >= 3
        f[h.land] := f[h.touch]
      TRUE
        f[h.land] := 0
    --{{{  below the height of the ground, or landed too fast?
    IF
      ((f[h.touches] > 0) AND (f[h.touch] > f[h.y])) OR
      ((f[h.climb] < (-20)) AND ((f[h.y] + f[h.climb]) < f[h.land]))
        IF
          collision AND (f[h.crash] = 0)
            SEQ
              f[h.timer] := 100
              f[h.crash] := 1
          TRUE
            SKIP
      TRUE
        SKIP
    --}}}
    IF
      f[h.crash] = 0
        --{{{  it flies
        SEQ
          follow (f[h.a], f[h.dir.x], 50)
          follow (f[h.c], f[h.dir.y], 50)
          follow (f[h.ma], f[h.dir.x], 150)
          follow (f[h.mc], f[h.dir.y], 150)
          IF
            f[h.fuel] = 0
              f[h.want] := 0
            TRUE
              SKIP
          IF
            f[h.want] <= 600
              f[h.power] := bigger (0, f[h.power] - 1)
            f[h.power] < f[h.want]
              f[h.power] := f[h.power] + 1
            f[h.power] > f[h.want]
              f[h.power] := f[h.power] - 1
            TRUE
              SKIP
          f[h.b] := adjust (f[h.b] + down (between (f[h.c], 0), 2))
          f[h.speed] := sine.of (f[h.ma], f[h.power])
          follow (f[h.mb], f[h.b], down (f[h.speed], 2))
          f[h.climb] := down (cosine.of (f[h.ma], f[h.power] - 700), 1)
          IF
            easy
              SKIP
            TRUE
              f[h.climb] := (f[h.climb] - size.of (sine.of (f[h.ma], f[h.speed]))) -
                            size.of (sine.of (f[h.mc], f[h.speed]))
          f[h.z] := f[h.z] + cosine.of (f[h.mb], f[h.speed])
          f[h.x] := f[h.x] + sine.of (f[h.mb], f[h.speed])
          f[h.y] := f[h.y] + f[h.climb]
          IF
            f[h.y] > (f[h.land] + 50)
              SEQ
                f[h.z] := f[h.z] - cosine.of (wind.angle, wind.speed)
                f[h.x] := f[h.x] - sine.of (wind.angle, wind.speed)
            TRUE
              SKIP
          IF
            f[h.y] <= f[h.land]
              f[h.climb] := 0
            TRUE
              SKIP
          f[h.y] := minmax (f[h.y], f[h.land], 10000)
          IF
            f[h.power] <> 0
              f[h.fuel] := bigger (0, f[h.fuel] - 1)
            TRUE
              SKIP
        --}}}
      TRUE
        --{{{  it falls
        SEQ
          f[h.power] := 0
          IF
            f[h.y] <= f[h.land]
              SEQ
                follow (f[h.a], 200, 5)
                follow (f[h.b], 900, 5)
                follow (f[h.c], 800, 5)
            TRUE
              SEQ
                follow (f[h.a], 800, 5)
                follow (f[h.b], 800, 5)
                follow (f[h.c], 300, 5)
          f[h.y] := bigger (f[h.y] - 20, f[h.land])
        --}}}
    f[h.timer] := bigger (f[h.timer] - 1, 0)
    adjust.area (f[h.x], f[h.z], f[h.ax], f[h.az])
:
--}}}

-- The autopilot is new. The one of 1995 had these faults:
--   - the timer wrote the last place of the mouse over its steering, 18 times in a second
--   - near the target it should have turned back, but asked for an angle of more than 450,
--     while the number was already divided by 10. So it flew circles around its home
--   - far away it took the direction from whole areas, up to 30 degrees wrong
--   - after the start it stayed at a height of 1000, the mountains have up to 1476
--   - it did not know the wind, and lost height in each curve
--{{{  PROC direction
PROC direction (VAL INT x, y, z, ax, az, tx, ty, tz, tax, taz, INT alpha, beta, dist)
  -- targetDirection: from (x, y, z) in area (ax, az) to the target
  VAL dax IS tax - ax :
  VAL daz IS taz - az :
  INT dx, dy, dz, far, a :
  SEQ
    IF
      (size.of (dax) <= view.wide) AND (size.of (daz) <= view.wide)
        SEQ
          dx := (tx - x) + (area.wide * dax)
          dy := ty - y
          dz := (tz - z) + (area.wide * daz)
      TRUE
        SEQ                                  -- in steps of 100, so nothing gets too big
          dx := (40 * dax) + ((tx - x) / 100)
          dy := 0
          dz := (40 * daz) + ((tz - z) / 100)
    int.root ((dx * dx) + (dz * dz), dist)
    int.root ((dy * dy) + (dist * dist), far)
    arc.sine (minmax ((dz * 32768) / (dist + 1), -32767, 32767), a)
    alpha := 900 - a
    IF
      dx > 0
        alpha := - alpha
      TRUE
        SKIP
    arc.sine (minmax ((dy * 32768) / (far + 1), -32767, 32767), beta)
:
--}}}
--{{{  PROC steer
PROC steer ([h.size]INT f, VAL INT angle, speed, height)
  -- fly over the ground in this direction with this speed, and to this height
  INT vx, vz, air, a, err, loss :
  SEQ
    vx := sine.of (angle, speed)
    vz := cosine.of (angle, speed)
    IF
      f[h.y] > (f[h.land] + 50)
        SEQ                                  -- so much against the wind
          vx := vx + sine.of (wind.angle, wind.speed)
          vz := vz + cosine.of (wind.angle, wind.speed)
      TRUE
        SKIP
    int.root ((vx * vx) + (vz * vz), air)
    IF
      air > 5
        SEQ
          arc.sine (minmax ((vz * 32768) / (air + 1), -32767, 32767), a)
          a := 900 - a
          IF
            vx < 0
              a := - a
            TRUE
              SKIP
          err := between (a, f[h.b])
      TRUE
        err := 0
    f[h.dir.x] := minmax ((cosine.of (size.of (err), air) * 573) / 700, -20, 60)
    IF
      (size.of (err) > 900) AND (air < 12)
        f[h.dir.y] := 0
      TRUE
        f[h.dir.y] := err / 10
    IF
      easy
        loss := 0
      TRUE
        loss := size.of (sine.of (f[h.ma], f[h.speed])) + size.of (sine.of (f[h.mc], f[h.speed]))
    f[h.want] := 700 + (2 * (minmax ((height - f[h.y]) / 25, -10, 25) + loss))
:
--}}}
--{{{  PROC pilot
PROC pilot ([h.size]INT f)
  -- autoPilotChopper
  INT n :
  SEQ
    --{{{  where to?
    CASE f[h.state]
      idle
        SEQ
          f[h.tx] := f[h.home.x]
          f[h.ty] := f[h.home.y]
          f[h.tz] := f[h.home.z]
          f[h.tax] := f[h.home.ax]
          f[h.taz] := f[h.home.az]
      landing
        SEQ
          f[h.tx] := f[h.home.x]
          f[h.tz] := f[h.home.z]
          f[h.tax] := f[h.home.ax]
          f[h.taz] := f[h.home.az]
      flying
        IF
          (f[h.ax] = f[h.tax]) AND (f[h.az] = f[h.taz])
            SEQ
              chance (10, n)
              IF
                (n <> 0) AND (f[h.fuel] >= 10000)
                  SEQ
                    chance (areas, f[h.tax])
                    chance (areas, f[h.taz])
                    chance (100, n)
                    f[h.ty] := 2000 + (n * 30)
                TRUE
                  f[h.state] := landing
          TRUE
            SKIP
      ELSE
        SKIP
    --}}}
    IF
      (f[h.state] = flying) OR (f[h.state] = landing)
        --{{{  fly
        INT alpha, beta, dist, height, err, nose, ground :
        BOOL near :
        SEQ
          nose := f[h.b]
          ground := f[h.land]
          near := (size.of (f[h.tax] - f[h.ax]) <= view.wide) AND (size.of (f[h.taz] - f[h.az]) <= view.wide)
          direction (f[h.x], f[h.y], f[h.z], f[h.ax], f[h.az],
                     f[h.tx], f[h.ty], f[h.tz], f[h.tax], f[h.taz], alpha, beta, dist)
          IF
            f[h.state] = flying
              SEQ
                near := FALSE
                height := f[h.ty]
            near
              height := f[h.home.y] + minmax (dist / 2, 1000, 2000)
            TRUE
              height := f[h.home.y] + 2000
          IF
            near AND ((dist < 200) OR ((dist < 350) AND (f[h.y] < (f[h.home.y] + 300))))
              height := f[h.home.y] - 150
            TRUE
              SKIP
          IF
            ((NOT near) OR (dist > 500)) AND ((f[h.y] < (f[h.land] + 500)) AND (f[h.y] < (height - 100)))
              --{{{  first go up. Down here is no wind yet: so turn the nose into it before
              SEQ
                err := between (wind.angle, f[h.b])
                IF
                  (wind.power > 5) AND ((f[h.y] <= (f[h.land] + 50)) AND (size.of (err) > 200))
                    SEQ
                      steer (f, nose, 0, ground + 45)
                      f[h.dir.y] := err / 10
                  TRUE
                    steer (f, nose, 0, height)
              --}}}
            NOT near
              steer (f, adjust (- alpha), 73, height)
            dist < 180
              steer (f, adjust (- alpha), 0, height)
            TRUE
              steer (f, adjust (- alpha), minmax (dist / 80, 14, 48), height)
          IF
            ((f[h.state] = landing) AND near) AND ((f[h.y] = f[h.land]) AND (dist < 500))
              f[h.state] := parking
            TRUE
              SKIP
        --}}}
      TRUE
        SKIP
    IF
      f[h.state] = parking
        SEQ
          f[h.want] := 0
          IF
            f[h.y] > f[h.land]
              f[h.state] := flying
            TRUE
              SKIP
          IF
            f[h.fuel] > 29000
              SEQ
                chance (200, n)
                IF
                  n = 0
                    f[h.state] := flying
                  TRUE
                    SKIP
            TRUE
              SKIP
      TRUE
        SKIP
    IF
      ((f[h.ax] = f[h.home.ax]) AND (f[h.az] = f[h.home.az])) AND
      ((f[h.power] = 0) AND (f[h.y] = f[h.land]))
        f[h.fuel] := smaller (30000, f[h.fuel] + 50)
      TRUE
        SKIP
:
--}}}
--{{{  PROC tick
PROC tick (VAL INT stick.x, stick.y)
  -- one tick for all. The stick is not asked while the autopilot flies
  SEQ
    IF
      pilot.on OR land.me
        SKIP
      TRUE
        SEQ
          fly[0][h.dir.x] := stick.x
          fly[0][h.dir.y] := stick.y
    IF
      dynamic
        SEQ i = 0 FOR fliers
          simulate (fly[i])
      TRUE
        simulate (fly[0])
    check.wind ()
    --{{{  the player
    IF
      land.me
        fly[0][h.state] := landing
      NOT pilot.on
        fly[0][h.state] := idle
      fly[0][h.state] = idle
        fly[0][h.state] := flying
      TRUE
        SKIP
    pilot (fly[0])
    IF
      fly[0][h.state] = parking
        land.me := FALSE
      TRUE
        SKIP
    --}}}
    IF
      dynamic
        SEQ i = 1 FOR fliers - 1
          pilot (fly[i])
      TRUE
        SKIP
:
--}}}
