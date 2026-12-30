-- GAME.INC - what is seen, and the main loop
--
--   base   the room as the workers have painted it
--   back   with gates, plates, spikes and loose floors as they are now
--   world  with the novice and everything that flies. This goes to the screen

--{{{  PROC game
PROC game ([4]CHAN OF REPORTS from.child, [4]CHAN OF ORDERS to.child, VAL [4]BOOL child)
  VAL ticks.per.second IS 15625 :
  VAL frame.time IS ticks.per.second / 30 :
  [world.y][world.x]BYTE base, back, world :
  INT current, wish :                -- level
  INT heart.glow :

  --{{{  pictures of the novice
  VAL poses IS SIZE neck.at :
  VAL store.size IS 236 * 1024 :
  [store.size]BYTE store :
  [poses][5]INT pose :               -- left, top, wide, high, place in store
  INT store.used :
  [2][256]INT16 pair, pair.mirrored :        -- two pixels of a byte: novice, guard
  --}}}
  --{{{  what has changed: parts of lines
  -- One list for each of the last four pictures. The screen that is sent now was painted three
  -- pictures ago, so it needs all four. The list before is also what has to be cleaned away
  VAL lists IS 4 :
  VAL most IS 4 :                    -- parts of each line
  [lists][world.y]INT parts.of :
  [lists][world.y][most][2]INT part :        -- begin, end
  INT list :                         -- the one for this picture
  [screens]BOOL whole :              -- this screen shows something else, send everything
  INT screen :
  --{{{  PROC add
  PROC add ([]INT count, [][most][2]INT to, VAL INT y, x0, x1)
    -- joins it with a part that is near: a packet costs as much as some pixels
    INT k :
    BOOL done :
    SEQ
      done := FALSE
      k := 0
      WHILE (k < count[y]) AND (NOT done)
        IF
          (x0 <= (to[y][k][1] + 14)) AND ((x1 + 14) >= to[y][k][0])
            SEQ
              done := TRUE
              IF
                x0 < to[y][k][0]
                  to[y][k][0] := x0
                TRUE
                  SKIP
              IF
                x1 > to[y][k][1]
                  to[y][k][1] := x1
                TRUE
                  SKIP
          TRUE
            k := k + 1
      IF
        done
          SKIP
        count[y] < most
          SEQ
            to[y][count[y]][0] := x0
            to[y][count[y]][1] := x1
            count[y] := count[y] + 1
        TRUE
          SEQ                                -- no room: the last one gets longer
            IF
              x0 < to[y][most - 1][0]
                to[y][most - 1][0] := x0
              TRUE
                SKIP
            IF
              x1 > to[y][most - 1][1]
                to[y][most - 1][1] := x1
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC touch
  PROC touch (VAL INT x, y, wide, high)
    -- this part of world is new
    INT x0, x1 :
    SEQ
      x0 := x
      x1 := x + wide
      IF
        x0 < 0
          x0 := 0
        TRUE
          SKIP
      IF
        x1 > world.x
          x1 := world.x
        TRUE
          SKIP
      IF
        x1 > x0
          SEQ j = y FOR high
            IF
              (j >= 0) AND (j < world.y)
                add (parts.of[list], part[list], j, x0, x1)
              TRUE
                SKIP
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC clean
  PROC clean ()
    -- takes everything away that was painted for the last picture
    INT last :
    SEQ
      last := list
      list := (list + 1) \ lists
      SEQ y = 0 FOR world.y
        SEQ
          parts.of[list][y] := 0
          SEQ k = 0 FOR parts.of[last][y]
            VAL x IS part[last][y][k][0] :
            VAL n IS part[last][y][k][1] - x :
            [world[y] FROM x FOR n] := [back[y] FROM x FOR n]
  :
  --}}}
  --{{{  PROC renew
  PROC renew (VAL INT x, y, wide, high)
    -- back is new here, so world is too
    SEQ
      SEQ j = y FOR high
        [world[j] FROM x FOR wide] := [back[j] FROM x FOR wide]
      touch (x, y, wide, high)
  :
  --}}}
  --}}}
  --{{{  things of the room
  [rows][cols]INT look :             -- how each tile looks now, -1: paint it again
  --{{{  PROC block
  PROC block (VAL INT x, y, wide, high, colour)
    SEQ j = y FOR high
      SEQ i = x FOR wide
        back[j][i] := BYTE colour
  :
  --}}}
  --{{{  PROC paint.things
  PROC paint.things ()
    SEQ r = 0 FOR rows
      SEQ c = 0 FOR cols
        VAL wc IS (room.x * cols) + c :
        VAL wr IS (room.y.now * rows) + r :
        VAL t IS tile (wc, wr) :
        VAL m IS INT mark[(wr * max.w) + wc] :
        VAL x IS c * tile.x :
        VAL y IS r * tile.y :
        VAL floor.y IS y + slab.top :
        VAL gate IS (t >= 'A') AND (t <= 'H') :
        INT now :
        SEQ
          --{{{  how should it look?
          now := m
          IF
            t = t.loose
              now := 1000 + m
            (t >= 'a') AND (t <= 'h')
              IF
                (gate.kept[(INT t) - (INT 'a')] OR (gate.wait[(INT t) - (INT 'a')] = (gate.time - 1)))
                  now := 2001 + (m * 2)
                TRUE
                  now := 2000 + (m * 2)
            (t >= 'A') AND (t <= 'H')
              now := (3000 + gate.open[(INT t) - (INT 'A')]) + (m * 100)
            t = t.spikes
              --{{{  they come out if somebody is near
              INT d :
              SEQ
                d := px - ((wc * tile.x) + 16)
                IF
                  d < 0
                    d := -d
                  TRUE
                    SKIP
                d := (86 - d) / 6
                IF
                  (wr <> (py / tile.y)) AND ((wr <> ((py / tile.y) + 1)) OR (an <> a.fall))
                    d := 0
                  d > 6
                    d := 6
                  d < 0
                    d := 0
                  TRUE
                    SKIP
                IF
                  look[r][c] < 4000
                    now := 4000 + d
                  d > (look[r][c] - 4000)
                    now := look[r][c] + 1
                  d < (look[r][c] - 4000)
                    now := look[r][c] - 1
                  TRUE
                    now := look[r][c]
              --}}}
            TRUE
              SKIP
          --}}}
          IF
            now = look[r][c]
              SKIP
            (now = 0) AND (look[r][c] < 0)
              look[r][c] := 0                -- nothing special, back is right already
            TRUE
              SEQ
                look[r][c] := now
                --{{{  floor
                SEQ j = y FOR tile.y
                  IF
                    gate OR (j > (floor.y - 13))
                      [back[j] FROM x FOR tile.x] := [base[j] FROM x FOR tile.x]
                    TRUE
                      SKIP
                IF
                  t = t.loose
                    --{{{  when it shakes it moves a bit
                    INT down.by :
                    SEQ
                      down.by := 0
                      IF
                        m >= m.shakes
                          down.by := (m >> 1) /\ 1
                        TRUE
                          SKIP
                      SEQ j = 0 FOR slab.high - down.by
                        [back[(floor.y + j) + down.by] FROM x FOR tile.x] := [alt[(r * slab.high) + j] FROM x FOR tile.x]
                    --}}}
                  (t >= 'a') AND (t <= 'h')
                    --{{{  plate
                    VAL high IS 3 - (2 * (now /\ 1)) :
                    SEQ
                      block (x + 5, (floor.y + 2) - high, 22, 1, c.stone + 15)
                      block (x + 5, (floor.y + 3) - high, 22, high, c.stone + 11)
                      block (x + 5, floor.y + 3, 22, 1, c.stone + 3)
                    --}}}
                  (t >= 'A') AND (t <= 'H')
                    --{{{  gate: four bars with points, two beams
                    VAL high IS gate.high - gate.open[(INT t) - (INT 'A')] :
                    IF
                      high > 0
                        SEQ
                          SEQ k = 0 FOR 4
                            SEQ
                              block ((x + 9) + (k * 4), y + 3, 1, high, c.metal + 4)
                              block ((x + 10) + (k * 4), y + 3, 1, high, c.metal + 2)
                              block ((x + 11) + (k * 4), y + 3, 1, high, c.black)
                              block ((x + 9) + (k * 4), (y + 3) + high, 1, 2, c.metal + 3)
                          SEQ k = 0 FOR 4
                            VAL at IS (high - 6) - (k * 12) :
                            IF
                              at > 0
                                SEQ
                                  block (x + 8, (y + 3) + at, 16, 1, c.metal + 4)
                                  block (x + 8, (y + 4) + at, 16, 1, c.metal + 1)
                              TRUE
                                SKIP
                      TRUE
                        SKIP
                    --}}}
                  t = t.spikes
                    --{{{  small holes, and spikes
                    VAL high IS (now - 4000) * 2 :
                    SEQ k = 0 FOR 5
                      VAL sx IS (x + 4) + (k * 6) :
                      VAL ground IS (floor.y + 2) + (k /\ 1) :
                      SEQ
                        block (sx - 1, ground, 3, 1, c.stone + 1)
                        SEQ j = 0 FOR high
                          SEQ
                            back[ground - j][sx] := BYTE (c.metal + 5)
                            IF
                              j < (high - 3)
                                back[ground - j][sx + 1] := BYTE (c.metal + 2)
                              TRUE
                                SKIP
                            IF
                              j < (high - 7)
                                back[ground - j][sx - 1] := BYTE (c.metal + 3)
                              TRUE
                                SKIP
                    --}}}
                  TRUE
                    SKIP
                IF
                  m = m.stones
                    --{{{  what is left of a loose floor
                    VAL stones IS [[3, 5], [9, 7], [15, 4], [19, 8], [26, 4], [12, 3]] :
                    SEQ k = 0 FOR SIZE stones
                      VAL w IS stones[k][1] :
                      VAL sx IS x + stones[k][0] :
                      VAL sy IS (floor.y + 4) - (k /\ 1) :
                      SEQ j = 0 FOR w / 2
                        SEQ
                          block (sx + (j / 2), sy - j, w - j, 1, (c.stone + 7) + j)
                          block (sx + (j / 2), sy - j, 1, 1, c.stone + 13)
                    --}}}
                  TRUE
                    SKIP
                IF
                  gate
                    renew (x, y, tile.x, tile.y)
                  TRUE
                    renew (x, floor.y - 12, tile.x, slab.high + 12)
                --}}}
  :
  --}}}
  --}}}
  --{{{  scarf: six points on a string
  VAL knots IS 7 :
  [knots][4]REAL32 scarf :           -- place, and where it was before
  --{{{  PROC neck.place
  PROC neck.place (REAL32 x, y)
    INT f, n :
    SEQ
      --{{{  which picture, which side
      f := face
      n := frame.table[first.frame[an] + ix][0]
      IF
        an = a.climb
          IF
            back.wards
              n := frame.table[(first.frame[an] + (frames.of[an] - 1)) - ix][0]
            TRUE
              SKIP
        ((an = a.turn) AND (ix > 3)) OR ((an = a.skid) AND (ix > 10))
          f := -f
        TRUE
          SKIP
      --}}}
      x := REAL32 ROUND (px + ((neck.at[n][0] - 1) * f))
      y := REAL32 ROUND (py - (neck.at[n][1] + 1))
  :
  --}}}
  --{{{  PROC start.scarf
  PROC start.scarf ()
    REAL32 x, y :
    SEQ
      neck.place (x, y)
      SEQ k = 0 FOR knots
        SEQ
          scarf[k][0] := x
          scarf[k][1] := y + (REAL32 ROUND k)
          scarf[k][2] := x
          scarf[k][3] := y
  :
  --}}}
  --{{{  PROC move.scarf
  PROC move.scarf ()
    VAL length IS 2.7(REAL32) :
    REAL32 x, y :
    INT gust :
    SEQ
      neck.place (x, y)
      random (100, gust)
      scarf[0][0] := x
      scarf[0][1] := y
      SEQ k = 1 FOR knots - 1
        REAL32 sx, sy :
        SEQ
          sx := scarf[k][0]
          sy := scarf[k][1]
          scarf[k][0] := (sx + ((sx - scarf[k][2]) * 0.80(REAL32))) + ((REAL32 ROUND ((gust - 50) - (face * 12))) * 0.006(REAL32))
          scarf[k][1] := (sy + ((sy - scarf[k][3]) * 0.80(REAL32))) + 0.42(REAL32)
          scarf[k][2] := sx
          scarf[k][3] := sy
          REAL32 dx, dy, d :
          SEQ
            dx := scarf[k][0] - scarf[k - 1][0]
            dy := scarf[k][1] - scarf[k - 1][1]
            d := (dx * dx) + (dy * dy)
            IF
              d > (length * length)
                SEQ
                  d := length / (SQRT (d))
                  scarf[k][0] := scarf[k - 1][0] + (dx * d)
                  scarf[k][1] := scarf[k - 1][1] + (dy * d)
              TRUE
                SKIP
  :
  --}}}
  --}}}
  --{{{  PROC paint.scarf
  PROC paint.scarf ()
    VAL left IS room.x * world.x :
    VAL top IS room.y.now * room.y :
    SEQ k = 1 FOR knots - 1
      SEQ q = 1 FOR 3
        VAL t IS (REAL32 ROUND q) / 3.0(REAL32) :
        VAL x IS (INT ROUND (scarf[k - 1][0] + ((scarf[k][0] - scarf[k - 1][0]) * t))) - left :
        VAL y IS (INT ROUND (scarf[k - 1][1] + ((scarf[k][1] - scarf[k - 1][1]) * t))) - top :
        IF
          ((x > 0) AND (x < (world.x - 2))) AND ((y > 0) AND (y < (room.y - 2)))
            SEQ
              world[y][x] := BYTE (c.scarf + (2 + (k /\ 1)))
              world[y][x + 1] := BYTE (c.scarf + 2)
              world[y + 1][x] := BYTE (c.scarf + 1)
              world[y + 1][x + 1] := BYTE (c.scarf + 1)
              IF
                k < 4
                  world[y - 1][x] := BYTE (c.scarf + 3)
                TRUE
                  SKIP
              touch (x, y - 1, 2, 3)
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC paint.figure
  PROC paint.figure (VAL INT n, f, x, y, who)
    -- who: 0 the novice, 1 a guard
    VAL p IS pose[n] :
    VAL y0 IS (y - (room.y.now * room.y)) + p[1] :
    INT x0, at, from, wide :
    SEQ
      x0 := (x - (room.x * world.x)) + p[0]
      IF
        f < 0
          x0 := ((x - (room.x * world.x)) - p[0]) - p[2]
        TRUE
          SKIP
      --{{{  cut off what is outside at the left or right
      from := 0
      wide := p[2]
      IF
        x0 < 0
          from := -x0
        TRUE
          SKIP
      IF
        (x0 + wide) > world.x
          wide := world.x - x0
        TRUE
          SKIP
      wide := wide - from
      --}}}
      at := p[4]
      SEQ j = y0 FOR p[3]
        SEQ
          IF
            ((j < 0) OR (j >= room.y)) OR (wide <= 0)
              SKIP
            TRUE
              --{{{  one line
              VAL half IS p[2] / 2 :
              VAL []BYTE two IS [store FROM at + 2 FOR half] :
              [pose.x / 2]INT16 line :
              INT x, e :
              SEQ
                IF
                  f > 0
                    SEQ
                      SEQ i = 0 FOR half
                        line[i] := pair[who][INT two[i]]
                      x := x0 + (INT store[at])
                      e := x0 + (INT store[at + 1])
                  TRUE
                    SEQ
                      SEQ i = 0 FOR half
                        line[(half - 1) - i] := pair.mirrored[who][INT two[i]]
                      x := x0 + (p[2] - (INT store[at + 1]))
                      e := x0 + (p[2] - (INT store[at]))
                VAL [1][pose.x]BYTE picture RETYPES line :
                DRAW2D (picture, from, 0, world, x0 + from, j, wide, 1)
                IF
                  x < 0
                    x := 0
                  TRUE
                    SKIP
                IF
                  e > world.x
                    e := world.x
                  TRUE
                    SKIP
                IF
                  x < e
                    add (parts.of[list], part[list], j, x, e)
                  TRUE
                    SKIP
              --}}}
          at := at + (2 + (p[2] / 2))
  :
  --}}}
  --{{{  PROC paint.blade
  PROC paint.blade (VAL INT frame, f, x, y)
    -- the sword from the hand to its point, frame counts from a.draw on
    VAL b IS blade[frame] :
    VAL x0 IS (x - (room.x * world.x)) + (b[0] * f) :
    VAL y0 IS (y - (room.y.now * room.y)) - b[1] :
    VAL dx IS (b[2] - b[0]) * f :
    VAL dy IS b[1] - b[3] :
    SEQ q = 0 FOR 21
      INT i, j :
      SEQ
        i := x0 + ((((dx * q) + 410) / 20) - 20)
        j := y0 + ((((dy * q) + 410) / 20) - 20)
        IF
          ((i > 0) AND (i < (world.x - 2))) AND ((j > 0) AND (j < (room.y - 1)))
            SEQ
              IF
                q = 3                              -- the hilt
                  SEQ
                    world[j - 1][i] := BYTE (c.scarf + 3)
                    world[j + 1][i] := BYTE (c.scarf + 2)
                    world[j][i] := BYTE (c.scarf + 3)
                q > 16
                  world[j][i] := BYTE c.moon
                TRUE
                  world[j][i] := BYTE (c.metal + 5)
              add (parts.of[list], part[list], j, i, i + 1)
              IF
                q = 3
                  touch (i, j - 1, 1, 3)
                TRUE
                  SKIP
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC paint.guards
  PROC paint.guards ()
    SEQ i = 0 FOR guards
      IF
        ((g.row[i] / rows) = room.y.now) AND ((g.x[i] > ((room.x * world.x) - 30)) AND (g.x[i] < (((room.x + 1) * world.x) + 30)))
          VAL y IS (g.row[i] * tile.y) + feet :
          VAL at IS first.frame[g.an[i]] + g.ix[i] :
          INT f :
          SEQ
            f := g.face[i]
            IF
              (g.an[i] = a.turn) AND (g.ix[i] > 3)
                f := -f
              TRUE
                SKIP
            paint.figure (frame.table[at][0], f, g.x[i], y, 1)
            IF
              g.an[i] >= a.draw
                paint.blade (at - first.frame[a.draw], f, g.x[i], y)
              TRUE
                SKIP
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC paint.novice
  PROC paint.novice ()
    INT n, f :
    SEQ
      f := face
      n := frame.table[first.frame[an] + ix][0]
      IF
        an = a.climb
          IF
            back.wards
              n := frame.table[(first.frame[an] + (frames.of[an] - 1)) - ix][0]
            TRUE
              SKIP
        ((an = a.turn) AND (ix > 3)) OR ((an = a.skid) AND (ix > 10))
          f := -f
        TRUE
          SKIP
      paint.figure (n, f, px, py, 0)
      IF
        an >= a.draw
          paint.blade ((first.frame[an] + ix) - first.frame[a.draw], f, px, py)
        TRUE
          SKIP
      --{{{  the knot of the scarf
      VAL x IS (INT ROUND scarf[0][0]) - (room.x * world.x) :
      VAL y IS (INT ROUND scarf[0][1]) - (room.y.now * room.y) :
      IF
        ((x > 2) AND (x < (world.x - 4))) AND ((y > 1) AND (y < (room.y - 3)))
          SEQ
            SEQ i = 0 FOR 5
              SEQ
                world[y][(x - 1) + i] := BYTE (c.scarf + (1 + (i / 2)))
                world[y + 1][(x - 1) + i] := BYTE (c.scarf + (i / 2))
            touch (x - 1, y, 5, 2)
        TRUE
          SKIP
      --}}}
  :
  --}}}
  --{{{  PROC paint.falls
  PROC paint.falls ()
    SEQ i = 0 FOR max.falls
      VAL c IS fall.c[i] - (room.x * cols) :
      VAL y IS fall.y[i] - (room.y.now * room.y) :
      IF
        (fall.c[i] < 0) OR ((c < 0) OR (c >= cols))
          SKIP
        TRUE
          SEQ j = 0 FOR slab.high
            IF
              ((y + j) < 0) OR ((y + j) >= room.y)
                SKIP
              TRUE
                SEQ
                  [world[y + j] FROM c * tile.x FOR tile.x] := fall.picture[i][j]
                  add (parts.of[list], part[list], y + j, c * tile.x, (c + 1) * tile.x)
  :
  --}}}
  --{{{  line of text at the bottom
  INT shown.lives, shown.text :
  INT no.demo :                      -- ticks: there is none for this level
  INT speed :                        -- pictures per second
  INT shown.foe :                    -- his hearts at the right side
  --{{{  PROC number.text
  PROC number.text (VAL INT n, []BYTE string)
    -- right end of the string
    INT rest :
    SEQ
      rest := n
      SEQ i = 1 FOR SIZE string
        SEQ
          string[(SIZE string) - i] := BYTE ((INT '0') + (rest \ 10))
          rest := rest / 10
  :
  --}}}
  --{{{  PROC paint.text
  PROC paint.text ()
    -- which text: 0 name of the level, 1 try again, 2 the end, 1000 ..: with pictures per second
    INT which, life :
    SEQ
      life := 0
      IF
        foe >= 0
          IF
            (g.life[foe] > 0) AND (g.an[foe] <> a.stand)
              life := g.life[foe]
            TRUE
              SKIP
        TRUE
          SKIP
      which := 0
      IF
        (lives = 0) AND (dead.for > 25)
          which := 1
        demo
          which := 2
        no.demo > 0
          which := 3
        TRUE
          SKIP
      IF
        show.speed
          which := (which + 1000) + (speed * 4)
        TRUE
          SKIP
      IF
        ((which = shown.text) AND (lives = shown.lives)) AND (life = shown.foe)
          SKIP
        TRUE
          SEQ
            shown.text := which
            shown.lives := lives
            shown.foe := life
            block (0, room.y, world.x, world.y - room.y, c.black)
            SEQ h = 0 FOR hearts
              SEQ j = 0 FOR SIZE heart
                SEQ i = 0 FOR SIZE heart[0]
                  VAL q IS heart[j][i] :
                  VAL x IS (10 + (h * 11)) + i :
                  IF
                    q = '.'
                      SKIP
                    h >= lives
                      back[(room.y + 8) + j][x] := BYTE (c.stone + 4)
                    TRUE
                      back[(room.y + 8) + j][x] := BYTE (c.scarf + ((INT q) - (INT '0'))) 
            SEQ h = 0 FOR life
              SEQ j = 0 FOR SIZE heart
                SEQ i = 0 FOR SIZE heart[0]
                  VAL q IS heart[j][i] :
                  IF
                    q = '.'
                      SKIP
                    TRUE
                      back[(room.y + 8) + j][(302 - (h * 11)) + i] := BYTE (c.metal + (2 + ((INT q) - (INT '0'))))
            IF
              (which \ 1000) = 1
                write (back, "ENTER  TRY AGAIN", 112, room.y + 7, c.bright)
              (which \ 1000) = 2
                write (back, "DEMO   PRESS A KEY TO PLAY", 82, room.y + 7, c.bright)
              (which \ 1000) = 3
                write (back, "NO DEMO FOR THIS LEVEL", 94, room.y + 7, c.bright)
              TRUE
                INT n :
                SEQ
                  n := SIZE level.name
                  WHILE (n > 1) AND (level.name[n - 1] = ' ')
                    n := n - 1
                  IF
                    (lives = 0) AND (dead.for > 25)
                      write (back, "ENTER  TRY AGAIN", 112, room.y + 7, c.bright)
                    TRUE
                      write (back, [level.name FROM 0 FOR n], (world.x - (n * 6)) / 2, room.y + 7, c.dim)
            IF
              show.speed
                [3]BYTE digits :
                SEQ
                  number.text (speed, digits)
                  write (back, digits, 248, room.y + 7, c.text)
              TRUE
                SKIP
            renew (0, room.y, world.x, world.y - room.y)
  :
  --}}}
  --}}}
  --{{{  menu
  VAL menu.text IS ["Continue            ESC", "Back to the last room R", "Level from the start  L",
                    "Show how it goes      D",
                    "Next level            N", "Level before          B", "Sound                 M",
                    "Pictures per second   T", "End                   Q"] :
  VAL menu.keys IS [#01, #13, #26, #20, #31, #30, #32, #14, #10] :
  VAL menu.lines IS SIZE menu.text :
  VAL menu.sound IS 6 :              -- these two lines have a box, TBMENU.INC paints it
  VAL menu.speed IS 7 :
  VAL box.wide  IS 16 :
  VAL menu.wide IS box.wide + ((SIZE menu.text[0]) * 6) :
  INT menu.line, menu.still :        -- how many pictures without a change
  INT mouse.x, mouse.y, buttons :    -- in the menu
  INT armed :                        -- of the demo: so many ticks without a key
  INT played, accidents :            -- ticks in all levels, for the end
  BOOL ending :                      -- the last level is done
  --{{{  PROC paint.menu
  PROC paint.menu ()
    VAL x IS (world.x - (menu.wide + 16)) / 2 :
    VAL y IS 28 :
    VAL high IS (menu.lines * 13) + 11 :
    SEQ
      SEQ j = y FOR high
        SEQ
          SEQ i = x FOR menu.wide + 16
            world[j][i] := BYTE c.box
          world[j][x] := BYTE c.dim
          world[j][x + (menu.wide + 15)] := BYTE c.dim
      SEQ i = x FOR menu.wide + 16
        SEQ
          world[y][i] := BYTE c.dim
          world[(y + high) - 1][i] := BYTE c.dim
      SEQ n = 0 FOR menu.lines
        VAL top IS (y + 8) + (n * 13) :
        INT ink :
        SEQ
          ink := c.text
          IF
            n = menu.line
              ink := c.bright
            TRUE
              SKIP
          write (world, menu.text[n], (x + 8) + box.wide, top, ink)
          IF
            (n = menu.sound) OR (n = menu.speed)
              BOOL on :
              SEQ
                on := show.speed
                IF
                  n = menu.sound
                    on := sound
                  TRUE
                    SKIP
                SEQ j = top - 1 FOR 9
                  tb.menu.box (world[j], 0, j, x + 8, top - 1, 9, on, ink, -1)
            TRUE
              SKIP
      touch (x, y, menu.wide + 16, high)
  :
  --}}}
  --{{{  PROC paint.pointer
  VAL arrow IS ["2.......", "22......", "212.....", "2112....", "21112...", "211112..", "2111112.", "21112222",
                "212112..", "22.2112.", "2...212.", "....22.."] :
  PROC paint.pointer ()
    SEQ
      SEQ j = 0 FOR SIZE arrow
        SEQ i = 0 FOR SIZE arrow[0]
          VAL x IS mouse.x + i :
          VAL y IS mouse.y + j :
          IF
            (arrow[j][i] = '.') OR ((x >= world.x) OR (y >= world.y))
              SKIP
            arrow[j][i] = '1'
              world[y][x] := BYTE c.text
            TRUE
              world[y][x] := BYTE c.box
      touch (mouse.x, mouse.y, SIZE arrow[0], SIZE arrow)
  :
  --}}}
  --{{{  PROC use.mouse
  PROC use.mouse (VAL INT x, y, pressed)
    -- the line below the pointer is chosen, a click uses it
    INT line :
    SEQ
      line := -1
      IF
        ((x > ((world.x - (menu.wide + 16)) / 2)) AND (x < ((world.x + (menu.wide + 16)) / 2))) AND ((y >= 34) AND (y < (34 + (menu.lines * 13))))
          line := (y - 34) / 13
        TRUE
          SKIP
      IF
        (x = mouse.x) AND (y = mouse.y)
          SKIP
        TRUE
          SEQ
            menu.still := 0
            IF
              (line >= 0) AND (mouse.x >= 0)
                menu.line := line
              TRUE
                SKIP
      mouse.x := x
      mouse.y := y
      IF
        (((pressed /\ (~ buttons)) /\ 1) <> 0) AND (line >= 0)
          SEQ
            menu.line := line
            menu.key := #1C
        TRUE
          SKIP
      buttons := pressed
  :
  --}}}
  --{{{  PROC paint.end
  PROC paint.end ()
    -- after the last level
    VAL wide IS 220 :
    VAL high IS 88 :
    VAL x IS (world.x - wide) / 2 :
    VAL y IS 44 :
    VAL first IS "THE BELL RINGS" :
    VAL second IS "You have climbed the whole abbey." :
    VAL last IS "ENTER  ONCE MORE" :
    [32]BYTE line :
    [2]BYTE digits :
    INT n :
    SEQ
      SEQ j = y FOR high
        SEQ
          SEQ i = x FOR wide
            world[j][i] := BYTE c.box
          world[j][x] := BYTE c.dim
          world[j][x + (wide - 1)] := BYTE c.dim
      SEQ i = x FOR wide
        SEQ
          world[y][i] := BYTE c.dim
          world[(y + high) - 1][i] := BYTE c.dim
      write (world, first, (world.x - ((SIZE first) * 6)) / 2, y + 12, c.bright)
      write (world, second, (world.x - ((SIZE second) * 6)) / 2, y + 28, c.text)
      line := "Time 000 min 00 s   Accidents 00"
      n := played / 30
      [3]BYTE minutes :
      SEQ
        number.text (n / 60, minutes)
        [line FROM 5 FOR 3] := minutes
      number.text (n \ 60, digits)
      [line FROM 13 FOR 2] := digits
      number.text (accidents, digits)
      [line FROM 30 FOR 2] := digits
      SEQ i = 5 FOR 2                    -- no zeros in front
        IF
          (line[i] = '0') AND (line[i - 1] = ' ')
            line[i] := ' '
          TRUE
            SKIP
      write (world, line, (world.x - ((SIZE line) * 6)) / 2, y + 46, c.text)
      write (world, last, (world.x - ((SIZE last) * 6)) / 2, y + 68, c.bright)
      touch (x, y, wide, high)
  :
  --}}}
  --{{{  PROC use.menu
  PROC use.menu (BOOL again)
    -- one key
    INT chosen :
    SEQ
      chosen := -1
      CASE menu.key
        #48, #11
          menu.line := (menu.line + (menu.lines - 1)) \ menu.lines
        #50, #1F
          menu.line := (menu.line + 1) \ menu.lines
        #1C, #39
          chosen := menu.line
        ELSE
          SEQ n = 0 FOR menu.lines
            IF
              menu.key = menu.keys[n]
                chosen := n
              TRUE
                SKIP
      menu.key := -1
      menu.still := 0
      CASE chosen
        0
          menu := FALSE
        1
          SEQ
            menu := FALSE
            again := TRUE
        2
          SEQ
            menu := FALSE
            wish := current
        3
          SEQ
            menu := FALSE
            wish := current
            ask.demo := TRUE
        4
          SEQ
            menu := FALSE
            wish := (current + 1) \ levels
        5
          SEQ
            menu := FALSE
            wish := (current + (levels - 1)) \ levels
        6
          switch.sound := TRUE
        7
          show.speed := NOT show.speed
        8
          SEQ
            menu := FALSE
            running := FALSE
        ELSE
          SKIP
      IF
        menu
          SKIP
        TRUE
          SEQ
            menu.line := 0
            SEQ i = 0 FOR 128
              SEQ
                down[i] := FALSE
                hit[i] := FALSE
  :
  --}}}
  --}}}
  --{{{  PROC controls
  PROC controls ()
    --{{{  BOOL FUNCTION key
    BOOL FUNCTION key (VAL INT code)
      BOOL result :
      VALOF
        result := down[code] OR hit[code]
        RESULT result
    :
    --}}}
    SEQ
      left := key (#4B)
      right := key (#4D)
      up := key (#48)
      low := key (#50)
      careful := shifted
      act := key (#1C) OR key (#39)
      IF
        left AND right
          SEQ
            left := FALSE
            right := FALSE
        TRUE
          SKIP
      SEQ i = 0 FOR 128
        hit[i] := FALSE
      --{{{  the program plays, any key takes over
      IF
        NOT demo
          SKIP
        (left OR right) OR ((up OR low) OR (careful OR act))
          IF
            armed > 12
              demo := FALSE
            TRUE                                 -- still that of the menu
              armed := 0
        TRUE
          armed := armed + 1
      IF
        demo
          SEQ
            next.keys ()
            left := (way.keys /\ 1) <> 0
            right := (way.keys /\ 2) <> 0
            up := (way.keys /\ 4) <> 0
            low := (way.keys /\ 8) <> 0
            careful := (way.keys /\ 16) <> 0
            act := (way.keys /\ 32) <> 0
        TRUE
          SKIP
      --}}}
      -- SCRIPT
  :
  --}}}

  SEQ
    --{{{  start
    tb.escape.start ()
    running := TRUE
    menu := FALSE
    menu.key := -1
    menu.line := 0
    menu.still := 0
    show.speed := FALSE
    speed := 0
    last.code := 0
    shifted := FALSE
    SEQ i = 0 FOR 128
      SEQ
        down[i] := FALSE
        hit[i] := FALSE
    SEQ y = 0 FOR world.y
      SEQ x = 0 FOR world.x
        SEQ
          world[y][x] := 0(BYTE)
          back[y][x] := 0(BYTE)
          base[y][x] := 0(BYTE)
    SEQ l = 0 FOR lists
      SEQ y = 0 FOR world.y
        parts.of[l][y] := 0
    list := 0
    --{{{  two pixels at once
    SEQ who = 0 FOR 2
      VAL first IS c.novice + (who * (c.guard - c.novice)) :
      SEQ i = 0 FOR 256
        INT a, b :
        SEQ
          a := i /\ 15
          b := i >> 4
          IF
            a > 0
              a := a + first
            TRUE
              SKIP
          IF
            b > 0
              b := b + first
            TRUE
              SKIP
          VAL one IS a \/ (b << 8) :
          VAL other IS b \/ (a << 8) :
          SEQ                                  -- INT16 has a sign
            pair[who][i] := INT16 (((one + 32768) /\ #FFFF) - 32768)
            pair.mirrored[who][i] := INT16 (((other + 32768) /\ #FFFF) - 32768)
    --}}}
    start.colours ()
    packing := FALSE
    send.colours (0, 128)
    send.colours (128, 128)
    show (world)
    --}}}
    --{{{  the workers paint the novice, meanwhile a title
    SEQ k = 0 FOR 4
      IF
        child[k]
          to.child[k] ! o.poses
        TRUE
          SKIP
    write (world, "T H E   A B B E Y", 109, 70, c.bright)
    write (world, "THE NOVICE LEARNS TO WALK", 85, 112, c.dim)
    SEQ i = 80 FOR 160
      world[104][i] := BYTE (c.stone + 3)
    SEQ y = 60 FOR 70
      send.pixels (0, 60, y, 200)
    flush.pixels ()
    job (j.start, 0, 0, 0, 0)
    show (world)
    store.used := 0
    INT arrived, shown :
    SEQ
      arrived := 0
      shown := 0
      WHILE running AND (arrived < poses)
        INT number, n :
        [4]INT box :
        [world.x]BYTE line :
        SEQ
          ALT k = 0 FOR 4
            child[k] & from.child[k] ? CASE
              r.pose; number; box; n::[store FROM store.used FOR pose.bytes]
                SEQ
                  [pose[number] FROM 0 FOR 4] := box
                  pose[number][4] := store.used
                  store.used := store.used + n
              r.line; n; line
                SKIP
          arrived := arrived + 1
          IF
            ((arrived - shown) >= 12) OR (arrived = poses)
              SEQ
                SEQ i = 80 FOR (160 * arrived) / poses
                  world[104][i] := BYTE c.bright
                send.pixels (0, 80, 104, 160)
                flush.pixels ()
                job (j.key, 0, 0, 0, 0)
                job (j.shift, 0, 0, 0, 0)
                job (j.flush, 0, 0, 0, 0)
                job (j.sound, 0, 0, 0, 0)
                sound.tick ()
                show (world)
                shown := arrived
            TRUE
              SKIP
    --}}}
    --{{{  play
    CHAN OF BYTES pictures, answers :
    PRI PAR
      sender (fs, ts, pictures, answers)     -- hardly needs any time itself, but at once
      [max.answers]BYTE answer :
      [16]INT last.at :
      INT last.shift.at, last.mouse.at, last.keys, frames, open.number :
      INT now, last, next.frame, second, collected, slow :
      BOOL first, again, new.level :
      TIMER clock :
      --{{{  PROC exchange
      PROC exchange ()
        -- waits until the last packets are answered, then sends the jobs
        INT any, n :
        SEQ
          job (j.key, 0, 0, 0, 0)
          job (j.shift, 0, 0, 0, 0)
          IF
            mouse AND menu
              job (j.mouse, 0, 0, 0, 0)
            TRUE
              SKIP
          job (j.flush, 0, 0, 0, 0)
          sound.tick ()
          pack (world)
          IF
            first
              first := FALSE
            TRUE
              SEQ
                answers ? any; n::answer
                SEQ k = 0 FOR last.keys
                  key.event (INT answer[last.at[k]])
                shifted := ((INT answer[last.shift.at]) /\ 7) <> 0
                IF
                  menu AND (last.mouse.at >= 0)
                    VAL regs IS [answer FROM last.mouse.at FOR dos.interrupt.regs.size] :
                    INT x, y :
                    SEQ
                      x := tb.word (regs, dos.interrupt.regs.cx) / tb.mouse.fine
                      y := tb.word (regs, dos.interrupt.regs.dx) / tb.mouse.fine
                      tb.mouse.limit (x, world.x)
                      tb.mouse.limit (y, world.y)
                      use.mouse (x, y, (INT regs[dos.interrupt.regs.bx]) /\ 3)
                  menu
                    SKIP
                  TRUE
                    SEQ                          -- the next menu begins without a pointer
                      mouse.x := -1
                      buttons := 3
          last.at := key.at
          last.shift.at := shift.at
          last.mouse.at := mouse.at
          last.keys := n.keys
          pictures ! answer.size; frame.size::frame.bytes
      :
      --}}}
      --{{{  PROC send.parts
      PROC send.parts ()
        -- all that has changed since this screen was painted, three pictures ago
        INT size :
        SEQ
          size := 0
          SEQ y = 0 FOR world.y
            [1]INT n :
            [1][most][2]INT all :
            SEQ
              n[0] := 0
              SEQ l = 0 FOR lists
                SEQ k = 0 FOR parts.of[l][y]
                  add (n, all, 0, part[l][y][k][0], part[l][y][k][1])
              SEQ k = 0 FOR n[0]
                VAL wide IS all[0][k][1] - all[0][k][0] :
                SEQ
                  send.pixels (screen, all[0][k][0], y, wide)
                  size := size + (wide + 11)
              IF
                size > 12000
                  SEQ                              -- more than PROC pack can take
                    exchange ()
                    size := 0
                TRUE
                  SKIP
      :
      --}}}
      --{{{  PROC get.room
      PROC get.room ()
        -- the room where the novice is comes from the workers
        INT number :
        [world.x]BYTE line :
        SEQ
          SEQ k = 0 FOR 4
            IF
              child[k]
                to.child[k] ! o.room; room.x; room.y.now
              TRUE
                SKIP
          SEQ i = 0 FOR lines
            ALT k = 0 FOR 4
              child[k] & from.child[k] ? CASE
                r.line; number; line
                  IF
                    number < room.y
                      base[number] := line
                    TRUE
                      alt[number - room.y] := line
          SEQ y = 0 FOR room.y
            SEQ
              back[y] := base[y]
              world[y] := base[y]
          SEQ r = 0 FOR rows
            SEQ c = 0 FOR cols
              look[r][c] := -1
          SEQ s = 0 FOR screens
            whole[s] := TRUE
      :
      --}}}
      --{{{  PROC find.room
      PROC find.room (VAL BOOL now)
        -- has the novice left the room? Not at once, else a step at the border takes too long
        INT rx, ry :
        INT x :
        SEQ
          x := px - (room.x * world.x)
          rx := room.x
          ry := room.y.now
          IF
            now OR ((x < (-3)) OR (x > (world.x + 2)))
              rx := px / world.x
            TRUE
              SKIP
          IF
            py < 25
              ry := 0
            TRUE
              ry := (py - 25) / room.y       -- the middle of the body
          IF
            ry >= (map.h / rows)
              ry := (map.h / rows) - 1
            TRUE
              SKIP
          IF
            rx >= (map.w / cols)
              rx := (map.w / cols) - 1
            rx < 0
              rx := 0
            TRUE
              SKIP
          IF
            now OR ((rx <> room.x) OR (ry <> room.y.now))
              SEQ
                room.x := rx
                room.y.now := ry
                get.room ()
                clock ? last                 -- the game has waited
            TRUE
              SKIP
      :
      --}}}
      SEQ
        first := TRUE
        packing := TRUE
        last.keys := 0
        last.mouse.at := -1
        reply.size[j.mouse] := reply.size[j.shift]
        mouse.x := -1
        mouse.y := 0
        buttons := 3
        armed := 0
        no.demo := 0
        screen := 1
        frames := 0
        slow := 0
        current := 0
        wish := 0
        again := FALSE
        ending := FALSE
        played := 0
        accidents := 0
        clock ? now
        second := now
        next.frame := now
        last := now
        collected := 0
        shown.text := -1
        shown.lives := -1
        shown.foe := 0
        room.x := 0
        room.y.now := 0
        over := FALSE
        lives := hearts
        WHILE running
          SEQ
            --{{{  a key of the menu, but without the menu
            IF
              menu OR (menu.key < 0)
                SKIP
              menu.key = #10
                SEQ                              -- Q only asks, Q or Enter ends the game
                  menu := TRUE
                  menu.key := -1
                  menu.line := menu.lines - 1
              (ticks < 10) AND (NOT ending)
                menu.key := -1                   -- still that for the level before
              TRUE
                use.menu (again)
            --}}}
            --{{{  another level, or once more
            IF
              ask.demo AND (wish < 0)
                wish := current
              TRUE
                SKIP
            IF
              (wish >= 0) OR again
                SEQ
                  new.level := wish >= 0
                  IF
                    new.level
                      current := wish
                    TRUE
                      SKIP
                  wish := -1
                  again := FALSE
                  IF
                    ending
                      SEQ
                        ending := FALSE
                        played := 0
                        accidents := 0
                    TRUE
                      SKIP
                  no.demo := 0
                  IF
                    ask.demo AND (way.at < 0)
                      no.demo := 90
                    TRUE
                      SKIP
                  armed := 0
                  begin (current, new.level)
                  IF
                    new.level
                      SEQ
                        SEQ k = 0 FOR 4
                          IF
                            child[k]
                              to.child[k] ! o.map; map.w; map.h; map
                            TRUE
                              SKIP
                        play.tune (m.start)
                    TRUE
                      SKIP
                  shown.text := -1
                  find.room (TRUE)
                  start.scarf ()
                  fade := 0
              TRUE
                SKIP
            --}}}
            --{{{  the clock: how many ticks?
            clock ? now
            collected := collected + (now MINUS last)
            last := now
            IF
              collected > (4 * frame.time)
                collected := 4 * frame.time          -- too slow: the game gets slower too
              TRUE
                SKIP
            --}}}
            IF
              menu
                SEQ
                  collected := 0
                  IF
                    menu.key >= 0
                      use.menu (again)
                    TRUE
                      menu.still := menu.still + 1
              TRUE
                SEQ
                  menu.still := 0
                  WHILE collected >= frame.time
                    SEQ
                      collected := collected - frame.time
                      controls ()
                      IF
                        ending
                          IF
                            act
                              wish := 0
                            TRUE
                              SKIP
                        TRUE
                          SEQ
                            tick ()
                            IF
                              demo
                                SKIP
                              TRUE
                                played := played + 1
                            IF
                              no.demo > 0
                                no.demo := no.demo - 1
                              TRUE
                                SKIP
                      move.scarf ()
                      IF
                        over OR (fade < 64)
                          SEQ
                            IF
                              over
                                fade := fade - 4
                              TRUE
                                fade := fade + 4
                            IF
                              over AND (fade <= 0)
                                SEQ
                                  fade := 0
                                  over := FALSE
                                  IF
                                    demo
                                      wish := current          -- now it is your turn
                                    current = (levels - 1)
                                      SEQ
                                        ending := TRUE
                                        play.tune (m.end)
                                    TRUE
                                      wish := current + 1
                              TRUE
                                SKIP
                        TRUE
                          SKIP
                  IF
                    ((lives = 0) AND (dead.for > 25)) AND (act OR up)
                      SEQ
                        again := TRUE
                        accidents := accidents + 1
                    TRUE
                      SKIP
                  find.room (FALSE)
            --{{{  paint and send
            IF
              menu AND (menu.still > 5)
                SKIP
              TRUE
                SEQ
                  clean ()
                  paint.things ()
                  paint.text ()
                  paint.falls ()
                  paint.guards ()
                  paint.scarf ()
                  paint.novice ()
                  IF
                    menu
                      SEQ
                        paint.menu ()
                        IF
                          mouse.x >= 0
                            paint.pointer ()
                          TRUE
                            SKIP
                    ending
                      paint.end ()
                    TRUE
                      SKIP
                  IF
                    whole[screen]
                      --{{{  everything, in small portions
                      SEQ
                        whole[screen] := FALSE
                        SEQ k = 0 FOR 5
                          SEQ
                            SEQ y = k * 40 FOR 40
                              send.pixels (screen, 0, y, world.x)
                            IF
                              k < 4
                                exchange ()
                              TRUE
                                SKIP
                      --}}}
                    TRUE
                      send.parts ()
                  job (j.key, 0, 0, 0, 0)
                  job (j.start, 0, screen * world.y, 0, 0)
                  screen := (screen + 1) \ screens
            slow := slow + 1
            IF
              ((slow /\ 3) = 0) OR (fade <> shown.fade)
                flicker ()
              TRUE
                SKIP
            job (j.key, 0, 0, 0, 0)
            exchange ()
            --}}}
            --{{{  pictures per second
            frames := frames + 1
            clock ? now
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
            IF
              now AFTER next.frame
                next.frame := now
              TRUE
                clock ? AFTER next.frame
        --{{{  the last answer
        INT any, n :
        answers ? any; n::answer
        --}}}
        pictures ! 0; 0::frame.bytes
    --}}}
:
--}}}
