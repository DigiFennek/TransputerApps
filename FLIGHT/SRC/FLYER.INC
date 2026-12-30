-- FLYER.INC - flight model
-- needs MATHS.INC and WORLD.INC

--{{{  constants
VAL key.climb IS #01 :
VAL key.dive  IS #02 :
VAL key.left  IS #04 :
VAL key.right IS #08 :
VAL key.fast  IS #10 :
VAL key.slow  IS #20 :
VAL key.show  IS #40 :
VAL key.view  IS #80 :
VAL key.menu  IS #100 :
VAL key.back  IS #200 :              -- ESC in the menu
VAL key.choose IS #400 :
VAL key.click IS #800 :              -- mouse
VAL key.sound IS #1000 :             -- not a key: the sound is on
VAL key.left.button  IS #2000 :
VAL key.right.button IS #4000 :

VAL REAL32 gravity IS 9.81(REAL32) :

-- messages, see COCKPIT.INC
VAL m.none   IS 0 :
VAL m.ready  IS 1 :
VAL m.pull   IS 2 :
VAL m.stall  IS 3 :
VAL m.landed IS 4 :
VAL m.crash  IS 5 :
VAL m.temple IS 6 :
VAL m.back   IS 7 :

-- state of the plane, position and axes are arrays of their own
VAL f.speed IS 0 :                   -- metres per second
VAL f.climb IS 1 :
VAL f.lever IS 2 :                   -- 0.0 .. 1.0
VAL f.power IS 3 :                   -- of the engines, they follow the lever slowly
VAL f.x     IS 4 :                   -- the stick, -1.0 .. 1.0: to the right
VAL f.y     IS 5 :                   -- pulled
VAL f.roll  IS 6 :                   -- rates in radians per second
VAL f.pitch IS 7 :
VAL f.drop  IS 8 :                   -- stall: one wing falls
VAL f.gust1 IS 9 :                   -- phases
VAL f.gust2 IS 10 :
VAL f.bump  IS 11 :                  -- grass below the wheels
VAL f.head  IS 12 :                  -- on the ground: heading and pitch
VAL f.nose  IS 13 :
VAL f.vel   IS 14 :                  -- velocity X, Y, Z
VAL f.size  IS 17 :

VAL right   IS 0 :                   -- axes of the plane
VAL up      IS 1 :
VAL forward IS 2 :
--}}}

