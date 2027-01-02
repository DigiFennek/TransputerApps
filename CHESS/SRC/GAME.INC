-- GAME.INC - the player, the clock and the search of the box
-- needs all other files

--{{{  PROC game
PROC game (VAL [][n.size]INT box, VAL INT here, CHAN OF INT keys, CHAN OF ANSWER results,
           CHAN OF PACKET net)
  -- here: the own transputer, 0: the root
  VAL workers IS workers.of (SIZE box, here) :
  INT to.display :                   -- route to the display
  [tb.max]INT node.of, worker.of :   -- transputer of each worker, and the other way
  VAL ticks.per.second IS 15625 :
  VAL max.undo  IS 1100 :
  VAL max.moves IS 256 :
  VAL max.game  IS 1000 :

  #INCLUDE "rules.inc"
  TIMER clock :
  #INCLUDE "routes.inc"

  --{{{  packets to the workers
  --{{{  PROC send.position
  PROC send.position (VAL [pos.size]INT position)
    -- part by part, all workers have to answer before the next one. So no job can be
    -- faster than the position it belongs to
    [packed.size]INT packed :
    [packet.size]INT packet :
    [res.size]INT result :
    INT size, words, at, route :
    SEQ
      SEQ i = 0 FOR 8
        packed[i] := 0
      SEQ i = 0 FOR 64
        packed[i >> 3] := packed[i >> 3] \/ (position[pos.board + i] << ((i /\ 7) * 4))
      SEQ i = 0 FOR pos.size - pos.side
        packed[8 + i] := position[pos.side + i]
      size := (8 + (pos.keys - pos.side)) + position[pos.known]
      at := 0
      WHILE at < size
        SEQ
          words := size - at
          IF
            words > part.max
              words := part.max
            TRUE
              SKIP
          packet[0] := k.position
          packet[part.first] := at
          SEQ i = 0 FOR words
            packet[part.words + i] := packed[at + i]
          SEQ w = 0 FOR workers
            SEQ
              find.route (node.of[w], here, packet[part.back])
              find.route (here, node.of[w], route)
              net ! route; (part.words + words)::packet
          SEQ w = 0 FOR workers
            results ? result
          at := at + words
  :
  --}}}
  --{{{  PROC send.job
  PROC send.job (VAL INT worker, VAL [job.size]INT job)
    -- on a random way, and the job already knows the way back for its result
    [job.size]INT packet :
    INT route :
    SEQ
      packet := job
      find.route (node.of[worker], here, packet[job.back])
      find.route (here, node.of[worker], route)
      net ! route; job.size::packet
  :
  --}}}
  --{{{  PROC send.stop
  PROC send.stop (VAL INT worker, number)
    [2]INT packet :
    INT route :
    SEQ
      packet[0] := k.stop
      packet[stop.number] := number
      find.route (here, node.of[worker], route)
      net ! route; 2::packet
  :
  --}}}
  --}}}
  #INCLUDE "master.inc"
  #INCLUDE "book.inc"

  --{{{  variables
  VAL nobody IS 2 :
  VAL both   IS 3 :
  INT computer :                     -- side of the box: 0, 1, nobody or both
  INT level :
  VAL seconds IS [1, 3, 5, 10, 20, 40, 90] :
  INT cursor, chosen :               -- squares 0 .. 63 on the screen, -1: nothing chosen
  BOOL by.keys :                             -- the cursor keys were used last, not the mouse
  BOOL pulling :                             -- mouse: the button went down on the chosen piece
  BOOL turned, over, playing :
  BOOL trace :                       -- show the last move
  INT ending :                       -- window with the end of the game, 0: no end or already shown
  BOOL ended :                       -- this end is known
  INT window :                       -- on the board, see PANEL.INC
  INT chosen.line :                  -- of the menu, with the cursor keys. -1: none
  INT pending :                      -- key that has stopped the search
  INT random :
  INT idea, idea.key :               -- a move for the player and the key of its position
  [pos.size]INT start :
  --}}}

  --{{{  packets to the display
  PROC show.cell (VAL INT worker, kind, move)
    [4]INT packet :
    SEQ
      packet[0] := k.cell
      packet[1] := worker
      packet[2] := kind
      packet[3] := move
      net ! to.display; 4::packet
  :
  PROC show (VAL INT kind, value)
    [2]INT packet :
    SEQ
      packet[0] := kind
      packet[1] := value
      net ! to.display; 2::packet
  :
  --}}}
  --{{{  PROC say
  PROC say (VAL INT x, y, colour, VAL []BYTE string)
    VAL n IS SIZE string :
    [packet.size]INT packet :
    SEQ
      packet[0] := k.text
      packet[1] := x
      packet[2] := y
      packet[3] := colour
      packet[4] := n
      SEQ i = 5 FOR packet.size - 5
        packet[i] := 0
      SEQ i = 0 FOR n
        packet[5 + (i >> 2)] := packet[5 + (i >> 2)] \/ ((INT string[i]) << ((i /\ 3) * 8))
      net ! to.display; (5 + ((n + 3) >> 2))::packet
  :
  --}}}
  --{{{  PROC status
  PROC status (VAL INT colour, VAL []BYTE string)
    [20]BYTE line :
    SEQ
      SEQ i = 0 FOR SIZE line
        IF
          i < (SIZE string)
            line[i] := string[i]
          TRUE
            line[i] := ' '
      say (200, 16, colour, line)
  :
  --}}}
  --{{{  PROC number
  PROC number (VAL INT x, y, colour, digits, value)
    [10]BYTE line :
    INT v :
    SEQ
      v := value
      SEQ i = 0 FOR digits
        SEQ
          IF
            (v = 0) AND (i > 0)
              line[(digits - 1) - i] := ' '
            TRUE
              line[(digits - 1) - i] := BYTE ((v \ 10) + (INT '0'))
          v := v / 10
      say (x, y, colour, [line FROM 0 FOR digits])
  :
  --}}}
  --{{{  PROC say.move
  PROC say.move (VAL INT x, y, colour, move)
    [5]BYTE name :
    SEQ
      IF
        move = 0
          name := "     "
        TRUE
          SEQ
            name[0] := BYTE ((INT 'A') + (move /\ 7))
            name[1] := BYTE ((INT '1') + ((move >> 4) /\ 7))
            name[2] := '-'
            name[3] := BYTE ((INT 'A') + ((move >> 7) /\ 7))
            name[4] := BYTE ((INT '1') + ((move >> 11) /\ 7))
      say (x, y, colour, name)
  :
  --}}}
  --{{{  PROC say.score
  PROC say.score (VAL INT value)
    -- value: seen by the side to move. The panel shows it for white
    [6]BYTE line :
    INT v, size, bar.high :
    SEQ
      v := value
      IF
        side = 1
          v := -v
        TRUE
          SKIP
      size := v
      IF
        v < 0
          SEQ
            line[0] := '-'
            size := -v
        TRUE
          line[0] := '+'
      IF
        size > mates
          SEQ
            [line FROM 1 FOR 5] := "MATE "
            bar.high := 192
        TRUE
          SEQ
            line[1] := BYTE (((size / 1000) \ 10) + (INT '0'))
            line[2] := BYTE (((size / 100) \ 10) + (INT '0'))
            line[3] := '.'
            line[4] := BYTE (((size / 10) \ 10) + (INT '0'))
            line[5] := BYTE ((size \ 10) + (INT '0'))
            IF
              line[1] = '0'
                SEQ
                  line[1] := line[0]
                  line[0] := ' '
              TRUE
                SKIP
            IF
              size > 900
                bar.high := 186
              TRUE
                bar.high := 96 + (size / 10)
      IF
        v < 0
          bar.high := 192 - bar.high
        TRUE
          SKIP
      say (284, 38, p.gold, line)
      show (k.scale, bar.high)
  :
  --}}}
  --{{{  PROC on.screen
  INT FUNCTION on.screen (VAL INT at)
    -- from a square of the board to a square of the screen
    INT n :
    VALOF
      IF
        turned
          n := ((at >> 1) /\ #38) + (7 - (at /\ 7))
        TRUE
          n := ((7 - ((at >> 4) /\ 7)) * 8) + (at /\ 7)
      RESULT n
  :
  --}}}
  --{{{  PROC show.board
  PROC show.board ()
    [64]BYTE pieces, marks :
    --{{{  PROC mark
    PROC mark (VAL INT n, bit)
      marks[n] := BYTE ((INT marks[n]) \/ bit)
    :
    --}}}
    SEQ
      INT flags :
      SEQ
        flags := 0
        IF
          turned
            flags := 1
          TRUE
            SKIP
        IF
          computer = both
            flags := flags \/ 2
          TRUE
            SKIP
        IF
          trace
            flags := flags \/ 4
          TRUE
            SKIP
        show (k.turned, flags)
      SEQ i = 0 FOR 64
        marks[i] := 0(BYTE)
      SEQ r = 0 FOR 8
        SEQ f = 0 FOR 8
          VAL at IS (r * 16) + f :
          pieces[on.screen (at)] := BYTE board[at]
      IF
        trace AND (top > 0)
          SEQ
            mark (on.screen (undo.move[top - 1] /\ #7F), k.from)
            mark (on.screen ((undo.move[top - 1] >> 7) /\ #7F), k.last)
        TRUE
          SKIP
      IF
        attacked (king.at[side], 1 - side)
          mark (on.screen (king.at[side]), k.check)
        TRUE
          SKIP
      IF
        (computer = side) OR ((computer = both) OR over)
          SKIP
        TRUE
          SEQ
            IF
              by.keys OR (chosen >= 0)
                mark (cursor, k.cursor)
              TRUE
                SKIP                 -- the mouse needs no frame
            IF
              (idea <> 0) AND (idea.key = key)
                SEQ
                  mark (on.screen (idea /\ #7F), k.idea)
                  mark (on.screen ((idea >> 7) /\ #7F), k.idea)
              TRUE
                SKIP
            IF
              chosen >= 0
                SEQ
                  mark (chosen, k.chosen)
                  legal.moves (0)
                  SEQ i = 0 FOR width[0]
                    IF
                      on.screen (try[0][i] /\ #7F) = chosen
                        mark (on.screen ((try[0][i] >> 7) /\ #7F), k.target)
                      TRUE
                        SKIP
              TRUE
                SKIP
      --{{{  send it
      [packet.size]INT packet :
      SEQ
        SEQ i = 0 FOR packet.size
          packet[i] := 0
        packet[0] := k.pieces
        SEQ i = 0 FOR 64
          packet[1 + (i >> 3)] := packet[1 + (i >> 3)] \/ ((INT pieces[i]) << ((i /\ 7) * 4))
        net ! to.display; 9::packet
        SEQ i = 0 FOR packet.size
          packet[i] := 0
        packet[0] := k.marks
        SEQ i = 0 FOR 64
          packet[1 + (i >> 2)] := packet[1 + (i >> 2)] \/ ((INT marks[i]) << ((i /\ 3) * 8))
        net ! to.display; 17::packet
      --}}}
  :
  --}}}
  --{{{  PROC play
  PROC play (VAL INT move)
    -- makes the move and tells the display how it sounds
    VAL from IS move /\ #7F :
    VAL to   IS (move >> 7) /\ #7F :
    INT dx, dy, noise :
    SEQ
      --{{{  how far does the piece move? A longer way sounds longer
      dx := (to /\ 7) - (from /\ 7)
      dy := (to >> 4) - (from >> 4)
      IF
        dx < 0
          dx := -dx
        TRUE
          SKIP
      IF
        dy < 0
          dy := -dy
        TRUE
          SKIP
      IF
        dx > dy
          noise := dx
        TRUE
          noise := dy
      --}}}
      IF
        -- a pawn that changes the column always takes something, even if the square is empty
        (board[to] <> 0) OR (((board[from] /\ 7) = pawn) AND (dx <> 0))
          noise := noise \/ noise.takes
        TRUE
          SKIP
      make (move)
      IF
        attacked (king.at[side], 1 - side)
          SEQ
            legal.moves (0)
            IF
              width[0] > 0
                noise := noise \/ noise.check
              computer = (1 - side)
                noise := noise \/ (noise.mate \/ noise.lost)
              TRUE
                noise := noise \/ noise.mate
        TRUE
          SKIP
      show (k.slide, noise)
  :
  --}}}
  --{{{  PROC show.level
  PROC show.level ()
    SEQ
      number (200, 27, p.dim, 2, seconds[level])
      say (212, 27, p.dim, " SEC PER MOVE")
  :
  --}}}
  --{{{  PROC use.line
  PROC use.line (VAL INT line, INT wish)
    -- a line of the menu: close it and do what it says. wish: a key, 0: it is done
    IF
      help.key[line] = key.help
        SKIP                                 -- any key closes it
      TRUE
        SEQ
          window := no.window
          show (k.window, window)
          wish := help.key[line]
          IF
            wish = key.sound
              SEQ
                wish := 0
                show (k.slide, noise.switch)
            TRUE
              SKIP
  :
  --}}}
  --{{{  PROC check.key
  PROC check.key (VAL INT pressed, INT key)
    -- windows take all keys. Some keys only work after a question. key: 0 if there is
    -- nothing to do
    INT open, wish :
    SEQ
      --{{{  mouse: in a question only the line YES means yes
      VAL x IS pressed /\ #1FF :
      VAL y IS (pressed >> 9) /\ #FF :
      IF
        (window = help.window) AND ((pressed = key.up) OR (pressed = key.down))
          --{{{  another line of the menu
          SEQ
            wish := mouse.release            -- nothing else happens
            IF
              chosen.line < 0
                chosen.line := 1
              TRUE
                SKIP
            IF
              pressed = key.down
                chosen.line := chosen.line + 1
              TRUE
                chosen.line := chosen.line - 1
            IF
              chosen.line >= (SIZE help.key)
                chosen.line := 2             -- the first one that does something
              chosen.line < 2
                chosen.line := (SIZE help.key) - 1
              TRUE
                SKIP
            show (k.line, chosen.line)
          --}}}
        (window = help.window) AND (((pressed = key.enter) OR (pressed = key.space)) AND (chosen.line >= 0))
          SEQ
            wish := pressed
            use.line (chosen.line, wish)
        (pressed /\ mouse.any) = 0
          wish := pressed
        (window = help.window) AND ((pressed /\ mouse.press) <> 0)
          --{{{  a line of the help: close it and do what it says
          VAL line IS tb.menu.line (x, y, help.left, help.top, help.wide, help.step, SIZE help.key) :
          SEQ
            wish := pressed
            IF
              line < 0
                SKIP
              help.key[line] = 0
                SKIP
              TRUE
                use.line (line, wish)
          --}}}
        (window = help.window) OR (window = no.window)
          IF
            ((pressed /\ mouse.press) <> 0) AND ((x >= (icon.left - 2)) AND (y < ((icon.top + icon.high) + 2)))
              wish := key.help                    -- the button
            TRUE
              wish := pressed
        ((pressed /\ mouse.press) <> 0) AND
          (tb.menu.line (x, y, ask.left, ask.top, ask.wide, ask.step, ask.lines) = ask.yes)
          wish := key.enter
        TRUE
          wish := pressed
      --}}}
      key := wish
      open := window
      IF
        (window <> no.window) AND ((wish /\ mouse.release) <> 0)
          key := 0                       -- the end of the click that opened it
        window <> no.window
          --{{{  any key closes it
          SEQ
            window := no.window
            IF
              open >= the.end
                IF
                  (wish = key.new) OR ((wish = key.enter) AND (pressed <> key.enter))
                    key := key.new           -- the key or a click on its line
                  TRUE
                    key := 0
              (open = help.window) OR (wish <> key.enter)
                key := 0
              open = ask.quit
                key := key.quit
              open = ask.new
                key := key.new
              TRUE
                key := key.demo
            show (k.window, window)
          --}}}
        TRUE
          SEQ
            IF
              (wish = key.help) OR (wish = key.esc)
                SEQ
                  window := help.window
                  chosen.line := -1
              wish = key.quit
                window := ask.quit
              (wish = key.new) AND ((top > 0) AND (NOT over))
                window := ask.new
              (wish = key.demo) AND ((top > 0) AND ((NOT over) AND (computer <> both)))
                window := ask.demo
              TRUE
                SKIP
            IF
              window = no.window
                SKIP
              TRUE
                SEQ
                  key := 0
                  show (k.window, window)
  :
  --}}}
  --{{{  PROC think
  PROC think (INT answer)
    -- let all transputers search
    [pos.size]INT position :
    [pv.max]INT line :
    INT length, value, size, now, begin, next.look, elapsed, limit, tenths, waiting, before :
    BOOL running, finished :
    [max.workers]BOOL coloured :       -- cells on the screen
    [max.workers][res.size]INT late :  -- answers that came during a pause
    INT lates :
    --{{{  PROC wait.for.game
    PROC wait.for.game (INT key)
      -- a pause as long as there is a window. The workers finish their jobs, nobody gets a
      -- new one, and the clock does not count. key: the one that has closed it
      INT pressed, now :
      SEQ
        WHILE window <> no.window
          ALT
            keys ? pressed
              check.key (pressed, key)
            results ? late[lates]
              lates := lates + 1
        clock ? now
        next.look := now PLUS (ticks.per.second / 10)
    :
    --}}}
    --{{{  PROC show.search
    PROC show.search ()
      SEQ
        number (236, 38, p.text, 2, step)
        say.score (value)
        SEQ i = 0 FOR 6
          VAL x IS 200 + ((i \ 3) * 40) :
          VAL y IS 65 + ((i / 3) * 10) :
          IF
            i < length
              say.move (x, y, p.text, line[i])
            TRUE
              say.move (x, y, p.text, 0)
    :
    --}}}
    --{{{  PROC feed
    PROC feed ()
      -- a job for each idle worker
      BOOL more :
      INT t, w :
      SEQ
        more := TRUE
        w := 0
        WHILE more AND (w < workers)
          SEQ
            IF
              w.kind[w] = w.idle
                SEQ
                  choose (t)
                  IF
                    t < 0
                      more := FALSE
                    TRUE
                      SEQ
                        assign (w, t)
                        coloured[w] := TRUE
                        show.cell (w, w.kind[w], w.move[w])
              TRUE
                SKIP
            w := w + 1
        --{{{  who really has nothing to do? Not everybody who has just finished
        SEQ i = 0 FOR workers
          IF
            (w.kind[i] = w.idle) AND coloured[i]
              SEQ
                coloured[i] := FALSE
                show.cell (i, w.idle, 0)
            TRUE
              SKIP
        --}}}
    :
    --}}}
    SEQ
      --{{{  the position and the earlier ones, to recognise repetitions
      SEQ i = 0 FOR 64
        position[pos.board + i] := board[((i /\ #38) << 1) + (i /\ 7)]
      position[pos.side] := side
      position[pos.castle] := castle
      position[pos.ep] := ep
      position[pos.fifty] := fifty
      size := fifty
      IF
        size > top
          size := top
        TRUE
          SKIP
      IF
        size > 100
          size := 100
        TRUE
          SKIP
      position[pos.known] := size
      SEQ i = 0 FOR size
        position[pos.keys + i] := undo.key[(top - size) + i]
      --}}}
      prepare (position)
      length := 0
      value := 0
      answer := try[0][0]
      pending := 0
      limit := seconds[level] * 10   -- everything in 1/10 seconds
      tenths := ticks.per.second / 10
      start.step (line, length, value)
      clock ? begin
      next.look := begin PLUS tenths
      elapsed := 0
      waiting := 0
      SEQ i = 0 FOR workers
        coloured[i] := FALSE
      lates := 0
      running := TRUE
      WHILE running
        SEQ
          feed ()
          finished := FALSE
          clock ? before
          -- the clock comes first: results can arrive without a break
          PRI ALT
            (lates > 0) & SKIP
              --{{{  an answer from the pause
              [res.size]INT result :
              SEQ
                lates := lates - 1
                result := late[lates]
                receive (result, finished)
              --}}}
            INT pressed, key :
            keys ? pressed
              --{{{  move now, or something else to do
              SEQ
                check.key (pressed, key)
                IF
                  window <> no.window
                    wait.for.game (key)
                  TRUE
                    SKIP
                IF
                  key = key.turn
                    SEQ
                      turned := NOT turned
                      cursor := 63 - cursor
                      show.board ()
                  key = key.last
                    SEQ
                      trace := NOT trace
                      show.board ()
                  key = key.level
                    SEQ
                      level := (level + 1) \ (SIZE seconds)
                      limit := seconds[level] * 10
                      show.level ()
                  (key = key.enter) OR (key = key.space)
                    IF
                      computer = both
                        SEQ
                          pending := key
                          running := FALSE
                      TRUE
                        running := FALSE
                  (key = key.quit) OR ((key = key.new) OR ((key = key.undo) OR (key = key.demo)))
                    SEQ
                      pending := key
                      running := FALSE
                  TRUE
                    SKIP
              --}}}
            clock ? AFTER next.look
              --{{{  time
              SEQ
                clock ? now
                waiting := waiting + (now MINUS before)
                next.look := next.look PLUS tenths
                elapsed := elapsed + 1
                IF
                  (elapsed \ 5) = 0
                    SEQ
                      -- nodes per second
                      number (200, 87, p.text, 7, (total.nodes / elapsed) * 10)
                      number (290, 87, p.text, 3, elapsed / 10)
                      -- how busy is the master
                      number (302, 54, p.text, 3, 100 - (waiting / ((elapsed * tenths) / 100)))
                  TRUE
                    SKIP
                IF
                  elapsed >= limit
                    running := FALSE
                  TRUE
                    SKIP
              --}}}
            [res.size]INT result :
            results ? result
              SEQ
                clock ? now
                waiting := waiting + (now MINUS before)
                receive (result, finished)
          IF
            finished
              --{{{  one step deeper
              SEQ
                value := bar[0]
                length := length.of[0][choice[0]] + 1
                IF
                  length > pv.max
                    length := pv.max
                  TRUE
                    SKIP
                line[0] := try[0][choice[0]]
                SEQ i = 0 FOR pv.max - 1
                  line[i + 1] := line.of[0][choice[0]][i]
                answer := line[0]
                show.search ()
                IF
                  (step >= 24) OR ((width[0] = 1) OR ((value > mates) OR (value < (-mates))))
                    running := FALSE
                  (elapsed * 2) > limit
                    running := FALSE           -- the next step would not be finished
                  TRUE
                    SEQ
                      step := step + 1
                      start.step (line, length, value)
              --}}}
            TRUE
              SKIP
      --{{{  maybe there was already something better in the unfinished step
      IF
        finished OR (NOT known[0])
          SKIP
        TRUE
          answer := try[0][choice[0]]
      --}}}
      --{{{  stop all workers
      SEQ i = 0 FOR workers
        IF
          (w.kind[i] = w.idle) OR w.stopped[i]
            SKIP
          TRUE
            send.stop (i, w.job[i])
      busy := busy - lates             -- these have already answered
      WHILE busy > 0
        [res.size]INT result :
        SEQ
          results ? result
          busy := busy - 1
      SEQ i = 0 FOR workers
        show.cell (i, w.idle, 0)
      --}}}
      clock ? now
      random := (random PLUS now) >< total.nodes
  :
  --}}}
  --{{{  PROC position.key
  PROC position.key (INT k)
    k := key
  :
  --}}}
  --{{{  PROC examine
  PROC examine ()
    --{{{  PROC finish
    PROC finish (VAL INT reason, VAL []BYTE string)
      SEQ
        status (p.gold, string)
        IF
          ended
            SKIP
          TRUE
            ending := the.end + reason
        ended := TRUE
    :
    --}}}
    -- is the game over, whose move is it
    SEQ
      legal.moves (0)
      over := TRUE
      IF
        width[0] = 0
          IF
            attacked (king.at[side], 1 - side)
              IF
                side = 1
                  finish (0, "CHECKMATE WHITE WINS")
                TRUE
                  finish (1, "CHECKMATE BLACK WINS")
            TRUE
              finish (2, "DRAW BY STALEMATE")
        repeated () > 1
          finish (3, "DRAW BY REPETITION")
        (fifty >= 100) OR (top >= max.game)
          finish (4, "DRAW BY 50 MOVES")
        ((count[0] + count[1]) <= 3) AND ((phase <= 1) AND
          (((((board[list[0][0]] /\ 7) = pawn) OR ((board[list[0][count[0] - 1]] /\ 7) = pawn)) OR
           (((board[list[1][0]] /\ 7) = pawn) OR ((board[list[1][count[1] - 1]] /\ 7) = pawn))) = FALSE))
          finish (5, "DRAW TOO FEW PIECES")
        TRUE
          SEQ
            over := FALSE
            ended := FALSE
            ending := 0
            IF
              (computer = both) OR (computer = side)
                status (p.text, "THINKING")
              (idea <> 0) AND (idea.key = key)
                SEQ
                  status (p.gold, "IDEA")
                  say.move (230, 16, p.gold, idea)
              attacked (king.at[side], 1 - side)
                status (p.gold, "CHECK")
              side = 0
                status (p.text, "YOUR MOVE WHITE")
              TRUE
                status (p.text, "YOUR MOVE BLACK")
      show.board ()
  :
  --}}}
  --{{{  PROC new.game
  PROC new.game ()
    SEQ
      set.position (start)
      chosen := -1
      say.score (0)
  :
  --}}}
  --{{{  PROC take.back
  PROC take.back ()
    -- the last move of the box and the one before
    SEQ
      IF
        top > 0
          unmake ()
        TRUE
          SKIP
      IF
        (top > 0) AND (computer = side)
          unmake ()
        TRUE
          SKIP
      chosen := -1
  :
  --}}}
  --{{{  PROC obey
  PROC obey (VAL INT key)
    -- one key of the player
    --{{{  PROC step.to
    PROC step.to (VAL INT dx, dy)
      INT x, y :
      SEQ
        x := ((cursor /\ 7) + dx) /\ 7
        y := ((cursor >> 3) + dy) /\ 7
        cursor := (y * 8) + x
        by.keys := TRUE
    :
    --}}}
    --{{{  PROC move.to
    PROC move.to (VAL INT at, BOOL done)
      -- the chosen piece, if the rules allow it
      INT move :
      SEQ
        move := 0
        legal.moves (0)
        SEQ i = 0 FOR width[0]
          IF
            (chosen >= 0) AND ((move = 0) AND
              ((on.screen (try[0][i] /\ #7F) = chosen) AND
               (on.screen ((try[0][i] >> 7) /\ #7F) = at)))
              move := try[0][i]                -- the first promotion is the queen
            TRUE
              SKIP
        done := move <> 0
        IF
          done
            SEQ
              play (move)
              chosen := -1
          TRUE
            SKIP
    :
    --}}}
    --{{{  PROC choose.piece
    PROC choose.piece (VAL INT at)
      -- if it can move
      SEQ
        chosen := -1
        legal.moves (0)
        SEQ i = 0 FOR width[0]
          IF
            on.screen (try[0][i] /\ #7F) = at
              chosen := at
            TRUE
              SKIP
    :
    --}}}
    --{{{  PROC mouse
    PROC mouse (VAL INT event)
      -- press: choose a piece, or the target of the chosen one. Release somewhere else: the
      -- target of the dragged one
      VAL at IS square.at (event) :
      BOOL done :
      IF
        over OR (computer = both)
          SKIP
        (at < 0) OR ((event /\ mouse.right) <> 0)
          IF
            (event /\ mouse.release) = 0
              chosen := -1
            TRUE
              SKIP
        at = chosen
          SEQ
            cursor := at
            pulling := (event /\ mouse.press) <> 0
        (event /\ mouse.press) <> 0
          SEQ
            cursor := at
            move.to (at, done)
            IF
              done
                SKIP
              TRUE
                choose.piece (at)
            pulling := chosen >= 0
        pulling AND (chosen >= 0)
          SEQ
            pulling := FALSE
            cursor := at
            move.to (at, done)
        TRUE
          SKIP
    :
    --}}}
    CASE key
      key.left
        step.to (-1, 0)
      key.right
        step.to (1, 0)
      key.up
        step.to (0, -1)
      key.down
        step.to (0, 1)
      key.enter, key.space
        IF
          over OR (computer = both)
            SKIP
          TRUE
            BOOL done :
            SEQ
              by.keys := TRUE
              move.to (cursor, done)
              IF
                done
                  SKIP
                chosen = cursor
                  chosen := -1
                TRUE
                  choose.piece (cursor)
      key.quit
        SEQ                          -- all workers have already stopped, see think
          playing := FALSE
          show (k.quit, 0)
      key.new
        SEQ
          new.game ()
          computer := 1
      key.undo
        SEQ
          IF
            computer = both
              computer := nobody
            TRUE
              SKIP
          take.back ()
      key.go
        SEQ
          computer := side
          chosen := -1
      key.turn
        SEQ
          turned := NOT turned
          cursor := 63 - cursor
          IF
            chosen >= 0
              chosen := 63 - chosen
            TRUE
              SKIP
      key.last
        trace := NOT trace
      key.level
        SEQ
          level := (level + 1) \ (SIZE seconds)
          show.level ()
      key.demo
        SEQ
          chosen := -1
          IF
            computer = both
              computer := nobody
            TRUE
              SEQ
                IF
                  over
                    new.game ()
                  TRUE
                    SKIP
                computer := both
      ELSE
        IF
          (key /\ mouse.any) <> 0
            SEQ
              by.keys := FALSE
              mouse (key)
          TRUE
            SKIP
  :
  --}}}

  SEQ
    --{{{  init
    init.rules ()
    VAL first IS [rook, knight, bishop, queen, king, bishop, knight, rook] :
    SEQ
      SEQ i = 0 FOR pos.size
        start[i] := 0
      SEQ i = 0 FOR 8
        SEQ
          start[i] := first[i]
          start[8 + i] := pawn
          start[48 + i] := pawn + 8
          start[56 + i] := first[i] + 8
      start[pos.castle] := 15
    IF
      here = 0
        to.display := 1
      TRUE
        to.display := (1 << 2) \/ box[here][n.boot]
    INT w :
    SEQ
      w := 0
      SEQ i = 1 FOR (SIZE box) - 1
        IF
          i = here
            SKIP
          TRUE
            SEQ
              node.of[w] := i
              worker.of[i] := w
              w := w + 1
    init.routes ()
    serial := 0
    job.count := 0
    SEQ i = 0 FOR SIZE credit
      credit[i] := 0
    computer := 1
    level := 2
    cursor := 52
    by.keys := TRUE
    pulling := FALSE
    turned := FALSE
    trace := TRUE
    ending := 0
    ended := FALSE
    over := FALSE
    window := no.window
    chosen.line := -1
    playing := TRUE
    pending := 0
    idea := 0
    idea.key := 0
    clock ? random
    say (200, 3, p.gold, "TRANSPUTER CHESS")
    say (200, 38, p.dim, "DEPTH")
    say (200, 54, p.dim, "BEST LINE")
    say (260, 54, p.dim, "MASTER")
    say (244, 87, p.dim, "N=S")
    say (308, 87, p.dim, "S")
    show.level ()
    new.game ()
    --}}}
    WHILE playing
      SEQ
        examine ()
        IF
          (NOT over) AND ((computer = both) OR (computer = side))
            --{{{  the box
            INT move :
            SEQ
              book.move (random, move)
              pending := 0
              IF
                move <> 0
                  random := (random TIMES 1103515245) PLUS 12345
                TRUE
                  think (move)
              IF
                pending = 0
                  play (move)
                (pending = key.enter) OR (pending = key.space)
                  computer := nobody           -- end of the demo
                pending = key.demo
                  IF
                    computer = both
                      computer := nobody
                    TRUE
                      computer := both
                TRUE
                  obey (pending)
            --}}}
          TRUE
            INT pressed, key, key.now :
            SEQ
              position.key (key.now)
              INT now :
              SEQ
                clock ? now
                ALT
                  keys ? pressed
                    check.key (pressed, key)
                  -- time to see the last move, then a window tells the end of the game
                  ((ending <> 0) AND (window = no.window)) & clock ? AFTER now PLUS (2 * ticks.per.second)
                    SEQ
                      window := ending
                      ending := 0
                      show (k.window, window)
                      key := 0
              IF
                (key = key.idea) AND (NOT over)
                  --{{{  the box thinks for the player
                  INT move :
                  SEQ
                    status (p.text, "LET ME THINK")
                    book.move (random, move)
                    pending := 0
                    IF
                      move <> 0
                        SKIP
                      TRUE
                        think (move)
                    IF
                      pending = 0
                        SEQ
                          idea := move
                          idea.key := key.now
                      TRUE
                        obey (pending)
                  --}}}
                TRUE
                  obey (key)
:
--}}}
