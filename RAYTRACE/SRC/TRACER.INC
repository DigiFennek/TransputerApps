-- TRACER.INC - calculates tiles of the picture, needs PROTOCOL.INC and COLOURS.INC

--{{{  PROC painter
PROC painter (VAL INT me, workers, CHAN OF INT ask, reply, CHAN OF DOWN work, CHAN OF UP done)

  VAL REAL32 zero IS 0.0(REAL32) :
  VAL REAL32 one  IS 1.0(REAL32) :
  VAL max.fine IS 4 :
  VAL max.tiles IS 6144 :            -- 1024 x 768

  --{{{  balls, sorted by how often they are needed
  [max.balls][4]REAL32 ball :        -- x, y, z, square of the radius
  [max.balls][6]REAL32 skin :        -- 1 / radius, mirror, more of it at the edge, colour
  [2][max.balls][4]REAL32 near :     -- from the eye to the ball, distance, all squares:
                                     -- 0: the ball, 1: its image below the floor
  [3][max.balls][4]INT box :         -- left, right, top, bottom in the picture, for
                                     -- 0: ball, 1: image, 2: shadow
  [k.words]REAL32 list :             -- the same for KERNEL.INC
  REAL32 reach :                     -- farther away from the middle there is no shadow, squared
  INT balls :
  --}}}
  --{{{  camera
  REAL32 ex, ey, ez, rx, rz, ux, uy, uz, ax, ay, az :      -- eye, right, up, ahead
  REAL32 pixel :                     -- size of a pixel at the distance 1
  REAL32 mid.x, mid.y :
  INT wide, high, depth, lines.now :
  INT fine, half :                   -- rays for each pixel, and pixels for each ray
  REAL32 scale :                     -- fine / half
  --}}}
  --{{{  tables
  [sky.steps + 1][3]REAL32 sky :
  [sky.steps + 1]INT sky.word :
  [floor.steps][4]INT floor.word :
  [floor.steps]REAL32 gloss :
  [floor.steps / 4][4][3]REAL32 floor :
  [4][4]INT dither :
  --}}}
  --{{{  who does what
  [max.tiles]BYTE cost :
  [max.tiles]INT16 order :           -- my tiles, the most expensive first
  INT mine :
  --}}}
  INT rays :
  [scene.size]INT scene :

  --{{{  PROC prepare
  PROC prepare ()
    -- a new scene: where are the balls, their images in the floor and their shadows?
    VAL REAL32 lean.x IS sun.x / sun.y :
    VAL REAL32 lean.z IS sun.z / sun.y :
    REAL32 focus, half.x, half.z :
    --{{{  PROC edges
    PROC edges (VAL REAL32 side, depth, r, mid, scale, VAL INT size, INT from, to)
      -- of a ball, exact: tangents from the eye. Everything is seen in one plane
      REAL32 d, root, a, b, low, high :
      SEQ
        d := (depth * depth) - (r * r)
        root := (side * side) + d
        root := SQRT (root)
        a := side * depth
        b := r * root
        low := mid + (((a - b) / d) * scale)
        high := mid + (((a + b) / d) * scale)
        VAL REAL32 most IS REAL32 ROUND size :
        SEQ
          IF
            low <= zero
              from := 0
            low >= most
              from := size
            TRUE
              from := INT TRUNC low
          IF
            high <= zero
              to := 0
            high >= most
              to := size
            TRUE
              to := (INT TRUNC high) + 1
    :
    --}}}
    --{{{  PROC ball.box
    PROC ball.box (VAL REAL32 vx, vy, vz, r, [4]INT edge)
      -- vx, vy, vz: from the eye to the ball
      REAL32 side, height, ahead :
      SEQ
        ahead := ((vx * ax) + (vy * ay)) + (vz * az)
        side := (vx * rx) + (vz * rz)
        height := ((vx * ux) + (vy * uy)) + (vz * uz)
        IF
          ahead < (-r)
            SEQ i = 0 FOR 4
              edge[i] := 0
          ahead < (r * 1.02(REAL32))
            SEQ
              edge[0] := 0
              edge[1] := wide
              edge[2] := 0
              edge[3] := high
          TRUE
            SEQ
              edges (side, ahead, r, mid.x, focus, wide, edge[0], edge[1])
              edges (-height, ahead, r, mid.y, focus, high, edge[2], edge[3])
    :
    --}}}
    --{{{  PROC shadow.box
    PROC shadow.box (VAL REAL32 bx, by, bz, r, [4]INT edge)
      -- the shadow is an ellipse. The corners of a rectangle around it
      REAL32 vx, vz, x, y, depth, left, right, top, bottom :
      BOOL ok :
      --{{{  PROC limit
      PROC limit (VAL REAL32 value, VAL INT size, more, INT n)
        IF
          value <= zero
            n := 0
          value >= (REAL32 ROUND size)
            n := size
          TRUE
            n := (INT TRUNC value) + more
      :
      --}}}
      SEQ
        ok := TRUE
        left := 1.0E+6(REAL32)
        right := -1.0E+6(REAL32)
        top := 1.0E+6(REAL32)
        bottom := -1.0E+6(REAL32)
        SEQ i = 0 FOR 4
          SEQ
            vx := (bx - (by * lean.x)) - ex
            vz := (bz - (by * lean.z)) - ez
            IF
              (i /\ 1) = 0
                vx := vx - (half.x * r)
              TRUE
                vx := vx + (half.x * r)
            IF
              i < 2
                vz := vz - (half.z * r)
              TRUE
                vz := vz + (half.z * r)
            depth := ((vx * ax) + (vz * az)) - (ey * ay)
            IF
              depth < 0.2(REAL32)
                ok := FALSE
              TRUE
                SEQ
                  depth := focus / depth
                  x := mid.x + (((vx * rx) + (vz * rz)) * depth)
                  y := mid.y - ((((vx * ux) + (vz * uz)) - (ey * uy)) * depth)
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
                    y < top
                      top := y
                    TRUE
                      SKIP
                  IF
                    y > bottom
                      bottom := y
                    TRUE
                      SKIP
        IF
          ok
            SEQ
              limit (left, wide, 0, edge[0])
              limit (right, wide, 1, edge[1])
              limit (top, high, 0, edge[2])
              limit (bottom, high, 1, edge[3])
          TRUE
            SEQ
              edge[0] := 0
              edge[1] := wide
              edge[2] := 0
              edge[3] := high
    :
    --}}}
    SEQ
      --{{{  camera
      fine := scene[s.fine]
      half := 1
      IF
        fine = 0
          SEQ
            fine := 1
            half := 2
        TRUE
          SKIP
      scale := (REAL32 ROUND fine) / (REAL32 ROUND half)
      wide := scene[s.wide]
      high := scene[s.high]
      depth := scene[s.depth]
      balls := scene[s.balls]
      VAL [3]REAL32 eye RETYPES [scene FROM s.eye FOR 3] :
      VAL [3]REAL32 right RETYPES [scene FROM s.right FOR 3] :
      VAL [3]REAL32 up RETYPES [scene FROM s.up FOR 3] :
      VAL [3]REAL32 ahead RETYPES [scene FROM s.ahead FOR 3] :
      VAL REAL32 f RETYPES scene[s.focus] :
      SEQ
        ex := eye[0]
        ey := eye[1]
        ez := eye[2]
        rx := right[0]
        rz := right[2]
        ux := up[0]
        uy := up[1]
        uz := up[2]
        ax := ahead[0]
        ay := ahead[1]
        az := ahead[2]
        focus := f
      pixel := one / (focus * scale)
      mid.x := (REAL32 ROUND wide) * 0.5(REAL32)
      mid.y := (REAL32 ROUND high) * 0.5(REAL32)
      IF
        lines.now = high
          SKIP
        TRUE
          SEQ
            lines.now := high
            make.floor (sky, REAL32 ROUND high, floor.word, gloss, floor)
      --}}}
      half.x := one + (lean.x * lean.x)
      half.x := SQRT (half.x)
      half.z := one + (lean.z * lean.z)
      half.z := SQRT (half.z)
      reach := zero
      SEQ i = 0 FOR balls
        VAL [b.size]REAL32 b RETYPES [scene FROM s.head + (i * b.size) FOR b.size] :
        VAL REAL32 r IS b[b.radius] :
        REAL32 vx, vy, vz, far :
        SEQ
          ball[i][0] := b[b.x]
          ball[i][1] := b[b.y]
          ball[i][2] := b[b.z]
          ball[i][3] := r * r
          VAL k IS i * k.size :
          VAL REAL32 x IS b[b.x] :
          VAL REAL32 y IS b[b.y] :
          VAL REAL32 z IS b[b.z] :
          SEQ
            list[k] := x
            list[k + 1] := y
            list[k + 2] := z
            list[k + k.edge] := (((x * x) + (y * y)) + (z * z)) - (r * r)
            list[k + k.sun] := ((x * sun.x) + (y * sun.y)) + (z * sun.z)
            far := (x * x) + (z * z)
            far := (SQRT (far)) + ((y + (r + r)) * 1.35(REAL32))     -- the sun stands 49 degrees high
            IF
              far > reach
                reach := far
              TRUE
                SKIP
          skin[i][0] := one / r
          skin[i][1] := b[b.mirror]
          skin[i][2] := 0.6(REAL32) - (0.48(REAL32) * b[b.mirror])
          skin[i][3] := b[b.red] * full
          skin[i][4] := b[b.green] * full
          skin[i][5] := b[b.blue] * full
          vx := b[b.x] - ex
          vy := b[b.y] - ey
          vz := b[b.z] - ez
          near[0][i][0] := vx
          near[0][i][1] := vy
          near[0][i][2] := vz
          near[0][i][3] := (((vx * vx) + (vy * vy)) + (vz * vz)) - (r * r)
          ball.box (vx, vy, vz, r, box[0][i])
          -- seen from below the floor
          vy := b[b.y] + ey
          near[1][i][0] := vx
          near[1][i][1] := vy
          near[1][i][2] := vz
          near[1][i][3] := (((vx * vx) + (vy * vy)) + (vz * vz)) - (r * r)
          ball.box (vx, -vy, vz, r, box[1][i])
          shadow.box (b[b.x], b[b.y], b[b.z], r, box[2][i])
      reach := reach * reach
  :
  --}}}
  --{{{  PROC share
  PROC share ()
    -- Which tiles are mine? All transputers calculate the same plan, so nobody has to ask.
    -- The expensive ones are dealt like cards, then the cheaper ones and so on
    VAL across IS wide / tile.x :
    VAL tiles IS across * (high / tile.y) :
    VAL levels IS 16 :
    [levels]INT start :
    INT sum, n :
    SEQ
      SEQ i = 0 FOR tiles
        cost[i] := 0(BYTE)
      --{{{  estimate
      SEQ kind = 0 FOR 3
        SEQ b = 0 FOR balls
          VAL [4]INT e IS box[kind][b] :
          IF
            (e[0] >= e[1]) OR (e[2] >= e[3])
              SKIP
            TRUE
              INT inside, x0, x1, y0, y1 :
              SEQ
                IF
                  kind = 2
                    inside := 1
                  skin[b][1] > 0.5(REAL32)
                    inside := 4
                  skin[b][1] < 0.1(REAL32)
                    inside := 2
                  TRUE
                    inside := 3
                x0 := e[0] / tile.x
                x1 := (e[1] + (tile.x - 1)) / tile.x
                y0 := e[2] / tile.y
                y1 := (e[3] + (tile.y - 1)) / tile.y
                VAL sx IS (e[1] - e[0]) + 1 :
                VAL sy IS (e[3] - e[2]) + 1 :
                SEQ y = y0 FOR y1 - y0
                  -- place of the tile in the ellipse, 256 is the edge
                  VAL v IS ((((((y * 2) + 1) * tile.y) - (e[2] + e[3])) * 256) / sy) :
                  VAL vv IS v * v :
                  SEQ x = x0 FOR x1 - x0
                    VAL u IS ((((((x * 2) + 1) * tile.x) - (e[0] + e[1])) * 256) / sx) :
                    VAL d IS (u * u) + vv :
                    VAL at IS (y * across) + x :
                    INT c :
                    SEQ
                      c := INT cost[at]
                      IF
                        d < 40000
                          c := c + (inside * 2)
                        d < 100000
                          c := c + inside
                        TRUE
                          SKIP
                      IF
                        c > (levels - 1)
                          c := levels - 1
                        TRUE
                          SKIP
                      cost[at] := BYTE c
      --}}}
      --{{{  deal
      SEQ i = 0 FOR levels
        start[i] := 0
      SEQ i = 0 FOR tiles
        VAL c IS INT cost[i] :
        start[c] := start[c] + 1
      sum := 0
      SEQ i = 0 FOR levels
        VAL c IS (levels - 1) - i :
        SEQ
          n := start[c]
          start[c] := sum
          sum := sum + n
      SEQ i = 0 FOR (tiles / workers) + 1
        order[i] := -1(INT16)
      SEQ i = 0 FOR tiles
        VAL c IS INT cost[i] :
        SEQ
          n := start[c]
          start[c] := n + 1
          VAL round IS n / workers :
          VAL place IS n - (round * workers) :
          IF
            (((round /\ 1) = 0) AND (place = me)) OR (((round /\ 1) = 1) AND (place = ((workers - 1) - me)))
              order[round] := INT16 i            -- to and fro, or the first gets the best
            TRUE
              SKIP
      mine := tiles / workers
      IF
        order[mine] >= 0(INT16)
          mine := mine + 1
        TRUE
          SKIP
      --}}}
  :
  --}}}
  --{{{  PROC follow
  PROC follow (VAL REAL32 from.x, from.y, from.z, to.x, to.y, to.z, VAL INT first,
               VAL REAL32 far, part, VAL INT times, [3]REAL32 sum)
    -- a ray that has hit the ball first at the distance far. Its colour * part is added
    -- to sum. times: how often it may be reflected
    REAL32 ox, oy, oz, dx, dy, dz :  -- the ray
    REAL32 px, py, pz, nx, ny, nz :  -- a point of the ball, direction of its surface
    REAL32 t, weight, v, l, k, s :
    REAL32 red, green, blue :
    INT who, next, left, number :
    BOOL going, dark :
    VAL [][4]REAL32 all IS ball :
    SEQ
      red := sum[0]
      green := sum[1]
      blue := sum[2]
      ox := from.x
      oy := from.y
      oz := from.z
      dx := to.x
      dy := to.y
      dz := to.z
      who := first
      t := far
      weight := part
      left := times
      number := balls
      rays := rays + 1
      going := TRUE
      WHILE going
        SEQ
          next := who
          VAL b IS all[who] :
          VAL m IS skin[who] :
          SEQ
            --{{{  the point and the new direction
            px := ox + (dx * t)
            py := oy + (dy * t)
            pz := oz + (dz * t)
            nx := (px - b[0]) * m[0]
            ny := (py - b[1]) * m[0]
            nz := (pz - b[2]) * m[0]
            v := ((nx * dx) + (ny * dy)) + (nz * dz)
            s := v + v
            dx := dx - (s * nx)
            dy := dy - (s * ny)
            dz := dz - (s * nz)
            --}}}
            --{{{  light of the ball itself
            l := ((nx * sun.x) + (ny * sun.y)) + (nz * sun.z)
            dark := TRUE
            IF
              l > zero
                SEQ
                  in.shadow (list, px, py, pz, number, who, dark)
                  rays := rays + 1
              TRUE
                SKIP
            s := 0.34(REAL32) + (0.14(REAL32) * ny)
            IF
              dark
                SKIP
              TRUE
                s := s + (0.75(REAL32) * l)
            v := one + v                       -- v was negative: 0 in the middle, 1 at the edge
            k := m[1] + (m[2] * ((v * v) * v))
            s := (s * weight) * (one - k)
            red := red + (s * m[3])
            green := green + (s * m[4])
            blue := blue + (s * m[5])
            --}}}
            --{{{  the sun on it
            IF
              dark OR (m[1] > 0.5(REAL32))
                SKIP
              TRUE
                SEQ
                  s := ((dx * sun.x) + (dy * sun.y)) + (dz * sun.z)
                  IF
                    s > 0.9(REAL32)
                      SEQ
                        s := (s - 0.9(REAL32)) * 10.0(REAL32)
                        s := s * s
                        s := s * s
                        s := (s * s) * (weight * (0.8(REAL32) * full))
                        red := red + s
                        green := green + s
                        blue := blue + s
                    TRUE
                      SKIP
            --}}}
            weight := weight * k
            IF
              (left = 0) OR (m[1] < 0.1(REAL32))
                --{{{  dull, or the end: only the sky
                INT at :
                SEQ
                  going := FALSE
                  at := 0
                  IF
                    dy > zero
                      at := INT TRUNC (dy * 127.9(REAL32))
                    TRUE
                      SKIP
                  VAL c IS sky[at] :
                  SEQ
                    red := red + (weight * c[0])
                    green := green + (weight * c[1])
                    blue := blue + (weight * c[2])
                --}}}
              TRUE
                SEQ
                  next.ball (list, px, py, pz, dx, dy, dz, number, who, next, t)
                  rays := rays + 1
                  IF
                    next >= 0
                      SEQ
                        ox := px
                        oy := py
                        oz := pz
                        left := left - 1
                    dy >= zero
                      --{{{  sky, with the sun in it
                      INT at :
                      SEQ
                        going := FALSE
                        at := INT TRUNC (dy * 127.9(REAL32))
                        s := ((dx * sun.x) + (dy * sun.y)) + (dz * sun.z)
                        IF
                          s > 0.9(REAL32)
                            SEQ
                              s := (s - 0.9(REAL32)) * 10.0(REAL32)
                              s := s * s
                              s := s * s
                              s := (s * s) * (1.2(REAL32) * full)
                          TRUE
                            s := zero
                        VAL c IS sky[at] :
                        SEQ
                          red := red + (weight * (c[0] + s))
                          green := green + (weight * (c[1] + s))
                          blue := blue + (weight * (c[2] + s))
                      --}}}
                    TRUE
                      --{{{  floor
                      INT at, colour :
                      SEQ
                        going := FALSE
                        IF
                          py < 0.002(REAL32)
                            py := 0.002(REAL32)
                          TRUE
                            SKIP
                        s := (-dy) / py                -- 1 / distance
                        colour := 0
                        IF
                          s < far.part
                            at := 1
                          TRUE
                            INT x, z :
                            SEQ
                              t := one / s
                              px := px + (dx * t)
                              pz := pz + (dz * t)
                              -- whole numbers below zero, too
                              x := INT TRUNC (px + 4096.0(REAL32))
                              z := INT TRUNC (pz + 4096.0(REAL32))
                              colour := (x + z) /\ 1
                              dark := FALSE
                              IF
                                ((px * px) + (pz * pz)) < reach
                                  SEQ
                                    in.shadow (list, px, zero, pz, number, -1, dark)
                                    rays := rays + 1
                                TRUE
                                  SKIP
                              IF
                                dark
                                  colour := colour + 2
                                TRUE
                                  SKIP
                              IF
                                s >= 0.49(REAL32)
                                  at := (floor.steps / 4) - 3
                                TRUE
                                  at := INT TRUNC (s * 256.0(REAL32))
                        VAL c IS floor[at][colour] :
                        SEQ
                          red := red + (weight * c[0])
                          green := green + (weight * c[1])
                          blue := blue + (weight * c[2])
                      --}}}
          who := next
      sum[0] := red
      sum[1] := green
      sum[2] := blue
  :
  --}}}
  --{{{  PROC paint
  PROC paint (VAL INT number, [tile.words]INT pixels)
    VAL across IS wide / tile.x :
    VAL left IS (number \ across) * tile.x :
    VAL top  IS (number / across) * tile.y :
    [3][max.balls]INT some :         -- balls, images and shadows that may be in this tile
    [3]INT count :
    [3][2]INT part :                 -- and in which columns
    [tile.y][tile.x]BYTE dots RETYPES pixels :
    VAL n IS (tile.x * fine) / half :          -- rays in a line
    --{{{  PROC line
    PROC line (VAL INT y, []INT out)
      -- one line of rays, y: number within the tile
      REAL32 bx, by, bz, sx, sz :    -- direction of the first ray, step to the next one
      REAL32 per.ray :
      BOOL ground :
      INT at :                       -- for the table of the floor
      --{{{  PROC look
      PROC look (VAL INT kind)
        -- balls or images: the nearest one for each ray
        VAL n.some IS count[kind] :
        VAL first IS (part[kind][0] * fine) / half :
        VAL last  IS ((part[kind][1] * fine) + (half - 1)) / half :
        VAL [][4]REAL32 to IS near[kind] :
        VAL []INT which IS some[kind] :
        REAL32 dx, dy, dz, dd, yy, best :
        INT hit :
        SEQ
          dx := bx + (sx * (REAL32 ROUND first))
          dz := bz + (sz * (REAL32 ROUND first))
          dy := by
          IF
            kind = 1
              dy := -by
            TRUE
              SKIP
          yy := dy * dy
          SEQ i = first FOR last - first
            SEQ
              dd := ((dx * dx) + yy) + (dz * dz)
              best := 1.0E+6(REAL32)
              hit := -1
              SEQ j = 0 FOR n.some
                VAL v IS to[which[j]] :
                REAL32 q, d :
                SEQ
                  q := ((v[0] * dx) + (v[1] * dy)) + (v[2] * dz)
                  d := (q * q) - (dd * v[3])
                  IF
                    (d <= zero) OR (q <= zero)
                      SKIP
                    TRUE
                      SEQ
                        d := q - (SQRT (d))
                        IF
                          d < best
                            SEQ
                              best := d
                              hit := which[j]
                          TRUE
                            SKIP
              IF
                hit < 0
                  SKIP
                TRUE
                  --{{{  follow it
                  [3]REAL32 sum :
                  REAL32 s :
                  SEQ
                    s := SQRT (dd)
                    s := one / s
                    IF
                      kind = 0
                        SEQ
                          sum[0] := zero
                          sum[1] := zero
                          sum[2] := zero
                          follow (ex, ey, ez, dx * s, dy * s, dz * s, hit, best * s, one, depth, sum)
                      TRUE
                        -- instead of the sky the floor reflects the ball
                        VAL REAL32 g IS gloss[at] :
                        VAL c IS sky[(at * 27) >> 6] :
                        VAL w IS out[i] :
                        SEQ
                          sum[0] := (REAL32 ROUND (w >> 20)) - (g * c[0])
                          sum[1] := (REAL32 ROUND ((w >> 10) /\ #3FF)) - (g * c[1])
                          sum[2] := (REAL32 ROUND (w /\ #3FF)) - (g * c[2])
                          follow (ex, -ey, ez, dx * s, dy * s, dz * s, hit, best * s, g, depth - 1, sum)
                    pack (sum[0], sum[1], sum[2], out[i])
                  --}}}
              dx := dx + sx
              dz := dz + sz
      :
      --}}}
      SEQ
        --{{{  direction
        per.ray := pixel
        REAL32 u, v :
        SEQ
          v := (mid.y * scale) - ((REAL32 ROUND (((top * fine) / half) + y)) + 0.5(REAL32))
          v := v * per.ray
          u := ((REAL32 ROUND ((left * fine) / half)) + 0.5(REAL32)) - (mid.x * scale)
          u := u * per.ray
          bx := (ax + (ux * v)) + (rx * u)
          by := ay + (uy * v)
          bz := (az + (uz * v)) + (rz * u)
          sx := rx * per.ray
          sz := rz * per.ray
        --}}}
        ground := by < zero
        at := 0
        IF
          ground
            --{{{  floor
            REAL32 near.by :
            SEQ
              near.by := (-by) / ey          -- 1 / distance
              IF
                near.by < far.part
                  VAL w IS floor.word[far.steps][0] :
                  SEQ
                    at := far.steps
                    SEQ i = 0 FOR n
                      out[i] := w
                TRUE
                  REAL32 t :
                  INT u, v, du, dv :
                  SEQ
                    IF
                      near.by >= 0.499(REAL32)
                        at := floor.steps - 1
                      TRUE
                        at := INT TRUNC (near.by * 1024.0(REAL32))
                    t := one / near.by
                    u := INT ROUND ((ex + (bx * t)) * 65536.0(REAL32))
                    v := INT ROUND ((ez + (bz * t)) * 65536.0(REAL32))
                    du := INT ROUND ((sx * t) * 65536.0(REAL32))
                    dv := INT ROUND ((sz * t) * 65536.0(REAL32))
                    VAL [4]INT four IS floor.word[at] :
                    IF
                      count[2] = 0
                        SEQ i = 0 FOR n
                          SEQ
                            out[i] := four[((u >> 16) + (v >> 16)) /\ 1]
                            u := u PLUS du
                            v := v PLUS dv
                      TRUE
                        --{{{  with shadows
                        [tile.x * max.fine]INT dark :
                        SEQ
                          SEQ i = 0 FOR n
                            dark[i] := 0
                          SEQ j = 0 FOR count[2]
                            -- the line cuts the shadow in two points, or not at all
                            VAL b IS ball[some[2][j]] :
                            REAL32 gx, gz, hx, hz, p, q, a, m, c :
                            SEQ
                              gx := (ex + (bx * t)) - b[0]
                              gz := (ez + (bz * t)) - b[2]
                              hx := sx * t
                              hz := sz * t
                              p := (hx * sun.x) + (hz * sun.z)
                              q := ((gx * sun.x) + (gz * sun.z)) - (b[1] * sun.y)
                              a := ((hx * hx) + (hz * hz)) - (p * p)
                              m := (p * q) - ((gx * hx) + (gz * hz))
                              c := (((gx * gx) + (gz * gz)) + (b[1] * b[1])) - ((q * q) + b[3])
                              c := (m * m) - (a * c)
                              IF
                                (c > zero) AND (q < zero)
                                  REAL32 x0, x1 :
                                  INT from, to :
                                  SEQ
                                    c := SQRT (c)
                                    a := one / a
                                    x0 := (m - c) * a
                                    x1 := (m + c) * a
                                    IF
                                      (x1 <= zero) OR (x0 >= (REAL32 ROUND (n - 1)))
                                        SKIP
                                      TRUE
                                        SEQ
                                          from := 0
                                          IF
                                            x0 > zero
                                              from := (INT TRUNC x0) + 1
                                            TRUE
                                              SKIP
                                          to := n
                                          IF
                                            x1 < (REAL32 ROUND (n - 1))
                                              to := (INT TRUNC x1) + 1
                                            TRUE
                                              SKIP
                                          SEQ i = from FOR to - from
                                            dark[i] := 2
                                TRUE
                                  SKIP
                          SEQ i = 0 FOR n
                            SEQ
                              out[i] := four[(((u >> 16) + (v >> 16)) /\ 1) + dark[i]]
                              u := u PLUS du
                              v := v PLUS dv
                        --}}}
            --}}}
          TRUE
            --{{{  sky
            INT w :
            SEQ
              w := sky.word[0]
              IF
                by >= 0.999(REAL32)
                  w := sky.word[sky.steps]
                TRUE
                  w := sky.word[INT TRUNC (by * 128.0(REAL32))]
              SEQ i = 0 FOR n
                out[i] := w
            --}}}
        rays := rays + n
        IF
          ground AND ((count[1] > 0) AND (depth > 0))
            look (1)
          TRUE
            SKIP
        IF
          count[0] > 0
            look (0)
          TRUE
            SKIP
    :
    --}}}
    SEQ
      --{{{  what may be in this tile?
      SEQ kind = 0 FOR 3
        INT c, from, to :
        SEQ
          c := 0
          from := tile.x
          to := 0
          SEQ b = 0 FOR balls
            VAL [4]INT e IS box[kind][b] :
            IF
              ((e[0] >= (left + tile.x)) OR (e[1] <= left)) OR ((e[2] >= (top + tile.y)) OR (e[3] <= top))
                SKIP
              TRUE
                SEQ
                  some[kind][c] := b
                  c := c + 1
                  IF
                    (e[0] - left) < from
                      from := e[0] - left
                    TRUE
                      SKIP
                  IF
                    (e[1] - left) > to
                      to := e[1] - left
                    TRUE
                      SKIP
          IF
            from < 0
              from := 0
            TRUE
              SKIP
          IF
            to > tile.x
              to := tile.x
            TRUE
              SKIP
          count[kind] := c
          part[kind][0] := from
          part[kind][1] := to
      --}}}
      IF
        half = 2
          --{{{  a ray for 2 x 2 pixels
          [tile.x / 2]INT out :
          SEQ y = 0 FOR tile.y / 2
            SEQ
              line (y, out)
              SEQ j = y + y FOR 2
                VAL add IS dither[j /\ 3] :
                SEQ x = 0 FOR tile.x
                  VAL w IS out[x >> 1] + add[x /\ 3] :
                  VAL cell IS (((w >> 16) /\ #F00) \/ ((w >> 10) /\ #F0)) \/ ((w >> 4) /\ #F) :
                  dots[j][x] := nearest[cell]
          --}}}
        fine = 1
          [tile.x]INT out :
          SEQ y = 0 FOR tile.y
            VAL add IS dither[y /\ 3] :
            SEQ
              line (y, out)
              SEQ x = 0 FOR tile.x
                VAL w IS out[x] + add[x /\ 3] :
                VAL cell IS (((w >> 16) /\ #F00) \/ ((w >> 10) /\ #F0)) \/ ((w >> 4) /\ #F) :
                dots[y][x] := nearest[cell]
        TRUE
          --{{{  fine x fine rays for each pixel
          VAL all IS fine * fine :
          SEQ y = 0 FOR tile.y
            VAL add IS dither[y /\ 3] :
            [tile.x][3]INT sum :
            [tile.x * max.fine]INT out :
            SEQ
              SEQ x = 0 FOR tile.x
                SEQ k = 0 FOR 3
                  sum[x][k] := 0
              SEQ j = 0 FOR fine
                SEQ
                  line ((y * fine) + j, [out FROM 0 FOR n])
                  SEQ i = 0 FOR n
                    VAL w IS out[i] :
                    VAL x IS i / fine :
                    SEQ
                      sum[x][0] := sum[x][0] + (w >> 20)
                      sum[x][1] := sum[x][1] + ((w >> 10) /\ #3FF)
                      sum[x][2] := sum[x][2] + (w /\ #3FF)
              SEQ x = 0 FOR tile.x
                VAL c IS sum[x] :
                VAL w IS ((((c[0] / all) << 20) \/ ((c[1] / all) << 10)) \/ (c[2] / all)) + add[x /\ 3] :
                VAL cell IS (((w >> 16) /\ #F00) \/ ((w >> 10) /\ #F0)) \/ ((w >> 4) /\ #F) :
                dots[y][x] := nearest[cell]
          --}}}
  :
  --}}}

  SEQ
    --{{{  init
    make.sky (sky, sky.word)
    lines.now := 0
    VAL order.4 IS [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]] :
    SEQ y = 0 FOR 4
      SEQ x = 0 FOR 4
        dither[y][x] := order.4[y][x] * #100401
    --}}}
    WHILE TRUE
      INT size, next, new :
      SEQ
        ask ! 0
        work ? size::scene
        prepare ()
        share ()
        next := 0
        WHILE next < mine
          [tile.words]INT pixels :
          INT number :
          SEQ
            number := INT order[next]
            rays := 0
            paint (number, pixels)
            done ! scene[s.serial]; number; rays; pixels
            next := next + 1
            --{{{  is there a new scene? Then nobody needs this one any more
            ask ! 1
            reply ? new
            IF
              (new = 1) AND (fine > 1)
                next := mine
              TRUE
                SKIP
            --}}}
:
--}}}
