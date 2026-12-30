-- MASTER.INC - shares the search between all workers
-- needs RULES.INC (the position of the game) and the channels of the root
--
-- The search gets deeper step by step. The best line of the last step is the path into the
-- tree: level 0 is the position itself, level 1 the position after the best move, and so on.
-- One worker searches the end of the path. This gives a value for the first move of the
-- deepest level. For all other moves one only has to test: is it better than that?
--
-- A test can take long, so it is cut into parts. The last step has shown how the enemy
-- answers a bad move. If this answer is still good, then it is good against everything we
-- can do next. Several workers share these next moves: each generates all of them, but only
-- searches its own part. So there is not much to do for the master.
--
-- If a job still takes too long, idle workers help: each takes a part of its moves. Who
-- knows the answer first, the worker or the helpers, stops the others.
--
-- When a level is complete, its value belongs to the first move of the level above.
-- Idle workers test moves in advance: levels above with a guess, or for the next step.

VAL levels    IS 6 :
VAL width.max IS 220 :
VAL margin    IS 5 :                 -- a guess is a little lower than the last value
VAL exact     IS 16 :                -- values need not to be better known than this
VAL part.nodes IS 150 :              -- a job should have about so many positions
VAL parts.max IS 24 :
VAL unknown   IS 0 :                 -- answers of the enemy
VAL m.calm    IS #1000000 :          -- flag of moves in lists: quiet and no check
VAL a.pass    IS -1 :                -- even without a move he is better

--{{{  variables
--{{{  rank of a test: what is most urgent
VAL rank.spare IS 0 :                -- look closer at good moves of the next levels
VAL rank.next  IS 1 :                -- in advance: next step
VAL rank.guess IS 2 :                -- in advance: levels without a value
VAL rank.known IS 3 :                -- + level
VAL rank.value IS 20 :
--}}}
VAL s.open    IS 0 :                 -- state of a move
VAL s.running IS 1 :
VAL s.done    IS 2 :                 -- not better than the best one
VAL s.later   IS 3 :                 -- a test in advance was not successful

[levels][width.max]INT try, state, lower, upper, answers, effort :   -- effort: nodes
[levels][width.max][pv.max]INT line.of :             -- how it could go on
[levels][width.max]INT length.of :
[levels]INT width, bar, choice, jump :               -- moves, value to beat, best move
[levels]INT slack :                                  -- how much better must a move be
[levels]BOOL known :                                 -- bar is a real value, not only a guess
[levels]BOOL begun :
[levels][width.max]BOOL calm, doubt :                -- quiet move. doubt: look deeper
[2048]INT credit :                                   -- [piece][to]: successful moves
[width.max]INT ahead.state, ahead.lower, ahead.upper :  -- level 0, next step
INT last.level, step, serial, busy, total.nodes :

--{{{  tests
VAL n.tests  IS 48 :
VAL t.whole  IS 0 :                  -- one job
VAL t.probe  IS 1 :                  -- one job, less deep, to find the answer of the enemy
VAL t.after  IS 2 :                  -- our moves after this answer, in parts
VAL t.every  IS 3 :                  -- all answers, in parts
VAL t.value  IS 4 :                  -- not a test, the end of the path
VAL t.help   IS 5 :                  -- helps a worker that needs too long, in parts, too
[n.tests]BOOL t.used, t.over :
[n.tests]INT t.kind, t.level, t.move, t.bar, t.depth, t.serial, t.tries, t.rank :
[n.tests]INT t.answer, t.size, t.next, t.open, t.result, t.reply, t.less, t.expect :
[n.tests]INT t.nodes, t.parts, t.part :              -- t.help: the part that is shared
BOOL waste :                         -- maybe some jobs are not needed any more
[n.tests]INT t.worker, t.job, t.length :             -- t.help: whose job, length of t.line
[n.tests][line.max]INT t.line :      -- from the position to the move to be tested
--}}}
--{{{  workers
VAL w.idle  IS 0 :                   -- also the colour of the cell
VAL w.test  IS 1 :
VAL w.value IS 2 :
VAL w.guess IS 3 :
[max.workers]INT w.kind, w.of, w.move, w.job, w.begin :
[max.workers]BOOL w.stopped, w.helped :
[max.workers][job.size]INT w.order :                   -- the job itself
INT job.count :
--}}}
--}}}

