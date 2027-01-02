-- GAME.INC - the game: temple, packets, player, bugs

--{{{  PROC game
PROC game (CHAN OF SP fs, ts,
           [4]CHAN OF ORDERS to.child, VAL [4]BOOL child,
           CHAN OF INT want.line, CHAN OF LINES lines,
           CHAN OF INT want.ways, CHAN OF WAYS ways)

  VAL ticks.per.second IS 15625 :
  VAL speed        IS 62 :                   -- pixels per second
  VAL frame.time   IS ticks.per.second / 60 :
  VAL fast         IS 82 :                   -- the same when overclocked
  VAL max.lives    IS 3 :
  VAL reach        IS 9 :                    -- a bug catches the player at this distance
  VAL nap          IS 100 :                  -- a bug sleeps this many steps in the nest
  VAL next.nap     IS 110 :                  -- the next one this much longer
  VAL points.packet IS 10 :
  VAL points.quartz IS 50 :
  VAL points.bug    IS 200 :                 -- 400, 800, 1600 for the next ones
  VAL full.x IS cell * cells.x :
  VAL full.y IS cell * cells.y :
  VAL dx IS [1, 0, -1, 0] :                  -- right, down, left, up
  VAL dy IS [0, 1, 0, -1] :
  VAL nothing IS 0 :
  VAL packet  IS 1 :
  VAL crystal IS 2 :
  VAL column IS 240 :                        -- of the text in the panel

  --{{{  pictures
  VAL max.areas IS 100 :
  [x.size * y.size]BYTE clean, stage, picture :
  [max.areas][4]INT areas :                  -- changed parts: x, y, wide, high
  INT n.areas :
  [128]BYTE colour.of :                      -- for the letters in the figures
  VAL figures IS max.bugs + 1 :                -- the player is the last one
  [figures][2]INT old.x :                    -- where they were painted
  [figures]INT old.y, old.look :
  [figures]BOOL visible :
  --}}}
  --{{{  keyboard
  [128]BOOL down :
  INT last.code, wish :                      -- wish: direction, -1: no key yet
  BOOL running, show.speed :
  BOOL want.menu :                           -- ESC was pressed
  INT last.pressed :                         -- this key went down, 0: already used
  --}}}
  --{{{  game
  [walls]BYTE plan, next.plan :
  [2 * cells.x][2 * cells.y]INT food :       -- every 11 pixels
  INT seed, level, score, high.score, left :
  INT px, py, dir, steps :                   -- place of the player, (0, 0) is the middle of cell (0, 0)
  BOOL moving, caught :
  INT lives :
  INT power, power.time, prize :             -- overclocked: ticks left, ticks for one quartz
  --}}}
  --{{{  bugs
  VAL hunting IS 0 :
  VAL scared  IS 1 :
  VAL crushed IS 2 :
  INT n.bugs, bug.speed, dice :              -- n.bugs: in this temple
  [max.bugs]INT bx, by, bug.dir, bug.steps, bug.rest :
  [max.bugs]INT state, worth :
  [max.bugs]INT way :                        -- decision for the next cell, -1: not yet known
  [max.bugs]BOOL thinking, stale :           -- stale: the bug has turned round, ask again
  --}}}

  #INCLUDE "tbexit.inc"
  #INCLUDE "tbsound.inc"
  VAL tb.midi.size IS 64 * 1024 :            -- CHIPMAN.MID may be so long
  #INCLUDE "tbmidi.inc"
  #INCLUDE "music.inc"
  #INCLUDE "tbesc.inc"
  #INCLUDE "iserver.inc"
  #INCLUDE "tbfont.inc"
  #INCLUDE "painter.inc"
  #INCLUDE "tbmenu.inc"
  #INCLUDE "menu.inc"
  #INCLUDE "maze.inc"

  --{{{  BOOL FUNCTION free
  BOOL FUNCTION free (VAL INT i, j, d)
    -- is there no wall in direction d of cell (i, j)?
    INT n :
    VALOF
      CASE d
        0
          n := ((i + 1) * cells.y) + j
        1
          n := size.v + ((i * (cells.y + 1)) + (j + 1))
        2
          n := (i * cells.y) + j
        3
          n := size.v + ((i * (cells.y + 1)) + j)
      RESULT plan[n] = (BYTE w.none)
  :
  --}}}
  --{{{  PROC order.temple
  PROC order.temple ()
    -- the transputers build it while the player is still in the last one
    SEQ
      invent (seed, next.plan)
      PAR i = 0 FOR 4
        IF
          child[i]
            to.child[i] ! o.plan; next.plan
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC enter.temple
  PROC enter.temple ()
    -- show the temple that was ordered, wait if it is not ready. The lines come in any order
    [x.size]BYTE line :
    INT y, now :
    BOOL got :
    TIMER clock :
    SEQ
      IF
        mode = m.ring                        -- the first temple
          SKIP
        TRUE
          play.music (m.wait)
      PAR i = 0 FOR 4
        IF
          child[i]
            to.child[i] ! o.start
          TRUE
            SKIP
      plan := next.plan
      SEQ i = 0 FOR y.size
        IF
          running                            -- ESC, with few transputers it takes a while
            SEQ
              want.line ! 0
              got := FALSE
              WHILE (NOT got) AND running    -- the music goes on
                SEQ
                  clock ? now
                  ALT
                    lines ? y; line
                      got := TRUE
                    clock ? AFTER now PLUS (ticks.per.second / 50)
                      SEQ
                        show ()
                        look.menu ()
              IF
                got
                  VAL at IS y * x.size :
                  SEQ
                    [clean FROM at FOR x.size] := line
                    [stage FROM at FOR x.size] := line
                    [picture FROM at FOR x.size] := line
                    touch (0, y, x.size, 1)
                    show ()
                    look.menu ()
                TRUE
                  SKIP                       -- ESC five times
          TRUE
            SKIP
      SEQ f = 0 FOR figures
        visible[f] := FALSE
      order.temple ()
  :
  --}}}
  --{{{  PROC spread
  PROC spread ()
    -- packets on all ways, a quartz in each corner
    PROC lay (VAL INT i, j, kind)
      VAL x IS (left.edge + (cell / 2)) + (i * (cell / 2)) :
      VAL y IS (top.edge + (cell / 2)) + (j * (cell / 2)) :
      SEQ
        food[i][j] := kind
        left := left + 1
        IF
          kind = packet
            SEQ
              put (stage, field.x, x - 1, y - 4, packets)
              put (picture, field.x, x - 1, y - 4, packets)
              touch (x - 1, y - 4, packet.x, packet.y)
          TRUE
            SEQ
              put (stage, field.x, x - 3, y - 7, quartz)
              put (picture, field.x, x - 3, y - 7, quartz)
              touch (x - 3, y - 7, quartz.x, quartz.y)
    :
    SEQ
      left := 0
      SEQ i = 0 FOR 2 * cells.x
        SEQ j = 0 FOR 2 * cells.y
          food[i][j] := nothing
      SEQ j = 0 FOR cells.y
        SEQ
          SEQ i = 0 FOR cells.x
            IF
              (j = nest.y) AND ((i = nest.x) OR (i = (nest.x + 1)))
                SKIP
              TRUE
                SEQ
                  IF
                    ((i = 0) OR (i = (cells.x - 1))) AND ((j = 1) OR (j = (cells.y - 2)))
                      lay (2 * i, 2 * j, crystal)
                    TRUE
                      lay (2 * i, 2 * j, packet)
                  IF
                    (i < (cells.x - 1)) AND free (i, j, 0)
                      lay ((2 * i) + 1, 2 * j, packet)
                    TRUE
                      SKIP
                  IF
                    (j < (cells.y - 1)) AND free (i, j, 1)
                      lay (2 * i, (2 * j) + 1, packet)
                    TRUE
                      SKIP
          show ()
  :
  --}}}
  --{{{  PROC show.score
  PROC show.score ()
    SEQ
      number (column, 58, c.gold, score)
      IF
        score > high.score
          SEQ
            high.score := score
            number (column, 80, c.gold, high.score)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC message
  PROC message (VAL INT colour, VAL []BYTE string)
    text (column, 162, colour, string)
  :
  --}}}
  --{{{  PROC ask.way
  PROC ask.way (VAL INT b, i, j)
    -- the bug heads for cell (i, j): which way does it want to take there?
    [q.size]INT ask :
    SEQ
      dice := ((dice * 25173) + 13849) /\ #FFFF
      ask[q.bug] := b
      ask[q.x] := i
      ask[q.y] := j
      ask[q.dir] := bug.dir[b]
      ask[q.goal.x] := ((px + (cell / 2)) / cell) \ cells.x
      ask[q.goal.y] := (py + (cell / 2)) / cell
      ask[q.goal.d] := dir
      ask[q.kind] := b \ kinds
      ask[q.scared] := state[b] /\ scared
      ask[q.dice] := dice >> 4
      way[b] := -1
      thinking[b] := TRUE
      stale[b] := FALSE
      PAR i = 0 FOR 4
        IF
          child[i]
            to.child[i] ! o.ask; ask
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC ask.ahead
  PROC ask.ahead (VAL INT b)
    -- the bug is between two cells, ask for the one in front of it
    INT i, j :
    SEQ
      i := bx[b] / cell
      j := by[b] / cell
      CASE bug.dir[b]
        0
          i := (i + 1) \ cells.x
        1
          j := j + 1
        ELSE
          SKIP
      ask.way (b, i, j)
  :
  --}}}
  --{{{  PROC listen
  PROC listen ()
    -- what did the bugs decide?
    [max.bugs]INT answer :
    SEQ
      want.ways ! 0
      ways ? answer
      SEQ b = 0 FOR max.bugs
        IF
          answer[b] < 0
            SKIP
          TRUE
            SEQ
              thinking[b] := FALSE
              IF
                stale[b]
                  ask.ahead (b)
                TRUE
                  way[b] := answer[b]
  :
  --}}}
  --{{{  PROC turn.round
  PROC turn.round (VAL INT b)
    -- only between two cells, and not in the gate of the nest
    VAL i IS bx[b] / cell :
    VAL BOOL gate IS (((i = nest.x) OR (i = (nest.x + 1))) AND ((bx[b] \ cell) = 0)) AND
                     ((by[b] > ((nest.y - 1) * cell)) AND (by[b] <= (nest.y * cell))) :
    IF
      gate OR (((bx[b] \ cell) = 0) AND ((by[b] \ cell) = 0))
        SKIP
      TRUE
        SEQ
          bug.dir[b] := (bug.dir[b] + 2) /\ 3
          IF
            thinking[b]
              stale[b] := TRUE               -- the answer will be for the wrong cell
            TRUE
              ask.ahead (b)
  :
  --}}}
  --{{{  PROC overclock
  PROC overclock ()
    -- a quartz: the chip runs faster and all bugs get scared
    SEQ
      power := power.time
      prize := 0
      play.noise (n.quartz)
      play.music (m.fast)
      message (c.gold, "OVERCLOCK")
      SEQ b = 0 FOR n.bugs
        IF
          state[b] = hunting
            SEQ
              state[b] := scared
              turn.round (b)
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC cool.down
  PROC cool.down (VAL INT time)
    IF
      power > time
        power := power - time
      power > 0
        SEQ
          power := 0
          play.music (m.play)
          message (c.green, "         ")
          SEQ b = 0 FOR n.bugs
            IF
              state[b] = scared
                state[b] := hunting
              TRUE
                SKIP
      TRUE
        SKIP
  :
  --}}}
  --{{{  PROC go.home
  PROC go.home (VAL INT b, sleep)
    SEQ
      bx[b] := (nest.x + (b /\ 1)) * cell
      by[b] := nest.y * cell
      bug.dir[b] := 1
      bug.steps[b] := -sleep
      state[b] := hunting
      stale[b] := FALSE
      way[b] := 3                            -- out through the gate
  :
  --}}}
  --{{{  PROC eat
  PROC eat ()
    VAL half IS cell / 2 :
    IF
      ((px \ half) = 0) AND ((py \ half) = 0)
        VAL i IS px / half :
        VAL j IS py / half :
        IF
          food[i][j] <> nothing
            VAL x IS ((left.edge + half) + px) - 3 :
            VAL y IS ((top.edge + half) + py) - 7 :
            SEQ
              IF
                food[i][j] = packet
                  SEQ
                    score := score + points.packet
                    play.noise (n.chew)
                TRUE
                  SEQ
                    score := score + points.quartz
                    overclock ()
              food[i][j] := nothing
              left := left - 1
              -- the player stands on it, so it needs not be sent
              SEQ r = y FOR quartz.y
                [stage FROM (r * x.size) + x FOR quartz.x] := [clean FROM (r * x.size) + x FOR quartz.x]
              show.score ()
              number (column, 124, c.gold, left)
          TRUE
            SKIP
      TRUE
        SKIP
  :
  --}}}
  --{{{  PROC walk
  PROC walk ()
    -- one pixel
    SEQ
      IF
        wish < 0
          moving := FALSE                    -- wait for the first key
        ((px \ cell) = 0) AND ((py \ cell) = 0)
          VAL i IS px / cell :
          VAL j IS py / cell :
          SEQ
            IF
              free (i, j, wish)
                dir := wish
              TRUE
                SKIP
            moving := free (i, j, dir)
        TRUE
          SEQ
            moving := TRUE
            IF
              wish = ((dir + 2) /\ 3)
                dir := wish                  -- turn round at any place
              TRUE
                SKIP
      IF
        moving
          SEQ
            px := ((px + dx[dir]) + full.x) \ full.x
            py := py + dy[dir]
            steps := steps + 1
            eat ()
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC meet
  PROC meet ()
    -- did the player and a bug run into each other?
    SEQ b = 0 FOR n.bugs
      INT ex, ey :
      SEQ
        ex := bx[b] - px
        ey := by[b] - py
        IF
          ex < 0
            ex := -ex
          TRUE
            SKIP
        IF
          ex > (full.x / 2)
            ex := full.x - ex                -- through the tunnel
          TRUE
            SKIP
        IF
          ey < 0
            ey := -ey
          TRUE
            SKIP
        IF
          ((ex + ey) >= reach) OR (state[b] = crushed)
            SKIP
          state[b] = hunting
            caught := TRUE
          TRUE
            --{{{  crushed
            SEQ
              state[b] := crushed
              worth[b] := prize
              play.noise (n.crush)
              bug.steps[b] := -(speed / 2)   -- its points stay for a moment
              score := score + (points.bug << prize)
              IF
                prize < 3
                  prize := prize + 1
                TRUE
                  SKIP
              show.score ()
            --}}}
  :
  --}}}
  --{{{  PROC crawl
  PROC crawl (VAL INT b)
    -- one pixel
    BOOL go :
    SEQ
      go := TRUE
      bug.steps[b] := bug.steps[b] + 1
      IF
        state[b] = crushed
          SEQ
            go := FALSE
            IF
              (bug.steps[b] >= 0) AND (NOT thinking[b])
                go.home (b, nap)
              TRUE
                SKIP
        bug.steps[b] <= 0
          go := FALSE                        -- still sleeping
        ((bx[b] \ cell) = 0) AND ((by[b] \ cell) = 0)
          IF
            way[b] < 0
              go := FALSE                    -- still thinking
            TRUE
              --{{{  next way, and ask at once what to do at the next cell
              SEQ
                bug.dir[b] := way[b]
                ask.way (b, (((bx[b] / cell) + dx[bug.dir[b]]) + cells.x) \ cells.x,
                         (by[b] / cell) + dy[bug.dir[b]])
              --}}}
        TRUE
          SKIP
      IF
        go
          SEQ
            bx[b] := ((bx[b] + dx[bug.dir[b]]) + full.x) \ full.x
            by[b] := by[b] + dy[bug.dir[b]]
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC paint.figures
  PROC paint.figures ()
    VAL half IS cell / 2 :
    VAL x0 IS (left.edge + half) - 6 :
    VAL y0 IS (top.edge + half) - 10 :
    VAL BOOL blink IS (power < ((3 * ticks.per.second) / 2)) AND
                      (((power / (ticks.per.second / 8)) /\ 1) = 1) :
    SEQ
      lift ()
      SEQ b = 0 FOR n.bugs
        INT step, colours :
        SEQ
          step := 0
          IF
            bug.steps[b] > 0
              step := (bug.steps[b] >> 2) /\ 1
            TRUE
              SKIP
          IF
            state[b] = crushed
              place (b, x0 + bx[b], y0 + by[b], 100 + worth[b], prizes[worth[b]])
            TRUE
              SEQ
                IF
                  state[b] = hunting
                    colours := b \ kinds
                  blink
                    colours := d.blink
                  TRUE
                    colours := d.scared
                dress (colours)
                place (b, x0 + bx[b], y0 + by[b], (((colours << 2) \/ bug.dir[b]) << 1) \/ step,
                       bugs[bug.dir[b]][step])
      --{{{  the player glows when it is overclocked
      VAL step IS (steps >> 2) /\ 1 :
      INT glow :
      SEQ
        dress (0)
        glow := c.chip
        IF
          power = 0
            SKIP
          ((power / (ticks.per.second / 10)) /\ 1) = 1
            glow := c.hot
          TRUE
            glow := c.warm
        colour.of[INT 'k'] := BYTE glow
        place (max.bugs, x0 + px, y0 + py, (((glow << 2) \/ dir) << 1) \/ step, chips[dir][step])
        colour.of[INT 'k'] := BYTE c.chip
      --}}}
  :
  --}}}
  --{{{  PROC show.lives
  PROC show.lives ()
    SEQ i = 0 FOR max.lives
      VAL x IS column + (i * 18) :
      VAL y IS 143 :
      SEQ
        SEQ j = y FOR chip.y
          [picture FROM (j * x.size) + x FOR chip.x] := [clean FROM (j * x.size) + x FOR chip.x]
        IF
          i < lives
            put (picture, x.size, x, y, chips[1][0])
          TRUE
            SKIP
        touch (x, y, chip.x, chip.y)
  :
  --}}}
  --{{{  PROC pause
  PROC pause (VAL INT tenths)
    -- the keyboard still works
    TIMER clock :
    INT now :
    SEQ i = 0 FOR tenths
      IF
        running
          SEQ
            SEQ i = 0 FOR 5                  -- often enough for the music
              SEQ
                show ()
                look.menu ()
                clock ? now
                clock ? AFTER now PLUS (ticks.per.second / 50)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC line.up
  PROC line.up ()
    -- everybody to the start
    SEQ
      px := (nest.x * cell) + (cell / 2)     -- between the two halves
      py := 4 * cell
      dir := 0
      steps := 0
      wish := -1
      moving := FALSE
      caught := FALSE
      power := 0
      prize := 0
      --{{{  a bug may still be thinking: wait and forget it
      SEQ b = 0 FOR max.bugs
        SEQ
          stale[b] := FALSE
          WHILE thinking[b]
            TIMER clock :
            INT now :
            SEQ
              listen ()
              clock ? now
              clock ? AFTER now PLUS (ticks.per.second / 100)
      --}}}
      SEQ b = 0 FOR n.bugs
        SEQ
          go.home (b, nap + (b * next.nap))
          bug.rest[b] := 0
      paint.figures ()
  :
  --}}}
  --{{{  PROC labels
  PROC labels ()
    SEQ
      put (picture, x.size, 267, 14, chips[1][1])         -- in the gable
      touch (267, 14, chip.x, chip.y)
      text (253, 32, c.ink, "CHIPMAN")
      text (column, 49, c.dim, "SCORE")
      number (column, 58, c.gold, score)
      text (column, 71, c.dim, "HIGH")
      number (column, 80, c.gold, high.score)
      text (column, 93, c.dim, "LEVEL")
      number (column, 102, c.gold, level)
      text (column, 115, c.dim, "PACKETS")
      number (column, 124, c.gold, left)
      show.lives ()
      text (column, 175, c.dim, "ESC MENU")
      show ()
  :
  --}}}

  TIMER clock :
  INT now, last, next.frame, rest, frames, second :
  SEQ
    --{{{  start
    so.write.string.nl (fs, ts, "")
    so.write.string.nl (fs, ts, "  Cursor keys or W A S D: move")
    so.write.string.nl (fs, ts, "  T show pictures per second   M sound   ESC menu")
    tb.exit.start ()
    start.sound ()
    IF
      sound
        SKIP
      TRUE
        so.write.string.nl (fs, ts, "  There is no AdLib card, so there is no sound")
    SEQ i = 0 FOR 128
      SEQ
        down[i] := FALSE
        colour.of[i] := 0(BYTE)
    SEQ i = 0 FOR SIZE c.letters
      colour.of[INT c.letters[i]] := BYTE (c.first + i)
    down[#1C] := TRUE                        -- the Enter key of the start
    last.code := #1C
    running := TRUE
    tb.escape.start ()
    want.menu := FALSE
    last.pressed := 0
    show.speed := FALSE
    n.areas := 0
    high.score := 0
    n.bugs := 0
    SEQ b = 0 FOR max.bugs
      SEQ
        thinking[b] := FALSE
        stale[b] := FALSE
    left := 0
    tb.exit.text (tb.exit.screen)
    interrupt (#10(INT16), #0013, 0, 0, 0)
    SEQ i = 0 FOR temple.colours
      interrupt (#10(INT16), #1010, i, (palette[i][1] << 8) \/ palette[i][2], palette[i][0] << 8)
    SEQ i = 0 FOR SIZE figure.colours
      interrupt (#10(INT16), #1010, c.first + i,
                 (figure.colours[i][1] << 8) \/ figure.colours[i][2], figure.colours[i][0] << 8)
    clock ? seed                             -- the PC never takes exactly the same time
    seed := seed /\ #FFFF
    dice := seed
    --}}}
    order.temple ()
    WHILE running
      --{{{  one game
      SEQ
        level := 0
        score := 0
        lives := max.lives
        left := 0
        WHILE running AND (lives > 0)
          SEQ
            IF
              left = 0
                --{{{  new temple
                SEQ
                  level := level + 1
                  enter.temple ()
                  spread ()
                  labels ()
                  --{{{  two bugs, three, four, then one more in every second temple
                  IF
                    level < 4
                      n.bugs := level + 1
                    TRUE
                      n.bugs := 4 + ((level - 3) / 2)
                  IF
                    n.bugs > max.bugs
                      n.bugs := max.bugs
                    TRUE
                      SKIP
                  --}}}
                  --{{{  a quartz works for 7 seconds, later for less
                  power.time := (15 - level) * (ticks.per.second / 2)
                  IF
                    power.time < (3 * ticks.per.second)
                      power.time := 3 * ticks.per.second
                    TRUE
                      SKIP
                  --}}}
                  bug.speed := 48 + (2 * level)
                  IF
                    bug.speed > speed
                      bug.speed := speed
                    TRUE
                      SKIP
                --}}}
              TRUE
                SKIP
            play.music (m.wait)
            line.up ()
            message (c.green, "READY    ")
            eat ()
            clock ? last
            next.frame := last
            second := last
            rest := 0
            frames := 0
            WHILE (running AND (left > 0)) AND (NOT caught)
              SEQ
                listen ()
                IF
                  (mode = m.wait) AND (wish >= 0)
                    play.music (m.play)
                  TRUE
                    SKIP
                --{{{  move: as many pixels as the time allows
                clock ? now
                INT time :
                BOOL more :
                SEQ
                  time := now MINUS last
                  last := now
                  IF
                    wish < 0
                      time := 0              -- all wait for the first key
                    time > (ticks.per.second / 10)
                      time := ticks.per.second / 10
                    TRUE
                      SKIP
                  --{{{  how far does everybody get?
                  IF
                    power > 0
                      rest := rest + (time * fast)
                    TRUE
                      rest := rest + (time * speed)
                  SEQ b = 0 FOR n.bugs
                    IF
                      state[b] = scared
                        bug.rest[b] := bug.rest[b] + (time * ((bug.speed * 5) / 8))
                      TRUE
                        bug.rest[b] := bug.rest[b] + (time * bug.speed)
                  --}}}
                  cool.down (time)
                  more := TRUE
                  WHILE more AND (NOT caught)
                    SEQ
                      more := FALSE
                      IF
                        rest >= ticks.per.second
                          SEQ
                            rest := rest - ticks.per.second
                            more := TRUE
                            IF
                              left > 0
                                walk ()
                              TRUE
                                SKIP
                        TRUE
                          SKIP
                      SEQ b = 0 FOR n.bugs
                        IF
                          bug.rest[b] >= ticks.per.second
                            SEQ
                              bug.rest[b] := bug.rest[b] - ticks.per.second
                              more := TRUE
                              crawl (b)
                          TRUE
                            SKIP
                      meet ()
                --}}}
                paint.figures ()
                show ()
                IF
                  want.menu
                    SEQ
                      look.menu ()
                      clock ? last           -- nobody has moved in the meantime
                      next.frame := last
                  TRUE
                    SKIP
                --{{{  pictures per second
                frames := frames + 1
                IF
                  (now MINUS second) >= ticks.per.second
                    SEQ
                      IF
                        wish < 0
                          SKIP               -- READY stays until the first key
                        show.speed
                          SEQ
                            message (c.green, "         ")
                            number (column, 162, c.green, frames)
                        power > 0
                          SKIP               -- OVERCLOCK stays
                        TRUE
                          message (c.green, "         ")
                      frames := 0
                      second := now
                  TRUE
                    SKIP
                --}}}
                next.frame := next.frame PLUS frame.time
                clock ? now
                IF
                  now AFTER next.frame
                    next.frame := now
                  TRUE
                    clock ? AFTER next.frame
            IF
              NOT running
                SKIP
              left = 0
                SEQ
                  play.music (m.silence)
                  play.noise (n.complete)
                  message (c.green, "COMPLETE ")
                  pause (15)
              TRUE
                --{{{  caught
                SEQ
                  lives := lives - 1
                  play.music (m.silence)
                  play.noise (n.caught)
                  message (c.red, "OUCH     ")
                  pause (5)
                  SEQ i = 0 FOR 12           -- the chip gets dizzy
                    SEQ
                      dir := (dir + 1) /\ 3
                      paint.figures ()
                      pause (1)
                  show.lives ()
                --}}}
        IF
          running
            --{{{  game over, a new one starts with the next direction key
            SEQ
              play.noise (n.over)
              message (c.red, "GAME OVER")
              pause (10)
              wish := -1
              WHILE running AND (wish < 0)
                pause (1)
            --}}}
          TRUE
            SKIP
      --}}}
    tb.clean ()                              -- silence and text
    so.write.string.nl (fs, ts, "Thank you for playing.")
    tb.exit ()
:
--}}}
