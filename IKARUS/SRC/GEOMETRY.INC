-- GEOMETRY.INC - displayObject, transformObject and CLIPPING.C for one worker
-- needs PROTOCOL.INC, MATHS.INC, TURN.INC and DRAW.INC (the store)

--{{{  state
INT view.x, view.y, view.z :         -- the observer in his own area
[2][6]INT turn :                     -- sine and cosine of his angles x, y, z. The second one
                                     -- is for the sky, it does not turn around y
[visits.max]INT visits :
BOOL hide :                          -- the panel will be in front of everything
[max]INT qx, qy :
[packet.max]INT out :
INT out.size, out.chunk :            -- words, where the size of the last chunk is
--}}}
--{{{  PROC set.view
PROC set.view (VAL []INT view)
  -- x, y, z, three angles, is there a panel, visits
  SEQ
    view.x := view[0]
    view.y := view[1]
    view.z := view[2]
    SEQ i = 0 FOR 3
      VAL a IS - view[3 + i] :
      SEQ
        turn[0][i] := sine (a)
        turn[0][3 + i] := cosine (a)
    turn[1] := turn[0]
    turn[1][1] := sine (0)
    turn[1][4] := cosine (0)
    hide := view[6] <> 0
    SEQ i = 0 FOR (SIZE view) - 7
      visits[i] := view[7 + i]
:
--}}}
--{{{  PROC look
PROC look (VAL INT dx, dy, dz, VAL [6]INT t, VAL INT size)
  -- the points as the observer sees them: move, then turn around y, x and z
  VAL sx IS t[0] :
  VAL sy IS t[1] :
  VAL sz IS t[2] :
  VAL cx IS t[3] :
  VAL cy IS t[4] :
  VAL cz IS t[5] :
  SEQ i = 0 FOR size
    INT x, y, z, x2, y2, z2, p :
    SEQ
      x := px[i] - dx
      y := py[i] - dy
      z := pz[i] - dz
      p := (x TIMES cy) PLUS (z TIMES sy)
      p := ((p >> 16) >< #8000) - #8000
      x2 := p + p
      p := (z TIMES cy) MINUS (x TIMES sy)
      p := ((p >> 16) >< #8000) - #8000
      z := p + p
      p := (y TIMES cx) MINUS (z TIMES sx)
      p := ((p >> 16) >< #8000) - #8000
      y2 := p + p
      p := (y TIMES sx) PLUS (z TIMES cx)
      p := ((p >> 16) >< #8000) - #8000
      z2 := p + p
      p := (x2 TIMES cz) MINUS (y2 TIMES sz)
      p := ((p >> 16) >< #8000) - #8000
      px[i] := p + p
      p := (x2 TIMES sz) PLUS (y2 TIMES cz)
      p := ((p >> 16) >< #8000) - #8000
      py[i] := p + p
      pz[i] := z2
:
--}}}
--{{{  INT FUNCTION cut
INT FUNCTION cut (VAL INT a1, b1, a2, b2, a)
  -- intersect: the value between b1 and b2 where the other one is a
  INT b :
  VALOF
    IF
      a1 = a2
        b := b1
      TRUE
        b := (((b2 - b1) * (a - a1)) / (a2 - a1)) + b1
    RESULT b
:
--}}}
--{{{  PROC clip.side
PROC clip.side ([]INT ax, ay, bx, by, INT size, VAL INT edge, VAL BOOL upper)
  -- keeps the points with x >= edge, or x <= edge. From a to b. For the other direction the
  -- caller changes x and y
  INT before, n :
  SEQ
    n := 0
    before := size - 1
    SEQ i = 0 FOR size
      BOOL in, was :
      SEQ
        IF
          upper
            SEQ
              in := ax[i] <= edge
              was := ax[before] <= edge
          TRUE
            SEQ
              in := ax[i] >= edge
              was := ax[before] >= edge
        IF
          in = was
            SKIP
          TRUE
            SEQ
              bx[n] := edge
              IF
                upper
                  by[n] := cut (ax[before], ay[before], ax[i], ay[i], edge)
                TRUE
                  by[n] := cut (ax[i], ay[i], ax[before], ay[before], edge)
              n := n + 1
        IF
          in
            SEQ
              bx[n] := ax[i]
              by[n] := ay[i]
              n := n + 1
          TRUE
            SKIP
        before := i
    size := n
:
--}}}
--{{{  shapes for the root
--{{{  PROC flush
PROC flush (CHAN OF PACKET up)
  SEQ
    IF
      out.size > 1
        up ! out.size::out
      TRUE
        SKIP
    out[0] := u.shapes
    out.size := 1
    out.chunk := -1
:
--}}}
--{{{  PROC room.for
PROC room.for (CHAN OF PACKET up, VAL INT words, number)
  -- for a shape of this item. All shapes of an item are in one chunk, if they fit
  SEQ
    IF
      ((out.size + words) + 3) > packet.max
        flush (up)
      TRUE
        SKIP
    IF
      out.chunk < 0
        SEQ
          out[out.size] := number
          out[out.size + 1] := 0
          out[out.size + 2] := 0
          out.chunk := out.size + 1
          out.size := out.size + 3
      TRUE
        SKIP
    out[out.chunk] := out[out.chunk] + words
:
--}}}
--{{{  PROC shape
PROC shape (CHAN OF PACKET up, VAL INT number, kind, colour, size, VAL []INT x, y)
  INT low, high.y, left, right, top :
  SEQ
    top := 0
    low := y[0]
    high.y := y[0]
    left := x[0]
    right := x[0]
    SEQ i = 1 FOR size - 1
      SEQ
        VAL n IS y[i] :
        IF
          n < low
            SEQ
              low := n
              top := i
          n > high.y
            high.y := n
          TRUE
            SKIP
        VAL n IS x[i] :
        IF
          n < left
            left := n
          n > right
            right := n
          TRUE
            SKIP
    IF
      ((low >= high) OR (high.y < 0)) OR ((left >= wide) OR (right < 0))
        SKIP
      hide AND ((low > 60) AND ((right < 143) AND ((low > 104) OR ((left > 41) AND (right < 127)))))
        SKIP                                 -- behind the panel
      TRUE
        SEQ
          IF
            low < 0
              low := 0
            TRUE
              SKIP
          IF
            high.y >= high
              high.y := high - 1
            TRUE
              SKIP
          room.for (up, size + 2, number)
          INT at :
          SEQ
            at := out.size
            out[at] := (kind \/ (size << 8)) \/ ((low << 16) \/ (high.y << 24))
            out[at + 1] := colour
            at := at + 2
            out.size := at + size
            IF
              (kind = s.poly) OR (kind = s.same)
                SEQ
                  SEQ i = top FOR size - top
                    out[(at - top) + i] := x[i] \/ (y[i] << 16)
                  SEQ i = 0 FOR top
                    out[((at + size) - top) + i] := x[i] \/ (y[i] << 16)
              TRUE
                SEQ i = 0 FOR size
                  out[at + i] := (x[i] /\ #FFFF) \/ (y[i] << 16)
:
--}}}
--}}}
--{{{  PROC show.polygon
PROC show.polygon (CHAN OF PACKET up, VAL INT number, type, colours, points)
  -- px, py, pz are as the observer sees them
  INT size :
  SEQ
    size := points
    CASE type
      k.pixel
        SEQ n = 1 FOR points
          VAL i IS points - n :
          VAL z IS pz[i] + 150 :
          IF
            z <= 150
              SKIP
            TRUE
              SEQ
                qx[0] := ((150 * px[i]) / z) + 160
                qy[0] := 100 - ((150 * py[i]) / z)
                IF
                  ((qx[0] >= 0) AND (qx[0] < wide)) AND ((qy[0] >= 0) AND (qy[0] < high))
                    shape (up, number, s.dot, colours /\ #FFFF, 1, qx, qy)
                  TRUE
                    SKIP
      k.circle
        SEQ n = 1 FOR points
          VAL i IS points - n :
          VAL z IS pz[i] + 150 :
          IF
            z <= 150
              SKIP
            TRUE
              INT x, y, d, r, low, last :
              SEQ
                x := ((150 * px[i]) / z) + 160
                y := 100 - ((150 * py[i]) / z)
                d := (150 * (((colours >> 16) >< #8000) - #8000)) / z
                r := d >> 1
                low := y - r
                last := y + r
                IF
                  low < 0
                    low := 0
                  TRUE
                    SKIP
                IF
                  last >= high
                    last := high - 1
                  TRUE
                    SKIP
                IF
                  (d < 0) OR (((low >= high) OR (last < 0)) OR (((x - r) >= wide) OR ((x + r) < 0)))
                    SKIP
                  TRUE
                    SEQ
                      room.for (up, 4, number)
                      out[out.size] := (s.circle \/ (2 << 8)) \/ ((low << 16) \/ (last << 24))
                      out[out.size + 1] := colours /\ #FFFF
                      out[out.size + 2] := (x /\ #FFFF) \/ (y << 16)
                      out[out.size + 3] := d
                      out.size := out.size + 4
      k.texture
        BOOL front :
        SEQ
          front := points = 4
          SEQ i = 0 FOR points
            IF
              pz[i] <= 0
                front := FALSE
              TRUE
                SKIP
          IF
            front
              SEQ
                SEQ i = 0 FOR 4
                  VAL z IS pz[i] + 150 :
                  SEQ
                    qx[i] := ((150 * px[i]) / z) + 160
                    qy[i] := 100 - ((150 * py[i]) / z)
                shape (up, number, s.texture, colours >> 16, 4, qx, qy)
            TRUE
              SKIP
      ELSE
        --{{{  polygon, polyline
        INT all, any :
        SEQ
          any := 0
          all := -1
          SEQ i = 0 FOR size
            SEQ
              any := any \/ pz[i]
              all := all /\ pz[i]
          IF
            all < 0
              size := 0                      -- all behind him
            TRUE
              SEQ
                IF
                  any < 0
                    --{{{  a part is behind him
                    [max]INT z :
                    INT before, n :
                    SEQ
                      n := 0
                      before := size - 1
                      SEQ i = 0 FOR size
                        SEQ
                          IF
                            (pz[i] >= 0) = (pz[before] >= 0)
                              SKIP
                            TRUE
                              SEQ
                                qx[n] := cut (pz[i], px[i], pz[before], px[before], 0)
                                qy[n] := cut (pz[i], py[i], pz[before], py[before], 0)
                                z[n] := 0
                                n := n + 1
                          IF
                            pz[i] >= 0
                              SEQ
                                qx[n] := px[i]
                                qy[n] := py[i]
                                z[n] := pz[i]
                                n := n + 1
                            TRUE
                              SKIP
                          before := i
                      size := n
                      SEQ i = 0 FOR size
                        VAL d IS z[i] + 150 :
                        SEQ
                          px[i] := ((150 * qx[i]) / d) + 160
                          py[i] := 100 - ((150 * qy[i]) / d)
                    --}}}
                  TRUE
                    SEQ i = 0 FOR size
                      VAL d IS pz[i] + 150 :
                      SEQ
                        px[i] := ((150 * px[i]) / d) + 160
                        py[i] := 100 - ((150 * py[i]) / d)
                --{{{  which sides of the screen does it cross?
                all := #F
                any := 0
                SEQ i = 0 FOR size
                  VAL x IS px[i] :
                  VAL y IS py[i] :
                  INT code :
                  SEQ
                    IF
                      x < 0
                        code := 1
                      x >= wide
                        code := 2
                      TRUE
                        code := 0
                    IF
                      y < 0
                        code := code \/ 4
                      y >= high
                        code := code \/ 8
                      TRUE
                        SKIP
                    any := any \/ code
                    all := all /\ code
                --}}}
                IF
                  (all <> 0) OR (size < 2)
                    size := 0
                  any = 0
                    SKIP
                  TRUE
                    SEQ
                      IF
                        (any /\ 3) <> 0
                          SEQ
                            clip.side (px, py, qx, qy, size, 0, FALSE)
                            IF
                              size >= 2
                                clip.side (qx, qy, px, py, size, wide - 1, TRUE)
                              TRUE
                                size := 0
                        TRUE
                          SKIP
                      IF
                        ((any /\ 12) <> 0) AND (size >= 2)
                          SEQ
                            clip.side (py, px, qy, qx, size, 0, FALSE)
                            IF
                              size >= 2
                                clip.side (qy, qx, py, px, size, high - 1, TRUE)
                              TRUE
                                size := 0
                        TRUE
                          SKIP
          IF
            size < 2
              SKIP
            type = k.polygon
              VAL first IS colours /\ #FFFF :
              INT kind :
              SEQ
                kind := s.poly
                IF
                  (first <> (colours >> 16)) OR (((first >> 8) = 1) OR ((first >> 8) = 2))
                    SKIP
                  TRUE
                    kind := s.same
                shape (up, number, kind, colours, size, px, py)
            TRUE
              shape (up, number, s.line, colours /\ #FFFF, size, px, py)
        --}}}
:
--}}}
--{{{  PROC show.object
PROC show.object (CHAN OF PACKET up, VAL INT number, VAL INT object, how)
  -- number: its place in the order from far to near. object, how: see PROTOCOL.INC
  VAL first IS (how >> 8) /\ #FF :
  VAL second IS (how >> 16) /\ #FF :
  VAL visit IS visits[how /\ #FF] :
  VAL still IS first = no.step :
  INT at, vx, vy, vz, sky, dist :
  BOOL seen :
  SEQ
    at := object
    out.chunk := -1
    sky := 0
    --{{{  the observer, as seen from this area
    IF
      visit < v.sky
        SEQ
          vx := view.x - (((visit /\ #FF) - 32) * area.wide)
          vy := view.y
          vz := view.z - (((visit >> 8) - 32) * area.wide)
      TRUE
        SEQ
          vx := 0
          vy := 0
          vz := 0
          IF
            visit = v.sky
              sky := 1
            TRUE
              SKIP
    --}}}
    --{{{  distance of its middle
    px[0] := pool[at + 1]
    py[0] := pool[at + 2]
    pz[0] := pool[at + 3]
    IF
      first <> no.step
        SEQ
          do.step (steps[first], 1)
          IF
            second <> no.step
              do.step (steps[second], 1)
            TRUE
              SKIP
      TRUE
        SKIP
    IF
      visit < v.sky
        VAL dx IS px[0] - vx :
        VAL dy IS py[0] - vy :
        VAL dz IS pz[0] - vz :
        dist := ((dx TIMES dx) PLUS (dy TIMES dy)) PLUS (dz TIMES dz)
      TRUE
        dist := 0
    --}}}
    --{{{  can it be on the screen at all?
    seen := TRUE
    VAL radius IS pool[at] :
    IF
      radius < 0
        SKIP
      TRUE
        INT x, y, z :
        VAL r IS radius + 10 :
        SEQ
          look (vx, vy, vz, turn[sky], 1)
          x := px[0]
          y := py[0]
          IF
            x < 0
              x := - x
            TRUE
              SKIP
          IF
            y < 0
              y := - y
            TRUE
              SKIP
          z := pz[0] + 150
          IF
            (z + r) < 150
              seen := FALSE
            ((150 * x) - (161 * z)) > (221 * r)
              seen := FALSE
            ((150 * y) - (101 * z)) > (182 * r)
              seen := FALSE
            TRUE
              SKIP
    --}}}
    IF
      seen
        BOOL last :                          -- was the polygon before this one visible?
        SEQ
          last := FALSE
          at := at + 4
          WHILE pool[at] <> 0
            INT head, size, type, check, colours, limit, points :
            SEQ
              head := pool[at]
              size := head /\ #FF
              type := (head >> 8) /\ #F
              check := (head >> 12) /\ #F
              colours := pool[at + 1]
              limit := ((head >> 16) >< #8000) - #8000
              points := at + 2
              --{{{  distance, and what is known without the points
              IF
                (limit >= 0) = (dist > (limit * limit))
                  last := FALSE
                check = c.no
                  last := TRUE
                check = c.surface
                  SKIP
                check = c.check
                  last := TRUE
                TRUE
                  last := FALSE
              --}}}
              IF
                last
                  SEQ
                    --{{{  get the points
                    INT p :
                    SEQ
                      p := points
                      SEQ n = 0 FOR size >> 1
                        INT a, b, c, i :
                        SEQ
                          a := pool[p]
                          b := pool[p + 1]
                          c := pool[p + 2]
                          i := n + n
                          px[i] := ((a /\ #FFFF) >< #8000) - #8000
                          py[i] := ((a >> 16) >< #8000) - #8000
                          pz[i] := ((b /\ #FFFF) >< #8000) - #8000
                          px[i + 1] := ((b >> 16) >< #8000) - #8000
                          py[i + 1] := ((c /\ #FFFF) >< #8000) - #8000
                          pz[i + 1] := ((c >> 16) >< #8000) - #8000
                          p := p + 3
                      IF
                        (size /\ 1) = 0
                          SKIP
                        TRUE
                          VAL i IS size - 1 :
                          SEQ
                            px[i] := ((pool[p] /\ #FFFF) >< #8000) - #8000
                            py[i] := ((pool[p] >> 16) >< #8000) - #8000
                            pz[i] := ((pool[p + 1] /\ #FFFF) >< #8000) - #8000
                    --}}}
                    IF
                      still
                        SKIP
                      TRUE
                        SEQ
                          do.step (steps[first], size)
                          IF
                            second <> no.step
                              do.step (steps[second], size)
                            TRUE
                              SKIP
                    IF
                      check = c.check
                        --{{{  testVisible: do we see its front side? 16 bits as in the assembler
                        VAL ax IS px[1] - px[0] :
                        VAL ay IS py[1] - py[0] :
                        VAL az IS pz[1] - pz[0] :
                        VAL bx IS px[2] - px[0] :
                        VAL by IS py[2] - py[0] :
                        VAL bz IS pz[2] - pz[0] :
                        VAL nx IS ((((ay TIMES bz) MINUS (az TIMES by)) >> 8) /\ #FFFF) :
                        VAL ny IS ((((az TIMES bx) MINUS (ax TIMES bz)) >> 8) /\ #FFFF) :
                        VAL nz IS ((((ax TIMES by) MINUS (ay TIMES bx)) >> 8) /\ #FFFF) :
                        VAL tx IS (px[0] - vx) TIMES ((nx >< #8000) - #8000) :
                        VAL ty IS (py[0] - vy) TIMES ((ny >< #8000) - #8000) :
                        VAL tz IS (pz[0] - vz) TIMES ((nz >< #8000) - #8000) :
                        last := ((tx PLUS ty) PLUS tz) < 0
                        --}}}
                      TRUE
                        SKIP
                    IF
                      last AND (size > 0)
                        SEQ
                          look (vx, vy, vz, turn[sky], size)
                          show.polygon (up, number, type, colours, size)
                      TRUE
                        SKIP
                TRUE
                  SKIP
              at := points + (((3 * size) + 1) >> 1)
      TRUE
        SKIP
:
--}}}
