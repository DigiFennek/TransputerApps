-- MAZE.INC - invents a temple, needs PROTOCOL.INC
--
-- Left and right are the same. The way through the left half is a random tree, so every
-- place can be reached. Then walls are opened until there are no dead ends any more.

--{{{  PROC invent
PROC invent (INT seed, [walls]BYTE plan)
  VAL half  IS cells.x / 2 :
  VAL dx    IS [1, 0, -1, 0] :       -- right, down, left, up
  VAL dy    IS [0, 1, 0, -1] :
  VAL shut  IS BYTE w.wall :
  VAL open  IS BYTE w.none :

  --{{{  PROC random
  PROC random (VAL INT n, INT result)
    -- 0 .. n - 1
    SEQ
      seed := ((seed * 25173) + 13849) /\ #FFFF
      result := (seed >> 4) \ n
  :
  --}}}
  --{{{  BOOL FUNCTION usable
  BOOL FUNCTION usable (VAL INT i, j)
    -- in the left half, but not the nest
    VAL BOOL in.half IS ((i >= 0) AND (i < half)) AND ((j >= 0) AND (j < cells.y)) :
    VALOF
      SKIP
      RESULT in.half AND (NOT ((i = nest.x) AND (j = nest.y)))
  :
  --}}}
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
  --{{{  PROC break
  PROC break (VAL INT i, j, d)
    -- opens a wall and the same one on the other side
    VAL other IS cells.x - (1 + i) :
    SEQ
      plan[number (i, j, d)] := open
      IF
        (d /\ 1) = 0
          plan[number (other, j, 2 - d)] := open
        TRUE
          plan[number (other, j, d)] := open
  :
  --}}}

  INT n, i, j, d, dice :
  [4]INT choice :
  [half * cells.y]INT stack :
  [half * cells.y]BOOL seen :
  SEQ
    SEQ k = 0 FOR walls
      plan[k] := shut
    SEQ k = 0 FOR half * cells.y
      seen[k] := FALSE
    --{{{  tree
    stack[0] := 0
    seen[0] := TRUE
    n := 1
    WHILE n > 0
      INT found :
      SEQ
        i := stack[n - 1] \ half
        j := stack[n - 1] / half
        found := 0
        SEQ k = 0 FOR 4
          IF
            usable (i + dx[k], j + dy[k])
              IF
                seen[((j + dy[k]) * half) + (i + dx[k])]
                  SKIP
                TRUE
                  SEQ
                    choice[found] := k
                    found := found + 1
            TRUE
              SKIP
        IF
          found = 0
            n := n - 1
          TRUE
            SEQ
              random (found, dice)
              d := choice[dice]
              break (i, j, d)
              i := i + dx[d]
              j := j + dy[d]
              stack[n] := (j * half) + i
              seen[(j * half) + i] := TRUE
              n := n + 1
    --}}}
    --{{{  doors in the middle
    plan[(half * cells.y) + 0] := open
    plan[(half * cells.y) + 2] := open
    plan[(half * cells.y) + 4] := open
    random (2, dice)
    plan[(half * cells.y) + (6 + dice)] := open
    --}}}
    --{{{  no dead ends
    SEQ jj = 0 FOR cells.y
      SEQ ii = 0 FOR half
        IF
          usable (ii, jj)
            BOOL dead :
            SEQ
              dead := TRUE
              WHILE dead
                INT shut.walls, found :
                SEQ
                  shut.walls := 0
                  found := 0
                  SEQ k = 0 FOR 4
                    IF
                      plan[number (ii, jj, k)] = shut
                        SEQ
                          shut.walls := shut.walls + 1
                          IF
                            usable (ii + dx[k], jj + dy[k])
                              SEQ
                                choice[found] := k
                                found := found + 1
                            TRUE
                              SKIP
                      TRUE
                        SKIP
                  dead := (shut.walls > 2) AND (found > 0)
                  IF
                    dead
                      SEQ
                        random (found, dice)
                        break (ii, jj, choice[dice])
                    TRUE
                      SKIP
          TRUE
            SKIP
    --}}}
    --{{{  tunnel from the left to the right side
    random (3, dice)
    plan[4 + dice] := open
    plan[(cells.x * cells.y) + (4 + dice)] := open
    --}}}
    --{{{  nest
    plan[(half * cells.y) + nest.y] := open
    plan[size.v + ((nest.x * (cells.y + 1)) + nest.y)] := BYTE w.gate
    plan[size.v + (((nest.x + 1) * (cells.y + 1)) + nest.y)] := BYTE w.gate
    --}}}
:
--}}}
