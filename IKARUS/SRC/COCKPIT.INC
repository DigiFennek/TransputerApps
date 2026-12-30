-- COCKPIT.INC - COCKPIT.C for one worker, and what has changed on his lines
-- needs PROTOCOL.INC, MATHS.INC, DRAW.INC and STATUS.INC

INT panel.at :                       -- in the store: 36 words for each of my lines
VAL grey    IS #C0 :
VAL up.white IS grey + 15 :

--{{{  PROC pointer
PROC pointer (VAL INT x, y, angle, length, colour)
  -- drawPointer
  VAL a IS (1800 - angle) \ 3600 :
  SEQ
    draw.line (x, y, down (sine.of (a, length << 8), 8) + x, down (cosine.of (a, length << 8), 8) + y, colour)
    draw.circle (x, y, 4, grey + 6)
:
--}}}
--{{{  PROC horizon
PROC horizon (VAL INT x, y, angle.x, angle.z)
  INT a, b, x1, y1, x2, y2 :
  [4]INT points :
  --{{{  PROC end
  PROC end (VAL INT px, INT ex, ey)
    -- one end of the line, 5000 in front
    INT h :
    SEQ
      h := part (- (5000 * sine (a)))
      ex := (part ((px * cosine (b)) - (h * sine (b))) / 100) + x
      ey := (part ((px * sine (b)) + (h * cosine (b))) / 100) + y
  :
  --}}}
  --{{{  PROC fill
  PROC fill (VAL INT colour)
    INT top :
    SEQ
      top := 0
      SEQ i = 1 FOR 3
        IF
          (points[i] >> 16) < (points[top] >> 16)
            top := i
          TRUE
            SKIP
      draw.poly (points, top, high - 1, FALSE, colour, grey + 14)
  :
  --}}}
  SEQ
    IF
      angle.x > 1800
        a := minmax (angle.x, 3500, 3600)
      TRUE
        a := minmax (angle.x, 0, 100)
    IF
      angle.z > 1800
        b := minmax (angle.z, 3500, 3600)
      TRUE
        b := minmax (angle.z, 0, 100)
    end (2500, x1, y1)
    end (-2500, x2, y2)
    points[0] := x1 \/ (y1 << 16)
    points[1] := x2 \/ (y2 << 16)
    points[2] := (x - 20) \/ ((y - 20) << 16)
    points[3] := (x + 20) \/ ((y - 20) << 16)
    fill (#A8)
    points[2] := (x - 20) \/ ((y + 20) << 16)
    points[3] := (x + 20) \/ ((y + 20) << 16)
    fill (#98)
:
--}}}
--{{{  PROC compass
PROC compass (VAL INT x, y, angle)
  VAL s IS sine (- angle) :
  VAL c IS cosine (- angle) :
  VAL ex IS [-1700, -1700, 1700, 1700] :
  VAL ey IS [-1700, 1700, 1700, -1700] :
  [4]INT points :
  SEQ
    SEQ i = 0 FOR 4
      VAL px IS ((part ((ex[i] * c) - (ey[i] * s)) / 100) + x) + 1 :
      VAL py IS ((part ((ex[i] * s) + (ey[i] * c)) / 100) + y) + 1 :
      points[i] := px \/ (py << 16)
    IF
      texture[compass.number][1] > 0
        draw.texture (points, compass.number)
      TRUE
        SKIP
:
--}}}
--{{{  PROC sign
PROC sign (VAL INT x, y, size, VAL []INT map)
  -- six lines, eight pixels in each word
  SEQ j = 0 FOR 6
    IF
      next.mine[y + j] = (y + j)
        SEQ i = 0 FOR size
          VAL n IS (j * size) + i :
          VAL c IS (map[n >> 3] >> ((n /\ 7) << 2)) /\ #F :
          IF
            c = 10
              SKIP
            TRUE
              span (x + i, x + i, y + j, map.colours[c])
      TRUE
        SKIP
:
--}}}
--{{{  PROC draw.cockpit
PROC draw.cockpit (VAL []INT p)
  VAL flags IS p[p.flags] :
  VAL power IS p[p.power] :
  SEQ
    IF
      (flags /\ f.cracks) = 0
        SKIP
      TRUE
        VAL cracks IS [[  0,  40,  80,   0, grey + 15], [  0, 140, 160,  90, grey + 13],
                       [ 50, 120, 170, 199, grey + 14], [140, 180, 310,   0, grey + 11],
                       [120,   0, 180, 140, grey + 15], [240,   0, 290, 150, grey + 14],
                       [260,  60, 130,  20, grey + 13], [319, 199, 280, 160, grey + 13],
                       [240, 199, 319, 120, grey + 12]] :
        SEQ i = 0 FOR SIZE cracks
          draw.line (cracks[i][0], cracks[i][1], cracks[i][2], cracks[i][3], cracks[i][4])
    IF
      (flags /\ f.panel) = 0
        SKIP
      TRUE
        INT y :
        SEQ
          horizon (111, 88, p[p.angle.x], p[p.angle.z])
          compass (24, 88, p[p.angle.y])
          --{{{  the panel, 0 is transparent
          y := next.mine[60]
          WHILE y < high
            INT from, to :
            SEQ
              from := pool.base PLUS ((panel.at + ((y / workers) * 36)) * 4)
              to := line.at[y]
              SEQ i = 0 FOR 144
                INT c :
                SEQ
                  ASM
                    LDL i
                    LDL from
                    BSUB
                    LB
                    STL c
                  IF
                    c = 0
                      SKIP
                    TRUE
                      ASM
                        LDL c
                        LDL i
                        LDL to
                        BSUB
                        SB
              y := y + workers
          --}}}
          --{{{  tube
          y := next.mine[110]
          WHILE y <= 130
            SEQ
              span (144, 319, y, #80 + cosine.of ((75 * (y - 110)) - 750, 15))
              y := y + workers
          --}}}
          VAL speed IS p[p.speed] * 20 :
          pointer (67, 88, minmax (speed, 0, 30000) - 1800, 13, up.white)
          pointer (24, 130, power << 2, 13, up.white)
          pointer (110, 130, p[p.height] / 10, 11, grey + 12)
          pointer (110, 130, p[p.height], 13, up.white)
          pointer (67, 130, minmax (p[p.climb] * 40, -1700, 1700) - 900, 13, up.white)
          pointer (26, 169, minmax (power, 100, 30000) - 1000, 10, up.white)
          pointer (26, 175, minmax (power, 300, 30000) - 2100, 10, up.white)
          pointer (117, 172, (p[p.fuel] / 30) - 1350, 13, up.white)
          pointer (67 - (p[p.dir.y] / 12), 172 - (p[p.dir.x] / 6), 0, 0, grey + 13)
    IF
      (flags /\ f.landing) <> 0
        sign (9, 193, 31, landing.map)
      TRUE
        SKIP
    IF
      (flags /\ f.pilot) <> 0
        sign (9, 193, 31, pilot.map)
      TRUE
        SKIP
    IF
      (flags /\ f.off) <> 0
        sign (49, 193, 19, off.map)
      TRUE
        SKIP
:
--}}}
--{{{  PROC send.runs
PROC send.runs (CHAN OF PACKET up, VAL BOOL all)
  -- compares my lines with the last picture. A short gap is not worth a new run
  VAL row IS wide / 4 :
  VAL gap IS 8 :
  --{{{  PROC run
  PROC run (VAL INT line, from, to)
    VAL size IS to - from :
    SEQ
      IF
        ((out.size + size) + 1) > packet.max
          SEQ
            up ! out.size::out
            out.size := 1
        TRUE
          SKIP
      out[0] := u.runs
      out[out.size] := (((me + (line * workers)) * row) + from) \/ (size << 16)
      [out FROM out.size + 1 FOR size] := [pool FROM (line * row) + from FOR size]
      out.size := (out.size + 1) + size
  :
  --}}}
  SEQ
    out[0] := u.runs
    out.size := 1
    SEQ l = 0 FOR lines
      VAL now IS l * row :
      VAL old IS now + (lines * row) :
      INT from, last :
      SEQ
        IF
          all
            SEQ
              from := 0
              last := row - 1
          TRUE
            SEQ
              from := -1
              last := 0
              SEQ i = 0 FOR row
                IF
                  pool[now + i] = pool[old + i]
                    SKIP
                  from < 0
                    SEQ
                      from := i
                      last := i
                  (i - last) > gap
                    SEQ
                      run (l, from, last + 1)
                      from := i
                      last := i
                  TRUE
                    last := i
        IF
          from < 0
            SKIP
          TRUE
            SEQ
              run (l, from, last + 1)
              move (pool.base PLUS (now * 4), pool.base PLUS (old * 4), wide)
    IF
      out.size > 1
        up ! out.size::out
      TRUE
        SKIP
:
--}}}
