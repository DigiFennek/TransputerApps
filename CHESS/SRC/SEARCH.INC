-- SEARCH.INC - looks for the best move, alpha-beta
-- needs RULES.INC and EVALUATE.INC
--
-- occam has no recursion. So each level of the tree has a record in the arrays below, and
-- a loop does one of three things: enter a position, try the next move, leave a position.

VAL ply.max    IS 40 :
VAL hash.size  IS 4096 :
VAL hash.mask  IS hash.size - 1 :

--{{{  variables
[hash.size]INT hash.key, hash.data :
[2048]INT history :                  -- [piece][to]: success of quiet moves
[ply.max][2]INT killer :

-- one record for each level
[ply.max]INT low, high, depth, best, best.move, first, current, tried, old.low :
[ply.max]INT kind :                  -- of the search that has entered this level
[ply.max]BOOL checked :
[ply.max][pv.max + 1]INT pv :        -- best line from here
[ply.max]INT pv.length :

INT nodes :
BOOL stopped :
--}}}

--{{{  PROC init.search
PROC init.search ()
  SEQ
    SEQ i = 0 FOR hash.size
      SEQ
        hash.key[i] := 0
        hash.data[i] := 0
    SEQ i = 0 FOR SIZE history
      history[i] := 0
    SEQ i = 0 FOR ply.max
      SEQ
        killer[i][0] := 0
        killer[i][1] := 0
:
--}}}
--{{{  PROC pass
PROC pass ()
  -- no move at all, undone by recall
  SEQ
    remember (0)
    key := key >< side.key
    IF
      ep <> 0
        SEQ
          key := key >< table[16 + (ep /\ 7)]
          ep := 0
      TRUE
        SKIP
    fifty := 0
    side := 1 - side
:
--}}}
--{{{  PROC search
PROC search (VAL INT the.depth, the.alpha, the.beta, parts, part, number, INT score, CHAN OF PACKET stop)
  -- parts > 1: other workers have the other moves of this position
  VAL k.root    IS 0 :               -- kinds of search
  VAL k.pass    IS 1 :               -- the other side may move twice: still good enough?
  VAL k.reduced IS 2 :               -- unlikely move, less deep
  VAL k.test    IS 3 :               -- only: better or not?
  VAL k.full    IS 4 :

  VAL enter IS 0 :                   -- what to do next
  VAL next  IS 1 :
  VAL leave IS 2 :

  -- hash entry: move 14 bits, promotion 2, kind of bound 2, depth 5 (from bit 18), score 9 + ...
  VAL h.exact IS 1 :
  VAL h.lower IS 2 :                 -- the true value is higher
  VAL h.upper IS 3 :

  INT ply, action, hash.move :
  BOOL running :

  --{{{  PROC down
  PROC down (VAL INT d, a, b, k)
    -- to the position after the move that was just made
    SEQ
      ply := ply + 1
      depth[ply] := d
      low[ply] := a
      high[ply] := b
      kind[ply] := k
      action := enter
  :
  --}}}
  --{{{  PROC store
  PROC store ()
    VAL i IS key /\ hash.mask :
    INT s, bound, d :
    SEQ
      s := best[ply]
      d := depth[ply]
      IF
        best[ply] >= high[ply]
          bound := h.lower
        best[ply] > old.low[ply]
          bound := h.exact
        TRUE
          bound := h.upper
      --{{{  the entry only has room for -2047 .. 2047
      IF
        s > 2047
          SEQ
            s := 2047
            IF
              bound = h.upper
                d := 0
              TRUE
                bound := h.lower
        s < (-2047)
          SEQ
            s := -2047
            IF
              bound = h.lower
                d := 0
              TRUE
                bound := h.upper
        TRUE
          SKIP
      --}}}
      IF
        d > 15
          d := 15
        TRUE
          SKIP
      VAL m IS best.move[ply] :
      VAL short IS ((m /\ 7) \/ ((m >> 1) /\ #38)) \/ (((m /\ #380) >> 1) \/ ((m >> 2) /\ #E00)) :
      hash.data[i] := (short \/ (bound << 12)) \/ ((d << 14) \/ ((s + 2048) << 18))
      hash.key[i] := key
  :
  --}}}
  --{{{  PROC look.up
  PROC look.up (BOOL done)
    VAL i IS key /\ hash.mask :
    SEQ
      done := FALSE
      hash.move := 0
      IF
        (hash.key[i] = key) AND (hash.data[i] <> 0)
          VAL data IS hash.data[i] :
          VAL bound IS (data >> 12) /\ 3 :
          VAL s IS ((data >> 18) /\ #FFF) - 2048 :
          SEQ
            hash.move := ((data /\ 7) \/ ((data /\ #38) << 1)) \/ (((data /\ #1C0) << 1) \/ ((data /\ #E00) << 2))
            IF
              (((data >> 14) /\ 15) < depth[ply]) OR ((ply = 0) OR (kind[ply] = k.full))
                SKIP
              (bound <> h.upper) AND (s >= high[ply])
                SEQ
                  best[ply] := s
                  done := TRUE
              (bound <> h.lower) AND (s <= low[ply])
                SEQ
                  best[ply] := s
                  done := TRUE
              TRUE
                SKIP
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC order
  PROC order ()
    -- give the quiet moves and the move from the hash table their marks
    SEQ i = first[ply] FOR moves.end - first[ply]
      VAL m IS moves[i] :
      IF
        (m /\ #3FFF) = hash.move
          marks[i] := 1000000 + marks[i]
        marks[i] >= 1000
          SKIP
        (m = killer[ply][0])
          marks[i] := 90001
        (m = killer[ply][1])
          marks[i] := 90000
        TRUE
          marks[i] := marks[i] + history[(board[m /\ #7F] << 7) + ((m >> 7) /\ #7F)]
  :
  --}}}
  --{{{  PROC good.quiet
  PROC good.quiet (VAL INT m)
    -- this quiet move was too good for the enemy: try it earlier next time
    VAL h IS (board[m /\ #7F] << 7) + ((m >> 7) /\ #7F) :
    SEQ
      IF
        m <> killer[ply][0]
          SEQ
            killer[ply][1] := killer[ply][0]
            killer[ply][0] := m
        TRUE
          SKIP
      history[h] := history[h] + (depth[ply] * depth[ply])
      IF
        history[h] > 20000
          SEQ i = 0 FOR SIZE history
            history[i] := history[i] >> 1
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC enter.position
  PROC enter.position ()
    BOOL done :
    INT s, d, b :
    SEQ
      nodes := nodes + 1
      pv.length[ply] := 0
      best[ply] := -infinite
      best.move[ply] := 0
      tried[ply] := 0
      first[ply] := moves.end
      current[ply] := moves.end
      old.low[ply] := low[ply]
      action := next
      IF
        (ply > 0) AND ((fifty >= 100) OR (repeated () > 0))
          --{{{  draw
          SEQ
            best[ply] := 0
            action := leave
          --}}}
        (ply = (ply.max - 1)) OR (moves.end > (max.moves - 220))
          --{{{  no more room
          SEQ
            evaluate (-infinite, infinite, best[ply])
            action := leave
          --}}}
        TRUE
          SEQ
            IF
              depth[ply] < 0
                checked[ply] := FALSE
              TRUE
                checked[ply] := attacked (king.at[side], 1 - side)
            IF
              checked[ply]
                depth[ply] := depth[ply] + 1
              TRUE
                SKIP
            IF
              depth[ply] <= 0
                --{{{  only captures from here, or none at all
                SEQ
                  evaluate (low[ply], high[ply], s)
                  best[ply] := s
                  IF
                    s >= high[ply]
                      action := leave
                    TRUE
                      SEQ
                        IF
                          s > low[ply]
                            low[ply] := s
                          TRUE
                            SKIP
                        generate (FALSE)
                --}}}
              TRUE
                SEQ
                  look.up (done)
                  IF
                    done
                      action := leave
                    TRUE
                      BOOL try :
                      SEQ
                        --{{{  is the position so good that even passing would be enough
                        try := FALSE
                        IF
                          (depth[ply] < 2) OR (checked[ply] OR ((kind[ply] = k.pass) OR ((ply = 0) AND (part > 0))))
                            SKIP
                          ((high[ply] - low[ply]) > 1) OR ((phase < 3) OR (high[ply] > mates))
                            SKIP
                          TRUE
                            SEQ
                              evaluate (high[ply] - 1, high[ply], s)
                              try := s >= high[ply]
                        --}}}
                        IF
                          try
                            SEQ
                              pass ()
                              d := depth[ply] - 3
                              b := high[ply]
                              down (d, -b, 1 - b, k.pass)
                          TRUE
                            SEQ
                              generate (TRUE)
                              order ()
  :
  --}}}
  --{{{  PROC next.move
  PROC next.move ()
    INT i, m, d, a, b :
    BOOL found, quiet :
    SEQ
      found := FALSE
      WHILE (current[ply] < moves.end) AND (NOT found)
        SEQ
          --{{{  the move with the best mark
          i := current[ply]
          SEQ k = current[ply] + 1 FOR (moves.end - current[ply]) - 1
            IF
              marks[k] > marks[i]
                i := k
              TRUE
                SKIP
          m := moves[i]
          INT mark :
          SEQ
            mark := marks[i]
            moves[i] := moves[current[ply]]
            marks[i] := marks[current[ply]]
            moves[current[ply]] := m
            marks[current[ply]] := mark
          current[ply] := current[ply] + 1
          --}}}
          BOOL useless :
          SEQ
            useless := FALSE
            IF
              depth[ply] <= 0
                --{{{  captures that lose material or do not help enough
                VAL victim IS (m >> 14) /\ 7 :
                VAL hunter IS board[m /\ #7F] /\ 7 :
                VAL to IS (m >> 7) /\ #7F :
                VAL price IS [0, 100, 310, 320, 500, 950, 0, 0] :
                IF
                  ((m >> 18) /\ 7) <> 0
                    useless := ((m >> 18) /\ 7) <> queen
                  ((best[ply] + price[victim]) + 200) < low[ply]
                    useless := TRUE
                  price[hunter] > (price[victim] + 50)
                    --{{{  is there a pawn that takes back
                    VAL enemy IS ((1 - side) << 3) + pawn :
                    VAL back IS 16 - (side * 32) :
                    SEQ
                      IF
                        (((to + back) + 1) /\ #88) <> 0
                          SKIP
                        TRUE
                          useless := board[(to + back) + 1] = enemy
                      IF
                        useless OR ((((to + back) - 1) /\ #88) <> 0)
                          SKIP
                        TRUE
                          useless := board[(to + back) - 1] = enemy
                    --}}}
                  TRUE
                    SKIP
                --}}}
              TRUE
                SKIP
            IF
              useless
                SKIP
              TRUE
                INT from, own :
                BOOL safe :
                SEQ
                  -- only the king himself, a pinned piece or a check can be a problem.
                  -- below depth 0 nobody has looked for checks
                  from := m /\ #7F
                  own := king.at[side]
                  safe := NOT (((depth[ply] <= 0) OR (checked[ply] OR (from = own))) OR
                               ((line[(from - own) + 120] <> 0) OR ((m /\ m.ep) <> 0)))
                  make (m)
                  IF
                    NOT (safe OR legal ())
                      unmake ()
                    (parts > 1) AND ((ply = 0) AND ((((m TIMES 40503) >> 7) \ parts) <> part))
                      SEQ            -- somebody else does it
                        tried[ply] := tried[ply] + 1
                        unmake ()
                    TRUE
                      found := TRUE
      IF
        found
          --{{{  search it
          SEQ
            tried[ply] := tried[ply] + 1
            d := depth[ply] - 1
            a := low[ply]
            b := high[ply]
            quiet := (m /\ #1FC000) = 0
            IF
              d < 0
                down (-1, -b, -a, k.full)
              tried[ply] = 1
                IF
                  (b - a) = 1
                    down (d, -b, -a, k.test)
                  TRUE
                    down (d, -b, -a, k.full)
              (quiet AND ((d >= 2) AND (tried[ply] > 4))) AND
                (NOT (checked[ply] OR attacked (king.at[side], 1 - side)))
                IF
                  (tried[ply] > 14) AND (d >= 3)
                    down (d - 2, -(a + 1), -a, k.reduced)
                  TRUE
                    down (d - 1, -(a + 1), -a, k.reduced)
              TRUE
                down (d, -(a + 1), -a, k.test)
          --}}}
        TRUE
          --{{{  no more moves
          SEQ
            action := leave
            IF
              depth[ply] <= 0
                SKIP
              tried[ply] = 0
                IF
                  checked[ply]
                    best[ply] := ply - mate
                  TRUE
                    best[ply] := 0   -- stalemate
              (ply = 0) AND (parts > 1)
                IF
                  best[0] = (-infinite)
                    best[0] := old.low[0]      -- no move in this part
                  TRUE
                    SKIP
              TRUE
                store ()
          --}}}
  :
  --}}}
  --{{{  PROC leave.position
  PROC leave.position ()
    -- back to the position before, with the result
    INT v, k, d, a, b :
    SEQ
      v := -best[ply]
      k := kind[ply]
      moves.end := first[ply]
      ply := ply - 1
      d := depth[ply] - 1
      a := low[ply]
      b := high[ply]
      IF
        k = k.pass
          SEQ
            recall ()
            IF
              v >= b
                SEQ
                  pv.length[ply] := 0
                  best[ply] := b
                  action := leave
              TRUE
                SEQ
                  generate (TRUE)
                  order ()
                  action := next
        (k = k.reduced) AND (v > a)
          down (d, -(a + 1), -a, k.test)
        (k = k.test) AND ((v > a) AND (v < b))
          down (d, -b, -a, k.full)
        TRUE
          INT m :
          SEQ
            m := moves[current[ply] - 1]
            unmake ()
            action := next
            IF
              v > best[ply]
                SEQ
                  best[ply] := v
                  best.move[ply] := m
                  IF
                    v > low[ply]
                      low[ply] := v
                    TRUE
                      SKIP
                  --{{{  best line, in a test only a good guess
                  pv[ply][0] := m
                  INT n :
                  SEQ
                    n := pv.length[ply + 1]
                    SEQ i = 0 FOR n
                      IF
                        i < (pv.max - 1)
                          pv[ply][i + 1] := pv[ply + 1][i]
                        TRUE
                          SKIP
                    IF
                      n < pv.max
                        pv.length[ply] := n + 1
                      TRUE
                        pv.length[ply] := pv.max
                  --}}}
                  IF
                    v >= high[ply]
                      SEQ
                        action := leave
                        IF
                          depth[ply] > 0
                            SEQ
                              store ()
                              IF
                                (m /\ #1FC000) = 0
                                  good.quiet (m)
                                TRUE
                                  SKIP
                          TRUE
                            SKIP
                    TRUE
                      SKIP
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC look
  PROC look (VAL INT d)
    -- the main loop
    SEQ
      ply := 0
      depth[0] := d
      low[0] := the.alpha
      high[0] := the.beta
      kind[0] := k.root
      action := enter
      running := TRUE
      WHILE running
        CASE action
          enter
            SEQ
              enter.position ()
              IF
                (nodes /\ 15) = 0
                  --{{{  did somebody say stop
                  [packet.size]INT message :
                  INT route, size :
                  PRI ALT
                    stop ? route; size::message
                      IF
                        (message[0] = k.stop) AND (message[stop.number] = number)
                          SEQ
                            stopped := TRUE
                            running := FALSE
                        TRUE
                          SKIP       -- too late, this was for the job before
                    TRUE & SKIP
                      SKIP
                  --}}}
                TRUE
                  SKIP
          next
            next.move ()
          leave
            IF
              ply = 0
                running := FALSE
              TRUE
                leave.position ()
      score := best[0]
      moves.end := first[0]
  :
  --}}}

  SEQ
    stopped := FALSE
    -- a shallow search first finds good moves for the deep one
    IF
      the.depth > 4
        look (the.depth - 2)
      TRUE
        SKIP
    IF
      stopped
        SKIP
      TRUE
        look (the.depth)
:
--}}}