--{{{  PROC legal.list
PROC legal.list ([width.max]INT found, INT n)
  -- the moves of the current position, the most promising first. A quiet move that comes
  -- late is probably bad, it gets less depth (<< late), unless it turns out to be good
  BOOL check, ok, calm :
  INT e, m, best :
  SEQ
    check := attacked (king.at[side], 1 - side)
    moves.end := 0
    generate (TRUE)
    e := moves.end
    --{{{  marks from earlier successes
    SEQ i = 0 FOR e
      IF
        marks[i] < 1000
          marks[i] := marks[i] + credit[(board[moves[i] /\ #7F] << 7) + ((moves[i] >> 7) /\ #7F)]
        TRUE
          SKIP
    --}}}
    n := 0
    SEQ i = 0 FOR e
      SEQ
        best := i
        SEQ k = i + 1 FOR (e - i) - 1
          IF
            marks[k] > marks[best]
              best := k
            TRUE
              SKIP
        m := moves[best]
        moves[best] := moves[i]
        marks[best] := marks[i]
        make (m)
        ok := legal ()
        calm := ((m /\ #1FC000) = 0) AND ((NOT check) AND (NOT attacked (king.at[side], 1 - side)))
        unmake ()
        IF
          NOT ok
            SKIP
          TRUE
            SEQ
              IF
                calm
                  m := m \/ m.calm
                TRUE
                  SKIP
              found[n] := m
              n := n + 1
    moves.end := 0
:
--}}}
--{{{  PROC legal.moves
PROC legal.moves (VAL INT level)
  SEQ
    legal.list (try[level], width[level])
    SEQ i = 0 FOR width[level]
      SEQ
        length.of[level][i] := 0
        effort[level][i] := 0
        calm[level][i] := (try[level][i] /\ m.calm) <> 0
        try[level][i] := try[level][i] /\ (~ m.calm)
        doubt[level][i] := FALSE
:
--}}}
--{{{  FUNCTION less.deep
INT FUNCTION less.deep (VAL INT number, depth)
  -- like in SEARCH.INC
  INT less :
  VALOF
    IF
      (number < 4) OR (depth < 2)
        less := 0
      (number >= 14) AND (depth >= 3)
        less := 2
      TRUE
        less := 1
    RESULT less
:
--}}}
--{{{  PROC to.front
PROC to.front (VAL INT level, move)
  -- the best move becomes number 0
  INT i :
  --{{{  PROC swap
  PROC swap ([width.max]INT a, VAL INT n)
    INT x :
    SEQ
      x := a[n]
      a[n] := a[n - 1]
      a[n - 1] := x
  :
  --}}}
  SEQ
    i := 0
    WHILE (i < width[level]) AND (try[level][i] <> move)
      i := i + 1
    IF
      i = width[level]
        SKIP
      TRUE
        WHILE i > 0
          SEQ
            swap (try[level], i)
            swap (state[level], i)
            swap (lower[level], i)
            swap (upper[level], i)
            swap (answers[level], i)
            swap (effort[level], i)
            swap (length.of[level], i)
            [pv.max]INT kept :
            SEQ
              kept := line.of[level][i]
              line.of[level][i] := line.of[level][i - 1]
              line.of[level][i - 1] := kept
            BOOL x :
            SEQ
              x := calm[level][i]
              calm[level][i] := calm[level][i - 1]
              calm[level][i - 1] := x
            i := i - 1
:
--}}}
--{{{  PROC start.step
PROC start.step (VAL [pv.max]INT line, VAL INT length, value)
  -- prepare all levels for a search of depth step
  INT made :
  BOOL same :
  SEQ
    serial := serial + 1
    last.level := step - 3
    IF
      last.level > (levels - 1)
        last.level := levels - 1
      TRUE
        SKIP
    IF
      last.level > (length - 1)
        last.level := length - 1
      TRUE
        SKIP
    IF
      last.level < 0
        last.level := 0
      TRUE
        SKIP
    --{{{  level 0: some moves were already tested
    SEQ i = 0 FOR width[0]
      SEQ
        state[0][i] := ahead.state[i]
        IF
          (state[0][i] = s.done) OR (state[0][i] = s.later)
            state[0][i] := s.open
          TRUE
            SKIP
        lower[0][i] := ahead.lower[i]
        upper[0][i] := ahead.upper[i]
        ahead.state[i] := s.open
        ahead.lower[i] := -infinite
        ahead.upper[i] := infinite
    --}}}
    SEQ t = 0 FOR n.tests
      IF
        t.used[t] AND (t.level[t] = 0)
          t.rank[t] := rank.known    -- it was in advance, now it is needed
        TRUE
          SKIP
    made := 0
    same := TRUE                     -- still on the path of the last step
    SEQ l = 0 FOR last.level + 1
      SEQ
        IF
          l > 0
            SEQ
              IF
                begun[l] AND (try[l - 1][0] = line[l - 1])
                  SKIP
                TRUE
                  same := FALSE
              to.front (l - 1, line[l - 1])
              make (line[l - 1])
              made := made + 1
              IF
                same
                  SKIP               -- the same moves as before, with their answers
                TRUE
                  SEQ
                    legal.moves (l)
                    SEQ i = 0 FOR width[l]
                      answers[l][i] := unknown
              begun[l] := TRUE
              SEQ i = 0 FOR width[l]
                SEQ
                  state[l][i] := s.open
                  lower[l][i] := -infinite
                  upper[l][i] := infinite
          TRUE
            SKIP
        known[l] := FALSE
        choice[l] := 0
        jump[l] := exact
        slack[l] := 0
        SEQ i = 0 FOR width[l]
          doubt[l][i] := FALSE
        IF
          (l /\ 1) = 0
            bar[l] := value - margin
          TRUE
            bar[l] := (-value) - margin
    IF
      last.level < length
        to.front (last.level, line[last.level])
      TRUE
        SKIP
    SEQ l = last.level + 1 FOR (levels - 1) - last.level
      begun[l] := FALSE
    SEQ i = 0 FOR made
      unmake ()
    -- the end of the line can be a mate, then there is nothing to search
    WHILE width[last.level] = 0
      last.level := last.level - 1
    SEQ l = 0 FOR last.level + 1
      SEQ
        state[l][0] := s.open
        lower[l][0] := -infinite
        upper[l][0] := infinite
:
--}}}
--{{{  FUNCTION sure
BOOL FUNCTION sure (VAL INT level, number) IS
  -- do we know the value of this move well enough. A mate is a mate
  ((upper[level][number] - lower[level][number]) <= exact) OR
    ((lower[level][number] > mates) OR (upper[level][number] < (-mates))) :
--}}}
--{{{  PROC settle
PROC settle (VAL INT from, BOOL finished)
  -- new results at this level: what do they mean? finished: the step is complete
  INT l, left, c :
  BOOL again :
  SEQ
    finished := FALSE
    l := from
    again := known[l]
    WHILE again
      SEQ
        --{{{  is another move better
        SEQ i = 0 FOR width[l]
          IF
            (i = choice[l]) AND (lower[l][i] > bar[l])
              bar[l] := lower[l][i]
            lower[l][i] > (bar[l] + slack[l])
              SEQ
                bar[l] := lower[l][i]
                IF
                  choice[l] <> i
                    SEQ
                      choice[l] := i
                      jump[l] := exact
                      -- otherwise two good moves could beat each other by 1/100 pawn for ever
                      slack[l] := (slack[l] * 2) + 1
                  TRUE
                    SKIP
            TRUE
              SKIP
        --}}}
        c := choice[l]
        left := 0
        SEQ i = 0 FOR width[l]
          IF
            i = c
              -- at level 0 it is enough to know the best move
              IF
                (l > 0) AND (NOT sure (l, i))
                  left := left + 1
                TRUE
                  SKIP
            upper[l][i] <= (bar[l] + slack[l])
              IF
                state[l][i] = s.running
                  SKIP
                TRUE
                  state[l][i] := s.done
            TRUE
              SEQ
                left := left + 1
                IF
                  (state[l][i] = s.done) OR (state[l][i] = s.later)
                    state[l][i] := s.open
                  TRUE
                    SKIP
        IF
          left > 0
            again := FALSE
          l = 0
            SEQ
              finished := TRUE
              again := FALSE
          TRUE
            --{{{  value for the first move of the level above
            INT up :
            SEQ
              up := l - 1
              IF
                lower[l][c] > mates
                  upper[l][c] := lower[l][c]
                TRUE
                  SKIP
              lower[up][0] := -upper[l][c]
              upper[up][0] := -lower[l][c]
              IF
                upper[l][c] < lower[l][c]
                  lower[up][0] := upper[up][0]
                TRUE
                  SKIP
              bar[up] := lower[up][0]
              known[up] := TRUE
              choice[up] := 0
              state[up][0] := s.done
              line.of[up][0][0] := try[l][c]
              SEQ i = 0 FOR pv.max - 1
                line.of[up][0][i + 1] := line.of[l][c][i]
              length.of[up][0] := length.of[l][c] + 1
              IF
                length.of[up][0] > pv.max
                  length.of[up][0] := pv.max
                TRUE
                  SKIP
              l := up
            --}}}
:
--}}}
--{{{  PROC split
PROC split (VAL INT t)
  -- how shall this test be done, how many jobs
  INT expected, parts :
  SEQ
    t.next[t] := 0
    t.open[t] := 0
    t.reply[t] := unknown
    expected := t.expect[t]
    parts := (expected + (part.nodes / 2)) / part.nodes
    IF
      parts > parts.max
        parts := parts.max
      parts < 1
        parts := 1
      TRUE
        SKIP
    t.size[t] := parts
    IF
      (parts = 1) OR ((t.answer[t] = a.pass) AND (t.tries[t] < 2))
        SEQ
          t.kind[t] := t.whole
          t.size[t] := 1
      (t.answer[t] = unknown) AND (t.tries[t] < 2)
        SEQ
          t.kind[t] := t.probe
          t.size[t] := 1
      (t.answer[t] <> unknown) AND ((t.answer[t] <> a.pass) AND (t.tries[t] < 2))
        SEQ
          t.kind[t] := t.after
          t.result[t] := -infinite
      TRUE
        SEQ
          t.kind[t] := t.every
          t.result[t] := -infinite
:
--}}}
--{{{  PROC closer
PROC closer (VAL INT low, high, INT at)
  -- a value between two bounds, to know them better
  IF
    (low < (-mates)) OR (low > mates)
      SKIP
    (high > mates) AND (low > at)
      at := (low + (low - at)) + (exact * 2)
    high > mates
      at := low + (exact * 2)
    TRUE
      at := (low + high) / 2
:
--}}}
--{{{  PROC open.test
PROC open.test (VAL INT level, number, rank, INT t)
  -- level < 0: move of level 0 for the next step
  INT l :
  SEQ
    t := 0
    WHILE t.used[t]
      t := t + 1
    t.used[t] := TRUE
    t.over[t] := FALSE
    t.less[t] := 0
    t.serial[t] := serial
    t.tries[t] := 0
    t.rank[t] := rank
    l := level
    IF
      level < 0
        SEQ
          l := 0
          t.depth[t] := step
          t.bar[t] := bar[0] - margin
          closer (ahead.lower[number], ahead.upper[number], t.bar[t])
          ahead.state[number] := s.running
      TRUE
        SEQ
          t.depth[t] := (step - 1) - level
          t.bar[t] := bar[level]
          IF
            known[level]
              SKIP
            rank = rank.value
              --{{{  first move of the deepest level: catch its value between two bounds
              VAL low IS lower[level][0] :
              VAL high IS upper[level][0] :
              SEQ
                IF
                  (low < (-mates)) AND (high > mates)
                    t.bar[t] := bar[level] + margin
                  low < (-mates)
                    t.bar[t] := high - jump[level]
                  high > mates
                    t.bar[t] := low + jump[level]
                  TRUE
                    t.bar[t] := (low + high) / 2
                IF
                  jump[level] < 2000
                    jump[level] := jump[level] * 2
                  TRUE
                    SKIP
              --}}}
            TRUE
              closer (lower[level][number], upper[level][number], t.bar[t])
          state[level][number] := s.running
          IF
            known[level] AND (number <> choice[level])
              t.bar[t] := bar[level] + slack[level]
            known[level]
              --{{{  the best move: how good is it really
              IF
                upper[level][number] >= mates
                  SEQ
                    t.bar[t] := lower[level][number] + jump[level]
                    IF
                      jump[level] < 2000
                        jump[level] := jump[level] * 3
                      TRUE
                        SKIP
                TRUE
                  t.bar[t] := (lower[level][number] + upper[level][number]) / 2
              --}}}
            TRUE
              SKIP
    IF
      calm[l][number] AND ((rank <> rank.value) AND (NOT ((level >= 0) AND (doubt[l][number] OR
        (known[l] AND (number = choice[l]))))))
        t.less[t] := less.deep (number, t.depth[t])
      TRUE
        SKIP
    t.depth[t] := t.depth[t] - t.less[t]
    t.level[t] := l
    t.length[t] := l + 1
    t.move[t] := try[l][number]
    t.answer[t] := answers[l][number]
    t.nodes[t] := 0
    --{{{  how many nodes will it need
    t.expect[t] := effort[l][number] * 4
    IF
      t.expect[t] = 0
        SEQ
          t.expect[t] := 4
          SEQ i = 0 FOR t.depth[t]
            t.expect[t] := t.expect[t] * 3
      TRUE
        SKIP
    --}}}
    SEQ i = 0 FOR l
      t.line[t][i] := try[i][0]
    t.line[t][l] := try[l][number]
    IF
      (rank = rank.value) AND (t.depth[t] < 4)
        SEQ
          t.kind[t] := t.value
          t.size[t] := 1
          t.next[t] := 0
          t.open[t] := 0
      TRUE
        split (t)
:
--}}}
--{{{  PROC open.help
PROC open.help (VAL INT worker, rank, INT t)
  -- share the job of this worker
  INT f :
  SEQ
    f := 0
    WHILE t.used[f]
      f := f + 1
    t := f
    w.helped[worker] := TRUE
    t.kind[t] := t.help
    t.length[t] := w.order[worker][job.length]
    SEQ i = 0 FOR line.max
      t.line[t][i] := w.order[worker][job.moves + i]
    t.used[t] := TRUE
    t.over[t] := FALSE
    t.level[t] := 0
    t.move[t] := t.line[t][t.length[t] - 1]
    t.less[t] := 0
    t.tries[t] := 0
    t.rank[t] := rank
    t.serial[t] := serial
    t.nodes[t] := 0
    t.depth[t] := w.order[worker][job.depth]
    t.bar[t] := w.order[worker][job.alpha]
    t.parts[t] := w.order[worker][job.parts]
    t.part[t] := w.order[worker][job.part]
    t.result[t] := -infinite
    t.size[t] := 8
    t.next[t] := 0
    t.open[t] := 0
    t.worker[t] := worker
    t.job[t] := w.job[worker]
:
--}}}
--{{{  PROC find.help
PROC find.help (VAL INT best, INT t)
  -- a worker who needs help more than anything else is needed
  VAL patience IS (ticks.per.second * 3) / 10:        -- ticks
  TIMER clock :
  INT now, who, rank :
  SEQ
    clock ? now
    who := -1
    rank := -1
    SEQ w = 0 FOR workers
      IF
        (w.kind[w] = w.idle) OR (w.helped[w] OR w.stopped[w])
          SKIP
        (t.kind[w.of[w]] = t.value) OR ((w.order[w][job.depth] < 3) OR (w.order[w][job.parts] > 500))
          SKIP
        (now MINUS w.begin[w]) < patience
          SKIP
        t.rank[w.of[w]] > rank
          SEQ
            who := w
            rank := t.rank[w.of[w]]
        TRUE
          SKIP
    IF
      (who >= 0) AND (rank > best)
        open.help (who, rank, t)
      TRUE
        t := -1
:
--}}}
--{{{  PROC sweep
PROC sweep ()
  -- stop all jobs that nobody needs any more
  BOOL more :
  SEQ
    waste := FALSE
    more := TRUE
    WHILE more
      SEQ
        more := FALSE
        SEQ t = 0 FOR n.tests
          IF
            t.used[t] AND ((NOT t.over[t]) AND (t.kind[t] = t.help))
              VAL w IS t.worker[t] :
              IF
                (w.kind[w] = w.idle) OR ((w.job[w] <> t.job[t]) OR (w.stopped[w] OR t.over[w.of[w]]))
                  SEQ
                    t.over[t] := TRUE
                    more := TRUE
                TRUE
                  SKIP
            TRUE
              SKIP
    SEQ w = 0 FOR workers
      IF
        (w.kind[w] <> w.idle) AND ((NOT w.stopped[w]) AND t.over[w.of[w]])
          SEQ
            w.stopped[w] := TRUE
            send.stop (w, w.job[w])
        TRUE
          SKIP
    SEQ t = 0 FOR n.tests
      IF
        t.used[t] AND ((t.kind[t] = t.help) AND (t.over[t] AND (t.open[t] = 0)))
          t.used[t] := FALSE
        TRUE
          SKIP
:
--}}}
--{{{  PROC choose
PROC choose (INT t)
  -- the most useful test for an idle worker, -1: nothing to do
  INT best, level, number, rank, free :
  SEQ
    t := -1
    best := -1
    free := 0
    --{{{  tests that still have jobs
    -- the abbreviations are faster: this is what the master does most of the time
    VAL [n.tests]BOOL used IS t.used :
    VAL [n.tests]BOOL over IS t.over :
    VAL [n.tests]INT next IS t.next :
    VAL [n.tests]INT size IS t.size :
    VAL [n.tests]INT rank.of IS t.rank :
    INT found :
    SEQ
      found := -1
      SEQ i = 0 FOR n.tests
        IF
          NOT used[i]
            free := free + 1
          over[i]
            SKIP
          next[i] = size[i]
            SKIP
          rank.of[i] > best
            SEQ
              best := rank.of[i]
              found := i
          TRUE
            SKIP
      t := found
    --}}}
    IF
      free = 0
        SKIP
      TRUE
        SEQ
          rank := -1
          --{{{  a new test, the deepest level first
          IF
            (NOT known[last.level]) AND (state[last.level][0] = s.open)
              SEQ
                rank := rank.value
                level := last.level
                number := 0
            TRUE
              SEQ
                level := last.level
                WHILE (rank < 0) AND (level >= 0)
                  SEQ
                    IF
                      known[level] AND ((rank.known + level) > best)
                        VAL [width.max]INT now IS state[level] :
                        VAL n IS width[level] :
                        VAL c IS choice[level] :
                        INT i :
                        SEQ
                          i := 0
                          WHILE i < n
                            SEQ
                              IF
                                now[i] = s.running
                                  SKIP
                                i <> c
                                  IF
                                    now[i] = s.done
                                      SKIP
                                    TRUE
                                      SEQ
                                        rank := rank.known + level
                                        number := i
                                        i := n
                                (level = 0) OR sure (level, i)
                                  SKIP
                                TRUE
                                  SEQ
                                    rank := rank.known + level
                                    number := i
                                    i := n
                              i := i + 1
                      TRUE
                        SKIP
                    IF
                      rank < 0
                        level := level - 1
                      TRUE
                        SKIP
          --}}}
          --{{{  in advance: levels without a value, then the next step
          IF
            (rank < 0) AND (best < rank.guess)
              SEQ
                level := last.level
                WHILE (rank < 0) AND (level >= 0)
                  SEQ
                    IF
                      known[level]
                        SKIP
                      TRUE
                        VAL [width.max]INT now IS state[level] :
                        VAL n IS width[level] :
                        INT i :
                        SEQ
                          i := 1
                          WHILE i < n
                            SEQ
                              IF
                                now[i] <> s.open
                                  SKIP
                                (upper[level][i] = infinite) AND (lower[level][i] = (-infinite))
                                  SEQ
                                    rank := rank.guess
                                    number := i
                                    i := n
                                TRUE
                                  SKIP
                              i := i + 1
                    IF
                      rank < 0
                        level := level - 1
                      TRUE
                        SKIP
            TRUE
              SKIP
          IF
            (rank < 0) AND ((best < rank.next) AND known[0])
              VAL n IS width[0] :
              INT i :
              SEQ
                i := 0
                WHILE i < n
                  SEQ
                    IF
                      state[0][i] <> s.done
                        SKIP
                      (i <> choice[0]) AND ((ahead.state[i] = s.open) AND
                        ((ahead.upper[i] = infinite) AND (ahead.lower[i] = (-infinite))))
                        SEQ
                          rank := rank.next
                          level := -1
                          number := i
                          i := n
                      TRUE
                        SKIP
                    i := i + 1
            TRUE
              SKIP
          --}}}
          --{{{  nothing else to do: how good are the best candidates of the next levels
          IF
            (rank < 0) AND (best < 0)
              SEQ
                level := last.level
                WHILE (rank < 0) AND (level >= 0)
                  SEQ
                    IF
                      known[level]
                        SKIP
                      TRUE
                        VAL [width.max]INT now IS state[level] :
                        VAL [width.max]INT below IS lower[level] :
                        VAL [width.max]INT above IS upper[level] :
                        VAL n IS width[level] :
                        INT i :
                        SEQ
                          i := 1
                          WHILE i < n
                            SEQ
                              IF
                                now[i] = s.running
                                  SKIP
                                (now[i] = s.later) OR ((below[i] > (-mates)) AND
                                  ((above[i] - below[i]) > exact))
                                  SEQ
                                    rank := rank.spare
                                    number := i
                                    i := n
                                TRUE
                                  SKIP
                              i := i + 1
                    IF
                      rank < 0
                        level := level - 1
                      TRUE
                        SKIP
                IF
                  (rank < 0) AND known[0]
                    VAL n IS width[0] :
                    INT i :
                    SEQ
                      i := 0
                      WHILE i < n
                        SEQ
                          IF
                            (ahead.state[i] = s.running) OR (i = choice[0])
                              SKIP
                            (ahead.state[i] = s.later) OR ((ahead.lower[i] > (-mates)) AND
                              ((ahead.upper[i] - ahead.lower[i]) > exact))
                              SEQ
                                rank := rank.spare
                                level := -1
                                number := i
                                i := n
                            TRUE
                              SKIP
                          i := i + 1
                  TRUE
                    SKIP
            TRUE
              SKIP
          --}}}
          INT helper :
          SEQ
            helper := -1
            IF
              rank > best
                find.help (rank, helper)
              TRUE
                find.help (best, helper)
            IF
              helper >= 0
                t := helper
              rank > best
                open.test (level, number, rank, t)
              TRUE
                SKIP
:
--}}}
--{{{  PROC assign
PROC assign (VAL INT worker, t)
  -- send the next job of a test
  [job.size]INT job :
  INT n, move :
  TIMER clock :
  SEQ
    n := t.length[t]
    job[job.moves] := t.line[t][0]
    SEQ i = 1 FOR line.max - 1
      job[job.moves + i] := t.line[t][i]
    move := t.move[t]
    job[job.alpha] := -(t.bar[t] + 1)
    job[job.beta] := -t.bar[t]
    job[job.depth] := t.depth[t]
    job[job.parts] := t.size[t]
    job[job.part] := t.next[t]
    CASE t.kind[t]
      t.value
        SEQ
          job[job.alpha] := -infinite
          job[job.beta] := infinite
      t.probe
        job[job.depth] := t.depth[t] - 2
      t.after
        SEQ
          job[job.moves + n] := t.answer[t]
          n := n + 1
          job[job.depth] := t.depth[t] - 1
          job[job.alpha] := t.bar[t]
          job[job.beta] := t.bar[t] + 1
      t.help
        SEQ
          job[job.alpha] := t.bar[t]
          job[job.beta] := t.bar[t] + 1
          job[job.parts] := t.parts[t] * t.size[t]
          job[job.part] := t.part[t] + (t.parts[t] * t.next[t])
      ELSE
        SKIP
    job[job.length] := n
    t.next[t] := t.next[t] + 1
    t.open[t] := t.open[t] + 1
    w.of[worker] := t
    w.move[worker] := move
    job[job.kind] := k.job
    job[job.number] := job.count
    job[job.back] := 0               -- see send.job
    w.order[worker] := job
    w.stopped[worker] := FALSE
    w.helped[worker] := FALSE
    w.job[worker] := job.count
    job.count := job.count PLUS 1
    clock ? w.begin[worker]
    IF
      t.kind[t] = t.value
        w.kind[worker] := w.value
      t.rank[t] >= rank.known
        w.kind[worker] := w.test
      TRUE
        w.kind[worker] := w.guess
    busy := busy + 1
    send.job (worker, job)
:
--}}}
--{{{  PROC praise
PROC praise (VAL INT t, reply)
  -- this answer was good, it is worth to be tried early in other positions, too
  VAL to IS (reply >> 7) /\ #7F :
  INT c :
  SEQ
    SEQ i = 0 FOR t.level[t] + 1
      make (t.line[t][i])
    c := (board[reply /\ #7F] << 7) + to
    credit[c] := credit[c] + t.depth[t]
    IF
      credit[c] > 900
        SEQ i = 0 FOR SIZE credit
          credit[i] := credit[i] >> 1
      TRUE
        SKIP
    SEQ i = 0 FOR t.level[t] + 1
      unmake ()
:
--}}}
--{{{  PROC conclude
PROC conclude (VAL INT t, value, reply, VAL BOOL both.sides, BOOL finished)
  -- the test is over: value is a bound, above or below the bar
  INT l, i, full :
  BOOL for.next :
  SEQ
    finished := FALSE
    t.over[t] := TRUE
    waste := waste OR (t.open[t] > 0)
    l := t.level[t]
    full := t.depth[t] + t.less[t]
    for.next := (l = 0) AND (full = step)
    IF
      ((l > 0) AND (t.serial[t] <> serial)) OR (full < ((step - 1) - l))
        SKIP                         -- from the last step, nobody wants it
      TRUE
        SEQ
          i := 0
          WHILE try[l][i] <> t.move[t]
            i := i + 1
          effort[l][i] := t.nodes[t] + 1
          IF
            value <= t.bar[t]
              SEQ
                answers[l][i] := reply
                IF
                  (reply = a.pass) OR ((reply = unknown) OR ((reply /\ #1FC000) <> 0))
                    SKIP
                  TRUE
                    praise (t, reply)
            TRUE
              answers[l][i] := unknown
          IF
            (t.less[t] > 0) AND (value > t.bar[t])
              --{{{  better than expected: again with the full depth
              IF
                for.next
                  ahead.state[i] := s.done     -- later
                TRUE
                  SEQ
                    doubt[l][i] := TRUE
                    state[l][i] := s.open
              --}}}
            for.next
              SEQ
                ahead.state[i] := s.open
                IF
                  value > t.bar[t]
                    ahead.lower[i] := value
                  TRUE
                    ahead.upper[i] := value
            TRUE
              SEQ
                state[l][i] := s.open
                IF
                  both.sides
                    SEQ
                      lower[l][i] := value
                      upper[l][i] := value
                      known[l] := TRUE
                      bar[l] := value
                      choice[l] := i
                  (value > t.bar[t]) AND (value > lower[l][i])
                    lower[l][i] := value
                  (value <= t.bar[t]) AND (value < upper[l][i])
                    upper[l][i] := value
                  TRUE
                    SKIP
                IF
                  (NOT known[l]) AND ((l = last.level) AND ((i = 0) AND
                    (((upper[l][0] - lower[l][0]) <= exact) OR ((lower[l][0] > mates) OR (upper[l][0] < (-mates))))))
                    SEQ
                      known[l] := TRUE
                      choice[l] := 0
                      IF
                        upper[l][0] < (-mates)
                          lower[l][0] := upper[l][0]
                        lower[l][0] > mates
                          upper[l][0] := lower[l][0]
                        TRUE
                          SKIP
                      bar[l] := lower[l][0]
                      jump[l] := exact
                  TRUE
                    SKIP
                settle (l, finished)
:
--}}}
--{{{  PROC give.up
PROC give.up (VAL INT t)
  -- this test in advance costs too much
  INT l, i :
  SEQ
    t.over[t] := TRUE
    t.size[t] := 0
    l := t.level[t]
    IF
      (l > 0) AND (t.serial[t] <> serial)
        SKIP
      TRUE
        SEQ
          i := 0
          WHILE try[l][i] <> t.move[t]
            i := i + 1
          answers[l][i] := unknown
          IF
            (l = 0) AND ((t.depth[t] + t.less[t]) = step)
              ahead.state[i] := s.later
            known[l]
              state[l][i] := s.open
            TRUE
              state[l][i] := s.later
:
--}}}
--{{{  PROC handle
PROC handle (VAL INT t, VAL [res.size]INT result, BOOL finished)
  -- result of one job of this test, from a worker or from helpers
  INT score, reply :
  --{{{  PROC keep.line
  PROC keep.line ()
    -- remember how it could go on after the tested move
    INT l, i :
    SEQ
      l := t.level[t]
      IF
        (l > 0) AND (t.serial[t] <> serial)
          SKIP
        TRUE
          SEQ
            i := 0
            WHILE try[l][i] <> t.move[t]
              i := i + 1
            SEQ k = 0 FOR pv.max
              line.of[l][i][k] := result[res.moves + k]
            length.of[l][i] := result[res.length]
  :
  --}}}
  SEQ
    finished := FALSE
    t.open[t] := t.open[t] - 1
    score := result[res.score]
    t.nodes[t] := t.nodes[t] + result[res.nodes]
    IF
      result[res.length] = 0
        reply := a.pass
      TRUE
        reply := result[res.moves]
    IF
      t.over[t] OR (result[res.valid] = 0)
        SKIP
      TRUE
        CASE t.kind[t]
          t.value
            SEQ
              keep.line ()
              conclude (t, -score, unknown, TRUE, finished)
          t.whole
            SEQ
              IF
                (-score) > t.bar[t]
                  keep.line ()
                TRUE
                  SKIP
              conclude (t, -score, reply, FALSE, finished)
          t.probe
            --{{{  now the real test
            SEQ
              IF
                (-score) <= t.bar[t]
                  t.answer[t] := reply
                TRUE
                  SEQ
                    t.answer[t] := unknown
                    t.tries[t] := 2
              split (t)
            --}}}
          t.after
            --{{{  a part of our moves after the answer of the enemy
            SEQ
              IF
                score > t.result[t]
                  t.result[t] := score
                TRUE
                  SKIP
              IF
                score > t.bar[t]
                  SEQ
                    waste := TRUE
                    t.over[t] := TRUE          -- this answer is not good enough any more
                (t.next[t] = t.size[t]) AND (t.open[t] = 0)
                  conclude (t, t.result[t], t.answer[t], FALSE, finished)
                TRUE
                  SKIP
            --}}}
          t.every
            --{{{  a part of the answers
            SEQ
              IF
                score > t.result[t]
                  SEQ
                    t.result[t] := score
                    keep.line ()
                TRUE
                  SKIP
              IF
                (-score) <= t.bar[t]
                  conclude (t, -score, reply, FALSE, finished)
                (t.next[t] = t.size[t]) AND (t.open[t] = 0)
                  conclude (t, -t.result[t], unknown, FALSE, finished)
                TRUE
                  SKIP
            --}}}
          ELSE
            SKIP
    --{{{  in advance only cheap tests: do not try to prove that a move is better
    IF
      (NOT t.over[t]) AND ((t.kind[t] = t.every) AND ((t.next[t] = 0) AND ((t.rank[t] < rank.known) AND (t.rank[t] <> rank.spare))))
        give.up (t)
      TRUE
        SKIP
    --}}}
    --{{{  is the test finished, or does it need another way
    IF
      t.open[t] > 0
        SKIP
      t.over[t] AND ((t.kind[t] = t.after) AND (t.result[t] > t.bar[t]))
        --{{{  look for another answer
        SEQ
          t.over[t] := FALSE
          t.tries[t] := t.tries[t] + 1
          t.answer[t] := unknown
          split (t)
          IF
            (t.kind[t] = t.every) AND ((t.rank[t] < rank.known) AND (t.rank[t] <> rank.spare))
              SEQ
                give.up (t)
                t.used[t] := FALSE
            TRUE
              SKIP
        --}}}
      t.over[t]
        t.used[t] := FALSE
      TRUE
        SKIP
    --}}}
:
--}}}
--{{{  PROC receive
PROC receive (VAL [res.size]INT result, BOOL finished)
  -- a worker has answered
  VAL worker IS worker.of[result[res.worker]] :
  [res.size]INT news :
  INT t, w, score :
  BOOL more, valid :
  SEQ
    finished := FALSE
    news := result
    w := worker
    w.kind[w] := w.idle
    busy := busy - 1
    total.nodes := total.nodes + news[res.nodes]
    valid := (news[res.valid] <> 0) AND (NOT w.stopped[w])
    IF
      w.stopped[w]
        news[res.valid] := 0         -- maybe it was just ready, but somebody else was faster
      TRUE
        SKIP
    t := w.of[w]
    waste := waste OR w.helped[w]
    more := t >= 0                   -- otherwise the helpers have already answered
    WHILE more
      SEQ
        more := FALSE
        IF
          t.kind[t] <> t.help
            handle (t, news, finished)
          TRUE
            --{{{  a helper
            SEQ
              t.open[t] := t.open[t] - 1
              IF
                t.over[t] OR (NOT valid)
                  SKIP
                TRUE
                  SEQ
                    score := news[res.score]
                    IF
                      score > t.result[t]
                        SEQ
                          t.result[t] := score
                          t.reply[t] := unknown
                          IF
                            news[res.length] > 0
                              t.reply[t] := news[res.moves]
                            TRUE
                              SKIP
                      TRUE
                        SKIP
                    IF
                      (score > t.bar[t]) OR ((t.next[t] = t.size[t]) AND (t.open[t] = 0))
                        --{{{  the helpers know the answer
                        SEQ
                          t.over[t] := TRUE
                          waste := TRUE
                          w := t.worker[t]
                          w.stopped[w] := TRUE
                          send.stop (w, w.job[w])
                          IF
                            t.reply[t] <> news[res.moves]
                              news[res.length] := 1
                            TRUE
                              SKIP
                          IF
                            t.reply[t] = unknown
                              news[res.length] := 0
                            TRUE
                              SKIP
                          news[res.score] := t.result[t]
                          news[res.valid] := 1
                          news[res.moves] := t.reply[t]
                          t := w.of[w]
                          w.of[w] := -1
                          more := TRUE
                        --}}}
                      TRUE
                        SKIP
            --}}}
    IF
      waste
        sweep ()
      TRUE
        SKIP
:
--}}}
--{{{  PROC prepare
PROC prepare (VAL [pos.size]INT position)
  -- tell the workers the position of the game
  SEQ
    send.position (position)
    legal.moves (0)
    SEQ i = 0 FOR width.max
      SEQ
        ahead.state[i] := s.open
        ahead.lower[i] := -infinite
        ahead.upper[i] := infinite
        answers[0][i] := unknown
    SEQ i = 0 FOR n.tests
      t.used[i] := FALSE
    SEQ i = 0 FOR workers
      w.kind[i] := w.idle
    SEQ l = 0 FOR levels
      begun[l] := FALSE
    begun[0] := TRUE
    SEQ i = 0 FOR SIZE credit
      credit[i] := credit[i] >> 2
    waste := FALSE
    busy := 0
    total.nodes := 0
    step := 2
:
--}}}
