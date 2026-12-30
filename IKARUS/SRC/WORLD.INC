-- WORLD.INC - DATABASE.C: reads a .SCN file, and gives it to the workers
-- needs PROTOCOL.INC, MODELS.INC, PANEL.INC, STATUS.INC, FLYER.INC and CHANCE.INC
--
-- The root keeps only what it needs to find out which objects are to be seen: their middle,
-- their size and where they are. The polygons and textures go to the workers. If they are too
-- many for the small transputers, each one gets only every second object, or less.

--{{{  the scenery
VAL store.max IS 55000 :             -- words
[store.max]INT store :               -- objects as in PROTOCOL.INC, textures. Only until the
INT stored :                         -- workers have them
VAL objects.max IS 800 :
INT objects :
[objects.max]INT obj.from :          -- in the store of the root
[objects.max]INT obj.size :          -- words
[objects.max]INT obj.at :            -- in the store of the workers
[objects.max]INT obj.share :         -- which workers have it
[objects.max]INT obj.x, obj.y, obj.z : -- middle
[objects.max]INT obj.radius :        -- -1: not known
[objects.max]INT obj.check :         -- c.midpoint, c.ground or c.windbag
[objects.max]INT obj.level :         -- from this complexity on
[objects.max]INT obj.far :           -- square of the distance where it disappears, -1: never
VAL parts.max IS 1500 :              -- the polygons of an object are split into parts, so no
VAL part.cost IS 80 :                -- worker has too much to do: about this much
[parts.max][2]INT part.of :          -- place (first in the store of the root), work
INT parts :
[objects.max][2]INT obj.parts :      -- first, count
[objects.max]INT obj.touch, obj.touches, obj.reach :   -- its points for landing or crash
VAL touch.max IS 2500 :
[touch.max][3]INT touch :
INT touchs :
[m.count]INT model :                 -- number of these objects
[8]INT cloud.object :

[areas][areas]INT area.list :        -- -1: nothing there
VAL lists.max IS 500 :
[lists.max][3]INT list :             -- first in member, count, how many of them are c.midpoint:
                                     -- these come first
[lists.max][5]INT sphere :           -- around everything of the list: x, y, z, radius, valid
INT lists :
VAL members.max IS 6000 :
[members.max]INT member :            -- objects, -1: missing
INT members :
[objects.max][8]INT seen.at :        -- all that is needed for each picture:
VAL o.x     IS 0 :                   -- middle
VAL o.y     IS 1 :
VAL o.z     IS 2 :
VAL o.far   IS 3 :                   -- as above, but a big number for never
VAL o.level IS 4 :
VAL o.share IS 6 :
VAL o.parts IS 5 :
VAL o.count IS 7 :
[objects.max]INT rank :              -- in this order they are in the file

[texture.max][4]INT tex :            -- place in the store, width, height, words. Width 0: none
[areas][areas]INT cloud.map :        -- 0: none, else its texture

VAL points.of.view IS 50 :
[points.of.view][5]INT tower :       -- x, y, z, area x, area z
INT towers :
INT ground.colour :
[768]BYTE main.palette, title.palette :  -- blue, green, red
[wide * high]BYTE canvas :           -- title or menu, before it goes to the screen
--}}}
--{{{  what can go wrong
VAL e.none    IS 0 :
VAL e.missing IS 1 :
VAL e.format  IS 2 :
VAL e.big     IS 3 :
--}}}
--{{{  the file
VAL file.block IS 500 :
[file.block]BYTE block :
INT32 stream :
INT block.at, block.size :
BOOL file.ok :
--{{{  PROC next.byte
PROC next.byte (INT b)
  SEQ
    IF
      block.at = block.size
        SEQ
          block.at := 0
          block.size := 0
          IF
            file.ok
              so.read (fs, ts, stream, block.size, block)
            TRUE
              SKIP
          IF
            block.size <= 0
              SEQ
                file.ok := FALSE
                block.size := 1
                block[0] := 0(BYTE)
            TRUE
              SKIP
      TRUE
        SKIP
    b := INT block[block.at]
    block.at := block.at + 1
:
--}}}
--{{{  PROC next.word
PROC next.word (INT n)
  -- 16 bits, without sign
  INT low, up :
  SEQ
    next.byte (low)
    next.byte (up)
    n := low \/ (up << 8)
:
--}}}
--{{{  PROC next.int
PROC next.int (INT n)
  -- 16 bits with sign
  SEQ
    next.word (n)
    n := (n >< #8000) - #8000
:
--}}}
--{{{  PROC next.bytes
PROC next.bytes ([]BYTE bytes)
  INT done, n :
  SEQ
    done := 0
    WHILE done < (SIZE bytes)
      SEQ
        INT b :
        SEQ
          next.byte (b)                      -- fills the block again
          bytes[done] := BYTE b
        done := done + 1
        n := block.size - block.at
        IF
          n > ((SIZE bytes) - done)
            n := (SIZE bytes) - done
          TRUE
            SKIP
        IF
          file.ok
            SEQ
              [bytes FROM done FOR n] := [block FROM block.at FOR n]
              block.at := block.at + n
              done := done + n
          TRUE
            done := SIZE bytes
:
--}}}
--{{{  PROC skip.bytes
PROC skip.bytes (VAL INT count)
  INT b :
  SEQ i = 0 FOR count
    IF
      file.ok
        next.byte (b)
      TRUE
        SKIP
:
--}}}
--}}}
--{{{  PROC add.object
PROC add.object (VAL []INT raw, INT number, problem)
  -- raw: as in the file. number: of the new object, -1: there is none
  INT at, words, far, cost, radius :
  --{{{  PROC put
  PROC put (VAL INT word)
    SEQ
      IF
        words < store.max
          store[words] := word
        TRUE
          problem := e.big
      words := words + 1
  :
  --}}}
  --{{{  PROC new.part
  PROC new.part ()
    -- each part begins like an object
    IF
      parts = parts.max
        problem := e.big
      TRUE
        SEQ
          part.of[parts][0] := words
          parts := parts + 1
          put (0)                            -- radius, later
          put (raw[6])
          put (raw[7])
          put (raw[8])
  :
  --}}}
  SEQ
    number := -1
    IF
      ((SIZE raw) < 10) OR (raw[0] <> 1)
        SKIP                                 -- nothing the simulator could show
      objects = objects.max
        problem := e.big
      TRUE
        SEQ
          number := objects
          words := stored
          obj.level[number] := raw[1]
          obj.check[number] := raw[2]
          obj.x[number] := raw[6]
          obj.y[number] := raw[7]
          obj.z[number] := raw[8]
          obj.touches[number] := 0
          obj.touch[number] := touchs
          obj.reach[number] := 0
          far := 0
          cost := 4
          radius := 0
          obj.parts[number][0] := parts
          new.part ()
          at := 9
          WHILE at < (SIZE raw)
            INT size, type, check, limit, next :
            SEQ
              size := raw[at]
              next := (at + 6) + (3 * size)
              IF
                (size <= 0) OR (next > (SIZE raw))
                  at := SIZE raw             -- the end
                TRUE
                  SEQ
                    type := raw[at + 1]
                    check := raw[at + 2]
                    limit := raw[at + 3]
                    IF
                      (check = c.contact) AND (at = 9)
                        --{{{  points for landing and crash
                        SEQ
                          obj.reach[number] := limit * limit
                          SEQ i = 0 FOR size
                            IF
                              touchs < touch.max
                                SEQ
                                  touch[touchs] := [raw FROM (at + 6) + (3 * i) FOR 3]
                                  touchs := touchs + 1
                                  obj.touches[number] := obj.touches[number] + 1
                              TRUE
                                problem := e.big
                        --}}}
                      size > (points.max - 8)
                        SKIP                 -- too many corners, also for the original
                      TRUE
                        SEQ
                          IF
                            (cost >= part.cost) AND ((check <> c.surface) AND (problem = e.none))
                              SEQ
                                put (0)
                                part.of[parts - 1][1] := cost
                                cost := 4
                                new.part ()
                            TRUE
                              SKIP
                          --{{{  the polygon, two numbers in each word
                          put ((size \/ ((type /\ #F) << 8)) \/
                               (((check /\ #F) << 12) \/ (limit << 16)))
                          put ((raw[at + 4] /\ #FFFF) \/ (raw[at + 5] << 16))
                          SEQ i = 0 FOR (3 * size) >> 1
                            VAL k IS (at + 6) + (i + i) :
                            put ((raw[k] /\ #FFFF) \/ (raw[k + 1] << 16))
                          IF
                            (size /\ 1) = 0
                              SKIP
                            TRUE
                              put (raw[next - 1] /\ #FFFF)
                          --}}}
                          cost := cost + (4 + size)
                          IF
                            limit < 0
                              far := -1
                            (far >= 0) AND ((limit * limit) > far)
                              far := limit * limit
                            TRUE
                              SKIP
                          --{{{  radius
                          SEQ i = 0 FOR size
                            VAL k IS (at + 6) + (3 * i) :
                            VAL dx IS raw[k] - obj.x[number] :
                            VAL dy IS raw[k + 1] - obj.y[number] :
                            VAL dz IS raw[k + 2] - obj.z[number] :
                            INT r :
                            IF
                              (size.of (dx) > 15000) OR ((size.of (dy) > 15000) OR (size.of (dz) > 15000))
                                radius := -1
                              radius < 0
                                SKIP
                              TRUE
                                SEQ
                                  int.root (((dx * dx) + (dy * dy)) + (dz * dz), r)
                                  r := r + 2
                                  IF
                                    type = k.circle
                                      r := r + raw[at + 5]
                                    TRUE
                                      SKIP
                                  IF
                                    r > radius
                                      radius := r
                                    TRUE
                                      SKIP
                          --}}}
                    at := next
          put (0)
          IF
            problem = e.none
              SEQ
                part.of[parts - 1][1] := cost
                obj.parts[number][1] := parts - obj.parts[number][0]
                SEQ i = obj.parts[number][0] FOR obj.parts[number][1]
                  store[part.of[i][0]] := radius
                obj.radius[number] := radius
                obj.far[number] := far
                obj.from[number] := stored
                obj.size[number] := words - stored
                stored := words
                objects := objects + 1
            TRUE
              number := -1
:
--}}}
--{{{  PROC add.model
PROC add.model (VAL INT which, first.colour, second.colour, INT number, problem)
  -- a part of the helicopter and so on. first.colour >= 0: another one for its first polygon
  VAL at IS model.at[which] :
  VAL size IS model.at[which + 1] - at :
  [1200]INT raw :
  SEQ
    [raw FROM 0 FOR size] := [models FROM at FOR size]
    IF
      first.colour >= 0
        SEQ
          raw[13] := first.colour
          raw[14] := second.colour
      TRUE
        SKIP
    add.object ([raw FROM 0 FOR size], number, problem)
:
--}}}
--{{{  PROC add.texture
PROC add.texture (VAL INT number, w, h, INT problem)
  -- room for it, with one line more. All transparent
  VAL words IS ((w * (h + 1)) + 7) / 4 :
  IF
    (w = 0) OR (h = 0)
      tex[number][1] := 0
    (stored + words) > store.max
      problem := e.big
    TRUE
      SEQ
        tex[number] := [stored, w, h, words]
        SEQ i = 0 FOR words
          store[stored + i] := 0
        stored := stored + words
:
--}}}
--{{{  PROC start.clouds
PROC start.clouds (INT problem)
  -- CLOUDS.C: where they are, and seven different ones
  VAL puff IS ["00111100", "01222210", "12233211", "12234221", "12344321", "12222221", "01222210", "00111100"] :
  SEQ
    SEQ x = 0 FOR areas
      SEQ z = 0 FOR areas
        cloud.map[x][z] := 0
    SEQ i = 0 FOR 2000
      INT x, z, n :
      SEQ
        chance (areas, x)
        chance (areas, z)
        chance (7, n)
        cloud.map[x][z] := n + 1
    SEQ n = 1 FOR 7
      SEQ
        add.texture (n, 32, 32, problem)
        []BYTE dots RETYPES [store FROM tex[n][0] FOR tex[n][3]] :
        SEQ
          SEQ i = 0 FOR 5 + (5 * n)
            INT x1, y1 :
            SEQ
              chance (24, x1)
              chance (24, y1)
              SEQ x2 = 0 FOR 8
                SEQ y2 = 0 FOR 8
                  VAL at IS (((y1 + y2) * 32) + x1) + x2 :
                  VAL much IS (INT puff[x2][y2]) - (INT '0') :
                  IF
                    (INT dots[at]) < (15 - much)
                      dots[at] := BYTE ((INT dots[at]) + much)
                    TRUE
                      SKIP
          SEQ i = 0 FOR 1024
            IF
              dots[i] = 0(BYTE)
                SKIP
              TRUE
                dots[i] := BYTE ((INT dots[i]) + #E0)
:
--}}}
--{{{  PROC start.world
PROC start.world (INT problem)
  -- everything that does not come from the file
  SEQ
    problem := e.none
    objects := 0
    parts := 0
    touchs := 0
    stored := 0
    lists := 0
    members := 0
    towers := 0
    fliers := 0
    ground.colour := 0
    SEQ x = 0 FOR areas
      SEQ z = 0 FOR areas
        area.list[x][z] := -1
    SEQ i = 0 FOR texture.max
      tex[i][1] := 0
    SEQ i = 0 FOR 768
      main.palette[i] := 0(BYTE)
    chance.start ()
    start.clouds (problem)
    --{{{  compass
    add.texture (compass.number, compass.x, compass.x, problem)
    []BYTE dots RETYPES [store FROM tex[compass.number][0] FOR tex[compass.number][3]] :
    SEQ i = 0 FOR compass.x * compass.x
      dots[i] := BYTE map.colours[(compass.map[i >> 3] >> ((i /\ 7) << 2)) /\ #F]
    --}}}
:
--}}}
--{{{  PROC finish.world
PROC finish.world (INT problem)
  -- after the file: helicopter, windbag, sky, and how far an area reaches
  SEQ
    SEQ i = 0 FOR m.count
      IF
        i = m.ground
          add.model (i, ground.colour, ground.colour, model[i], problem)
        i = m.cloud
          SEQ n = 1 FOR 7
            add.model (i, 0, n, cloud.object[n], problem)
        TRUE
          add.model (i, -1, -1, model[i], problem)
    SEQ l = 0 FOR lists
      []INT s IS sphere[l] :
      INT low.x, low.y, low.z, up.x, up.y, up.z, n, first, count :
      SEQ
        first := list[l][0]
        count := list[l][1]
        --{{{  only the objects before the first gap count
        n := 0
        WHILE (n < count) AND (member[first + n] >= 0)
          n := n + 1
        list[l][1] := n
        --}}}
        --{{{  c.midpoint first
        INT k :
        SEQ
          k := 0
          SEQ i = 0 FOR n
            VAL o IS member[first + i] :
            SEQ
              rank[o] := i
              IF
                obj.check[o] = c.midpoint
                  k := k + 1
                TRUE
                  SKIP
          list[l][2] := k
          [1000]INT old :
          INT a, b :
          SEQ
            a := first
            b := first + k
            [old FROM 0 FOR n] := [member FROM first FOR n]
            SEQ i = 0 FOR n
              IF
                obj.check[old[i]] = c.midpoint
                  SEQ
                    member[a] := old[i]
                    a := a + 1
                TRUE
                  SEQ
                    member[b] := old[i]
                    b := b + 1
        --}}}
        s[4] := 0
        IF
          n = 0
            s[3] := -1
          TRUE
            SEQ
              low.x := 100000
              low.y := 100000
              low.z := 100000
              up.x := -100000
              up.y := -100000
              up.z := -100000
              s[4] := 1
              SEQ i = first FOR n
                INT o, r :
                SEQ
                  o := member[i]
                  r := obj.radius[o]
                  IF
                    r < 0
                      s[4] := 0
                    TRUE
                      SKIP
                  IF
                    obj.check[o] = c.windbag
                      r := 600
                    TRUE
                      SKIP
                  low.x := smaller (low.x, obj.x[o] - r)
                  low.y := smaller (low.y, obj.y[o] - r)
                  low.z := smaller (low.z, obj.z[o] - r)
                  up.x := bigger (up.x, obj.x[o] + r)
                  up.y := bigger (up.y, obj.y[o] + r)
                  up.z := bigger (up.z, obj.z[o] + r)
              s[0] := (low.x + up.x) / 2
              s[1] := (low.y + up.y) / 2
              s[2] := (low.z + up.z) / 2
              s[3] := 0
              SEQ i = first FOR n
                INT o, d, dx, dy, dz :
                SEQ
                  o := member[i]
                  dx := (obj.x[o] - s[0]) / 4
                  dy := (obj.y[o] - s[1]) / 4
                  dz := (obj.z[o] - s[2]) / 4
                  int.root (((dx * dx) + (dy * dy)) + (dz * dz), d)
                  d := ((d * 4) + 20) + bigger (obj.radius[o], 0)
                  IF
                    obj.check[o] = c.windbag
                      d := d + 600
                    TRUE
                      SKIP
                  s[3] := bigger (s[3], d)
:
--}}}
--{{{  PROC read.records
PROC read.records (INT problem, title.time, BOOL title)
  -- the file is open. It stops after the title picture, call it again for the rest: then title
  -- is FALSE
  INT mark, code :
  BOOL going :
  SEQ
    title := FALSE
    going := TRUE
    WHILE going AND (problem = e.none)
      SEQ
        next.byte (mark)
        next.byte (code)
        IF
          (mark <> (INT '#')) OR (NOT file.ok)
            problem := e.format
          code = #01
            --{{{  an area with so many objects
            INT x, z, count :
            SEQ
              next.word (x)
              next.word (z)
              next.word (count)
              IF
                (x >= areas) OR (z >= areas)
                  SKIP
                (lists = lists.max) OR ((members + count) > members.max)
                  problem := e.big
                TRUE
                  SEQ
                    area.list[x][z] := lists
                    list[lists][0] := members
                    list[lists][1] := count
                    SEQ i = members FOR count
                      member[i] := -1
                    members := members + count
                    lists := lists + 1
            --}}}
          code = #02
            --{{{  object
            VAL raw.max IS 6000 :
            [raw.max]INT raw :
            INT x, z, number, size, o :
            SEQ
              next.word (x)
              next.word (z)
              next.word (number)
              next.word (size)
              IF
                size > raw.max
                  problem := e.big
                TRUE
                  SEQ
                    SEQ i = 0 FOR size
                      next.int (raw[i])
                    IF
                      (x >= areas) OR (z >= areas)
                        SKIP
                      area.list[x][z] < 0
                        SKIP
                      number >= list[area.list[x][z]][1]
                        SKIP                 -- the original wrote it anywhere
                      TRUE
                        SEQ
                          add.object ([raw FROM 0 FOR size], o, problem)
                          IF
                            o >= 0
                              member[list[area.list[x][z]][0] + number] := o
                            TRUE
                              SKIP
            --}}}
          code = #03
            --{{{  copy of an area
            INT from.x, from.z, x, z :
            SEQ
              next.word (from.x)
              next.word (from.z)
              next.word (x)
              next.word (z)
              IF
                ((from.x >= areas) OR (from.z >= areas)) OR ((x >= areas) OR (z >= areas))
                  SKIP
                TRUE
                  area.list[x][z] := area.list[from.x][from.z]
            --}}}
          code = #20
            --{{{  texture
            INT number, size, w, h :
            SEQ
              next.word (number)
              next.word (size)
              next.byte (w)
              next.byte (h)
              IF
                (number >= compass.number) OR ((size - 2) < (w * h))
                  skip.bytes (size - 2)
                TRUE
                  SEQ
                    add.texture (number, w, h, problem)
                    IF
                      problem = e.none
                        SEQ
                          []BYTE dots RETYPES [store FROM tex[number][0] FOR tex[number][3]] :
                          next.bytes ([dots FROM 0 FOR w * h])
                          skip.bytes ((size - 2) - (w * h))
                      TRUE
                        SKIP
            --}}}
          code = #40
            --{{{  start point of a helicopter
            [8]INT p :
            SEQ
              SEQ i = 0 FOR 8
                next.int (p[i])
              IF
                fliers = fliers.max
                  SKIP
                TRUE
                  SEQ
                    [fly[fliers] FROM h.home.ax FOR 8] := p
                    fly[fliers][h.number] := fliers
                    reset.flier (fly[fliers])
                    fliers := fliers + 1
            --}}}
          code = #80
            --{{{  view point
            [5]INT p :
            SEQ
              SEQ i = 0 FOR 5
                next.int (p[i])
              IF
                towers = points.of.view
                  SKIP
                TRUE
                  SEQ
                    tower[towers] := [p[2], p[3], p[4], p[0], p[1]]
                    towers := towers + 1
            --}}}
          code = #D0
            next.bytes (main.palette)
          code = #E0
            --{{{  title
            SEQ
              next.word (title.time)
              next.bytes (title.palette)
              next.bytes (canvas)
              title := TRUE
              going := FALSE
            --}}}
          code = #E1
            --{{{  picture for the menu, nobody needs it any more
            INT number :
            [768]BYTE colours :
            SEQ
              next.word (number)
              next.bytes (colours)
              next.bytes (canvas)
            --}}}
          code = #F0
            next.byte (complexity)
          code = #F1
            next.byte (view.mode)
          code = #F2
            next.byte (ground.colour)
          code = #FF
            going := FALSE
          TRUE
            SKIP                             -- like the original
        IF
          file.ok
            SKIP
          TRUE
            problem := e.format
:
--}}}
--{{{  PROC spread.world
PROC spread.world ([4]CHAN OF PACKET to.child, VAL [4]BOOL child, VAL INT workers, INT problem)
  -- who gets what, and off it goes
  VAL lines IS ((high + workers) - 1) / workers :
  INT shares, base, panel.at, most :
  [packet.max]INT words :
  --{{{  PROC send
  PROC send (VAL INT size)
    PAR i = 0 FOR 4
      IF
        child[i]
          to.child[i] ! size::words
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC send.part
  PROC send.part (VAL INT who, from, to, size)
    INT done :
    SEQ
      done := 0
      WHILE done < size
        INT n :
        SEQ
          n := smaller (size - done, packet.max - 3)
          words[0] := d.store
          words[1] := who
          words[2] := to + done
          [words FROM 3 FOR n] := [store FROM from + done FOR n]
          send (n + 3)
          done := done + n
  :
  --}}}
  SEQ
    panel.at := (2 * lines) * (wide / 4)
    base := panel.at + (lines * 36)
    SEQ i = 0 FOR texture.max
      IF
        tex[i][1] > 0
          base := base + tex[i][3]
        TRUE
          SKIP
    --{{{  how many shares? As few as possible
    shares := 0
    SEQ
      most := pool.words + 1
      WHILE (most > pool.words) AND (shares < workers)
        [64]INT used :
        SEQ
          shares := shares + 1
          SEQ s = 0 FOR shares
            used[s] := base
          SEQ o = 0 FOR objects
            INT best :
            SEQ
              best := 0
              SEQ s = 1 FOR shares - 1
                IF
                  used[s] < used[best]
                    best := s
                  TRUE
                    SKIP
              obj.share[o] := best
              obj.at[o] := used[best]
              used[best] := used[best] + obj.size[o]
          most := 0
          SEQ s = 0 FOR shares
            most := bigger (most, used[s])
      IF
        most > pool.words
          problem := e.big
        TRUE
          SKIP
    --}}}
    IF
      problem <> e.none
        SKIP
      TRUE
        SEQ
          world.shares := shares
          words[0] := d.setup
          words[1] := shares
          words[2] := panel.at
          send (3)
          --{{{  textures
          INT at :
          SEQ
            at := panel.at + (lines * 36)
            SEQ i = 0 FOR texture.max
              IF
                tex[i][1] > 0
                  SEQ
                    words[0] := d.texture
                    words[1] := i
                    words[2] := at
                    words[3] := tex[i][1]
                    words[4] := tex[i][2]
                    send (5)
                    send.part (to.all, tex[i][0], at, tex[i][3])
                    at := at + tex[i][3]
                TRUE
                  SKIP
          --}}}
          SEQ o = 0 FOR objects
            INT far :
            SEQ
              send.part (obj.share[o], obj.from[o], obj.at[o], obj.size[o])
              far := obj.far[o]
              IF
                far < 0
                  far := MOSTPOS INT
                TRUE
                  SKIP
              seen.at[o] := [obj.x[o], obj.y[o], obj.z[o], far, obj.level[o], obj.parts[o][0], obj.share[o], obj.parts[o][1]]
              SEQ i = obj.parts[o][0] FOR obj.parts[o][1]
                part.of[i][0] := (part.of[i][0] - obj.from[o]) + obj.at[o]
          --{{{  the panel, each worker only gets his lines
          SEQ j = 0 FOR panel.y
            VAL y IS (high - panel.y) + j :
            SEQ
              []BYTE dots RETYPES [words FROM 3 FOR 36] :
              SEQ i = 0 FOR panel.x
                VAL n IS (j * panel.x) + i :
                dots[i] := BYTE map.colours[(panel.map[n >> 3] >> ((n /\ 7) << 2)) /\ #F]
              words[0] := d.store
              words[1] := to.one + (y \ workers)
              words[2] := panel.at + ((y / workers) * 36)
              send (39)
          --}}}
:
--}}}
