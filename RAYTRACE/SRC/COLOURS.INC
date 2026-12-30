-- COLOURS.INC - colours of sky and floor as tables, and from true colours to the palette
-- needs PROTOCOL.INC and PALETTE.INC
--
-- Colours of the scene go from 0 to 240. Three of them fit into one word: red << 20,
-- green << 10, blue. So four words can be added without an overflow.

VAL REAL32 full IS 240.0(REAL32) :

--{{{  direction of the sun
VAL REAL32 sun.x IS -0.45007(REAL32) :
VAL REAL32 sun.y IS  0.75013(REAL32) :
VAL REAL32 sun.z IS -0.48418(REAL32) :
--}}}
--{{{  sizes of the tables
VAL sky.steps   IS 128 :             -- height of the direction * 128
VAL floor.steps IS 512 :             -- height of the ray / distance on the floor * 1024
VAL far.steps   IS 5 :               -- below this it is only haze
VAL far.part    IS 0.0052(REAL32) :
--}}}

--{{{  PROC pack
PROC pack (VAL REAL32 red, green, blue, INT word)
  -- three colours into one word
  INT r, g, b :
  SEQ
    r := INT ROUND red
    g := INT ROUND green
    b := INT ROUND blue
    IF
      r > 240
        r := 240
      r < 0
        r := 0
      TRUE
        SKIP
    IF
      g > 240
        g := 240
      g < 0
        g := 0
      TRUE
        SKIP
    IF
      b > 240
        b := 240
      b < 0
        b := 0
      TRUE
        SKIP
    word := ((r << 20) \/ (g << 10)) \/ b
:
--}}}
--{{{  PROC make.sky
PROC make.sky ([sky.steps + 1][3]REAL32 sky, [sky.steps + 1]INT sky.word)
  -- blue above, nearly white at the horizon
  SEQ i = 0 FOR sky.steps + 1
    REAL32 h :
    SEQ
      h := 1.0(REAL32) - ((REAL32 ROUND i) / (REAL32 ROUND sky.steps))
      h := h * h
      h := h * h
      sky[i][0] := full * (0.16(REAL32) + (0.72(REAL32) * h))
      sky[i][1] := full * (0.36(REAL32) + (0.46(REAL32) * h))
      sky[i][2] := full * (0.78(REAL32) + (0.08(REAL32) * h))
      pack (sky[i][0], sky[i][1], sky[i][2], sky.word[i])
:
--}}}
--{{{  PROC make.floor
PROC make.floor (VAL [sky.steps + 1][3]REAL32 sky, VAL REAL32 lines,
                 [floor.steps][4]INT floor.word, [floor.steps]REAL32 gloss,
                 [floor.steps / 4][4][3]REAL32 floor)
  -- lines: height of the picture. The squares get paler with the distance, and that has to
  -- begin before they are smaller than a pixel. It hides the wrong patterns.
  -- Four colours for each step: dark and light square, then both in the shadow
  VAL light IS [ 1.0(REAL32),  0.95(REAL32), 0.86(REAL32)] :
  VAL dark  IS [0.28(REAL32),  0.42(REAL32), 0.35(REAL32)] :     -- contrast
  VAL paint IS [0.50(REAL32),  0.48(REAL32), 0.43(REAL32)] :
  VAL haze  IS [0.88(REAL32),  0.82(REAL32), 0.86(REAL32)] :
  VAL REAL32 mirror IS 0.22(REAL32) :
  VAL REAL32 one IS 1.0(REAL32) :
  SEQ i = 0 FOR floor.steps
    REAL32 away, fog, clear, contrast, small :
    INT height :
    [4][3]REAL32 c :
    SEQ
      away := 1024.0(REAL32) / ((REAL32 ROUND i) + 0.5(REAL32))
      fog := away / (away + 40.0(REAL32))
      clear := one - fog
      small := ((away * away) * 3.0(REAL32)) / (lines * 4.93(REAL32))
      contrast := one / (one + small)
      gloss[i] := mirror * clear
      height := (i * 27) >> 6                -- 3.4 is the usual height of the camera
      IF
        height > sky.steps
          height := sky.steps
        TRUE
          SKIP
      SEQ k = 0 FOR 3
        REAL32 a, b, rest :
        SEQ
          a := paint[k] - (dark[k] * contrast)
          b := (0.5(REAL32) + (0.42(REAL32) * contrast)) * light[k]
          a := (a * (one - mirror)) * (clear * full)
          b := (b * (one - mirror)) * (clear * full)
          rest := (sky[height][k] * gloss[i]) + ((haze[k] * fog) * full)
          c[0][k] := a + rest
          c[1][k] := b + rest
          c[2][k] := (a * 0.38(REAL32)) + rest
          c[3][k] := (b * 0.38(REAL32)) + rest
      SEQ n = 0 FOR 4
        pack (c[n][0], c[n][1], c[n][2], floor.word[i][n])
      IF
        (i /\ 3) = 2
          floor[i >> 2] := c
        TRUE
          SKIP
:
--}}}
