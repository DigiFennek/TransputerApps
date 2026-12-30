-- POSE.INC - paints one picture of the novice, needs PROTOCOL.INC and JOINTS.INC
--
-- Every part of the body is a line with round ends, thicker or thinner. The parts are painted
-- from back to front, the light comes from the front above. Around everything is a dark edge.

--{{{  parts
VAL joints IS 14 :
VAL j.hip   IS 0 :
VAL j.neck  IS 1 :
VAL j.sh    IS 2 :
VAL j.head  IS 3 :
VAL j.elb1  IS 4 :
VAL j.hand1 IS 5 :
VAL j.elb2  IS 6 :
VAL j.hand2 IS 7 :
VAL j.knee1 IS 8 :
VAL j.ank1  IS 9 :
VAL j.toe1  IS 10 :
VAL j.knee2 IS 11 :
VAL j.ank2  IS 12 :
VAL j.toe2  IS 13 :
VAL h.a     IS 14 :                  -- three points of the hair
VAL h.b     IS 15 :
VAL h.c     IS 16 :
VAL h.d     IS 17 :
VAL tunic IS 2 :                     -- first colours: 4, 3, 2, 3 and 2 of them
VAL skin  IS 6 :
VAL hair  IS 9 :
VAL hose  IS 11 :
VAL boot  IS 14 :
VAL parts IS 24 :
-- from, to, first colour, how many colours
VAL part IS [[j.sh, j.elb2, tunic, 4],    [j.elb2, j.hand2, tunic, 4],   [j.elb2, j.hand2, skin, 3],
             [j.hip, j.knee2, hose, 3],   [j.knee2, j.ank2, hose, 3],    [j.knee2, j.ank2, boot, 2],
             [j.ank2, j.toe2, boot, 2],   [j.hip, j.knee2, tunic, 4],
             [j.hip, j.knee1, hose, 3],   [j.knee1, j.ank1, hose, 3],    [j.knee1, j.ank1, boot, 2],
             [j.ank1, j.toe1, boot, 2],   [j.hip, j.knee1, tunic, 4],
             [j.hip, j.neck, tunic, 4],   [j.neck, j.head, skin, 3],     [j.head, j.head, skin, 3],
             [h.a, h.b, hair, 2],         [h.c, h.d, hair, 2],
             [j.sh, j.elb1, tunic, 1],    [j.elb1, j.hand1, tunic, 1],
             [j.sh, j.elb1, tunic, 4],    [j.elb1, j.hand1, tunic, 4],   [j.elb1, j.hand1, skin, 3],
             [j.head, j.head, skin, 0]] :
-- the part begins and ends here on its way, thickness there, brighter or darker
VAL form IS [[0.0(REAL32), 1.0(REAL32), 2.2(REAL32), 1.9(REAL32), -1.6(REAL32)],  [0.0(REAL32), 0.75(REAL32), 1.8(REAL32), 1.6(REAL32), -1.6(REAL32)], [0.8(REAL32), 1.0(REAL32), 1.4(REAL32), 1.5(REAL32), -1.0(REAL32)],
             [0.0(REAL32), 1.0(REAL32), 2.8(REAL32), 2.2(REAL32), -1.0(REAL32)],  [0.0(REAL32), 1.0(REAL32), 2.1(REAL32), 1.6(REAL32), -1.0(REAL32)],  [0.6(REAL32), 1.0(REAL32), 1.9(REAL32), 1.7(REAL32), -0.8(REAL32)],
             [0.0(REAL32), 1.0(REAL32), 1.6(REAL32), 1.1(REAL32), -0.8(REAL32)],  [0.0(REAL32), 0.36(REAL32), 3.5(REAL32), 3.6(REAL32), -1.0(REAL32)],
             [0.0(REAL32), 1.0(REAL32), 3.0(REAL32), 2.4(REAL32), 0.0(REAL32)],   [0.0(REAL32), 1.0(REAL32), 2.2(REAL32), 1.7(REAL32), 0.0(REAL32)],   [0.6(REAL32), 1.0(REAL32), 2.0(REAL32), 1.8(REAL32), 0.0(REAL32)],
             [0.0(REAL32), 1.0(REAL32), 1.7(REAL32), 1.2(REAL32), 0.0(REAL32)],   [0.0(REAL32), 0.38(REAL32), 3.6(REAL32), 3.8(REAL32), 0.0(REAL32)],
             [0.0(REAL32), 0.85(REAL32), 3.6(REAL32), 4.2(REAL32), 0.2(REAL32)],  [0.0(REAL32), 1.0(REAL32), 1.6(REAL32), 1.6(REAL32), -0.8(REAL32)],  [0.0(REAL32), 1.0(REAL32), 3.6(REAL32), 3.6(REAL32), 0.3(REAL32)],
             [0.0(REAL32), 1.0(REAL32), 1.7(REAL32), 2.4(REAL32), 0.4(REAL32)],   [0.0(REAL32), 1.0(REAL32), 2.3(REAL32), 1.5(REAL32), 0.0(REAL32)],
             [0.35(REAL32), 1.0(REAL32), 2.9(REAL32), 2.8(REAL32), 0.0(REAL32)],  [0.0(REAL32), 0.8(REAL32), 2.7(REAL32), 2.5(REAL32), 0.0(REAL32)],
             [0.0(REAL32), 1.0(REAL32), 2.4(REAL32), 2.0(REAL32), 0.5(REAL32)],   [0.0(REAL32), 0.75(REAL32), 1.9(REAL32), 1.7(REAL32), 0.5(REAL32)],  [0.8(REAL32), 1.0(REAL32), 1.5(REAL32), 1.6(REAL32), 0.2(REAL32)],
             [0.0(REAL32), 0.0(REAL32), 0.0(REAL32), 0.0(REAL32), 0.0(REAL32)]] :
-- the hair, seen from the middle of the head: up, forward
VAL lock IS [[2.3(REAL32), 0.3(REAL32)], [1.9(REAL32), -1.4(REAL32)], [1.6(REAL32), -1.7(REAL32)], [-1.6(REAL32), -2.5(REAL32)]] :
--}}}
--{{{  PROC paint.pose
PROC paint.pose (VAL INT number, [4]INT box, INT length, []BYTE bytes)
  -- bytes: for each line where it begins and ends, then the pixels
  -- box: left and top of the picture seen from the feet, width and height
  [pose.x][pose.x]BYTE picture :
  [joints + 4][2]REAL32 p :
  INT left, right, top, bottom :
  SEQ
    SEQ j = 0 FOR pose.x
      SEQ i = 0 FOR pose.x
        picture[j][i] := 0(BYTE)
    SEQ k = 0 FOR joints
      SEQ
        p[k][0] := ((REAL32 ROUND (INT joint[number][2 * k])) / 4.0(REAL32)) - 32.0(REAL32)
        p[k][1] := ((REAL32 ROUND (INT joint[number][(2 * k) + 1])) / 4.0(REAL32)) - 3.0(REAL32)
    --{{{  hair
    REAL32 ux, uy, d :
    SEQ
      ux := p[j.head][0] - p[j.neck][0]
      uy := p[j.head][1] - p[j.neck][1]
      d := SQRT ((ux * ux) + (uy * uy))
      ux := ux / d
      uy := uy / d
      SEQ k = 0 FOR 4
        SEQ
          p[h.a + k][0] := p[j.head][0] + ((ux * lock[k][0]) + (uy * lock[k][1]))
          p[h.a + k][1] := p[j.head][1] + ((uy * lock[k][0]) - (ux * lock[k][1]))
    --}}}
    SEQ k = 0 FOR parts - 1
      VAL a IS p[part[k][0]] :
      VAL b IS p[part[k][1]] :
      VAL colour IS part[k][2] :
      VAL shades IS part[k][3] :
      VAL r0 IS form[k][2] :
      VAL r1 IS form[k][3] :
      REAL32 ax, ay, dx, dy, q, most :
      INT i0, i1, j0, j1 :
      SEQ
        ax := a[0] + ((b[0] - a[0]) * form[k][0])
        ay := a[1] + ((b[1] - a[1]) * form[k][0])
        dx := (b[0] - a[0]) * (form[k][1] - form[k][0])
        dy := (b[1] - a[1]) * (form[k][1] - form[k][0])
        q := (dx * dx) + (dy * dy)
        most := r0
        IF
          r1 > most
            most := r1
          TRUE
            SKIP
        most := most + 1.5(REAL32)
        --{{{  the box around this part
        i0 := (INT ROUND (ax - most)) + 31
        i1 := (INT ROUND (ax + most)) + 32
        IF
          dx < 0.0(REAL32)
            i0 := (INT ROUND ((ax + dx) - most)) + 31
          TRUE
            i1 := (INT ROUND ((ax + dx) + most)) + 32
        j0 := 56 - (INT ROUND (ay + most))
        j1 := 57 - (INT ROUND (ay - most))
        IF
          dy > 0.0(REAL32)
            j0 := 56 - (INT ROUND ((ay + dy) + most))
          TRUE
            j1 := 57 - (INT ROUND ((ay + dy) - most))
        IF
          i0 < 0
            i0 := 0
          TRUE
            SKIP
        IF
          i1 >= pose.x
            i1 := pose.x - 1
          TRUE
            SKIP
        IF
          j0 < 0
            j0 := 0
          TRUE
            SKIP
        IF
          j1 >= pose.x
            j1 := pose.x - 1
          TRUE
            SKIP
        --}}}
        SEQ j = j0 FOR (j1 - j0) + 1
          SEQ i = i0 FOR (i1 - i0) + 1
            REAL32 x, y, t, r, d :
            SEQ
              x := ((REAL32 ROUND i) - 31.5(REAL32)) - ax
              y := (56.5(REAL32) - (REAL32 ROUND j)) - ay
              IF
                q < 0.000001(REAL32)
                  t := 0.0(REAL32)
                TRUE
                  t := ((x * dx) + (y * dy)) / q
              IF
                t < 0.0(REAL32)
                  t := 0.0(REAL32)
                t > 1.0(REAL32)
                  t := 1.0(REAL32)
                TRUE
                  SKIP
              x := x - (t * dx)
              y := y - (t * dy)
              r := r0 + ((r1 - r0) * t)
              d := (x * x) + (y * y)
              IF
                d <= (r * r)
                  REAL32 s :
                  INT n :
                  SEQ
                    s := ((x * 0.45(REAL32)) + (y * 0.75(REAL32))) / r
                    s := (((s * 0.5(REAL32)) + 0.5(REAL32)) * (REAL32 ROUND shades)) + form[k][4]
                    IF
                      s < 0.0(REAL32)
                        n := 0
                      TRUE
                        n := INT TRUNC s
                    IF
                      n >= shades
                        n := shades - 1
                      TRUE
                        SKIP
                    picture[j][i] := BYTE (colour + n)
                (d <= ((r + 0.95(REAL32)) * (r + 0.95(REAL32)))) AND (picture[j][i] = 0(BYTE))
                  picture[j][i] := 1(BYTE)
                TRUE
                  SKIP
    --{{{  cut off the empty border
    left := pose.x
    right := 0
    top := pose.x
    bottom := 0
    SEQ j = 0 FOR pose.x
      SEQ i = 0 FOR pose.x
        IF
          picture[j][i] = 0(BYTE)
            SKIP
          TRUE
            SEQ
              IF
                i < left
                  left := i
                TRUE
                  SKIP
              IF
                i > right
                  right := i
                TRUE
                  SKIP
              IF
                j < top
                  top := j
                TRUE
                  SKIP
              bottom := j
    left := left /\ (~ 1)
    right := right \/ 1
    --}}}
    box[0] := left - pose.foot
    box[1] := top - pose.base
    box[2] := (right - left) + 1
    box[3] := (bottom - top) + 1
    length := 0
    SEQ j = top FOR box[3]
      INT first, last :
      SEQ
        --{{{  where this line begins and ends
        first := right
        last := left
        SEQ i = left FOR box[2]
          IF
            picture[j][i] = 0(BYTE)
              SKIP
            TRUE
              SEQ
                IF
                  i < first
                    first := i
                  TRUE
                    SKIP
                last := i
        bytes[length] := BYTE (first - left)
        bytes[length + 1] := BYTE ((last - left) + 1)
        length := length + 2
        --}}}
        SEQ i = 0 FOR box[2] / 2
          VAL at IS left + (2 * i) :
          SEQ
            bytes[length] := BYTE ((INT picture[j][at]) \/ ((INT picture[j][at + 1]) << 4))
            length := length + 1
:
--}}}
