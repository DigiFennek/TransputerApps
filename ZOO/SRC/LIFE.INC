-- LIFE.INC - the life in one pen, calculated by its own transputer. Needs PEN.INC
--
-- An animal is a record. As long as it is here this transputer thinks for it. When it goes
-- through a gate the record travels to the next one, and that one goes on.

--{{{  state
[most.animals][a.size]INT animals :
INT number :                         -- of animals
[4]INT wires :                       -- is there a neighbour on this side?
INT style, painted.style :           -- of the pen
VAL most.food IS 4 :
[most.food][3]INT food :             -- x, y, how high above the ground. x < 0: none
VAL most.dirt IS 6 :
[most.dirt][2]INT dirt :             -- x < 0: none
INT dirts :
INT ball.x, ball.y, ball.h, ball.v, ball.left :      -- 1/256 pixels, ball.left: milliseconds
INT shower :                         -- milliseconds
INT events, night, pace :
INT life.clock :                     -- milliseconds
--}}}
VAL middle IS (pen.x / 2) * 256 :

--{{{  INT FUNCTION distance
INT FUNCTION distance (VAL INT x0, y0, x1, y1)
  INT a, b :
  VALOF
    SEQ
      a := x1 - x0
      b := y1 - y0
      IF
        a < 0
          a := -a
        TRUE
          SKIP
      IF
        b < 0
          b := -b
        TRUE
          SKIP
      IF
        a > b
          a := a + (b / 2)
        TRUE
          a := b + (a / 2)
    RESULT a
:
--}}}
--{{{  PROC clear.pen
PROC clear.pen ()
  SEQ
    number := 0
    style := style.crate
    SEQ i = 0 FOR most.food
      food[i] := [-1, 0, 0]
    SEQ i = 0 FOR most.dirt
      dirt[i] := [-1, 0]
    dirts := 0
    ball.left := 0
    ball.x := 0
    ball.y := 0
    ball.h := 0
    ball.v := 0
    shower := 0
    events := 0
    night := 0
    pace := 100
:
--}}}
--{{{  PROC move.in
PROC move.in (VAL INT who, kind, mhz, memory)
  -- the crate opens
  INT n :
  SEQ
    style := kind
    [a.size]INT a :
    SEQ
      SEQ i = 0 FOR a.size
        a[i] := 0
      a[a.who] := who
      a[a.kind] := kind
      a[a.mhz] := mhz
      a[a.memory] := memory
      a[a.x] := middle
      a[a.y] := 74 * 256
      a[a.dir] := 1
      a[a.mode] := m.jump
      a[a.left] := 1200
      a[a.glad] := 1500
      a[a.side] := -1
      dice (n, 30000)
      a[a.hunger] := 20000 + n
      dice (n, 30000)
      a[a.heat] := 10000 + n
      dice (n, 30000)
      a[a.bored] := n
      a[a.mood] := 80
      animals[0] := a
      number := 1
:
--}}}
--{{{  PROC add.dirt
PROC add.dirt (VAL INT x, y)
  IF
    dirts >= most.dirt
      SKIP
    TRUE
      INT free :
      SEQ
        free := 0
        SEQ i = 0 FOR most.dirt
          IF
            dirt[i][0] < 0
              free := i
            TRUE
              SKIP
        dirt[free][0] := x
        dirt[free][1] := y
        dirts := dirts + 1
        events := events \/ e.drop
:
--}}}
--{{{  PROC use.tool
PROC use.tool (VAL INT tool, x0, y0)
  INT x, y :
  SEQ
    x := x0
    y := y0
    clamp (x, 8, pen.x - 9)
    clamp (y, far.y, near.y - 1)
    CASE tool
      t.food
        INT free :
        SEQ
          free := 0
          SEQ i = 0 FOR most.food
            IF
              food[i][0] < 0
                free := i
              TRUE
                SKIP
          food[free][0] := x
          food[free][1] := y
          food[free][2] := 40
      t.cool
        SEQ
          shower := 1600
          SEQ i = 0 FOR number
            animals[i][a.heat] := (animals[i][a.heat] * 2) / 10
      t.play
        SEQ
          ball.x := x * 256
          ball.y := y * 256
          ball.h := 40 * 256
          ball.v := 0
          ball.left := 9000
      t.broom
        SEQ
          SEQ i = 0 FOR most.dirt
            dirt[i][0] := -1
          dirts := 0
      t.reset
        SEQ i = 0 FOR number
          IF
            animals[i][a.error] <> 0
              SEQ
                animals[i][a.error] := 0
                animals[i][a.bad] := 0
                animals[i][a.hunger] := 30000
                animals[i][a.heat] := 20000
                animals[i][a.bored] := 40000
                animals[i][a.mode] := m.jump
                animals[i][a.left] := 1000
                animals[i][a.phase] := 0
            TRUE
              SKIP
      ELSE
        SKIP
:
--}}}
--{{{  PROC think
PROC think ([a.size]INT a, VAL INT me)
  -- it has nothing to do: what now?
  --{{{  PROC go.to
  PROC go.to (VAL INT x, y, aim)
    SEQ
      a[a.to.x] := x
      a[a.to.y] := y
      a[a.aim] := aim
      a[a.mode] := m.walk
      a[a.left] := 9000
  :
  --}}}
  INT n, k, best, at :
  SEQ
    at := -1
    best := 1000000
    SEQ i = 0 FOR most.food
      IF
        (food[i][0] >= 0) AND (food[i][2] = 0)
          SEQ
            n := distance (a[a.x], a[a.y], food[i][0] * 256, food[i][1] * 256)
            IF
              n < best
                SEQ
                  best := n
                  at := i
              TRUE
                SKIP
        TRUE
          SKIP
    IF
      (at >= 0) AND (a[a.hunger] > 15000)
        --{{{  food. It stands beside it, with the head above
        INT x :
        SEQ
          a[a.item] := at
          IF
            (food[at][0] * 256) > a[a.x]
              x := food[at][0] - 20
            TRUE
              x := food[at][0] + 20
          IF
            x < 14
              x := food[at][0] + 20
            x > (pen.x - 14)
              x := food[at][0] - 20
            TRUE
              SKIP
          go.to (x * 256, (food[at][1] + 1) * 256, aim.food)
        --}}}
      a[a.side] >= 0
        --{{{  out, through the gate
        CASE a[a.side]
          s.left
            go.to (-(20 * 256), 70 * 256, aim.leave)
          s.right
            go.to ((pen.x + 20) * 256, 70 * 256, aim.leave)
          s.up
            go.to (middle, 40 * 256, aim.leave)
          ELSE
            go.to (middle, (pen.y + 40) * 256, aim.leave)
        --}}}
      night <> 0
        SEQ
          a[a.mode] := m.sleep
          a[a.left] := 1000
      (ball.left > 0) AND (a[a.bored] > 5000)
        go.to (ball.x - (a[a.dir] * (12 * 256)), ball.y, aim.ball)
      (a[a.bored] > 85000) AND (((wires[0] + wires[1]) + (wires[2] + wires[3])) > 0)
        --{{{  nobody cares for it, so it looks for company
        SEQ
          dice (k, 4)
          IF
            wires[k] > 0
              a[a.side] := k
            TRUE
              SEQ
                a[a.mode] := m.idle
                a[a.left] := 200
        --}}}
      TRUE
        --{{{  a little walk, or just stand there
        SEQ
          dice (n, 10)
          IF
            n < 6
              SEQ
                dice (n, pen.x - 48)
                dice (k, near.y - far.y)
                go.to ((n + 24) * 256, (k + far.y) * 256, aim.none)
            TRUE
              SEQ
                a[a.mode] := m.idle
                dice (n, 2500)
                a[a.left] := n + 800
        --}}}
:
--}}}
--{{{  PROC act
PROC act ([a.size]INT a, VAL INT dt, me, BOOL gone)
  -- goes on with what it is doing. gone: it has left the pen
  SEQ
    gone := FALSE
    a[a.phase] := (a[a.phase] + dt) /\ #FFFFFF
    a[a.left] := a[a.left] - dt
    CASE a[a.mode]
      m.walk
        --{{{  walk
        INT dx, dy, far, step :
        SEQ
          dx := a[a.to.x] - a[a.x]
          dy := a[a.to.y] - a[a.y]
          far := distance (0, 0, dx, dy)
          step := (dt * a[a.mhz]) / 5        -- 20 MHz: 16 pixels per second
          IF
            (a[a.aim] <> aim.none)
              step := step * 2
            TRUE
              SKIP
          IF
            dx > 256
              a[a.dir] := 1
            dx < (-256)
              a[a.dir] := -1
            TRUE
              SKIP
          IF
            (far <= step) OR (a[a.left] <= 0)
              --{{{  it is there
              SEQ
                a[a.x] := a[a.to.x]
                a[a.y] := a[a.to.y]
                CASE a[a.aim]
                  aim.food
                    VAL i IS a[a.item] :
                    IF
                      food[i][0] >= 0
                        SEQ
                          IF
                            (food[i][0] * 256) > a[a.x]
                              a[a.dir] := 1
                            TRUE
                              a[a.dir] := -1
                          a[a.mode] := m.eat
                          a[a.left] := 1600
                      TRUE
                        SEQ
                          a[a.mode] := m.idle
                          a[a.left] := 300
                  aim.ball
                    INT n :
                    SEQ
                      a[a.mode] := m.jump
                      a[a.left] := 900
                      a[a.phase] := 0
                      a[a.bored] := a[a.bored] - 25000
                      a[a.glad] := 900
                      events := events \/ e.kick
                      dice (n, pen.x - 30)
                      ball.x := (n + 15) * 256
                      dice (n, near.y - far.y)
                      ball.y := (n + far.y) * 256
                      ball.v := -(60 * 256)
                      ball.h := 256
                  aim.leave
                    gone := TRUE
                  ELSE
                    INT n :
                    SEQ
                      a[a.mode] := m.idle
                      dice (n, 2000)
                      a[a.left] := n + 700
              --}}}
            TRUE
              SEQ
                a[a.x] := a[a.x] + ((dx * step) / far)
                a[a.y] := a[a.y] + ((dy * step) / far)
        --}}}
      m.eat
        IF
          a[a.left] > 0
            SKIP
          TRUE
            VAL i IS a[a.item] :
            SEQ
              IF
                food[i][0] >= 0
                  SEQ
                    food[i][0] := -1
                    a[a.hunger] := a[a.hunger] - 60000
                    a[a.gut] := a[a.gut] + 1
                    a[a.glad] := 1200
                    events := events \/ e.eat
                TRUE
                  SKIP
              a[a.mode] := m.idle
              a[a.left] := 900
      m.sleep
        IF
          (night = 0) OR (a[a.side] >= 0)
            SEQ
              a[a.mode] := m.idle
              a[a.left] := 0
          TRUE
            SKIP
      ELSE
        IF
          a[a.left] <= 0
            think (a, me)
          TRUE
            SKIP
    --{{{  what goes in has to come out
    IF
      (a[a.gut] >= 2) AND (a[a.mode] = m.idle)
        SEQ
          a[a.gut] := 0
          add.dirt ((a[a.x] / 256) - (a[a.dir] * 14), (a[a.y] / 256))
      TRUE
        SKIP
    --}}}
:
--}}}
--{{{  PROC feel
PROC feel ([a.size]INT a, VAL INT dt, me)
  -- hunger, heat and boredom grow. pace: percent, slower if the zoo is big
  VAL inside IS ((a[a.x] > (12 * 256)) AND (a[a.x] < ((pen.x - 12) * 256))) AND ((a[a.y] < (pen.y * 256)) AND (a[a.y] > (50 * 256))) :
  INT t, sum, worst :
  SEQ
    t := (dt * pace) / 100
    IF
      night <> 0
        t := t / 8
      TRUE
        SKIP
    --{{{  a small memory is soon empty, a fast clock gets hot
    IF
      a[a.memory] <= 128
        a[a.hunger] := a[a.hunger] + ((t * 14) / 10)
      a[a.memory] <= 1024
        a[a.hunger] := a[a.hunger] + ((t * 12) / 10)
      TRUE
        a[a.hunger] := a[a.hunger] + t
    a[a.heat] := a[a.heat] + ((t * a[a.mhz]) / 17)
    IF
      number > 1
        a[a.bored] := a[a.bored] - (dt * 3)          -- company
      TRUE
        a[a.bored] := a[a.bored] + ((t * 13) / 10)
    clamp (a[a.hunger], 0, full)
    clamp (a[a.heat], 0, full)
    clamp (a[a.bored], 0, full)
    --}}}
    --{{{  misery
    IF
      (a[a.hunger] = full) OR (a[a.heat] = full)
        a[a.bad] := a[a.bad] + t
      TRUE
        a[a.bad] := 0
    IF
      (a[a.bad] > 18000) AND inside
        SEQ
          a[a.error] := 1
          a[a.mode] := m.idle
          a[a.side] := -1
          events := events \/ e.halt
      TRUE
        SKIP
    --}}}
    --{{{  mood
    worst := a[a.hunger]
    IF
      a[a.heat] > worst
        worst := a[a.heat]
      TRUE
        SKIP
    IF
      a[a.bored] > worst
        worst := a[a.bored]
      TRUE
        SKIP
    sum := (a[a.hunger] + a[a.heat]) + a[a.bored]
    sum := 110 - (((sum / 6) + (worst / 2)) / 1000)
    sum := sum - (dirts * 7)
    clamp (sum, 0, 100)
    a[a.mood] := sum
    --}}}
    IF
      a[a.glad] > 0
        a[a.glad] := a[a.glad] - dt
      TRUE
        SKIP
:
--}}}
--{{{  PROC live
PROC live (VAL INT dt, me, CHAN OF UP out)
  -- a step of all that is in the pen
  BOOL gone :
  INT i :
  SEQ
    life.clock := life.clock + dt
    --{{{  things
    SEQ k = 0 FOR most.food
      IF
        food[k][2] > 0
          SEQ
            food[k][2] := food[k][2] - ((dt / 9) + 1)
            IF
              food[k][2] < 0
                food[k][2] := 0
              TRUE
                SKIP
        TRUE
          SKIP
    IF
      ball.left > 0
        SEQ
          ball.left := ball.left - dt
          ball.v := ball.v + ((dt * 256) / 6)
          ball.h := ball.h - ((ball.v * dt) / 1000)
          IF
            ball.h <= 0
              SEQ
                ball.h := 0
                ball.v := -((ball.v * 6) / 10)
            TRUE
              SKIP
      TRUE
        SKIP
    IF
      shower > 0
        shower := shower - dt
      TRUE
        SKIP
    --}}}
    i := 0
    WHILE i < number
      IF
        animals[i][a.error] <> 0
          SEQ
            animals[i][a.mood] := 0
            animals[i][a.phase] := animals[i][a.phase] + dt
            i := i + 1
        TRUE
          SEQ
            feel (animals[i], dt, me)
            act (animals[i], dt, me, gone)
            IF
              gone
                SEQ
                  VAL [a.size * 4]BYTE bytes RETYPES animals[i] :
                  out ! u.leave; me; (a.size * 4)::bytes
                  SEQ k = i FOR (number - 1) - i
                    animals[k] := animals[k + 1]
                  number := number - 1
              TRUE
                i := i + 1
:
--}}}
--{{{  PROC arrive
PROC arrive (VAL INT side, VAL []INT record)
  -- somebody comes through the gate. There is always room, the root looks after that
  IF
    number < most.animals
      [a.size]INT a :
      SEQ
        a := [record FROM 0 FOR a.size]
        CASE side
          s.left
            a[a.x] := -(20 * 256)
          s.right
            a[a.x] := (pen.x + 20) * 256
          ELSE
            a[a.x] := middle
        IF
          side = s.up
            a[a.y] := 40 * 256
          side = s.down
            a[a.y] := (pen.y + 40) * 256
          TRUE
            a[a.y] := 70 * 256
        a[a.side] := -1
        a[a.mode] := m.walk
        a[a.aim] := aim.none
        a[a.left] := 5000
        a[a.to.x] := (30 + (number * 14)) * 256
        a[a.to.y] := (64 + (number * 7)) * 256
        a[a.glad] := 2000
        animals[number] := a
        number := number + 1
    TRUE
      SKIP
:
--}}}
