-- PAINTER.INC - has the picture, tells the transputers what to paint, menu and camera
-- needs PROTOCOL.INC, DISPLAY.INC, SCENES.INC, FONT.INC, TBPOINT.INC and TBMENU.INC

VAL max.wide IS 1024 :
VAL max.high IS 768 :

--{{{  PROC painter
PROC painter (VAL INT wide, high, pitch, workers,
              [4]CHAN OF UP from.child, [4]CHAN OF DOWN to.child, VAL [4]BOOL child,
              CHAN OF EVENTS ask, CHAN OF BLOCKS out)

  VAL REAL32 ticks.per.second IS 15625.0(REAL32) :
  VAL line.words IS wide / 4 :
  VAL cells IS wide / tile.x :       -- a cell: 16 pixels of one line
  VAL tiles IS cells * (high / tile.y) :
  VAL all.words IS line.words * high :

  --{{{  pictures
  -- Two of them if there is room: the PC gets one, and the next one arrives at the same time
  [(max.wide * max.high) / 4]INT store :
  INT store.at, news.at :            -- addresses of store and news
  [2]INT base :                      -- where they begin
  INT now :                          -- the one for the PC, the other one is 1 - now
  [2][max.high][2]INT news :         -- a bit for each cell: the PC does not have it yet
  INT next.line :
  INT band, band.end :               -- lines to be sent before all others
  BOOL clean :                       -- the PC has everything
  --}}}
  --{{{  which picture are the transputers working on?
  INT serial :                       -- the last one they got
  INT expected :                     -- from this one the tiles are taken
  INT missing :                      -- so many tiles
  BOOL accept :                      -- there is room for them
  BOOL ahead :                       -- they already have the one after it
  BOOL full :                        -- all tiles are there, but the PC has not got the last
                                     -- picture yet
  BOOL fine :                        -- the one with 16 rays for each pixel is on its way
  BOOL refined :                     -- it is on the screen
  --}}}
  --{{{  scene
  [scene.size]INT scene :
  INT which, depth :
  REAL32 time :                      -- seconds
  REAL32 angle, height, away :       -- camera
  BOOL paused, flying, turned :
  BOOL fast :                        -- one ray for 2 x 2 pixels as long as something moves
  INT held.key :                     -- cursor key that is down
  INT last.time :
  --}}}
  --{{{  mouse
  INT mouse.x, mouse.y, buttons :    -- x < 0: there is none
  --}}}
  --{{{  line with numbers
  VAL bar.size IS 40 :
  VAL bar.wide IS (bar.size * 6) + 6 :
  VAL bar.high IS 11 :
  [bar.high][bar.wide]BYTE bar :
  BOOL shown :
  INT pictures, rays, since :        -- since the last look at the clock
  INT speed, power :                 -- tenths of pictures and thousands of rays per second
  --}}}
  --{{{  menu
  VAL menu.lines IS ["BACK TO PICTURE   ESC", "STOP            SPACE", "JUMPING BALLS       1", "CAROUSEL            2",
                     "JUGGLER             3", "FAST                F", "REFLECTIONS         R", "FLY AROUND          O", "NUMBERS             I",
                     "QUIT                 "] :
  VAL menu.codes IS [#01, #39, #02, #03, #04, #21, #13, #18, #17, 0] :        -- what they do: a key, 0: quit
  VAL menu.stays IS 5 :              -- from this line on it stays open
  VAL menu.step  IS 13 :
  VAL menu.wide  IS 166 :            -- times large
  VAL menu.high  IS 24 + (10 * menu.step) :
  BOOL menu :                        -- it is open
  INT large, menu.x, menu.y :        -- 1 or 2 pixels for each one of a letter, and its place
  INT chosen :                       -- line
  --}}}
  BOOL quit :
  TIMER clock :

  --{{{  PROC touch
  PROC touch (VAL INT x, y, size, lines)
    -- a part of the screen has to be sent again. It may be partly outside
    INT x0, x1, y0, y1 :
    SEQ
      x0 := x
      x1 := x + size
      y0 := y
      y1 := y + lines
      IF
        x0 < 0
          x0 := 0
        TRUE
          SKIP
      IF
        x1 > wide
          x1 := wide
        TRUE
          SKIP
      IF
        y0 < 0
          y0 := 0
        TRUE
          SKIP
      IF
        y1 > high
          y1 := high
        TRUE
          SKIP
      IF
        (x0 >= x1) OR (y0 >= y1)
          SKIP
        TRUE
          VAL first IS x0 / tile.x :
          VAL last IS (x1 - 1) / tile.x :
          [2]INT bits :
          SEQ
            clean := FALSE
            bits[0] := 0
            bits[1] := 0
            SEQ c = first FOR (last - first) + 1
              bits[c >> 5] := bits[c >> 5] \/ (1 << (c /\ 31))
            SEQ j = y0 FOR y1 - y0
              SEQ
                news[now][j][0] := news[now][j][0] \/ bits[0]
                news[now][j][1] := news[now][j][1] \/ bits[1]
            --{{{  these lines first
            IF
              band >= band.end
                SEQ
                  band := y0
                  band.end := y1
              TRUE
                SEQ
                  IF
                    y0 < band
                      band := y0
                    TRUE
                      SKIP
                  IF
                    y1 > band.end
                      band.end := y1
                    TRUE
                      SKIP
            --}}}
  :
  --}}}
  --{{{  PROC touch.menu
  PROC touch.menu ()
    touch (menu.x, menu.y, menu.wide * large, menu.high * large)
  :
  --}}}
  --{{{  PROC choose
  PROC choose (VAL INT line)
    -- only the two lines that change are sent
    INT before :
    SEQ
      before := chosen
      chosen := (line + (SIZE menu.lines)) \ (SIZE menu.lines)
      IF
        chosen <> before
          SEQ
            touch (menu.x, menu.y + ((18 + (before * menu.step)) * large), menu.wide * large, menu.step * large)
            touch (menu.x, menu.y + ((18 + (chosen * menu.step)) * large), menu.wide * large, menu.step * large)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC letter
  PROC letter (VAL BYTE c, INT glyph)
    -- its number in font, -1: a space
    VAL n IS INT c :
    IF
      (n >= (INT '0')) AND (n <= (INT '9'))
        glyph := n - (INT '0')
      (n >= (INT 'A')) AND (n <= (INT 'Z'))
        glyph := (n - (INT 'A')) + 10
      c = '-'
        glyph := 37
      c = '.'
        glyph := 38
      TRUE
        glyph := -1
  :
  --}}}
  --{{{  PROC switch
  PROC switch (VAL INT code, BOOL box, on)
    -- does the line of the menu with this key have a box, and is it on?
    SEQ
      box := TRUE
      CASE code
        #39
          on := paused
        #02, #03, #04
          on := which = (code - 2)
        #21
          on := fast
        #18
          on := flying
        #17
          on := shown
        ELSE
          SEQ
            box := FALSE
            on := FALSE
  :
  --}}}
  --{{{  PROC draw.menu
  PROC draw.menu ([]BYTE line, VAL INT first, y)
    -- the part of the menu on this part of a line
    VAL row IS (y - menu.y) / large :
    INT x0, x1, ink, paper, place, n :
    IF
      ((y < menu.y) OR (row >= menu.high)) OR (((first + (SIZE line)) <= menu.x) OR (first >= (menu.x + (menu.wide * large))))
        SKIP
      TRUE
        SEQ
          x0 := menu.x
          x1 := menu.x + (menu.wide * large)
          IF
            x0 < first
              x0 := first
            TRUE
              SKIP
          IF
            x1 > (first + (SIZE line))
              x1 := first + (SIZE line)
            TRUE
              SKIP
          --{{{  which line of letters?
          n := -1
          place := 0
          paper := c.black
          ink := c.white
          IF
            row < 18
              SKIP
            TRUE
              SEQ
                n := (row - 18) / menu.step
                place := ((row - 18) \ menu.step) - 3
                IF
                  n >= (SIZE menu.lines)
                    n := -1
                  n = chosen
                    SEQ
                      paper := c.gold
                      ink := c.black
                  TRUE
                    SKIP
          --}}}
          SEQ x = x0 FOR x1 - x0
            VAL at IS (x - menu.x) / large :
            VAL col IS at - 28 :
            INT colour, c :
            SEQ
              colour := c.black
              IF
                ((at = 0) OR (at = (menu.wide - 1))) OR ((row = 0) OR (row = (menu.high - 1)))
                  colour := c.gold
                (row >= 6) AND ((row < 13) AND ((at >= 59) AND (at < 107)))
                  --{{{  title
                  VAL title IS "RAYTRACE" :
                  VAL k IS at - 59 :
                  SEQ
                    letter (title[k / 6], c)
                    IF
                      ((k \ 6) < 5) AND (((font[c][row - 6] >> (4 - (k \ 6))) /\ 1) <> 0)
                        colour := c.gold
                      TRUE
                        SKIP
                  --}}}
                (n < 0) OR ((at < 6) OR (at >= (menu.wide - 6)))
                  SKIP
                TRUE
                  SEQ
                    colour := paper
                    IF
                      ((place < 0) OR (place >= 7)) OR ((col < 0) OR ((col >= 126) OR ((col \ 6) = 5)))
                        SKIP
                      TRUE
                        SEQ
                          IF
                            (menu.codes[n] = #13) AND ((col / 6) = 12)
                              c := depth                         -- REFLECTIONS, how many
                            TRUE
                              letter (menu.lines[n][col / 6], c)
                          IF
                            c < 0
                              SKIP
                            ((font[c][place] >> (4 - (col \ 6))) /\ 1) <> 0
                              colour := ink
                            TRUE
                              SKIP
              line[x - first] := BYTE colour
          IF
            n < 0
              SKIP
            TRUE
              BOOL box, on :
              SEQ
                switch (menu.codes[n], box, on)
                IF
                  box
                    tb.menu.box (line, first, y, menu.x + (12 * large), menu.y + ((20 + (n * menu.step)) * large), 9 * large, on, ink, -1)
                  TRUE
                    SKIP
  :
  --}}}
  --{{{  PROC write.bar
  PROC write.bar ()
    -- pictures and rays per second, reflections, transputers
    [bar.size]BYTE string :
    INT at :
    --{{{  PROC put
    PROC put (VAL []BYTE some)
      SEQ
        [string FROM at FOR SIZE some] := some
        at := at + (SIZE some)
    :
    --}}}
    --{{{  PROC number
    PROC number (VAL INT value)
      INT size, rest :
      SEQ
        size := 1
        WHILE (value / size) >= 10
          size := size * 10
        rest := value
        WHILE size > 0
          SEQ
            string[at] := BYTE ((INT '0') + (rest / size))
            at := at + 1
            rest := rest \ size
            size := size / 10
    :
    --}}}
    SEQ
      SEQ i = 0 FOR bar.size
        string[i] := ' '
      at := 0
      IF
        refined
          put ("16 RAYS PER PIXEL")
        fine
          put ("16 RAYS PER PIXEL ...")
        TRUE
          SEQ
            number (speed / 10)
            put (".")
            number (speed \ 10)
            put (" PER SEC  ")
            number (power)
            put ("K RAYS")
      put ("  R")
      number (depth)
      put ("  ")
      number (workers)
      put (" T8")
      --{{{  as pixels
      SEQ j = 0 FOR bar.high
        SEQ i = 0 FOR bar.wide
          bar[j][i] := BYTE c.black
      SEQ n = 0 FOR bar.size
        INT glyph :
        SEQ
          letter (string[n], glyph)
          IF
            glyph < 0
              SKIP
            TRUE
              SEQ r = 0 FOR 7
                SEQ i = 0 FOR 5
                  IF
                    ((font[glyph][r] >> (4 - i)) /\ 1) <> 0
                      bar[r + 2][(4 + (n * 6)) + i] := BYTE c.gold
                    TRUE
                      SKIP
      --}}}
      IF
        shown
          touch (0, high - bar.high, bar.wide, bar.high)
        TRUE
          SKIP
  :
  --}}}

  --{{{  PROC tell
  PROC tell (VAL INT rays.each)
    -- a new scene for all transputers. rays.each: 1, or 4 for 4 x 4, or 0 for one ray for
    -- 2 x 2 pixels
    VAL look.at IS [1.35(REAL32), 1.35(REAL32), 2.1(REAL32)] :
    INT size :
    SEQ
      serial := serial + 1
      scene[s.serial] := serial
      scene[s.fine] := rays.each
      scene[s.wide] := wide
      scene[s.high] := high
      scene[s.depth] := depth
      IF
        rays.each < 4
          SEQ
            make.scene (which, time, scene)
            make.camera (angle, height, away, look.at[which], high, scene)
        TRUE
          SKIP                       -- exactly the one that is on the screen
      size := s.head + (scene[s.balls] * b.size)
      PAR i = 0 FOR 4
        IF
          child[i]
            to.child[i] ! size::scene
          TRUE
            SKIP
  :
  --}}}
  --{{{  INT FUNCTION moving
  INT FUNCTION moving ()
    -- rays as long as something moves
    INT n :
    VALOF
      IF
        fast
          n := 0
        TRUE
          n := 1
      RESULT n
  :
  --}}}
  --{{{  PROC go.on
  PROC go.on (BOOL changed)
    -- time and camera go on. changed: a new picture is needed
    REAL32 step :
    INT new :
    SEQ
      changed := turned
      turned := FALSE
      clock ? new
      step := (REAL32 ROUND (new MINUS last.time)) / ticks.per.second
      last.time := new
      IF
        step > 0.5(REAL32)
          step := 0.5(REAL32)
        TRUE
          SKIP
      IF
        menu
          SKIP
        TRUE
          SEQ
            IF
              paused
                SKIP
              TRUE
                SEQ
                  time := time + step
                  changed := TRUE
            IF
              flying AND (NOT paused)
                angle := angle + (step * 0.3(REAL32))
              TRUE
                SKIP
            --{{{  cursor keys
            IF
              held.key = 0
                SKIP
              TRUE
                SEQ
                  changed := TRUE
                  CASE held.key
                    #4B
                      angle := angle - step
                    #4D
                      angle := angle + step
                    #48
                      height := height + (step * 3.0(REAL32))
                    #50
                      height := height - (step * 3.0(REAL32))
                    #1B, #4E
                      away := away - (step * 4.0(REAL32))
                    ELSE
                      away := away + (step * 4.0(REAL32))
            --}}}
      --{{{  limits. All balls stay within 3.2 of the middle
      IF
        height < 0.5(REAL32)
          height := 0.5(REAL32)
        height > 12.0(REAL32)
          height := 12.0(REAL32)
        TRUE
          SKIP
      IF
        away < 4.5(REAL32)
          away := 4.5(REAL32)
        away > 20.0(REAL32)
          away := 20.0(REAL32)
        TRUE
          SKIP
      IF
        angle > turn
          angle := angle - turn
        angle < 0.0(REAL32)
          angle := angle + turn
        TRUE
          SKIP
      --}}}
  :
  --}}}
  --{{{  PROC measure
  PROC measure ()
    -- one more picture is complete
    INT new, ticks :
    SEQ
      pictures := pictures + 1
      clock ? new
      ticks := new MINUS since
      IF
        ticks > 15625
          REAL32 seconds :
          SEQ
            seconds := (REAL32 ROUND ticks) / ticks.per.second
            speed := INT ROUND ((REAL32 ROUND (pictures * 10)) / seconds)
            power := INT ROUND ((REAL32 ROUND (rays / 1000)) / seconds)
            pictures := 0
            rays := 0
            since := new
            write.bar ()
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC organise
  PROC organise ()
    -- what can be done now? Called after everything that happens
    --{{{  PROC expect
    PROC expect ()
      SEQ
        expected := serial
        missing := tiles
        accept := TRUE
    :
    --}}}
    BOOL changed :
    SEQ
      --{{{  a picture is complete and the PC has the one before it: the next one, please
      IF
        full AND clean
          SEQ
            now := 1 - now
            clean := FALSE
            next.line := 0
            full := FALSE
            measure ()
            IF
              ahead
                SEQ
                  ahead := FALSE
                  expect ()
              TRUE
                SKIP
        TRUE
          SKIP
      --}}}
      IF
        full OR (accept AND (NOT fine))
          SKIP                         -- a picture is on its way
        TRUE
          SEQ
            go.on (changed)
            IF
              changed
                SEQ
                  IF
                    fine OR refined
                      SEQ
                        fine := FALSE
                        refined := FALSE
                        write.bar ()
                        clock ? since
                        pictures := 0
                        rays := 0
                    TRUE
                      SKIP
                  tell (moving ())
                  expect ()
              fine OR (refined OR (NOT clean))
                SKIP
              TRUE
                -- nothing moves: the same once more, but with 16 rays for each pixel
                SEQ
                  fine := TRUE
                  write.bar ()
                  tell (4)
                  expect ()
  :
  --}}}
  --{{{  PROC store.tile
  PROC store.tile (VAL INT number, VAL [tile.words]INT tile)
    -- what is different from the last picture has to go to the PC
    VAL cell IS number \ cells :
    VAL top IS (number / cells) * tile.y :
    VAL place IS (top * line.words) + (cell * (tile.x / 4)) :
    VAL bit IS 1 << (cell /\ 31) :
    VAL part IS cell >> 5 :
    INT to :
    SEQ
      to := 1 - now
      IF
        fine
          to := now                    -- into the picture that can be seen
        TRUE
          SKIP
      exchange (tile, store.at + ((base[now] + place) * 4), store.at + ((base[to] + place) * 4), line.words,
                news.at + (((((to * max.high) + top) * 2) + part) * 4), bit)
      IF
        fine
          clean := FALSE
        TRUE
          SKIP
      missing := missing - 1
      IF
        missing > 0
          SKIP
        fine
          SEQ
            fine := FALSE
            refined := TRUE
            accept := FALSE
            write.bar ()
        TRUE
          SEQ
            full := TRUE
            accept := FALSE
            --{{{  the transputers can begin with the next one if something moves
            BOOL changed :
            SEQ
              go.on (changed)
              IF
                changed
                  SEQ
                    tell (moving ())
                    ahead := TRUE
                TRUE
                  SKIP
            --}}}
  :
  --}}}

  --{{{  PROC do.key
  PROC do.key (VAL INT code)
    --{{{  PROC show.scene
    PROC show.scene (VAL INT number)
      SEQ
        which := number
        turned := TRUE
    :
    --}}}
    --{{{  PROC hold
    PROC hold ()
      -- even a short tap has to move the camera
      SEQ
        held.key := code
        turned := TRUE
        CASE code
          #4B
            angle := angle - 0.08(REAL32)
          #4D
            angle := angle + 0.08(REAL32)
          #48
            height := height + 0.25(REAL32)
          #50
            height := height - 0.25(REAL32)
          #1B, #4E
            away := away - 0.4(REAL32)
          ELSE
            away := away + 0.4(REAL32)
    :
    --}}}
    CASE code
      #01                            -- ESC
        SEQ
          menu := TRUE
          chosen := 0
          held.key := 0
          touch.menu ()
      #39                            -- space
        paused := NOT paused
      #02, #03, #04                  -- 1 2 3
        show.scene (code - 2)
      #13                            -- R
        SEQ
          depth := (depth + 1) \ 6
          turned := TRUE
          write.bar ()
      #21                            -- F
        SEQ
          fast := NOT fast
          turned := TRUE
      #18                            -- O
        flying := NOT flying
      #17                            -- I
        SEQ
          shown := NOT shown
          touch (0, high - bar.high, bar.wide, bar.high)
      #4B, #4D, #48, #50, #1B, #4E, #35, #4A, #0C    -- cursor keys, + and -
        hold ()
      ELSE
        SKIP
  :
  --}}}
  --{{{  PROC close.menu
  PROC close.menu ()
    SEQ
      menu := FALSE
      touch.menu ()
  :
  --}}}
  --{{{  PROC use.menu
  PROC use.menu ()
    -- do what the chosen line says
    INT code :
    SEQ
      code := menu.codes[chosen]
      IF
        chosen < menu.stays
          close.menu ()
        TRUE
          SKIP
      IF
        code = 0
          quit := TRUE
        code = #01
          SKIP
        TRUE
          SEQ
            do.key (code)
            IF
              menu                   -- the box or the number is another one
                touch (menu.x, menu.y + ((18 + (chosen * menu.step)) * large), menu.wide * large, menu.step * large)
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC hear.key
  PROC hear.key (VAL INT code)
    IF
      code >= #80
        IF
          (code /\ #7F) = held.key
            held.key := 0
          TRUE
            SKIP
      NOT menu
        do.key (code)
      code = #01
        close.menu ()
      (code = #1C) OR (code = #39)
        use.menu ()
      code = #48
        INT line :
        SEQ
          line := chosen - 1
          choose (line)
      code = #50
        INT line :
        SEQ
          line := chosen + 1
          choose (line)
      TRUE
        SKIP
  :
  --}}}
  --{{{  PROC hear.mouse
  PROC hear.mouse (VAL INT message)
    VAL new IS message >> 22 :
    VAL x IS message /\ #7FF :
    VAL y IS (message >> 11) /\ #7FF :
    INT line, before, dx, dy :
    BOOL click :
    SEQ
      before := buttons
      buttons := new
      dx := x - mouse.x
      dy := y - mouse.y
      IF
        mouse.x < 0
          SEQ
            dx := 0
            dy := 0
        TRUE
          touch (mouse.x, mouse.y, tb.arrow.x, tb.arrow.y)
      mouse.x := x
      mouse.y := y
      touch (x, y, tb.arrow.x, tb.arrow.y)
      click := ((new /\ 1) <> 0) AND ((before /\ 1) = 0)
      IF
        menu
          --{{{  choose a line
          SEQ
            line := -1
            IF
              (x < menu.x) OR (y < menu.y)
                SKIP
              TRUE
                line := tb.menu.line ((x - menu.x) / large, (y - menu.y) / large, 6, 18, menu.wide - 12, menu.step, SIZE menu.lines)
            IF
              ((new /\ 2) <> 0) AND ((before /\ 2) = 0)
                close.menu ()
              line >= 0
                SEQ
                  choose (line)
                  IF
                    click
                      use.menu ()
                    TRUE
                      SKIP
              click
                close.menu ()          -- beside it
              TRUE
                SKIP
          --}}}
        ((new /\ 2) <> 0) AND ((before /\ 2) = 0)
          paused := NOT paused
        ((new /\ before) /\ 1) = 0
          SKIP
        (dx <> 0) OR (dy <> 0)
          -- the button is held: turn the camera
          SEQ
            angle := angle - (((REAL32 ROUND dx) * 4.0(REAL32)) / (REAL32 ROUND wide))
            height := height + (((REAL32 ROUND dy) * 8.0(REAL32)) / (REAL32 ROUND high))
            turned := TRUE
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC send
  PROC send ()
    -- the next cells that the PC does not have, or nothing
    INT y :
    BOOL urgent :
    SEQ
      y := -1
      urgent := FALSE
      --{{{  around the pointer
      WHILE (y < 0) AND (band < band.end)
        IF
          (news[now][band][0] \/ news[now][band][1]) <> 0
            SEQ
              y := band
              urgent := TRUE
          TRUE
            band := band + 1
      --}}}
      --{{{  or from the top to the bottom, and once more from the top
      IF
        (y >= 0) OR clean
          SKIP
        TRUE
          INT tries :
          SEQ
            tries := 0
            WHILE (y < 0) AND (tries < high)
              IF
                (news[now][next.line][0] \/ news[now][next.line][1]) <> 0
                  y := next.line
                TRUE
                  SEQ
                    tries := tries + 1
                    next.line := next.line + 1
                    IF
                      next.line = high
                        next.line := 0
                      TRUE
                        SKIP
            clean := y < 0
      --}}}
      IF
        y < 0
          out ! b.idle
        TRUE
          --{{{  a block
          VAL room IS block.size / tile.x :
          VAL holes IS 8 :             -- so many cells without news are cheaper than another packet
          [block.size]BYTE block :
          INT line, cell, first, last, count, gap :
          BOOL going :
          SEQ
            --{{{  the first one
            cell := 0
            IF
              news[now][y][0] = 0
                cell := 32
              TRUE
                SKIP
            WHILE ((news[now][y][cell >> 5] >> (cell /\ 31)) /\ 1) = 0
              cell := cell + 1
            --}}}
            first := (y * cells) + cell
            last := first
            line := y
            gap := 0
            count := 0
            going := TRUE
            WHILE going
              INT part, word, bits, some, rest :
              SEQ
                part := cell >> 5
                word := news[now][line][part]
                bits := word >> (cell /\ 31)
                IF
                  bits = 0
                    --{{{  nothing more in this word
                    SEQ
                      rest := cells - cell
                      IF
                        rest > (32 - (cell /\ 31))
                          rest := 32 - (cell /\ 31)
                        TRUE
                          SKIP
                      gap := gap + rest
                      count := count + rest
                      cell := cell + rest
                      going := (gap <= holes) AND (count < room)
                    --}}}
                  TRUE
                    SEQ
                      some := 0                  -- the bits that are sent now
                      WHILE (bits <> 0) AND going
                        SEQ
                          IF
                            (bits /\ 1) = 0
                              gap := gap + 1
                            TRUE
                              SEQ
                                some := some \/ (1 << (cell /\ 31))
                                last := first + count
                                gap := 0
                          bits := bits >> 1
                          cell := cell + 1
                          count := count + 1
                          going := (count < room) AND (gap <= holes)
                      news[now][line][part] := word /\ (BITNOT some)
                IF
                  going AND (cell = cells)
                    SEQ
                      cell := 0
                      line := line + 1
                      -- the next line follows in the video memory if there is no gap
                      going := (line < high) AND ((pitch = wide) AND (NOT urgent))
                  TRUE
                    SKIP
            VAL n IS ((last - first) + 1) * tile.x :
            VAL []BYTE picture RETYPES [store FROM base[now] FOR all.words] :
            VAL x IS (first \ cells) * tile.x :
            SEQ
              [block FROM 0 FOR n] := [picture FROM first * tile.x FOR n]
              --{{{  what lies on the picture, line by line
              INT at, column, size :
              SEQ
                at := 0
                column := x
                line := y
                WHILE at < n
                  SEQ
                    size := wide - column
                    IF
                      size > (n - at)
                        size := n - at
                      TRUE
                        SKIP
                    IF
                      shown AND ((line >= (high - bar.high)) AND (column < bar.wide))
                        INT some :
                        SEQ
                          some := bar.wide - column
                          IF
                            some > size
                              some := size
                            TRUE
                              SKIP
                          [block FROM at FOR some] := [bar[line - (high - bar.high)] FROM column FOR some]
                      TRUE
                        SKIP
                    IF
                      menu
                        draw.menu ([block FROM at FOR size], column, line)
                      TRUE
                        SKIP
                    IF
                      (mouse.x >= 0) AND ((line >= mouse.y) AND (line < (mouse.y + tb.arrow.y)))
                        tb.pointer ([block FROM at FOR size], column, line, mouse.x, mouse.y, c.black, c.white)
                      TRUE
                        SKIP
                    at := at + size
                    column := 0
                    line := line + 1
              --}}}
              out ! b.pixels; x; y; n::block
          --}}}
  :
  --}}}

  SEQ
    --{{{  init
    SEQ i = 0 FOR all.words
      store[i] := (((c.black << 8) \/ c.black) << 16) \/ ((c.black << 8) \/ c.black)
    address.of ([store FROM 0 FOR 2], store.at)
    address.of (news[0][0], news.at)
    base[0] := 0
    base[1] := 0
    IF
      (2 * all.words) <= (SIZE store)
        SEQ
          base[1] := all.words
          SEQ i = all.words FOR all.words
            store[i] := store[0]
      TRUE
        SKIP                           -- only one: a new tile waits until the PC has the old one
    SEQ i = 0 FOR 2
      SEQ j = 0 FOR high
        SEQ
          news[i][j][0] := 0
          news[i][j][1] := 0
    now := 0
    next.line := 0
    band := 0
    band.end := 0
    clean := TRUE
    serial := 0
    expected := 0
    missing := 0
    accept := FALSE
    ahead := FALSE
    full := FALSE
    fine := FALSE
    refined := FALSE
    which := 0
    depth := 4
    time := 0.0(REAL32)
    angle := 0.5(REAL32)
    height := 3.4(REAL32)
    away := 7.8(REAL32)
    paused := FALSE
    fast := TRUE
    flying := FALSE
    turned := TRUE
    held.key := 0
    clock ? last.time
    since := last.time
    pictures := 0
    rays := 0
    speed := 0
    power := 0
    mouse.x := -1
    mouse.y := 0
    buttons := 0
    menu := FALSE
    chosen := 0
    large := 2
    IF
      wide < 640
        large := 1
      TRUE
        SKIP
    menu.x := (wide - (menu.wide * large)) / 2
    menu.y := (high - (menu.high * large)) / 2
    shown := TRUE
    quit := FALSE
    write.bar ()
    --}}}
    organise ()
    WHILE NOT quit
      INT kind, value :
      SEQ
        PRI ALT
          ask ? kind; value
            SEQ
              CASE kind
                e.key
                  hear.key (value)
                e.mouse
                  hear.mouse (value)
                ELSE
                  SKIP
              IF
                quit
                  out ! b.quit
                TRUE
                  send ()
          ALT i = 0 FOR 4
            INT number, n, count :
            [tile.words]INT tile :
            (child[i] AND accept) & from.child[i] ? number; n; count; tile
              IF
                number = expected
                  SEQ
                    rays := rays + count
                    store.tile (n, tile)
                TRUE
                  SKIP                 -- from a picture that nobody wants any more
        organise ()
:
--}}}
