-- GAME.INC - the game: ball, stones, menu
-- needs all the other files. Lengths are in cells, times in seconds

--{{{  how it feels: change it here
VAL REAL32 push       IS 0.045(REAL32) :     -- mouse pushes: speed for each step of the mouse
VAL REAL32 push.rub   IS 1.2(REAL32) :      -- how fast it slows down by itself
VAL REAL32 ice        IS 0.25(REAL32) :     -- on ice all this is weaker
VAL REAL32 slope.pull IS 11.0(REAL32) :
VAL REAL32 bounce     IS 0.55(REAL32) :     -- so much speed is left after a wall
VAL REAL32 kick       IS 9.0(REAL32) :      -- speed after a bumper
VAL REAL32 most.speed IS 15.0(REAL32) :
VAL REAL32 touch      IS 0.4(REAL32) :      -- slower than this a stone does not open
--}}}
VAL second IS 15625 :
VAL REAL32 demo.most  IS 16.0(REAL32) :     -- acceleration when the program plays
VAL thin.back IS 4 * second :        -- so long a thin floor is gone
--{{{  what stays when LEVELS.TXT is read once more
INT serial :                         -- of the level, so tiles that come too late are not mixed up
INT rows.left :                      -- of the table with mixed colours, they only come once
--}}}

