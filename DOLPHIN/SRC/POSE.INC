-- POSE.INC - paints one picture of the dolphin, needs PROTOCOL.INC and SINE.INC
--
-- The body is round: from height and width at each place follows how the light falls on
-- it and if back, side or belly is seen. The fins are triangles.
-- u: along the body, 0: tip of the beak, 1: end of the tail. All in lengths of the dolphin

VAL places IS 14 :
VAL place.u IS [0.0(REAL32), 0.03(REAL32), 0.09(REAL32), 0.125(REAL32), 0.17(REAL32), 0.25(REAL32), 0.36(REAL32), 0.48(REAL32), 0.6(REAL32), 0.72(REAL32), 0.83(REAL32), 0.91(REAL32), 0.96(REAL32), 1.0(REAL32)] :
VAL place.top IS [0.005(REAL32), 0.015(REAL32), 0.021(REAL32), 0.054(REAL32), 0.08(REAL32), 0.101(REAL32), 0.116(REAL32), 0.115(REAL32), 0.096(REAL32), 0.068(REAL32), 0.04(REAL32), 0.023(REAL32), 0.014(REAL32), 0.0(REAL32)] :
VAL place.bottom IS [0.012(REAL32), 0.018(REAL32), 0.025(REAL32), 0.037(REAL32), 0.06(REAL32), 0.094(REAL32), 0.114(REAL32), 0.107(REAL32), 0.081(REAL32), 0.051(REAL32), 0.03(REAL32), 0.02(REAL32), 0.014(REAL32), 0.0(REAL32)] :

--{{{  fins: three points with u, height, width each, then the brightness
VAL fins IS 5 :
VAL f.far.flipper IS 0 :
VAL f.far.fluke   IS 1 :
VAL f.back        IS 2 :
VAL f.fluke       IS 3 :
VAL f.flipper     IS 4 :
VAL fin IS [[[0.27(REAL32), -0.055(REAL32), -0.05(REAL32)], [0.49(REAL32), -0.172(REAL32), -0.12(REAL32)], [0.38(REAL32), -0.07(REAL32), -0.055(REAL32)]],
            [[0.9(REAL32), 0.0(REAL32), 0.0(REAL32)], [1.01(REAL32), 0.0(REAL32), -0.165(REAL32)], [0.95(REAL32), 0.0(REAL32), 0.0(REAL32)]],
            [[0.42(REAL32), 0.1(REAL32), 0.0(REAL32)], [0.665(REAL32), 0.205(REAL32), 0.0(REAL32)], [0.6(REAL32), 0.082(REAL32), 0.0(REAL32)]],
            [[0.9(REAL32), 0.0(REAL32), 0.0(REAL32)], [1.01(REAL32), 0.0(REAL32), 0.165(REAL32)], [0.95(REAL32), 0.0(REAL32), 0.0(REAL32)]],
            [[0.27(REAL32), -0.055(REAL32), 0.05(REAL32)], [0.49(REAL32), -0.172(REAL32), 0.12(REAL32)], [0.38(REAL32), -0.07(REAL32), 0.055(REAL32)]]] :
VAL fin.shade IS [3.0(REAL32), 4.0(REAL32), 3.2(REAL32), 5.0(REAL32), 4.2(REAL32)] :
--}}}

