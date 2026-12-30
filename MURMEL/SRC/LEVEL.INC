-- LEVEL.INC - reads LEVELS.TXT, makes the map of a level and looks if it can be solved
-- needs PROTOCOL.INC, hostio.inc and hostio.lib

--{{{  state
VAL text.room IS 65536 :
VAL level.room IS 200 :
[text.room]BYTE text :               -- the whole file
INT text.size :
[level.room]INT level.at :           -- where the line with LEVEL begins
INT levels :
[map.size]INT map :                  -- see PROTOCOL.INC
[24]BYTE name :
INT name.size :
INT start.x, start.y :               -- cell where the ball begins
VAL stone.room IS cells :
[stone.room][4]INT stones :          -- place in the map, colour, open now, how far it should be
INT stone.count :
[map.size]INT distance :             -- steps to the goal, -1: no way
INT chance.seed :
--}}}
--{{{  what is wrong with a level
VAL l.fine   IS 0 :
VAL l.start  IS 1 :                  -- there is no @, or more than one
VAL l.none   IS 2 :                  -- no stones to open
VAL l.odd    IS 3 :                  -- a colour or ? comes up an odd number of times
VAL l.reach  IS 4 :                  -- the ball can not get to this stone
--}}}

--{{{  PROC read.levels
PROC read.levels (CHAN OF SP fs, ts, BOOL ok)
  INT32 stream :
  BYTE result :
  INT n :
  BOOL more, begin :
  SEQ
    text.size := 0
    levels := 0
    so.open (fs, ts, "levels.txt", spt.binary, spm.input, stream, result)
    ok := result = spr.ok
    IF
      ok
        SEQ
          more := TRUE
          WHILE more
            SEQ
              VAL room IS text.room - text.size :
              VAL INT part IS text.size :
              SEQ
                n := 0
                IF
                  room >= 512
                    so.read (fs, ts, stream, n, [text FROM part FOR 512])
                  TRUE
                    SKIP
              text.size := text.size + n
              more := n > 0
          so.close (fs, ts, stream, result)
          --{{{  where are the levels?
          begin := TRUE
          SEQ i = 0 FOR text.size
            SEQ
              IF
                (begin AND ((i + 5) <= text.size)) AND (levels < level.room)
                  VAL [5]BYTE word IS [text FROM i FOR 5] :
                  IF
                    ((word[0] = 'L') AND (word[1] = 'E')) AND ((word[2] = 'V') AND ((word[3] = 'E') AND (word[4] = 'L')))
                      SEQ
                        level.at[levels] := i
                        levels := levels + 1
                    TRUE
                      SKIP
                TRUE
                  SKIP
              begin := text[i] = '*n'
          --}}}
          ok := levels > 0
      TRUE
        SKIP
:
--}}}
--{{{  PROC way
PROC way (VAL INT from, direction, BOOL free)
  -- can the ball go from this place of the map to the next one? direction: 0 left 1 right
  -- 2 up 3 down, like the arms of a path. A hole is no way
  VAL step IS [-1, 1, -row, row] :
  VAL back IS [1, 0, 3, 2] :
  VAL a IS map[from] :
  VAL b IS map[from + step[direction]] :
  VAL kind IS b /\ #FF :
  SEQ
    free := ((b <> k.void) AND (kind <> k.hole)) AND (kind < k.stone)
    IF
      (kind = k.path) AND ((((b >> 8) >> back[direction]) /\ 1) = 0)
        free := FALSE
      ((a /\ #FF) = k.path) AND ((((a >> 8) >> direction) /\ 1) = 0)
        free := FALSE
      TRUE
        SKIP
:
--}}}
--{{{  PROC find.ways
PROC find.ways (VAL INT goal)
  -- distance of all cells to this one. If it is a stone: to one next to it
  VAL step IS [-1, 1, -row, row] :
  [map.size]INT queue :
  INT first, last :
  SEQ
    SEQ i = 0 FOR map.size
      distance[i] := -1
    first := 0
    last := 0
    IF
      (map[goal] /\ #FF) >= k.stone
        SEQ d = 0 FOR 4
          VAL next IS goal + step[d] :
          VAL kind IS map[next] /\ #FF :
          IF
            ((map[next] = k.void) OR (kind = k.hole)) OR (kind >= k.stone)
              SKIP
            (kind = k.path) AND ((((map[next] >> 8) >> (d >< 1)) /\ 1) = 0)
              SKIP
            TRUE
              SEQ
                distance[next] := 0
                queue[last] := next
                last := last + 1
      TRUE
        SEQ
          distance[goal] := 0
          queue[0] := goal
          last := 1
    WHILE first < last
      INT here :
      SEQ
        here := queue[first]
        first := first + 1
        SEQ d = 0 FOR 4
          VAL next IS here + step[d] :
          BOOL free :
          SEQ
            way (next, d >< 1, free)         -- from there to here, and that the ball can be there
            VAL kind IS map[next] /\ #FF :
            IF
              (NOT free) OR (distance[next] >= 0)
                SKIP
              ((map[next] = k.void) OR (kind = k.hole)) OR (kind >= k.stone)
                SKIP
              TRUE
                SEQ
                  distance[next] := distance[here] + 1
                  queue[last] := next
                  last := last + 1
:
--}}}
--{{{  PROC make.level
PROC make.level (VAL INT number, INT wrong, wrong.x, wrong.y)
  -- map, stones and start of this level. If something is wrong it can be played nevertheless
  INT at, x, y, starts, some :
  [stone.room]INT asked :            -- the stones with ?
  [colours]INT count :
  BOOL going :
  --{{{  PROC skip.line
  PROC skip.line ()
    BOOL more :
    SEQ
      more := at < text.size
      WHILE more
        SEQ
          more := text[at] <> '*n'
          at := at + 1
          more := more AND (at < text.size)
  :
  --}}}
  --{{{  PROC put
  PROC put (VAL INT place, VAL BYTE c)
    --{{{  PROC stone
    PROC stone (VAL INT colour)
      SEQ
        stones[stone.count][0] := place
        stones[stone.count][1] := colour
        stones[stone.count][2] := 0
        stones[stone.count][3] := 0
        stone.count := stone.count + 1
        map[place] := k.pair \/ (colour << 8)
    :
    --}}}
    CASE c
      ' '
        map[place] := k.void
      '#'
        map[place] := k.wall
      'o', 'O', '0'
        map[place] := k.hole
      '**'
        map[place] := k.bump
      '%'
        map[place] := k.ice
      ':'
        map[place] := k.thin
      '-'
        map[place] := k.path \/ (3 << 8)
      '|'
        map[place] := k.path \/ (12 << 8)
      '+'
        map[place] := k.path                 -- the arms follow later
      '<'
        map[place] := k.slope
      '>'
        map[place] := k.slope \/ (1 << 8)
      '^'
        map[place] := k.slope \/ (2 << 8)
      'v', 'V'
        map[place] := k.slope \/ (3 << 8)
      '@'
        SEQ
          starts := starts + 1
          map[place] := k.floor
          start.x := (place \ row) - 1
          start.y := (place / row) - 1
      '?'
        SEQ
          asked[some] := stone.count
          some := some + 1
          stone (0)
      ELSE
        VAL n IS (INT c) - (INT 'A') :
        IF
          (n >= 0) AND (n < colours)
            SEQ
              count[n] := count[n] + 1
              stone (n)
          TRUE
            map[place] := k.floor
  :
  --}}}
  SEQ
    SEQ i = 0 FOR map.size
      map[i] := k.void
    SEQ i = 0 FOR colours
      count[i] := 0
    stone.count := 0
    starts := 0
    some := 0
    start.x := 1
    start.y := 1
    wrong := l.fine
    wrong.x := 0
    wrong.y := 0
    --{{{  name
    at := level.at[number] + 5
    name.size := 0
    going := TRUE
    WHILE going
      SEQ
        IF
          (at >= text.size) OR ((text[at] = '*n') OR (text[at] = '*c'))
            going := FALSE
          ((text[at] = ' ') AND (name.size = 0)) OR (name.size = (SIZE name))
            at := at + 1
          TRUE
            SEQ
              name[name.size] := text[at]
              name.size := name.size + 1
              at := at + 1
    skip.line ()
    --}}}
    --{{{  lines
    y := 0
    going := TRUE
    WHILE going
      IF
        (at >= text.size) OR (y >= field.y)
          going := FALSE
        text[at] = ';'
          skip.line ()
        (number < (levels - 1)) AND (at = level.at[number + 1])
          going := FALSE
        TRUE
          BOOL inside :
          SEQ
            x := 0
            inside := TRUE
            WHILE inside
              IF
                ((at >= text.size) OR (x >= field.x)) OR ((text[at] = '*n') OR (text[at] = '*c'))
                  inside := FALSE
                TRUE
                  SEQ
                    put (((y + 1) * row) + (x + 1), text[at])
                    x := x + 1
                    at := at + 1
            skip.line ()
            y := y + 1
    --}}}
    --{{{  a crossing has an arm to each neighbour that is not nothing
    SEQ i = row FOR row * field.y
      IF
        map[i] = k.path
          VAL step IS [-1, 1, -row, row] :
          VAL back IS [2, 1, 8, 4] :
          INT arms :
          SEQ
            arms := 0
            SEQ d = 0 FOR 4
              VAL next IS map[i + step[d]] :
              IF
                next = k.path                -- another crossing
                  arms := arms \/ (1 << d)
                (next /\ #FF) = k.void
                  SKIP
                ((next /\ #FF) = k.path) AND (((next >> 8) /\ back[d]) = 0)
                  SKIP
                TRUE
                  arms := arms \/ (1 << d)
            map[i] := k.path \/ (arms << 8)
        TRUE
          SKIP
    --}}}
    --{{{  deal the colours
    SEQ k = 0 FOR some
      VAL i IS (some - 1) - k :
      INT j, t :
      SEQ
        chance.seed := (chance.seed TIMES 1664525) PLUS 1013904223
        j := (chance.seed >> 12) \ (i + 1)
        t := asked[i]
        asked[i] := asked[j]
        asked[j] := t
    SEQ i = 0 FOR some
      VAL s IS asked[i] :
      VAL colour IS (i / 2) \ colours :
      SEQ
        stones[s][1] := colour
        map[stones[s][0]] := k.pair \/ (colour << 8)
    --}}}
    --{{{  is everything all right?
    IF
      starts <> 1
        wrong := l.start
      stone.count = 0
        wrong := l.none
      (some /\ 1) = 1
        wrong := l.odd
      TRUE
        SEQ
          SEQ i = 0 FOR colours
            IF
              (count[i] /\ 1) = 1
                wrong := l.odd
              TRUE
                SKIP
          IF
            wrong <> l.fine
              SKIP
            TRUE
              VAL step IS [-1, 1, -row, row] :
              SEQ
                find.ways (((start.y + 1) * row) + (start.x + 1))
                SEQ i = 0 FOR stone.count
                  VAL place IS stones[i][0] :
                  BOOL touched :
                  SEQ
                    touched := FALSE
                    SEQ d = 0 FOR 4
                      touched := touched OR (distance[place + step[d]] >= 0)
                    IF
                      touched OR (wrong <> l.fine)
                        SKIP
                      TRUE
                        SEQ
                          wrong := l.reach
                          wrong.x := place \ row
                          wrong.y := place / row
    --}}}
:
--}}}
