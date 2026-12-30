-- NOISE.INC - noise and sine, from these the workers make sky, water and rocks

[256]INT shuffled :
[256]REAL32 height :

--{{{  PROC start.noise
PROC start.noise ()
  -- the same in all transputers
  INT dice, k, keep :
  SEQ
    SEQ i = 0 FOR 256
      shuffled[i] := i
    dice := 4711
    SEQ i = 0 FOR 255
      SEQ
        dice := ((dice * 1309) + 13849) /\ #FFFF
        k := (255 - i)
        VAL other IS (dice >> 3) \ (k + 1) :
        SEQ
          keep := shuffled[k]
          shuffled[k] := shuffled[other]
          shuffled[other] := keep
    SEQ i = 0 FOR 256
      height[i] := (REAL32 ROUND shuffled[(i * 7) /\ 255]) / 255.0(REAL32)
:
--}}}
--{{{  REAL32 FUNCTION noise
REAL32 FUNCTION noise (VAL REAL32 x, y)
  -- 0 .. 1, x and y must not be negative
  REAL32 result :
  VALOF
    INT ix, iy, a, b :
    REAL32 u, v, top, bottom :
    SEQ
      ix := INT TRUNC x
      iy := INT TRUNC y
      u := x - (REAL32 ROUND ix)
      v := y - (REAL32 ROUND iy)
      u := (u * u) * (3.0(REAL32) - (u + u))
      v := (v * v) * (3.0(REAL32) - (v + v))
      a := shuffled[ix /\ 255] + iy
      b := shuffled[(ix + 1) /\ 255] + iy
      VAL a0 IS height[shuffled[a /\ 255]] :
      VAL b0 IS height[shuffled[b /\ 255]] :
      VAL a1 IS height[shuffled[(a + 1) /\ 255]] :
      VAL b1 IS height[shuffled[(b + 1) /\ 255]] :
      SEQ
        top := a0 + ((b0 - a0) * u)
        bottom := a1 + ((b1 - a1) * u)
        result := top + ((bottom - top) * v)
    RESULT result
:
--}}}
--{{{  REAL32 FUNCTION wave
REAL32 FUNCTION wave (VAL REAL32 x, VAL INT k)
  -- noise along a line, k: which one
  REAL32 result :
  VALOF
    INT ix :
    REAL32 u :
    SEQ
      ix := INT TRUNC x
      u := x - (REAL32 ROUND ix)
      u := (u * u) * (3.0(REAL32) - (u + u))
      VAL a IS height[shuffled[(shuffled[ix /\ 255] + k) /\ 255]] :
      VAL b IS height[shuffled[(shuffled[(ix + 1) /\ 255] + k) /\ 255]] :
      result := a + ((b - a) * u)
    RESULT result
:
--}}}
