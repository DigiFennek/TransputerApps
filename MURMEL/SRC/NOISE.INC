-- NOISE.INC - chance that is always the same, and the last step to the palette

[256]INT chance :                    -- the numbers 0 .. 255 in disorder
[256]REAL32 chance.real :            -- the same, 0 .. 1

--{{{  PROC make.noise
PROC make.noise ()
  INT seed, j, t :
  SEQ
    seed := 12345
    SEQ i = 0 FOR 256
      chance[i] := i
    SEQ k = 0 FOR 255
      VAL i IS 255 - k :
      SEQ
        seed := (seed TIMES 1664525) PLUS 1013904223
        j := (seed >> 12) \ (i + 1)
        t := chance[i]
        chance[i] := chance[j]
        chance[j] := t
    SEQ i = 0 FOR 256
      chance.real[i] := (REAL32 ROUND chance[i]) / 255.0(REAL32)
:
--}}}
--{{{  hills for a tile
-- Noise is made of soft hills, 0 .. 1. Everything that depends only on the column or only on
-- the line is calculated once for each tile
VAL hills IS 3 :                     -- three sizes of hills
[hills][tile.x][2]INT col.at :       -- number of the hill on the left and on the right
[hills][tile.x]REAL32 col.part :     -- how much of the right one
[hills][tile.y]INT line.at :
[hills][tile.y]REAL32 line.part :
--}}}
--{{{  PROC make.hills
PROC make.hills (VAL INT n, VAL REAL32 x, y, step)
  -- hills number n for the tile that begins at (x, y), step: from one pixel to the next
  REAL32 at, a :
  INT i :
  SEQ
    at := x
    SEQ k = 0 FOR tile.x
      SEQ
        i := INT TRUNC at
        a := at - (REAL32 TRUNC i)
        col.at[n][k][0] := chance[i /\ 255]
        col.at[n][k][1] := chance[(i + 1) /\ 255]
        col.part[n][k] := (a * a) * (3.0(REAL32) - (a + a))
        at := at + step
    at := y
    SEQ k = 0 FOR tile.y
      SEQ
        i := INT TRUNC at
        a := at - (REAL32 TRUNC i)
        line.at[n][k] := i
        line.part[n][k] := (a * a) * (3.0(REAL32) - (a + a))
        at := at + step
:
--}}}
--{{{  PROC noise
PROC noise (VAL INT n, x, y, REAL32 value)
  -- at this pixel of the tile
  VAL [2]INT c IS col.at[n][x] :
  VAL left IS c[0] + line.at[n][y] :
  VAL right IS c[1] + line.at[n][y] :
  VAL REAL32 a IS col.part[n][x] :
  REAL32 p, r :
  SEQ
    p := chance.real[left /\ 255]
    p := p + ((chance.real[right /\ 255] - p) * a)
    r := chance.real[(left + 1) /\ 255]
    r := r + ((chance.real[(right + 1) /\ 255] - r) * a)
    value := p + ((r - p) * line.part[n][y])
:
--}}}
--{{{  PROC put.colour
PROC put.colour (VAL [fine.size]BYTE fine, VAL REAL32 red, green, blue, dot, BYTE pixel)
  -- red, green, blue: 0 .. 31. dot: from the pattern. The FPU rounds to the nearest number
  REAL32 r.real, g.real, b.real :
  INT r, g, b :
  SEQ
    r.real := red + dot
    g.real := green + dot
    b.real := blue + dot
    ASM
      LDLP r.real
      FPLDNLSN
      FPINT
      LDLP r
      FPSTNLI32
      LDLP g.real
      FPLDNLSN
      FPINT
      LDLP g
      FPSTNLI32
      LDLP b.real
      FPLDNLSN
      FPINT
      LDLP b
      FPSTNLI32
    IF
      r > 31
        r := 31
      TRUE
        SKIP
    IF
      g > 31
        g := 31
      TRUE
        SKIP
    IF
      b > 31
        b := 31
      TRUE
        SKIP
    pixel := fine[(r << 10) \/ ((g << 5) \/ b)]
:
--}}}