--{{{  PROC paint.pose
PROC paint.pose (VAL INT number, [pose.bytes]BYTE picture)
  VAL length IS 53.0(REAL32) :
  VAL raster IS [[-0.47(REAL32), 0.03(REAL32), -0.345(REAL32), 0.155(REAL32)], [0.28(REAL32), -0.22(REAL32), 0.405(REAL32), -0.095(REAL32)],
                 [-0.2825(REAL32), 0.2175(REAL32), -0.4075(REAL32), 0.0925(REAL32)], [0.4675(REAL32), -0.0325(REAL32), 0.3425(REAL32), -0.1575(REAL32)]] :
  VAL angle IS ((REAL32 ROUND (number / kinds)) - 8.0(REAL32)) * (pi / 16.0(REAL32)) :
  VAL kind IS number \ kinds :
  REAL32 ca, sa, cr, sr, beat, strength :
  [fins][3][2]REAL32 point :         -- as they are seen

  --{{{  REAL32 FUNCTION bend
  REAL32 FUNCTION bend (VAL REAL32 u)
    -- the beat of the tail
    REAL32 result :
    VALOF
      VAL front IS 1.0(REAL32) - u :
      VAL s IS sine (beat - (4.0(REAL32) * u)) :
      result := (s * (((front * front) * 0.1(REAL32)) + (u * u))) * strength
      RESULT result
  :
  --}}}

  SEQ
    --{{{  prepare
    IF
      kind < beats
        SEQ
          beat := (REAL32 ROUND kind) * ((2.0(REAL32) * pi) / (REAL32 ROUND beats))
          strength := 0.105(REAL32)
          cr := cosine (0.35(REAL32))
          sr := sine (0.35(REAL32))
      TRUE
        -- 0.35: the dolphin always leans a bit, so that both sides of the tail are seen
        VAL roll IS 0.35(REAL32) + (((pi - 0.7(REAL32)) * (REAL32 ROUND ((kind - beats) + 1))) / 4.0(REAL32)) :
        SEQ
          beat := 0.0(REAL32)
          strength := 0.063(REAL32)
          cr := cosine (roll)
          sr := sine (roll)
    ca := cosine (angle)
    sa := sine (angle)
    SEQ f = 0 FOR fins
      SEQ p = 0 FOR 3
        VAL up IS bend (fin[f][p][0]) :
        SEQ
          point[f][p][0] := fin[f][p][0]
          point[f][p][1] := ((fin[f][p][1] + up) * cr) + (fin[f][p][2] * sr)
    --}}}
    SEQ j = 0 FOR pose.x
      SEQ i = 0 FOR pose.x
        VAL x IS (REAL32 ROUND i) - 27.5(REAL32) :
        VAL y IS 27.5(REAL32) - (REAL32 ROUND j) :
        VAL u IS 0.5(REAL32) - (((x * ca) + (y * sa)) / length) :
        VAL b IS ((y * ca) - (x * sa)) / length :
        VAL dot IS raster[j /\ 3][i /\ 3] :
        INT colour :
        --{{{  PROC paint
        PROC paint (VAL REAL32 shade)
          VAL n IS INT TRUNC shade :
          IF
            n < 1
              colour := 1
            n > 12
              colour := 12
            TRUE
              colour := n
        :
        --}}}
        --{{{  PROC paint.fin
        PROC paint.fin (VAL INT f)
          VAL near IS 0.00035(REAL32) :
          VAL p IS point[f] :
          VAL e0 IS ((p[1][0] - p[0][0]) * (b - p[0][1])) - ((p[1][1] - p[0][1]) * (u - p[0][0])) :
          VAL e1 IS ((p[2][0] - p[1][0]) * (b - p[1][1])) - ((p[2][1] - p[1][1]) * (u - p[1][0])) :
          VAL e2 IS ((p[0][0] - p[2][0]) * (b - p[2][1])) - ((p[0][1] - p[2][1]) * (u - p[2][0])) :
          IF
            ((e0 >= (-near)) AND ((e1 >= (-near)) AND (e2 >= (-near)))) OR
              ((e0 <= near) AND ((e1 <= near) AND (e2 <= near)))
              paint (fin.shade[f] + (dot * 0.9(REAL32)))
            TRUE
              SKIP
        :
        --}}}
        SEQ
          colour := 0
          IF
            (u < (-0.02(REAL32))) OR ((u > 1.03(REAL32)) OR ((ABS (b)) > 0.33(REAL32)))
              SKIP
            TRUE
              SEQ
                paint.fin (f.far.flipper)
                paint.fin (f.far.fluke)
                IF
                  sr < 0.8(REAL32)
                    paint.fin (f.back)
                  TRUE
                    SKIP
                IF
                  (u > 0.0(REAL32)) AND (u < 1.0(REAL32))
                    --{{{  body
                    REAL32 top, bottom, middle, half, n :
                    INT k :
                    SEQ
                      k := 1
                      WHILE place.u[k] < u
                        k := k + 1
                      VAL t IS (u - place.u[k - 1]) / (place.u[k] - place.u[k - 1]) :
                      SEQ
                        top := place.top[k - 1] + ((place.top[k] - place.top[k - 1]) * t)
                        bottom := place.bottom[k - 1] + ((place.bottom[k] - place.bottom[k - 1]) * t)
                      middle := bend (u)
                      middle := b - (middle * cr)
                      VAL wide IS ((top + bottom) * 0.46(REAL32)) * sr :
                      REAL32 h :
                      SEQ
                        IF
                          (middle > 0.0(REAL32)) = (cr > 0.0(REAL32))
                            h := top * cr
                          TRUE
                            h := bottom * cr
                        half := SQRT ((h * h) + (wide * wide)) + 0.000001(REAL32)
                      n := middle / half
                      IF
                        (ABS (n)) < 1.0(REAL32)
                          VAL z IS SQRT (1.0(REAL32) - (n * n)) :
                          VAL side IS (n * cr) + (z * sr) :  -- 1: back, -1: belly
                          REAL32 shade :
                          SEQ
                            --{{{  dark back, grey side, bright belly
                            IF
                              side > 0.42(REAL32)
                                shade := 4.0(REAL32)
                              side > 0.18(REAL32)
                                shade := 5.6(REAL32) - ((side - 0.3(REAL32)) * 14.0(REAL32))
                              side > (-0.26(REAL32))
                                shade := 7.3(REAL32)
                              side > (-0.5(REAL32))
                                shade := 9.0(REAL32) - ((side + 0.38(REAL32)) * 14.0(REAL32))
                              TRUE
                                shade := 10.6(REAL32)
                            --}}}
                            paint ((((shade + ((n * ca) * 2.4(REAL32))) + (z * 1.8(REAL32))) - 1.0(REAL32)) + (dot * 0.8(REAL32)))
                            IF
                              (cr <= 0.0(REAL32)) OR (sr >= 0.8(REAL32))
                                SKIP
                              ((ABS (middle + (0.006(REAL32) * cr))) < 0.0125(REAL32)) AND ((ABS (u - 0.178(REAL32))) < 0.0135(REAL32))
                                colour := 13
                              ((ABS ((middle + 0.004(REAL32)) + ((u - 0.1(REAL32)) * 0.1(REAL32)))) < 0.009(REAL32)) AND
                                ((u > 0.02(REAL32)) AND (u < 0.145(REAL32)))
                                colour := 2          -- the smile
                              TRUE
                                SKIP
                        TRUE
                          SKIP
                    --}}}
                  TRUE
                    SKIP
                paint.fin (f.fluke)
                IF
                  sr < 0.8(REAL32)
                    SKIP
                  TRUE
                    paint.fin (f.back)
                paint.fin (f.flipper)
          VAL at IS ((j * pose.x) + i) >> 1 :
          IF
            (i /\ 1) = 0
              picture[at] := BYTE colour
            TRUE
              picture[at] := BYTE ((INT picture[at]) \/ (colour << 4))
:
--}}}
