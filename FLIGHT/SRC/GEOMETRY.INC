-- GEOMETRY.INC - from the scenery to polygons on the screen
-- needs DATABASE.INC

--{{{  PROC geometry
PROC geometry (VAL INT id, workers, CHAN OF DOWN in, CHAN OF UP out)

  [maxPolys][t.max]INT tree :
  [n.parts]INT parts :               -- see DATABASE.INC
  INT used :
  REAL32 focus, slant :
  [cam.size]REAL32 camera :
  [blockSize]INT block :

  --{{{  FUNCTION along
  REAL32 FUNCTION along (VAL INT axis, VAL REAL32 x, y, z)
    -- component in the direction of a camera axis
    REAL32 result :
    VALOF
      result := ((camera[axis] * x) + (camera[axis + 1] * y)) + (camera[axis + 2] * z)
      RESULT result
  :
  --}}}
  --{{{  PROC clip
  PROC clip (INT size, [maxPolySize][3]REAL32 poly)
    -- five planes: near, left, right, top, bottom. x and y are scaled by the focus
    [maxPolySize][3]REAL32 old :
    [maxPolySize]REAL32 distance :
    VAL REAL32 xc IS REAL32 ROUND xCentre :
    VAL REAL32 yc IS REAL32 ROUND yCentre :
    SEQ plane = 0 FOR 5
      BOOL outside :
      SEQ
        outside := FALSE
        SEQ i = 0 FOR size
          VAL p IS poly[i] :
          SEQ
            CASE plane
              0
                distance[i] := p[Z] - nearClip
              1
                distance[i] := p[X] + (p[Z] * xc)
              2
                distance[i] := (p[Z] * xc) - p[X]
              3
                distance[i] := (p[Z] * yc) - p[Y]
              4
                distance[i] := (p[Z] * yc) + p[Y]
            IF
              distance[i] < 0.0(REAL32)
                outside := TRUE
              TRUE
                SKIP
        IF
          outside
            INT new, last :
            SEQ
              old := poly
              new := 0
              last := size - 1
              SEQ i = 0 FOR size
                SEQ
                  IF
                    (distance[i] < 0.0(REAL32)) <> (distance[last] < 0.0(REAL32))
                      VAL REAL32 part IS distance[last] / (distance[last] - distance[i]) :
                      SEQ
                        SEQ k = 0 FOR 3
                          poly[new][k] := old[last][k] + ((old[i][k] - old[last][k]) * part)
                        new := new + 1
                    TRUE
                      SKIP
                  IF
                    distance[i] >= 0.0(REAL32)
                      SEQ
                        poly[new] := old[i]
                        new := new + 1
                    TRUE
                      SKIP
                  last := i
              size := new
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC flush
  PROC flush ()
    IF
      used > 0
        SEQ
          out ! u.polys; used::block
          used := 0
      TRUE
        SKIP
  :
  --}}}
  --{{{  PROC transform
  PROC transform (VAL [t.max]INT t)
    VAL [4]REAL32 abcd RETYPES [t FROM t.abcd FOR 4] :
    VAL [3]REAL32 centre RETYPES [t FROM t.centre FOR 3] :
    VAL REAL32 radius RETYPES t[t.radius] :
    VAL REAL32 far RETYPES t[t.range] :
    VAL [5][3]REAL32 p RETYPES [t FROM t.points FOR 15] :
    -- distance of the camera from the plane of the polygon
    VAL front IS (((abcd[0] * camera[X]) + (abcd[1] * camera[Y])) + (abcd[2] * camera[Z])) + abcd[3] :
    IF
      front < 0.05(REAL32)
        SKIP
      TRUE
        VAL cx IS centre[X] - camera[X] :
        VAL cy IS centre[Y] - camera[Y] :
        VAL cz IS centre[Z] - camera[Z] :
        VAL depth IS along (cam.fwd, cx, cy, cz) :
        REAL32 side :
        SEQ
          side := along (cam.right, cx, cy, cz) * focus
          IF
            side < 0.0(REAL32)
              side := -side
            TRUE
              SKIP
          IF
            (depth + radius) < nearClip
              SKIP
            depth > far
              SKIP
            side > ((depth * (REAL32 ROUND xCentre)) + (radius * slant))
              SKIP
            TRUE
              [maxPolySize][3]REAL32 poly :
              INT size :
              SEQ
                size := t[t.size]
                SEQ i = 0 FOR size
                  VAL x IS p[i][X] - camera[X] :
                  VAL y IS p[i][Y] - camera[Y] :
                  VAL z IS p[i][Z] - camera[Z] :
                  SEQ
                    poly[i][X] := along (cam.right, x, y, z) * focus
                    poly[i][Y] := along (cam.up, x, y, z) * focus
                    poly[i][Z] := along (cam.fwd, x, y, z)
                clip (size, poly)
                IF
                  size >= 3
                    --{{{  store the projected polygon
                    INT left, right, mist :
                    SEQ
                      IF
                        (used + q.max) > blockSize
                          flush ()
                        TRUE
                          SKIP
                      []INT q IS [block FROM used FOR q.max] :
                      [5]REAL32 plane :            -- q.depth, q.far, q.near
                      REAL32 zMin, zMax :
                      SEQ
                        left := 16 * xScreenWide
                        right := 0
                        zMin := poly[0][Z]
                        zMax := zMin
                        --{{{  perspective
                        SEQ i = 0 FOR size
                          VAL REAL32 w IS 16.0(REAL32) / poly[i][Z] :
                          VAL x IS (16 * xCentre) + (INT ROUND (poly[i][X] * w)) :
                          VAL y IS (16 * yCentre) - (INT ROUND (poly[i][Y] * w)) :
                          SEQ
                            IF
                              x < left
                                left := x
                              TRUE
                                SKIP
                            IF
                              x > right
                                right := x
                              TRUE
                                SKIP
                            IF
                              poly[i][Z] < zMin
                                zMin := poly[i][Z]
                              poly[i][Z] > zMax
                                zMax := poly[i][Z]
                              TRUE
                                SKIP
                            -- + 256: never negative
                            q[q.points + i] := (x + 256) \/ ((y + 256) << 16)
                        --}}}
                        --{{{  1/z in the plane of the polygon, scaled to 2^29
                        VAL REAL32 s IS (-536870912.0(REAL32)) / front :
                        VAL REAL32 nx IS (along (cam.right, abcd[0], abcd[1], abcd[2]) * s) / focus :
                        VAL REAL32 ny IS (along (cam.up, abcd[0], abcd[1], abcd[2]) * s) / focus :
                        SEQ
                          plane[0] := nx
                          plane[1] := -ny
                          plane[2] := (along (cam.fwd, abcd[0], abcd[1], abcd[2]) * s) +
                                      ((ny * ((REAL32 ROUND yCentre) - 0.5(REAL32))) -
                                       (nx * ((REAL32 ROUND xCentre) - 0.5(REAL32))))
                        --}}}
                        plane[3] := 536870912.0(REAL32) / zMax
                        plane[4] := 536870912.0(REAL32) / zMin
                        VAL [5]INT bits RETYPES plane :
                        [q FROM q.depth FOR 5] := bits
                        --{{{  mist
                        IF
                          depth <= 0.0(REAL32)
                            mist := 0
                          depth >= 11000.0(REAL32)
                            mist := 13
                          TRUE
                            mist := INT TRUNC (depth * 0.0012(REAL32))
                        --}}}
                        q[q.size] := (size \/ (t[t.layer] << 8)) \/ ((t[t.shade] + (mist * mist.size)) << 16)
                        q[q.columns] := (left >> 4) \/ ((right /\ #FFF0) << 12)
                      used := used + (q.points + size)
                    --}}}
                  TRUE
                    SKIP
  :
  --}}}

  --{{{  PROC show.plane
  PROC show.plane (VAL INT turn)
    -- the plane does not move, instead the camera goes to where the plane would see it
    --{{{  PROC some
    PROC some (VAL INT from, to)
      SEQ i = from FOR to - from
        SEQ
          --{{{  the light depends on the attitude
          [4]REAL32 abcd :
          INT surface, level :
          SEQ
            VAL [4]REAL32 plane RETYPES [tree[i] FROM t.abcd FOR 4] :
            abcd := plane
            surface := tree[i][t.shade] / ramp.size
            shine (abcd, camera[cam.sun + X], camera[cam.sun + Y], camera[cam.sun + Z], 0, level)
            tree[i][t.shade] := (surface * ramp.size) + (level * 4)
          --}}}
          transform (tree[i])
    :
    --}}}
    [12]REAL32 seen :
    SEQ
      seen := [camera FROM cam.body FOR 12]
      [camera FROM cam.pos FOR 12] := seen
      some (parts[p.scenery], parts[p.plane])
      some (parts[p.plane + turn], parts[p.props + turn])
      IF
        camera[cam.dark] > 0.5(REAL32)
          SEQ
            seen := [camera FROM cam.floor FOR 12]
            [camera FROM cam.pos FOR 12] := seen
            SEQ i = parts[p.shadow - 1] FOR parts[p.shadow] - parts[p.shadow - 1]
              transform (tree[i])
        TRUE
          SKIP
  :
  --}}}

  SEQ
    create.scenery (id, workers, tree, parts)
    WHILE TRUE
      in ? CASE
        d.end; camera
          SEQ
            used := 0
            focus := camera[cam.focus]
            slant := camera[cam.slant]
            SEQ i = 0 FOR parts[p.scenery]
              transform (tree[i])
            IF
              camera[cam.plane] > 0.5(REAL32)
                VAL turn IS (INT ROUND camera[cam.plane]) - 1 :
                show.plane (turn)
              TRUE
                SKIP
            flush ()
            out ! u.polyEnd
:
--}}}
