-- POLYFILL.INC - draws the projected polygons into the columns of one tile
-- needs GRAPHICS.INC

--{{{  PROC polyfill
PROC polyfill (VAL []INT q, VAL INT first, wide, VAL []BYTE colour, []BYTE tile,
               [2 * max.wide][viewRows]INT depth)
  VAL half.tile IS yScreenWide * wide :
  -- first: first column of the tile on the screen. Convex polygons only
  VAL size  IS q[q.size] /\ #FF :
  VAL layer IS (q[q.size] >> 8) /\ #FF :
  VAL shade IS q[q.size] >> 16 :
  VAL [3]REAL32 plane RETYPES [q FROM q.depth FOR 3] :
  VAL REAL32 far RETYPES q[q.far] :
  VAL REAL32 near RETYPES q[q.near] :
  INT from, to :
  SEQ
    --{{{  columns of this tile
    from := q[q.columns] /\ #FFFF
    IF
      from < first
        from := first
      TRUE
        SKIP
    to := q[q.columns] >> 16
    IF
      to >= (first + (2 * wide))
        to := first + ((2 * wide) - 1)
      TRUE
        SKIP
    IF
      to >= xScreenWide
        to := xScreenWide - 1
      TRUE
        SKIP
    --}}}
    SEQ c = from FOR (to - from) + 1
      VAL xc IS ((c << 4) + 8) + 256 :
      INT top, bottom, last :
      SEQ
        --{{{  where do the edges cross the middle of this column
        top := 100000
        bottom := -100000
        last := q[(q.points + size) - 1]
        SEQ i = 0 FOR size
          VAL this IS q[q.points + i] :
          SEQ
            VAL x1 IS last /\ #FFFF :
            VAL x2 IS this /\ #FFFF :
            IF
              (x1 <= xc) = (x2 <= xc)
                SKIP
              TRUE
                VAL y1 IS last >> 16 :
                VAL y2 IS this >> 16 :
                INT y :
                SEQ
                  -- always from left to right, so neighbours get the same edge
                  IF
                    x1 < x2
                      y := y1 + (((xc - x1) * (y2 - y1)) / (x2 - x1))
                    TRUE
                      y := y2 + (((xc - x2) * (y1 - y2)) / (x1 - x2))
                  IF
                    y < top
                      top := y
                    TRUE
                      SKIP
                  IF
                    y > bottom
                      bottom := y
                    TRUE
                      SKIP
            last := this
        --}}}
        IF
          bottom > top
            INT r0, r1 :
            SEQ
              --{{{  rows
              r0 := ((top + 7) >> 4) - 16
              r1 := ((bottom + 7) >> 4) - 16
              IF
                r0 < 0
                  r0 := 0
                TRUE
                  SKIP
              IF
                r1 > viewRows
                  r1 := viewRows
                TRUE
                  SKIP
              --}}}
              IF
                r1 > r0
                  VAL n IS c - first :
                  VAL odd IS n /\ 1 :
                  VAL pixel IS shade + odd :
                  INT j :
                  SEQ
                    j := ((odd * half.tile) + (n >> 1)) + (r0 * wide)
                    IF
                      layer < 3
                        --{{{  flat on the ground: nothing is behind it
                        SEQ r = r0 FOR r1 - r0
                          SEQ
                            tile[j] := colour[pixel + ((r /\ 1) << 1)]
                            j := j + wide
                        --}}}
                      TRUE
                        --{{{  with depth
                        []INT z IS depth[n] :
                        VAL n.rows IS r1 - r0 :
                        REAL32 w0, dw, end :
                        INT w, step :
                        SEQ
                          w0 := ((plane[0] * (REAL32 ROUND c)) + (plane[1] * (REAL32 ROUND r0))) + plane[2]
                          dw := plane[1]
                          end := w0 + (dw * (REAL32 ROUND (n.rows - 1)))
                          --{{{  never nearer or farther than the corners
                          -- The middle of a pixel can be just outside of the polygon. If the
                          -- polygon is seen from the edge, 1/z is totally wrong there
                          IF
                            ((w0 < far) OR (w0 > near)) OR ((end < far) OR (end > near))
                              SEQ
                                IF
                                  w0 < far
                                    w0 := far
                                  w0 > near
                                    w0 := near
                                  TRUE
                                    SKIP
                                IF
                                  end < far
                                    end := far
                                  end > near
                                    end := near
                                  TRUE
                                    SKIP
                                IF
                                  n.rows > 1
                                    dw := (end - w0) / (REAL32 ROUND (n.rows - 1))
                                  TRUE
                                    dw := 0.0(REAL32)
                            TRUE
                              SKIP
                          --}}}
                          w := INT ROUND w0
                          step := INT ROUND dw
                          SEQ r = r0 FOR r1 - r0
                            SEQ
                              IF
                                w > z[r]
                                  SEQ
                                    z[r] := w
                                    tile[j] := colour[pixel + ((r /\ 1) << 1)]
                                TRUE
                                  SKIP
                              w := w + step
                              j := j + wide
                        --}}}
                TRUE
                  SKIP
          TRUE
            SKIP
:
--}}}
