-- KEEPER.INC - the zoo as the root sees it: pens, visitors, money, days. Needs all the others
--
-- The root never knows what an animal thinks. It gets a short report from each pen and the
-- part of the picture that has changed, nothing else.

--{{{  numbers to play with
VAL second     IS 15625 :            -- ticks
VAL day.time   IS 90 * 1000 :        -- milliseconds
VAL start.bits IS 120 :
VAL start.animals IS 4 :
VAL cost       IS [2, 1, 1, 0, 0, 10] :      -- of the tools, the last one is a reset
VAL enough IS 45 :                   -- the visitors like a mood above that
--}}}
--{{{  names
VAL name.size IS 6 :
VAL names IS ["LINKY ", "OCCI  ", "PARI  ", "SEQI  ", "ALTI  ", "BYTI  ", "RAMSI ", "INMO  ", "PORTI ",
              "SKIPPY", "TIMER ", "WORMY ", "QUADRO", "BOOTI ", "CHANNY", "FLOPSI", "VECTOR", "BITTE ",
              "NIBBLE", "STOPPY", "HEXE  ", "MOVE  ", "CASEY ", "TRAMPI", "LOOPY ", "REPLI ", "FOLDI "] :
VAL kind.size IS 9 :
VAL kind.names IS ["LION     ", "ELEPHANT ", "PENGUIN  ", "FLAMINGO ", "CROCODILE", "GIRAFFE  ", "MONKEY   ",
                   "PANDA    ", "WORM     "] :
VAL all.kinds IS SIZE kind.names :
--}}}
INT random :
--{{{  PROC dice
PROC dice (INT n, VAL INT below)
  SEQ
    random := (random TIMES 1103515245) PLUS 12345
    n := ((random >> 16) /\ #7FFF) \ below
:
--}}}
[pen.y][pen.x]BYTE work :             -- PICTURES.OCC paints here
--{{{  PROC clamp
PROC clamp (INT value, VAL INT low, high)
  IF
    value < low
      value := low
    value > high
      value := high
    TRUE
      SKIP
:
--}}}
--{{{  the zoo
[tb.max][2]INT place :               -- column and row of each transputer, 0 is the root
[rows][cols]INT pen.at :             -- worker in this place
INT pens :                           -- workers that have a place
[tb.max][4]INT neighbour :           -- worker behind the gate on this side, -1: none
[tb.max]BOOL owned :
[tb.max]INT kind.of :
[tb.max]INT load :                   -- animals that are here, or on the way
[tb.max]INT here :                   -- in which pen is the animal of this worker?
[tb.max]BOOL going.home :
[tb.max][done.words]INT status :
[tb.max]INT help.at :                -- milliseconds: the auto keeper was just here
[tb.max]BOOL busy :                  -- was asked to paint and has not answered yet
INT animals :
--}}}
--{{{  visitors
VAL v.walk IS 0 :
VAL v.look IS 1 :
[most.visitors]BOOL v.on :
[most.visitors]INT v.x, v.row, v.dir, v.kind, v.state, v.left, v.stops, v.last, v.coin :
INT v.next :                         -- milliseconds until the next one comes
--}}}
--{{{  text at the bottom
VAL text.x IS 236 :
VAL big.letters IS 33 :
VAL small.letters IS 66 :
[big.letters]BYTE big.now, big.old :
[2][small.letters]BYTE small.now, small.old :
[small.letters]BYTE story :          -- the latest news
INT story.left :
INT at :                             -- where the next letter goes
[80]BYTE buffer :
--}}}

--{{{  PROC put
PROC put (VAL []BYTE string)
  -- into the text buffer, two spaces at the end of a name are left out
  SEQ i = 0 FOR SIZE string
    IF
      at < (SIZE buffer)
        SEQ
          buffer[at] := string[i]
          at := at + 1
      TRUE
        SKIP
:
--}}}
--{{{  PROC put.name
PROC put.name (VAL []BYTE string)
  SEQ i = 0 FOR SIZE string
    IF
      string[i] = ' '
        SKIP
      TRUE
        put ([string FROM i FOR 1])
:
--}}}
--{{{  PROC put.int
PROC put.int (VAL INT value)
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
--{{{  PROC clear.text
PROC clear.text ()
  SEQ
    at := 0
    SEQ i = 0 FOR SIZE buffer
      buffer[i] := ' '
:
--}}}
--{{{  PROC tell.story
PROC tell.story ()
  -- the text buffer becomes the latest news
  SEQ
    story := [buffer FROM 0 FOR small.letters]
    story.left := 7000
:
--}}}

--{{{  PROC way.home
PROC way.home (VAL INT from, to, INT side)
  -- through which gate begins the shortest way? -1: there is none. The search begins at the end
  [tb.max]INT far, queue :
  INT first, last :
  SEQ
    side := -1
    SEQ i = 0 FOR pens
      far[i] := -1
    far[to] := 0
    queue[0] := to
    first := 0
    last := 1
    WHILE first < last
      INT w :
      SEQ
        w := queue[first]
        SEQ s = 0 FOR 4
          VAL n IS neighbour[w][s] :
          IF
            n < 0
              SKIP
            (far[n] >= 0) OR (NOT owned[n])
              SKIP
            TRUE
              SEQ
                far[n] := far[w] + 1
                queue[last] := n
                last := last + 1
        first := first + 1
    IF
      far[from] <= 0
        SKIP
      TRUE
        SEQ s = 0 FOR 4
          VAL n IS neighbour[from][s] :
          IF
            n < 0
              SKIP
            far[n] = (far[from] - 1)
              side := s
            TRUE
              SKIP
:
--}}}

--{{{  painting that only the root does
--{{{  PROC copy.pen
PROC copy.pen (VAL INT x, y)
  -- from work into the picture
  SEQ j = 0 FOR pen.y
    [picture[y + j] FROM x FOR pen.x] := work[j]
:
--}}}
--{{{  PROC paint.looks
PROC paint.looks ()
  --{{{  PROC keep
  PROC keep (VAL INT number, VAL BOOL flip)
    SEQ j = 0 FOR look.y
      SEQ i = 0 FOR look.x
        INT from :
        BYTE dot :
        SEQ
          from := i
          IF
            flip
              from := (look.x - 1) - i
            TRUE
              SKIP
          dot := work[j][from]
          IF
            ((INT dot) >> 4) = c.plum
              IF
                ((INT dot) /\ 15) < 8        -- a part of the outline
                  look[number][j][i] := BYTE ((c.grey << 4) \/ 3)
                TRUE
                  look[number][j][i] := BYTE ui.nothing
            TRUE
              look[number][j][i] := dot
  :
  --}}}
  SEQ
    SEQ k = 0 FOR kinds
      SEQ step = 0 FOR 2
        SEQ
          pictures (pic.visitor + ((k * 2) + step), 0, work)
          keep ((k * 4) + step, FALSE)
          keep ((k * 4) + (step + 2), TRUE)
    pictures (pic.coin, 0, work)
    keep (look.coin, FALSE)
    pictures (pic.cloud, 0, work)
    keep (look.cloud, FALSE)
:
--}}}
--{{{  PROC paint.zoo
PROC paint.zoo ()
  -- paths, gates, and the places without a worker
  INT n, k :
  BOOL lawn :
  SEQ
    lawn := FALSE
    --{{{  paving stones: one line is made, then moved a bit for each line of the screen
    [2][wide + 64]BYTE stones :
    SEQ
      random := 4711
      SEQ x = 0 FOR wide + 64
        SEQ
          dice (n, 9)
          k := 10
          IF
            n = 0
              k := 9
            n = 8
              k := 11
            TRUE
              SKIP
          stones[0][x] := BYTE ((c.path << 4) \/ (k - 2))
          IF
            (x \ 22) = 0
              k := k - 2
            TRUE
              SKIP
          stones[1][x] := BYTE ((c.path << 4) \/ k)
      SEQ y = 0 FOR bar.y
        VAL j IS y \ 9 :
        VAL move IS ((((y / 9) * 11) \ 22) + (22 * ((y * 7) \ 3))) \ 64 :
        picture[y] := [stones[INT (j <> 7)] FROM move FOR wide]
    --}}}
    SEQ r = 0 FOR rows
      SEQ c = 0 FOR cols
        VAL x IS (c * cell.x) + 3 :
        VAL y IS (r * cell.y) + 3 :
        SEQ
          --{{{  a dark edge around each pen
          SEQ j = y - 1 FOR pen.y + 2
            SEQ i = x - 1 FOR pen.x + 2
              picture[j][i] := BYTE ((c.wood << 4) \/ 4)
          --}}}
          CASE pen.at[r][c]
            hut
              SEQ
                pictures (style.hut, 5, work)
                lawn := FALSE
                copy.pen (x, y)
                SEQ j = 0 FOR 7
                  SEQ
                    text.line (picture[(y + 24) + j], x + 46, j, "ROOT", 1, ui.white)
                    text.line (picture[(y + 24) + j], x + 22, j, "ZOO", 1, ui.white)
            nobody
              SEQ
                IF
                  lawn
                    SKIP
                  TRUE
                    pictures (style.none, 3, work)
                lawn := TRUE                 -- all look the same
                copy.pen (x, y)
            ELSE
              SKIP
    --{{{  gates: a golden plank wherever there is a real wire
    SEQ w = 0 FOR pens
      VAL x IS (place[w + 1][0] * cell.x) + 3 :
      VAL y IS (place[w + 1][1] * cell.y) + 3 :
      SEQ
        IF
          neighbour[w][s.right] >= 0
            SEQ j = y + 60 FOR 20
              SEQ i = 0 FOR 3
                picture[j][(x + pen.x) + i] := BYTE ((c.gold << 4) \/ (12 - ((j /\ 3) * 2)))
          TRUE
            SKIP
        IF
          neighbour[w][s.down] >= 0
            SEQ j = y + pen.y FOR cell.y - pen.y
              SEQ i = 0 FOR 16
                VAL p IS ((x + (pen.x / 2)) - 8) + i :
                IF
                  (i = 0) OR (i = 15)
                    picture[j][p] := BYTE ((c.wood << 4) \/ 5)
                  TRUE
                    picture[j][p] := BYTE ((c.gold << 4) \/ (11 - (((j - y) /\ 3) * 2)))
          TRUE
            SKIP
    --}}}
    mark (0, 0, wide, bar.y)
:
--}}}
--{{{  PROC paint.tools
VAL tool.x IS 45 :
VAL tool.size IS 40 :
PROC paint.tools (VAL INT chosen)
  -- the five buttons
  SEQ t = 0 FOR tools
    VAL x IS 5 + (t * tool.x) :
    VAL y IS bar.y + 4 :
    SEQ
      pictures (pic.tool + t, 0, work)
      SEQ j = 0 FOR 7
        text.line (work[31 + j], 3, j, [BYTE ((INT '1') + t)], 1, ui.white)
      SEQ j = 0 FOR tool.size
        SEQ
          [picture[y + j] FROM x FOR tool.size] := [work[j] FROM 0 FOR tool.size]
          IF
            t = chosen
              IF
                (j < 2) OR (j >= (tool.size - 2))
                  SEQ i = 0 FOR tool.size
                    picture[y + j][x + i] := BYTE ui.gold
                TRUE
                  SEQ i = 0 FOR 2
                    SEQ
                      picture[y + j][x + i] := BYTE ui.gold
                      picture[y + j][((x + tool.size) - 1) - i] := BYTE ui.gold
            TRUE
              SKIP
      mark (x, y, tool.size, tool.size)
:
--}}}
--}}}

--{{{  PROC game
PROC game (CHAN OF BOOL more, CHAN OF UP ready, CHAN OF DOWN orders, CHAN OF BOOL posted,
           VAL [][n.size]INT net, VAL BOOL mouse, CHAN OF FRAME frames, CHAN OF EVENTS events)
  --{{{  state
  TIMER clock :
  INT now, last, dt, clock.ms :
  BOOL running, asked, outstanding, fresh :
  BOOL help, demo, show.speed, over, won :
  INT money, day, day.left, income, guests, best, stars, bad.luck :
  INT tool, last.key, last.buttons, buttons, flush.count, demo.wait, over.left :
  INT old.x, old.y, old.kind :
  INT pause, turn, counted, count.at, rate :
  INT light, light.wish, light.at :  -- 0 night .. 8 day, colours are sent bit by bit
  [sprites]INT was.x, was.y, was.look :
  [most.up]BYTE in.bytes :
  --}}}
  VAL menu.lines IS ["GO ON             ESC", "NEW ZOO              ", "HOW TO PLAY         H",
                     "AUTO KEEPER         D", "SOUND               S", "MUSIC               M", "QUIT                 "] :
  VAL menu.codes IS [0, 0, #23, #20, #1F, #32, 0] :              -- scan codes

  --{{{  PROC tell
  PROC tell (VAL []INT words)
    orders ! (SIZE words)::words
  :
  --}}}
  --{{{  PROC tell.wires
  PROC tell.wires ()
    -- gates are open between pens that are not crates any more
    [1 + (4 * tb.max)]INT words :
    SEQ
      SEQ i = 0 FOR SIZE words
        words[i] := 0
      words[0] := d.wires
      SEQ w = 0 FOR pens
        SEQ s = 0 FOR 4
          IF
            neighbour[w][s] < 0
              SKIP
            owned[neighbour[w][s]]
              words[(1 + (w * 4)) + s] := 1
            TRUE
              SKIP
      tell (words)
  :
  --}}}
  --{{{  PROC buy
  PROC buy (VAL INT w)
    -- the crate opens
    SEQ
      owned[w] := TRUE
      kind.of[w] := animals \ all.kinds
      animals := animals + 1
      load[w] := 1
      here[w] := w
      going.home[w] := FALSE
      tell ([d.new, w, kind.of[w]])
      clear.text ()
      put ("WELCOME ")
      put.name (names[w \ (SIZE names)])
      put (" THE ")
      put.name (kind.names[kind.of[w]])
      put ("!")
      tell.story ()
  :
  --}}}
  --{{{  INT FUNCTION price
  INT FUNCTION price ()
    VALOF
      SKIP
      RESULT 22 + (animals * 8)
  :
  --}}}
  --{{{  PROC pay
  PROC pay (VAL INT bits)
    SEQ
      money := money - bits
      IF
        money < 0
          money := 0                 -- nobody starves because the zoo is poor
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC send.home
  PROC send.home (VAL INT who)
    INT side :
    SEQ
      way.home (here[who], who, side)
      IF
        side >= 0
          SEQ
            going.home[who] := TRUE
            tell ([d.go, here[who], who, side])
        TRUE
          SKIP
  :
  --}}}
  --{{{  BOOL FUNCTION alone
  BOOL FUNCTION alone (VAL INT w)
    -- are all the neighbours crates?
    BOOL result :
    VALOF
      SEQ
        result := TRUE
        SEQ s = 0 FOR 4
          IF
            neighbour[w][s] < 0
              SKIP
            owned[neighbour[w][s]]
              result := FALSE
            TRUE
              SKIP
      RESULT result
  :
  --}}}
  --{{{  PROC new.zoo
  PROC new.zoo ()
    INT n, w, tries :
    SEQ
      tell ([d.clear])
      animals := 0
      SEQ i = 0 FOR tb.max
        SEQ
          owned[i] := FALSE
          kind.of[i] := 0
          load[i] := 0
          here[i] := i
          help.at[i] := 0
          going.home[i] := FALSE
          SEQ k = 0 FOR done.words
            status[i][k] := 0
      SEQ i = 0 FOR most.visitors
        v.on[i] := FALSE
      SEQ i = 0 FOR sprites
        sprite.look[i] := -1
      v.next := 1500
      money := start.bits
      day := 1
      day.left := day.time
      income := 0
      guests := 0
      bad.luck := 0
      stars := 40
      best := 0
      over := FALSE
      won := FALSE
      light.wish := 8
      clock ? random
      random := random \/ 1
      --{{{  the first animals, somewhere
      n := start.animals
      IF
        n > pens
          n := pens
        TRUE
          SKIP
      WHILE animals < n
        SEQ
          --{{{  side by side, so they can visit each other
          tries := 0
          dice (w, pens)
          WHILE owned[w] OR ((animals > 0) AND ((tries < 200) AND alone (w)))
            SEQ
              dice (w, pens)
              tries := tries + 1
          --}}}
          buy (w)
      tell.wires ()
      --}}}
      clear.text ()
      put ("GOOD MORNING, KEEPER. THE CRATES ARE FOR SALE, JUST CLICK")
      tell.story ()
  :
  --}}}
  --{{{  PROC use
  PROC use (VAL INT w, what, x, y)
    -- a click into a pen
    SEQ
      IF
        NOT owned[w]
          --{{{  buy it
          IF
            money >= price ()
              SEQ
                pay (price ())
                buy (w)
                tell.wires ()
                voice (kind.of[w])
                klong (12, 48)
            TRUE
              SEQ
                clear.text ()
                put ("THIS CRATE COSTS ")
                put.int (price ())
                put (" BITS")
                tell.story ()
                klong (6, 36)
          --}}}
        (status[w][0] = 0) AND ((here[w] <> w) AND (what < t.broom))
          SEQ
            klong (3, 36)
            clear.text ()
            put ("NOBODY IS HERE. THE WHISTLE CALLS ")
            put.name (names[w \ (SIZE names)])
            put (" HOME")
            tell.story ()
        what = t.home
          SEQ
            tone (9, 9000, 3)
            SEQ i = 0 FOR pens
              IF
                (NOT owned[i]) OR (here[i] = i)
                  SKIP
                (i = w) OR (here[i] = w)
                  send.home (i)
                TRUE
                  SKIP
        TRUE
          BOOL halted :
          SEQ
            halted := FALSE
            SEQ i = 0 FOR status[w][0]
              IF
                status[w][7 + (i * 6)] = st.error
                  halted := TRUE
                TRUE
                  SKIP
            IF
              halted
                SEQ
                  pay (cost[t.reset])
                  tell ([d.tool, w, t.reset, x, y])
                  ding (2)
                  clear.text ()
                  put ("RESET. IT WORKS AGAIN, AS ALWAYS")
                  tell.story ()
                  SEQ i = 0 FOR status[w][0]
                    status[w][7 + (i * 6)] := 0
              TRUE
                SEQ
                  pay (cost[what])
                  tell ([d.tool, w, what, x, y])
                  CASE what
                    t.cool
                      whoosh ()
                    t.play
                      klong (9, 60)
                    t.broom
                      whoosh ()
                    ELSE
                      klong (8, 52)
  :
  --}}}
  --{{{  PROC take
  PROC take (VAL INT kind, w, size)
    -- something from a worker
    IF
      kind = u.done
        --{{{  a report
        VAL [done.words * 4]BYTE bytes IS [in.bytes FROM 0 FOR done.words * 4] :
        VAL [done.words]INT words RETYPES bytes :
        SEQ
          busy[w] := FALSE
          status[w] := words
          IF
            (words[2] /\ e.eat) <> 0
              klong (5, 44)
            (words[2] /\ e.kick) <> 0
              klong (10, 64)
            TRUE
              SKIP
          IF
            (words[2] /\ e.halt) <> 0
              SEQ
                tone (30, 2200, -3)
                clear.text ()
                put ("ERROR FLAG IN PEN ")
                put.int (w + 1)
                put ("! CLICK FOR A RESET")
                tell.story ()
                bad.luck := bad.luck + 1
            TRUE
              SKIP
          SEQ i = 0 FOR words[0]
            VAL who IS words[3 + (i * 6)] :
            IF
              (words[7 + (i * 6)] = st.home) AND ((here[who] = w) AND (NOT going.home[who]))
                send.home (who)
              TRUE
                SKIP
        --}}}
      kind = u.leave
        --{{{  somebody goes through a gate
        VAL [a.size * 4]BYTE bytes IS [in.bytes FROM 0 FOR a.size * 4] :
        VAL [a.size]INT a RETYPES bytes :
        VAL who IS a[a.who] :
        VAL side IS a[a.side] :
        VAL to IS neighbour[w][side] :
        [3 + a.size]INT words :
        BOOL room :
        SEQ
          room := FALSE
          IF
            to < 0
              SKIP
            owned[to]
              room := load[to] < most.animals
            TRUE
              SKIP
          words[0] := d.arrive
          [words FROM 3 FOR a.size] := a
          IF
            room
              SEQ
                words[1] := to
                words[2] := [s.right, s.left, s.down, s.up][side]
                load[w] := load[w] - 1
                load[to] := load[to] + 1
                here[who] := to
                clear.text ()
                put.name (names[who \ (SIZE names)])
                IF
                  to = who
                    put (" IS HOME AGAIN")
                  going.home[who]
                    put (" IS ON THE WAY HOME")
                  TRUE
                    SEQ
                      put (" IS BORED AND TAKES LINK TO ")
                      put.name (names[to \ (SIZE names)])
                tell.story ()
                tone (6, 4000, 5)
            TRUE
              SEQ                            -- no room, back again
                words[1] := w
                words[2] := side
          tell (words)
          IF
            (NOT room) OR (here[who] = who)
              going.home[who] := FALSE
            going.home[who]
              send.home (who)
            TRUE
              SKIP
        --}}}
      TRUE
        --{{{  a part of the picture
        VAL px IS kind /\ #FF :
        VAL py IS (kind >> 8) /\ #FF :
        VAL w0 IS kind >> 16 :
        VAL h IS size / w0 :
        VAL x IS ((place[w + 1][0] * cell.x) + 3) + px :
        VAL y IS ((place[w + 1][1] * cell.y) + 3) + py :
        SEQ
          SEQ j = 0 FOR h
            [picture[y + j] FROM x FOR w0] := [in.bytes FROM j * w0 FOR w0]
          send.area (x, y, x + w0, y + h)
        --}}}
  :
  --}}}
  --{{{  PROC list.sprites
  PROC list.sprites ()
    -- for compose
    SEQ
      SEQ r = 0 FOR rows
        in.rows[r] := 0
      SEQ i = 0 FOR sprites
        IF
          sprite.look[i] < 0
            SKIP
          TRUE
            VAL r IS v.row[i / 2] :
            INT n :
            SEQ
              n := in.rows[r]
              in.row[r][n] := i
              in.rows[r] := n + 1
  :
  --}}}
  --{{{  PROC move.visitors
  PROC move.visitors ()
    INT n, k, mood :
    SEQ
      --{{{  a new one?
      v.next := v.next - dt
      IF
        ((v.next <= 0) AND (NOT over)) AND (light.wish = 8)
          INT free :
          SEQ
            free := -1
            SEQ i = 0 FOR most.visitors
              IF
                v.on[i]
                  SKIP
                TRUE
                  free := i
            v.next := 4000 / (1 + ((animals * stars) / 200))
            clamp (v.next, 900, 4000)
            IF
              free < 0
                SKIP
              TRUE
                SEQ
                  v.on[free] := TRUE
                  --{{{  they know where the animals are
                  k := 0
                  dice (n, pens)
                  WHILE (NOT owned[n]) AND (k < pens)
                    SEQ
                      n := (n + 1) \ pens
                      k := k + 1
                  v.row[free] := place[n + 1][1]
                  --}}}
                  dice (n, 2)
                  v.dir[free] := (n * 2) - 1
                  v.x[free] := ((1 - n) * ((wide + 10) * 16)) - (n * (look.x * 16))
                  dice (n, kinds)
                  v.kind[free] := n
                  v.state[free] := v.walk
                  v.stops[free] := 3
                  v.last[free] := -1
                  v.left[free] := 0
                  v.coin[free] := 0
                  guests := guests + 1
        TRUE
          SKIP
      --}}}
      SEQ i = 0 FOR most.visitors
        VAL s IS i * 2 :
        IF
          NOT v.on[i]
            SEQ
              sprite.look[s] := -1
              sprite.look[s + 1] := -1
          TRUE
            SEQ
              CASE v.state[i]
                v.walk
                  --{{{  on the path. In front of an animal it may stop
                  SEQ
                    n := (dt * 32) / 62              -- 32 pixels per second
                    IF
                      over
                        n := n * 3
                      TRUE
                        SKIP
                    v.x[i] := v.x[i] + (n * v.dir[i])
                    k := (v.x[i] / 16) + (look.x / 2)
                    IF
                      (k < (-20)) OR (k > (wide + 25))
                        v.on[i] := FALSE
                      ((k < 0) OR (k >= (cols * cell.x))) OR ((v.stops[i] = 0) OR over)
                        SKIP
                      TRUE
                        VAL c IS k / cell.x :
                        VAL off IS (k \ cell.x) - ((i * 11) \ 50) :
                        IF
                          (c <> v.last[i]) AND ((off > 18) AND (off < 40))
                            SEQ
                              v.last[i] := c
                              IF
                                pen.at[v.row[i]][c] < 0
                                  SKIP
                                status[pen.at[v.row[i]][c]][0] = 0
                                  SKIP
                                TRUE
                                  SEQ
                                    v.state[i] := v.look
                                    v.left[i] := 2600
                                    v.stops[i] := v.stops[i] - 1
                          TRUE
                            SKIP
                  --}}}
                v.look
                  --{{{  it looks. Then it pays for what it has seen
                  SEQ
                    v.left[i] := v.left[i] - dt
                    IF
                      v.left[i] > 0
                        SKIP
                      TRUE
                        VAL w IS pen.at[v.row[i]][v.last[i]] :
                        SEQ
                          v.state[i] := v.walk
                          mood := 0
                          SEQ q = 0 FOR status[w][0]
                            IF
                              status[w][8 + (q * 6)] > mood
                                mood := status[w][8 + (q * 6)]
                              TRUE
                                SKIP
                          IF
                            mood >= 75
                              n := 5
                            mood >= enough
                              n := 3
                            mood >= 20
                              n := 1
                            TRUE
                              n := 0
                          IF
                            n > 1
                              v.coin[i] := 1200
                            TRUE
                              v.coin[i] := -1200
                          IF
                            n = 5
                              ding (1)
                            TRUE
                              SKIP
                          money := money + n
                          income := income + n
                  --}}}
              --{{{  sprites
              sprite.x[s] := v.x[i] / 16
              sprite.y[s] := (v.row[i] * cell.y) + ((cell.y - look.y) + 1)
              IF
                NOT v.on[i]
                  sprite.look[s] := -1
                TRUE
                  INT l :
                  SEQ
                    l := v.kind[i] * 4
                    IF
                      v.state[i] = v.walk
                        l := l + (((v.x[i] / 64) + 1000) /\ 1)
                      TRUE
                        SKIP
                    IF
                      v.dir[i] < 0
                        l := l + 2
                      TRUE
                        SKIP
                    sprite.look[s] := l
              IF
                v.coin[i] = 0
                  sprite.look[s + 1] := -1
                v.coin[i] > 0
                  SEQ
                    sprite.look[s + 1] := look.coin
                    v.coin[i] := v.coin[i] - dt
                    IF
                      v.coin[i] < 0
                        v.coin[i] := 0
                      TRUE
                        SKIP
                TRUE
                  SEQ
                    sprite.look[s + 1] := look.cloud
                    v.coin[i] := v.coin[i] + dt
                    IF
                      v.coin[i] > 0
                        v.coin[i] := 0
                      TRUE
                        SKIP
              IF
                v.on[i]
                  SKIP
                TRUE
                  sprite.look[s + 1] := -1
              k := v.coin[i]
              IF
                k < 0
                  k := -k
                TRUE
                  SKIP
              sprite.x[s + 1] := sprite.x[s]
              sprite.y[s + 1] := (sprite.y[s] - 20) - ((1200 - k) / 200)
              --}}}
      list.sprites ()
  :
  --}}}
  --{{{  PROC send.sprites
  PROC send.sprites ()
    -- a third of them with each frame: old place and new place together
    INT x0, y0, x1, y1 :
    SEQ i = 0 FOR sprites
      IF
        ((i / 2) \ 3) <> turn
          SKIP
        ((sprite.look[i] = was.look[i]) AND (sprite.x[i] = was.x[i])) AND (sprite.y[i] = was.y[i])
          SKIP
        TRUE
          SEQ
            x0 := 9999
            y0 := 9999
            x1 := 0
            y1 := 0
            IF
              was.look[i] >= 0
                SEQ
                  x0 := was.x[i]
                  y0 := was.y[i]
                  x1 := x0 + look.x
                  y1 := y0 + look.y
              TRUE
                SKIP
            IF
              sprite.look[i] >= 0
                SEQ
                  IF
                    (x0 < 9999) AND (((sprite.x[i] - x0) > 30) OR ((x0 - sprite.x[i]) > 30))
                      SEQ
                        send.area (x0, y0, x1, y1)
                        x0 := 9999
                        y0 := 9999
                        x1 := 0
                        y1 := 0
                    TRUE
                      SKIP
                  IF
                    sprite.x[i] < x0
                      x0 := sprite.x[i]
                    TRUE
                      SKIP
                  IF
                    sprite.y[i] < y0
                      y0 := sprite.y[i]
                    TRUE
                      SKIP
                  IF
                    (sprite.x[i] + look.x) > x1
                      x1 := sprite.x[i] + look.x
                    TRUE
                      SKIP
                  IF
                    (sprite.y[i] + look.y) > y1
                      y1 := sprite.y[i] + look.y
                    TRUE
                      SKIP
              TRUE
                SKIP
            IF
              x0 < x1
                send.area (x0, y0, x1, y1)
              TRUE
                SKIP
            was.look[i] := sprite.look[i]
            was.x[i] := sprite.x[i]
            was.y[i] := sprite.y[i]
  :
  --}}}
  --{{{  PROC add.light
  PROC add.light ()
    -- 32 colours with each frame, until all have the brightness that is wanted. The night is
    -- blue. The colours of the menu (shade 0) stay as they are
    IF
      light = light.wish
        SKIP
      TRUE
        INT to :
        SEQ
          to := light + (1 - (2 * (INT (light > light.wish))))
          add.port (4, #3C8, light.at)
          SEQ i = light.at FOR 32
            VAL p IS palette[i] :
            INT r, g, b :
            SEQ
              r := p >> 16
              g := (p >> 8) /\ #FF
              b := p /\ #FF
              IF
                (i /\ 15) = 0
                  SKIP
                TRUE
                  SEQ
                    r := (r * (to + 3)) / 11
                    g := (g * (to + 4)) / 12
                    b := (b * (to + 8)) / 16
              add.port (4, #3C9, r)
              add.port (4, #3C9, g)
              add.port (4, #3C9, b)
          light.at := light.at + 32
          IF
            light.at = 256
              SEQ
                light.at := 0
                light := to
            TRUE
              SKIP
  :
  --}}}
  --{{{  panels
  --{{{  PROC look.menu
  PROC look.menu ()
    -- the boxes as they are now
    SEQ
      tb.menu.set (3, demo)
      IF
        tb.card
          SEQ
            tb.menu.set (4, sound)
            tb.menu.set (5, music)
        TRUE
          SKIP
      renew.menu ()
  :
  --}}}
  --{{{  PROC open.menu
  PROC open.menu ()
    SEQ
      show.panel (0)
      tb.menu.start ("TRANSPUTER ZOO", ui.panel, ui.white, ui.gold)
      SEQ i = 0 FOR SIZE menu.lines
        tb.menu.add (menu.lines[i], menu.codes[i], tb.menu.plain)
      IF
        tb.card
          SKIP
        TRUE
          SEQ
            tb.menu.write (4, 0, "NO SOUND CARD        ")
            tb.menu.write (5, 0, "SO NO MUSIC          ")
      tb.menu.open (wide, bar.y, 2, 13)
      menu := TRUE
      look.menu ()
  :
  --}}}
  --{{{  PROC draw.help
  PROC draw.help ()
    VAL lines IS ["EVERY ANIMAL IS A REAL TRANSPUTER OF YOUR BOX.    ",
                  "IT CALCULATES ITS OWN LIFE AND PAINTS ITSELF.     ",
                  "                                                  ",
                  "1  BISCUIT  A SMALL MEMORY IS SOON HUNGRY         ",
                  "2  WATER    A FAST CLOCK GETS HOT                 ",
                  "3  BALL     AGAINST BOREDOM                       ",
                  "4  BROOM    WHAT GOES IN COMES OUT                ",
                  "5  WHISTLE  VISITING FRIENDS GO HOME              ",
                  "                                                  ",
                  "THE BUBBLE SHOWS THE WISH. CLICK INTO THE PEN.    ",
                  "WHO IS BORED WALKS THROUGH A REAL LINK TO THE NEXT",
                  "TRANSPUTER. A GOLDEN GATE IS A REAL WIRE.         ",
                  "                                                  ",
                  "HAPPY ANIMALS MAKE HAPPY VISITORS, AND THEY PAY.  ",
                  "BUY A CRATE WITH A CLICK. RED LED: RESET NEEDED.  "] :
    SEQ
      clear.panel (panel.y)
      panel.text (12, "HOW TO PLAY", 2, ui.gold)
      SEQ i = 0 FOR SIZE lines
        VAL ink IS [ui.white, ui.gold][INT ((i >= 3) AND (i <= 7))] :
        SEQ j = 0 FOR 7
          text.line (panel[(38 + (i * 11)) + j], 18, j, lines[i], 1, ink)
      panel.text (panel.y - 22, "CLICK OR ENTER", 1, ui.dim)
      show.panel (panel.y)
  :
  --}}}
  --{{{  PROC draw.evening
  PROC draw.evening ()
    -- the day is over
    --{{{  PROC line
    PROC line (VAL INT number, VAL []BYTE text, VAL INT value)
      SEQ
        clear.text ()
        put (text)
        put.int (value)
        SEQ j = 0 FOR 14
          text.line (panel[(52 + (number * 24)) + j], 40, j, [buffer FROM 0 FOR 22], 2, ui.white)
    :
    --}}}
    SEQ
      clear.panel (210)
      clear.text ()
      put ("DAY ")
      put.int (day)
      put (" IS OVER")
      panel.text (16, [buffer FROM 0 FOR at], 2, ui.gold)
      line (0, "VISITORS    ", guests)
      line (1, "BITS EARNED ", income)
      line (2, "ANIMALS     ", animals)
      line (3, "ERROR FLAGS ", bad.luck)
      SEQ i = 0 FOR 5
        SEQ j = 0 FOR 14
          text.line (panel[154 + j], 114 + (i * 24), j, "**", 2, [ui.edge, ui.gold][INT (stars >= ((i * 10) + 5))])
      IF
        (animals = pens) AND (stars >= 40)
          panel.text (182, "THE ZOO IS FULL AND HAPPY. YOU HAVE WON!", 1, ui.green)
        TRUE
          panel.text (182, "THEY ARE ASLEEP. CLICK FOR THE NEXT DAY", 1, ui.dim)
      show.panel (210)
  :
  --}}}
  --{{{  PROC close.panel
  PROC close.panel ()
    SEQ
      IF
        menu
          close.menu ()
        TRUE
          SKIP
      help := FALSE
      show.panel (0)
      IF
        over
          draw.evening ()
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC next.day
  PROC next.day ()
    SEQ
      over := FALSE
      show.panel (0)
      day := day + 1
      day.left := day.time
      guests := 0
      income := 0
      bad.luck := 0
      light.wish := 8
      v.next := 2500
      IF
        money < 10
          SEQ
            money := money + 20
            clear.text ()
            put ("THE CITY GIVES YOU 20 BITS FOR BISCUITS")
            tell.story ()
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC do.line
  PROC do.line (VAL INT line)
    -- of the menu
    CASE line
      tb.menu.none
        renew.menu ()                -- perhaps another one is chosen now
      0, tb.menu.esc, tb.menu.beside
        close.panel ()
      1
        SEQ
          close.panel ()
          show.panel (0)
          new.zoo ()
      2
        SEQ
          close.menu ()
          help := TRUE
          draw.help ()
      3
        SEQ
          demo := NOT demo
          look.menu ()
      4
        SEQ
          sound := tb.card AND (NOT sound)
          be.quiet ()
          look.menu ()
      5
        SEQ
          music := tb.card AND (NOT music)
          music.quiet ()
          look.menu ()
      ELSE
        running := FALSE
  :
  --}}}
  --}}}
  --{{{  PROC choose
  PROC choose (VAL INT t)
    IF
      t = tool
        SKIP
      TRUE
        SEQ
          tool := t
          paint.tools (tool)
          klong (3, 70)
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
          running := FALSE
        menu
          INT line :
          SEQ
            tb.menu.press (key, line)
            do.line (line)
        key = #01
          IF
            help
              close.panel ()
            TRUE
              open.menu ()
        help
          IF
            (key = #1C) OR (key = #39)
              close.panel ()
            TRUE
              SKIP
        over AND ((key = #1C) OR (key = #39))
          next.day ()
        (key >= #02) AND (key <= #06)
          choose (key - #02)
        TRUE
          CASE key
            #20                      -- D
              demo := NOT demo
            #1F                      -- S
              SEQ
                sound := tb.card AND (NOT sound)
                be.quiet ()
            #32                      -- M
              SEQ
                music := tb.card AND (NOT music)
                music.quiet ()
            #14                      -- T
              show.speed := NOT show.speed
            #23, #3B                 -- H, F1
              SEQ
                help := TRUE
                draw.help ()
            ELSE
              SKIP
  :
  --}}}
  --{{{  PROC click
  PROC click ()
    IF
      help
        close.panel ()
      over
        next.day ()
      point.y >= bar.y
        VAL t IS (point.x - 3) / tool.x :
        IF
          t < tools
            choose (t)
          TRUE
            SKIP
      TRUE
        VAL c IS point.x / cell.x :
        VAL r IS point.y / cell.y :
        IF
          c >= cols
            SKIP
          pen.at[r][c] = hut
            SEQ
              clear.text ()
              put ("THE ROOT SELLS TICKETS AND TALKS TO THE PC. IT HAS NO TIME")
              tell.story ()
          pen.at[r][c] < 0
            SKIP
          TRUE
            use (pen.at[r][c], tool, (point.x - (c * cell.x)) - 3, (point.y - (r * cell.y)) - 3)
  :
  --}}}
  --{{{  PROC auto.keeper
  PROC auto.keeper ()
    -- the zoo runs itself: always the one that needs it most
    INT best.w, worst, what, n :
    SEQ
      demo.wait := 450
      best.w := -1
      worst := 58000
      what := t.food
      SEQ w = 0 FOR pens
        IF
          help.at[w] > 0
            help.at[w] := help.at[w] - 450
          NOT owned[w]
            SKIP
          TRUE
            SEQ
              IF
                (status[w][1] * 21000) > worst
                  SEQ
                    worst := status[w][1] * 21000
                    best.w := w
                    what := t.broom
                TRUE
                  SKIP
              SEQ i = 0 FOR status[w][0]
                SEQ k = 0 FOR 3
                  IF
                    status[w][(4 + (i * 6)) + k] > worst
                      SEQ
                        worst := status[w][(4 + (i * 6)) + k]
                        best.w := w
                        what := k
                    TRUE
                      SKIP
      IF
        best.w >= 0
          SEQ
            dice (n, 50)
            use (best.w, what, n + 20, 72)
            help.at[best.w] := 5000              -- it takes a while until it helps
        (animals < pens) AND (money > (price () + 25))
          SEQ
            dice (n, pens)
            WHILE owned[n]
              n := (n + 1) \ pens
            use (n, t.food, 0, 0)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC write.bar
  PROC write.bar ()
    -- only the letters that change are painted
    --{{{  PROC show
    PROC show (VAL []BYTE new, []BYTE old, VAL INT y, size, ink)
      SEQ i = 0 FOR SIZE new
        IF
          new[i] = old[i]
            SKIP
          TRUE
            VAL x IS text.x + (i * (6 * size)) :
            SEQ
              old[i] := new[i]
              SEQ j = 0 FOR 7 * size
                SEQ
                  SEQ k = x FOR 6 * size
                    picture[y + j][k] := BYTE ui.panel
                  text.line (picture[y + j], x, j, [new FROM i FOR 1], size, ink)
              mark (x, y, 6 * size, 7 * size)
    :
    --}}}
    SEQ
      --{{{  big line
      clear.text ()
      put ("DAY ")
      put.int (day)
      at := 8
      put.int (money)
      put (" BITS")
      at := 20
      put.int (animals)
      put ("/")
      put.int (pens)
      at := 27
      IF
        show.speed
          SEQ
            put.int (rate)
            put ("/S")
        demo
          put ("AUTO")
        TRUE
          SEQ
            SEQ i = 0 FOR 5
              IF
                stars >= ((i * 10) + 5)
                  put ("**")
                TRUE
                  put (".")
      show ([buffer FROM 0 FOR big.letters], big.old, bar.y + 6, 2, ui.white)
      --}}}
      --{{{  who is below the pointer?
      clear.text ()
      IF
        point.y >= bar.y
          VAL t IS (point.x - 3) / tool.x :
          IF
            t < tools
              CASE t
                t.food
                  put ("1: BISCUIT WITH 8 BITS, COSTS 2")
                t.cool
                  put ("2: COLD WATER, COSTS 1")
                t.play
                  put ("3: BALL, COSTS 1")
                t.broom
                  put ("4: BROOM, COSTS NOTHING BUT TIME")
                ELSE
                  put ("5: WHISTLE, SENDS VISITING ANIMALS HOME")
            TRUE
              put ("ESC MENU  H HELP  D AUTO  S SOUND  M MUSIC")
        TRUE
          VAL c IS point.x / cell.x :
          VAL r IS point.y / cell.y :
          IF
            c >= cols
              SKIP
            pen.at[r][c] = hut
              put ("TICKETS AND BISCUITS")
            pen.at[r][c] < 0
              put ("NO TRANSPUTER HERE. PLUG ONE IN")
            TRUE
              VAL w IS pen.at[r][c] :
              SEQ
                IF
                  owned[w]
                    SEQ
                      put.name (names[w \ (SIZE names)])
                      put (" THE ")
                      put.name (kind.names[kind.of[w]])
                  TRUE
                    SEQ
                      put ("A CRATE FOR ")
                      put.int (price ())
                      put (" BITS")
                put (", T8 NR ")
                put.int (w + 1)
                put (", ")
                put.int (net[w + 1][n.memory])
                put ("K")
                IF
                  NOT owned[w]
                    SKIP
                  here[w] <> w
                    SEQ
                      put (", VISITS ")
                      put.name (names[here[w] \ (SIZE names)])
                  status[w][0] > 0
                    SEQ
                      put (", MOOD ")
                      put.int (status[w][8])
                  TRUE
                    SKIP
      show ([buffer FROM 0 FOR small.letters], small.old[0], bar.y + 26, 1, ui.gold)
      --}}}
      IF
        story.left > 0
          show (story, small.old[1], bar.y + 37, 1, ui.green)
        TRUE
          SEQ
            clear.text ()
            show ([buffer FROM 0 FOR small.letters], small.old[1], bar.y + 37, 1, ui.green)
  :
  --}}}
  --{{{  PROC count.stars
  PROC count.stars ()
    INT sum :
    SEQ
      sum := 0
      SEQ w = 0 FOR pens
        SEQ i = 0 FOR status[w][0]
          sum := sum + status[w][8 + (i * 6)]
      IF
        animals > 0
          stars := sum / (animals * 2)
        TRUE
          stars := 0
      clamp (stars, 0, 50)
  :
  --}}}
  --{{{  PROC ask.workers
  PROC ask.workers ()
    -- everybody who has answered may paint again
    [tick.words]INT words :
    SEQ
      words[0] := d.tick
      words[1] := dt
      words[2] := 0
      words[3] := 0
      IF
        over AND (light.wish < 8)
          words[4] := 1
        TRUE
          words[4] := 0
      words[5] := 14000 / (100 + (animals * 6))      -- a big zoo is slower, there is only one keeper
      SEQ w = 0 FOR pens
        IF
          busy[w]
            SKIP
          TRUE
            SEQ
              busy[w] := TRUE
              words[2 + (w >> 5)] := words[2 + (w >> 5)] \/ (1 << (w /\ 31))
      tell (words)
  :
  --}}}
  --{{{  PROC read.events
  PROC read.events (VAL INT key, x, y, b)
    SEQ
      point.x := x
      point.y := y
      buttons := b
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
      IF
        menu
          INT line :
          SEQ
            tb.menu.point (point.x, point.y, buttons, line)
            do.line (line)
        (buttons <> 0) AND (last.buttons = 0)
          click ()
        TRUE
          SKIP
      last.buttons := buttons
  :
  --}}}

  INT key, x, y, b, dx, dy, dts :
  SEQ
    --{{{  begin
    clock ? now
    last := now
    clock.ms := now
    count.at := now
    counted := 0
    rate := 0
    running := TRUE
    asked := FALSE
    outstanding := FALSE
    fresh := FALSE
    demo := FALSE
    show.speed := FALSE
    tool := t.food
    last.key := #9C
    last.buttons := 0
    buttons := 0
    flush.count := 0
    demo.wait := 0
    over.left := 0
    old.x := 0
    old.y := 0
    old.kind := 0
    turn := 0
    pause := 0
    light := 8
    light.wish := 8
    light.at := 0
    story.left := 0
    key := -1
    x := wide / 2
    y := high / 2
    b := 0
    tb.escape.start ()
    SEQ i = 0 FOR sprites
      SEQ
        was.look[i] := -1
        was.x[i] := 0
        was.y[i] := 0
    SEQ i = 0 FOR tb.max
      busy[i] := FALSE
    SEQ i = 0 FOR big.letters
      big.old[i] := ' '
    SEQ i = 0 FOR small.letters
      SEQ
        small.old[0][i] := ' '
        small.old[1][i] := ' '
    --{{{  the bar
    SEQ j = bar.y FOR high - bar.y
      SEQ i = 0 FOR wide
        IF
          j < (bar.y + 1)
            picture[j][i] := BYTE ui.edge
          TRUE
            picture[j][i] := BYTE ui.panel
    mark (0, bar.y, wide, high - bar.y)
    paint.tools (tool)
    --}}}
    new.zoo ()
    help := TRUE
    draw.help ()
    --}}}
    WHILE running
      SEQ
        --{{{  time
        clock ? now
        dts := (now MINUS clock.ms) / 125            -- 8 milliseconds
        clock.ms := clock.ms PLUS (dts * 125)
        dt := dts * 8
        last := now
        IF
          dt > 250
            dt := 250
          TRUE
            SKIP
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
        IF
          fresh
            SEQ
              fresh := FALSE
              read.events (key, x, y, b)
          TRUE
            SKIP
        --{{{  the world, if nobody reads a menu
        IF
          menu OR help
            --{{{  a pause. The pens get time to finish their pictures, then there is silence
            IF
              pause > 40
                SKIP
              TRUE
                SEQ
                  pause := pause + 1
                  dt := 0
                  ask.workers ()
            --}}}
          TRUE
            SEQ
              pause := 0
              count.stars ()
              move.visitors ()
              IF
                story.left > 0
                  story.left := story.left - dt
                TRUE
                  SKIP
              IF
                over
                  SEQ
                    over.left := over.left - dt
                    IF
                      demo AND (over.left < 0)
                        next.day ()
                      TRUE
                        SKIP
                TRUE
                  SEQ
                    day.left := day.left - dt
                    IF
                      day.left < 0
                        SEQ
                          over := TRUE
                          over.left := 9000
                          light.wish := 0
                          draw.evening ()
                          ding (3)
                      TRUE
                        SKIP
                    demo.wait := demo.wait - dt
                    IF
                      demo AND (demo.wait < 0)
                        auto.keeper ()
                      TRUE
                        SKIP
              ask.workers ()
        --}}}
        sound.tick (light.wish = 0)
        IF
          mouse
            point.kind := 1
          TRUE
            point.kind := 0
        write.bar ()
        start.frame ()
        add.light ()
        --{{{  pointer
        IF
          ((point.x = old.x) AND (point.y = old.y)) AND (point.kind = old.kind)
            SKIP
          TRUE
            SEQ
              send.area (old.x, old.y, old.x + tb.arrow.x, old.y + tb.arrow.y)
              send.area (point.x, point.y, point.x + tb.arrow.x, point.y + tb.arrow.y)
              old.x := point.x
              old.y := point.y
              old.kind := point.kind
        --}}}
        send.sprites ()
        turn := (turn + 1) \ 3
        send.news ()
        --{{{  pictures of the animals, as long as the PC is busy with the last frame
        BOOL going :
        SEQ
          going := TRUE
          WHILE going
            INT kind, number, length :
            SEQ
              IF
                asked
                  SKIP
                TRUE
                  SEQ
                    more ! TRUE
                    asked := TRUE
              PRI ALT
                outstanding & events ? key; x; y; b; dx; dy
                  SEQ
                    outstanding := FALSE
                    fresh := TRUE
                (asked AND (frame.size < 16000)) & ready ? kind; number; length::in.bytes
                  SEQ
                    asked := FALSE
                    take (kind, number, length)
                clock ? AFTER last PLUS (second / 40)
                  IF
                    outstanding
                      -- only the PC and the workers can end this now
                      PRI ALT
                        events ? key; x; y; b; dx; dy
                          SEQ
                            outstanding := FALSE
                            fresh := TRUE
                        (asked AND (frame.size < 16000)) & ready ? kind; number; length::in.bytes
                          SEQ
                            asked := FALSE
                            take (kind, number, length)
                    TRUE
                      going := FALSE
        --}}}
        --{{{  the rest, and off it goes
        flush.count := (flush.count + 1) /\ 31
        add.questions (TRUE, mouse, FALSE, FALSE, 0, 0, flush.count = 0)
        add.sound ()
        frames ! packets; key.at; mouse.at; steps.at; frame.size::frame
        outstanding := TRUE
        --}}}
    --{{{  end
    IF
      outstanding
        events ? key; x; y; b; dx; dy
      TRUE
        SKIP
    frames ! 0; 0; 0; 0; 0::frame
    --{{{  the last orders. Somebody has to listen meanwhile
    [1]INT none :
    BOOL going, any :
    SEQ
      none[0] := 0
      orders ! 0::none
      going := TRUE
      WHILE going
        SEQ
          IF
            asked
              SKIP
            TRUE
              SEQ
                more ! TRUE
                asked := TRUE
          ALT
            ready ? key; x; b::in.bytes
              asked := FALSE
            posted ? any
              going := FALSE
    --}}}
    --}}}
:
--}}}
