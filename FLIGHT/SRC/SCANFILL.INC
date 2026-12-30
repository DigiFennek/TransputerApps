-- SCANFILL.INC - renders some tiles: sky, ground, then all polygons
-- needs GRAPHICS.INC, WORLD.INC POLYFILL.INC and TBTILES.INC

--{{{  PROC scanfill
PROC scanfill (VAL INT id, workers, CHAN OF DOWN in, CHAN OF UP out)

  -- direction of the sun
  VAL REAL32 sun.x IS 0.26(REAL32) :
  VAL REAL32 sun.y IS 0.19(REAL32) :
  VAL REAL32 sun.z IS 0.95(REAL32) :

  [air + (256 * 4)]BYTE colour :
  [noise.size * noise.size]BYTE noise :
  [listSize]INT list :
  [max.tile]BYTE tile :
  [2 * max.wide][viewRows]INT depth :
  INT wide, tiles, half.tile :       -- bytes in a row of a tile, number of tiles
  INT first, number :                -- first column of the tile
  [cam.size]REAL32 view, next :
  INT used :

  --{{{  PROC init.colours
  PROC init.colours ()
    -- ordered dithering between neighbouring colours of the palette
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
  :
  --}}}
  --{{{  PROC backdrop
  PROC backdrop (VAL INT n, VAL REAL32 sun.column, sun.row, VAL BOOL sun.ahead)
    -- sky and ground in one column. A ray through each pixel, all in REAL32
    VAL odd IS n /\ 1 :
    VAL REAL32 focus IS view[cam.focus] :
    VAL REAL32 sx IS ((REAL32 ROUND ((first + n) - xCentre)) + 0.5(REAL32)) / focus :
    VAL REAL32 sy IS ((REAL32 ROUND yCentre) - 0.5(REAL32)) / focus :
    VAL REAL32 high IS view[cam.pos + Y] :
    VAL REAL32 du IS 1.0(REAL32) / focus :
    REAL32 dx, dy, dz, off :
    INT j :
    SEQ
      dx := (view[cam.fwd + X] + (view[cam.right + X] * sx)) + (view[cam.up + X] * sy)
      dy := (view[cam.fwd + Y] + (view[cam.right + Y] * sx)) + (view[cam.up + Y] * sy)
      dz := (view[cam.fwd + Z] + (view[cam.right + Z] * sx)) + (view[cam.up + Z] * sy)
      off := (REAL32 ROUND (first + n)) - sun.column
      off := off * off
      j := (odd * half.tile) + (n >> 1)
      SEQ r = 0 FOR viewRows
        INT shade :
        SEQ
          IF
            dy > 0.0(REAL32)
              --{{{  sky
              INT level :
              SEQ
                level := INT TRUNC (dy * 420.0(REAL32))
                --{{{  clouds
                IF
                  (dy > 0.03(REAL32)) AND (dy < 2.0(REAL32))
                    VAL REAL32 t IS 9.0(REAL32) / dy :
                    VAL u IS (INT TRUNC (dx * t)) PLUS (INT TRUNC (view[cam.pos + X] * 0.003(REAL32))) :
                    VAL v IS (INT TRUNC (dz * t)) PLUS (INT TRUNC (view[cam.time] * 0.3(REAL32))) :
                    VAL c IS INT noise[((v /\ 63) << 6) \/ (u /\ 63)] :
                    IF
                      c > 135
                        level := level - (c - 135)
                      TRUE
                        SKIP
                  TRUE
                    SKIP
                --}}}
                --{{{  sun
                IF
                  sun.ahead AND (off < 900.0(REAL32))
                    VAL REAL32 y IS (REAL32 ROUND r) - sun.row :
                    VAL REAL32 d IS off + (y * y) :
                    IF
                      d < 42.0(REAL32)
                        level := 0
                      d < 900.0(REAL32)
                        level := (level * (INT TRUNC d)) / 900
                      TRUE
                        SKIP
                  TRUE
                    SKIP
                --}}}
                IF
                  level < 0
                    level := 0
                  level > 255
                    level := 255
                  TRUE
                    SKIP
                shade := air + (level << 2)
              --}}}
            dy > (-0.004(REAL32))
              shade := (grass * ramp.size) + (((mists - 2) * mist.size) + (16 << 2))
            TRUE
              --{{{  ground: meadows with a pattern, so one can see the speed
              VAL REAL32 t IS high / (-dy) :
              INT mist, level :
              SEQ
                IF
                  t < 6000.0(REAL32)
                    VAL u IS INT TRUNC (view[cam.pos + X] + (dx * t)) :
                    VAL v IS INT TRUNC (view[cam.pos + Z] + (dz * t)) :
                    VAL a IS INT noise[((v << 2) /\ #FC0) \/ ((u >> 4) /\ 63)] :
                    VAL b IS INT noise[((v >> 1) /\ #FC0) \/ ((u >> 7) /\ 63)] :
                    SEQ
                      level := 6 + ((a >> 5) + (b >> 4))
                      mist := INT TRUNC (t * 0.0012(REAL32))
                  t < 13000.0(REAL32)
                    SEQ
                      level := 16
                      mist := INT TRUNC (t * 0.0012(REAL32))
                  TRUE
                    SEQ
                      level := 16
                      mist := mists - 2
                shade := (grass * ramp.size) + ((mist * mist.size) + (level << 2))
              --}}}
          tile[j] := colour[shade + (odd + ((r /\ 1) << 1))]
          j := j + wide
          dx := dx - (view[cam.up + X] * du)
          dy := dy - (view[cam.up + Y] * du)
          dz := dz - (view[cam.up + Z] * du)
  :
  --}}}
  --{{{  PROC draw
  PROC draw ()
    REAL32 column, row :
    BOOL ahead :
    INT at, size :
    SEQ
      --{{{  where is the sun
      VAL REAL32 focus IS view[cam.focus] :
      VAL REAL32 z IS ((view[cam.fwd] * sun.x) + (view[cam.fwd + 1] * sun.y)) + (view[cam.fwd + 2] * sun.z) :
      SEQ
        ahead := z > 0.2(REAL32)
        column := 0.0(REAL32)
        row := 0.0(REAL32)
        IF
          ahead
            SEQ
              column := (REAL32 ROUND xCentre) + ((focus / z) *
                (((view[cam.right] * sun.x) + (view[cam.right + 1] * sun.y)) + (view[cam.right + 2] * sun.z)))
              row := (REAL32 ROUND yCentre) - ((focus / z) *
                (((view[cam.up] * sun.x) + (view[cam.up + 1] * sun.y)) + (view[cam.up + 2] * sun.z)))
          TRUE
            SKIP
      --}}}
      SEQ n = 0 FOR 2 * wide
        IF
          (first + n) < xScreenWide
            SEQ
              backdrop (n, column, row, ahead)
              SEQ r = 0 FOR viewRows
                depth[n][r] := 0
          TRUE
            SKIP
      --{{{  polygons, sorted by layer
      at := 0
      WHILE at < used
        SEQ
          size := q.points + (list[at] /\ #FF)
          IF
            ((list[at + q.columns] /\ #FFFF) < (first + (2 * wide))) AND ((list[at + q.columns] >> 16) >= first)
              polyfill ([list FROM at FOR size], first, wide, colour, tile, depth)
            TRUE
              SKIP
          at := at + size
      --}}}
      IF
        view[cam.show] > 0.5(REAL32)
          -- show who has rendered this tile
          SEQ half = 0 FOR 2
            SEQ i = 0 FOR 2 * wide
              tile[(half * half.tile) + i] := BYTE (hud.red + (id \ 3))
        TRUE
          SKIP
  :
  --}}}

  SEQ
    tb.cut (row.bytes, max.wide, workers, wide, tiles)
    half.tile := yScreenWide * wide
    make.noise (noise)
    init.colours ()
    SEQ i = 0 FOR max.tile
      tile[i] := BYTE hud.black
    used := 0
    WHILE TRUE
      in ? CASE
        d.frame; view
          used := 0
        INT size :
        d.polys; size::[list FROM used FOR blockSize]
          used := used + size
        d.end; next
          SEQ
            number := id
            WHILE number < tiles
              SEQ
                first := (number * 2) * wide
                draw ()
                out ! u.tile; number; (2 * half.tile)::tile
                number := number + workers
:
--}}}
