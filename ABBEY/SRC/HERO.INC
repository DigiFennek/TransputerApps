-- HERO.INC - the rules: how the novice moves, floors that fall, spikes, gates
-- needs LEVEL.INC, MOVES.INC, SCREEN.INC, SOUND.INC, COLOURS.INC
--
-- Everything happens in ticks, 30 per second, and in whole pixels. So a jump always has the
-- same length and a level can count on it:
--   jump from standing    74 pixels: over one hole, from the very edge over two
--   jump from running    120 pixels: over two holes, from near the edge over three
--   too short by a bit    the hands get hold of the edge
-- Falling: one floor is nothing, two cost a heart, three are the end.

--{{{  state
INT px, py :                         -- feet, in pixels of the level
INT face :                           -- 1: to the right, -1: to the left
INT an, ix :                         -- movement, picture of it
INT row :                            -- in which row the feet belong
INT vx, vy, fall.from :
INT lives :
INT edge :                           -- where the hands are: x of the edge
INT far, gone :                      -- careful step: how far, how much of it is done
BOOL back.wards, then.down, over :   -- climbing down, turn first, the level is done
INT dead.for :                       -- ticks
VAL hearts IS 3 :
INT safe.x, safe.row, safe.face, safe.room :         -- here it goes on after an accident
BOOL left, right, up, low, careful, act :            -- what is pressed
BOOL up.used, low.used :             -- still pressed since the last jump: no new one
INT ticks :
--}}}
--{{{  guards, see FIGHT.INC
[max.guards]INT g.x, g.face, g.an, g.ix, g.life :
[max.guards]INT g.wait, g.slow, g.lost :             -- ticks
[max.guards]BOOL g.dead :
INT foe, foe.far :                   -- the guard to fight with, -1: none
BOOL sheathed :                      -- the novice does not want to fight
BOOL hit.now, hit.used :
INT want.hit, want.parry :           -- ticks: pressed a bit too early, it still counts
--}}}
--{{{  things
[max.map]BYTE mark :                 -- 1: stones on the ground, 2 ..: loose floor shakes
INT shakers :                        -- how many floors shake now
VAL m.stones IS 1 :
VAL m.shakes IS 2 :                  -- loosened from below: it shakes a little longer
VAL m.steps  IS 10 :                 -- somebody stands on it
VAL m.falls  IS 22 :                 -- so the steps leave 12 ticks
VAL max.falls IS 8 :
[max.falls]INT fall.c, fall.y, fall.v :              -- column, top of the floor, speed; c < 0: none
[max.falls][slab.high][tile.x]BYTE fall.picture :
VAL gates IS 8 :
VAL gate.high IS 46 :
VAL gate.pass IS 42 :                -- so far it has to be open
VAL gate.time IS 210 :               -- ticks
[gates]INT gate.open, gate.wait :
[gates]BOOL gate.kept :              -- a stone lies on its plate
[alt.lines][world.x]BYTE alt :       -- lines with loose floors, see WORKER.OCC
INT room.x, room.y.now :             -- which room is seen
--}}}

