-- GAME.INC - the bay, the dolphin and the fish
-- needs PROTOCOL.INC, LEVEL.INC, PICTURES.INC, SINE.INC, SCREEN.INC, COLOURS.INC and SOUND.INC

--{{{  PROC game
PROC game ([4]CHAN OF REPORTS from.child, [4]CHAN OF ORDERS to.child, VAL [4]BOOL child)
  VAL ticks.per.second IS 15625 :
  VAL frame.time IS ticks.per.second / 60 :

  [world.y][world.x]BYTE world :
  [poses][pose.bytes]BYTE store :

  --{{{  dolphin
  REAL32 px, py, vx, vy :            -- pixels, pixels per second
  REAL32 hx, hy :                    -- where it looks, length 1
  REAL32 roll :                      -- 0: back up when it looks right, 4: when it looks left
  REAL32 beat :
  BOOL in.water, touching :
  BOOL thrown :                      -- it flies in at the beginning
  REAL32 wall.x, wall.y, wall.time :  -- away from the wall the nose has touched, how long it knows that
  --}}}
  --{{{  fish
  VAL fishes IS SIZE fish.at[0] :
  VAL fish.x IS 11 :
  VAL fish.y IS 6 :
  [fishes]REAL32 fx, fy, fv, fear, follow :
  --}}}
  --{{{  drops and bubbles
  VAL drops IS 14 :
  [drops]REAL32 dx, dy, dvx, dvy, life :
  [drops]BOOL bubble :
  INT next.drop :
  REAL32 next.bubble :
  --}}}
  --{{{  the song of the dolphin: points that swim away from its nose
  VAL waves IS 9 :
  [waves]REAL32 wave.x, wave.y, wave.vx, wave.vy, wave.life :
  REAL32 next.song :                 -- seconds until it can sing again
  VAL pings IS 3 :                   -- songs whose light can still be seen in the cave
  [pings]REAL32 ping.x, ping.y, ping.hx, ping.hy, ping.age :
  INT last.ping :
  INT lamps.part :
  --}}}
  --{{{  jellyfish
  VAL jellies IS SIZE jelly.at[0] :
  VAL jelly.x IS SIZE jelly.pictures[0][0] :
  VAL jelly.y IS SIZE jelly.pictures[0] :
  [jellies]REAL32 jx, jy, asleep :
  REAL32 jelly.time, hurt :          -- hurt: seconds until the next sting
  --}}}
  --{{{  mouse
  -- its driver tells the place in a range that is finer than the picture, see TBMOUSE.INC
  BOOL mouse, steers :               -- there is one, and it was the last that was used
  INT mouse.x, mouse.y, buttons :    -- the pointer on the screen
  INT driver.x, driver.y :           -- what the driver said the last time
  VAL pointer.picture IS ["..111..", ".1...1.", "1.....1", "1..1..1", "1.....1", ".1...1.", "..111.."] :
  [SIZE pointer.picture][SIZE pointer.picture[0]]BYTE pointer.image :
  --}}}
  --{{{  sharks
  VAL sharks IS SIZE shark.at[0] :
  VAL shark.x IS SIZE shark.pictures[0][0] :
  VAL shark.y IS SIZE shark.pictures[0] :
  VAL shark.beats IS [0, 1, 2, 1] :
  [sharks]REAL32 kx, ky, kvx, kvy, angry, dizzy, side.k :      -- dizzy: seconds without hunting
  --}}}
  --{{{  calves
  VAL calves IS SIZE calf.at[0] :
  VAL calf.x IS pose.x / 2 :         -- half as big as the dolphin
  [calves]REAL32 ox, oy, ohx, ohy, obeat :
  [calves]BOOL found :
  INT n.found :
  REAL32 stream.time, warned :
  [SIZE vents]INT vent.y :           -- where the ground is
  --}}}
  --{{{  shells and gate
  VAL shells IS SIZE shell.at[0] :
  VAL shell.x IS SIZE shell.picture[0] :
  VAL shell.y IS SIZE shell.picture :
  [shells]INT sx, sy :
  [shells]REAL32 glow :
  [shells]BOOL awake :               -- crystals of the cave
  VAL gate.wide IS 20 :
  VAL gate.most IS 128 :             -- lines
  INT gate.y, gate.high :
  [gate.most][gate.wide]BYTE gate.closed, gate.free :
  INT gate.open :                    -- so many lines are free
  [screens]INT gate.shown :          -- the same on each of the three screens
  REAL32 gate.move :
  INT known :                        -- so many notes of the song were right
  BOOL solved, heard :
  INT hints :
  REAL32 humming :                   -- time in the song of the gate, below 0: quiet
  --}}}
  --{{{  ice
  VAL plate.x IS 56 :
  VAL plate.y IS 12 :
  VAL plate.top IS surface[ice] - 3 :
  [SIZE plates][plate.y][plate.x]BYTE plate.free :     -- what is there without the thin ice
  [SIZE plates]BOOL broken :
  [screens][SIZE plates]BOOL plate.shown :             -- the screen shows it as it is
  [SIZE loose[0]]REAL32 icy, icy.home, icy.speed, icy.shake, icy.rest :         -- its upper end
  INT falls :                        -- 0: icicles, 1: stones, -1: nothing falls in this level
  VAL icicle.x IS SIZE icicle.picture[0] :
  VAL icicle.y IS SIZE icicle.picture :
  --}}}
  --{{{  the golden sun, a ball
  VAL ball.size IS 17 :
  REAL32 bx, by, bvx, bvy :
  REAL32 chase :                     -- so long it follows the song
  BOOL played :                      -- the dolphin has touched it
  --}}}
  --{{{  time travel
  VAL tree.x IS 45 :                 -- what a sprout becomes
  VAL tree.y IS 46 :
  BOOL in.ring :
  INT journeys :
  --}}}
  --{{{  the machine, and the end
  [cores]BOOL core.on :
  [cores]REAL32 core.flash :         -- it was just hit
  [cores]REAL32 core.next :          -- seconds until it wakes a neighbour, below 0: never
  INT n.on :
  REAL32 no.link :                   -- until the text comes again
  REAL32 final :                     -- seconds since all are awake, below 0: not yet
  BOOL shades.known :
  INT credit, way.now :              -- next line of the credits, next point of the way
  REAL32 credit.time, way.time :
  VAL last.way IS [[450, 180], [500, 250], [535, 60], [546, 285], [572, 338], [671, 338], [740, 290], [800, 60], [862, 186],
                   [930, 60], [1040, 290], [960, 350], [870, 350], [740, 335], [671, 338], [572, 338], [546, 290],
                   [490, 60], [410, 190], [330, 170]] :
  --}}}
  --{{{  story
  VAL m.play IS 0 :
  VAL m.air  IS 1 :
  VAL m.end  IS 2 :
  INT mode :
  BOOL over :                        -- the level is finished
  INT next.level :
  REAL32 fade, fade.goal, fade.play :          -- daylight
  REAL32 air, next.beep :                      -- 1: full
  INT text.number, text.then :
  REAL32 text.time :
  --}}}
  REAL32 cx, cy :                    -- upper left corner of the view
  INT view.left, view.top :
  INT dice :

  --{{{  REAL32 FUNCTION limit
  REAL32 FUNCTION limit (VAL REAL32 value, low, high)
    REAL32 result :
    VALOF
      IF
        value < low
          result := low
        value > high
          result := high
        TRUE
          result := value
      RESULT result
  :
  --}}}
  --{{{  INT FUNCTION distance
  INT FUNCTION distance (VAL INT a, b)
    INT n :
    VALOF
      IF
        a > b
          n := a - b
        TRUE
          n := b - a
      RESULT n
  :
  --}}}
  --{{{  PROC random
  PROC random (REAL32 r)
    -- -1 .. 1
    SEQ
      dice := ((dice * 1309) + 13849) /\ #FFFF
      r := ((REAL32 ROUND (dice >> 4)) / 2048.0(REAL32)) - 1.0(REAL32)
  :
  --}}}
  --{{{  BOOL FUNCTION solid
  BOOL FUNCTION solid (VAL REAL32 x, y)
    -- sand or rock? The picture knows it
    BOOL result :
    VALOF
      VAL i IS INT ROUND x :
      VAL j IS INT ROUND y :
      IF
        (i < 0) OR ((i >= world.x) OR (j >= world.y))
          result := TRUE
        j < 0
          result := FALSE
        TRUE
          VAL c IS INT world[j][i] :
          IF
            lev = cave
              result := ((c >= c.lamps) AND (((c - c.lamps) \ shades) <> 0)) OR ((c >= gate.first[cave]) AND (c < (gate.first[cave] + 8)))
            TRUE
              result := ((c >= c.sand) AND (c < c.coral)) OR ((c >= c.caustic) AND (c < c.foam))
      RESULT result
  :
  --}}}

  --{{{  painting: figures into the picture, send what has changed, take them out again
  -- The areas that each of the three screens still shows from the last time
  -- behind the dolphin: shells, lamps of the gate, jellyfish, fish
  VAL s.shell IS 0 :
  VAL s.lamp  IS s.shell + shells :
  VAL s.jelly IS s.lamp + (SIZE song) :
  VAL s.shark IS s.jelly + jellies :
  VAL s.calf  IS s.shark + sharks :
  VAL s.fish  IS s.calf + calves :
  VAL s.ice   IS s.fish + fishes :
  VAL s.ball  IS s.ice + (SIZE loose[0]) :
  VAL s.tree  IS s.ball + 1 :
  VAL s.drop  IS s.tree + shells :
  VAL s.wave  IS s.drop + drops :
  VAL s.air   IS s.wave + waves :
  VAL s.speed IS s.air + 1 :
  VAL s.text  IS s.speed + 1 :
  VAL s.menu  IS s.text + 1 :
  VAL s.point IS s.menu + 1 :
  VAL slots   IS s.point + 1 :
  [screens][slots]INT old.look :     -- same place and same look: nothing to send
  [slots]INT look :
  [screens][slots][4]INT old :       -- x, y, width, height. Width 0: nothing
  [screens]INT old.top :             -- of the dolphin
  [screens]INT old.first, old.end :  -- lines of it with something, end: the next one
  [screens][pose.x]INT old.left, old.right :         -- in each line, left > right: nothing
  INT screen :

  [pose.x][pose.x]BYTE figure, behind :
  [angles]REAL32 way.x, way.y :      -- the directions of the poses
  INT unpacked :                     -- which pose is in figure
  INT figure.x, figure.y :
  INT box.x, box.y, box.wide, box.high :     -- the part of figure that is not empty
  [pose.x]INT new.left, new.right :
  [slots][4]INT area :
  VAL under.size IS 32200 :          -- what is under the figures, one after the other
  [under.size]BYTE under :
  [slots]INT under.at :
  INT under.used :
  [2][fish.y][fish.x]BYTE fish.image :                 -- to the right, to the left
  [shells][2][shell.y][shell.x]BYTE shell.image :      -- quiet, singing
  [2][2][jelly.y][jelly.x]BYTE jelly.image :           -- awake, asleep
  [2][11][(text.size * 6) + 5]BYTE letters :           -- of the text, pictures per second
  [2]INT letters.how, letters.wide :
  [3][2][shark.y][shark.x]BYTE shark.image :
  [SIZE eyes.picture][SIZE eyes.picture[0]]BYTE eyes.image :
  [icicle.y][icicle.x]BYTE icicle.image :
  [ball.size][ball.size]BYTE ball.image :
  [tree.y][tree.x]BYTE tree.image :
  [calves][calf.x][calf.x]BYTE calf.image :
  [calves]INT calf.pose :                              -- which one is in calf.image
  [calves][4]INT calf.part :                           -- where its pixels are: x, y, width, height

  --{{{  PROC unpack
  PROC unpack (VAL INT number, VAL BOOL mirror)
    -- eight pixels of 4 bits in a word become eight bytes in two words. Most words are
    -- empty. Also finds the first and the last pixel of each line, to two pixels
    VAL [pose.x][pose.x / 8]INT pose RETYPES store[number] :
    VAL most IS (pose.x / 8) - 1 :
    VAL empty IS pose.x :
    INT left, right, top, low :
    SEQ
      left := pose.x
      right := 0
      top := pose.x
      low := 0
      SEQ j = 0 FOR pose.x
        VAL line IS pose[j] :
        INT first, last, to :
        SEQ
          first := empty
          last := -1
          to := 0
          [pose.x / 4]INT words RETYPES figure[j] :
          SEQ i = 0 FOR pose.x / 8
            INT w :
            SEQ
              IF
                mirror
                  w := line[most - i]
                TRUE
                  w := line[i]
              IF
                w = 0
                  SEQ
                    words[to] := 0
                    words[to + 1] := 0
                TRUE
                  VAL low IS w /\ #FFFF :
                  VAL high IS w >> 16 :
                  SEQ
                    IF
                      mirror
                        SEQ
                          words[to] := (((high /\ #F) << 24) \/ ((high /\ #F0) << 12)) \/
                                                 ((high /\ #F00) \/ (high >> 12))
                          words[to + 1] := (((low /\ #F) << 24) \/ ((low /\ #F0) << 12)) \/
                                                     ((low /\ #F00) \/ (low >> 12))
                      TRUE
                        SEQ
                          words[to] := ((low /\ #F) \/ ((low /\ #F0) << 4)) \/
                                                 (((low /\ #F00) << 8) \/ ((low /\ #F000) << 12))
                          words[to + 1] := ((high /\ #F) \/ ((high /\ #F0) << 4)) \/
                                                     (((high /\ #F00) << 8) \/ ((high /\ #F000) << 12))
                    IF
                      first = empty
                        first := i
                      TRUE
                        SKIP
                    last := i
              to := to + 2
          IF
            last < 0
              SEQ
                new.left[j] := empty
                new.right[j] := -1
            TRUE
              SEQ
                first := first * 8
                last := (last * 8) + 7
                WHILE (figure[j][first] = (0(BYTE))) AND (figure[j][first + 1] = (0(BYTE)))
                  first := first + 2
                WHILE (figure[j][last] = (0(BYTE))) AND (figure[j][last - 1] = (0(BYTE)))
                  last := last - 2
                new.left[j] := first
                new.right[j] := last
                IF
                  first < left
                    left := first
                  TRUE
                    SKIP
                IF
                  last > right
                    right := last
                  TRUE
                    SKIP
                IF
                  top = pose.x
                    top := j
                  TRUE
                    SKIP
                low := j
      box.x := left
      box.y := top
      box.wide := (right + 1) - left
      box.high := (low + 1) - top
  :
  --}}}
  --{{{  PROC nearest
  PROC nearest (VAL REAL32 x, y, INT angle)
    -- which of the painted directions?
    VAL ax IS ABS (x) :
    REAL32 best :
    SEQ
      best := -2.0(REAL32)
      angle := 8
      SEQ a = 0 FOR angles
        VAL fits IS (ax * way.x[a]) - (y * way.y[a]) :
        IF
          fits > best
            SEQ
              best := fits
              angle := a
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC small.pose
  PROC small.pose (VAL INT c, number, VAL BOOL mirror)
    -- every second pixel of every second line for a calf, and where its edges are, to
    -- four pixels. The left one of two pixels is the lower half of a byte, so four at a time
    VAL [pose.x][pose.x / 8]INT pose RETYPES store[number] :
    VAL most IS (calf.x / 4) - 1 :
    INT x0, x1, y0, y1 :
    SEQ
      x0 := calf.x
      x1 := -1
      y0 := calf.x
      y1 := -1
      SEQ j = 0 FOR calf.x
        VAL line IS pose[j + j] :
        [calf.x / 4]INT to RETYPES calf.image[c][j] :
        INT first, last :
        SEQ
          first := calf.x
          last := -1
          SEQ i = 0 FOR calf.x / 4
            INT w :
            SEQ
              IF
                mirror
                  w := line[most - i] /\ #0F0F0F0F
                TRUE
                  w := line[i] /\ #0F0F0F0F
              IF
                w = 0
                  to[i] := 0
                TRUE
                  SEQ
                    IF
                      mirror
                        to[i] := ((w << 24) \/ ((w /\ #FF00) << 8)) \/ (((w >> 8) /\ #FF00) \/ (w >> 24))
                      TRUE
                        to[i] := w
                    IF
                      last < 0
                        first := i
                      TRUE
                        SKIP
                    last := i
          IF
            last < 0
              SKIP
            TRUE
              SEQ
                IF
                  (first * 4) < x0
                    x0 := first * 4
                  TRUE
                    SKIP
                IF
                  ((last * 4) + 3) > x1
                    x1 := (last * 4) + 3
                  TRUE
                    SKIP
                IF
                  y1 < 0
                    y0 := j
                  TRUE
                    SKIP
                y1 := j
      calf.part[c] := [x0, y0, (x1 - x0) + 1, (y1 - y0) + 1]
  :
  --}}}
  --{{{  PROC choose.pose
  PROC choose.pose ()
    -- which picture fits best to the direction?
    INT angle, kind, r :
    BOOL mirror :
    SEQ
      mirror := hx < 0.0(REAL32)
      nearest (hx, hy, angle)
      r := INT ROUND roll
      IF
        mirror
          r := 4 - r
        TRUE
          SKIP
      IF
        r = 0
          kind := (INT TRUNC beat) \ beats
        TRUE
          kind := beats + (r - 1)
      VAL number IS (angle * kinds) + kind :
      VAL which IS number + (poses * (INT mirror)) :
      IF
        which = unpacked
          SKIP
        TRUE
          SEQ
            unpack (number, mirror)
            unpacked := which
      figure.x := (INT ROUND px) - (pose.x / 2)
      figure.y := (INT ROUND py) - (pose.x / 2)
      IF
        figure.x < 0
          figure.x := 0
        figure.x > (world.x - pose.x)
          figure.x := world.x - pose.x
        TRUE
          SKIP
      IF
        figure.y < 0
          figure.y := 0
        figure.y > (world.y - pose.x)
          figure.y := world.y - pose.x
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC place
  PROC place (VAL INT slot, x, y, wide, high, how)
    -- the figure of this slot is here. Nothing if nobody can see it
    BOOL seen :
    SEQ
      seen := ((x > (view.left - (wide + 4))) AND (x < (view.left + (view.x + 4)))) AND
              ((y > (view.top - (high + 4))) AND (y < (view.top + (view.y + 4))))
      seen := seen AND (((x >= 0) AND (y >= 0)) AND (((x + wide) <= world.x) AND ((y + high) <= world.y)))
      seen := seen AND ((under.used + (wide * high)) <= under.size)
      area[slot][0] := x
      area[slot][1] := y
      area[slot][3] := high
      look[slot] := how
      IF
        seen
          SEQ
            area[slot][2] := wide
            under.at[slot] := under.used
            SEQ j = y FOR high
              SEQ
                [under FROM under.used FOR wide] := [world[j] FROM x FOR wide]
                under.used := under.used + wide
        TRUE
          area[slot][2] := 0
  :
  --}}}
  --{{{  PROC prepare
  PROC prepare (VAL [][]BYTE picture, VAL INT colour, VAL BOOL mirror, bright, [][]BYTE image)
    -- a figure of letters becomes pixels, 0: transparent
    VAL wide IS SIZE picture[0] :
    SEQ j = 0 FOR SIZE picture
      SEQ i = 0 FOR wide
        INT c, to :
        SEQ
          to := i
          IF
            mirror
              to := (wide - 1) - i
            TRUE
              SKIP
          c := (INT picture[j][i]) - (INT '1')
          IF
            c < 0
              image[j][to] := 0(BYTE)
            bright AND (c > 4)
              image[j][to] := BYTE (colour + 7)
            bright
              image[j][to] := BYTE ((colour + c) + 3)
            TRUE
              image[j][to] := BYTE (colour + c)
  :
  --}}}
  --{{{  PROC draw
  PROC draw (VAL INT slot, VAL [][]BYTE image)
    IF
      area[slot][2] = 0
        SKIP
      TRUE
        DRAW2D (image, 0, 0, world, area[slot][0], area[slot][1], area[slot][2], area[slot][3])
  :
  --}}}
  --{{{  PROC write
  PROC write (VAL INT which, slot, VAL []BYTE text, VAL INT x, y, how)
    -- in the middle of the screen, or if x >= 0 in a dark box there. The letters are only
    -- painted if how has changed
    VAL lines IS SIZE letters[which] :
    INT left :
    SEQ
      IF
        letters.how[which] = how
          SKIP
        TRUE
          INT n :
          SEQ
            letters.how[which] := how
            n := SIZE text
            WHILE text[n - 1] = ' '
              n := n - 1
            letters.wide[which] := (n * 6) + 5
            SEQ j = 0 FOR lines
              SEQ i = 0 FOR letters.wide[which]
                IF
                  x < 0
                    letters[which][j][i] := 0(BYTE)
                  TRUE
                    letters[which][j][i] := BYTE c.shadow
            SEQ k = 0 FOR n
              VAL at IS 3 + (k * 6) :
              INT number :
              SEQ
                number := INT text[k]
                IF
                  (number >= (INT 'A')) AND (number <= (INT 'Z'))
                    number := (number - (INT 'A')) + 10
                  (number >= (INT '0')) AND (number <= (INT '9'))
                    number := number - (INT '0')
                  number = (INT '.')
                    number := 38
                  number = (INT '?')
                    number := 40
                  TRUE
                    number := -1
                IF
                  number < 0
                    SKIP
                  TRUE
                    SEQ j = 0 FOR 7
                      SEQ i = 0 FOR 5
                        IF
                          ((font[number][j] >> (4 - i)) /\ 1) <> 0
                            SEQ
                              letters[which][j + 2][at + i] := BYTE c.text
                              letters[which][j + 3][(at + i) + 1] := BYTE c.shadow
                          TRUE
                            SKIP
      left := view.left + x
      IF
        x < 0
          left := view.left + ((view.x - letters.wide[which]) / 2)
        TRUE
          SKIP
      IF
        x < 0                                  -- no box: only the lines with letters
          SEQ
            place (slot, left, view.top + y, letters.wide[which], 8, how)
            draw (slot, [letters[which] FROM 2 FOR 8])
        TRUE
          SEQ
            place (slot, left, view.top + y, letters.wide[which], lines, how)
            draw (slot, letters[which])
  :
  --}}}
  --{{{  PROC paint.menu
  -- While the menu is open the picture stands still: it stays in world as it is, and only
  -- the lines of the menu that change and the pointer are painted again
  INT menu.line :
  BOOL frozen :                      -- the picture with the menu is in world
  INT under.frozen :
  [menu.lines]INT line.look :        -- how each line looks in world, 0: no menu
  --{{{  BOOL FUNCTION is.on
  BOOL FUNCTION is.on (VAL INT n)
    -- the cross in the box: sound, pictures per second, and the level that is played
    BOOL result :
    VALOF
      IF
        n = 1
          result := sound
        n = 2
          result := show.speed
        TRUE
          result := n = (4 + lev)
      RESULT result
  :
  --}}}
  --{{{  INT FUNCTION look.of
  INT FUNCTION look.of (VAL INT n)
    INT result :
    VALOF
      result := (1 + (INT (n = menu.line))) + (2 * (INT is.on (n)))
      RESULT result
  :
  --}}}
  --{{{  BOOL FUNCTION same.state
  BOOL FUNCTION same.state (VAL INT n)
    -- the box has not changed
    BOOL result :
    VALOF
      result := ((line.look[n] - 1) >> 1) = ((look.of (n) - 1) >> 1)
      RESULT result
  :
  --}}}
  --{{{  PROC menu.rows
  PROC menu.rows (VAL INT n, INT from, number)
    -- which rows belong to this line, the first and the last one have the edge
    SEQ
      from := (n * 12) + 3
      number := 12
      IF
        n = 0
          SEQ
            from := 0
            number := 15
        n = (menu.lines - 1)
          number := 16
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC paint.line
  PROC paint.line (VAL INT n)
    VAL left IS area[s.menu][0] :
    VAL top IS area[s.menu][1] :
    VAL wide IS area[s.menu][2] :
    VAL high IS area[s.menu][3] :
    [menu.x]BYTE plain :
    [menu.wide]BYTE text :
    INT from, number :
    SEQ
      menu.rows (n, from, number)
      SEQ j = from FOR number
        VAL here IS (n = menu.line) AND ((j >= ((n * 12) + 3)) AND (j < ((n * 12) + 15))) :
        INT colour :
        SEQ
          colour := c.shadow
          IF
            (j = 0) OR (j = (high - 1))
              colour := c.text
            here
              colour := c.body + 3
            TRUE
              SKIP
          SEQ i = 0 FOR wide
            plain[i] := BYTE colour
          plain[0] := BYTE c.text
          plain[wide - 1] := BYTE c.text
          [world[top + j] FROM left FOR wide] := [plain FROM 0 FOR wide]
      text := menu.text[n]
      IF
        ((n = 0) OR (n = 3)) OR (n = (menu.lines - 1))
          SKIP                               -- it only does something: no box
        TRUE
          VAL y IS (top + 5) + (n * 12) :
          SEQ j = y FOR 9
            tb.menu.box (world[j], 0, j, left + 6, y, 9, is.on (n), c.text, -1)
      SEQ k = 0 FOR menu.wide
        INT number :
        SEQ
          number := INT text[k]
          IF
            number = (INT ' ')
              number := -1
            number >= (INT 'A')
              number := (number - (INT 'A')) + 10
            TRUE
              number := number - (INT '0')
          IF
            number < 0
              SKIP
            TRUE
              SEQ j = 0 FOR 7
                SEQ i = 0 FOR 5
                  IF
                    ((font[number][j] >> (4 - i)) /\ 1) <> 0
                      world[((top + 6) + (n * 12)) + j][((left + (6 + menu.box)) + (k * 6)) + i] := BYTE c.text
                    TRUE
                      SKIP
      line.look[n] := look.of (n)
  :
  --}}}
  PROC paint.menu ()
    VAL wide IS menu.x :
    VAL high IS (menu.lines * 12) + 7 :
    SEQ
      place (s.menu, view.left + ((view.x - wide) / 2), view.top + ((view.y - high) / 2), wide, high, 0)
      IF
        area[s.menu][2] = 0
          SKIP
        TRUE
          SEQ n = 0 FOR menu.lines
            paint.line (n)
  :
  --}}}
  --{{{  PROC start.images
  PROC start.images ()
    -- the colours of the figures depend on the level
    SEQ
      prepare (fish.picture, fish.first[lev], FALSE, FALSE, fish.image[0])
      prepare (fish.picture, fish.first[lev], TRUE, FALSE, fish.image[1])
      SEQ n = 0 FOR shells
        IF
          lev = city
            SEQ k = 0 FOR 2
              prepare (bowl.pictures[k], c.coral + 8, FALSE, FALSE, shell.image[n][k])
          lev = time
            SEQ                              -- they glitter like the rings
              prepare (sprout.pictures[0], c.glitter, FALSE, FALSE, shell.image[n][0])
              prepare (sprout.pictures[1], c.coral + 8, FALSE, FALSE, shell.image[n][1])
          TRUE
            SEQ
              prepare (shell.picture, shell.colour[lev][n], FALSE, FALSE, shell.image[n][0])
              prepare (shell.picture, shell.colour[lev][n], FALSE, TRUE, shell.image[n][1])
      SEQ n = 0 FOR 2
        IF
          lev = time
            SEQ
              prepare (ammonite.pictures[n], red.first[lev], FALSE, FALSE, jelly.image[0][n])
              prepare (ammonite.pictures[n], c.cloud, FALSE, FALSE, jelly.image[1][n])
          TRUE
            SEQ
              prepare (jelly.pictures[n], red.first[lev], FALSE, FALSE, jelly.image[0][n])
              prepare (jelly.pictures[n], c.cloud, FALSE, FALSE, jelly.image[1][n])
      --{{{  the big coral: arms from the middle of the lower edge, a fan
      SEQ j = 0 FOR tree.y
        SEQ i = 0 FOR tree.x
          VAL up IS (tree.y - 1) - j :
          VAL side.up IS i - (tree.x / 2) :
          VAL aside IS distance (i, tree.x / 2) :
          VAL far IS (aside * aside) + (up * up) :
          VAL slope IS (aside * 64) / ((aside + up) + 1) :     -- 0: up, 64: flat
          VAL arm IS (slope + (((up * 5) /\ 7) >> 1)) \ 11 :
          INT n :
          SEQ
            n := (far / 340) + 2
            IF
              side.up < 0
                n := n + 1
              TRUE
                SKIP
            IF
              n > 7
                n := 7
              TRUE
                SKIP
            IF
              (up < 9) AND (aside < 3)
                tree.image[j][i] := BYTE ((c.coral + 8) + (3 - aside))
              ((aside * aside) + ((up - 24) * (up - 24))) > 490
                tree.image[j][i] := 0(BYTE)
              (arm < 4) OR ((arm < 6) AND (far > 900))
                tree.image[j][i] := BYTE ((c.coral + 8) + n)
              (far > 250) AND (((up + side.up) /\ 7) = 0)
                tree.image[j][i] := BYTE ((c.coral + 8) + (n - 2))
              TRUE
                tree.image[j][i] := 0(BYTE)
      --}}}
      prepare (pointer.picture, c.text, FALSE, FALSE, pointer.image)
      IF
        lev = city
          prepare (stone.picture, c.rock, FALSE, FALSE, icicle.image)
        TRUE
          prepare (icicle.picture, c.coral + 8, FALSE, FALSE, icicle.image)
      --{{{  the ball: bright at the upper left, with a ring of rays
      SEQ j = 0 FOR ball.size
        SEQ i = 0 FOR ball.size
          VAL x IS i - 8 :
          VAL y IS j - 8 :
          VAL far IS (x * x) + (y * y) :
          VAL aside IS ((x + 3) * (x + 3)) + ((y + 3) * (y + 3)) :
          INT n :
          SEQ
            n := 7 - (aside / 24)
            IF
              n < 1
                n := 1
              TRUE
                SKIP
            IF
              ((far > 18) AND (far < 30)) AND (n > 2)
                n := n - 2
              TRUE
                SKIP
            IF
              far > 70
                ball.image[j][i] := 0(BYTE)
              far > 56
                ball.image[j][i] := BYTE (c.coral + 8)
              TRUE
                ball.image[j][i] := BYTE ((c.coral + 8) + n)
      --}}}
      prepare (eyes.picture, fish.first[lev], FALSE, FALSE, eyes.image)
  :
  --}}}
  --{{{  PROC paint
  PROC paint (VAL INT frames)
    SEQ
      under.used := 0
      --{{{  shells
      SEQ n = 0 FOR shells
        -- now and then it glitters, so nobody takes it for a coral
        VAL blink IS (INT TRUNC ((jelly.time * 5.0(REAL32)) + (REAL32 ROUND (n * 4)))) \ 12 :
        VAL bright IS ((glow[n] > 0.0(REAL32)) OR ((blink = 0) AND (lev <> city))) OR awake[n] :
        SEQ
          place (s.shell + n, sx[n], sy[n], shell.x, shell.y, INT bright)
          draw (s.shell + n, shell.image[n][INT bright])
      --}}}
      --{{{  what has grown since long ago
      SEQ n = 0 FOR shells
        IF
          (lev = time) AND awake[n]
            SEQ
              place (s.tree + n, ((sx[n] + (shell.x / 2)) + half) - (tree.x / 2), (sy[n] + shell.y) - tree.y, tree.x, tree.y, 0)
              draw (s.tree + n, tree.image)
          TRUE
            area[s.tree + n][2] := 0
      --}}}
      --{{{  lamps of the gate
      SEQ n = 0 FOR SIZE song
        VAL slot IS s.lamp + n :
        INT level :
        SEQ
          level := 2
          IF
            solved OR (n < known)
              level := 7
            (humming >= 0.0(REAL32)) AND ((INT TRUNC (humming * 2.0(REAL32))) = n)
              level := 7
            TRUE
              SKIP
          IF
            (gate.open > 0) OR (gate.high = 0)
              area[slot][2] := 0
            TRUE
              SEQ
                place (slot, gate.x[lev] + 5, (gate.y + ((gate.high * (n + 1)) / 4)) - 5, 10, 10, level)
                IF
                  area[slot][2] = 0
                    SKIP
                  TRUE
                    VAL round IS [3, 1, 1, 0, 0, 0, 0, 1, 1, 3] :
                    SEQ j = 0 FOR 10
                      SEQ i = round[j] FOR 10 - (2 * round[j])
                        IF
                          ((j = 0) OR (j = 9)) OR ((i = round[j]) OR (i = (9 - round[j])))
                            world[area[slot][1] + j][area[slot][0] + i] := BYTE gate.edge[lev]
                          TRUE
                            world[area[slot][1] + j][area[slot][0] + i] := BYTE (shell.colour[lev][song[n]] + level)
      --}}}
      --{{{  jellyfish
      SEQ n = 0 FOR jellies
        INT which, calm :
        SEQ
          which := (INT TRUNC ((jelly.time * 1.6(REAL32)) + (REAL32 ROUND n))) /\ 1
          calm := 0
          IF
            asleep[n] > 0.0(REAL32)
              SEQ
                which := 1
                calm := 1
            TRUE
              SKIP
          IF
            (lev = machine) AND (calm = 1)
              area[s.jelly + n][2] := 0      -- this shadow is gone
            TRUE
              SEQ
                place (s.jelly + n, (INT ROUND jx[n]) - (jelly.x / 2), (INT ROUND jy[n]) - (jelly.y / 2),
                       jelly.x, jelly.y, calm + (2 * which))
                draw (s.jelly + n, jelly.image[calm][which])
      --}}}
      --{{{  sharks
      SEQ n = 0 FOR sharks
        VAL left IS side.k[n] < 0.0(REAL32) :
        VAL beat IS (INT TRUNC ((jelly.time * 4.0(REAL32)) + (REAL32 ROUND n))) /\ 3 :
        VAL which IS shark.beats[beat] :
        SEQ
          IF
            (lev = cave) AND (ping.age[last.ping] > 1.8(REAL32))
              --{{{  only its eyes, and they blink
              IF
                ((INT TRUNC ((jelly.time * 6.0(REAL32)) + (REAL32 ROUND (n * 9)))) \ 17) = 0
                  area[s.shark + n][2] := 0
                TRUE
                  SEQ
                    place (s.shark + n, (INT ROUND (kx[n] + (side.k[n] * 15.0(REAL32)))) - 3, (INT ROUND ky[n]) - 3,
                           SIZE eyes.picture[0], SIZE eyes.picture, 99)
                    draw (s.shark + n, eyes.image)
              --}}}
            TRUE
              SEQ
                place (s.shark + n, (INT ROUND kx[n]) - (shark.x / 2), (INT ROUND ky[n]) - 9,
                       shark.x, shark.y, (2 * which) + (INT left))
                draw (s.shark + n, shark.image[which][INT left])
      --}}}
      --{{{  calves
      SEQ c = 0 FOR calves
        VAL x IS (INT ROUND ox[c]) - (calf.x / 2) :
        VAL y IS (INT ROUND oy[c]) - (calf.x / 2) :
        VAL slot IS s.calf + c :
        IF
          ((x < (view.left - 40)) OR (x > (view.left + 330))) OR ((y < (view.top - 40)) OR (y > (view.top + 210)))
            area[slot][2] := 0
          TRUE
            VAL mirror IS ohx[c] < 0.0(REAL32) :
            INT angle, which :
            SEQ
              nearest (ohx[c], ohy[c], angle)
              angle := (angle * kinds) + ((INT TRUNC obeat[c]) \ beats)
              which := angle + (poses * (INT mirror))
              IF
                which = calf.pose[c]
                  SKIP
                TRUE
                  SEQ
                    small.pose (c, angle, mirror)
                    calf.pose[c] := which
              place (slot, x + calf.part[c][0], y + calf.part[c][1], calf.part[c][2], calf.part[c][3], which)
              IF
                area[slot][2] = 0
                  SKIP
                TRUE
                  DRAW2D (calf.image[c], calf.part[c][0], calf.part[c][1], world, area[slot][0], area[slot][1],
                          area[slot][2], area[slot][3])
      --}}}
      --{{{  fish
      SEQ f = 0 FOR fishes
        VAL left IS fv[f] < 0.0(REAL32) :
        SEQ
          place (s.fish + f, (INT ROUND fx[f]) - 5, (INT ROUND fy[f]) - 3, fish.x, fish.y, INT left)
          draw (s.fish + f, fish.image[INT left])
      --}}}
      --{{{  icicles
      SEQ n = 0 FOR SIZE loose[0]
        IF
          falls < 0
            area[s.ice + n][2] := 0
          icy.rest[n] > 0.0(REAL32)
            area[s.ice + n][2] := 0
          TRUE
            VAL aside IS ((INT TRUNC (icy.shake[n] * 24.0(REAL32))) /\ 1) :
            SEQ
              place (s.ice + n, (loose[falls][n][0] - (icicle.x / 2)) + aside, INT ROUND icy[n], icicle.x, icicle.y, 0)
              draw (s.ice + n, icicle.image)
      --}}}
      --{{{  ball
      IF
        lev = city
          SEQ
            place (s.ball, (INT ROUND bx) - 8, (INT ROUND by) - 8, ball.size, ball.size, 0)
            draw (s.ball, ball.image)
        TRUE
          area[s.ball][2] := 0
      --}}}
      --{{{  dolphin
      choose.pose ()
      MOVE2D (world, figure.x + box.x, figure.y + box.y, behind, 0, 0, box.wide, box.high)
      DRAW2D (figure, box.x, box.y, world, figure.x + box.x, figure.y + box.y, box.wide, box.high)
      --}}}
      --{{{  drops
      SEQ d = 0 FOR drops
        VAL slot IS s.drop + d :
        IF
          life[d] > 0.0(REAL32)
            SEQ
              place (slot, INT ROUND dx[d], INT ROUND dy[d], 2, 2, INT bubble[d])
              IF
                area[slot][2] = 0
                  SKIP
                TRUE
                  VAL x IS area[slot][0] :
                  VAL y IS area[slot][1] :
                  SEQ
                    world[y][x] := BYTE foam[lev]
                    world[y][x + 1] := BYTE (foam[lev] + 1)
                    world[y + 1][x] := BYTE (foam[lev] + 1)
                    IF
                      bubble[d]
                        SKIP
                      TRUE
                        world[y + 1][x + 1] := BYTE foam[lev]
          TRUE
            area[slot][2] := 0
      --}}}
      --{{{  the song
      SEQ w = 0 FOR waves
        VAL slot IS s.wave + w :
        IF
          wave.life[w] > 0.0(REAL32)
            SEQ
              place (slot, (INT ROUND wave.x[w]) - 1, (INT ROUND wave.y[w]) - 1, 3, 3, 0)
              IF
                area[slot][2] = 0
                  SKIP
                TRUE
                  VAL x IS area[slot][0] :
                  VAL y IS area[slot][1] :
                  SEQ
                    [world[y] FROM x + 1 FOR 1] := [BYTE (foam[lev] + 1)]
                    [world[y + 1] FROM x FOR 3] := [BYTE (foam[lev] + 1), BYTE foam[lev], BYTE (foam[lev] + 1)]
                    [world[y + 2] FROM x + 1 FOR 1] := [BYTE (foam[lev] + 1)]
          TRUE
            area[slot][2] := 0
      --}}}
      --{{{  air
      IF
        (air < 0.97(REAL32)) AND (mode = m.play)
          VAL full IS INT ROUND (air * 48.0(REAL32)) :
          INT colour :
          SEQ
            colour := foam[lev]
            IF
              (air < 0.3(REAL32)) AND ((frames /\ 16) = 0)
                colour := red.first[lev] + 5
              TRUE
                SKIP
            place (s.air, view.left + 135, view.top + 6, 50, 5, (colour * 64) + full)
            IF
              area[s.air][2] = 0
                SKIP
              TRUE
                [51]BYTE dark, line :
                VAL x IS view.left + 135 :
                VAL y IS view.top + 6 :
                SEQ
                  SEQ i = 0 FOR 50
                    dark[i] := BYTE c.body
                  line := dark
                  SEQ i = 1 FOR full
                    line[i] := BYTE colour
                  [world[y] FROM x FOR 50] := [dark FROM 0 FOR 50]
                  SEQ j = 1 FOR 3
                    [world[y + j] FROM x FOR 50] := [line FROM 0 FOR 50]
                  [world[y + 4] FROM x FOR 50] := [dark FROM 0 FOR 50]
        TRUE
          area[s.air][2] := 0
      --}}}
      --{{{  text
      IF
        text.time > 0.0(REAL32)
          write (0, s.text, texts[text.number], -1, 176, text.number)
        TRUE
          area[s.text][2] := 0
      --}}}
      --{{{  menu
      IF
        menu
          paint.menu ()
        TRUE
          area[s.menu][2] := 0
      --}}}
      --{{{  pictures per second
      IF
        show.speed
          VAL number IS "0123456789" :
          write (1, s.speed, [number[(frames / 10) \ 10], number[frames \ 10], ' ', 'F', 'P', 'S'], 6, 6, frames)
        TRUE
          area[s.speed][2] := 0
      --}}}
  :
  --}}}
  --{{{  PROC paint.pointer
  PROC paint.pointer ()
    IF
      mouse AND (menu OR (steers AND (mode = m.play)))
        SEQ
          place (s.point, (view.left + mouse.x) - 3, (view.top + mouse.y) - 3,
                 SIZE pointer.picture[0], SIZE pointer.picture, 0)
          draw (s.point, pointer.image)
      TRUE
        area[s.point][2] := 0
  :
  --}}}
  --{{{  PROC unpaint.pointer
  PROC unpaint.pointer ()
    INT from :
    SEQ
      from := under.at[s.point]
      SEQ j = area[s.point][1] FOR area[s.point][3] * (INT (area[s.point][2] > 0))
        SEQ
          [world[j] FROM area[s.point][0] FOR area[s.point][2]] := [under FROM from FOR area[s.point][2]]
          from := from + area[s.point][2]
  :
  --}}}
  --{{{  PROC unpaint
  PROC unpaint ()
    -- in the opposite order
    SEQ
      SEQ n = 0 FOR slots
        VAL slot IS (slots - 1) - n :
        SEQ
          IF
            slot = (s.drop - 1)
              MOVE2D (behind, 0, 0, world, figure.x + box.x, figure.y + box.y, box.wide, box.high)
            TRUE
              SKIP
          IF
            area[slot][2] > 0
              VAL x IS area[slot][0] :
              VAL y IS area[slot][1] :
              VAL wide IS area[slot][2] :
              INT from :
              SEQ
                from := under.at[slot]
                SEQ j = y FOR area[slot][3]
                  SEQ
                    [world[j] FROM x FOR wide] := [under FROM from FOR wide]
                    from := from + wide
            TRUE
              SKIP
  :
  --}}}
  --{{{  PROC send.menu
  -- The menu is too big for one picture, two lines go with each one. A screen that is not
  -- complete is not shown, so nobody can see half a menu or two marked lines
  [screens][2]INT menu.at :          -- where the menu of this screen is
  [screens][menu.lines]INT shown.look :      -- how the lines look there, 0: no menu
  BOOL complete :
  PROC send.menu ()
    VAL wide IS menu.x :
    INT left :                       -- so many lines may still go
    --{{{  PROC send.line
    PROC send.line (VAL INT n)
      INT from, number :
      SEQ
        menu.rows (n, from, number)
        SEQ j = from FOR number
          send.pixels (screen, menu.at[screen][0], menu.at[screen][1] + j, wide)
        left := left - 1
    :
    --}}}
    BOOL open, same, empty :
    SEQ
      left := 2
      complete := TRUE
      open := menu AND (area[s.menu][2] > 0)
      same := (menu.at[screen][0] = area[s.menu][0]) AND (menu.at[screen][1] = area[s.menu][1])
      IF
        open AND same
          SKIP
        TRUE
          --{{{  take the old one away
          SEQ
            empty := TRUE
            SEQ n = 0 FOR menu.lines
              IF
                shown.look[screen][n] = 0
                  SKIP
                left > 0
                  SEQ
                    send.line (n)
                    shown.look[screen][n] := 0
                TRUE
                  empty := FALSE
            IF
              NOT empty
                complete := FALSE
              open
                SEQ
                  menu.at[screen][0] := area[s.menu][0]
                  menu.at[screen][1] := area[s.menu][1]
                  same := TRUE
              TRUE
                SKIP
          --}}}
      IF
        open AND same
          SEQ n = 0 FOR menu.lines
            IF
              shown.look[screen][n] = line.look[n]
                SKIP
              left > 0
                SEQ
                  send.line (n)
                  shown.look[screen][n] := line.look[n]
              TRUE
                complete := FALSE
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC send.areas
  PROC send.areas ()
    SEQ
      --{{{  dolphin: for each line from the first to the last pixel, of now and of then
      INT top, bottom :
      SEQ
        top := figure.y + box.y
        bottom := top + box.high
        IF
          old.top[screen] < 0
            SEQ
              old.top[screen] := figure.y
              old.first[screen] := box.y
              old.end[screen] := box.y
          TRUE
            SEQ
              IF
                (old.top[screen] + old.first[screen]) < top
                  top := old.top[screen] + old.first[screen]
                TRUE
                  SKIP
              IF
                (old.top[screen] + old.end[screen]) > bottom
                  bottom := old.top[screen] + old.end[screen]
                TRUE
                  SKIP
        SEQ y = top FOR bottom - top
          INT l0, r0, l1, r1 :
          SEQ
            l0 := world.x
            r0 := -1
            l1 := world.x
            r1 := -1
            VAL j IS y - figure.y :
            IF
              (j >= box.y) AND ((j < (box.y + box.high)) AND (new.right[j] >= 0))
                SEQ
                  l0 := figure.x + new.left[j]
                  r0 := figure.x + new.right[j]
              TRUE
                SKIP
            VAL j IS y - old.top[screen] :
            IF
              (j >= old.first[screen]) AND (j < old.end[screen])
                SEQ
                  l1 := old.left[screen][j]
                  r1 := old.right[screen][j]
              TRUE
                SKIP
            IF
              (r0 >= 0) AND ((r1 >= 0) AND ((l0 > (r1 + 30)) OR (l1 > (r0 + 30))))
                SEQ
                  send.pixels (screen, l0, y, (r0 - l0) + 1)
                  send.pixels (screen, l1, y, (r1 - l1) + 1)
              TRUE
                SEQ
                  IF
                    l1 < l0
                      l0 := l1
                    TRUE
                      SKIP
                  IF
                    r1 > r0
                      r0 := r1
                    TRUE
                      SKIP
                  IF
                    r0 >= l0
                      send.pixels (screen, l0, y, (r0 - l0) + 1)
                    TRUE
                      SKIP
        old.top[screen] := figure.y
        old.first[screen] := box.y
        old.end[screen] := box.y + box.high
        SEQ j = box.y FOR box.high
          IF
            new.right[j] >= 0
              SEQ
                old.left[screen][j] := figure.x + new.left[j]
                old.right[screen][j] := figure.x + new.right[j]
            TRUE
              SEQ
                old.left[screen][j] := world.x
                old.right[screen][j] := -1
      --}}}
      --{{{  the gate, a few lines with each picture
      INT most, y :
      SEQ
        most := 6
        WHILE (gate.shown[screen] <> gate.open) AND (most > 0)
          SEQ
            IF
              gate.shown[screen] < gate.open
                SEQ
                  y := gate.shown[screen]
                  gate.shown[screen] := y + 1
              TRUE
                SEQ
                  gate.shown[screen] := gate.shown[screen] - 1
                  y := gate.shown[screen]
            send.pixels (screen, gate.x[lev], gate.y + y, gate.wide)
            most := most - 1
      --}}}
      --{{{  thin ice, where it broke
      IF
        lev = ice
          SEQ n = 0 FOR SIZE plates
            IF
              plate.shown[screen][n]
                SKIP
              TRUE
                SEQ
                  SEQ j = 0 FOR plate.y
                    send.pixels (screen, holes[plates[n]][0] - 4, plate.top + j, plate.x)
                  plate.shown[screen][n] := TRUE
        TRUE
          SKIP
      --}}}
      --{{{  the others: one area for now and then if they are close together
      SEQ slot = 0 FOR slots
        [4]INT a, b :
        --{{{  PROC send
        PROC send (VAL [4]INT r)
          IF
            r[2] > 0
              SEQ j = 0 FOR r[3]
                send.pixels (screen, r[0], r[1] + j, r[2])
            TRUE
              SKIP
        :
        --}}}
        IF
          slot = s.menu
            send.menu ()
          (area[slot][2] = 0) AND (old[screen][slot][2] = 0)
            SKIP                             -- most of them: nobody can see it, now and then
          TRUE
            SEQ
              a := area[slot]
              b := old[screen][slot]
              old[screen][slot] := a
              IF
                ((a[0] = b[0]) AND (a[1] = b[1])) AND ((a[2] = b[2]) AND (look[slot] = old.look[screen][slot]))
                  SKIP
                (a[2] = 0) OR (b[2] = 0)
                  SEQ
                    send (a)
                    send (b)
                (distance (a[0], b[0]) > 24) OR (distance (a[1], b[1]) >= a[3])
                  SEQ
                    send (a)
                    send (b)
                TRUE
                  [4]INT both :
                  INT right, low :
                  SEQ
                    both := a
                    right := a[0] + a[2]
                    low := a[1] + a[3]
                    IF
                      b[0] < both[0]
                        both[0] := b[0]
                      TRUE
                        SKIP
                    IF
                      (b[0] + b[2]) > right
                        right := b[0] + b[2]
                      TRUE
                        SKIP
                    IF
                      b[1] < both[1]
                        both[1] := b[1]
                      TRUE
                        SKIP
                    IF
                      (b[1] + b[3]) > low
                        low := b[1] + b[3]
                      TRUE
                        SKIP
                    both[2] := right - both[0]
                    both[3] := low - both[1]
                    send (both)
              old.look[screen][slot] := look[slot]
      --}}}
  :
  --}}}
  --}}}

  --{{{  PROC drop
  PROC drop (VAL REAL32 x, y, sx, sy, VAL BOOL air)
    SEQ
      dx[next.drop] := x
      dy[next.drop] := y
      dvx[next.drop] := sx
      dvy[next.drop] := sy
      bubble[next.drop] := air
      life[next.drop] := 1.6(REAL32)
      next.drop := (next.drop + 1) \ drops
  :
  --}}}
  --{{{  PROC big.splash
  PROC big.splash (VAL REAL32 speed)
    -- through the surface, speed: how fast
    VAL s IS limit (speed / 280.0(REAL32), 0.0(REAL32), 1.0(REAL32)) :
    VAL number IS 2 + (INT TRUNC (s * 11.0(REAL32))) :
    REAL32 a, b :
    SEQ
      play.splash (30 - (INT TRUNC (s * 26.0(REAL32))), 9000 + (INT TRUNC (s * 9000.0(REAL32))))
      IF
        speed < 25.0(REAL32)
          SKIP
        TRUE
          SEQ i = 0 FOR number
            SEQ
              random (a)
              random (b)
              drop (px + (a * 14.0(REAL32)), (REAL32 ROUND surface[lev]) - 3.0(REAL32), (vx * 0.25(REAL32)) + (a * 60.0(REAL32)),
                    -((30.0(REAL32) + (s * 90.0(REAL32))) * (1.1(REAL32) + (b * 0.5(REAL32)))), FALSE)
  :
  --}}}
  --{{{  PROC say
  PROC say (VAL INT number, VAL REAL32 seconds)
    SEQ
      text.number := number
      text.time := seconds
      text.then := -1
  :
  --}}}
  --{{{  PROC flow
  PROC flow (VAL REAL32 x, y, REAL32 ux, uy)
    -- the current at this place
    VAL i IS INT ROUND x :
    VAL j IS INT ROUND y :
    SEQ
      ux := 0.0(REAL32)
      uy := 0.0(REAL32)
      SEQ z = 0 FOR zones
        IF
          ((i >= current[lev][z][0]) AND (i < current[lev][z][2])) AND ((j >= current[lev][z][1]) AND (j < current[lev][z][3]))
            REAL32 part :
            SEQ
              part := 1.0(REAL32)
              IF
                z < 2
                  part := (REAL32 ROUND together[n.found]) / 100.0(REAL32)
                TRUE
                  SKIP
              ux := part * (REAL32 ROUND current[lev][z][4])
              uy := part * (REAL32 ROUND current[lev][z][5])
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC swim
  PROC swim (VAL REAL32 dt)
    REAL32 power :                   -- how much it wants that
    REAL32 wx, wy, water :           -- where the player wants to go, how deep in the water
    VAL use IS [0.03(REAL32), 0.03(REAL32), 0.03(REAL32), 0.042(REAL32), 0.03(REAL32), 0.03(REAL32), 0.025(REAL32), 0.0(REAL32)] :         -- the cold needs more air
    BOOL fast, pushing :
    SEQ
      --{{{  keys
      wx := 0.0(REAL32)
      wy := 0.0(REAL32)
      IF
        down[#4D] OR down[#20]
          wx := 1.0(REAL32)
        down[#4B] OR down[#1E]
          wx := -1.0(REAL32)
        TRUE
          SKIP
      IF
        down[#48] OR down[#11]
          wy := -1.0(REAL32)
        down[#50] OR down[#1F]
          wy := 1.0(REAL32)
        TRUE
          SKIP
      fast := down[#39] OR down[#1D]
      IF
        mode = m.play
          SKIP
        TRUE
          SEQ
            wx := 0.0(REAL32)
            wy := 0.0(REAL32)
            fast := FALSE
      power := 1.0(REAL32)
      IF
        (wx <> 0.0(REAL32)) OR (wy <> 0.0(REAL32))
          steers := FALSE
        TRUE
          SKIP
      IF
        steers AND (mode = m.play)
          --{{{  to the pointer, the farther the faster
          REAL32 far :
          SEQ
            wx := (REAL32 ROUND (view.left + mouse.x)) - px
            wy := (REAL32 ROUND (view.top + mouse.y)) - py
            far := SQRT (((wx * wx) + (wy * wy)) + 1.0(REAL32))
            fast := fast OR ((buttons /\ 1) <> 0)
            IF
              far < 16.0(REAL32)
                SEQ
                  wx := 0.0(REAL32)
                  wy := 0.0(REAL32)
              TRUE
                SEQ
                  wx := wx / far
                  wy := wy / far
                  power := limit ((far - 8.0(REAL32)) / 72.0(REAL32), 0.15(REAL32), 1.0(REAL32))
          --}}}
        TRUE
          SKIP
      pushing := (wx <> 0.0(REAL32)) OR (wy <> 0.0(REAL32))
      IF
        (NOT steers) AND ((wx <> 0.0(REAL32)) AND (wy <> 0.0(REAL32)))
          SEQ
            wx := wx * 0.7071(REAL32)
            wy := wy * 0.7071(REAL32)
        TRUE
          SKIP
      --}}}
      --{{{  at the end it swims by itself
      IF
        (lev = home) AND (credit < (SIZE credits))
          REAL32 far :
          SEQ
            wx := (REAL32 ROUND last.way[way.now][0]) - px
            wy := (REAL32 ROUND last.way[way.now][1]) - py
            fast := last.way[way.now][1] < 100               -- a jump
            way.time := way.time + dt
            far := SQRT (((wx * wx) + (wy * wy)) + 1.0(REAL32))
            IF
              ((far < 32.0(REAL32)) OR (way.time > 4.0(REAL32))) OR (fast AND (py < 118.0(REAL32)))
                SEQ
                  way.now := (way.now + 1) \ (SIZE last.way)
                  way.time := 0.0(REAL32)
              TRUE
                SKIP
            wx := wx / far
            wy := wy / far
            power := 0.8(REAL32)
            pushing := TRUE
        TRUE
          SKIP
      --}}}
      water := limit (((py - (REAL32 ROUND surface[lev])) + 6.0(REAL32)) / 12.0(REAL32), 0.0(REAL32), 1.0(REAL32))
      --{{{  breathe
      IF
        mode <> m.play
          SKIP
        water < 1.0(REAL32)
          air := limit (air + (dt * 1.6(REAL32)), 0.0(REAL32), 1.0(REAL32))
        TRUE
          air := limit (air - (dt * use[lev]), 0.0(REAL32), 1.0(REAL32))
      --}}}
      --{{{  through the surface?
      IF
        in.water AND (water = 0.0(REAL32))
          SEQ
            in.water := FALSE
            big.splash ((ABS (vy)) * 0.7(REAL32))
            IF
              vy < (-190.0(REAL32))
                play.call (call.leap)
              TRUE
                SKIP
        (NOT in.water) AND (water = 1.0(REAL32))
          SEQ
            in.water := TRUE
            big.splash (ABS (vy))
        TRUE
          SKIP
      --}}}
      wall.time := wall.time - dt
      --{{{  turn
      REAL32 tx, ty, rate, size :
      SEQ
        IF
          in.water
            IF
              pushing
                VAL into IS (wx * wall.x) + (wy * wall.y) :
                VAL ax IS wx - (into * wall.x) :
                VAL ay IS wy - (into * wall.y) :
                SEQ
                  tx := wx
                  ty := wy
                  rate := 6.5(REAL32)
                  IF
                    ((wall.time > 0.0(REAL32)) AND (into < 0.0(REAL32))) AND (((ax * ax) + (ay * ay)) > 0.04(REAL32))
                      SEQ                    -- the nose touches: turn along the wall
                        tx := ax + (wall.x * 0.1(REAL32))
                        ty := ay + (wall.y * 0.1(REAL32))
                    TRUE
                      SKIP
              TRUE
                SEQ                          -- it glides, and slowly becomes horizontal
                  ty := hy * 0.2(REAL32)
                  tx := 1.0(REAL32)
                  IF
                    hx < 0.0(REAL32)
                      tx := -1.0(REAL32)
                    TRUE
                      SKIP
                  rate := 1.4(REAL32)
          TRUE
            SEQ                              -- in the air the nose follows the flight
              tx := vx
              ty := vy
              rate := 7.0(REAL32)
        size := SQRT ((tx * tx) + (ty * ty))
        IF
          size < 0.1(REAL32)
            SKIP
          TRUE
            VAL w IS rate * dt :
            REAL32 s, dot, cross, nx, ny :
            SEQ
              dot := ((hx * tx) + (hy * ty)) / size
              tx := tx / size
              ty := ty / size
              IF
                dot > (1.0(REAL32) - ((w * w) * 0.5(REAL32)))
                  SEQ
                    hx := tx
                    hy := ty
                TRUE
                  SEQ
                    s := w
                    cross := (hx * ty) - (hy * tx)
                    IF
                      (dot < (-0.98(REAL32))) AND ((ABS (hx)) > 0.3(REAL32))        -- not if it stands upright, it would never turn
                        --{{{  turning round: over the top, near the surface[lev] downwards
                        IF
                          (hx > 0.0(REAL32)) = (py > (REAL32 ROUND (surface[lev] + 45)))
                            s := -w
                          TRUE
                            SKIP
                        --}}}
                      cross < 0.0(REAL32)
                        s := -w
                      TRUE
                        SKIP
                    nx := hx - (hy * s)
                    ny := hy + (hx * s)
                    size := SQRT ((nx * nx) + (ny * ny))
                    hx := nx / size
                    hy := ny / size
      --}}}
      --{{{  roll: the back wants to be above
      REAL32 goal, most :
      SEQ
        goal := roll
        IF
          hx > 0.25(REAL32)
            goal := 0.0(REAL32)
          hx < (-0.25(REAL32))
            goal := 4.0(REAL32)
          TRUE
            SKIP
        most := 13.0(REAL32) * dt
        goal := limit (goal - roll, -most, most)
        roll := roll + goal
      --}}}
      --{{{  forces
      REAL32 push, along, across, drag :
      SEQ
        IF
          pushing AND fast
            push := 620.0(REAL32)
          fast
            push := 480.0(REAL32)
          pushing
            push := 330.0(REAL32)
          TRUE
            push := 0.0(REAL32)
        push := push * power
        along := (vx * hx) + (vy * hy)
        across := (vy * hx) - (vx * hy)
        -- water brakes sideways much more than along the body, a part becomes speed
        drag := limit ((5.5(REAL32) * dt) * water, 0.0(REAL32), 1.0(REAL32))
        IF
          along > 0.0(REAL32)
            along := along + (((ABS (across)) * drag) * 0.55(REAL32))
          TRUE
            SKIP
        across := across - (across * drag)
        along := along + ((((push - (along * 2.2(REAL32))) * dt) * water))
        vx := (along * hx) - (across * hy)
        vy := (along * hy) + (across * hx)
        vy := vy + ((300.0(REAL32) * dt) * (1.0(REAL32) - water))
        IF
          pushing OR (NOT in.water)
            SKIP
          TRUE
            vy := vy - ((14.0(REAL32) * dt) * water)        -- it slowly rises
        IF
          in.water
            SKIP
          TRUE
            vx := vx + ((wx * 60.0(REAL32)) * dt)
        beat := beat + (dt * (2.0(REAL32) + ((push * 0.022(REAL32)) + ((ABS (along)) * 0.02(REAL32)))))
        IF
          beat >= (REAL32 ROUND beats)
            beat := beat - (REAL32 ROUND beats)
          TRUE
            SKIP
      --}}}
      --{{{  bubbles
      next.bubble := next.bubble - dt
      IF
        (next.bubble < 0.0(REAL32)) AND (fast AND (water = 1.0(REAL32)))
          REAL32 a :
          SEQ
            next.bubble := 0.13(REAL32)
            random (a)
            drop (px - (hx * 24.0(REAL32)), (py - (hy * 24.0(REAL32))) + (a * 4.0(REAL32)), a * 6.0(REAL32), -28.0(REAL32), TRUE)
        TRUE
          SKIP
      --}}}
      --{{{  the current takes it along
      REAL32 ux, uy :
      SEQ
        flow (px, py, ux, uy)
        px := px + ((vx + (ux * water)) * dt)
        py := py + ((vy + (uy * water)) * dt)
        warned := warned - dt
        IF
          ((ux < (-200.0(REAL32))) AND (warned < 0.0(REAL32))) AND (n.found < calves)
            SEQ
              warned := 9.0(REAL32)
              say (t.strong, 4.0(REAL32))
          TRUE
            SKIP
      --}}}
      --{{{  rocks and sand
      REAL32 nx, ny :
      BOOL touched, free, stands :
      --{{{  PROC feel
      PROC feel ()
        -- the direction away from the ground: eight places around the body, and the nose
        VAL round IS [[1.0(REAL32), 0.0(REAL32)], [0.7071(REAL32), 0.7071(REAL32)], [0.0(REAL32), 1.0(REAL32)], [-0.7071(REAL32), 0.7071(REAL32)],
                      [-1.0(REAL32), 0.0(REAL32)], [-0.7071(REAL32), -0.7071(REAL32)], [0.0(REAL32), -1.0(REAL32)], [0.7071(REAL32), -0.7071(REAL32)]] :
        REAL32 n :
        SEQ
          nx := 0.0(REAL32)
          ny := 0.0(REAL32)
          SEQ i = 0 FOR 8
            IF
              solid (px + (round[i][0] * 8.0(REAL32)), py + (round[i][1] * 8.0(REAL32)))
                SEQ
                  nx := nx - round[i][0]
                  ny := ny - round[i][1]
              TRUE
                SKIP
          IF
            solid (px + (hx * 21.0(REAL32)), py + (hy * 21.0(REAL32)))
              --{{{  which way does the wall go there? Along it the dolphin can go on
              REAL32 ax, ay, far :
              SEQ
                ax := 0.0(REAL32)
                ay := 0.0(REAL32)
                SEQ i = 0 FOR 8
                  IF
                    solid (px + ((hx * 19.0(REAL32)) + (round[i][0] * 7.0(REAL32))), py + ((hy * 19.0(REAL32)) + (round[i][1] * 7.0(REAL32))))
                      SEQ
                        ax := ax - round[i][0]
                        ay := ay - round[i][1]
                    TRUE
                      SKIP
                far := SQRT ((ax * ax) + (ay * ay))
                IF
                  far < 0.5(REAL32)
                    SEQ                      -- a thin edge, or deep in it: back
                      ax := -hx
                      ay := -hy
                  TRUE
                    SEQ
                      ax := ax / far
                      ay := ay / far
                nx := nx + ax
                ny := ny + ay
                wall.x := ax
                wall.y := ay
                wall.time := 0.2(REAL32)
              --}}}
            TRUE
              SKIP
          n := SQRT ((nx * nx) + (ny * ny))
          IF
            n < 0.1(REAL32)
              IF
                solid (px, py)
                  SEQ                        -- in the middle of it: up
                    nx := 0.0(REAL32)
                    ny := -1.0(REAL32)
                TRUE
                  SEQ
                    nx := 0.0(REAL32)
                    ny := 0.0(REAL32)
            TRUE
              SEQ
                nx := nx / n
                ny := ny / n
      :
      --}}}
      SEQ
        touched := FALSE
        stands := FALSE
        free := FALSE
        SEQ i = 0 FOR 5
          IF
            free
              SKIP                             -- it does not move any more
            TRUE
              SEQ
                feel ()
                IF
                  (nx = 0.0(REAL32)) AND (ny = 0.0(REAL32))
                    free := TRUE
                  TRUE
                    REAL32 into :
                    SEQ
                      into := (vx * nx) + (vy * ny)
                      touched := TRUE
                      stands := stands OR (ny < (-0.6(REAL32)))
                      px := px + (nx * 1.2(REAL32))
                      py := py + (ny * 1.2(REAL32))
                      IF
                        into < 0.0(REAL32)
                          SEQ
                            IF
                              (into < (-90.0(REAL32))) AND (NOT touching)
                                play.splash (34, 1800)
                              TRUE
                                SKIP
                            vx := vx - ((into * 1.15(REAL32)) * nx)
                            vy := vy - ((into * 1.15(REAL32)) * ny)
                        TRUE
                          SKIP
        IF
          stands AND (NOT in.water)
            --{{{  on land: it flops to the next water. At a wall it just falls down
            VAL line IS REAL32 ROUND (surface[lev] + 8) :
            INT step.x :
            BOOL looking :
            SEQ
              vy := -75.0(REAL32)
              vx := 0.0(REAL32)
              step.x := 0
              looking := TRUE
              WHILE looking
                REAL32 far :
                SEQ
                  far := REAL32 ROUND step.x
                  IF
                    step.x > world.x
                      looking := FALSE
                    ((px + far) < (REAL32 ROUND (world.x - 30))) AND (NOT solid (px + far, line))
                      SEQ
                        vx := 70.0(REAL32)
                        looking := FALSE
                    ((px - far) > 30.0(REAL32)) AND (NOT solid (px - far, line))
                      SEQ
                        vx := -70.0(REAL32)
                        looking := FALSE
                    TRUE
                      step.x := step.x + 4
            --}}}
          TRUE
            SKIP
        touching := touched
        px := limit (px, 30.0(REAL32), REAL32 ROUND (world.x - 30))
        IF
          py < 28.0(REAL32)
            SEQ
              py := 28.0(REAL32)
              vy := limit (vy, 0.0(REAL32), 1000.0(REAL32))
          TRUE
            SKIP
      --}}}
  :
  --}}}
  --{{{  PROC move.others
  PROC move.others (VAL REAL32 dt)
    SEQ
      --{{{  fish
      SEQ f = 0 FOR fishes
        REAL32 away.x, away.y, near, goal, speed, side :
        SEQ
          away.x := fx[f] - px
          away.y := fy[f] - py
          near := (away.x * away.x) + (away.y * away.y)
          IF
            (near < 3600.0(REAL32)) AND (follow[f] <= 0.0(REAL32))
              SEQ
                fear[f] := 1.0(REAL32)
                IF
                  (away.x * fv[f]) < 0.0(REAL32)
                    fv[f] := -fv[f]
                  TRUE
                    SKIP
            fear[f] > 0.0(REAL32)
              fear[f] := fear[f] - (dt * 0.6(REAL32))
            TRUE
              SKIP
          side := 1.0(REAL32)
          IF
            fv[f] < 0.0(REAL32)
              side := -1.0(REAL32)
            TRUE
              SKIP
          speed := limit (fear[f], 0.0(REAL32), 1.0(REAL32))
          speed := 16.0(REAL32) + (speed * 125.0(REAL32))
          IF
            follow[f] > 0.0(REAL32)
              --{{{  it likes the song and comes along
              VAL n IS REAL32 ROUND f :
              REAL32 to.x, to.y, far :
              SEQ
                follow[f] := follow[f] - dt
                to.x := (px - (hx * (34.0(REAL32) + (n * 5.0(REAL32))))) - fx[f]
                to.y := (py + (((n * 7.0(REAL32)) - 38.0(REAL32)) * 0.7(REAL32))) - fy[f]
                far := SQRT ((to.x * to.x) + (to.y * to.y))
                IF
                  far < 6.0(REAL32)
                    SKIP
                  TRUE
                    SEQ
                      IF
                        far > 40.0(REAL32)
                          far := far / 160.0(REAL32)
                        TRUE
                          far := 0.4(REAL32)
                      to.x := fx[f] + ((to.x / far) * dt)
                      to.y := fy[f] + ((to.y / far) * dt)
                      IF
                        to.x < fx[f]
                          side := -1.0(REAL32)
                        TRUE
                          side := 1.0(REAL32)
                      IF
                        solid (to.x, to.y) OR (to.y < (REAL32 ROUND (surface[lev] + 8)))
                          SKIP
                        TRUE
                          SEQ
                            fx[f] := to.x
                            fy[f] := to.y
              --}}}
            (ABS (fx[f] - (REAL32 ROUND fish.at[lev][f][0]))) > 175.0(REAL32)
              --{{{  far from home: back, or it stays where it is
              SEQ
                IF
                  fx[f] < (REAL32 ROUND fish.at[lev][f][0])
                    side := 1.0(REAL32)
                  TRUE
                    side := -1.0(REAL32)
                IF
                  solid (fx[f] + (side * 12.0(REAL32)), fy[f])
                    SKIP
                  TRUE
                    fx[f] := fx[f] + ((side * speed) * dt)
              --}}}
            solid (fx[f] + (side * 12.0(REAL32)), fy[f]) OR ((ABS (fx[f] - (REAL32 ROUND fish.at[lev][f][0]))) > 170.0(REAL32))
              IF
                ((fx[f] - (REAL32 ROUND fish.at[lev][f][0])) * side) > 0.0(REAL32)
                  side := -side
                TRUE
                  fy[f] := fy[f] - (20.0(REAL32) * dt)
            TRUE
              fx[f] := fx[f] + ((side * speed) * dt)
          fv[f] := side
          goal := sine ((fx[f] * 0.05(REAL32)) + (REAL32 ROUND f))
          goal := (REAL32 ROUND fish.at[lev][f][1]) + (10.0(REAL32) * goal)
          goal := limit (goal - fy[f], -20.0(REAL32), 20.0(REAL32))
          goal := fy[f] + (goal * dt)
          IF
            follow[f] > 0.0(REAL32)
              SKIP
            solid (fx[f], goal + 5.0(REAL32)) OR solid (fx[f], goal - 5.0(REAL32))
              SKIP
            TRUE
              fy[f] := goal
      --}}}
      --{{{  drops
      SEQ d = 0 FOR drops
        IF
          life[d] > 0.0(REAL32)
            SEQ
              life[d] := life[d] - dt
              IF
                bubble[d]
                  REAL32 ux, uy :
                  SEQ
                    flow (dx[d], dy[d], ux, uy)
                    dx[d] := dx[d] + (ux * dt)
                TRUE
                  SKIP
              dx[d] := dx[d] + (dvx[d] * dt)
              dy[d] := dy[d] + (dvy[d] * dt)
              IF
                bubble[d]
                  IF
                    dy[d] < (REAL32 ROUND (surface[lev] + 3))
                      life[d] := 0.0(REAL32)
                    TRUE
                      SKIP
                TRUE
                  SEQ
                    dvy[d] := dvy[d] + (300.0(REAL32) * dt)
                    IF
                      dy[d] > (REAL32 ROUND surface[lev])
                        life[d] := 0.0(REAL32)
                      TRUE
                        SKIP
          TRUE
            SKIP
      --}}}
  :
  --}}}
  --{{{  PROC hum
  PROC hum ()
    -- the gate sings its song
    IF
      solved OR (humming >= 0.0(REAL32))
        SKIP
      lev >= cave
        IF
          heard
            SKIP
          TRUE
            SEQ
              heard := TRUE
              IF
                lev = cave
                  say (t.sleep, 5.0(REAL32))
                lev = city
                  SEQ
                    say (t.door, 4.0(REAL32))
                    text.then := t.bowls
                lev = time
                  SEQ
                    say (t.waits, 4.0(REAL32))
                    text.then := t.sprout
                TRUE
                  SEQ
                    say (t.wall, 4.0(REAL32))
                    text.then := t.thin
      TRUE
        SEQ
          humming := 0.0(REAL32)
          chime.note := shell.note[song[0]]
          IF
            known > 0
              SKIP
            text.time <= 0.0(REAL32)
              --{{{  what to do, one hint after the other
              CASE hints
                0
                  SEQ
                    say (t.gate, 3.5(REAL32))
                    text.then := t.shell
                    hints := 1
                ELSE
                  SEQ
                    say (t.shell, 3.5(REAL32))
                    text.then := t.order
                    hints := 0
              --}}}
            TRUE
              SKIP
          IF
            heard
              SKIP
            TRUE
              SEQ
                heard := TRUE
                say (t.gate, 3.5(REAL32))
                text.then := t.shell
                hints := 1
  :
  --}}}
  --{{{  PROC count.cores
  PROC count.cores ()
    -- light and music follow the number of cores that are awake
    SEQ
      voices := n.on
      era.tint[3][0] := 26 + ((38 * n.on) / cores)
      era.tint[3][1] := 30 + ((34 * n.on) / cores)
      era.tint[3][2] := 38 + ((26 * n.on) / cores)
      shown.daylight := [-1, -1, -1]
  :
  --}}}
  --{{{  PROC wake.core
  PROC wake.core (VAL INT n, VAL BOOL sung)
    SEQ
      core.on[n] := TRUE
      core.flash[n] := 1.0(REAL32)
      n.on := n.on + 1
      no.link := no.link + 1.5(REAL32)              -- the same song may hit others too
      IF
        sung
          core.next[n] := 0.7(REAL32)
        TRUE
          SKIP
      count.cores ()
      chime.note := core.scale[(n.on - 1) \ cores.x] + (12 * ((n.on - 1) / 14))
      CASE n.on
        1
          say (t.links, 5.0(REAL32))
        7
          say (t.seven, 4.0(REAL32))
        14
          say (t.half, 4.0(REAL32))
        21
          say (t.three, 4.0(REAL32))
        cores
          SEQ
            solved := TRUE
            final := 0.0(REAL32)
            play.call (call.leap)
            play.splash (4, 9000)
            say (t.all28, 4.0(REAL32))
            text.then := t.voice
        ELSE
          SKIP
  :
  --}}}
  --{{{  PROC neighbour
  PROC neighbour (VAL INT n, VAL BOOL awake.one, INT which)
    -- a core with a link to n that is awake or asleep, -1: none
    SEQ
      which := -1
      SEQ k = 0 FOR SIZE links
        INT other :
        SEQ
          other := -1
          IF
            links[k][0] = n
              other := links[k][1]
            links[k][1] = n
              other := links[k][0]
            TRUE
              SKIP
          IF
            other < 0
              SKIP
            core.on[other] = awake.one
              which := other
            TRUE
              SKIP
  :
  --}}}
  --{{{  PROC hit.core
  PROC hit.core (VAL INT n)
    -- the song reaches this core
    INT which :
    SEQ
      neighbour (n, TRUE, which)
      IF
        core.on[n]
          IF
            core.flash[n] <= 0.0(REAL32)
              SEQ
                core.flash[n] := 0.6(REAL32)
                core.next[n] := 0.7(REAL32)         -- it tries again to wake a neighbour
            TRUE
              SKIP
        (n = 0) OR (which >= 0)
          wake.core (n, TRUE)
        core.flash[n] > 0.0(REAL32)
          SKIP
        TRUE
          SEQ
            core.flash[n] := 0.5(REAL32)
            chime.note := 45
            IF
              no.link <= 0.0(REAL32)
                SEQ
                  no.link := 12.0(REAL32)
                  say (t.none, 4.0(REAL32))
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC tend.cores
  PROC tend.cores (VAL REAL32 dt)
    SEQ
      no.link := limit (no.link - dt, 0.0(REAL32), 12.0(REAL32))
      --{{{  the shadows put them to sleep
      SEQ s = 0 FOR jellies
        IF
          (asleep[s] > 0.0(REAL32)) OR (final >= 0.0(REAL32))
            asleep[s] := 1000.0(REAL32)
          TRUE
            SEQ n = 1 FOR cores - 1
              VAL ax IS jx[s] - (REAL32 ROUND (core.x0 + ((n \ cores.x) * core.dx))) :
              VAL ay IS jy[s] - (REAL32 ROUND (core.y0 + ((n / cores.x) * core.dy))) :
              IF
                core.on[n] AND (((ax * ax) + (ay * ay)) < 900.0(REAL32))
                  SEQ
                    core.on[n] := FALSE
                    core.next[n] := -1.0(REAL32)
                    n.on := n.on - 1
                    count.cores ()
                    chime.note := 40
                    IF
                      shades.known
                        SKIP
                      TRUE
                        SEQ
                          shades.known := TRUE
                          say (t.shade, 5.0(REAL32))
                TRUE
                  SKIP
      --}}}
      --{{{  one wakes the next one
      SEQ n = 0 FOR cores
        IF
          core.next[n] > 0.0(REAL32)
            INT which :
            SEQ
              core.next[n] := core.next[n] - dt
              neighbour (n, FALSE, which)
              IF
                (core.next[n] <= 0.0(REAL32)) AND (which >= 0)
                  wake.core (which, FALSE)
                TRUE
                  SKIP
          TRUE
            SKIP
      --}}}
      --{{{  how bright
      SEQ n = 0 FOR cores
        INT goal, change :
        REAL32 s :
        SEQ
          core.flash[n] := core.flash[n] - dt
          s := sine ((jelly.time * 2.4(REAL32)) - ((REAL32 ROUND ((n \ cores.x) + (n / cores.x))) * 0.8(REAL32)))
          IF
            core.flash[n] > 0.0(REAL32)
              IF
                core.on[n]
                  goal := 64
                TRUE
                  goal := 26
            (final >= 0.0(REAL32)) AND core.on[n]
              SEQ
                s := sine ((jelly.time * 5.0(REAL32)) - ((REAL32 ROUND n) * 0.45(REAL32)))
                goal := 44 + (INT ROUND (20.0(REAL32) * s))
            core.on[n]
              goal := 44 + (INT ROUND (9.0(REAL32) * s))
            n = 0
              goal := 22 + (INT ROUND (16.0(REAL32) * s))       -- the root calls
            TRUE
              goal := 0
          change := goal - core.level[n]
          IF
            change > 5
              change := 5
            change < (-3)
              change := -3
            TRUE
              SKIP
          core.level[n] := core.level[n] + change
      --}}}
      --{{{  the end
      IF
        final < 0.0(REAL32)
          SKIP
        TRUE
          SEQ
            --{{{  28 notes, one for each core
            INT before, now.note :
            SEQ
              before := INT TRUNC (final * 5.0(REAL32))
              now.note := INT TRUNC ((final + dt) * 5.0(REAL32))
              IF
                (now.note <> before) AND (now.note < cores)
                  chime.note := core.scale[now.note \ cores.x] + (12 * ((now.note / cores.x) / 2))
                TRUE
                  SKIP
            --}}}
            final := final + dt
            air := 1.0(REAL32)
            SEQ n = 0 FOR sharks
              dizzy[n] := 5.0(REAL32)
            IF
              (final > 10.0(REAL32)) AND (mode = m.play)
                SEQ
                  mode := m.end
                  fade.goal := 0.0(REAL32)
                  next.level := home
                  say (cards[home][0], 9.0(REAL32))
              TRUE
                SKIP
      --}}}
  :
  --}}}
  --{{{  PROC roll.credits
  PROC roll.credits (VAL REAL32 dt)
    SEQ
      air := 1.0(REAL32)
      credit.time := credit.time - dt
      IF
        (credit.time > 0.0(REAL32)) OR (credit = (SIZE credits))
          SKIP
        TRUE
          SEQ
            say (credits[credit], 4.6(REAL32))
            credit := credit + 1
            credit.time := 5.0(REAL32)
  :
  --}}}
  --{{{  PROC answer
  PROC answer (VAL INT s)
    -- shell s was hit by the song
    IF
      glow[s] > 0.0(REAL32)
        SKIP
      TRUE
        SEQ
          glow[s] := 0.9(REAL32)
          humming := -1.0(REAL32)
          chime.note := shell.note[s]
          SEQ i = 0 FOR 3
            drop (REAL32 ROUND ((sx[s] + 4) + (i * 5)), REAL32 ROUND (sy[s] - 3), (REAL32 ROUND (i - 1)) * 5.0(REAL32),
                  -(26.0(REAL32) + (REAL32 ROUND (i * 4))), TRUE)
          IF
            solved
              SKIP
            (lev = cave) OR (lev = time)
              IF
                awake[s]
                  SKIP
                TRUE
                  SEQ
                    awake[s] := TRUE
                    known := known + 1
                    CASE known
                      1
                        IF
                          lev = time
                            say (t.grow1, 5.0(REAL32))
                          TRUE
                            say (t.one, 5.0(REAL32))
                      2
                        IF
                          lev = time
                            say (t.grow2, 5.0(REAL32))
                          TRUE
                            say (t.two, 5.0(REAL32))
                      ELSE
                        SEQ
                          solved := TRUE
                          gate.move := -1.0(REAL32)
            song[known] = s
              SEQ
                known := known + 1
                CASE known
                  1
                    IF
                      heard
                        say (t.right1, 3.5(REAL32))
                      TRUE
                        say (t.first, 4.0(REAL32))
                  2
                    say (t.right2, 3.5(REAL32))
                  ELSE
                    SKIP
                IF
                  known = (SIZE song)
                    SEQ
                      solved := TRUE
                      gate.move := -1.0(REAL32)             -- it waits for a second
                  TRUE
                    SKIP
            TRUE
              SEQ
                IF
                  (known > 0) AND (song[0] = s)
                    say (t.right1, 3.5(REAL32))             -- the song begins again with this one
                  heard OR (known > 0)
                    say (t.wrong, 3.5(REAL32))
                  TRUE
                    say (t.first, 4.0(REAL32))
                known := 0
                IF
                  song[0] = s
                    known := 1
                  TRUE
                    SKIP
  :
  --}}}
  --{{{  PROC find
  PROC find (VAL INT c)
    -- this calf comes along now and knows where another one is
    INT hint :
    SEQ
      found[c] := TRUE
      n.found := n.found + 1
      play.call (call.leap)
      hint := t.all
      SEQ k = 0 FOR calves
        IF
          found[k]
            SKIP
          TRUE
            hint := t.calf + k
      say (hint, 6.0(REAL32))
  :
  --}}}
  --{{{  PROC shake
  PROC shake (VAL INT n)
    -- this icicle is going to fall
    IF
      (icy.rest[n] > 0.0(REAL32)) OR ((icy.speed[n] > 0.0(REAL32)) OR (icy.shake[n] > 0.0(REAL32)))
        SKIP
      TRUE
        SEQ
          icy.shake[n] := 0.45(REAL32)
          play.splash (40, 17000)
  :
  --}}}
  --{{{  PROC move.ice
  PROC move.ice (VAL REAL32 dt)
    -- icicles fall if the dolphin is below, and it can break thin ice
    SEQ
      SEQ n = 0 FOR SIZE loose[0]
        VAL x IS REAL32 ROUND loose[falls][n][0] :
        --{{{  PROC shatter
        PROC shatter ()
          SEQ
            icy.rest[n] := 7.0(REAL32)
            icy.speed[n] := 0.0(REAL32)
            play.splash (22, 15000)
            SEQ i = 0 FOR 4
              drop (x + ((REAL32 ROUND i) - 1.5(REAL32)), icy[n] + 10.0(REAL32), ((REAL32 ROUND i) - 1.5(REAL32)) * 22.0(REAL32), -14.0(REAL32), TRUE)
        :
        --}}}
        IF
          icy.rest[n] > 0.0(REAL32)
            SEQ
              icy.rest[n] := icy.rest[n] - dt
              icy[n] := icy.home[n]
          icy.speed[n] > 0.0(REAL32)
            SEQ
              icy.speed[n] := icy.speed[n] + (230.0(REAL32) * dt)
              icy[n] := icy[n] + (icy.speed[n] * dt)
              IF
                (((ABS (px - x)) < 15.0(REAL32)) AND ((ABS (py - (icy[n] + 9.0(REAL32)))) < 14.0(REAL32))) AND ((hurt < 0.0(REAL32)) AND (mode = m.play))
                  SEQ
                    hurt := 1.6(REAL32)
                    air := limit (air - 0.15(REAL32), 0.0(REAL32), 1.0(REAL32))
                    vy := vy + 110.0(REAL32)
                    play.call (call.hurt)
                    shatter ()
                solid (x, icy[n] + 17.0(REAL32))
                  shatter ()
                TRUE
                  SKIP
          icy.shake[n] > 0.0(REAL32)
            SEQ
              icy.shake[n] := icy.shake[n] - dt
              IF
                icy.shake[n] <= 0.0(REAL32)
                  icy.speed[n] := 30.0(REAL32)
                TRUE
                  SKIP
          ((ABS (px - x)) < 36.0(REAL32)) AND ((py > icy[n]) AND (mode = m.play))
            shake (n)
          TRUE
            SKIP
      SEQ n = 0 FOR (SIZE plates) * (INT (lev = ice))
        VAL left IS holes[plates[n]][0] :
        VAL nx IS (px + (hx * 23.0(REAL32))) + (vx * dt) :
        VAL ny IS (py + (hy * 23.0(REAL32))) + (vy * dt) :
        IF
          broken[n] OR (((nx < (REAL32 ROUND (left - 2))) OR (nx > (REAL32 ROUND (left + 50)))) OR
                        ((ny > (REAL32 ROUND (plate.top + 14))) OR (ny < (REAL32 ROUND (plate.top - 6)))))
            SKIP
          (ABS (vy)) > 165.0(REAL32)                -- from below, or by falling on it
            --{{{  it breaks
            REAL32 a, b :
            SEQ
              broken[n] := TRUE
              SEQ j = 0 FOR plate.y
                [world[plate.top + j] FROM left - 4 FOR plate.x] := plate.free[n][j]
              SEQ s = 0 FOR screens
                plate.shown[s][n] := FALSE
              SEQ i = 0 FOR drops - 1
                SEQ
                  random (a)
                  random (b)
                  drop ((REAL32 ROUND (left + 24)) + (a * 24.0(REAL32)), REAL32 ROUND (plate.top - 2), a * 90.0(REAL32),
                        -(90.0(REAL32) + (b * 60.0(REAL32))), FALSE)
              play.splash (0, 18000)
              chime.note := 76 + (known * 7)
              known := known + 1
              fade.play := fade.play + 0.1(REAL32)
              fade.goal := fade.play
              CASE known
                1
                  say (t.crack1, 5.0(REAL32))
                2
                  say (t.crack2, 5.0(REAL32))
                ELSE
                  SEQ
                    solved := TRUE
                    gate.move := -2.0(REAL32)
            --}}}
          (warned < 0.0(REAL32)) AND (in.water AND (vy < (-20.0(REAL32))))
            SEQ
              warned := 6.0(REAL32)
              say (t.ram, 4.0(REAL32))
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC move.ball
  PROC move.ball (VAL REAL32 dt)
    -- the golden sun: it sinks slowly, the nose of the dolphin pushes it, the song calls it
    REAL32 ax, ay, far, nx, ny :
    SEQ
      --{{{  water or air
      IF
        by > (REAL32 ROUND surface[city])
          VAL brake IS 1.0(REAL32) - (1.1(REAL32) * dt) :
          SEQ
            bvx := bvx * brake
            bvy := (bvy * brake) + (55.0(REAL32) * dt)
        TRUE
          bvy := bvy + (300.0(REAL32) * dt)
      --}}}
      --{{{  it follows the song, but not after a bite or a stone
      chase := chase - dt
      IF
        (hurt > 0.0(REAL32)) OR (mode <> m.play)
          chase := 0.0(REAL32)
        chase > 0.0(REAL32)
          VAL part IS limit (7.0(REAL32) * dt, 0.0(REAL32), 1.0(REAL32)) :
          SEQ
            ax := limit (((px - (hx * 27.0(REAL32))) - bx) * 4.5(REAL32), -270.0(REAL32), 270.0(REAL32))
            ay := limit (((py - (hy * 27.0(REAL32))) - by) * 4.5(REAL32), -270.0(REAL32), 270.0(REAL32))
            bvx := bvx + ((ax - bvx) * part)
            bvy := bvy + ((ay - bvy) * part)
        TRUE
          SKIP
      --}}}
      --{{{  the dolphin: its nose and its body
      SEQ k = 0 FOR 2 * (INT (chase <= 0.0(REAL32)))
        SEQ
          ax := bx - (px + (hx * (17.0(REAL32) * (REAL32 ROUND k))))
          ay := by - (py + (hy * (17.0(REAL32) * (REAL32 ROUND k))))
          far := SQRT (((ax * ax) + (ay * ay)) + 0.01(REAL32))
          IF
            far < 17.0(REAL32)
              REAL32 push, now :
              SEQ
                ax := ax / far
                ay := ay / far
                push := (((vx * ax) + (vy * ay)) * 1.35(REAL32)) + 25.0(REAL32)
                now := (bvx * ax) + (bvy * ay)
                IF
                  push > now
                    SEQ
                      bvx := bvx + ((push - now) * ax)
                      bvy := bvy + ((push - now) * ay)
                      IF
                        (push - now) > 70.0(REAL32)
                          chime.note := 67
                        TRUE
                          SKIP
                  TRUE
                    SKIP
                IF
                  played
                    SKIP
                  TRUE
                    SEQ
                      played := TRUE
                      say (t.push, 4.0(REAL32))
                      text.then := t.bowls
            TRUE
              SKIP
      --}}}
      bvx := limit (bvx, -330.0(REAL32), 330.0(REAL32))
      bvy := limit (bvy, -330.0(REAL32), 330.0(REAL32))
      bx := limit (bx + (bvx * dt), 20.0(REAL32), 1255.0(REAL32))
      by := limit (by + (bvy * dt), 20.0(REAL32), 420.0(REAL32))
      --{{{  walls and ground, up to three times
      BOOL free :
      SEQ
        free := FALSE
        SEQ i = 0 FOR 3
          IF
            free
              SKIP
            TRUE
              VAL round IS [[1.0(REAL32), 0.0(REAL32)], [0.7071(REAL32), 0.7071(REAL32)], [0.0(REAL32), 1.0(REAL32)], [-0.7071(REAL32), 0.7071(REAL32)],
                            [-1.0(REAL32), 0.0(REAL32)], [-0.7071(REAL32), -0.7071(REAL32)], [0.0(REAL32), -1.0(REAL32)], [0.7071(REAL32), -0.7071(REAL32)]] :
              SEQ
                nx := 0.0(REAL32)
                ny := 0.0(REAL32)
                SEQ k = 0 FOR 8
                  IF
                    solid (bx + (round[k][0] * 8.5(REAL32)), by + (round[k][1] * 8.5(REAL32)))
                      SEQ
                        nx := nx - round[k][0]
                        ny := ny - round[k][1]
                    TRUE
                      SKIP
                far := SQRT ((nx * nx) + (ny * ny))
                IF
                  far < 0.1(REAL32)
                    free := TRUE
                  TRUE
                    REAL32 into :
                    SEQ
                      nx := nx / far
                      ny := ny / far
                      bx := bx + nx
                      by := by + ny
                      into := (bvx * nx) + (bvy * ny)
                      IF
                        into < 0.0(REAL32)
                          SEQ
                            bvx := bvx - ((into * 1.5(REAL32)) * nx)
                            bvy := bvy - ((into * 1.5(REAL32)) * ny)
                            IF
                              into < (-60.0(REAL32))
                                play.splash (40, 2500)
                              TRUE
                                SKIP
                        TRUE
                          SKIP
      --}}}
      --{{{  a bowl?
      SEQ s = 0 FOR shells
        VAL ax IS bx - (REAL32 ROUND (sx[s] + 9)) :
        VAL ay IS by - (REAL32 ROUND (sy[s] + 2)) :
        IF
          awake[s] OR (((ABS (ax)) > 20.0(REAL32)) OR ((ABS (ay)) > 19.0(REAL32)))
            SKIP
          TRUE
            SEQ
              awake[s] := TRUE
              glow[s] := 1.0(REAL32)
              chime.note := shell.note[known]
              known := known + 1
              play.splash (10, 16000)
              fade.play := fade.play + 0.05(REAL32)
              fade.goal := fade.play
              SEQ i = 0 FOR 8
                drop (REAL32 ROUND ((sx[s] + 2) + (i * 2)), REAL32 ROUND (sy[s] - 2), (REAL32 ROUND (i - 4)) * 9.0(REAL32),
                      -(40.0(REAL32) + (REAL32 ROUND ((i * 13) /\ 31))), TRUE)
              CASE known
                1
                  say (t.fire1, 5.0(REAL32))
                2
                  say (t.fire2, 5.0(REAL32))
                ELSE
                  SEQ
                    solved := TRUE
                    gate.move := -1.0(REAL32)
      --}}}
  :
  --}}}
  --{{{  PROC build.ice
  PROC build.ice ()
    -- thin ice into some of the holes, and where the icicles hang
    SEQ
      SEQ n = 0 FOR (SIZE plates) * (INT (lev = ice))
        VAL left IS holes[plates[n]][0] - 4 :
        SEQ
          broken[n] := FALSE
          SEQ s = 0 FOR screens
            plate.shown[s][n] := FALSE
          SEQ j = 0 FOR plate.y
            VAL y IS plate.top + j :
            SEQ
              plate.free[n][j] := [world[y] FROM left FOR plate.x]
              SEQ i = 0 FOR plate.x
                VAL rock IS solid (REAL32 ROUND (left + i), REAL32 ROUND y) :
                IF
                  rock
                    SKIP
                  j < 2
                    world[y][left + i] := BYTE ((c.sand + 7) - j)
                  TRUE
                    world[y][left + i] := BYTE ((c.caustic + (8 * (j / 8))) + (((i + j) >> 1) /\ 7))
      SEQ n = 0 FOR SIZE loose[0]
        INT y :
        SEQ
          y := loose[falls][n][1]
          WHILE solid (REAL32 ROUND loose[falls][n][0], REAL32 ROUND y)
            y := y + 1
          icy.home[n] := REAL32 ROUND (y - 4)
          icy[n] := icy.home[n]
          icy.speed[n] := 0.0(REAL32)
          icy.shake[n] := 0.0(REAL32)
          icy.rest[n] := 0.0(REAL32)
  :
  --}}}
  --{{{  PROC sonar
  PROC sonar (VAL REAL32 dt)
    SEQ
      next.song := next.song - dt
      SEQ p = 0 FOR pings
        ping.age[p] := ping.age[p] + dt
      --{{{  a new song?
      IF
        sing AND ((next.song < 0.0(REAL32)) AND (mode = m.play))
          SEQ
            next.song := 0.7(REAL32)
            IF
              (lev = city) AND (chase > 0.0(REAL32))
                chase := 5.0(REAL32)
              TRUE
                SKIP
            play.call (call.sonar)
            last.ping := (last.ping + 1) \ pings
            ping.x[last.ping] := px
            ping.y[last.ping] := py
            ping.hx[last.ping] := hx
            ping.hy[last.ping] := hy
            ping.age[last.ping] := 0.0(REAL32)
            SEQ w = 0 FOR waves
              VAL turn IS (REAL32 ROUND (w - (waves / 2))) * 0.13(REAL32) :
              VAL s IS sine (turn) :
              VAL c IS cosine (turn) :
              VAL ax IS (hx * c) - (hy * s) :
              VAL ay IS (hy * c) + (hx * s) :
              SEQ
                wave.x[w] := px + (ax * 24.0(REAL32))
                wave.y[w] := py + (ay * 24.0(REAL32))
                wave.vx[w] := ax * 340.0(REAL32)
                wave.vy[w] := ay * 340.0(REAL32)
                wave.life[w] := 0.75(REAL32)
        TRUE
          SKIP
      sing := FALSE
      --}}}
      SEQ w = 0 FOR waves
        IF
          wave.life[w] > 0.0(REAL32)
            REAL32 x, y :
            SEQ
              x := wave.x[w] + (wave.vx[w] * dt)
              y := wave.y[w] + (wave.vy[w] * dt)
              --{{{  what does it hit?
              SEQ s = 0 FOR shells
                VAL ax IS x - (REAL32 ROUND (sx[s] + (shell.x / 2))) :
                VAL ay IS y - (REAL32 ROUND (sy[s] + (shell.y / 2))) :
                IF
                  (lev <> city) AND (((ABS (ax)) < 16.0(REAL32)) AND ((ABS (ay)) < 14.0(REAL32)))
                    answer (s)
                  TRUE
                    SKIP
              IF
                (lev = machine) AND ((x > (REAL32 ROUND (core.x0 - 60))) AND (y > (REAL32 ROUND (core.y0 - 40))))
                  VAL i IS (INT ROUND x) - (core.x0 - (core.dx / 2)) :
                  VAL j IS (INT ROUND y) - (core.y0 - (core.dy / 2)) :
                  IF
                    ((i < (cores.x * core.dx)) AND (j < (cores.y * core.dy))) AND
                      ((distance (i \ core.dx, core.dx / 2) < 24) AND (distance (j \ core.dy, core.dy / 2) < 19))
                      SEQ
                        wave.life[w] := 0.0(REAL32)
                        hit.core ((i / core.dx) + ((j / core.dy) * cores.x))
                    TRUE
                      SKIP
                TRUE
                  SKIP
              SEQ n = 0 FOR jellies
                IF
                  ((ABS (x - jx[n])) < 14.0(REAL32)) AND ((ABS (y - jy[n])) < 14.0(REAL32))
                    SEQ
                      IF
                        (lev = machine) AND (asleep[n] <= 0.0(REAL32))
                          SEQ
                            shades.known := TRUE
                            say (t.gone, 3.0(REAL32))
                            SEQ i = 0 FOR 5
                              drop (jx[n] + (REAL32 ROUND ((i * 4) - 8)), jy[n], (REAL32 ROUND (i - 2)) * 9.0(REAL32), -30.0(REAL32), TRUE)
                        TRUE
                          SKIP
                      asleep[n] := 6.0(REAL32)
                  TRUE
                    SKIP
              SEQ n = 0 FOR sharks
                IF
                  ((ABS (x - kx[n])) < 26.0(REAL32)) AND ((ABS (y - ky[n])) < 13.0(REAL32))
                    SEQ
                      dizzy[n] := 5.0(REAL32)
                      angry[n] := 0.0(REAL32)
                  TRUE
                    SKIP
              IF
                falls >= 0
                  SEQ n = 0 FOR SIZE loose[0]         -- the song makes them fall
                    IF
                      ((ABS (x - (REAL32 ROUND loose[falls][n][0]))) < 12.0(REAL32)) AND ((ABS (y - (icy[n] + 8.0(REAL32)))) < 14.0(REAL32))
                        shake (n)
                      TRUE
                        SKIP
                TRUE
                  SKIP
              IF
                (lev = city) AND (((ABS (x - bx)) < 16.0(REAL32)) AND ((ABS (y - by)) < 16.0(REAL32)))
                  SEQ                        -- the sun follows who sings to it
                    chase := 5.0(REAL32)
                    wave.life[w] := 0.0(REAL32)
                    IF
                      played
                        SKIP
                      TRUE
                        SEQ
                          played := TRUE
                          say (t.push, 4.0(REAL32))
                          text.then := t.bowls
                TRUE
                  SKIP
              SEQ c = 0 FOR calves
                IF
                  ((ABS (x - ox[c])) < 20.0(REAL32)) AND (((ABS (y - oy[c])) < 18.0(REAL32)) AND (NOT found[c]))
                    find (c)
                  TRUE
                    SKIP
              SEQ f = 0 FOR fishes
                IF
                  ((ABS (x - fx[f])) < 16.0(REAL32)) AND ((ABS (y - fy[f])) < 16.0(REAL32))
                    follow[f] := 9.0(REAL32)
                  TRUE
                    SKIP
              IF
                ((gate.high > 0) AND (x > (REAL32 ROUND (gate.x[lev] - 6)))) AND ((y > (REAL32 ROUND gate.y)) AND
                  (y < (REAL32 ROUND (gate.y + gate.high))))
                  hum ()
                TRUE
                  SKIP
              --}}}
              wave.life[w] := wave.life[w] - dt
              wave.x[w] := x
              wave.y[w] := y
              IF
                solid (x, y) OR (y < (REAL32 ROUND (surface[lev] + 2)))
                  wave.life[w] := 0.0(REAL32)
                TRUE
                  SKIP
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC sting
  PROC sting (VAL REAL32 dt)
    -- the jellyfish go up and down. Who touches one loses air
    SEQ
      jelly.time := jelly.time + dt
      hurt := hurt - dt
      SEQ n = 0 FOR jellies
        REAL32 up, ax, ay, far :
        SEQ
          up := sine ((jelly.time * 0.7(REAL32)) + ((REAL32 ROUND n) * 1.9(REAL32)))
          up := (REAL32 ROUND jelly.at[lev][n][1]) + (up * (REAL32 ROUND jelly.at[lev][n][2]))
          IF
            asleep[n] > 0.0(REAL32)
              asleep[n] := asleep[n] - dt
            TRUE
              SEQ
                up := limit (up - jy[n], -(45.0(REAL32) * dt), 45.0(REAL32) * dt)
                jy[n] := jy[n] + up
                ax := px - jx[n]
                ay := py - jy[n]
                far := SQRT ((ax * ax) + (ay * ay))
                IF
                  ((far < 21.0(REAL32)) AND (far > 0.5(REAL32))) AND ((hurt < 0.0(REAL32)) AND (mode = m.play))
                    SEQ
                      hurt := 1.6(REAL32)
                      air := limit (air - 0.12(REAL32), 0.0(REAL32), 1.0(REAL32))
                      vx := (ax / far) * 230.0(REAL32)
                      vy := (ay / far) * 230.0(REAL32)
                      play.call (call.hurt)
                  TRUE
                    SKIP
  :
  --}}}
  --{{{  PROC hunt
  PROC hunt (VAL REAL32 dt)
    -- sharks swim to and fro. If the dolphin comes near they hunt it for some seconds.
    -- The song makes them dizzy
    SEQ n = 0 FOR sharks
      IF
        shark.at[lev][n][0] < 0
          SKIP
        TRUE
          REAL32 ax, ay, far, gx, gy, nx, ny, most :
          SEQ
            ax := px - kx[n]
            ay := py - ky[n]
            far := SQRT (((ax * ax) + (ay * ay)) + 1.0(REAL32))
            dizzy[n] := dizzy[n] - dt
            --{{{  where to?
            IF
              (dizzy[n] > 0.0(REAL32)) OR ((mode <> m.play) OR (NOT in.water))
                angry[n] := 0.0(REAL32)
              angry[n] > 0.0(REAL32)
                SEQ
                  angry[n] := angry[n] - dt
                  IF
                    angry[n] <= 0.0(REAL32)
                      dizzy[n] := 3.0(REAL32)                 -- it is tired
                    TRUE
                      SKIP
              far < 135.0(REAL32)
                angry[n] := 5.0(REAL32)
              TRUE
                SKIP
            IF
              angry[n] > 0.0(REAL32)
                SEQ
                  most := 178.0(REAL32)
                  gx := (ax / far) * most
                  gy := (ay / far) * most
              TRUE
                SEQ
                  most := 46.0(REAL32)
                  gx := side.k[n] * most
                  gy := ((REAL32 ROUND shark.at[lev][n][1]) - ky[n]) * 0.6(REAL32)
                  gy := limit (gy, -40.0(REAL32), 40.0(REAL32))
                  VAL away IS kx[n] - (REAL32 ROUND shark.at[lev][n][0]) :
                  IF
                    away > 130.0(REAL32)
                      gx := -most
                    away < (-130.0(REAL32))
                      gx := most
                    TRUE
                      SKIP
            --}}}
            most := 3.0(REAL32) * dt
            kvx[n] := kvx[n] + ((gx - kvx[n]) * most)
            kvy[n] := kvy[n] + ((gy - kvy[n]) * most)
            nx := kx[n] + (kvx[n] * dt)
            ny := ky[n] + (kvy[n] * dt)
            IF
              kvx[n] > 8.0(REAL32)
                side.k[n] := 1.0(REAL32)
              kvx[n] < (-8.0(REAL32))
                side.k[n] := -1.0(REAL32)
              TRUE
                SKIP
            --{{{  rocks
            REAL32 nose, tail :
            BOOL wall, ground :
            SEQ
              nose := nx + (side.k[n] * 24.0(REAL32))
              tail := nx - (side.k[n] * 14.0(REAL32))
              wall := solid (nose, ky[n])
              ground := solid (nx, ny + 11.0(REAL32)) OR (solid (tail, ny + 9.0(REAL32)) OR solid (nx, ny - 9.0(REAL32)))
              IF
                wall
                  SEQ
                    kvx[n] := -(side.k[n] * 40.0(REAL32))
                    IF
                      angry[n] > 0.0(REAL32)
                        SKIP
                      TRUE
                        side.k[n] := -side.k[n]
                TRUE
                  kx[n] := nx
              IF
                ground
                  kvy[n] := -30.0(REAL32)
                ny < (REAL32 ROUND (surface[lev] + 14))
                  kvy[n] := 0.0(REAL32)
                TRUE
                  ky[n] := ny
              IF
                ground AND (NOT solid (kx[n], ky[n] - 12.0(REAL32)))
                  ky[n] := ky[n] - (30.0(REAL32) * dt)
                TRUE
                  SKIP
            --}}}
            --{{{  bite
            ax := px - (kx[n] + (side.k[n] * 14.0(REAL32)))
            ay := py - ky[n]
            far := SQRT (((ax * ax) + (ay * ay)) + 1.0(REAL32))
            IF
              (angry[n] > 0.0(REAL32)) AND ((far < 20.0(REAL32)) AND (hurt < 0.0(REAL32)))
                SEQ
                  hurt := 1.6(REAL32)
                  air := limit (air - 0.18(REAL32), 0.0(REAL32), 1.0(REAL32))
                  vx := (ax / far) * 250.0(REAL32)
                  vy := (ay / far) * 250.0(REAL32)
                  play.call (call.hurt)
                  angry[n] := 0.0(REAL32)
                  dizzy[n] := 2.5(REAL32)
              TRUE
                SKIP
            --}}}
  :
  --}}}
  --{{{  PROC play.calves
  PROC play.calves (VAL REAL32 dt)
    -- lost ones swim in circles, the others follow the dolphin one behind the other
    INT place.behind :
    SEQ
      place.behind := 0
      SEQ c = 0 FOR calves
        IF
          calf.at[lev][c][0] < 0
            SKIP
          TRUE
            REAL32 gx, gy, speed :
            SEQ
              IF
                found[c]
                  REAL32 aside, back :
                  SEQ
                    aside := 15.0(REAL32) * (REAL32 ROUND (1 - (2 * (place.behind /\ 1))))
                    back := 40.0(REAL32) + (17.0(REAL32) * (REAL32 ROUND place.behind))
                    gx := ((px - (hx * back)) - (hy * aside)) - ox[c]
                    gy := ((py - (hy * back)) + (hx * aside)) - oy[c]
                    gx := gx * 3.2(REAL32)
                    gy := gy * 3.2(REAL32)
                    place.behind := place.behind + 1
                TRUE
                  VAL t IS (jelly.time * 1.3(REAL32)) + (REAL32 ROUND (2 * c)) :
                  VAL s IS sine (t) :
                  VAL k IS cosine (t) :
                  SEQ
                    gx := (((REAL32 ROUND calf.at[lev][c][0]) + (24.0(REAL32) * s)) - ox[c]) * 4.0(REAL32)
                    gy := (((REAL32 ROUND calf.at[lev][c][1]) + (9.0(REAL32) * k)) - oy[c]) * 4.0(REAL32)
              speed := SQRT ((gx * gx) + (gy * gy))
              IF
                speed > 340.0(REAL32)
                  SEQ
                    gx := (gx * 340.0(REAL32)) / speed
                    gy := (gy * 340.0(REAL32)) / speed
                    speed := 340.0(REAL32)
                TRUE
                  SKIP
              ox[c] := ox[c] + (gx * dt)
              oy[c] := oy[c] + (gy * dt)
              IF
                speed > 14.0(REAL32)
                  SEQ
                    ohx[c] := gx / speed
                    ohy[c] := gy / speed
                TRUE
                  SEQ
                    ohx[c] := hx
                    ohy[c] := hy
              obeat[c] := obeat[c] + (dt * (4.0(REAL32) + (speed * 0.05(REAL32))))
              IF
                obeat[c] >= (REAL32 ROUND beats)
                  obeat[c] := 0.0(REAL32)
                TRUE
                  SKIP
  :
  --}}}
  --{{{  PROC blow
  PROC blow (VAL REAL32 dt)
    -- in the cave air comes out of the ground in some places
    IF
      lev = cave
        SEQ
          stream.time := stream.time - dt
          IF
            stream.time < 0.0(REAL32)
              INT v :
              REAL32 a :
              SEQ
                stream.time := 0.1(REAL32)
                random (a)
                v := (dice >> 5) \ (SIZE vents)
                VAL x IS (REAL32 ROUND vents[v][0]) + (a * 9.0(REAL32)) :
                VAL y IS REAL32 ROUND (vent.y[v] - 4) :
                IF
                  ((ABS (x - px)) < 230.0(REAL32)) AND ((ABS (y - py)) < 170.0(REAL32))
                    drop (x, y, a * 5.0(REAL32), -38.0(REAL32), TRUE)
                  TRUE
                    SKIP
            TRUE
              SKIP
          SEQ v = 0 FOR SIZE vents
            VAL up IS (REAL32 ROUND vent.y[v]) - py :
            VAL aside IS ABS (px - (REAL32 ROUND vents[v][0])) :
            IF
              ((up > (-10.0(REAL32))) AND (up < 85.0(REAL32))) AND (aside < 30.0(REAL32))
                air := limit (air + (dt * 0.9(REAL32)), 0.0(REAL32), 1.0(REAL32))
              TRUE
                SKIP
      TRUE
        SKIP
  :
  --}}}
  --{{{  PROC cave.light
  PROC cave.light ()
    -- how bright is each lamp? Half of them with each picture
    REAL32 dolphin :
    SEQ
      lamps.part := 1 - lamps.part
      VAL half IS lamps / 2 :
      VAL i0 IS view.left / lamp.x :
      VAL j0 IS view.top / lamp.y :
      VAL full IS REAL32 ROUND daylight :
      SEQ
        SEQ k = lamps.part * half FOR half
          REAL32 b, x, y, ax, ay, d, w, t :
          INT i, j, level :
          SEQ
            --{{{  its place near the view
            i := (k \ lamps.x) - (i0 \ lamps.x)
            IF
              i < 0
                i := i + lamps.x
              TRUE
                SKIP
            j := (k / lamps.x) - (j0 \ lamps.y)
            IF
              j < 0
                j := j + lamps.y
              TRUE
                SKIP
            x := REAL32 ROUND ((i0 + i) * lamp.x)
            y := REAL32 ROUND ((j0 + j) * lamp.y)
            --}}}
            --{{{  the dolphin shines a little bit
            ax := x - px
            ay := y - py
            d := SQRT (((ax * ax) + (ay * ay)) + 1.0(REAL32))
            b := 0.0(REAL32)
            IF
              d < 120.0(REAL32)
                b := (1.0(REAL32) - (d / 120.0(REAL32))) * 0.32(REAL32)
              TRUE
                SKIP
            --}}}
            --{{{  crystals
            SEQ s = 0 FOR shells
              IF
                awake[s]
                  SEQ
                    ax := x - (REAL32 ROUND (sx[s] + 9))
                    ay := y - (REAL32 ROUND (sy[s] - 8))
                    d := SQRT ((ax * ax) + (ay * ay))
                    IF
                      d < 150.0(REAL32)
                        b := b + ((1.0(REAL32) - (d / 150.0(REAL32))) * 0.9(REAL32))
                      TRUE
                        SKIP
                TRUE
                  SKIP
            --}}}
            --{{{  songs: the light goes with the sound and then fades
            SEQ p = 0 FOR pings
              IF
                ping.age[p] < 3.8(REAL32)
                  SEQ
                    ax := x - ping.x[p]
                    ay := y - ping.y[p]
                    d := SQRT (((ax * ax) + (ay * ay)) + 1.0(REAL32))
                    t := ping.age[p] - (d / 400.0(REAL32))
                    IF
                      (t > 0.0(REAL32)) AND ((t < 2.8(REAL32)) AND (d < 400.0(REAL32)))
                        SEQ
                          w := ((ax * ping.hx[p]) + (ay * ping.hy[p])) / d
                          w := 0.4(REAL32) + (w * 0.9(REAL32))
                          IF
                            (w < 0.3(REAL32)) OR (d < 60.0(REAL32))
                              w := 0.3(REAL32)
                            w > 1.0(REAL32)
                              w := 1.0(REAL32)
                            TRUE
                              SKIP
                          t := 1.0(REAL32) - (t / 2.8(REAL32))
                          b := b + (((w * t) * (1.15(REAL32) - (d / 400.0(REAL32)))))
                      TRUE
                        SKIP
                TRUE
                  SKIP
            --}}}
            IF
              b > 1.0(REAL32)
                b := 1.0(REAL32)
              TRUE
                SKIP
            level := INT ROUND (b * full)
            VAL first IS (c.lamps + (k * shades)) * 3 :
            SEQ s = 0 FOR shades
              SEQ i = 0 FOR 3
                dac.bytes[(first + (3 * s)) + i] := BYTE ((cave.colours[s][i] * level) >> 6)
        send.colours (c.lamps + ((lamps.part * half) * shades), half * shades)
        --{{{  dolphin, sharks and the other figures
        dolphin := 0.5(REAL32)
        IF
          ping.age[last.ping] < 2.0(REAL32)
            dolphin := 1.0(REAL32) - (ping.age[last.ping] * 0.25(REAL32))
          TRUE
            SKIP
        VAL level IS INT ROUND (dolphin * full) :
        IF
          lamps.part = 0
            SEQ
              SEQ i = 3 FOR 39
                dac.bytes[i] := BYTE (((INT full.bytes[i]) * level) >> 6)
              send.colours (1, 13)
          shown.daylight[1] = daylight
            SKIP
          TRUE
            SEQ
              SEQ i = 3 * 16 FOR 3 * 30
                dac.bytes[i] := BYTE (((INT full.bytes[i]) * daylight) >> 6)
              send.colours (16, 30)
              shown.daylight[1] := daylight
        --}}}
  :
  --}}}
  --{{{  PROC all.light
  PROC all.light ()
    IF
      lev = cave
        cave.light ()
      TRUE
        move.light ()
  :
  --}}}
  --{{{  PROC stream
  PROC stream (VAL REAL32 dt)
    -- bubbles show where the current goes
    SEQ
      IF
        (lev <> sea) AND (lev <> ice)
          SKIP
        TRUE
          stream.time := stream.time - dt
      IF
        ((lev = sea) OR (lev = ice)) AND (stream.time < 0.0(REAL32))
          REAL32 a, b :
          INT z :
          SEQ
            z := (dice >> 5) \ zones
            stream.time := 0.12(REAL32)
            random (a)
            random (b)
            a := (REAL32 ROUND (view.left + 160)) + (a * 170.0(REAL32))
            b := (REAL32 ROUND ((current[lev][z][1] + current[lev][z][3]) / 2)) +
                 (b * (REAL32 ROUND ((current[lev][z][3] - current[lev][z][1]) / 2)))
            IF
              ((a > (REAL32 ROUND current[lev][z][0])) AND (a < (REAL32 ROUND current[lev][z][2]))) AND
                ((b > (REAL32 ROUND view.top)) AND ((b < (REAL32 ROUND (view.top + view.y))) AND (NOT solid (a, b))))
                drop (a, b, 0.0(REAL32), 0.0(REAL32), TRUE)
              TRUE
                SKIP
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC build.gate
  PROC build.gate (VAL BOOL first)
    -- crystal, where there is water in the cave. solid knows its colours as ground
    INT last :
    SEQ
      IF
        gate.x[lev] < 0
          SEQ
            gate.y := 0
            gate.high := 0
        first
          SEQ
            gate.y := gate.from[lev]
            WHILE NOT solid (REAL32 ROUND (gate.x[lev] + (gate.wide / 2)), REAL32 ROUND gate.y)
              gate.y := gate.y - 1
            gate.y := gate.y - 8
            last := 0
            SEQ j = 0 FOR gate.most - 8
              VAL y IS gate.y + j :
              SEQ
                gate.free[j] := [world[y] FROM gate.x[lev] FOR gate.wide]
                gate.closed[j] := gate.free[j]
                SEQ i = 0 FOR gate.wide
                  VAL rock IS solid (REAL32 ROUND (gate.x[lev] + i), REAL32 ROUND y) :
                  IF
                    rock
                      SKIP
                    (i = 0) OR (i = (gate.wide - 1))
                      SEQ
                        last := j
                        gate.closed[j][i] := BYTE gate.edge[lev]
                    TRUE
                      VAL n IS ((i + ((j + ((i / 5) * 9)) / 4)) /\ 7) :
                      gate.closed[j][i] := BYTE (gate.first[lev] + n)
            gate.high := last + 1
        TRUE
          SKIP
      SEQ j = 0 FOR gate.high
        [world[gate.y + j] FROM gate.x[lev] FOR gate.wide] := gate.closed[j]
  :
  --}}}
  --{{{  PROC move.gate
  PROC move.gate (VAL REAL32 dt)
    SEQ
      --{{{  its song
      IF
        humming >= 0.0(REAL32)
          INT now, before :
          SEQ
            before := INT TRUNC (humming * 2.0(REAL32))
            humming := humming + dt
            now := INT TRUNC (humming * 2.0(REAL32))
            IF
              now = before
                SKIP
              now < (SIZE song)
                chime.note := shell.note[song[now]]
              TRUE
                humming := -1.0(REAL32)
        TRUE
          SKIP
      --}}}
      SEQ s = 0 FOR shells
        glow[s] := glow[s] - dt
      IF
        ((NOT heard) AND (gate.high > 0)) AND ((px > (REAL32 ROUND (gate.x[lev] - 90))) AND (py > (REAL32 ROUND (gate.from[lev] - 85))))
          hum ()
        TRUE
          SKIP
      --{{{  open
      IF
        solved AND (gate.open < gate.high)
          SEQ
            IF
              (gate.move < 0.0(REAL32)) AND ((gate.move + dt) >= 0.0(REAL32))
                SEQ
                  play.splash (8, 1500)
                  IF
                    lev = ice
                      say (t.melt, 6.0(REAL32))
                    lev = city
                      say (t.fire3, 6.0(REAL32))
                    lev = time
                      say (t.grow3, 6.0(REAL32))
                    lev = cave
                      say (t.bright, 6.0(REAL32))
                    TRUE
                      SEQ
                        say (t.open, 6.0(REAL32))
                        be.silent (TRUE)
                        fade.play := 0.66(REAL32)
                        fade.goal := fade.play
              TRUE
                SKIP
            gate.move := gate.move + dt
            WHILE (gate.open < gate.high) AND ((REAL32 ROUND gate.open) < (gate.move * 40.0(REAL32)))
              SEQ
                [world[gate.y + gate.open] FROM gate.x[lev] FOR gate.wide] := gate.free[gate.open]
                gate.open := gate.open + 1
        TRUE
          SKIP
      --}}}
  :
  --}}}
  --{{{  PROC wake
  PROC wake ()
    -- the dolphin is at the start
    SEQ
      px := REAL32 ROUND start.x[lev]
      py := REAL32 ROUND start.y[lev]
      vx := 60.0(REAL32)
      vy := 0.0(REAL32)
      hx := 1.0(REAL32)
      hy := 0.0(REAL32)
      roll := 0.0(REAL32)
      in.ring := FALSE
      thrown := FALSE
      IF
        lev = time
          era := 2                           -- it wakes up today
        TRUE
          SKIP
      in.water := TRUE
      touching := FALSE
      wall.x := 0.0(REAL32)
      wall.y := 0.0(REAL32)
      wall.time := 0.0(REAL32)
      air := 1.0(REAL32)
      next.beep := 0.0(REAL32)
      next.song := 0.0(REAL32)
      sing := FALSE
      hurt := 0.0(REAL32)
      mode := m.play
      fade.goal := fade.play
      SEQ w = 0 FOR waves
        wave.life[w] := 0.0(REAL32)
      SEQ d = 0 FOR drops
        life[d] := 0.0(REAL32)
  :
  --}}}
  --{{{  PROC begin
  PROC begin (VAL BOOL first)
    SEQ
      known := 0
      solved := FALSE
      heard := FALSE
      hints := 0
      humming := -1.0(REAL32)
      gate.open := 0
      gate.move := 0.0(REAL32)
      jelly.time := 0.0(REAL32)
      n.found := 0
      stream.time := 0.0(REAL32)
      warned := 0.0(REAL32)
      SEQ c = 0 FOR calves
        SEQ
          found[c] := FALSE
          ox[c] := REAL32 ROUND calf.at[lev][c][0]
          oy[c] := REAL32 ROUND calf.at[lev][c][1]
          ohx[c] := 1.0(REAL32)
          ohy[c] := 0.0(REAL32)
          obeat[c] := 0.0(REAL32)
          calf.pose[c] := -1
      SEQ n = 0 FOR sharks
        SEQ
          kx[n] := REAL32 ROUND shark.at[lev][n][0]
          ky[n] := REAL32 ROUND shark.at[lev][n][1]
          kvx[n] := 0.0(REAL32)
          kvy[n] := 0.0(REAL32)
          angry[n] := 0.0(REAL32)
          dizzy[n] := 0.0(REAL32)
          side.k[n] := 1.0(REAL32)
      fade.play := 1.0(REAL32)
      SEQ s = 0 FOR shells
        SEQ
          glow[s] := 0.0(REAL32)
          awake[s] := FALSE
      SEQ p = 0 FOR pings
        ping.age[p] := 99.0(REAL32)
      last.ping := 0
      SEQ f = 0 FOR fishes
        SEQ
          fx[f] := REAL32 ROUND fish.at[lev][f][0]
          fy[f] := REAL32 ROUND fish.at[lev][f][1]
          fv[f] := 1.0(REAL32)
          fear[f] := 0.0(REAL32)
          follow[f] := 0.0(REAL32)
      SEQ n = 0 FOR jellies
        SEQ
          jx[n] := REAL32 ROUND jelly.at[lev][n][0]
          jy[n] := REAL32 ROUND jelly.at[lev][n][1]
          asleep[n] := 0.0(REAL32)
      IF
        first
          SEQ
            SEQ s = 0 FOR shells
              INT y :
              SEQ
                y := shell.at[lev][s][1]
                WHILE NOT solid (REAL32 ROUND shell.at[lev][s][0], REAL32 ROUND y)
                  y := y + 1
                sx[s] := shell.at[lev][s][0] - (shell.x / 2)
                sy[s] := (y - shell.y) + 3
            IF
              lev = cave
                SEQ v = 0 FOR SIZE vents
                  SEQ
                    vent.y[v] := vents[v][1]
                    WHILE NOT solid (REAL32 ROUND vents[v][0], REAL32 ROUND vent.y[v])
                      vent.y[v] := vent.y[v] + 1
              TRUE
                SKIP
            SEQ s = 0 FOR screens
              gate.shown[s] := gate.most
        TRUE
          SKIP
      IF
        (lev = ice) OR (lev = city)
          SEQ
            falls := INT (lev = city)
            IF
              first
                build.ice ()
              TRUE
                SKIP
            IF
              lev = ice
                fade.play := 0.7(REAL32)            -- it gets brighter with each hole
              TRUE
                SEQ
                  fade.play := 0.85(REAL32)
                  played := FALSE
                  chase := 0.0(REAL32)
                  bx := REAL32 ROUND ball.at[0]
                  by := REAL32 ROUND ball.at[1]
                  bvx := 0.0(REAL32)
                  bvy := 0.0(REAL32)
        TRUE
          falls := -1
      build.gate (first)
      IF
        first
          SEQ s = 0 FOR screens
            gate.shown[s] := gate.high
        TRUE
          be.silent (FALSE)
      IF
        lev = time
          SEQ
            era := 2
            shown.daylight := [-1, -1, -1]
            journeys := 0
        TRUE
          SKIP
      --{{{  the machine, and home
      voices := 28
      final := -1.0(REAL32)
      credit := 0
      credit.time := 5.0(REAL32)
      way.now := 0
      way.time := 0.0(REAL32)
      IF
        lev = machine
          SEQ
            era := 3
            n.on := 0
            no.link := 0.0(REAL32)
            shades.known := FALSE
            SEQ n = 0 FOR cores
              SEQ
                core.on[n] := FALSE
                core.flash[n] := 0.0(REAL32)
                core.next[n] := -1.0(REAL32)
            count.cores ()
        lev = home
          SEQ
            n.found := calves
            SEQ c = 0 FOR calves
              found[c] := TRUE
        TRUE
          SKIP
      --}}}
      wake ()
      IF
        throw[lev][2] > 0
          --{{{  here it comes
          SEQ
            thrown := TRUE
            in.water := FALSE
            px := REAL32 ROUND throw[lev][0]
            py := REAL32 ROUND throw[lev][1]
            vx := REAL32 ROUND throw[lev][2]
            vy := -(REAL32 ROUND throw[lev][3])
            hx := 0.6(REAL32)
            hy := -0.8(REAL32)
            play.call (call.leap)
          --}}}
        TRUE
          SKIP
      say (first.text[lev], 6.0(REAL32))
  :
  --}}}
  --{{{  PROC story
  PROC story (VAL REAL32 dt)
    REAL32 brighter :
    SEQ
      brighter := 0.9(REAL32)
      IF
        thrown AND in.water
          thrown := FALSE
        thrown
          brighter := 3.0(REAL32)                   -- everybody should see it fly
        TRUE
          SKIP
      --{{{  daylight
      fade := fade + (limit (fade.goal - fade, -(0.9(REAL32) * dt), brighter * dt))
      daylight := INT ROUND (fade * 64.0(REAL32))
      --}}}
      --{{{  text
      IF
        text.time > 0.0(REAL32)
          SEQ
            text.time := text.time - dt
            IF
              (text.time <= 0.0(REAL32)) AND (text.then >= 0)
                SEQ
                  text.number := text.then
                  text.time := 4.0(REAL32)
                  text.then := -1
              TRUE
                SKIP
        TRUE
          SKIP
      --}}}
      IF
        wish >= 0
          SEQ
            next.level := wish
            over := TRUE
        TRUE
          SKIP
      IF
        mode = m.play
          IF
            (px > (REAL32 ROUND exit.x)) AND (lev <> machine)
              SEQ
                mode := m.end
                fade.goal := 0.0(REAL32)
                next.level := (lev + 1) \ levels
                say (cards[next.level][0], 9.0(REAL32))
            air <= 0.0(REAL32)
              SEQ
                mode := m.air
                fade.goal := 0.0(REAL32)
                say (t.again, 4.0(REAL32))
            air < 0.3(REAL32)
              SEQ
                next.beep := next.beep - dt
                IF
                  next.beep < 0.0(REAL32)
                    SEQ
                      next.beep := 0.6(REAL32) + (air * 3.0(REAL32))       -- less air: more often
                      alarm.now := 0
                      IF
                        text.time <= 0.0(REAL32)
                          say (t.air, 2.0(REAL32))
                        TRUE
                          SKIP
                  TRUE
                    SKIP
            TRUE
              SKIP
        mode = m.end
          over := fade < 0.01(REAL32)
        (fade > 0.01(REAL32)) OR (text.time > 0.0(REAL32))
          SKIP
        TRUE
          wake ()
  :
  --}}}
  --{{{  PROC move.mouse
  PROC move.mouse (VAL []BYTE answer, VAL [2]INT at)
    -- answer: what the server says, at: registers of function 3
    INT ax, ay, new :
    BOOL moved, far :
    --{{{  INT FUNCTION word
    INT FUNCTION word (VAL INT place)
      INT n :
      VALOF
        SEQ
          n := (INT answer[place]) \/ ((INT answer[place + 1]) << 8)
          IF
            n > 32767
              n := n - 65536
            TRUE
              SKIP
        RESULT n
    :
    --}}}
    SEQ
      new := (INT answer[at[0] + dos.interrupt.regs.bx]) /\ 3
      ax := word (at[0] + dos.interrupt.regs.cx) / tb.mouse.fine
      ay := word (at[0] + dos.interrupt.regs.dx) / tb.mouse.fine
      moved := (ax <> driver.x) OR (ay <> driver.y)
      far := (distance (ax, driver.x) + distance (ay, driver.y)) > 2
      IF
        driver.x < 0
          SEQ                                -- the first answer only says where it is
            moved := FALSE
            far := FALSE
            driver.x := ax
            driver.y := ay
        moved AND ((steers OR menu) OR far)
          SEQ
            driver.x := ax
            driver.y := ay
            mouse.x := ax
            mouse.y := ay
        TRUE
          moved := FALSE
      tb.mouse.limit (mouse.x, view.x)
      tb.mouse.limit (mouse.y, view.y)
      IF
        menu
          --{{{  the line under the pointer
          INT line :
          SEQ
            line := tb.menu.line (mouse.x, mouse.y, (view.x - menu.x) / 2,
                                  ((view.y - ((menu.lines * 12) + 7)) / 2) + 3, menu.x, 12, menu.lines)
            IF
              (line >= 0) AND moved
                menu.line := line
              TRUE
                SKIP
            IF
              ((new /\ (~ buttons)) /\ 1) <> 0
                IF
                  line >= 0
                    menu.key := #1C
                  TRUE
                    SKIP
              ((new /\ (~ buttons)) /\ 2) <> 0
                menu.key := #01
              TRUE
                SKIP
          --}}}
        TRUE
          SEQ
            IF
              far
                steers := TRUE
              TRUE
                SKIP
            IF
              ((new /\ (~ buttons)) /\ 2) <> 0
                sing := TRUE
              TRUE
                SKIP
      buttons := new
  :
  --}}}
  --{{{  PROC use.menu
  PROC use.menu ()
    -- one key in the menu. The game stands still meanwhile
    VAL key IS menu.key :
    INT chosen :
    BOOL close :
    SEQ
      chosen := -1
      close := FALSE
      CASE key
        #48, #11
          menu.line := ((menu.line + menu.lines) - 1) \ menu.lines
        #50, #1F
          menu.line := (menu.line + 1) \ menu.lines
        #1C, #39
          chosen := menu.line
        #01
          chosen := 0
        #32
          chosen := 1
        #14
          chosen := 2
        #02, #03, #04, #05, #06, #07, #08
          chosen := 4 + (key - #02)
        ELSE
          SKIP
      CASE chosen
        0
          close := TRUE
        1
          switch.sound := TRUE
        2
          show.speed := NOT show.speed
        3
          SEQ
            wish := lev
            close := TRUE
        4, 5, 6, 7, 8, 9, 10
          SEQ
            wish := chosen - 4
            close := TRUE
        11
          SEQ
            running := FALSE
            close := TRUE
        ELSE
          SKIP
      IF
        close
          SEQ
            menu := FALSE
            menu.line := 0
            --{{{  the pointer waits at the dolphin until the mouse moves
            steers := FALSE
            mouse.x := (INT ROUND px) - view.left
            mouse.y := (INT ROUND py) - view.top
            tb.mouse.limit (mouse.x, view.x)
            tb.mouse.limit (mouse.y, view.y)
            --}}}
            SEQ i = 0 FOR 128
              down[i] := FALSE
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC travel
  PROC travel ()
    -- through a ring into the other time: half a world to the side
    INT x, y :
    BOOL inside :
    REAL32 way :
    SEQ
      x := (INT ROUND px) \ half
      y := INT ROUND py
      inside := FALSE
      SEQ r = 0 FOR SIZE rings
        IF
          (distance (x, rings[r][0]) < 11) AND (distance (y, rings[r][1]) < ring.y)
            inside := TRUE
          TRUE
            SKIP
      IF
        (inside AND (NOT in.ring)) AND (mode = m.play)
          SEQ
            way := REAL32 ROUND half
            IF
              era = 1
                era := 2
              TRUE
                SEQ
                  era := 1
                  way := -way
            px := px + way
            cx := cx + way
            fade := 0.06(REAL32)
            shown.daylight := [-1, -1, -1]
            SEQ w = 0 FOR waves
              wave.life[w] := 0.0(REAL32)
            SEQ d = 0 FOR drops
              life[d] := 0.0(REAL32)
            play.call (call.leap)
            play.splash (6, 18000)
            chime.note := 88
            journeys := journeys + 1
            CASE journeys
              1
                SEQ
                  say (t.ago, 4.0(REAL32))
                  text.then := t.sprout
              2
                say (t.today, 4.0(REAL32))
              ELSE
                SKIP
        TRUE
          SKIP
      in.ring := inside
  :
  --}}}
  --{{{  PROC move.view
  PROC move.view (VAL REAL32 part)
    -- the view follows the dolphin and looks a bit ahead
    VAL gx IS limit ((px - 160.0(REAL32)) + (vx * 0.3(REAL32)), 0.0(REAL32), REAL32 ROUND (world.x - view.x)) :
    VAL gy IS limit ((py - 100.0(REAL32)) + (vy * 0.12(REAL32)), 0.0(REAL32), REAL32 ROUND (world.y - view.y)) :
    SEQ
      cx := cx + ((gx - cx) * part)
      cy := cy + ((gy - cy) * part)
      IF
        era = 1                              -- nobody can see both times at once
          cx := limit (cx, 0.0(REAL32), REAL32 ROUND (half - view.x))
        era = 2
          cx := limit (cx, REAL32 ROUND half, REAL32 ROUND (world.x - view.x))
        TRUE
          SKIP
      view.left := INT ROUND cx
      view.top := INT ROUND cy
  :
  --}}}

  TIMER clock :
  INT now, last, next.frame, second, frames, speed :
  SEQ
    --{{{  start
    SEQ i = 0 FOR 128
      down[i] := FALSE
    last.code := #1C                         -- the Enter key of the start
    running := TRUE
    tb.escape.start ()
    tb.mouse.find (view.x - 1, view.y, mouse)      -- not 320, that is for another range
    steers := FALSE
    buttons := 0
    driver.x := -1
    driver.y := -1
    mouse.x := view.x / 2
    mouse.y := view.y / 2
    menu := FALSE
    menu.line := 0
    menu.key := -1
    loading := TRUE
    show.speed := FALSE
    dice := 1234
    beat := 0.0(REAL32)
    fade := 1.0(REAL32)
    next.level := 0
    lamps.part := 0
    SEQ p = 0 FOR pings
      ping.age[p] := 99.0(REAL32)
    last.ping := 0
    SEQ s = 0 FOR shells
      awake[s] := FALSE
    SEQ a = 0 FOR angles
      VAL t IS ((REAL32 ROUND a) - 8.0(REAL32)) * (pi / 16.0(REAL32)) :
      SEQ
        way.x[a] := cosine (t)
        way.y[a] := sine (t)
    letters.how := [-1, -1]
    SEQ n = 0 FOR 3
      SEQ
        prepare (shark.pictures[n], c.body, FALSE, FALSE, shark.image[n][0])
        prepare (shark.pictures[n], c.body, TRUE, FALSE, shark.image[n][1])
    --}}}
    BOOL first.time :
    SEQ
      first.time := TRUE
      WHILE running
        SEQ
          lev := next.level
          px := REAL32 ROUND throw[lev][0]
          py := REAL32 ROUND throw[lev][1]
          sing := FALSE
          wish := -1
          over := FALSE
          next.drop := 0
          next.bubble := 0.0(REAL32)
          unpacked := -1
          letters.how := [-1, -1]
          loading := TRUE
          menu := FALSE
          frozen := FALSE
          complete := TRUE
          area[s.menu][2] := 0
          menu.key := -1
          start.images ()
          SEQ s = 0 FOR shells
            awake[s] := FALSE
          packing := FALSE
          bank := -1
          --{{{  nothing is on the screens yet
          SEQ s = 0 FOR screens
            SEQ
              old.top[s] := -1
              SEQ j = 0 FOR pose.x
                SEQ
                  old.left[s][j] := world.x
                  old.right[s][j] := -1
              menu.at[s] := [0, 0]
              SEQ n = 0 FOR menu.lines
                shown.look[s][n] := 0
              SEQ slot = 0 FOR slots
                SEQ
                  old[s][slot] := [0, 0, 0, 0]
                  old.look[s][slot] := 0
          --}}}
          --{{{  the workers paint the level, its lines go to all three screens
          -- The first time everybody can watch, later there is a page with a text
          INT number, y, at, all, arrived, sent :
          VAL turn IS (2 * world.y) /\ (~ 3) :         -- then the second text comes
          INT since :
          [world.x]BYTE line :
          [world.y]INT order :               -- in which the lines arrived
          [pose.bytes]BYTE pose :
          --{{{  PROC send.line
          PROC send.line (VAL INT screen, y)
            SEQ
              send.pixels (screen, 0, y, 500)
              send.pixels (screen, 500, y, 500)
              send.pixels (screen, 1000, y, world.x - 1000)
              flush.pixels ()
          :
          --}}}
          --{{{  PROC show.card
          PROC show.card (VAL INT which)
            -- written into the first lines of world, they are not needed at this moment
            SEQ
              SEQ j = 1 FOR view.y
                SEQ i = view.x * which FOR view.x
                  world[j][i] := 0(BYTE)
              view.left := view.x * which
              view.top := 1
              under.used := 0
              write (0, s.text, texts[cards[lev][which]], -1, 176, cards[lev][which])
              SEQ j = 1 FOR view.y
                send.pixels (screens, view.x * which, j, view.x)
              flush.pixels ()
              show (world)
          :
          --}}}
          --{{{  PROC meanwhile
          PROC meanwhile ()
            -- keyboard, sound and light. The first time the view goes through the bay
            REAL32 t :
            SEQ
              at := at + 1
              IF
                (at /\ 3) = 0
                  SEQ
                    IF
                      first.time
                        SEQ
                          t := (REAL32 ROUND at) / (REAL32 ROUND all)
                          t := (t * t) * (3.0(REAL32) - (2.0(REAL32) * t))
                          view.left := INT ROUND (900.0(REAL32) + (t * ((px - 142.0(REAL32)) - 900.0(REAL32))))
                          view.top := INT ROUND (120.0(REAL32) + (t * ((py - 100.0(REAL32)) - 120.0(REAL32))))
                          job (j.start, view.left, view.top, 0, 0)
                      at = turn
                        SEQ
                          clock ? since
                          job (j.start, view.x, card.y, 0, 0)
                      TRUE
                        SKIP
                    job (j.key, 0, 0, 0, 0)
                    job (j.flush, 0, 0, 0, 0)
                    job (j.sound, 0, 0, 0, 0)
                    IF
                      mouse
                        job (j.mouse, #03, 0, 0, 0)
                      TRUE
                        SKIP
                    all.light ()
                    sound.tick ()
                    show (world)
                TRUE
                  SKIP
          :
          --}}}
          SEQ
            all := screens * world.y
            IF
              first.time
                SEQ
                  all := all + poses
                  start.colours ()
                  send.colours (0, 128)
                  send.colours (128, 128)
                  show (world)
              TRUE
                SEQ
                  show.card (0)
                  job (j.start, 0, card.y, 0, 0)
                  show (world)
                  show.card (1)
                  start.colours ()
                  daylight := 0
                  shown.daylight := [-1, -1, -1]
            SEQ k = 0 FOR 4
              IF
                child[k]
                  to.child[k] ! lev
                TRUE
                  SKIP
            be.silent (FALSE)
            at := 0
            arrived := 0
            sent := 0
            WHILE (at < all) AND running
              SEQ
                clock ? now
                PRI ALT
                  ALT k = 0 FOR 4
                    child[k] & from.child[k] ? CASE
                      r.line; y; line
                        SEQ
                          world[y] := line
                          order[arrived] := y
                          arrived := arrived + 1
                          send.line (0, y)
                      r.pose; number; pose
                        store[number] := pose
                  -- while nothing arrives: the same lines for the other screens
                  (sent < ((screens - 1) * world.y)) AND ((sent / (screens - 1)) < arrived) & SKIP
                    SEQ
                      send.line (1 + (sent \ (screens - 1)), order[sent / (screens - 1)])
                      sent := sent + 1
                  clock ? AFTER now PLUS (ticks.per.second / 20)
                    SEQ                      -- nothing to do: only the keyboard
                      at := at - 1
                      job (j.key, 0, 0, 0, 0)
                      show (world)
                meanwhile ()
            IF
              first.time
                fade := 1.0(REAL32)
              TRUE
                SEQ
                  --{{{  some seconds to read the second text
                  clock ? now
                  WHILE running AND ((now MINUS since) < (4 * ticks.per.second))
                    SEQ
                      clock ? AFTER now PLUS (ticks.per.second / 200)
                      meanwhile ()
                      clock ? now
                  --}}}
                  fade := 0.0(REAL32)
          --}}}
          first.time := FALSE
          loading := FALSE
          wish := -1
          view.left := INT ROUND (px - 142.0(REAL32))
          view.top := INT ROUND (py - 100.0(REAL32))
          IF
            view.left < 0
              view.left := 0
            TRUE
              SKIP
          IF
            view.top > (world.y - view.y)
              view.top := world.y - view.y
            view.top < 0
              view.top := 0
            TRUE
              SKIP
          cx := REAL32 ROUND view.left
          cy := REAL32 ROUND view.top
          screen := 1
          frames := 0
          speed := 0
          begin (TRUE)
          --{{{  play
          clock ? last
          next.frame := last
          second := last
          CHAN OF BYTES pictures, answers :
          PRI PAR
            sender (fs, ts, pictures, answers)       -- hardly needs any time itself, but at once
            [max.answers]BYTE answer :
            [16]INT last.at :
            [2]INT last.mouse.at :
            INT last.keys, any, n :
            BOOL first :
            SEQ
              first := TRUE
              packing := TRUE
              WHILE running AND (NOT over)
                REAL32 dt :
                SEQ
                  clock ? now
                  dt := limit ((REAL32 ROUND (now MINUS last)) / (REAL32 ROUND ticks.per.second), 0.005(REAL32), 0.066(REAL32))
                  last := now
                  IF
                    menu
                      IF
                        menu.key >= 0
                          SEQ
                            use.menu ()
                            menu.key := -1
                            over := wish >= 0
                            IF
                              over
                                next.level := wish
                              TRUE
                                SKIP
                        TRUE
                          SKIP
                    TRUE
                      SEQ
                        swim (dt)
                        IF
                          lev = time
                            travel ()
                          TRUE
                            SKIP
                        CASE lev
                          machine
                            tend.cores (dt)
                          home
                            roll.credits (dt)
                          ELSE
                            SKIP
                        move.others (dt)
                        sonar (dt)
                        sting (dt)
                        hunt (dt)
                        IF
                          falls >= 0
                            SEQ
                              move.ice (dt)
                              IF
                                lev = city
                                  move.ball (dt)
                                TRUE
                                  SKIP
                          TRUE
                            SKIP
                        play.calves (dt)
                        blow (dt)
                        stream (dt)
                        move.gate (dt)
                        story (dt)
                        move.view (limit (dt * 4.5(REAL32), 0.0(REAL32), 1.0(REAL32)))
                  --{{{  paint
                  IF
                    NOT frozen
                      SKIP
                    menu AND (same.state (1) AND same.state (2))
                      SKIP
                    TRUE
                      SEQ                    -- the menu closes, or something else changes
                        area[s.point][2] := 0
                        unpaint ()
                        frozen := FALSE
                  IF
                    frozen
                      SEQ
                        under.used := under.frozen
                        SEQ n = 0 FOR menu.lines
                          IF
                            line.look[n] = look.of (n)
                              SKIP
                            TRUE
                              paint.line (n)
                    TRUE
                      SEQ
                        paint (speed)
                        under.frozen := under.used
                        frozen := menu
                  paint.pointer ()
                  --}}}
                  job (j.key, 0, 0, 0, 0)
                  send.areas ()
                  job (j.key, 0, 0, 0, 0)
                  all.light ()
                  IF
                    complete
                      job (j.start, view.left, (screen * world.y) + view.top, 0, 0)
                    TRUE
                      SKIP
                  job (j.key, 0, 0, 0, 0)
                  job (j.flush, 0, 0, 0, 0)
                  IF
                    mouse
                      job (j.mouse, #03, 0, 0, 0)
                    TRUE
                      SKIP
                  sound.tick ()
                  pack (world)
                  IF
                    frozen
                      unpaint.pointer ()
                    TRUE
                      unpaint ()
                  --{{{  wait until the last picture is there, then send this one
                  IF
                    first
                      first := FALSE
                    TRUE
                      SEQ
                        answers ? any; n::answer
                        SEQ k = 0 FOR last.keys
                          key.event (INT answer[last.at[k]])
                        IF
                          mouse
                            move.mouse (answer, last.mouse.at)
                          TRUE
                            SKIP
                  last.at := key.at
                  last.mouse.at := mouse.at
                  last.keys := n.keys
                  pictures ! answer.size; frame.size::frame.bytes
                  --}}}
                  IF
                    complete
                      screen := (screen + 1) \ screens
                    TRUE
                      SKIP
                  --{{{  pictures per second
                  frames := frames + 1
                  IF
                    (now MINUS second) >= ticks.per.second
                      SEQ
                        speed := frames
                        frames := 0
                        second := now
                    TRUE
                      SKIP
                  --}}}
                  next.frame := next.frame PLUS frame.time
                  clock ? now
                  IF
                    now AFTER next.frame
                      next.frame := now
                    TRUE
                      clock ? AFTER next.frame
              IF
                first
                  SKIP
                TRUE
                  answers ? any; n::answer
              pictures ! 0; 0::frame.bytes
          --}}}
:
--}}}
