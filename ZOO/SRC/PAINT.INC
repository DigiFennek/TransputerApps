-- PAINT.INC - sausages, boxes, and animals made of them. Needs PROTOCOL, PALETTE, ANIMALS
--
-- Everything is painted into work. Each colour has 16 shades, the darkest is nearly black. So
-- a dark outline with soft edges needs no mixing of colours: it only counts shades down.

[pen.y][pen.x]BYTE work :

--{{{  PROC clamp
PROC clamp (INT value, VAL INT low, high)
  IF
    value < low
      value := low
    value > high
      value := high
    TRUE
      SKIP
:
--}}}
--{{{  PROC cap
PROC cap (VAL INT ramp, bias, VAL BOOL line, VAL REAL32 ax, ay, ar, bx, by, br)
  -- from (ax, ay) to (bx, by), the radius goes from ar to br. line: with a dark outline.
  -- No square root: near the edge (d * d - r * r) / (2 * r) is as good as d - r
  VAL REAL32 zero IS 0.0(REAL32) :
  VAL REAL32 one IS 1.0(REAL32) :
  REAL32 dx, dy, q, most, inverse, px, py, t, ex, ey, r, d, s, base, lx, ly :
  INT x0, x1, y0, y1, k :
  SEQ
    --{{{  the square around it
    dx := bx - ax
    dy := by - ay
    q := (dx * dx) + (dy * dy)
    IF
      q > 0.01(REAL32)
        inverse := one / q
      TRUE
        inverse := zero
    IF
      ar > br
        most := ar + 2.0(REAL32)
      TRUE
        most := br + 2.0(REAL32)
    IF
      dx > zero
        SEQ
          x0 := INT TRUNC (ax - most)
          x1 := INT TRUNC (bx + most)
      TRUE
        SEQ
          x0 := INT TRUNC (bx - most)
          x1 := INT TRUNC (ax + most)
    IF
      dy > zero
        SEQ
          y0 := INT TRUNC (ay - most)
          y1 := INT TRUNC (by + most)
      TRUE
        SEQ
          y0 := INT TRUNC (by - most)
          y1 := INT TRUNC (ay + most)
    IF
      x0 < 0
        x0 := 0
      TRUE
        SKIP
    IF
      y0 < 0
        y0 := 0
      TRUE
        SKIP
    IF
      x1 >= pen.x
        x1 := pen.x - 1
      TRUE
        SKIP
    IF
      y1 >= pen.y
        y1 := pen.y - 1
      TRUE
        SKIP
    --}}}
    base := REAL32 ROUND (9 + bias)
    IF
      (x0 > x1) OR (y0 > y1)
        SKIP
      TRUE
        SEQ y = y0 FOR (y1 - y0) + 1
          []BYTE dots IS [work[y] FROM x0 FOR (x1 - x0) + 1] :
          SEQ
            py := (REAL32 ROUND y) - ay
            px := (REAL32 ROUND x0) - ax
            SEQ i = 0 FOR SIZE dots
              SEQ
                IF
                  inverse = zero
                    SEQ
                      ex := px
                      ey := py
                      r := ar
                  TRUE
                    SEQ
                      t := ((px * dx) + (py * dy)) * inverse
                      IF
                        t < zero
                          t := zero
                        t > one
                          t := one
                        TRUE
                          SKIP
                      ex := px - (dx * t)
                      ey := py - (dy * t)
                      r := ar + ((br - ar) * t)
                px := px + one
                d := ((ex * ex) + (ey * ey)) - (r * r)
                IF
                  d >= (r + r)
                    SKIP
                  line
                    SEQ
                      d := d / (r + r)
                      IF
                        d > zero
                          --{{{  outside: darker
                          SEQ
                            k := (INT dots[i]) /\ 15
                            s := (REAL32 ROUND k) * (0.35(REAL32) + (0.65(REAL32) * d))
                            k := INT TRUNC s
                            IF
                              k < 1                  -- shade 0 belongs to menu and text
                                k := 1
                              TRUE
                                SKIP
                            dots[i] := BYTE (((INT dots[i]) /\ #F0) \/ k)
                          --}}}
                        TRUE
                          SEQ
                            lx := ex * 2.25(REAL32)
                            ly := ey * 3.75(REAL32)
                            s := base - ((lx + ly) / r)
                            IF
                              d > (-1.2(REAL32))
                                s := (s * (0.2(REAL32) - (d * 0.667(REAL32)))) + 0.5(REAL32)
                              TRUE
                                SKIP
                            k := INT TRUNC s
                            clamp (k, 1, 15)
                            dots[i] := BYTE ((ramp << 4) \/ k)
                  d > (0.8(REAL32) * r)
                    SKIP
                  TRUE
                    SEQ
                      lx := ex * 0.9(REAL32)
                      ly := ey * 1.5(REAL32)
                      s := base - ((lx + ly) / r)
                      k := INT TRUNC s
                      clamp (k, 1, 15)
                      dots[i] := BYTE ((ramp << 4) \/ k)
:
--}}}
--{{{  PROC box
PROC box (VAL INT ramp, bias, x, y, wide, high)
  -- brighter at the upper left
  INT x0, x1, k :
  SEQ
    x0 := x
    x1 := x + wide
    clamp (x0, 0, pen.x)
    clamp (x1, 0, pen.x)
    IF
      x0 < x1
        SEQ j = y FOR high
          IF
            (j < 0) OR (j >= pen.y)
              SKIP
            TRUE
              SEQ i = x0 FOR x1 - x0
                SEQ
                  k := ((12 + bias) - (((j - y) * 4) / high)) - (((i - x) * 2) / wide)
                  clamp (k, 1, 15)
                  work[j][i] := BYTE ((ramp << 4) \/ k)
      TRUE
        SKIP
:
--}}}
--{{{  short ways to call them, with whole numbers
--{{{  PROC ball.at
PROC ball.at (VAL INT ramp, bias, VAL BOOL line, VAL INT x, y, r2)
  -- r2: twice the radius
  VAL REAL32 rx IS REAL32 ROUND x :
  VAL REAL32 ry IS REAL32 ROUND y :
  VAL REAL32 r IS (REAL32 ROUND r2) * 0.5(REAL32) :
  cap (ramp, bias, line, rx, ry, r, rx, ry, r)
:
--}}}
--{{{  PROC stick
PROC stick (VAL INT ramp, bias, VAL BOOL line, VAL INT x0, y0, r0, x1, y1, r1)
  -- r0, r1: twice the radius
  cap (ramp, bias, line, REAL32 ROUND x0, REAL32 ROUND y0, (REAL32 ROUND r0) * 0.5(REAL32),
       REAL32 ROUND x1, REAL32 ROUND y1, (REAL32 ROUND r1) * 0.5(REAL32))
:
--}}}
--{{{  PROC heart
PROC heart (VAL INT x, y)
  SEQ
    stick (c.red, 1, TRUE, x - 2, y - 2, 5, x, y + 2, 2)
    stick (c.red, 1, TRUE, x + 2, y - 2, 5, x, y + 2, 2)
    stick (c.red, 2, FALSE, x - 2, y - 2, 5, x, y + 2, 2)
    stick (c.red, 1, FALSE, x + 2, y - 2, 5, x, y + 2, 2)
:
--}}}
--{{{  PROC biscuit
PROC biscuit (VAL INT x, y)
  -- food: a byte, eight dots on it. Its middle is at (x, y)
  SEQ
    box (c.wood, -5, x - 6, y - 5, 12, 10)
    box (c.gold, 1, x - 5, y - 4, 10, 8)
    SEQ i = 0 FOR 4
      SEQ
        work[y - 2][(x - 4) + (i * 2)] := BYTE ((c.wood << 4) \/ 3)
        work[y + 1][(x - 3) + (i * 2)] := BYTE ((c.wood << 4) \/ 3)
:
--}}}
--}}}

--{{{  PROC paint.animal
PROC paint.animal (VAL INT kind, x, y, dir, mode, phase, led, VAL BOOL error)
  -- x, y: 1/256 pixels, where it stands. phase: milliseconds. led: colour of the small light on
  -- its chip
  VAL REAL32 zero IS 0.0(REAL32) :
  VAL REAL32 unit IS 0.03125(REAL32) :
  VAL REAL32 pixel IS 0.00390625(REAL32) :
  VAL slides IS (build[kind] /\ 6) <> 0 :
  VAL wing   IS (build[kind] /\ 1) <> 0 :
  VAL top IS joints[kind][7] :
  [parts][6]REAL32 m :               -- for each part: x' = m0 x + m1 y + m2, y' = m3 x + m4 y + m5
  [parts]REAL32 turn :
  REAL32 swing, other, up, much, look :
  INT lid.x, lid.y :
  BOOL asleep :
  --{{{  PROC joint
  PROC joint (VAL INT part, place)
    -- part turns around its joint
    REAL32 a, q, si, co, jx, jy :
    SEQ
      a := turn[part]
      q := a * a
      si := a * (1.0(REAL32) - (q * 0.16(REAL32)))
      co := 1.0(REAL32) - (q * (0.5(REAL32) - (q * 0.04(REAL32))))
      jx := (REAL32 ROUND joints[kind][place]) * unit
      jy := (REAL32 ROUND joints[kind][place + 1]) * unit
      m[part][0] := co
      m[part][1] := -si
      m[part][2] := (jx - (co * jx)) + (si * jy)
      m[part][3] := si
      m[part][4] := co
      m[part][5] := (jy - (si * jx)) - (co * jy)
  :
  --}}}
  SEQ
    --{{{  how far does each part turn?
    look := REAL32 ROUND dir
    asleep := (mode = m.sleep) OR error
    SEQ i = 0 FOR parts
      turn[i] := zero
    up := zero
    CASE mode
      m.walk
        SEQ
          swing := sine[(phase / 11) /\ 63]
          other := sine[((phase / 11) + 16) /\ 63]
          much := swing * 0.5(REAL32)
          turn[p.near.front] := much
          turn[p.near.hind] := -much
          turn[p.far.front] := -much
          turn[p.far.hind] := much
          up := -(ABS (swing * 1.5(REAL32)))
          turn[p.head] := other * 0.06(REAL32)
          turn[p.tail] := swing * 0.25(REAL32)
          turn[p.extra] := swing * 0.15(REAL32)
      m.eat
        SEQ
          swing := sine[(phase / 6) /\ 63]
          turn[p.head] := 0.55(REAL32) + (swing * 0.12(REAL32))
          turn[p.extra] := swing * 0.2(REAL32)
          turn[p.tail] := swing * 0.2(REAL32)
      m.jump
        SEQ
          swing := ABS (sine[(phase / 14) /\ 63])
          up := swing * (-9.0(REAL32))
          turn[p.near.front] := swing * (-0.6(REAL32))
          turn[p.far.front] := turn[p.near.front]
          turn[p.near.hind] := swing * 0.6(REAL32)
          turn[p.far.hind] := turn[p.near.hind]
          turn[p.tail] := swing * 0.6(REAL32)
          turn[p.head] := -0.15(REAL32)
          IF
            wing
              turn[p.extra] := swing * 0.9(REAL32)
            TRUE
              turn[p.extra] := swing * (-0.8(REAL32))
      ELSE
        SEQ
          swing := sine[(phase / 45) /\ 63]
          up := swing * 0.5(REAL32)
          IF
            asleep
              SEQ
                up := up - ((REAL32 ROUND top) * (unit * 0.55(REAL32)))
                turn[p.head] := 0.35(REAL32)
            TRUE
              SEQ
                turn[p.tail] := swing * 0.3(REAL32)
                turn[p.head] := swing * 0.05(REAL32)
                turn[p.extra] := swing * 0.12(REAL32)
    --}}}
    --{{{  turn the parts, then move all to their place
    joint (p.body, 0)
    joint (p.head, 0)
    joint (p.tail, 2)
    joint (p.extra, 4)
    joint (p.near.front, 6)
    joint (p.far.front, 6)
    joint (p.near.hind, 8)
    joint (p.far.hind, 8)
    IF
      wing
        SKIP
      TRUE
        --{{{  the extra hangs on the head
        [6]REAL32 e :
        VAL [6]REAL32 h IS m[p.head] :
        SEQ
          e := m[p.extra]
          m[p.extra][0] := (h[0] * e[0]) + (h[1] * e[3])
          m[p.extra][1] := (h[0] * e[1]) + (h[1] * e[4])
          m[p.extra][2] := ((h[0] * e[2]) + (h[1] * e[5])) + h[2]
          m[p.extra][3] := (h[3] * e[0]) + (h[4] * e[3])
          m[p.extra][4] := (h[3] * e[1]) + (h[4] * e[4])
          m[p.extra][5] := ((h[3] * e[2]) + (h[4] * e[5])) + h[5]
        --}}}
    SEQ i = 0 FOR parts
      VAL leg IS (i >= p.near.front) AND (i <= p.far.hind) :
      SEQ
        IF
          slides AND (leg OR ((i = p.tail) AND (NOT wing)))
            --{{{  no legs that turn: the penguin slides its feet, the worm pulls itself together
            SEQ
              much := turn[i]
              m[i] := [1.0(REAL32), zero, zero, zero, 1.0(REAL32), zero]
              IF
                wing
                  SEQ
                    m[i][2] := much * 5.0(REAL32)
                    IF
                      much > zero
                        m[i][5] := much * (-4.0(REAL32))
                      TRUE
                        SKIP
                TRUE
                  SEQ
                    much := ABS (much)
                    m[i][2] := much * 4.0(REAL32)
                    IF
                      i = p.far.hind
                        SKIP
                      TRUE
                        m[i][5] := much * (-3.0(REAL32))
            --}}}
          TRUE
            SKIP
        IF
          leg AND asleep
            SEQ
              m[i][4] := m[i][4] * 0.45(REAL32)
              m[i][5] := m[i][5] * 0.45(REAL32)
          leg AND (mode <> m.jump)
            SKIP
          TRUE
            m[i][5] := m[i][5] + up
        IF
          dir < 0
            SEQ
              m[i][0] := -m[i][0]
              m[i][1] := -m[i][1]
              m[i][2] := -m[i][2]
          TRUE
            SKIP
        m[i][2] := m[i][2] + ((REAL32 ROUND x) * pixel)
        m[i][5] := m[i][5] + ((REAL32 ROUND y) * pixel)
    --}}}
    lid.x := -9
    lid.y := 0
    SEQ i = first.shape[kind] FOR first.shape[kind + 1] - first.shape[kind]
      VAL [s.size]INT s IS shapes[i] :
      VAL [6]REAL32 t IS m[s[s.part]] :
      REAL32 ax, ay, ar, bx, by, br, u, v :
      SEQ
        u := (REAL32 ROUND s[s.a]) * unit
        v := (REAL32 ROUND s[s.a + 1]) * unit
        ar := (REAL32 ROUND s[s.a + 2]) * unit
        ax := ((t[0] * u) + (t[1] * v)) + t[2]
        ay := ((t[3] * u) + (t[4] * v)) + t[5]
        CASE s[s.kind]
          1
            --{{{  box
            INT x0, y0, w, h :
            SEQ
              br := (REAL32 ROUND s[s.b + 2]) * unit
              x0 := INT ROUND (ax - ar)
              y0 := INT ROUND (ay - br)
              w := INT ROUND (ar + ar)
              h := INT ROUND (br + br)
              box (s[s.ramp], s[s.bias], x0, y0, w, h)
              lid.x := (x0 + w) - 3
              lid.y := (y0 + h) - 3
            --}}}
          2
            --{{{  eye
            VAL ex IS INT TRUNC ax :
            VAL ey IS INT TRUNC ay :
            IF
              error
                SEQ
                  stick (c.grey, -8, FALSE, ex - 1, ey - 1, 1, ex + 2, ey + 2, 1)
                  stick (c.grey, -8, FALSE, ex + 2, ey - 1, 1, ex - 1, ey + 2, 1)
              asleep OR ((phase \ 3700) > 3580)
                box (c.grey, -9, ex - 1, ey + 1, 4, 1)
              TRUE
                VAL left IS ex - ((1 - dir) / 2) :
                SEQ
                  cap (c.grey, 6, FALSE, ax, ay, ar, ax, ay, ar)
                  IF
                    ((left >= 0) AND (left < (pen.x - 1))) AND ((ey >= 0) AND (ey < (pen.y - 1)))
                      SEQ j = ey FOR 2
                        SEQ
                          work[j][left] := BYTE black
                          work[j][left + 1] := BYTE black
                    TRUE
                      SKIP
            --}}}
          ELSE
            SEQ
              u := (REAL32 ROUND s[s.b]) * unit
              v := (REAL32 ROUND s[s.b + 1]) * unit
              br := (REAL32 ROUND s[s.b + 2]) * unit
              bx := ((t[0] * u) + (t[1] * v)) + t[2]
              by := ((t[3] * u) + (t[4] * v)) + t[5]
              cap (s[s.ramp], s[s.bias], s[s.kind] = 0, ax, ay, ar, bx, by, br)
    IF
      lid.x > 0
        box (led, 3, lid.x, lid.y, 2, 2)
      TRUE
        SKIP
:
--}}}
