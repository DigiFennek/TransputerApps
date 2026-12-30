-- COLOURS.INC - makes the palette from the tables of LEVEL.INC
-- needs SCREEN.INC and SINE.INC. Light in the water only means: other colours

VAL times IS 24 :                    -- so many pictures until the light is back
VAL moving.water IS 96 :
VAL moving.rest  IS 24 :
[times][(moving.water + moving.rest) * 3]BYTE light :     -- water, caustics, glitter
INT light.now, light.part :
[768]BYTE full.bytes :               -- the colours in daylight
INT daylight :                       -- 0 dark .. 64
[3]INT shown.daylight :
INT era :                            -- 0, or in the time travel 1: long ago, 2: today, 3: the machine
[4][3]INT era.tint :
[cores]INT core.level :              -- how bright, 0 .. 64
[cores.y][3]INT core.water :         -- the water around them

--{{{  PROC mix
PROC mix (VAL [][3]INT points, VAL REAL32 at, [3]REAL32 rgb)
  -- at: 0 .. 1 from the first to the last point
  VAL pieces IS (SIZE points) - 1 :
  INT k :
  REAL32 t :
  SEQ
    t := at * (REAL32 ROUND pieces)
    k := INT TRUNC t
    IF
      k >= pieces
        k := pieces - 1
      TRUE
        SKIP
    t := t - (REAL32 ROUND k)
    SEQ i = 0 FOR 3
      rgb[i] := (REAL32 ROUND points[k][i]) + ((REAL32 ROUND (points[k + 1][i] - points[k][i])) * t)
:
--}}}
--{{{  PROC start.colours
PROC start.colours ()
  -- all 256 into dac.bytes, and the moving ones into light
  [3]REAL32 rgb :
  --{{{  BYTE FUNCTION part
  BYTE FUNCTION part (VAL REAL32 value)
    BYTE result :
    VALOF
      IF
        value > 63.0(REAL32)
          result := 63(BYTE)
        value < 0.0(REAL32)
          result := 0(BYTE)
        TRUE
          result := BYTE (INT ROUND value)
      RESULT result
  :
  --}}}
  --{{{  PROC put
  PROC put (VAL INT number)
    SEQ i = 0 FOR 3
      dac.bytes[(number * 3) + i] := part (rgb[i])
  :
  --}}}
  --{{{  PROC ramp
  PROC ramp (VAL [][3]INT points, VAL INT first, number, VAL [3]INT percent)
    SEQ n = 0 FOR number
      SEQ
        mix (points, (REAL32 ROUND n) / (REAL32 ROUND (number - 1)), rgb)
        SEQ i = 0 FOR 3
          rgb[i] := (rgb[i] * (REAL32 ROUND percent[i])) / 100.0(REAL32)
        put (first + n)
  :
  --}}}
  VAL all IS [100, 100, 100] :
  VAL kind IS kind.of[lev] :
  SEQ
    SEQ i = 0 FOR SIZE dac.bytes
      dac.bytes[i] := 0(BYTE)
    ramp (body.colours, c.body, 12, all)
    dac.bytes[(c.eye * 3) + 2] := 3(BYTE)
    ramp (sky.colours[lev], c.sky, 16, all)
    ramp (cloud.colours[kind], c.cloud, 8, all)
    ramp (hill.colours[kind], c.hills, 2, all)
    SEQ k = 0 FOR 4
      SEQ
        ramp (sand.colours[kind], c.sand + (k * 8), 8, tints[k])
        ramp (rock.colours[kind], c.rock + (k * 8), 8, tints[k])
    ramp (red.colours, c.coral, 8, all)
    ramp (gold.colours[kind], c.coral + 8, 8, all)
    ramp (weed.colours[kind], c.weed, 8, all)
    ramp (foam.colours, c.foam, 2, all)
    SEQ k = 0 FOR SIZE fish.colours
      SEQ i = 0 FOR 3
        dac.bytes[((c.fish + k) * 3) + i] := BYTE fish.colours[k][i]
    --{{{  light
    SEQ time = 0 FOR times
      VAL t IS (REAL32 ROUND time) / (REAL32 ROUND times) :
      SEQ j = 0 FOR 8
        VAL p IS (REAL32 ROUND j) / 8.0(REAL32) :
        VAL c1 IS cosine ((2.0(REAL32) * pi) * (p + t)) :
        VAL c2 IS cosine ((2.0(REAL32) * pi) * (p - t)) :
        VAL c3 IS cosine ((2.0(REAL32) * pi) * (p + (2.0(REAL32) * t))) :
        VAL a IS 0.5(REAL32) + (0.5(REAL32) * c1) :
        VAL b IS 0.5(REAL32) + (0.5(REAL32) * c2) :
        VAL c IS 0.5(REAL32) + (0.5(REAL32) * c3) :
        SEQ
          SEQ k = 0 FOR 12
            VAL deep IS (REAL32 ROUND k) / 11.0(REAL32) :
            VAL ray IS (((1.0(REAL32) - deep) * 0.9(REAL32)) + 0.06(REAL32)) * (a * a) :
            SEQ
              mix (water.colours[lev], deep, rgb)
              SEQ i = 0 FOR 3
                light[time][((((k * 8) + j) * 3) + i)] :=
                  part (rgb[i] + (ray * (REAL32 ROUND light.colour[kind][i])))
          SEQ k = 0 FOR 2
            SEQ
              mix ([caustic.dark[kind][k], caustic.light[kind][k]], b * b, rgb)
              SEQ i = 0 FOR 3
                light[time][(((moving.water + (k * 8)) + j) * 3) + i] := part (rgb[i])
          mix ([glitter.dark[kind], glitter.light], c, rgb)
          SEQ i = 0 FOR 3
            light[time][(((moving.water + 16) + j) * 3) + i] := part (rgb[i])
    --}}}
    light.now := 0
    light.part := 0
    daylight := 64
    era := 0
    era.tint := tints.of.time
    SEQ i = 0 FOR 3
      VAL cream IS [63, 61, 48] :
      SEQ
        shown.daylight[i] := 64
        dac.bytes[(c.text * 3) + i] := BYTE cream[i]
    [dac.bytes FROM 3 * c.water FOR 3 * moving.water] := [light[0] FROM 0 FOR 3 * moving.water]
    [dac.bytes FROM 3 * c.caustic FOR 48] := [light[0] FROM 3 * moving.water FOR 48]
    [dac.bytes FROM 3 * c.glitter FOR 24] := [light[0] FROM (3 * moving.water) + 48 FOR 24]
    IF
      lev = cave
        --{{{  the figures have other numbers there
        SEQ
          SEQ n = 0 FOR 8
            VAL t IS (REAL32 ROUND n) / 7.0(REAL32) :
            SEQ
              mix (violet.colours, t, rgb)
              put (red.first[cave] + n)
              mix (crystal.colours, t, rgb)
              put (gate.first[cave] + n)
          SEQ n = 0 FOR 2
            SEQ i = 0 FOR 3
              dac.bytes[((foam[cave] + n) * 3) + i] := BYTE foam.colours[n][i]
          SEQ n = 0 FOR 4
            SEQ i = 0 FOR 3
              dac.bytes[((fish.first[cave] + n) * 3) + i] := BYTE fish.colours[n][i]
        --}}}
      lev = machine
        --{{{  shadows instead of jellyfish, and the water around the cores
        SEQ
          ramp ([[1, 1, 4], [12, 6, 26], [40, 26, 60]], c.coral, 8, all)
          SEQ n = 0 FOR cores
            core.level[n] := 0
          SEQ j = 0 FOR cores.y
            VAL below IS REAL32 ROUND ((core.y0 + (j * core.dy)) - surface[machine]) :
            VAL deep IS SQRT (below / (REAL32 ROUND (world.y - surface[machine]))) :
            SEQ
              mix (water.colours[machine], deep * 0.95(REAL32), rgb)
              SEQ i = 0 FOR 3
                core.water[j][i] := INT ROUND rgb[i]
        --}}}
      TRUE
        SKIP
    full.bytes := dac.bytes
:
--}}}
--{{{  PROC move.light
PROC move.light ()
  -- three calls for one step, so each packet is small
  --{{{  PROC shine
  PROC shine (VAL INT first, VAL []BYTE bytes)
    IF
      era > 0
        --{{{  each time has its own light
        VAL tint IS era.tint[era] :
        VAL r IS (tint[0] * daylight) >> 6 :
        VAL g IS (tint[1] * daylight) >> 6 :
        VAL b IS (tint[2] * daylight) >> 6 :
        SEQ i = 0 FOR (SIZE bytes) / 3
          VAL k IS i * 3 :
          [3]BYTE to IS [dac.bytes FROM (3 * first) + k FOR 3] :
          SEQ
            to[0] := BYTE (((INT bytes[k]) * r) >> 6)
            to[1] := BYTE (((INT bytes[k + 1]) * g) >> 6)
            to[2] := BYTE (((INT bytes[k + 2]) * b) >> 6)
        --}}}
      daylight = 64
        [dac.bytes FROM 3 * first FOR SIZE bytes] := bytes
      TRUE
        --{{{  four at a time, no colour is above 63
        VAL whole IS (SIZE bytes) /\ (~ 3) :
        SEQ
          SEQ i = 0 FOR whole / 4
            INT w :
            SEQ
              [4]BYTE four RETYPES w :
              four := [bytes FROM i * 4 FOR 4]
              w := ((((w /\ #00FF00FF) * daylight) >> 6) /\ #00FF00FF) \/
                   (((((w >> 8) /\ #00FF00FF) * daylight) << 2) /\ #FF00FF00)
              [4]BYTE four RETYPES w :
              [dac.bytes FROM (3 * first) + (i * 4) FOR 4] := four
          SEQ i = whole FOR (SIZE bytes) - whole
            dac.bytes[(3 * first) + i] := BYTE (((INT bytes[i]) * daylight) >> 6)
        --}}}
  :
  --}}}
  --{{{  PROC still
  PROC still (VAL INT part, first, number, VAL BOOL send)
    -- colours that do not move, only if the daylight has changed
    IF
      shown.daylight[part] = daylight
        SKIP
      TRUE
        SEQ
          shine (first, [full.bytes FROM 3 * first FOR 3 * number])
          IF
            send
              send.colours (first, number)
            TRUE
              SKIP
          shown.daylight[part] := daylight
  :
  --}}}
  --{{{  PROC glow
  PROC glow (VAL INT part, from, number, first)
    -- the own colours of these cores. part 0: window, 1: the glow
    SEQ
      SEQ k = 0 FOR number
        VAL n IS from + k :
        VAL row IS n / cores.x :
        SEQ i = 0 FOR 3
          INT off, on :
          SEQ
            on := core.colours[part][row][i]
            IF
              part = 1
                off := (core.water[row][i] * era.tint[3][i]) / 64
              TRUE
                off := core.asleep[INT (n > 0)][i]
            off := off + (((on - off) * core.level[n]) / 64)
            dac.bytes[(3 * (first + k)) + i] := BYTE ((off * daylight) / 64)
      send.colours (first, number)
  :
  --}}}
  CASE light.part
    0
      SEQ
        light.now := (light.now + 1) \ times
        shine (c.water, [light[light.now] FROM 0 FOR 144])
        send.colours (c.water, 48)
        still (0, c.sand, 88, TRUE)
        IF
          lev = machine
            glow (0, 0, cores, c.window)
          TRUE
            SKIP
        light.part := 1
    1
      SEQ
        shine (c.water + 48, [light[light.now] FROM 144 FOR 144])
        send.colours (c.water + 48, 48)
        IF
          shown.daylight[1] = daylight
            SKIP
          TRUE
            SEQ
              shine (1, [full.bytes FROM 3 FOR 39])
              send.colours (1, 13)
        still (1, c.sky, 26, TRUE)
        IF
          lev = machine
            glow (1, 0, 26, c.glow)
          TRUE
            SKIP
        light.part := 2
    ELSE
      SEQ
        shine (c.caustic, [light[light.now] FROM 3 * moving.water FOR 48])
        shine (c.glitter, [light[light.now] FROM (3 * moving.water) + 48 FOR 24])
        still (2, c.foam, 6, FALSE)
        send.colours (c.caustic, 30)
        IF
          lev = machine
            glow (1, 26, 2, c.weed)
          TRUE
            SKIP
        light.part := 0
:
--}}}
