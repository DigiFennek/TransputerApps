-- BRAIN.INC - a bug thinks, needs PROTOCOL.INC
--
-- Directions: 0 right, 1 down, 2 left, 3 up

--{{{  PROC think
PROC think (VAL [walls]BYTE plan, VAL [q.size]INT ask, INT way)
  -- The way to the goal spreads from cell to cell like water, starting at the goal.
  -- Then the bug takes the neighbour cell that got wet first, or last if it runs away.
  -- It never turns round.
  VAL n.cells IS cells.x * cells.y :
  VAL far IS 1000 :
  VAL dx IS [1, 0, -1, 0] :
  VAL dy IS [0, 1, 0, -1] :
  --{{{  INT FUNCTION number
  INT FUNCTION number (VAL INT i, j, d)
    -- the wall of cell (i, j) in direction d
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
      RESULT n
  :
  --}}}
  --{{{  INT FUNCTION beside
  INT FUNCTION beside (VAL INT i, j, d)
    -- the cell in direction d, through the tunnel to the other side
    VALOF
      SKIP
      RESULT ((j + dy[d]) * cells.x) + (((i + dx[d]) + cells.x) \ cells.x)
  :
  --}}}
  [n.cells]INT distance, queue :
  --{{{  PROC flood
  PROC flood (VAL INT start)
    -- distance of all cells from this one
    INT first, last :
    SEQ
      SEQ i = 0 FOR n.cells
        distance[i] := far
      queue[0] := start
      distance[start] := 0
      first := 0
      last := 1
      WHILE first < last
        INT c, i, j :
        SEQ
          c := queue[first]
          i := c \ cells.x
          j := c / cells.x
          SEQ d = 0 FOR 4
            IF
              plan[number (i, j, d)] = (BYTE w.none)
                INT next :
                SEQ
                  next := beside (i, j, d)
                  IF
                    distance[next] = far
                      SEQ
                        distance[next] := distance[c] + 1
                        queue[last] := next
                        last := last + 1
                    TRUE
                      SKIP
              TRUE
                SKIP
          first := first + 1
  :
  --}}}
  VAL back IS (ask[q.dir] + 2) /\ 3 :
  INT player, near, best, found, value :
  BOOL away, anywhere :
  SEQ
    player := (ask[q.goal.y] * cells.x) + ask[q.goal.x]
    flood (player)
    near := distance[(ask[q.y] * cells.x) + ask[q.x]]
    --{{{  what does this bug want?
    away := ask[q.scared] = 1
    anywhere := FALSE
    IF
      away
        SKIP
      TRUE
        CASE ask[q.kind]
          k.fox
            IF
              near > 3
                --{{{  the goal is up to four cells in front of the player
                INT goal, steps :
                SEQ
                  goal := player
                  steps := 0
                  WHILE steps < 4
                    IF
                      plan[number (goal \ cells.x, goal / cells.x, ask[q.goal.d])] = (BYTE w.none)
                        SEQ
                          goal := beside (goal \ cells.x, goal / cells.x, ask[q.goal.d])
                          steps := steps + 1
                      TRUE
                        steps := 4
                  flood (goal)
                --}}}
              TRUE
                SKIP
          k.coward
            away := near < 4
          k.stray
            anywhere := (ask[q.dice] /\ 1) = 1
          ELSE
            SKIP
    --}}}
    --{{{  choose
    way := back                            -- only if there is nothing else
    best := -(2 * far)
    found := 0
    SEQ d = 0 FOR 4
      IF
        (d <> back) AND (plan[number (ask[q.x], ask[q.y], d)] = (BYTE w.none))
          SEQ
            found := found + 1
            IF
              anywhere
                --{{{  each way with the same chance
                IF
                  ((ask[q.dice] >> 1) \ found) = 0
                    value := best + 1
                  TRUE
                    value := best
                --}}}
              away
                value := distance[beside (ask[q.x], ask[q.y], d)]
              TRUE
                value := -distance[beside (ask[q.x], ask[q.y], d)]
            IF
              value > best
                SEQ
                  best := value
                  way := d
              TRUE
                SKIP
        TRUE
          SKIP
    --}}}
:
--}}}