--{{{  FUNCTION sine
REAL32 FUNCTION sine (VAL REAL32 angle)
  REAL32 a, result :
  VALOF
    SEQ
      a := angle
      WHILE a > 3.14159265(REAL32)
        a := a - 6.2831853(REAL32)
      WHILE a < (-3.14159265(REAL32))
        a := a + 6.2831853(REAL32)
      IF
        a > 1.57079633(REAL32)
          a := 3.14159265(REAL32) - a
        a < (-1.57079633(REAL32))
          a := (-3.14159265(REAL32)) - a
        TRUE
          SKIP
      VAL q IS a * a :
      result := a * (1.0(REAL32) - ((q / 6.0(REAL32)) * (1.0(REAL32) - ((q / 20.0(REAL32)) *
                     (1.0(REAL32) - (q / 42.0(REAL32)))))))
    RESULT result
:
--}}}
--{{{  FUNCTION cosine
REAL32 FUNCTION cosine (VAL REAL32 angle)
  REAL32 result :
  VALOF
    result := sine (angle + 1.57079633(REAL32))
    RESULT result
:
--}}}
--{{{  PROC direction
PROC direction (VAL REAL32 east, north, REAL32 angle)
  -- heading of a vector, 0.0 .. 2 pi, to a third of a degree
  REAL32 e, n, t :
  SEQ
    e := east
    n := north
    IF
      e < 0.0(REAL32)
        e := -e
      TRUE
        SKIP
    IF
      n < 0.0(REAL32)
        n := -n
      TRUE
        SKIP
    IF
      (e + n) < 0.0001(REAL32)
        angle := 0.0(REAL32)
      e < n
        SEQ
          t := e / n
          angle := t * (0.9724(REAL32) - ((t * t) * 0.1919(REAL32)))
      TRUE
        SEQ
          t := n / e
          angle := 1.57079633(REAL32) - (t * (0.9724(REAL32) - ((t * t) * 0.1919(REAL32))))
    IF
      north < 0.0(REAL32)
        angle := 3.14159265(REAL32) - angle
      TRUE
        SKIP
    IF
      east < 0.0(REAL32)
        angle := 6.2831853(REAL32) - angle
      TRUE
        SKIP
:
--}}}
--{{{  PROC limit
PROC limit (REAL32 value, VAL REAL32 low, high)
  IF
    value < low
      value := low
    value > high
      value := high
    TRUE
      SKIP
:
--}}}
--{{{  PROC unit
PROC unit ([3]REAL32 v)
  REAL32 length :
  SEQ
    length := SQRT (((v[X] * v[X]) + (v[Y] * v[Y])) + ((v[Z] * v[Z]) + 0.0000001(REAL32)))
    SEQ i = 0 FOR 3
      v[i] := v[i] / length
:
--}}}
--{{{  PROC cross
PROC cross (VAL [3]REAL32 a, b, [3]REAL32 c)
  SEQ
    c[X] := (a[Y] * b[Z]) - (a[Z] * b[Y])
    c[Y] := (a[Z] * b[X]) - (a[X] * b[Z])
    c[Z] := (a[X] * b[Y]) - (a[Y] * b[X])
:
--}}}
--{{{  PROC bank.of
PROC bank.of (VAL [3][3]REAL32 axes, REAL32 sr, cr, level)
  -- sine and cosine of the bank. level: 1.0 with the nose on the horizon, 0.0 straight up or down
  VAL REAL32 y IS axes[forward][Y] :
  SEQ
    level := 1.0(REAL32) - (y * y)
    IF
      level < 0.0001(REAL32)
        level := 0.0001(REAL32)
      TRUE
        SKIP
    level := SQRT (level)
    sr := -(axes[right][Y] / level)
    cr := axes[up][Y] / level
:
--}}}
--{{{  PROC on.wheels
PROC on.wheels (VAL [f.size]REAL32 state, [3][3]REAL32 axes)
  -- the axes from heading and pitch
  REAL32 sh, ch, sp, cp :
  SEQ
    sh := sine (state[f.head])
    ch := cosine (state[f.head])
    sp := sine (state[f.nose])
    cp := cosine (state[f.nose])
    axes[right] := [ch, 0.0(REAL32), -sh]
    axes[up] := [-(sh * sp), cp, -(ch * sp)]
    axes[forward] := [sh * cp, sp, ch * cp]
:
--}}}
--{{{  PROC flyer.init
PROC flyer.init ([3]REAL32 position, [3][3]REAL32 axes, [f.size]REAL32 state, BOOL flying, stalled)
  -- at the south end of the runway, looking to the north
  SEQ
    position := [0.0(REAL32), 0.0(REAL32), -700.0(REAL32)]
    SEQ i = 0 FOR f.size
      state[i] := 0.0(REAL32)
    on.wheels (state, axes)
    flying := FALSE
    stalled := FALSE
:
--}}}
--{{{  PROC ground.height
PROC ground.height (VAL [grid.size][grid.size]INT height, VAL REAL32 x, z, REAL32 ground, BOOL flat)
  VAL REAL32 step IS REAL32 ROUND grid.step :
  VAL REAL32 half IS REAL32 ROUND (grid.size / 2) :
  VAL REAL32 gx IS (x / step) + half :
  VAL REAL32 gz IS (z / step) + half :
  VAL i IS INT TRUNC gx :
  VAL j IS INT TRUNC gz :
  VAL REAL32 u IS gx - (REAL32 ROUND i) :
  VAL REAL32 v IS gz - (REAL32 ROUND j) :
  VAL REAL32 h00 IS REAL32 ROUND height[j][i] :
  VAL REAL32 h10 IS REAL32 ROUND height[j][i + 1] :
  VAL REAL32 h01 IS REAL32 ROUND height[j + 1][i] :
  VAL REAL32 h11 IS REAL32 ROUND height[j + 1][i + 1] :
  SEQ
    --{{{  the same two triangles as in DATABASE.INC
    IF
      v >= u
        ground := (h00 + ((h01 - h00) * v)) + ((h11 - h01) * u)
      TRUE
        ground := (h00 + ((h10 - h00) * u)) + ((h11 - h10) * v)
    --}}}
    --{{{  hill of the temple
    VAL REAL32 hx IS x - (REAL32 ROUND hill.x) :
    VAL REAL32 hz IS z - (REAL32 ROUND hill.z) :
    VAL REAL32 foot IS REAL32 ROUND hill.foot :
    VAL REAL32 top IS REAL32 ROUND hill.top :
    VAL REAL32 r2 IS (hx * hx) + (hz * hz) :
    IF
      r2 < (foot * foot)
        VAL REAL32 r IS root (r2) :
        IF
          r < top
            ground := REAL32 ROUND hill.high
          TRUE
            ground := ((REAL32 ROUND hill.high) * (foot - r)) / (foot - top)
      TRUE
        SKIP
    --}}}
    flat := ground < 0.5(REAL32)
:
--}}}
--{{{  PROC obstacles
PROC obstacles (VAL [3]REAL32 p, BOOL hit, inside)
  -- temple, tower and hangars
  VAL REAL32 x IS p[X] - (REAL32 ROUND temple.x) :
  VAL REAL32 y IS p[Y] - (REAL32 ROUND hill.high) :
  VAL REAL32 z IS p[Z] - (REAL32 ROUND temple.z) :
  SEQ
    hit := FALSE
    inside := FALSE
    IF
      (x > 0.0(REAL32)) AND (x < 60.0(REAL32)) AND (z > 0.0(REAL32)) AND (z < 90.0(REAL32))
        --{{{  temple
        REAL32 side :
        SEQ
          side := x - 30.0(REAL32)
          IF
            side < 0.0(REAL32)
              side := -side
            TRUE
              SKIP
          IF
            y < 5.0(REAL32)
              hit := TRUE
            -- the ceiling is at 27.5 m, the camera 2.5 m above the position
            y < 23.5(REAL32)
              IF
                -- Seulen
                (side > 18.5(REAL32)) AND (side < 26.5(REAL32))
                  hit := TRUE
                side <= 18.5(REAL32)
                  inside := TRUE
                TRUE
                  SKIP
            y < (43.0(REAL32) - (side * 0.45(REAL32)))
              hit := TRUE
            TRUE
              SKIP
        --}}}
      (p[X] > 163.0(REAL32)) AND (p[X] < 177.0(REAL32)) AND (p[Z] > 13.0(REAL32)) AND (p[Z] < 27.0(REAL32))
        hit := p[Y] < 32.0(REAL32)
      (p[X] > 172.0(REAL32)) AND (p[X] < 208.0(REAL32)) AND (p[Z] > (-202.0(REAL32))) AND (p[Z] < (-18.0(REAL32)))
        hit := p[Y] < 16.0(REAL32)
      TRUE
        SKIP
:
--}}}
--{{{  PROC fly
PROC fly (VAL INT keys, VAL [2]REAL32 stick, VAL REAL32 dt, VAL [grid.size][grid.size]INT height,
          [3]REAL32 position, [3][3]REAL32 axes, [f.size]REAL32 state,
          BOOL flying, stalled, INT message)
  -- one short step. The attitude is free: there is no limit for any angle.
  -- stick: where the mouse holds it. A key moves it slowly
  VAL REAL32 zero IS 0.0(REAL32) :
  VAL REAL32 one IS 1.0(REAL32) :
  REAL32 speed :
  [3]REAL32 vel :
  REAL32 sr, cr, level, ground :
  [3]REAL32 before :
  BOOL flat :

  --{{{  PROC towards
  PROC towards (REAL32 value, VAL REAL32 target, rate)
    value := value + (((target - value) * rate) * dt)
  :
  --}}}
  --{{{  PROC turn.phase
  PROC turn.phase (REAL32 phase, VAL REAL32 rate)
    SEQ
      phase := phase + (rate * dt)
      IF
        phase > 6.2831853(REAL32)
          phase := phase - 6.2831853(REAL32)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC controls
  PROC controls ()
    REAL32 lever, power, x, y, target, side :
    SEQ
      --{{{  the engines need a moment
      lever := state[f.lever]
      IF
        (keys /\ key.fast) <> 0
          lever := lever + (dt * 0.5(REAL32))
        (keys /\ key.slow) <> 0
          lever := lever - (dt * 0.5(REAL32))
        TRUE
          SKIP
      limit (lever, zero, one)
      power := state[f.power]
      towards (power, lever, 0.9(REAL32))
      state[f.lever] := lever
      state[f.power] := power
      --}}}
      --{{{  stick: nose
      y := state[f.y]
      IF
        (keys /\ key.climb) <> 0
          SEQ
            IF
              y < zero
                y := zero
              TRUE
                SKIP
            y := y + (dt * 1.5(REAL32))
            limit (y, zero, one)
        (keys /\ key.dive) <> 0
          SEQ
            IF
              y > zero
                y := zero
              TRUE
                SKIP
            y := y - (dt * 1.5(REAL32))
            limit (y, -1.0(REAL32), zero)
        TRUE
          towards (y, stick[1], 8.0(REAL32))
      state[f.y] := y
      --}}}
      --{{{  stick: bank, a key ends at 58 degrees
      target := stick[0]
      IF
        (keys /\ (key.left \/ key.right)) <> 0
          SEQ
            side := sr
            IF
              cr >= zero
                SKIP
              sr >= zero
                side := 2.0(REAL32) - sr
              TRUE
                side := (-2.0(REAL32)) - sr
            IF
              (keys /\ key.left) <> 0
                target := ((-0.85(REAL32)) - side) * 1.2(REAL32)
              TRUE
                target := (0.85(REAL32) - side) * 1.2(REAL32)
            limit (target, -0.6(REAL32), 0.6(REAL32))
        TRUE
          SKIP
      x := state[f.x]
      towards (x, target, 8.0(REAL32))
      state[f.x] := x
      --}}}
  :
  --}}}
  --{{{  PROC roll.along
  PROC roll.along ()
    -- on the wheels
    REAL32 rate, turn, nose, pull, lift :
    BOOL grassy :
    SEQ
      grassy := NOT (((position[X] > (-24.0(REAL32))) AND (position[X] < 24.0(REAL32))) AND
                     ((position[Z] > (-750.0(REAL32))) AND (position[Z] < 750.0(REAL32))))
      --{{{  nose wheel
      turn := state[f.x] * 0.65(REAL32)
      IF
        speed < one
          turn := zero
        speed > 20.0(REAL32)
          turn := (turn * 20.0(REAL32)) / speed
        TRUE
          SKIP
      state[f.head] := state[f.head] + (turn * dt)
      --}}}
      --{{{  the elevator lifts the nose, without it the nose falls
      pull := state[f.y]
      rate := speed * 0.008(REAL32)
      IF
        rate > 0.3(REAL32)
          rate := 0.3(REAL32)
        TRUE
          SKIP
      nose := state[f.nose] + ((pull * rate) * dt)
      IF
        pull < zero
          pull := -pull
        TRUE
          SKIP
      IF
        pull < 0.5(REAL32)
          nose := nose - (((one - (pull * 2.0(REAL32))) * (nose * 2.0(REAL32))) * dt)
        TRUE
          SKIP
      limit (nose, zero, 0.22(REAL32))
      state[f.nose] := nose
      --}}}
      --{{{  speed
      rate := (state[f.power] * 5.5(REAL32)) * (one - (speed / 115.0(REAL32)))
      rate := rate - ((speed * speed) * 0.0004(REAL32))
      IF
        state[f.lever] < 0.05(REAL32)
          rate := rate - 3.0(REAL32)                -- brakes
        grassy
          rate := rate - one
        TRUE
          rate := rate - 0.25(REAL32)
      speed := speed + (rate * dt)
      IF
        speed < zero
          speed := zero
        TRUE
          SKIP
      --}}}
      --{{{  grass is not even
      state[f.bump] := zero
      IF
        grassy AND (speed > 2.0(REAL32))
          REAL32 a, b :
          SEQ
            turn.phase (state[f.gust1], 23.0(REAL32))
            turn.phase (state[f.gust2], 37.0(REAL32))
            a := sine (state[f.gust1])
            b := sine (state[f.gust2])
            state[f.bump] := (a + b) * 0.07(REAL32)
        TRUE
          SKIP
      --}}}
      on.wheels (state, axes)
      vel[X] := sine (state[f.head])
      vel[X] := vel[X] * speed
      vel[Y] := zero
      vel[Z] := cosine (state[f.head])
      vel[Z] := vel[Z] * speed
      lift := ((speed * speed) * 0.00504(REAL32)) * (0.25(REAL32) + (nose * 5.5(REAL32)))
      IF
        lift > gravity
          SEQ
            flying := TRUE
            state[f.bump] := zero
            state[f.roll] := zero
            state[f.pitch] := zero
        speed > 38.0(REAL32)
          message := m.pull
        (speed < 0.5(REAL32)) AND (state[f.lever] < 0.05(REAL32))
          message := m.ready
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC through.air
  PROC through.air ()
    [3]REAL32 wind, normal, new, nose, top :
    REAL32 v, u, w, slip, attack, lift, near, upright, drag, thrust, work, eff, t.pitch, t.roll, yaw, turn, a, b :
    SEQ
      --{{{  where does the air come from? attack: angle of attack, slip: from the side
      v := SQRT (((vel[X] * vel[X]) + (vel[Y] * vel[Y])) + ((vel[Z] * vel[Z]) + 0.01(REAL32)))
      IF
        v < one
          v := one
        TRUE
          SKIP
      SEQ i = 0 FOR 3
        wind[i] := vel[i] / v
      u := ((wind[X] * axes[forward][X]) + (wind[Y] * axes[forward][Y])) + (wind[Z] * axes[forward][Z])
      w := ((wind[X] * axes[up][X]) + (wind[Y] * axes[up][Y])) + (wind[Z] * axes[up][Z])
      slip := ((wind[X] * axes[right][X]) + (wind[Y] * axes[right][Y])) + (wind[Z] * axes[right][Z])
      attack := -w
      IF
        u > zero
          SKIP
        w > zero                     -- backwards
          attack := w - 2.0(REAL32)
        TRUE
          attack := 2.0(REAL32) + w
      --}}}
      --{{{  the flow breaks away, one wing first
      IF
        stalled
          stalled := attack >= 0.24(REAL32)
        attack > 0.38(REAL32)
          SEQ
            stalled := TRUE
            IF
              sr >= zero
                state[f.drop] := 0.9(REAL32)
              TRUE
                state[f.drop] := -0.9(REAL32)
        TRUE
          SKIP
      --}}}
      --{{{  lift
      IF
        stalled
          SEQ
            lift := 1.1(REAL32)
            message := m.stall
        TRUE
          SEQ
            lift := 0.25(REAL32) + (attack * 5.5(REAL32))
            limit (lift, -1.3(REAL32), 2.35(REAL32))
      lift := lift * ((v * v) * 0.0045(REAL32))
      near := one - ((position[Y] - ground) / 12.0(REAL32))       -- ground effect
      limit (near, zero, one)
      lift := lift * (one + (near * 0.12(REAL32)))
      -- pull a little in turns, otherwise every turn ends on the ground
      upright := (level - 0.3(REAL32)) * 2.5(REAL32)
      limit (upright, zero, one)
      IF
        cr > 0.62(REAL32)
          lift := lift * (one + (upright * ((one / cr) - one)))
        cr > zero
          lift := lift * (one + (upright * (cr * 0.98855(REAL32))))
        TRUE
          SKIP
      --}}}
      --{{{  forces. Lift changes the direction, but not the speed
      SEQ i = 0 FOR 3
        normal[i] := axes[up][i] - (w * wind[i])
      unit (normal)
      a := lift * dt
      b := ((slip * (v * v)) * 0.03(REAL32)) * dt
      SEQ i = 0 FOR 3
        new[i] := (vel[i] + (normal[i] * a)) - (axes[right][i] * b)
      unit (new)
      work := lift * attack
      IF
        work < zero
          work := -work
        TRUE
          SKIP
      drag := ((v * v) * 0.0004(REAL32)) + ((work * 0.22(REAL32)) * (one - (near * 0.4(REAL32))))
      IF
        NOT stalled
          SKIP
        v > 40.0(REAL32)
          drag := drag + 3.0(REAL32)
        TRUE
          drag := drag + (v * 0.075(REAL32))
      thrust := (state[f.power] * 5.5(REAL32)) * (one - (v / 115.0(REAL32)))
      SEQ i = 0 FOR 3
        vel[i] := (new[i] * v) + (((axes[forward][i] * thrust) - (wind[i] * drag)) * dt)
      vel[Y] := vel[Y] - (gravity * dt)
      --}}}
      --{{{  rudders: the faster, the stronger
      eff := v / 50.0(REAL32)
      limit (eff, 0.15(REAL32), 1.3(REAL32))
      t.pitch := (state[f.y] * v) * 0.0105(REAL32)
      IF
        (keys /\ (key.climb \/ key.dive)) <> 0
          t.pitch := t.pitch * 0.75(REAL32)
        TRUE
          SKIP
      a := v / 40.0(REAL32)
      limit (a, 0.3(REAL32), one)
      IF
        attack > 0.24(REAL32)
          t.pitch := t.pitch - (((attack - 0.24(REAL32)) * 3.0(REAL32)) * a)
        attack < (-0.15(REAL32))
          t.pitch := t.pitch - (((attack + 0.15(REAL32)) * 3.0(REAL32)) * a)
        TRUE
          SKIP
      -- the plane slowly levels its wings, but not on its back
      a := one + (cr * 2.0(REAL32))
      limit (a, zero, one)
      t.roll := ((state[f.x] * 1.6(REAL32)) * eff) - (((sr * 0.45(REAL32)) * a) * upright)
      IF
        stalled
          SEQ
            t.pitch := (t.pitch * 0.5(REAL32)) - 0.15(REAL32)
            t.roll := (t.roll * 0.5(REAL32)) + state[f.drop]
            state[f.drop] := state[f.drop] - (state[f.drop] * dt)
        TRUE
          SKIP
      turn.phase (state[f.gust1], 1.9(REAL32))
      turn.phase (state[f.gust2], 3.1(REAL32))
      a := sine (state[f.gust1])
      b := sine (state[f.gust2])
      t.roll := t.roll + ((a + b) * 0.012(REAL32))
      a := state[f.pitch]
      b := state[f.roll]
      towards (a, t.pitch, 6.0(REAL32))
      towards (b, t.roll, 5.0(REAL32))
      state[f.pitch] := a
      state[f.roll] := b
      yaw := (slip * 1.5(REAL32)) * eff            -- the fin turns the nose into the wind
      turn := zero
      IF
        cr > zero
          IF
            v > 10.0(REAL32)
              turn := (upright * (lift * sr)) / v
            TRUE
              turn := (upright * (lift * sr)) / 10.0(REAL32)
        TRUE
          SKIP
      --}}}
      --{{{  turn the axes
      a := a * dt
      b := b * dt
      yaw := yaw * dt
      turn := turn * dt
      SEQ i = 0 FOR 3
        SEQ
          nose[i] := axes[forward][i] + ((axes[up][i] * a) + (axes[right][i] * yaw))
          top[i] := axes[up][i] + (axes[right][i] * b)
      nose[X] := nose[X] + (turn * axes[forward][Z])
      nose[Z] := nose[Z] - (turn * axes[forward][X])
      top[X] := top[X] + (turn * axes[up][Z])
      top[Z] := top[Z] - (turn * axes[up][X])
      unit (nose)
      cross (top, nose, new)
      unit (new)
      axes[forward] := nose
      axes[right] := new
      cross (nose, new, top)
      axes[up] := top
      --}}}
      speed := v
  :
  --}}}
  --{{{  PROC touch
  PROC touch ()
    -- the wheels reach the ground
    REAL32 sink :
    SEQ
      sink := -vel[Y]
      position[Y] := ground
      bank.of (axes, sr, cr, level)
      IF
        flat AND (((sink < 4.5(REAL32)) AND (axes[forward][Y] > (-0.1(REAL32)))) AND (cr > 0.94(REAL32)))
          IF
            sink > 2.0(REAL32)
              vel[Y] := sink * 0.3(REAL32)           -- it bounces
            TRUE
              --{{{  landed
              REAL32 a, b :
              SEQ
                a := axes[forward][X]
                b := axes[forward][Z]
                direction (a, b, state[f.head])
                state[f.nose] := axes[forward][Y]
                limit (state[f.nose], zero, 0.22(REAL32))
                speed := SQRT ((vel[X] * vel[X]) + ((vel[Z] * vel[Z]) + 0.0001(REAL32)))
                flying := FALSE
                stalled := FALSE
                message := m.landed
              --}}}
        TRUE
          message := m.crash
  :
  --}}}

  SEQ
    message := m.none
    before := position
    speed := state[f.speed]
    vel := [state FROM f.vel FOR 3]
    bank.of (axes, sr, cr, level)
    ground.height (height, position[X], position[Z], ground, flat)
    controls ()
    IF
      flying
        through.air ()
      TRUE
        roll.along ()
    --{{{  position and borders
    SEQ axis = 0 FOR 3
      VAL REAL32 border IS 7800.0(REAL32) :
      SEQ
        position[axis] := position[axis] + (vel[axis] * dt)
        IF
          axis = Y
            IF
              position[Y] > 1600.0(REAL32)
                position[Y] := 1600.0(REAL32)
              TRUE
                SKIP
          position[axis] > border
            SEQ
              position[axis] := border
              message := m.back
          position[axis] < (-border)
            SEQ
              position[axis] := -border
              message := m.back
          TRUE
            SKIP
    --}}}
    --{{{  ground and obstacles
    ground.height (height, position[X], position[Z], ground, flat)
    IF
      flying
        IF
          (position[Y] <= ground) AND (vel[Y] < zero)
            touch ()
          position[Y] < ground
            IF
              flat
                position[Y] := ground
              TRUE
                message := m.crash                 -- into a hill
          TRUE
            SKIP
      flat
        position[Y] := ground
      TRUE
        message := m.crash
    BOOL hit, inside :
    SEQ
      obstacles (position, hit, inside)
      IF
        hit
          SEQ
            -- stop in front of it: walls are invisible from the inside
            position := before
            message := m.crash
        inside
          message := m.temple
        TRUE
          SKIP
    --}}}
    state[f.speed] := speed
    state[f.climb] := vel[Y]
    [state FROM f.vel FOR 3] := vel
:
--}}}