--{{{  BYTE FUNCTION tile
BYTE FUNCTION tile (VAL INT c, r)
  -- around the level is rock, below it nothing
  BYTE result :
  VALOF
    IF
      (c < 0) OR (c >= map.w)
        result := t.wall
      (r < 0) OR (r >= map.h)
        result := t.none
      TRUE
        result := map[(r * max.w) + c]
    RESULT result
:
--}}}
--{{{  BOOL FUNCTION floor
BOOL FUNCTION floor (VAL INT c, r)
  BOOL result :
  VALOF
    VAL t IS tile (c, r) :
    result := NOT ((t = t.none) OR ((t = t.hole) OR (t = t.wall)))
    RESULT result
:
--}}}
--{{{  BOOL FUNCTION space
BOOL FUNCTION space (VAL INT c, r)
  -- a hole, something can fall through
  BOOL result :
  VALOF
    VAL t IS tile (c, r) :
    result := (t = t.none) OR (t = t.hole)
    RESULT result
:
--}}}
--{{{  BOOL FUNCTION closed
BOOL FUNCTION closed (VAL INT c, r)
  -- a gate that is too low
  BOOL result :
  VALOF
    VAL t IS tile (c, r) :
    IF
      (t >= 'A') AND (t <= 'H')
        result := gate.open[(INT t) - (INT 'A')] < gate.pass
      TRUE
        result := FALSE
    RESULT result
:
--}}}
--{{{  PROC set
PROC set (VAL INT movement)
  SEQ
    an := movement
    ix := 0
    back.wards := FALSE
:
--}}}
--{{{  PROC move
PROC move (VAL INT way, BOOL blocked)
  -- sideways, + is forward. Walls and gates stop it
  VAL half IS 9 :
  INT there :
  SEQ
    there := way * face
    INT r :         -- all ones above the level
    SEQ
      r := (py - 25) >> 31
      INT at, c, new :
      SEQ
        blocked := FALSE
        IF
          r <> 0
            at := -1
          TRUE
            at := (py - 25) / tile.y
        new := px + there
        IF
          there > 0
            SEQ
              c := (new + half) / tile.x
              IF
                tile (c, at) = t.wall
                  SEQ
                    blocked := TRUE
                    new := (c * tile.x) - half
                TRUE
                  SKIP
              c := (new + half) / tile.x
              VAL bars IS (c * tile.x) + 11 :
              IF
                (closed (c, at) AND (px < bars)) AND ((new + half) > bars)
                  SEQ
                    blocked := TRUE
                    new := bars - half
                TRUE
                  SKIP
              IF
                new < px
                  new := px
                TRUE
                  SKIP
          there < 0
            SEQ
              c := (((new - half) + tile.x) / tile.x) - 1        -- also right if it is negative
              IF
                tile (c, at) = t.wall
                  SEQ
                    blocked := TRUE
                    new := ((c + 1) * tile.x) + (half - 1)
                TRUE
                  SKIP
              c := (((new - half) + tile.x) / tile.x) - 1
              VAL bars IS (c * tile.x) + 21 :
              IF
                (closed (c, at) AND (px > bars)) AND ((new - half) < bars)
                  SEQ
                    blocked := TRUE
                    new := bars + half
                TRUE
                  SKIP
              IF
                new > px
                  new := px
                TRUE
                  SKIP
          TRUE
            SKIP
        --{{{  nobody gets past a guard
        SEQ i = 0 FOR guards
          INT d :
          SEQ
            d := ((g.row[i] * tile.y) + feet) - py
            IF
              (g.life[i] = 0) OR ((d < (-40)) OR (d > 40))
                SKIP
              (there > 0) AND ((g.x[i] > px) AND (new > (g.x[i] - 22)))
                SEQ
                  blocked := TRUE
                  new := g.x[i] - 22
                  IF
                    new < px
                      new := px
                    TRUE
                      SKIP
              (there < 0) AND ((g.x[i] < px) AND (new < (g.x[i] + 22)))
                SEQ
                  blocked := TRUE
                  new := g.x[i] + 22
                  IF
                    new > px
                      new := px
                    TRUE
                      SKIP
              TRUE
                SKIP
        --}}}
        px := new
:
--}}}
--{{{  PROC loosen
PROC loosen (VAL INT c, r, from)
  -- somebody has touched this floor
  IF
    tile (c, r) = t.loose
      VAL at IS (r * max.w) + c :
      IF
        (INT mark[at]) < m.shakes
          SEQ
            mark[at] := BYTE from
            shakers := shakers + 1
            play.hiss (22, 9000, 6)
        TRUE
          SKIP
    TRUE
      SKIP
:
--}}}
--{{{  PROC press
PROC press (VAL INT c, r, VAL BOOL for.ever)
  -- a plate goes down, its gates go up
  VAL t IS tile (c, r) :
  IF
    (t >= 'a') AND (t <= 'h')
      VAL g IS (INT t) - (INT 'a') :
      SEQ
        IF
          gate.wait[g] < (gate.time - 2)
            SEQ
              play.tune (m.plate)
              play.hiss (30, 3000, 5)
          TRUE
            SKIP
        gate.wait[g] := gate.time
        gate.kept[g] := gate.kept[g] OR for.ever
    TRUE
      SKIP
:
--}}}
--{{{  PROC hurt
PROC hurt (VAL INT hearts.lost)
  SEQ
    lives := lives - hearts.lost
    IF
      lives <= 0
        SEQ
          lives := 0
          dead.for := 0
          play.tune (m.death)
      TRUE
        play.tune (m.hurt)
:
--}}}
--{{{  PROC start.falling
PROC start.falling (VAL INT speed)
  SEQ
    vx := speed
    vy := 0
    fall.from := py
    set (a.fall)
:
--}}}
--{{{  BOOL FUNCTION on.spikes
BOOL FUNCTION on.spikes ()
  BOOL result :
  VALOF
    VAL lx IS px /\ (tile.x - 1) :
    result := (tile (px / tile.x, row) = t.spikes) AND ((lx > 2) AND (lx < 30))
    RESULT result
:
--}}}
--{{{  PROC land
PROC land (VAL INT height)
  -- the feet are on the ground again, the row is right
  SEQ
    py := (row * tile.y) + feet
    loosen (px / tile.x, row, m.steps)
    press (px / tile.x, row, FALSE)
    thump.note := 40
    IF
      on.spikes ()
        SEQ
          hurt (hearts)
          set (a.impaled)
      height > 150
        SEQ
          hurt (hearts)
          set (a.die)
      height > 80
        SEQ
          thump.note := 33
          hurt (1)
          IF
            lives = 0
              set (a.die)
            TRUE
              set (a.hard)
      TRUE
        set (a.land)
:
--}}}
--{{{  PROC fall
PROC fall ()
  -- one tick in the air
  BOOL blocked, caught, landed :
  INT before, old :
  SEQ
    before := py
    old := px
    SEQ
      IF
        vy < 11
          vy := vy + 1
        TRUE
          SKIP
      py := py + vy
      IF
        vx > 0
          SEQ
            move (vx, blocked)
            IF
              blocked
                vx := 0
              TRUE
                SKIP
        TRUE
          SKIP
      --{{{  the floor on the other side of the hole is in the way
      INT c, l, most :
      SEQ
        c := old / tile.x
        l := (py - (feet + 1)) / tile.y
        IF
          face > 0
            most := ((c + 1) * tile.x) - 4
          TRUE
            most := (c * tile.x) + 4
        IF
          ((py > feet) AND space (c, l)) AND floor (c + face, l)
            IF
              (((px - most) * face) > 0) AND (((most - old) * face) >= 0)
                SEQ
                  px := most
                  vx := 0
              TRUE
                SKIP
          TRUE
            SKIP
      --}}}
      caught := FALSE
      --{{{  hold on to an edge?
      IF
        (lives > 0) AND ((careful OR up) OR (((face > 0) AND right) OR ((face < 0) AND left)))
          INT l :            -- one more than the row of the edge
          SEQ
            l := ((py - 101) + tile.y) / tile.y
            INT hands :
            SEQ
              hands := ((l - 1) * tile.y) + 101
              INT c :
              SEQ
                c := px / tile.x
                IF
                  ((l > 0) AND (before < hands)) AND (py >= hands)
                    INT at :
                    SEQ
                      IF
                        face > 0
                          at := (c + 1) * tile.x
                        TRUE
                          at := c * tile.x
                      INT to :
                      SEQ
                        to := (at - px) * face
                        IF
                          (space (c, l - 1) AND (floor (c + face, l - 1) AND (tile (c + face, l - 1) <> t.loose))) AND (to < 24)
                            SEQ
                              caught := TRUE
                              edge := at
                              row := l
                              px := edge - (4 * face)
                              py := hands
                              vy := 0
                              set (a.catch)
                              play.hiss (26, 5000, 9)
                          TRUE
                            SKIP
                  TRUE
                    SKIP
        TRUE
          SKIP
      --}}}
      IF
        caught
          SKIP
        TRUE
          SEQ
            landed := FALSE
            --{{{  ground?
            INT r :
            SEQ
              r := (((py - feet) + tile.y) / tile.y) - 1
              IF
                (((r * tile.y) + feet) > before) AND floor (px / tile.x, r)
                  SEQ
                    row := r
                    landed := TRUE
                TRUE
                  row := (py - 10) / tile.y
              --}}}
              IF
                landed
                  INT height :
                  SEQ
                    height := py - fall.from
                    land (height)
                (py > ((map.h * tile.y) + 90)) AND (lives > 0)
                  hurt (hearts)                  -- out of the level
                TRUE
                  ix := (ix + 1) \ frames.of[a.fall]
:
--}}}
--{{{  PROC pass
PROC pass (VAL INT after)
  -- the next picture of the movement with its way. After the last one another movement
  BOOL blocked :
  SEQ
    ix := ix + 1
    IF
      ix >= frames.of[an]
        IF
          loops[an]
            ix := 0
          TRUE
            set (after)
      TRUE
        SKIP
    INT way :
    SEQ
      way := frame.table[first.frame[an] + ix][1]
      IF
        way = 0
          SKIP
        TRUE
          SEQ
            move (way, blocked)
            IF
              NOT blocked
                SKIP
              (an = a.sjump) OR (an = a.rjump)
                IF
                  (py = ((row * tile.y) + feet)) AND floor (px / tile.x, row)
                    set (a.bump)
                  TRUE
                    start.falling (0)
              (an = a.run) OR ((an = a.start) AND (ix > 4))
                SEQ
                  set (a.bump)
                  thump.note := 45
              TRUE
                SKIP
:
--}}}
--{{{  PROC on.ground
PROC on.ground ()
  -- after each step: is there a floor, and what does it do?
  INT c :
  SEQ
    c := px / tile.x
    IF
      floor (c, row)
        SEQ
          loosen (c, row, m.steps)
          press (c, row, FALSE)
          IF
            on.spikes () AND ((an = a.run) OR (((an = a.start) AND (ix > 3)) OR ((an = a.skid) OR ((an = a.stop) AND (ix < 6)))))
              SEQ
                hurt (hearts)
                set (a.impaled)
                thump.note := 38
            TRUE
              SKIP
      (an = a.run) OR ((an = a.start) OR ((an = a.stop) OR (an = a.skid)))
        start.falling (3)
      TRUE
        start.falling (0)
:
--}}}
--{{{  PROC choose
PROC choose ()
  -- the novice stands: what next?
  INT c :
  SEQ
    c := px / tile.x
    INT lx :
    SEQ
      lx := px /\ (tile.x - 1)
      BOOL fore :
      SEQ
        fore := ((face > 0) AND right) OR ((face < 0) AND left)
        BOOL back :
        SEQ
          back := ((face > 0) AND left) OR ((face < 0) AND right)
          BOOL jump :
          SEQ
            jump := up AND (NOT up.used)
            INT ahead, behind :                -- pixels to the end of the tile
            SEQ
              IF
                face > 0
                  SEQ
                    ahead := tile.x - lx
                    behind := lx + 1
                TRUE
                  SEQ
                    ahead := lx + 1
                    behind := tile.x - lx
              IF
                jump AND (tile (c, row) = t.exit)
                  SEQ
                    set (a.leave)
                    play.tune (m.exit)
                jump AND (fore OR back)
                  IF
                    fore
                      SEQ
                        set (a.sjump)
                        up.used := TRUE
                    TRUE
                      set (a.turn)
                jump
                  --{{{  to the floor above, or only a hop
                  SEQ
                    up.used := TRUE
                    IF
                      (space (c, row - 1) AND floor (c + face, row - 1)) AND ((row > 0) AND (tile (c + face, row - 1) <> t.loose))
                        SEQ
                          set (a.reach)
                          IF
                            face > 0
                              edge := (c + 1) * tile.x
                            TRUE
                              edge := c * tile.x
                      TRUE
                        set (a.hop)
                  --}}}
                low OR then.down
                  --{{{  climb down if there is an edge, or duck
                  SEQ
                    IF
                      (space (c - face, row) AND (behind < 22)) AND (tile (c, row) <> t.loose)
                        SEQ
                          set (a.climb)
                          back.wards := TRUE
                          low.used := TRUE
                          IF
                            face > 0
                              edge := c * tile.x
                            TRUE
                              edge := (c + 1) * tile.x
                      (space (c + face, row) AND (ahead < 22)) AND ((NOT then.down) AND (tile (c, row) <> t.loose))
                        SEQ
                          set (a.turn)
                          then.down := TRUE
                      TRUE
                        set (a.crouch)
                    IF
                      an = a.turn
                        SKIP
                      TRUE
                        then.down := FALSE
                  --}}}
                back
                  set (a.turn)
                fore AND careful
                  --{{{  a careful step, never over an edge
                  SEQ
                    far := 11
                    IF
                      (NOT floor (c + face, row)) AND (tile (c + face, row) <> t.wall)
                        IF
                          far > (ahead - 2)
                            far := ahead - 2
                          TRUE
                            SKIP
                      TRUE
                        SKIP
                    gone := 0
                    IF
                      far > 0
                        set (a.step)
                      TRUE
                        SKIP
                  --}}}
                fore
                  set (a.start)
                TRUE
                  SKIP
:
--}}}
--{{{  PROC climb
PROC climb ()
  -- up, or the same backwards
  INT k :
  SEQ
    ix := ix + 1
    IF
      ix >= frames.of[a.climb]
        IF
          back.wards
            SEQ
              px := edge - (4 * face)
              py := ((row * tile.y) + feet) + 50
              row := row + 1
              set (a.hang)
          TRUE
            SEQ
              row := row - 1
              px := edge + (10 * face)
              py := (row * tile.y) + feet
              set (a.stand)
              press (px / tile.x, row, FALSE)
      TRUE
        INT top :
        SEQ
          k := ix
          top := (row - 1) * tile.y
          IF
            back.wards
              SEQ
                k := (frames.of[a.climb] - 1) - ix
                top := row * tile.y
            TRUE
              SKIP
          px := edge + ((climb.way[k][0] - 4) * face)
          py := (top + (feet + 50)) - climb.way[k][1]
:
--}}}
#INCLUDE "fight.inc"
--{{{  PROC things.tick
PROC things.tick ()
  SEQ
    --{{{  gates
    SEQ g = 0 FOR gates
      IF
        gate.kept[g] OR (gate.wait[g] > 0)
          SEQ
            gate.wait[g] := gate.wait[g] - 1
            IF
              gate.open[g] < gate.high
                SEQ
                  gate.open[g] := gate.open[g] + 2
                  IF
                    (gate.open[g] /\ 7) = 0
                      play.hiss (34, 1500, 8)
                    TRUE
                      SKIP
              TRUE
                SKIP
        gate.open[g] > 0
          IF
            (ticks /\ 1) = 0
              gate.open[g] := gate.open[g] - 1
            TRUE
              SKIP
        TRUE
          SKIP
    --}}}
    --{{{  loose floors that shake
    IF
      shakers = 0
        SKIP
      TRUE
        SEQ r = 0 FOR map.h
          SEQ c = 0 FOR map.w
            IF
              mark[(r * max.w) + c] < (BYTE m.shakes)
                SKIP
              TRUE
                INT at :
                SEQ
                  at := (r * max.w) + c
                  IF
                    (INT mark[at]) < m.falls
                      mark[at] := BYTE ((INT mark[at]) + 1)
                    TRUE
                      --{{{  it falls
                      INT slot :
                      SEQ
                        mark[at] := 0(BYTE)
                        shakers := shakers - 1
                        map[at] := t.none
                        slot := 0
                        WHILE (slot < (max.falls - 1)) AND (fall.c[slot] >= 0)
                          slot := slot + 1
                        fall.c[slot] := c
                        fall.y[slot] := (r * tile.y) + slab.top
                        fall.v[slot] := 0
                        INT x :
                        SEQ
                          x := (c - (room.x * cols)) * tile.x
                          INT y :
                          SEQ
                            y := (r - (room.y.now * rows)) * slab.high
                            IF
                              ((x >= 0) AND (x < world.x)) AND ((y >= 0) AND (y < alt.lines))
                                SEQ j = 0 FOR slab.high
                                  fall.picture[slot][j] := [alt[y + j] FROM x FOR tile.x]
                              TRUE
                                SKIP
                      --}}}
    --}}}
    --{{{  floors that fall
    SEQ i = 0 FOR max.falls
      IF
        fall.c[i] < 0
          SKIP
        TRUE
          INT before, r, c :
          SEQ
            c := fall.c[i]
            before := fall.y[i]
            IF
              fall.v[i] < 12
                fall.v[i] := fall.v[i] + 1
              TRUE
                SKIP
            fall.y[i] := fall.y[i] + fall.v[i]
            --{{{  on the head of a guard?
            SEQ g = 0 FOR guards
              VAL head IS (g.row[g] * tile.y) + (feet - 42) :
              VAL d IS g.x[g] - ((c * tile.x) + 16) :
              IF
                ((g.life[g] > 0) AND ((d < 20) AND (d > (-20)))) AND (((before + slab.high) <= head) AND ((fall.y[i] + slab.high) > head))
                  g.kill (g)
                TRUE
                  SKIP
            --}}}
            --{{{  on the head?
            INT cx :
            SEQ
              cx := (c * tile.x) + 16
              INT head :
              SEQ
                head := py - 42
                IF
                  (((px - cx) < 20) AND ((cx - px) < 20)) AND (((before + slab.high) <= head) AND ((fall.y[i] + slab.high) > head))
                    IF
                      (lives > 0) AND (py = ((row * tile.y) + feet))
                        SEQ
                          hurt (1)
                          IF
                            lives = 0
                              set (a.die)
                            TRUE
                              set (a.hard)
                      TRUE
                        SKIP
                  TRUE
                    SKIP
                --}}}
                r := fall.y[i] / tile.y
                INT ground :
                SEQ
                  ground := (r * tile.y) + slab.top
                  IF
                    (before < ground) AND (fall.y[i] >= ground)
                      IF
                        floor (c, r)
                          SEQ
                            fall.c[i] := -1
                            thump.note := 31
                            play.hiss (8, 2500, 4)
                            press (c, r, TRUE)
                            IF
                              tile (c, r) = t.loose
                                SEQ
                                  IF
                                    (INT mark[(r * max.w) + c]) < m.shakes
                                      shakers := shakers + 1
                                    TRUE
                                      SKIP
                                  mark[(r * max.w) + c] := BYTE (m.falls - 2)
                              tile (c, r) = t.spikes
                                SKIP
                              TRUE
                                mark[(r * max.w) + c] := BYTE m.stones
                        tile (c, r) = t.wall
                          SEQ
                            fall.c[i] := -1
                            thump.note := 31
                            play.hiss (8, 2500, 4)
                        r >= map.h
                          fall.c[i] := -1
                        TRUE
                          SKIP
                    TRUE
                      SKIP
    --}}}
:
--}}}
--{{{  PROC tick
PROC tick ()
  -- a thirtieth of a second
  BOOL fore :
  SEQ
    fore := ((face > 0) AND right) OR ((face < 0) AND left)
    BOOL back :
    SEQ
      back := ((face > 0) AND left) OR ((face < 0) AND right)
      BOOL blocked :
      SEQ
        ticks := ticks + 1
        up.used := up.used AND up
        low.used := low.used AND low
        hit.now := act OR careful
        hit.used := hit.used AND hit.now
        IF
          hit.now AND (NOT hit.used)
            SEQ
              hit.used := TRUE
              want.hit := 12
          want.hit > 0
            want.hit := want.hit - 1
          TRUE
            SKIP
        IF
          (an < a.draw) OR (NOT up)
            IF
              want.parry > 0
                want.parry := want.parry - 1
              TRUE
                SKIP
          NOT up.used
            SEQ
              up.used := TRUE
              want.parry := 10
          want.parry > 0
            want.parry := want.parry - 1
          TRUE
            SKIP
        find.foe ()
        sheathed := sheathed AND ((foe >= 0) AND (NOT act))
        CASE an
          a.stand
            SEQ
              ix := (ix + 1) \ frames.of[a.stand]
              on.ground ()
              IF
                an <> a.stand
                  SKIP
                ((foe >= 0) AND (NOT sheathed)) AND ((foe.far > 0) AND (foe.far <= 110))
                  SEQ
                    set (a.draw)
                    play.hiss (24, 10000, 5)
                TRUE
                  choose ()
          a.start
            SEQ
              IF
                (up AND (NOT up.used)) AND (ix < 4)
                  set (a.sjump)
                up AND (NOT up.used)
                  set (a.rjump)
                TRUE
                  pass (a.run)
              IF
                (an = a.sjump) OR (an = a.rjump)
                  up.used := TRUE
                TRUE
                  on.ground ()
          a.run
            SEQ
              IF
                up AND (NOT up.used)
                  SEQ
                    set (a.rjump)
                    up.used := TRUE
                back
                  set (a.skid)
                ((foe >= 0) AND (NOT sheathed)) AND ((foe.far > 0) AND (foe.far <= 90))
                  set (a.stop)
                careful OR (NOT fore)
                  set (a.stop)
                TRUE
                  pass (a.run)
              IF
                (an = a.run) AND ((ix /\ 7) = 1)
                  play.hiss (42, 2200, 9)
                TRUE
                  SKIP
              IF
                an = a.rjump
                  SKIP
                TRUE
                  on.ground ()
          a.stop
            SEQ
              pass (a.stand)
              on.ground ()
              IF
                (an = a.stop) AND ((ix > 5) AND ((up AND (NOT up.used)) AND fore))
                  SEQ
                    set (a.sjump)
                    up.used := TRUE
                TRUE
                  SKIP
          a.skid
            SEQ
              IF
                ix = 1
                  play.hiss (34, 6000, 3)
                TRUE
                  SKIP
              pass (a.run)
              IF
                an = a.run
                  face := -face
                TRUE
                  SKIP
              on.ground ()
          a.turn
            SEQ
              pass (a.stand)
              IF
                an = a.stand
                  face := -face
                TRUE
                  SKIP
              on.ground ()
              IF
                an = a.stand
                  choose ()
                TRUE
                  SKIP
          a.step
            SEQ
              pass (a.stand)
              IF
                an = a.step
                  INT now :
                  SEQ
                    now := (far * ix) / (frames.of[a.step] - 2)
                    IF
                      (now > gone) AND (now <= far)
                        SEQ
                          move (now - gone, blocked)
                          gone := now
                      TRUE
                        SKIP
                TRUE
                  SKIP
              on.ground ()
          a.sjump, a.rjump
            INT high :
            SEQ
              high := an
              SEQ
                pass (a.run)
                IF
                  an = high
                    --{{{  up and down again
                    INT way :
                    SEQ
                      way := frame.table[first.frame[an] + ix][2]
                      SEQ
                        py := py - way
                        IF
                          (an = a.sjump) AND (ix = 20)
                            IF
                              floor (px / tile.x, row)
                                SEQ
                                  loosen (px / tile.x, row, m.steps)
                                  press (px / tile.x, row, FALSE)
                                  thump.note := 42
                                  IF
                                    on.spikes ()
                                      SEQ
                                        hurt (hearts)
                                        set (a.impaled)
                                    TRUE
                                      SKIP
                              TRUE
                                start.falling (4)
                          (an = a.sjump) AND ((ix < 5) OR (ix > 20))
                            IF
                              floor (px / tile.x, row)
                                loosen (px / tile.x, row, m.steps)
                              TRUE
                                start.falling (2)
                          TRUE
                            SKIP
                      --}}}
                  an = a.run
                    IF
                      high = a.sjump
                        IF
                          fore
                            set (a.start)
                          TRUE
                            set (a.stand)
                      floor (px / tile.x, row)
                        SEQ
                          py := (row * tile.y) + feet
                          ix := 8
                          thump.note := 42
                          on.ground ()
                      TRUE
                        start.falling (4)
                  TRUE
                    SKIP
          a.hop, a.reach
            SEQ
              IF
                ix = 9
                  loosen (px / tile.x, row - 1, m.shakes)
                TRUE
                  SKIP
              IF
                an = a.reach
                  --{{{  go below the edge meanwhile
                  INT to :
                  SEQ
                    to := (edge - (4 * face)) - px
                    px := px + (to / (frames.of[a.reach] - ix))
                    --}}}
                TRUE
                  SKIP
              ix := ix + 1
              IF
                ix < frames.of[an]
                  py := py - frame.table[first.frame[an] + ix][2]
                an = a.hop
                  SEQ
                    py := (row * tile.y) + feet
                    set (a.stand)
                space (px / tile.x, row - 1) AND floor ((px / tile.x) + face, row - 1)
                  SEQ
                    py := (row * tile.y) + (feet - 10)
                    play.hiss (28, 5000, 9)
                    set (a.catch)
                TRUE
                  start.falling (0)
          a.catch
            pass (a.hang)
          a.hang
            SEQ
              ix := (ix + 1) \ frames.of[a.hang]
              IF
                NOT floor ((edge + (8 * face)) / tile.x, row - 1)
                  start.falling (0)
                up
                  SEQ
                    set (a.climb)
                    up.used := TRUE
                low AND (NOT low.used)
                  start.falling (0)
                TRUE
                  SKIP
          a.climb
            climb ()
          a.crouch
            SEQ
              IF
                ix < (frames.of[a.crouch] - 1)
                  ix := ix + 1
                NOT low
                  set (a.rise)
                TRUE
                  SKIP
              on.ground ()
          a.rise, a.land, a.hard, a.bump
            SEQ
              pass (a.stand)
              on.ground ()
          a.fall
            IF
              (lives = 0) AND (py > ((map.h * tile.y) + 90))
                SKIP                               -- out of the level, nobody sees it
              TRUE
                fall ()
          a.leave
            SEQ
              INT to :
              SEQ
                to := (((px / tile.x) * tile.x) + 16) - px
                IF
                  to > 0
                    px := px + 1
                  to < 0
                    px := px - 1
                  TRUE
                    SKIP
                IF
                  ix < (frames.of[a.leave] - 1)
                    ix := ix + 1
                  TRUE
                    over := TRUE
          a.draw, a.struck, a.stunned
            SEQ
              pass (a.ready)
              on.ground ()
          a.sheathe
            SEQ
              pass (a.stand)
              on.ground ()
          a.parry
            SEQ
              pass (a.ready)
              on.ground ()
          a.forth, a.back
            INT old :
            SEQ
              old := px
              pass (a.ready)
              IF
                floor (px / tile.x, row)
                  on.ground ()
                TRUE
                  px := old                        -- not over the edge
          a.strike
            SEQ
              pass (a.ready)
              IF
                (an = a.strike) AND (ix = hit.at)
                  novice.hits ()
                TRUE
                  SKIP
              on.ground ()
          a.ready
            SEQ
              ix := (ix + 1) \ frames.of[a.ready]
              on.ground ()
              IF
                an <> a.ready
                  SKIP
                (foe < 0) OR (foe.far > 140)
                  IF
                    ix = 0
                      set (a.sheathe)
                    TRUE
                      SKIP
                foe.far < 0
                  set (a.turn)
                low AND (NOT low.used)
                  SEQ
                    low.used := TRUE
                    sheathed := TRUE
                    set (a.sheathe)
                want.parry > 0
                  SEQ
                    want.parry := 0
                    set (a.parry)
                want.hit > 0
                  SEQ
                    want.hit := 0
                    set (a.strike)
                fore
                  set (a.forth)
                back
                  set (a.back)
                TRUE
                  SKIP
          a.die, a.impaled
            SEQ
              IF
                ix < (frames.of[an] - 1)
                  ix := ix + 1
                TRUE
                  SKIP
              IF
                floor (px / tile.x, row)
                  SKIP
                TRUE
                  start.falling (0)
          ELSE
            set (a.stand)
        IF
          lives = 0
            dead.for := dead.for + 1
          TRUE
            SKIP
        guards.tick ()
        things.tick ()
        --{{{  a good place to go on after an accident?
        INT c :
        SEQ
          c := px / tile.x
          IF
            ((an = a.stand) AND ((lives > 0) AND floor (c, row))) AND ((tile (c, row) <> t.loose) AND (tile (c, row) <> t.spikes))
              INT room :
              SEQ
                room := ((row / rows) * max.w) + (c / cols)
                IF
                  room = safe.room
                    SKIP
                  TRUE
                    SEQ
                      safe.room := room
                      safe.x := px
                      safe.row := row
                      safe.face := face
            TRUE
              SKIP
          --}}}
:
--}}}
--{{{  PROC begin
PROC begin (VAL INT number, VAL BOOL first)
  -- the level from the beginning, or from the last safe place
  SEQ
    open.level (number)
    find.way ()
    demo := ask.demo AND (way.at >= 0)
    ask.demo := FALSE
    IF
      first
        SEQ
          safe.x := (start.c * tile.x) + 16
          safe.row := start.r
          safe.face := 1
          safe.room := ((start.r / rows) * max.w) + (start.c / cols)
      TRUE
        SKIP
    px := safe.x
    row := safe.row
    face := safe.face
    py := (row * tile.y) + feet
    set (a.stand)
    lives := hearts
    vx := 0
    vy := 0
    fall.from := py
    edge := px
    far := 0
    gone := 0
    then.down := FALSE
    up.used := TRUE
    low.used := TRUE
    over := FALSE
    dead.for := 0
    ticks := 0
    shakers := 0
    start.guards (first)
    SEQ i = 0 FOR max.map
      mark[i] := 0(BYTE)
    SEQ i = 0 FOR max.falls
      SEQ
        fall.c[i] := -1
        fall.y[i] := 0
        fall.v[i] := 0
    SEQ g = 0 FOR gates
      SEQ
        gate.open[g] := 0
        gate.wait[g] := 0
        gate.kept[g] := FALSE
:
--}}}
