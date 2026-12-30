-- WORLD.INC - shape of the landscape, the same on all transputers. Units: metres
-- X points to the east, Y up, Z to the north

VAL noise.size IS 64 :
VAL grid.size  IS 21 :               -- corners, 20 x 20 fields
VAL grid.step  IS 800 :

VAL runway.wide IS 24 :              -- half of the width
VAL runway.long IS 750 :             -- half of the length

--{{{  temple: on a hill to the right of the runway
VAL hill.x      IS 330 :
VAL hill.z      IS 1250 :
VAL hill.high   IS 36 :
VAL hill.top    IS 62 :              -- radius
VAL hill.foot   IS 150 :
VAL temple.scale IS 100 :            -- 1000 units of TEMPEL are 10 metres
VAL temple.x    IS hill.x - 30 :     -- corner
VAL temple.z    IS hill.z - 45 :
--}}}

--{{{  PROC make.noise
PROC make.noise ([]BYTE noise)
  -- midpoint displacement, wraps around
  INT seed, step, amplitude :

  INT FUNCTION at (VAL INT x, y) IS INT noise[((y /\ 63) << 6) + (x /\ 63)] :

  PROC set.point (VAL INT x, y, sum)
    INT h :
    SEQ
      seed := (seed TIMES 1103515245) PLUS 12345
      h := (sum / 4) + (((((seed >> 16) /\ #FF) - 128) * amplitude) / 128)
      IF
        h < 0
          h := 0
        h > 255
          h := 255
        TRUE
          SKIP
      noise[((y /\ 63) << 6) + (x /\ 63)] := BYTE h
  :

  SEQ
    seed := 1291
    step := 16
    amplitude := 110
    SEQ y = 0 FOR 4
      SEQ x = 0 FOR 4
        set.point (x * 16, y * 16, 512)
    amplitude := 80
    WHILE step > 1
      INT half, sum :
      SEQ
        half := step / 2
        SEQ y = 0 FOR noise.size / step
          SEQ x = 0 FOR noise.size / step
            VAL xx IS x * step :
            VAL yy IS y * step :
            SEQ
              sum := (at (xx, yy) + at (xx + step, yy)) +
                     (at (xx, yy + step) + at (xx + step, yy + step))
              set.point (xx + half, yy + half, sum)
        SEQ y = 0 FOR noise.size / step
          SEQ x = 0 FOR noise.size / step
            VAL xx IS x * step :
            VAL yy IS y * step :
            SEQ
              sum := (at (xx, yy) + at (xx + step, yy)) +
                     (at (xx + half, yy - half) + at (xx + half, yy + half))
              set.point (xx + half, yy, sum)
              sum := (at (xx, yy) + at (xx, yy + step)) +
                     (at (xx - half, yy + half) + at (xx + half, yy + half))
              set.point (xx, yy + half, sum)
        step := half
        amplitude := (amplitude * 5) / 8
:
--}}}
--{{{  PROC make.mountains
PROC make.mountains (VAL []BYTE noise, [grid.size][grid.size]INT height)
  -- a flat valley from south to north, the Alps all around. height[z][x]
  SEQ j = 0 FOR grid.size
    SEQ i = 0 FOR grid.size
      INT x, z, d :
      SEQ
        x := (i - (grid.size / 2)) * grid.step
        z := (j - (grid.size / 2)) * grid.step
        IF
          x < 0
            x := (-x) - 400
          TRUE
            x := x - 800
        IF
          z < 0
            z := (-z) - 3600
          TRUE
            z := z - 4800
        IF
          x > z
            d := x
          TRUE
            d := z
        IF
          d <= 400
            height[j][i] := 0
          TRUE
            VAL n IS INT noise[(((j * 11) /\ 63) << 6) + ((i * 7) /\ 63)] :
            SEQ
              d := (d * (28 + n)) / 640
              IF
                d > 1900
                  height[j][i] := 1900
                TRUE
                  height[j][i] := d
:
--}}}
