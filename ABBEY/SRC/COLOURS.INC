-- COLOURS.INC - makes the palette, needs SCREEN.INC. The torches flicker only by colours

VAL cold  IS [[0, 0, 0], [3, 4, 9], [9, 12, 21], [19, 24, 35], [32, 38, 48], [47, 52, 58]] :
VAL glow  IS [[1, 0, 0], [11, 5, 3], [25, 13, 6], [41, 25, 12], [54, 39, 21], [63, 54, 36]] :
VAL night IS [[5, 7, 22], [10, 14, 33], [18, 26, 46], [30, 40, 54]] :
VAL iron  IS [[5, 5, 8], [14, 15, 20], [28, 30, 36], [48, 50, 54]] :
VAL cloth IS [[18, 2, 4], [36, 5, 7], [52, 10, 10], [61, 24, 18]] :
VAL day   IS [[63, 63, 60], [60, 61, 63], [46, 54, 63], [30, 40, 58]] :
VAL novice.colours IS [[0, 0, 0], [3, 2, 4], [23, 14, 4], [35, 23, 6], [47, 33, 10], [57, 45, 20],
                       [37, 23, 15], [52, 36, 25], [60, 47, 36], [10, 6, 4], [20, 12, 7],
                       [9, 11, 15], [15, 19, 24], [23, 27, 33], [11, 7, 5], [21, 13, 9]] :
VAL guard.colours  IS [[0, 0, 0], [2, 2, 4], [9, 7, 13], [15, 12, 21], [22, 18, 30], [31, 26, 41],
                       [33, 21, 15], [47, 33, 25], [56, 44, 35], [22, 4, 6], [36, 8, 9],
                       [11, 10, 11], [17, 16, 17], [25, 24, 25], [7, 6, 7], [14, 13, 14]] :
VAL fire.colours IS [[63, 60, 40], [63, 52, 20], [62, 38, 8], [40, 14, 3]] :
[768]BYTE full.bytes :               -- the colours without fading
INT fade :                           -- 0 dark .. 64
INT shown.fade :
INT dice :

--{{{  PROC random
PROC random (VAL INT n, INT result)
  -- 0 .. n - 1
  SEQ
    dice := ((dice * 1309) + 13849) /\ #FFFF
    result := (dice >> 4) \ n
:
--}}}
--{{{  PROC ramp
PROC ramp (VAL [][3]INT points, VAL INT first, number, warm)
  -- warm: 0 .. 7, mixes with the light of the torches
  VAL pieces IS (SIZE points) - 1 :
  SEQ n = 0 FOR number
    VAL at IS (n * (pieces * 64)) / (number - 1) :
    INT k :
    SEQ
      k := at / 64
      IF
        k >= pieces
          k := pieces - 1
        TRUE
          SKIP
      VAL t IS at - (k * 64) :
      SEQ i = 0 FOR 3
        INT v, w :
        SEQ
          v := (points[k][i] * (64 - t)) + (points[k + 1][i] * t)
          IF
            warm > 0
              SEQ
                w := (glow[k][i] * (64 - t)) + (glow[k + 1][i] * t)
                v := ((v * (7 - warm)) + (w * warm)) / 7
            TRUE
              SKIP
          full.bytes[((first + n) * 3) + i] := BYTE (v / 64)
:
--}}}
--{{{  PROC start.colours
PROC start.colours ()
  SEQ
    SEQ i = 0 FOR 768
      full.bytes[i] := 0(BYTE)
    SEQ w = 0 FOR 8
      ramp (cold, c.stone + (w * 16), 16, w)
    SEQ i = 0 FOR 16
      SEQ k = 0 FOR 3
        SEQ
          full.bytes[((c.novice + i) * 3) + k] := BYTE novice.colours[i][k]
          full.bytes[((c.guard + i) * 3) + k] := BYTE guard.colours[i][k]
    ramp (night, c.sky, 8, 0)
    ramp (iron, c.metal, 6, 0)
    ramp (cloth, c.scarf, 4, 0)
    ramp (day, c.gate.of.light, 8, 0)
    ramp ([[63, 62, 54], [32, 34, 44], [4, 5, 10], [63, 52, 24]], c.text, 4, 0)
    SEQ k = 0 FOR 3
      SEQ
        full.bytes[(c.moon * 3) + k] := 61(BYTE)
        full.bytes[(c.star * 3) + k] := 48(BYTE)
    dac.bytes := full.bytes
    dice := 4711
    fade := 64
    shown.fade := 64
:
--}}}
--{{{  PROC flicker
PROC flicker ()
  -- the light of the torches, and fading
  VAL first IS c.stone + 16 :
  VAL number IS (c.flame + 12) - first :
  INT level, r :
  SEQ
    random (14, r)
    level := 52 + r                          -- of 64
    --{{{  flames
    SEQ i = 0 FOR 12
      SEQ
        random (4, r)
        VAL h IS (i / 4) :
        VAL f IS fire.colours[h + (r / 3)] :
        SEQ k = 0 FOR 3
          full.bytes[((c.flame + i) * 3) + k] := BYTE f[k]
    --}}}
    IF
      fade = shown.fade
        SEQ
          SEQ i = first FOR number
            INT part :
            SEQ
              part := fade
              IF
                i < c.novice
                  -- the warmer the more
                  VAL w IS (i - c.stone) >> 4 :
                  part := (part * ((64 * (7 - w)) + (level * w))) / (7 * 64)
                TRUE
                  SKIP
              SEQ k = 0 FOR 3
                dac.bytes[(i * 3) + k] := BYTE (((INT full.bytes[(i * 3) + k]) * part) >> 6)
          send.colours (first, number)
      TRUE
        SEQ
          shown.fade := fade
          SEQ i = 0 FOR c.text * 3
            dac.bytes[i] := BYTE (((INT full.bytes[i]) * fade) >> 6)
          send.colours (0, c.text)
:
--}}}
