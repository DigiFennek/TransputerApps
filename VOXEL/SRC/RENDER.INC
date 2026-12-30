-- RENDER.INC - renders some tiles of the picture
-- needs VOXEL.INC, TBTILES.INC and TERRAIN.INC
--
-- All colours come from one table, the inner loops only add and look up.

--{{{  PROC renderer
PROC renderer (VAL INT id, workers, CHAN OF PARAMS in, CHAN OF TILES out)

  --{{{  constants
  VAL max.steps IS 120 :
  VAL far       IS 110 * 256 :       -- view distance, 1/256 cells
  VAL lod       IS 40 * 256 :        -- no interpolation beyond this distance
  VAL big       IS 1 << 30 :
  VAL sun.up    IS 24 :              -- height of the sun above the horizon
  VAL sky.rows  IS 320 :
  VAL ground.rows IS 186 :           -- the instruments cover the rest
  -- colour table: [surface][mist][level][row AND 1][column AND 1]
  VAL mists     IS 18 :
  VAL levels    IS 33 :
  VAL mist.size IS levels * 4 :
  VAL ramp.size IS mists * mist.size :
  VAL grass     IS 0 :
  VAL rock      IS 1 :
  VAL sand      IS 2 :
  VAL snow      IS 3 :
  VAL water     IS 4 :
  VAL air       IS surfaces * ramp.size :      -- 256 levels of the sky follow
  --}}}
  [map.size * map.size]BYTE map :
  [(surfaces * ramp.size) + (256 * 4)]BYTE colour :
  [max.steps]INT z, scale, fog :
  [sky.rows]INT sky, cloud :
  [map.size]INT ramp.of, ambient :   -- surface for each height
  [n.params]INT p :
  [max.tile]BYTE tile :
  INT steps :
  INT wide, tiles, number :          -- bytes in a row of a tile, number of tiles

  --{{{  PROC init.tables
  PROC init.tables ()
    INT d :
    SEQ
      --{{{  distances of the samples along a ray
      steps := 0
      d := 256
      WHILE (d < far) AND (steps < max.steps)
        SEQ
          z[steps] := d
          -- (height / 16) / 9 * focus * 65536 / (d / 256)
          scale[steps] := (((focus * 65536) / (16 * 9)) / d) * 256
          fog[steps] := ((((d / 256) * (d / 256)) * 17) / (110 * 110)) * mist.size
          d := d + ((d / 30) + 30)
          steps := steps + 1
      --}}}
      --{{{  sky: 0 = yellow, 16 = red, 32 = blue; distance of the clouds
      SEQ e = 0 FOR sky.rows
        SEQ
          IF
            e < 24
              sky[e] := (e * 128) / 24
            e < 88
              sky[e] := 128 + (((e - 24) * 127) / 64)
            TRUE
              sky[e] := 255
          cloud[e] := (22 * (256 * 64)) / (e + 6)
      --}}}
      --{{{  surfaces
      SEQ h = 0 FOR map.size
        IF
          h < (sea + 5)
            SEQ
              ramp.of[h] := sand * ramp.size
              ambient[h] := 22
          h < 158
            SEQ
              ramp.of[h] := grass * ramp.size
              ambient[h] := 14
          h < 190
            SEQ
              ramp.of[h] := rock * ramp.size
              ambient[h] := 13
          TRUE
            SEQ
              ramp.of[h] := snow * ramp.size
              ambient[h] := 18
      --}}}
      --{{{  colours: ordered dithering between neighbouring colours of the palette
      VAL order IS [0, 2, 3, 1] :
      SEQ d2 = 0 FOR 4
        VAL t IS order[d2] :
        VAL u IS order[3 - d2] :
        SEQ
          SEQ m = 0 FOR mists
            VAL mist IS (((m * ((mist.colours - 1) * 4)) / (mists - 1)) + u) >> 2 :
            SEQ l = 0 FOR levels
              VAL light IS (((l * ((light.colours - 1) * 4)) / (levels - 1)) + t) >> 2 :
              VAL c IS sky.colours + ((mist * light.colours) + light) :
              SEQ s = 0 FOR surfaces
                colour[((s * ramp.size) + (m * mist.size)) + ((l * 4) + d2)] :=
                  BYTE (c + (s * (mist.colours * light.colours)))
          SEQ l = 0 FOR 256
            colour[air + ((l * 4) + d2)] := BYTE ((((l * ((sky.colours - 1) * 4)) / 255) + t) >> 2)
      --}}}
  :
  --}}}

  --{{{  PROC fill
  PROC fill ([]BYTE t, VAL INT first, count, column, shade)
    -- count pixels downwards, two at a time: even and odd rows have different colours
    VAL down IS wide :               -- a local copy is faster
    VAL odd  IS (first /\ 1) << 1 :
    VAL BYTE c0 IS colour[shade + odd] :
    INT j :
    SEQ
      j := (first * down) + column
      IF
        count = 1
          t[j] := c0
        TRUE
          VAL BYTE c1 IS colour[shade + (2 - odd)] :
          SEQ
            SEQ i = 0 FOR count >> 1
              SEQ
                t[j] := c0
                t[j + down] := c1
                j := j + (down << 1)
            IF
              (count /\ 1) <> 0
                t[j] := c0
              TRUE
                SKIP
  :
  --}}}

  --{{{  PROC ray
  PROC ray ([]BYTE t, VAL INT c, column, half)
    -- c: screen column 0 .. 319, half: 0 for even pixels, 1 for odd pixels
    VAL offset  IS c - (cols / 2) :
    VAL dx      IS p[p.fx] - ((p[p.fy] * offset) / focus) :
    VAL dy      IS p[p.fy] + ((p[p.fx] * offset) / focus) :
    VAL horizon IS (p[p.horizon] - (((p[p.slope] * offset) + big) / 1024)) + (big / 1024) :
    VAL sun.x   IS c - p[p.sun] :
    VAL px      IS p[p.x] :
    VAL py      IS p[p.y] :
    VAL height  IS p[p.height] :
    VAL time    IS p[p.time] :
    VAL shift   IS p[p.shift] :
    INT top, k, glitter :
    SEQ
      --{{{  landscape, from near to far
      IF
        sun.x < 0
          glitter := 26 + (sun.x / 3)
        TRUE
          glitter := 26 - (sun.x / 3)
      IF
        glitter < 3
          glitter := 3
        TRUE
          SKIP
      top := ground.rows >> shift
      k := 0
      WHILE (k < steps) AND (top > 0)
        INT h, light, r :
        SEQ
          VAL dist IS z[k] :
          VAL x    IS px PLUS (dx TIMES dist) :
          VAL y    IS py PLUS (dy TIMES dist) :
          VAL row  IS (y >> 8) /\ #FF00 :
          VAL ix   IS (x >> 16) /\ #FF :
          VAL h00  IS INT map[row \/ ix] :
          SEQ
            --{{{  height and light
            IF
              dist < lod
                VAL ix1  IS (ix + 1) /\ #FF :
                VAL row1 IS (row + 256) /\ #FF00 :
                VAL h01  IS INT map[row1 \/ ix] :
                VAL d0   IS (INT map[row \/ ix1]) - h00 :
                VAL d1   IS (INT map[row1 \/ ix1]) - h01 :
                VAL u    IS (x >> 12) /\ 15 :
                VAL v    IS (y >> 12) /\ 15 :
                VAL a    IS (h00 << 4) + (d0 TIMES u) :
                VAL b    IS (h01 << 4) + (d1 TIMES u) :
                SEQ
                  h := a + ((((b - a) TIMES v) + big) >> 4)
                  h := h - (big >> 4)
                  -- the pattern on the ground shows the speed
                  light := ((((x >> 14) >< (y >> 14)) /\ 3) - 1) - (d0 + ((((d1 - d0) TIMES v) + big) >> 4))
                  light := light + (big >> 4)
              TRUE
                SEQ
                  h := h00 << 4
                  light := h00 - (INT map[row \/ ((ix + 1) /\ #FF)])
            --}}}
            r := (((height - h) TIMES scale[k]) + big) >> 16
            r := (horizon + r) - (big >> 16)
            IF
              r < 0
                r := 0
              TRUE
                r := r >> shift
            IF
              r < top
                INT shade :
                SEQ
                  --{{{  surface
                  IF
                    h <= ((sea << 4) + 2)
                      -- water: waves reflect the sun
                      VAL wave IS ((((x >> 13) >< (y >> 12)) TIMES 73) PLUS (time TIMES 5)) /\ 15 :
                      SEQ
                        light := (glitter TIMES wave) >> 4
                        shade := water * ramp.size
                    TRUE
                      VAL i IS h >> 4 :
                      SEQ
                        light := light + ambient[i]
                        shade := ramp.of[i]
                  IF
                    light < 0
                      light := 0
                    light > (levels - 1)
                      light := levels - 1
                    TRUE
                      SKIP
                  --}}}
                  fill (t, r, top - r, column, (shade + fog[k]) + ((light << 2) + half))
                  top := r
              TRUE
                SKIP
          k := k + 1
      --}}}
      --{{{  sky above, one sample for two rows of 200
      VAL cx0 IS (px >> 9) PLUS time :
      VAL cy0 IS py >> 9 :
      INT e, r, level :
      SEQ
        r := 0
        WHILE r < top
          SEQ
            e := horizon - (r << shift)
            IF
              e < 0
                e := 0
              e >= sky.rows
                e := sky.rows - 1
              TRUE
                SKIP
            level := sky[e]
            --{{{  clouds: the landscape again, seen from below
            IF
              e > 5
                VAL d  IS cloud[e] :
                VAL cx IS cx0 PLUS ((dx TIMES d) >> 11) :
                VAL cy IS cy0 PLUS ((dy TIMES d) >> 11) :
                VAL n  IS INT map[((cy << 5) /\ #FF00) \/ ((cx >> 4) /\ #FF)] :
                IF
                  n > 120
                    SEQ
                      level := level - ((n - 120) << 1)
                      IF
                        level < 16
                          level := 16
                        TRUE
                          SKIP
                  TRUE
                    SKIP
              TRUE
                SKIP
            --}}}
            --{{{  sun
            IF
              (sun.x > (-60)) AND (sun.x < 60) AND (e < 90)
                VAL dist IS (sun.x * sun.x) + ((e - sun.up) * (e - sun.up)) :
                IF
                  dist < 170
                    level := 0
                  dist < 2600
                    level := (level * dist) / 2600
                  TRUE
                    SKIP
              TRUE
                SKIP
            --}}}
            IF
              (shift = 0) AND ((r + 1) < top)
                SEQ
                  fill (t, r, 2, column, air + ((level << 2) + half))
                  r := r + 2
              TRUE
                SEQ
                  fill (t, r, 1, column, air + ((level << 2) + half))
                  r := r + 1
      --}}}
  :
  --}}}

  SEQ
    make.map (map)
    init.tables ()
    SEQ i = 0 FOR max.tile
      tile[i] := BYTE hud.back
    tb.cut (row.bytes, max.wide, workers, wide, tiles)
    WHILE TRUE
      SEQ
        in ? p
        VAL half.size IS (max.rows >> p[p.shift]) * wide :
        SEQ
          number := id
          WHILE number < tiles
            SEQ
              SEQ half = 0 FOR 2
                []BYTE t IS [tile FROM half * half.size FOR half.size] :
                SEQ
                  SEQ b = 0 FOR wide
                    VAL c IS ((number * wide) + b) * 4 :
                    IF
                      c < cols
                        ray (t, (c + 1) + (half * 2), b, half)
                      TRUE
                        SKIP
                  IF
                    (p[p.flags] /\ 1) <> 0
                      -- show who has rendered this tile
                      SEQ i = 0 FOR 3 * wide
                        t[i] := BYTE (hud.mark + (id \ 3))
                    TRUE
                      SKIP
              out ! number; (2 * half.size)::tile
              number := number + workers
:
--}}}
