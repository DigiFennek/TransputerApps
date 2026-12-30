-- VIEW.INC - where the observer is, and what he may see, from IKARUS2.C and TRAVERSE.C
-- needs PROTOCOL.INC, MATHS.INC, TURN.INC, FLYER.INC and WORLD.INC

--{{{  observer
INT eye.x, eye.y, eye.z, eye.ax, eye.az, eye.a, eye.b, eye.c :
INT eye.in :                         -- number of the helicopter he sits in, -1: none
BOOL new.view :                      -- do not turn slowly, look there at once
INT tower.now :                      -- -1: none
--}}}
[fliers.max]INT rotor :              -- angle

--{{{  PROC check.view
PROC check.view ()
  VAL [h.size]INT f IS fly[0] :
  INT alpha, beta, dist :
  --{{{  PROC sit
  PROC sit (VAL [7]INT step, INT x, y, z)
    -- a place near the helicopter
    SEQ
      set.steps (0, step)
      px[0] := x
      py[0] := y
      pz[0] := z
      do.step (steps[0], 1)
      x := px[0]
      y := py[0]
      z := pz[0]
  :
  --}}}
  SEQ
    IF
      view.mode = tower.view
        --{{{  the nearest tower
        INT dx, dz, old :
        SEQ
          old := tower.now
          dx := view.wide
          dz := view.wide
          IF
            towers = 0
              SKIP
            ((old < 0) OR new.view) OR ((size.of (f[h.ax] - tower[old][3]) > dx) OR
                                        (size.of (f[h.az] - tower[old][4]) > dz))
              SEQ i = 0 FOR towers
                VAL x IS size.of (f[h.ax] - tower[i][3]) :
                VAL z IS size.of (f[h.az] - tower[i][4]) :
                IF
                  ((x <= dx) AND (z <= dz)) AND (i <> tower.now)
                    SEQ
                      dx := x
                      dz := z
                      tower.now := i
                  TRUE
                    SKIP
            TRUE
              SKIP
          IF
            tower.now < 0
              tower.now := 0
            TRUE
              SKIP
          new.view := tower.now <> old
          IF
            towers = 0
              SEQ                            -- no towers in this scenery: from his home
                eye.x := f[h.home.x] + 400
                eye.y := f[h.home.y] + 200
                eye.z := f[h.home.z] + 400
                eye.ax := f[h.home.ax]
                eye.az := f[h.home.az]
            TRUE
              SEQ
                eye.x := tower[tower.now][0]
                eye.y := tower[tower.now][1]
                eye.z := tower[tower.now][2]
                eye.ax := tower[tower.now][3]
                eye.az := tower[tower.now][4]
          eye.in := -1
          eye.c := 0
          IF
            (size.of (f[h.ax] - eye.ax) <= view.wide) AND (size.of (f[h.az] - eye.az) <= view.wide)
              SEQ
                direction (eye.x, eye.y, eye.z, eye.ax, eye.az, f[h.x], f[h.y], f[h.z], f[h.ax], f[h.az],
                           alpha, beta, dist)
                IF
                  new.view
                    SEQ
                      eye.a := - beta
                      eye.b := - alpha
                  TRUE
                    SKIP
                follow (eye.a, - beta, 5)
                follow (eye.b, - alpha, 5)
            new.view
              eye.a := 0
            TRUE
              follow (eye.a, 0, 20)
        --}}}
      view.mode = spot.view
        --{{{  beside it
        SEQ
          eye.x := 400
          eye.y := 300
          eye.z := 400
          sit ([turn.y, 0, f[h.b], 0, f[h.x], f[h.y], f[h.z]], eye.x, eye.y, eye.z)
          eye.ax := f[h.ax]
          eye.az := f[h.az]
          eye.in := -1
          eye.c := 0
          direction (eye.x, eye.y, eye.z, eye.ax, eye.az, f[h.x], f[h.y], f[h.z], f[h.ax], f[h.az],
                     alpha, beta, dist)
          IF
            new.view
              SEQ
                eye.a := - beta
                eye.b := - alpha
            TRUE
              SKIP
          follow (eye.a, - beta, 10)
          follow (eye.b, - alpha, 10)
          tower.now := -1
        --}}}
      TRUE
        --{{{  in the cockpit
        SEQ
          eye.x := 0
          eye.y := 160
          eye.z := 60
          sit ([(turn.x \/ turn.z) \/ turn.y, f[h.a], f[h.b], f[h.c], f[h.x], f[h.y], f[h.z]], eye.x, eye.y, eye.z)
          eye.ax := f[h.ax]
          eye.az := f[h.az]
          eye.in := 0
          CASE view.mode
            left.view
              SEQ
                eye.a := f[h.c]
                eye.b := adjust (f[h.b] - 900)
                eye.c := - f[h.a]
            right.view
              SEQ
                eye.a := - f[h.c]
                eye.b := adjust (f[h.b] + 900)
                eye.c := f[h.a]
            back.view
              SEQ
                eye.a := - f[h.a]
                eye.b := adjust (f[h.b] + 1800)
                eye.c := - f[h.c]
            ELSE
              SEQ
                eye.a := f[h.a]
                eye.b := f[h.b]
                eye.c := f[h.c]
          tower.now := -1
        --}}}
    adjust.area (eye.x, eye.z, eye.ax, eye.az)
:
--}}}
--{{{  steps, visits and items
[steps.max * step.size]INT step.words :
INT step.count, steps.sent :
VAL visits.all IS 28 :
[visits.all][2]INT visit :           -- areas from far to near, seen from the observer
VAL items.max IS 900 :
INT items, items.sent :
[items.max]INT item.part :
[packet.max]INT item.words :
[64]INT turn.of :                    -- for each share: who is on
INT work :                           -- of the last picture
[64]INT credit, portion :            -- for each worker: what is left of his work, work for one
                                     -- turn
[64]INT drawing, showing :           -- how long he had to work for the picture before

VAL shown.max IS 100 :               -- objects in an area
[shown.max]INT shown.dist, shown.object :
INT shown :
[visits.all][shown.max]INT order :   -- of each visit: the last order of its list
[visits.all]INT order.of :           -- of which list, -1: none
VAL moving.max IS 100 :              -- in shown.object: objects.max + number in this list
[moving.max]INT move.object, move.how :
INT moving :
--}}}
--{{{  PROC broadcast
PROC broadcast ([4]CHAN OF PACKET to.child, VAL [4]BOOL child, VAL []INT words)
  PAR i = 0 FOR 4
    IF
      child[i]
        to.child[i] ! (SIZE words)::words
      TRUE
        SKIP
:
--}}}
--{{{  PROC flush.items
PROC flush.items (CHAN OF PACKET post)
  SEQ
    WHILE steps.sent < step.count
      [packet.max]INT words :
      VAL most IS (packet.max - 2) / step.size :
      INT n :
      SEQ
        n := smaller (step.count - steps.sent, most)
        words[0] := d.steps
        words[1] := steps.sent
        [words FROM 2 FOR n * step.size] := [step.words FROM steps.sent * step.size FOR n * step.size]
        post ! (2 + (n * step.size))::[words FROM 0 FOR 2 + (n * step.size)]
        steps.sent := steps.sent + n
    IF
      items > items.sent
        SEQ
          item.words[0] := d.items
          item.words[1] := items.sent
          post ! (2 + ((items - items.sent) * item.size))::[item.words FROM 0 FOR 2 + ((items - items.sent) * item.size)]
          items.sent := items
      TRUE
        SKIP
:
--}}}
--{{{  PROC put.items
PROC put.items (CHAN OF PACKET post, VAL INT workers, how, VAL []INT objects)
  -- the next ones in the order from far to near. The workers that have an object take turns
  INT i, p :
  SEQ
    i := 0
    p := 0
    WHILE i < (SIZE objects)
      SEQ
        --{{{  until the packet is full
        INT number, at :
        BOOL all :
        []INT words IS item.words :
        []INT left IS credit :
        []INT turn IS turn.of :
        VAL [][2]INT part IS part.of :
        VAL n IS SIZE objects :
        VAL shares IS world.shares :
        SEQ
          number := items
          at := 2 + ((items - items.sent) * item.size)
          WHILE (i < n) AND (at < (packet.max - 1))
            SEQ
              INT o :
              SEQ
                o := objects[i]
                VAL [8]INT r IS seen.at[o] :
                VAL share IS r[o.share] :
                VAL count IS r[o.count] :
                INT who :
                SEQ
                  who := turn[share]
                  WHILE (p < count) AND (at < (packet.max - 1))
                    INT rest, k :
                    SEQ
                      k := r[o.parts] + p
                      words[at] := part[k][0] \/ (who << 24)
                      words[at + 1] := how
                      at := at + 2
                      item.part[number] := k
                      number := number + 1
                      p := p + 1
                      rest := left[who] - part[k][1]
                      left[who] := rest
                      WHILE rest <= 0
                        SEQ
                          who := who + shares
                          IF
                            who >= workers
                              who := share
                            TRUE
                              SKIP
                          rest := left[who] + portion[who]
                          left[who] := rest
                  turn[share] := who
                  all := p = count
              IF
                all
                  SEQ
                    p := 0
                    i := i + 1
                TRUE
                  SKIP
          items := number
        --}}}
        IF
          i < (SIZE objects)
            flush.items (post)
          TRUE
            SKIP
        IF
          items > (items.max - 128)
            i := SIZE objects                -- too many, never seen
          TRUE
            SKIP
:
--}}}
--{{{  PROC put.item
PROC put.item (CHAN OF PACKET post, VAL INT workers, object, how)
  put.items (post, workers, how, [object])
:
--}}}
--{{{  PROC add.step
PROC add.step (VAL INT kind, a, b, c, x, y, z, INT number)
  IF
    step.count < steps.max
      SEQ
        number := step.count
        [step.words FROM number * step.size FOR step.size] := [kind, a, b, c, x, y, z]
        set.steps (number, [kind, a, b, c, x, y, z])
        step.count := step.count + 1
    TRUE
      number := steps.max - 1
:
--}}}
--{{{  PROC show
PROC show (VAL INT object, first, second, visit.number, VAL INT vx, vy, vz)
  -- something that moves: into the list of this area, sorted by the distance of its middle
  IF
    (obj.level[object] > complexity) OR ((shown >= shown.max) OR (moving = moving.max))
      SKIP
    TRUE
      INT x, y, z, dist, at :
      SEQ
        px[0] := obj.x[object]
        py[0] := obj.y[object]
        pz[0] := obj.z[object]
        do.step (steps[first], 1)
        IF
          second = no.step
            SKIP
          TRUE
            do.step (steps[second], 1)
        x := px[0] - vx
        y := py[0] - vy
        z := pz[0] - vz
        dist := ((x * x) + (y * y)) + (z * z)
        IF
          (obj.far[object] >= 0) AND (dist > obj.far[object])
            SKIP
          TRUE
            SEQ
              at := shown
              WHILE (at > 0) AND (shown.dist[at - 1] < dist)
                SEQ
                  shown.dist[at] := shown.dist[at - 1]
                  shown.object[at] := shown.object[at - 1]
                  at := at - 1
              shown.dist[at] := dist
              shown.object[at] := objects.max + moving
              shown := shown + 1
              move.object[moving] := object
              move.how[moving] := visit.number \/ ((first << 8) \/ (second << 16))
              moving := moving + 1
:
--}}}
--{{{  PROC show.list
PROC show.list (VAL INT vx, vy, vz, level, []INT mine, []INT dist.of, object.of, VAL [][8]INT data, INT shown)
  -- the objects of a list that do not move. They stay in this order for the next picture, so
  -- there is not much to sort
  [shown.max]INT gone :
  INT n, away, before :
  SEQ
    n := 0
    away := 0
    before := MOSTPOS INT
    SEQ i = 0 FOR SIZE mine
      VAL o IS mine[i] :
      VAL [8]INT r IS data[o] :
      INT x, y, z, dist :
      SEQ
        x := r[o.x] - vx
        y := r[o.y] - vy
        z := r[o.z] - vz
        --{{{  TIMES is fast for small positive numbers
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
        IF
          z < 0
            z := - z
          TRUE
            SKIP
        --}}}
        dist := ((x TIMES x) PLUS (y TIMES y)) PLUS (z TIMES z)
        IF
          (dist > r[o.far]) OR (r[o.level] > level)
            SEQ                              -- nothing of it can be seen from here
              gone[away] := o
              away := away + 1
          dist < before
            SEQ
              dist.of[n] := dist
              object.of[n] := o
              before := dist
              n := n + 1
          TRUE
            INT at :
            SEQ
              at := n
              WHILE (at > 0) AND ((dist.of[at - 1] < dist) OR
                                  ((dist.of[at - 1] = dist) AND (rank[object.of[at - 1]] > rank[o])))
                SEQ
                  dist.of[at] := dist.of[at - 1]
                  object.of[at] := object.of[at - 1]
                  at := at - 1
              dist.of[at] := dist
              object.of[at] := o
              before := dist.of[n]
              n := n + 1
    [mine FROM 0 FOR n] := [object.of FROM 0 FOR n]
    [mine FROM n FOR away] := [gone FROM 0 FOR away]
    shown := n
:
--}}}
--{{{  PROC show.flier
PROC show.flier (VAL [h.size]INT f, VAL INT visit.number, vx, vy, vz)
  -- displayChopper
  VAL n IS f[h.number] :
  VAL body IS [m.axle, m.rack, m.body1, m.body2, m.engine, m.tail] :
  INT s.tail, s.main, s.body, s.shadow :
  SEQ
    IF
      f[h.power] > 300
        rotor[n] := rotor[n] + 550
      TRUE
        rotor[n] := rotor[n] + bigger ((f[h.power] << 1) - 200, 0)
    rotor[n] := rotor[n] \ 3600
    add.step (turn.x, - rotor[n], 0, 0, -20, 40, -410, s.tail)
    add.step (turn.y, 0, rotor[n], 0, 0, 80, 0, s.main)
    add.step ((turn.x \/ turn.z) \/ turn.y, f[h.a], f[h.b], f[h.c], f[h.x], f[h.y] + 80, f[h.z], s.body)
    show (model[m.mainrotor], s.main, s.body, visit.number, vx, vy, vz)
    SEQ i = 0 FOR SIZE body
      show (model[body[i]], s.body, no.step, visit.number, vx, vy, vz)
    show (model[m.tailrotor], s.tail, s.body, visit.number, vx, vy, vz)
    IF
      f[h.power] > 400
        SEQ
          show (model[m.mainshadow], s.main, s.body, visit.number, vx, vy, vz)
          show (model[m.tailshadow], s.tail, s.body, visit.number, vx, vy, vz)
      TRUE
        SKIP
    IF
      f[h.y] < (f[h.land] + 1000)
        SEQ
          add.step ((turn.x \/ turn.z) \/ turn.y, f[h.a], f[h.b], f[h.c], f[h.x], f[h.land], f[h.z], s.shadow)
          show (model[m.shadow], s.shadow, no.step, visit.number, vx, vy, vz)
      TRUE
        SKIP
:
--}}}
--{{{  PROC check.touch
PROC check.touch ()
  -- checkCollision: which contact points of his area are near the player?
  INT best, height, count, ax, az :
  --{{{  PROC near
  PROC near (VAL INT x, y, z, reach)
    VAL dx IS x - fly[0][h.x] :
    VAL dy IS y - fly[0][h.y] :
    VAL dz IS z - fly[0][h.z] :
    VAL dist IS ((dx * dx) + (dy * dy)) + (dz * dz) :
    IF
      dist < reach
        SEQ
          IF
            best > dist
              SEQ
                height := y
                best := dist
            TRUE
              SKIP
          count := count + 1
      TRUE
        SKIP
  :
  --}}}
  SEQ
    ax := fly[0][h.ax]
    az := fly[0][h.az]
    height := 0
    count := 0
    best := 32767 * 32767
    IF
      ((ax < 0) OR (ax >= areas)) OR ((az < 0) OR (az >= areas))
        SKIP
      area.list[ax][az] < 0
        SKIP
      TRUE
        VAL l IS list[area.list[ax][az]] :
        SEQ i = l[0] FOR l[1]
          VAL o IS member[i] :
          IF
            (obj.touches[o] > 0) AND ((obj.level[o] <= complexity) AND (obj.check[o] = c.midpoint))
              SEQ k = obj.touch[o] FOR obj.touches[o]
                near (touch[k][0], touch[k][1], touch[k][2], obj.reach[o])
            TRUE
              SKIP
    IF
      dynamic
        SEQ i = 1 FOR fliers - 1
          VAL [h.size]INT g IS fly[i] :
          IF
            (g[h.ax] = ax) AND (g[h.az] = az)
              SEQ
                set.steps (0, [(turn.x \/ turn.z) \/ turn.y, g[h.a], g[h.b], g[h.c], g[h.x], g[h.y] + 80, g[h.z]])
                --{{{  body, tail, rotor
                SEQ k = 0 FOR 3
                  SEQ
                    px[k] := 0
                    py[k] := 0
                    pz[k] := 0
                pz[1] := -200
                py[2] := 80
                do.step (steps[0], 3)
                SEQ k = 0 FOR 3
                  near (px[k], py[k], pz[k], 300 * 300)
                --}}}
            TRUE
              SKIP
      TRUE
        SKIP
    fly[0][h.touch] := height
    fly[0][h.touches] := count
:
--}}}
--{{{  PROC show.area
PROC show.area (CHAN OF PACKET post, VAL INT workers, n, VAL [6]INT t)
  -- displayAreaXY. t: sines and cosines of the observer
  VAL dx IS visit[n][0] :
  VAL dz IS visit[n][1] :
  VAL ax IS eye.ax + dx :
  VAL az IS eye.az + dz :
  VAL vx IS eye.x - (dx * area.wide) :
  VAL vz IS eye.z - (dz * area.wide) :
  VAL inside IS ((ax >= 0) AND (ax < areas)) AND ((az >= 0) AND (az < areas)) :
  VAL number IS n + 2 :
  VAL plain IS number \/ ((no.step << 8) \/ (no.step << 16)) :
  SEQ
    shown := 0
    moving := 0
    --{{{  what is in the file
    IF
      NOT inside
        SKIP
      area.list[ax][az] < 0
        SKIP
      TRUE
        VAL l IS area.list[ax][az] :
        BOOL seen :
        SEQ
          --{{{  is it in front of him at all?
          VAL [5]INT s IS sphere[l] :
          IF
            s[3] < 0
              seen := FALSE
            s[4] = 0
              seen := TRUE
            TRUE
              VAL r IS s[3] + 20 :
              VAL x IS s[0] - vx :
              VAL y IS s[1] - eye.y :
              VAL z IS s[2] - vz :
              VAL x1 IS part ((x TIMES t[4]) PLUS (z TIMES t[1])) :
              VAL z1 IS part ((z TIMES t[4]) MINUS (x TIMES t[1])) :
              VAL y1 IS part ((y TIMES t[3]) MINUS (z1 TIMES t[0])) :
              VAL z2 IS part ((y TIMES t[0]) PLUS (z1 TIMES t[3])) + 150 :
              VAL x2 IS size.of (part ((x1 TIMES t[5]) MINUS (y1 TIMES t[2]))) :
              VAL y2 IS size.of (part ((x1 TIMES t[2]) PLUS (y1 TIMES t[5]))) :
              seen := NOT (((z2 + r) < 150) OR ((((150 * x2) - (161 * z2)) > (221 * r)) OR
                                               (((150 * y2) - (101 * z2)) > (182 * r))))
          --}}}
          IF
            seen
              VAL mid IS list[l][2] :
              SEQ
                VAL count IS smaller (mid, shown.max) :
                []INT mine IS [order[n] FROM 0 FOR count] :
                SEQ
                  IF
                    order.of[n] = l
                      SKIP
                    TRUE
                      SEQ
                        order.of[n] := l
                        mine := [member FROM list[l][0] FOR count]
                  show.list (vx, eye.y, vz, complexity, mine, shown.dist, shown.object, seen.at, shown)
                SEQ i = list[l][0] + mid FOR list[l][1] - mid
                  VAL o IS member[i] :
                  IF
                    obj.level[o] > complexity
                      SKIP
                    obj.check[o] = c.ground
                      put.item (post, workers, o, plain)
                    obj.check[o] = c.windbag
                      --{{{  displayWindbag
                      INT s.bag, s.place :
                      SEQ
                        add.step (turn.x \/ turn.y, minmax (wind.speed * 50, 200, 900), wind.angle, 0, 0, 400, 0, s.bag)
                        add.step (turn.none, 0, 0, 0, obj.x[o], obj.y[o], obj.z[o], s.place)
                        show (model[m.tower], s.place, no.step, number, vx, eye.y, vz)
                        show (model[m.windbag], s.bag, s.place, number, vx, eye.y, vz)
                      --}}}
                    TRUE
                      SKIP
            TRUE
              SKIP
    --}}}
    --{{{  helicopters
    IF
      dynamic
        SEQ i = 1 FOR fliers - 1
          IF
            (fly[i][h.ax] = ax) AND (fly[i][h.az] = az)
              show.flier (fly[i], number, vx, eye.y, vz)
            TRUE
              SKIP
      TRUE
        SKIP
    IF
      ((fly[0][h.ax] = ax) AND (fly[0][h.az] = az)) AND (eye.in <> 0)
        show.flier (fly[0], number, vx, eye.y, vz)
      TRUE
        SKIP
    --}}}
    --{{{  clouds
    IF
      NOT (clouds AND inside)
        SKIP
      cloud.map[ax][az] = 0
        SKIP
      TRUE
        VAL kind IS cloud.map[ax][az] :
        INT s :
        SEQ
          add.step (turn.none, 0, 0, 0, 0, (eye.y - down (eye.y, 2)) + (2000 + (kind * 100)), 0, s)
          show (cloud.object[kind], s, no.step, number, vx, eye.y, vz)
    --}}}
    IF
      dots AND ((((vx * vx) + (vz * vz)) + (eye.y * eye.y)) <= (12000 * 12000))
        put.item (post, workers, model[m.dot], plain)
      TRUE
        SKIP
    INT i :
    SEQ
      i := 0
      WHILE i < shown
        INT to :
        SEQ
          to := i
          WHILE (to < shown) AND (shown.object[to] < objects.max)
            to := to + 1
          IF
            to > i
              put.items (post, workers, plain, [shown.object FROM i FOR to - i])
            TRUE
              VAL k IS shown.object[i] - objects.max :
              SEQ
                put.item (post, workers, move.object[k], move.how[k])
                to := i + 1
          i := to
:
--}}}
--{{{  PROC find.visits
PROC find.visits ()
  -- displayAreas: 28 areas in front of the observer, the far ones first
  VAL way IS (((3590 - eye.b) + 220) / 450) \ 8 :
  INT n :
  --{{{  PROC go
  PROC go (VAL INT along, side)
    -- along: in the direction of view. side: to the right of it, or for the corners the
    -- second direction
    SEQ
      CASE way
        0
          visit[n] := [side, along]
        2
          visit[n] := [- along, side]
        4
          visit[n] := [side, - along]
        6
          visit[n] := [along, side]
        1
          visit[n] := [- along, side]
        3
          visit[n] := [- along, - side]
        5
          visit[n] := [along, - side]
        ELSE
          visit[n] := [along, side]
      n := n + 1
  :
  --}}}
  SEQ
    n := 0
    SEQ j = 0 FOR view.wide + 1
      VAL i IS view.wide - j :
      IF
        (way /\ 1) = 0
          SEQ
            SEQ m = 0 FOR view.wide
              SEQ
                go (i, view.wide - m)
                go (i, m - view.wide)
            go (i, 0)
        TRUE
          SEQ
            go (i, i)
            SEQ m = 0 FOR i + i
              VAL k IS i - m :
              SEQ
                go (k - 1, i)
                go (i, k - 1)
:
--}}}
--{{{  PROC share.work
PROC share.work (VAL INT workers)
  -- some workers have more to draw than others, above all those with a line at the horizon.
  -- They get fewer objects, so that all are ready at the same time
  VAL turns IS 6 :
  SEQ s = 0 FOR world.shares
    VAL count IS ((workers - s) + (world.shares - 1)) / world.shares :
    INT sum, mean :
    SEQ
      sum := work / world.shares
      SEQ i = 0 FOR count
        VAL w IS s + (i * world.shares) :
        sum := sum + drawing[w]
      mean := sum / count
      sum := 0
      SEQ i = 0 FOR count
        VAL w IS s + (i * world.shares) :
        SEQ
          portion[w] := bigger (mean - drawing[w], (mean >> 4) + 1)
          sum := sum + portion[w]
      SEQ i = 0 FOR count
        VAL w IS s + (i * world.shares) :
        SEQ
          portion[w] := bigger ((portion[w] * (work / world.shares)) / (sum * turns), 2)
          credit[w] := 0
      turn.of[s] := s
      credit[s] := portion[s]
:
--}}}
--{{{  PROC show.world
PROC show.world (CHAN OF PACKET post, VAL INT workers)
  -- displayWorld: tells the workers what is to be seen
  [6]INT t :
  VAL sky IS (no.step << 8) \/ (no.step << 16) :
  SEQ
    items := 0
    items.sent := 0
    step.count := 0
    steps.sent := 0
    share.work (workers)
    find.visits ()
    --{{{  the observer
    [packet.max]INT words :
    SEQ
      words[0] := d.view
      words[1] := eye.x
      words[2] := eye.y
      words[3] := eye.z
      words[4] := eye.a
      words[5] := eye.b
      words[6] := eye.c
      IF
        (view.mode = front.view) AND cockpit.on
          words[7] := 1                      -- the panel hides something
        TRUE
          words[7] := 0
      words[8] := v.sky
      words[9] := v.sun
      SEQ i = 0 FOR visits.all
        words[10 + i] := (visit[i][0] + 32) \/ ((visit[i][1] + 32) << 8)
      post ! (10 + visits.all)::[words FROM 0 FOR 10 + visits.all]
      SEQ i = 0 FOR 3
        VAL a IS - words[4 + i] :
        SEQ
          t[i] := sine (a)
          t[3 + i] := cosine (a)
    --}}}
    put.item (post, workers, model[m.sky], sky)
    put.item (post, workers, model[m.ground], sky)
    put.item (post, workers, model[m.sun], sky \/ 1)
    SEQ n = 0 FOR visits.all
      show.area (post, workers, n, t)
    flush.items (post)
    post ! 1::[d.go]
:
--}}}