--{{{  PROC game
PROC game (CHAN OF BOOL ask, CHAN OF UP ready, CHAN OF BALLS balls,
           [4]CHAN OF DOWN to.child, VAL [4]BOOL child,
           VAL INT workers, VAL BOOL mouse, CHAN OF FRAME frames, CHAN OF EVENTS events,
           INT level, BOOL again)
  -- again: read LEVELS.TXT once more, then come back. Otherwise it is the end

  --{{{  state
  VAL REAL32 zero IS 0.0(REAL32) :
  VAL REAL32 one IS 1.0(REAL32) :
  VAL s.load IS 0 :                  -- the first rough picture is not complete
  VAL s.play IS 1 :
  VAL s.fall IS 2 :
  VAL s.done IS 3 :                  -- all stones are open, the ball sinks into the floor
  VAL s.sink IS 4 :                  -- the same, but somebody has pressed a key for another level
  VAL s.rise IS 5 :                  -- it comes out of the floor
  VAL REAL32 sink.time IS 0.9(REAL32) :
  VAL REAL32 rise.time IS 0.6(REAL32) :
  REAL32 deep :                      -- how far it has sunk: 0 not at all, 1 the middle, 2 all of it
  REAL32 since :                     -- seconds in s.done, s.sink or s.rise
  INT wish :                         -- where s.sink leads to, see PROC start.level
  BOOL told :                        -- the message is there
  INT state :
  REAL32 px, py, vx, vy, size, light, ax, ay, az :     -- ball: place, speed, ..., axis of the band
  REAL32 hole.x, hole.y :            -- it falls to this place
  BOOL holed :
  VAL gone.room IS 32 :
  [gone.room][2]INT gone :           -- thin floor that is broken: place in the map, since when
  INT gone.count :
  INT under :                        -- place in the map where the ball was before, 0: nowhere
  INT first.stone :                  -- the one that waits for its partner, -1: none
  INT open.stones, lost :
  INT waiting :                      -- so many tiles of the level are missing
  INT parts :                        -- of the ball that are missing
  BOOL armed :                       -- the mouse has moved since the menu is there
  INT rest.x, rest.y :               -- where it was
  [ball.words]REAL32 painted :       -- the ball as the workers have calculated it, see PROC ask.ball
  BOOL stir :                        -- the map has changed since then, the ball mirrors it
  BOOL new.ball :                    -- there is a new picture of the ball in this frame
  BOOL steps.now, steps.old :        -- the last frame has asked for steps, the one before, too
  BOOL centre.now, centre.old :      -- and has put the pointer into the middle
  BOOL demo, menu, running, outstanding, show.speed :
  INT goal :                         -- of the demo: number of a stone, -1: none
  INT chosen, last.key, last.buttons :
  INT now, last, state.since, step.at, count.at, counted, rate :
  INT played :                       -- in ticks
  INT flush.count :
  REAL32 late :                      -- time that is not yet calculated
  INT wrong, wrong.x, wrong.y :
  INT old.left, old.top :            -- where the PC shows the ball, and the pointer
  BOOL old.on :
  INT old.x, old.y, old.kind :
  [most.up]BYTE in.bytes :
  BOOL asked :                       -- PROC collect still has to answer
  VAL bar.letters IS 52 :
  [bar.letters]BYTE bar.now, bar.old :
  TIMER clock :
  --}}}
  --{{{  menu
  VAL menu.lines IS ["GO ON             ", "START AGAIN       ", "NEXT LEVEL        ", "LEVEL BEFORE      ",
                     "SOUND             ", "SHOW HOW IT GOES  ", "QUIT              "] :
  VAL menu.step IS 22 :
  VAL menu.top IS 34 :               -- of the letters
  VAL menu.high IS 192 :
  --}}}

  --{{{  PROC tell
  PROC tell (VAL []INT words)
    PAR i = 0 FOR 4
      IF
        child[i]
          to.child[i] ! (SIZE words)::words
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC take
  PROC take (VAL INT kind, number, length)
    -- something from a worker, the bytes are in in.bytes
    IF
      kind = u.mix
        SEQ
          mix[number] := [in.bytes FROM 0 FOR 256]
          rows.left := rows.left - 1
      kind = serial
        SEQ
          VAL [tile.words]INT pixels RETYPES [in.bytes FROM 0 FOR tile.size] :
          put.tile (number /\ #FFFF, number >= #10000, pixels)
          IF
            (waiting > 0) AND (number < #10000)
              waiting := waiting - 1
            TRUE
              SKIP
      TRUE
        SKIP                         -- from the level before
  :
  --}}}
  --{{{  PROC take.ball
  PROC take.ball (VAL INT number, length)
    -- the pixels of one worker, they are in in.bytes
    INT i :
    SEQ
      i := number
      SEQ k = 0 FOR length / 2
        VAL place IS k + k :
        SEQ
          ball.colour[i] := in.bytes[place]
          ball.much[i] := in.bytes[place + 1]
          i := i + workers
      parts := parts - 1
  :
  --}}}
  --{{{  PROC listen
  PROC listen (VAL INT until, BOOL more)
    -- takes one thing from the workers, more is FALSE if nothing comes until then
    INT kind, number, length :
    SEQ
      IF
        asked
          SKIP
        TRUE
          SEQ
            ask ! TRUE
            asked := TRUE
      PRI ALT
        balls ? number; length::in.bytes
          SEQ
            take.ball (number, length)
            more := TRUE
        ready ? kind; number; length::in.bytes
          SEQ
            asked := FALSE
            take (kind, number, length)
            more := TRUE
        clock ? AFTER until
          more := FALSE
  :
  --}}}
  --{{{  PROC place.ball
  PROC place.ball ()
    -- to the start
    SEQ
      px := (REAL32 ROUND start.x) + 0.5(REAL32)
      py := (REAL32 ROUND start.y) + 0.5(REAL32)
      vx := zero
      vy := zero
      size := radius
      light := one
      late := zero
      deep := zero
      under := 0
  :
  --}}}
  --{{{  PROC start.level
  PROC start.level (VAL INT step)
    -- 0: the same again, 1: the next one, -1: the one before
    [level.words]INT words :
    SEQ
      level := ((level + step) + levels) \ levels
      make.level (level, wrong, wrong.x, wrong.y)
      serial := serial + 1
      words[0] := d.level
      words[1] := serial
      [words FROM 2 FOR map.size] := map
      tell (words)
      waiting := tiles
      SEQ i = 0 FOR bands
        band[i] := 0
      state := s.load
      first.stone := -1
      open.stones := 0
      gone.count := 0
      lost := 0
      played := 0
      goal := -1
      ball.on := FALSE
      ax := 0.5(REAL32)
      ay := 0.3(REAL32)
      az := 0.81(REAL32)
      place.ball ()
      show.panel (0)
  :
  --}}}
  --{{{  PROC turn.stones
  PROC turn.stones ()
    -- one step of every stone that opens or closes
    SEQ i = 0 FOR stone.count
      INT place, open :
      SEQ
        place := stones[i][0]
        open := stones[i][2]
        IF
          open = stones[i][3]
            SKIP
          TRUE
            INT rays :
            SEQ
              IF
                open < stones[i][3]
                  open := open + 1
                TRUE
                  open := open - 1
              stones[i][2] := open
              rays := 2
              IF
                open = stones[i][3]
                  rays := 4
                TRUE
                  SKIP
              map[place] := (k.pair \/ (stones[i][1] << 8)) \/ (open << 16)
              stir := TRUE
              tell ([d.cell, place, map[place], rays])
  :
  --}}}
  --{{{  PROC touch.stone
  PROC touch.stone (VAL INT place, volume)
    -- the ball has hit the pair stone at this place of the map
    SEQ i = 0 FOR stone.count
      IF
        (stones[i][0] <> place) OR (stones[i][3] <> 0)
          SKIP                       -- another one, or it is open already
        TRUE
          INT f :
          SEQ
            f := first.stone
            stones[i][3] := all.open
            open.stones := open.stones + 1
            whoosh ()
            goal := -1
            IF
              f < 0
                first.stone := i
              stones[f][1] = stones[i][1]
                SEQ
                  first.stone := -1
                  IF
                    open.stones = stone.count
                      SKIP
                    TRUE
                      ding (2)
              TRUE
                SEQ                  -- the wrong one: the first closes, this one stays open
                  stones[f][3] := 0
                  open.stones := open.stones - 1
                  first.stone := i
                  klong (12, 40)
  :
  --}}}
  --{{{  PROC hit
  PROC hit (VAL REAL32 speed, VAL INT place)
    VAL kind IS map[place] /\ #FF :
    INT volume :
    SEQ
      volume := INT TRUNC (speed * 1.5(REAL32))
      IF
        volume > 15
          volume := 15
        TRUE
          SKIP
      IF
        speed < touch
          SKIP
        kind = k.bump
          tone (9, 2200, 7)
        TRUE
          SEQ
            klong (volume, 57)
            IF
              kind = k.pair
                touch.stone (place, volume)
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC collide
  PROC collide (VAL INT cx, cy)
    -- ball against the stone in this cell, if there is one
    VAL place IS ((cy + 1) * row) + (cx + 1) :
    VAL kind IS map[place] /\ #FF :
    IF
      kind < k.stone
        SKIP
      TRUE
        REAL32 qx, qy, dx, dy, d :
        SEQ
          --{{{  the point of the stone that is next to the ball
          VAL REAL32 x0 IS REAL32 ROUND cx :
          VAL REAL32 y0 IS REAL32 ROUND cy :
          SEQ
            qx := px
            qy := py
            IF
              px < x0
                qx := x0
              px > (x0 + one)
                qx := x0 + one
              TRUE
                SKIP
            IF
              py < y0
                qy := y0
              py > (y0 + one)
                qy := y0 + one
              TRUE
                SKIP
          --}}}
          dx := px - qx
          dy := py - qy
          d := (dx * dx) + (dy * dy)
          IF
            (d >= (radius * radius)) OR (d < 0.000001(REAL32))
              SKIP
            TRUE
              REAL32 v, out :
              SEQ
                d := SQRT (d)
                dx := dx / d
                dy := dy / d
                px := qx + (dx * radius)
                py := qy + (dy * radius)
                v := (vx * dx) + (vy * dy)
                IF
                  v < zero
                    SEQ
                      out := (-v) * bounce
                      IF
                        (kind = k.bump) AND (out < kick)
                          out := kick
                        TRUE
                          SKIP
                      IF
                        out < 0.15(REAL32)
                          out := zero
                        TRUE
                          SKIP
                      vx := vx + ((out - v) * dx)
                      vy := vy + ((out - v) * dy)
                      hit (-v, place)
                  TRUE
                    SKIP
  :
  --}}}
  --{{{  PROC fall
  PROC fall (VAL BOOL hole, VAL REAL32 x, y)
    SEQ
      state := s.fall
      state.since := now
      holed := hole
      hole.x := x
      hole.y := y
      lost := lost + 1
      goal := -1
      tone (34, 9000, -4)
  :
  --}}}
  --{{{  PROC change.floor
  PROC change.floor (VAL INT place, word)
    SEQ
      map[place] := word
      stir := TRUE
      tell ([d.cell, place, word, 4])
  :
  --}}}
  --{{{  PROC break.floor
  PROC break.floor ()
    -- has the ball just left a thin floor? If too many are broken this one holds
    VAL here IS (((INT TRUNC (py + one)) * row) + (INT TRUNC (px + one))) :
    IF
      here = under
        SKIP
      TRUE
        SEQ
          IF
            (map[under] = k.thin) AND (gone.count < gone.room)
              SEQ
                gone[gone.count][0] := under
                gone[gone.count][1] := now
                gone.count := gone.count + 1
                change.floor (gone[gone.count - 1][0], k.gone)
                crack ()
            TRUE
              SKIP
          under := here
  :
  --}}}
  --{{{  PROC mend.floor
  PROC mend.floor ()
    -- the oldest one is always the first
    IF
      (gone.count > 0) AND ((now MINUS gone[0][1]) > thin.back)
        SEQ
          change.floor (gone[0][0], k.thin)
          gone.count := gone.count - 1
          SEQ i = 0 FOR gone.count
            SEQ
              gone[i][0] := gone[i + 1][0]
              gone[i][1] := gone[i + 1][1]
      TRUE
        SKIP
  :
  --}}}
  --{{{  PROC look.down
  PROC look.down ()
    -- is there still something below the ball?
    VAL cx IS (INT TRUNC (px + one)) - 1 :
    VAL cy IS (INT TRUNC (py + one)) - 1 :
    REAL32 x, y :
    INT word :
    SEQ
      word := map[((cy + 1) * row) + (cx + 1)]
      x := (px - (REAL32 ROUND cx)) - 0.5(REAL32)
      y := (py - (REAL32 ROUND cy)) - 0.5(REAL32)
      CASE word /\ #FF
        k.void
          fall (FALSE, zero, zero)
        k.hole
          IF
            ((x * x) + (y * y)) < (pit * pit)
              fall (TRUE, (REAL32 ROUND cx) + 0.5(REAL32), (REAL32 ROUND cy) + 0.5(REAL32))
            TRUE
              SKIP
        k.path
          VAL arms IS word >> 8 :
          VAL REAL32 far IS half.way + 0.04(REAL32) :       -- a little mercy
          BOOL good :
          SEQ
            good := ((x * x) + (y * y)) < (far * far)
            IF
              (ABS (y)) < far
                good := good OR ((((arms /\ 1) <> 0) AND (x <= zero)) OR (((arms /\ 2) <> 0) AND (x >= zero)))
              TRUE
                SKIP
            IF
              (ABS (x)) < far
                good := good OR ((((arms /\ 4) <> 0) AND (y <= zero)) OR (((arms /\ 8) <> 0) AND (y >= zero)))
              TRUE
                SKIP
            IF
              good
                SKIP
              TRUE
                fall (FALSE, zero, zero)
        ELSE
          SKIP
  :
  --}}}
  --{{{  PROC guide
  PROC guide (REAL32 fx, fy)
    -- the demo plays: acceleration for the ball. It goes to a stone cell by cell
    VAL cx IS INT TRUNC px :
    VAL cy IS INT TRUNC py :
    VAL here IS ((cy + 1) * row) + (cx + 1) :
    VAL step IS [-1, 1, -row, row] :
    INT next, best :
    REAL32 x, y, d, speed, room :
    BOOL beside :
    SEQ
      beside := FALSE
      fx := zero
      fy := zero
      --{{{  a new goal: the partner of the open stone, or any
      IF
        goal >= 0
          SKIP
        TRUE
          SEQ
            SEQ i = 0 FOR stone.count
              IF
                (goal >= 0) OR (stones[i][3] <> 0)
                  SKIP
                (first.stone >= 0) AND (stones[i][1] <> stones[first.stone][1])
                  SKIP
                TRUE
                  goal := i
            IF
              goal >= 0
                find.ways (stones[goal][0])
              TRUE
                SKIP
      --}}}
      IF
        (goal < 0) OR (distance[here] < 0)
          SKIP
        TRUE
          SEQ
            --{{{  the next cell
            next := here
            best := distance[here]
            IF
              best = 0
                next := stones[goal][0]
              TRUE
                SEQ d = 0 FOR 4
                  BOOL free :
                  SEQ
                    way (here, d, free)
                    -- as short as possible, and rather not over a slope or beside a wrong stone
                    IF
                      (free AND (distance[here + step[d]] >= 0)) AND ((distance[here + step[d]] < best) OR
                        ((distance[here + step[d]] = best) AND (((map[next] /\ #FF) = k.slope) OR beside)))
                        SEQ
                          best := distance[here + step[d]]
                          next := here + step[d]
                          --{{{  is it beside a stone it does not want?
                          beside := FALSE
                          SEQ i = 0 FOR 4
                            VAL place IS next + step[i] :
                            beside := beside OR (((map[place] /\ #FF) = k.pair) AND (place <> stones[goal][0]))
                          --}}}
                      TRUE
                        SKIP
            --}}}
            x := ((REAL32 ROUND (next \ row)) - 0.5(REAL32)) - px
            y := ((REAL32 ROUND (next / row)) - 0.5(REAL32)) - py
            d := (x * x) + (y * y)
            d := (SQRT (d)) + 0.001(REAL32)
            speed := 3.6(REAL32)
            CASE map[here] /\ #FF
              k.path
                speed := 2.4(REAL32)
              k.ice
                speed := 1.8(REAL32)
              ELSE
                SKIP
            --{{{  slow beside a bumper, and before a stone it does not want
            IF
              distance[here] = 0
                SKIP
              TRUE
                SEQ i = 0 FOR 4
                  VAL kind IS map[next + step[i]] /\ #FF :
                  IF
                    kind = k.bump
                      speed := 1.6(REAL32)
                    ((kind = k.pair) AND (next = (here + step[i]))) AND ((next + step[i]) <> stones[goal][0])
                      speed := 1.2(REAL32)
                    TRUE
                      SKIP
            --}}}
            IF
              map[next] = k.gone
                speed := zero                -- wait until it is back
              TRUE
                SKIP
            room := 0.3(REAL32)                     -- a narrow path needs a better aim
            IF
              (map[next] /\ #FF) = k.path
                room := 0.2(REAL32)
              TRUE
                SKIP
            --{{{  away from the middle line it first goes back there
            IF
              (next = (here + 1)) OR (next = (here - 1))
                SEQ
                  IF
                    (ABS (y)) > room
                      x := zero
                    TRUE
                      SKIP
                  y := y * 6.0(REAL32)
              TRUE
                SEQ
                  IF
                    (ABS (x)) > room
                      y := zero
                    TRUE
                      SKIP
                  x := x * 6.0(REAL32)
            --}}}
            fx := (((x / d) * speed) - vx) * 7.0(REAL32)
            fy := (((y / d) * speed) - vy) * 7.0(REAL32)
            --{{{  hold against a slope
            IF
              (map[here] /\ #FF) <> k.slope
                SKIP
              TRUE
                CASE (map[here] >> 8) /\ 3
                  0
                    fx := fx + slope.pull
                  1
                    fx := fx - slope.pull
                  2
                    fy := fy + slope.pull
                  3
                    fy := fy - slope.pull
            --}}}
  :
  --}}}
  --{{{  PROC move
  PROC move (VAL REAL32 h)
    -- a small step of the ball, h seconds
    REAL32 fx, fy, d, rub :
    INT cx, cy, word :
    SEQ
      cx := INT TRUNC px
      cy := INT TRUNC py
      word := map[((cy + 1) * row) + (cx + 1)]
      --{{{  forces
      fx := zero
      fy := zero
      rub := push.rub
      IF
        demo
          SEQ
            guide (fx, fy)
            rub := 0.2(REAL32)
        TRUE
          SKIP
      d := (fx * fx) + (fy * fy)
      IF
        d > (demo.most * demo.most)
          SEQ
            d := SQRT (d)
            d := demo.most / d
            fx := fx * d
            fy := fy * d
        TRUE
          SKIP
      CASE word /\ #FF
        k.ice
          SEQ
            rub := rub * 0.1(REAL32)
            fx := fx * ice
            fy := fy * ice
        k.slope
          CASE (word >> 8) /\ 3
            0
              fx := fx - slope.pull
            1
              fx := fx + slope.pull
            2
              fy := fy - slope.pull
            3
              fy := fy + slope.pull
        ELSE
          SKIP
      --}}}
      rub := one - (rub * h)
      vx := (vx * rub) + (fx * h)
      vy := (vy * rub) + (fy * h)
      d := (vx * vx) + (vy * vy)
      IF
        d > (most.speed * most.speed)
          SEQ
            d := SQRT (d)
            d := most.speed / d
            vx := vx * d
            vy := vy * d
        TRUE
          SKIP
      px := px + (vx * h)
      py := py + (vy * h)
      --{{{  stones: first those that share a side with this cell, then the corners
      collide (cx - 1, cy)
      collide (cx + 1, cy)
      collide (cx, cy - 1)
      collide (cx, cy + 1)
      collide (cx - 1, cy - 1)
      collide (cx + 1, cy - 1)
      collide (cx - 1, cy + 1)
      collide (cx + 1, cy + 1)
      --}}}
      look.down ()
      break.floor ()
  :
  --}}}
  --{{{  PROC roll
  PROC roll (VAL REAL32 dx, dy)
    -- the band of the ball turns with it. dx, dy: so far it has gone
    REAL32 x, y, z, d, a, b :
    SEQ
      a := dx / radius
      b := dy / radius
      x := ax + (a * az)
      y := ay + (b * az)
      z := az - ((a * ax) + (b * ay))
      d := ((x * x) + (y * y)) + (z * z)
      d := SQRT (d)
      ax := x / d
      ay := y / d
      az := z / d
  :
  --}}}
  --{{{  PROC message
  PROC message (VAL []BYTE one.line, two.line)
    SEQ
      clear.panel (84)
      panel.text (18, one.line, c.gold)
      panel.text (50, two.line, c.white)
      show.panel (84)
  :
  --}}}
  --{{{  PROC live
  PROC live (VAL INT ticks)
    -- the world goes on for this time
    VAL REAL32 h IS 0.004(REAL32) :
    REAL32 t :
    SEQ
      t := (REAL32 ROUND ticks) * 0.000064(REAL32)
      CASE state
        s.load
          IF
            waiting = 0
              SEQ
                state := s.rise
                since := zero
                place.ball ()
                deep := 2.0(REAL32)
                clock ? step.at
            TRUE
              SKIP
        s.play
          REAL32 from.x, from.y :
          SEQ
            from.x := px
            from.y := py
            played := played + ticks
            late := late + t
            WHILE (late >= h) AND (state = s.play)
              SEQ
                late := late - h
                move (h)
            roll (px - from.x, py - from.y)
            IF
              (open.stones = stone.count) AND ((stone.count > 0) AND (state = s.play))
                SEQ
                  state := s.done
                  since := zero
                  told := FALSE
                  ding (4)
              TRUE
                SKIP
        s.fall
          VAL REAL32 gone IS (REAL32 ROUND (now MINUS state.since)) * 0.000064(REAL32) :
          REAL32 left :
          SEQ
            left := one - (gone * 1.4(REAL32))
            IF
              left < 0.15(REAL32)
                SEQ
                  ball.on := FALSE
                  IF
                    gone > 0.9(REAL32)
                      SEQ
                        state := s.play
                        place.ball ()
                    TRUE
                      SKIP
              TRUE
                SEQ
                  size := radius * left
                  light := left
                  IF
                    holed
                      SEQ
                        px := px + ((hole.x - px) * 0.3(REAL32))
                        py := py + ((hole.y - py) * 0.3(REAL32))
                    TRUE
                      SEQ
                        vx := vx * 0.94(REAL32)
                        vy := vy * 0.94(REAL32)
                        px := px + (vx * t)
                        py := py + (vy * t)
                  roll (vx * t, vy * t)
        s.done
          SEQ
            since := since + t
            IF
              since > 3.4(REAL32)
                start.level (1)
              since > (0.5(REAL32) + sink.time)
                SEQ
                  deep := 2.0(REAL32)
                  IF
                    told
                      SKIP
                    TRUE
                      SEQ
                        told := TRUE
                        IF
                          level = (levels - 1)
                            message ("THAT WAS THE LAST", "ALL LEVELS DONE")
                          TRUE
                            message ("WELL DONE", "THE NEXT ONE FOLLOWS")
              since > 0.5(REAL32)
                deep := ((since - 0.5(REAL32)) * 2.0(REAL32)) / sink.time
              TRUE
                SKIP
        s.sink
          SEQ
            since := since + t
            deep := (since * 2.0(REAL32)) / sink.time
            IF
              deep >= 2.0(REAL32)
                start.level (wish)
              TRUE
                SKIP
        s.rise
          SEQ
            since := since + t
            deep := 2.0(REAL32) - ((since * 2.0(REAL32)) / rise.time)
            IF
              deep <= zero
                SEQ
                  deep := zero
                  state := s.play
              TRUE
                SKIP
      --{{{  the stones turn
      IF
        (now MINUS step.at) > (second / 16)
          SEQ
            step.at := now
            turn.stones ()
            mend.floor ()
        TRUE
          SKIP
      --}}}
  :
  --}}}
  --{{{  PROC draw.menu
  PROC draw.menu ()
    SEQ
      clear.panel (menu.high)
      panel.text (10, "MURMEL", c.gold)
      SEQ i = 0 FOR SIZE menu.lines
        VAL y IS menu.top + (i * menu.step) :
        VAL box IS ((i = 4) AND tb.card) OR (i = 5) :
        VAL on IS ((i = 4) AND sound) OR ((i = 5) AND demo) :
        INT ink :
        SEQ
          ink := c.white
          IF
            i = chosen
              SEQ
                ink := c.black
                SEQ j = y - 4 FOR menu.step
                  SEQ k = 12 FOR panel.x - 24
                    panel[j][k] := BYTE c.gold
            TRUE
              SKIP
          IF
            box
              SEQ j = y - 2 FOR 18
                tb.menu.box (panel[j], 0, j, 24, y - 2, 18, on, ink, -1)
            TRUE
              SKIP
          SEQ j = 0 FOR letter.y
            IF
              (i = 4) AND (NOT tb.card)
                text.line (panel[y + j], 56, j, "NO SOUND CARD", ink)
              TRUE
                text.line (panel[y + j], 56, j, menu.lines[i], ink)
      show.panel (menu.high)
  :
  --}}}
  --{{{  PROC close.menu
  PROC close.menu ()
    SEQ
      menu := FALSE
      show.panel (0)
  :
  --}}}
  --{{{  PROC leave
  PROC leave (VAL BOOL read)
    SEQ
      again := read
      running := read AND (rows.left > 0)            -- too early
  :
  --}}}
  --{{{  PROC leave.level
  PROC leave.level (VAL INT step)
    -- like start.level, but first the ball sinks
    IF
      state = s.play
        SEQ
          state := s.sink
          since := zero
          wish := step
      state = s.sink
        wish := step
      TRUE
        start.level (step)
  :
  --}}}
  --{{{  PROC do.line
  PROC do.line (VAL INT line)
    -- of the menu
    CASE line
      0
        close.menu ()
      1
        SEQ
          close.menu ()
          leave.level (0)
      2
        SEQ
          close.menu ()
          leave.level (1)
      3
        SEQ
          close.menu ()
          leave.level (-1)
      4
        SEQ
          sound := tb.card AND (NOT sound)
          be.quiet ()
          draw.menu ()
      5
        SEQ
          demo := NOT demo
          goal := -1
          close.menu ()
      6
        leave (FALSE)
  :
  --}}}
  --{{{  PROC key.down
  PROC key.down (VAL INT key)
    -- scan code
    BOOL fifth :
    SEQ
      tb.escape.count (key, fifth)
      IF
        fifth
          leave (FALSE)
        key = #01
          IF
            menu
              close.menu ()
            TRUE
              SEQ
                menu := TRUE
                armed := FALSE               -- the pointer comes in the middle
                rest.x := wide / 2
                rest.y := high / 2
                chosen := 0
                draw.menu ()
        menu
          CASE key
            #48
              SEQ
                chosen := (chosen + ((SIZE menu.lines) - 1)) \ (SIZE menu.lines)
                draw.menu ()
            #50
              SEQ
                chosen := (chosen + 1) \ (SIZE menu.lines)
                draw.menu ()
            #1C
              do.line (chosen)
            ELSE
              SKIP
        TRUE
          CASE key
            #31, #51                 -- N, page down
              leave.level (1)
            #19, #49                 -- P, page up
              leave.level (-1)
            #13                      -- R
              leave.level (0)
            #26                      -- L
              leave (TRUE)
            #20                      -- D
              SEQ
                demo := NOT demo
                goal := -1
            #1F                      -- S
              SEQ
                sound := tb.card AND (NOT sound)
                be.quiet ()
            #14                      -- T
              show.speed := NOT show.speed
            ELSE
              SKIP
  :
  --}}}
  --{{{  PROC read.events
  PROC read.events ()
    -- the answers to the last frame
    INT key, x, y, buttons, dx, dy :
    SEQ
      events ? key; x; y; buttons; dx; dy
      outstanding := FALSE
      --{{{  mouse
      IF
        NOT mouse
          SKIP
        TRUE
          SEQ
            point.x := x
            point.y := y
            VAL a IS x - rest.x :
            VAL b IS y - rest.y :
            IF
              ((a * a) + (b * b)) > 16
                armed := TRUE
              TRUE
                SKIP
            IF
              (centre.old AND centre.now) AND ((dx <> 0) OR (dy <> 0))
                tb.mouse.judge (x, y, dx, dy)
              TRUE
                SKIP
            IF
              (steps.old AND (state = s.play)) AND ((NOT menu) AND (NOT demo))
                VAL place IS ((((INT TRUNC py) + 1) * row) + (INT TRUNC px)) + 1 :
                REAL32 much :
                SEQ
                  much := push
                  IF
                    (map[place] /\ #FF) = k.ice
                      much := push * ice
                    TRUE
                      SKIP
                  vx := vx + ((REAL32 ROUND dx) * much)
                  vy := vy + ((REAL32 ROUND dy) * much)
              TRUE
                SKIP
            IF
              menu
                VAL line IS tb.menu.line (x, y, panel.left, (panel.top + menu.top) - 4, panel.x, menu.step, SIZE menu.lines) :
                IF
                  line < 0
                    SKIP
                  (buttons <> 0) AND (last.buttons = 0)
                    SEQ
                      chosen := line
                      do.line (line)
                  (line <> chosen) AND armed
                    SEQ
                      chosen := line
                      draw.menu ()
                  TRUE
                    SKIP
              TRUE
                SKIP
            last.buttons := buttons
      --}}}
      IF
        (key < 0) OR (key = last.key)
          SKIP
        TRUE
          SEQ
            last.key := key
            IF
              key < #80
                key.down (key)
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC write.bar
  PROC write.bar ()
    -- the text below the field, only the letters that change are painted
    INT at :
    --{{{  PROC put
    PROC put (VAL []BYTE string)
      SEQ i = 0 FOR SIZE string
        IF
          at < bar.letters
            SEQ
              bar.now[at] := string[i]
              at := at + 1
          TRUE
            SKIP
    :
    --}}}
    --{{{  PROC number
    PROC number (VAL INT value)
      INT unit :
      SEQ
        unit := 1
        WHILE (value / unit) >= 10
          unit := unit * 10
        WHILE unit > 0
          SEQ
            put ([BYTE ((INT '0') + ((value / unit) \ 10))])
            unit := unit / 10
    :
    --}}}
    SEQ
      SEQ i = 0 FOR bar.letters
        bar.now[i] := ' '
      at := 0
      IF
        wrong <> l.fine
          --{{{  for people who make levels
          SEQ
            number (level + 1)
            CASE wrong
              l.start
                put (" ONE START IS NEEDED: @ AS A LETTER")
              l.none
                put (" THERE ARE NO STONES TO OPEN")
              l.odd
                put (" A STONE HAS NO PARTNER")
              l.reach
                SEQ
                  put (" NO WAY TO THE STONE IN COLUMN ")
                  number (wrong.x)
                  put (" LINE ")
                  number (wrong.y)
          --}}}
        TRUE
          SEQ
            number (level + 1)
            put (" ")
            IF
              centre.now AND (NOT tb.mouse.held)
                put ("MIDDLE CLICK HOLDS MOUSE")
              TRUE
                put ([name FROM 0 FOR name.size])
            at := 28
            IF
              show.speed
                SEQ
                  number (rate)
                  put (" PER SEC ")
                  number (workers)
                  put (" T8")
              state = s.load
                put ("...")
              demo
                put ("DEMO")
              TRUE
                SEQ
                  number (open.stones / 2)
                  put ("/")
                  number (stone.count / 2)
            IF
              show.speed
                SKIP
              TRUE
                SEQ
                  at := 35
                  put ("LOST ")
                  number (lost)
            VAL seconds IS played / second :
            SEQ
              at := 47
              number (seconds / 60)
              put (":")
              put ([BYTE ((INT '0') + ((seconds \ 60) / 10)), BYTE ((INT '0') + ((seconds \ 60) \ 10))])
      --{{{  as pixels
      SEQ i = 0 FOR bar.letters
        IF
          bar.now[i] = bar.old[i]
            SKIP
          TRUE
            VAL x IS 8 + (i * letter.x) :
            SEQ
              bar.old[i] := bar.now[i]
              SEQ j = 0 FOR letter.y
                VAL y IS (bar.y + 10) + j :
                SEQ
                  SEQ k = x FOR letter.x
                    picture[y][k] := BYTE c.panel
                  text.line (picture[y], x, j, [bar.now FROM i FOR 1], c.white)
              mark (x, bar.y + 10, letter.x, letter.y)
      --}}}
  :
  --}}}
  --{{{  PROC ask.ball
  PROC ask.ball ()
    -- all workers calculate some pixels of the ball. Until they are ready the root has other work.
    -- If the ball lies still they have a break: the picture from before is still good
    VAL [ball.words]REAL32 near IS [zero, 0.004(REAL32), 0.004(REAL32), zero, zero,
                                    0.01(REAL32), 0.01(REAL32), 0.01(REAL32), zero] :
    [ball.words]REAL32 o :
    SEQ
      o[0] := deep
      o[1] := px
      o[2] := py
      o[3] := size
      o[4] := light
      o[5] := ax
      o[6] := ay
      o[7] := az
      o[8] := one
      IF
        deep > one
          VAL REAL32 d IS deep - one :
          REAL32 part :
          SEQ
            part := one - (d * d)
            IF
              part > zero
                o[8] := SQRT (part)
              TRUE
                o[8] := zero
        TRUE
          SKIP
      new.ball := stir OR (NOT ball.on)
      SEQ i = 0 FOR ball.words
        new.ball := new.ball OR ((ABS (o[i] - painted[i])) > near[i])
      IF
        new.ball
          SEQ
            painted := o
            stir := FALSE
            [ball.words]INT words RETYPES o :
            SEQ
              words[0] := d.ball
              parts := workers
              tell (words)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC get.ball
  PROC get.ball ()
    SEQ
      WHILE parts > 0
        INT kind, number, length :
        PRI ALT
          balls ? number; length::in.bytes
            take.ball (number, length)
          asked & ready ? kind; number; length::in.bytes     -- or PROC collect would hang
            SEQ
              asked := FALSE
              take (kind, number, length)
      ball.left := ((INT TRUNC (px * 32.0(REAL32))) - (ball.x / 2))
      ball.top := ((INT TRUNC (py * 32.0(REAL32))) - (ball.x / 2))
      ball.on := TRUE
      shadow.on := (state <> s.fall) AND (deep < one)
      shade.dx := 0
      shade.dy := 0
      IF
        shadow.on AND (deep > zero)
          SEQ
            shade.dx := -(INT ROUND ((deep * radius) * (lean.x * 32.0(REAL32))))
            shade.dy := -(INT ROUND ((deep * radius) * (lean.y * 32.0(REAL32))))
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC send.some.news
  PROC send.some.news ()
    -- before the new ball is here: it may paint the old one once more, PROC send.changes follows
    IF
      state = s.load
        send.news (16000)
      menu
        send.news (8000)
      TRUE
        send.news (2500)
  :
  --}}}
  --{{{  PROC send.changes
  PROC send.changes ()
    -- ball and pointer: the old place and the new one
    INT edge :                       -- the shadow may look out at the other side while it sinks
    SEQ
      edge := 0
      IF
        (state = s.play) OR (state = s.fall)
          SKIP
        TRUE
          edge := shade.edge
      --{{{  ball
      VAL dx IS ball.left - old.left :
      VAL dy IS ball.top - old.top :
      IF
        (ball.on AND old.on) AND (NOT new.ball)
          SKIP                       -- it lies still
        (ball.on AND old.on) AND (((dx * dx) < 900) AND ((dy * dy) < 900))
          INT x0, y0, x1, y1 :
          SEQ
            x0 := ball.left
            x1 := old.left
            IF
              dx > 0
                SEQ
                  x0 := old.left
                  x1 := ball.left
              TRUE
                SKIP
            y0 := ball.top
            y1 := old.top
            IF
              dy > 0
                SEQ
                  y0 := old.top
                  y1 := ball.top
              TRUE
                SKIP
            send.area (x0 - edge, y0 - edge, x1 + reach, y1 + reach)
        TRUE
          SEQ
            IF
              old.on
                send.area (old.left - edge, old.top - edge, old.left + reach, old.top + reach)
              TRUE
                SKIP
            IF
              ball.on
                send.area (ball.left - edge, ball.top - edge, ball.left + reach, ball.top + reach)
              TRUE
                SKIP
      old.on := ball.on
      old.left := ball.left
      old.top := ball.top
      --}}}
      --{{{  pointer
      IF
        ((point.x = old.x) AND (point.y = old.y)) AND (point.kind = old.kind)
          SKIP
        TRUE
          SEQ
            IF
              old.kind <> 0
                send.area (old.x - 7, old.y - 7, old.x + point.size, old.y + point.size)
              TRUE
                SKIP
            IF
              point.kind <> 0
                send.area (point.x - 7, point.y - 7, point.x + point.size, point.y + point.size)
              TRUE
                SKIP
            old.x := point.x
            old.y := point.y
            old.kind := point.kind
      --}}}
  :
  --}}}

  SEQ
    --{{{  begin
    clock ? now
    last := now
    step.at := now
    count.at := now
    counted := 0
    rate := 0
    parts := 0
    asked := FALSE
    waiting := 0
    running := TRUE
    again := FALSE
    demo := FALSE
    menu := FALSE
    show.speed := FALSE
    outstanding := FALSE
    last.key := #9C                  -- forget the Enter key
    last.buttons := 0
    chosen := 0
    goal := -1
    flush.count := 0
    late := zero
    played := 0
    old.on := FALSE
    old.left := 0
    old.top := 0
    old.kind := 0
    old.x := 0
    old.y := 0
    state.since := now
    under := 0
    gone.count := 0
    deep := zero
    since := zero
    wish := 0
    told := FALSE
    hole.x := zero
    hole.y := zero
    holed := FALSE
    tb.escape.start ()
    chance.seed := chance.seed PLUS now
    SEQ j = bar.y FOR high - bar.y
      SEQ i = 0 FOR wide
        IF
          j < (bar.y + 2)
            picture[j][i] := BYTE c.edge
          TRUE
            picture[j][i] := BYTE c.panel
    SEQ i = 0 FOR bar.letters
      bar.old[i] := ' '
    mark (0, 0, wide, high)
    stir := TRUE
    ball.on := FALSE
    steps.now := FALSE
    steps.old := FALSE
    centre.now := FALSE
    centre.old := FALSE
    start.level (0)
    --}}}
    WHILE running
      SEQ
        --{{{  time
        clock ? now
        BOOL more :
        INT most :
        SEQ
          more := TRUE
          most := 160                        -- tiles, then the PC has to get something
          WHILE more                         -- not more than 70 pictures per second
            SEQ
              listen (last PLUS 220, more)
              most := most - 1
              more := more AND (most > 0)
        --}}}
        IF
          outstanding
            read.events ()
          TRUE
            SKIP
        clock ? now
        INT ticks :
        SEQ
          ticks := now MINUS last
          last := now
          IF
            ticks > (second / 15)            -- too slow, then the ball gets slower, too
              ticks := second / 15
            TRUE
              SKIP
          IF
            menu
              SKIP
            TRUE
              live (ticks)
        sound.tick ()
        --{{{  pictures per second
        counted := counted + 1
        IF
          (now MINUS count.at) >= second
            SEQ
              rate := ((counted * second) + (second / 2)) / (now MINUS count.at)
              counted := 0
              count.at := now
          TRUE
            SKIP
        --}}}
        BOOL here :                          -- there is a ball
        SEQ
          here := NOT (((rows.left > 0) OR (state = s.load)) OR (((state = s.fall) AND (light <= 0.2(REAL32))) OR (deep > 1.98(REAL32))))
          new.ball := FALSE
          IF
            here
              ask.ball ()
            TRUE
              SKIP
          --{{{  pointer
          IF
            NOT mouse
              point.kind := 0
            menu
              point.kind := 1
            TRUE
              point.kind := 0
          --}}}
          write.bar ()
          start.frame ()
          send.some.news ()
          IF
            NOT here
              ball.on := FALSE
            new.ball
              get.ball ()
            TRUE
              SKIP
          send.changes ()
        --{{{  the rest, and off it goes
        flush.count := (flush.count + 1) /\ 31
        steps.old := steps.now
        steps.now := mouse
        centre.old := centre.now
        centre.now := steps.now AND ((NOT menu) AND (NOT demo))
        IF
          centre.now
            add.questions (TRUE, mouse, steps.now, TRUE, wide / 2, high / 2, flush.count = 0)
          TRUE
            add.questions (TRUE, mouse, steps.now, FALSE, 0, 0, flush.count = 0)
        add.sound ()
        frames ! packets; key.at; mouse.at; steps.at; frame.size::frame
        outstanding := TRUE
        --}}}
    --{{{  end
    INT key, x, y, buttons, dx, dy :
    IF
      outstanding
        events ? key; x; y; buttons; dx; dy
      TRUE
        SKIP
    frames ! 0; 0; 0; 0; 0::frame
    --}}}
:
--}}}
