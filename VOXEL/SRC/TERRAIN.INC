-- TERRAIN.INC - every transputer calculates the same landscape by itself

--{{{  PROC make.map
PROC make.map ([]BYTE map)
  -- midpoint displacement, the map wraps around at all borders
  INT seed, step, half, amplitude, sum :

  --{{{  PROC set.point
  PROC set.point (VAL INT x, y, sum)
    -- sum: four neighbours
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
      map[((y /\ #FF) << 8) + (x /\ #FF)] := BYTE h
  :
  --}}}
  --{{{  INT FUNCTION at
  INT FUNCTION at (VAL INT x, y) IS INT map[((y /\ #FF) << 8) + (x /\ #FF)] :
  --}}}

  SEQ
    seed := 4711
    step := 64
    amplitude := 125
    SEQ y = 0 FOR 4
      SEQ x = 0 FOR 4
        set.point (x * step, y * step, 4 * 98)
    amplitude := 70
    WHILE step > 1
      SEQ
        half := step / 2
        SEQ y = 0 FOR map.size / step
          SEQ x = 0 FOR map.size / step
            VAL xx IS x * step :
            VAL yy IS y * step :
            SEQ
              sum := (at (xx, yy) + at (xx + step, yy)) +
                     (at (xx, yy + step) + at (xx + step, yy + step))
              set.point (xx + half, yy + half, sum)
        SEQ y = 0 FOR map.size / step
          SEQ x = 0 FOR map.size / step
            VAL xx IS x * step :
            VAL yy IS y * step :
            SEQ
              sum := (at (xx, yy) + at (xx + step, yy)) +
                     (at (xx + half, yy - half) + at (xx + half, yy + half))
              set.point (xx + half, yy, sum)
              SEQ
                sum := (at (xx, yy) + at (xx, yy + step)) +
                       (at (xx - half, yy + half) + at (xx + half, yy + half))
                set.point (xx, yy + half, sum)
        step := half
        amplitude := (amplitude * 9) / 16
    -- smooth, then flood everything below sea level
    SEQ i = 0 FOR 2
      SEQ y = 0 FOR map.size
        SEQ x = 0 FOR map.size
          map[(y << 8) + x] := BYTE (((at (x, y) * 4) + ((at (x + 1, y) + at (x - 1, y)) +
                                     (at (x, y + 1) + at (x, y - 1)))) >> 3)
    SEQ i = 0 FOR SIZE map
      IF
        (INT map[i]) < sea
          map[i] := BYTE sea
        TRUE
          SKIP
:
--}}}
