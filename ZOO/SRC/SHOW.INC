-- SHOW.INC - paints what is in the pen, and sends only what has changed. Needs LIFE.INC

VAL pen.words IS pen.x / 4 :
[pen.y][pen.words]INT ground :       -- the empty pen
[pen.y][pen.words]INT shown :        -- what the PC has

--{{{  PROC bubble
PROC bubble (VAL INT x, y, wish)
  -- wish: 0 food, 1 cold water, 2 ball
  INT cx, cy :
  SEQ
    cx := x
    cy := y
    clamp (cx, 11, pen.x - 12)
    clamp (cy, 9, pen.y - 20)
    ball.at (c.grey, 5, TRUE, cx - 5, cy + 12, 3)
    stick (c.grey, 5, TRUE, cx - 3, cy, 17, cx + 3, cy, 17)
    stick (c.grey, 6, FALSE, cx - 3, cy, 15, cx + 3, cy, 15)
    CASE wish
      0
        biscuit (cx, cy)
      1
        SEQ
          stick (c.water, 1, TRUE, cx, cy + 1, 7, cx, cy - 5, 1)
          stick (c.water, 1, FALSE, cx, cy + 1, 6, cx, cy - 5, 1)
      ELSE
        SEQ
          ball.at (c.red, 0, TRUE, cx, cy, 10)
          stick (c.sun, 3, FALSE, cx - 3, cy + 3, 3, cx + 3, cy - 3, 3)
:
--}}}
--{{{  PROC letter.z
PROC letter.z (VAL INT x, y, size)
  IF
    (((x > 1) AND (y > 1)) AND ((x + size) < (pen.x - 1)))
      SEQ
        stick (c.grey, 6, FALSE, x, y, 1, x + size, y, 1)
        stick (c.grey, 6, FALSE, x + size, y, 1, x, y + size, 1)
        stick (c.grey, 6, FALSE, x, y + size, 1, x + size, y + size, 1)
    TRUE
      SKIP
:
--}}}
--{{{  PROC paint.one
PROC paint.one (VAL [a.size]INT a)
  VAL x IS a[a.x] / 256 :
  VAL y IS a[a.y] / 256 :
  VAL head IS y - tall[a[a.kind]] :
  VAL front IS x + (a[a.dir] * 14) :
  INT led, wish, most :
  SEQ
    --{{{  shadow
    SEQ j = 0 FOR 5
      VAL half IS [13, 18, 20, 18, 13][j] :
      VAL line IS (y + j) - 3 :
      IF
        (line < 0) OR (line >= pen.y)
          SKIP
        TRUE
          SEQ i = x - half FOR 2 * half
            IF
              (i < 0) OR (i >= pen.x)
                SKIP
              TRUE
                INT p :
                SEQ
                  p := INT work[line][i]
                  IF
                    (p /\ 15) > 4
                      work[line][i] := BYTE (p - 2)
                    TRUE
                      SKIP
    --}}}
    IF
      a[a.error] <> 0
        IF
          (a[a.phase] /\ 512) = 0
            led := c.red
          TRUE
            led := c.wood
      a[a.mood] > 60
        led := c.leaf
      a[a.mood] > 30
        led := c.sun
      TRUE
        led := c.red
    paint.animal (a[a.kind], a[a.x], a[a.y], a[a.dir], a[a.mode], a[a.phase], led, a[a.error] <> 0)
    IF
      a[a.error] <> 0
        --{{{  smoke
        SEQ i = 0 FOR 3
          VAL up IS ((a[a.phase] / 60) + (i * 11)) \ 33 :
          VAL sy IS (y - 24) - up :
          IF
            sy > 4
              ball.at (c.grey, (up / 8) - 4, FALSE, (x + ((i * 5) - 5)) + (up / 6), sy, 4 + (up / 6))
            TRUE
              SKIP
        --}}}
      a[a.glad] > 0
        VAL hy IS (head - 4) - ((1500 - a[a.glad]) / 200) :
        IF
          hy > 6
            heart (front, hy)
          TRUE
            heart (front, 6)
      a[a.mode] = m.sleep
        VAL t IS (a[a.phase] / 300) \ 6 :
        SEQ i = 0 FOR 3
          IF
            t > i
              letter.z ((front + 6) + (i * 6), (head + 4) - (i * 8), 3 + i)
            TRUE
              SKIP
      TRUE
        --{{{  what does it want most?
        SEQ
          wish := 0
          most := a[a.hunger]
          IF
            a[a.heat] > most
              SEQ
                wish := 1
                most := a[a.heat]
            TRUE
              SKIP
          IF
            a[a.bored] > most
              SEQ
                wish := 2
                most := a[a.bored]
            TRUE
              SKIP
          IF
            (most < wants) OR ((most > 90000) AND ((a[a.phase] /\ 384) = 0))
              SKIP
            TRUE
              bubble (front + (a[a.dir] * 8), head - 10, wish)
        --}}}
:
--}}}
--{{{  PROC paint.all
PROC paint.all ()
  [most.animals]INT order :
  SEQ
    IF
      style = painted.style
        VAL [pen.size]BYTE from RETYPES ground :
        VAL [pen.y][pen.x]BYTE lines RETYPES from :
        work := lines
      TRUE
        SEQ
          paint.pen (style, life.clock /\ 1023)
          [pen.y][pen.words]INT words RETYPES work :
          ground := words
          painted.style := style
    IF
      style = style.crate
        --{{{  eyes in the crate
        VAL t IS life.clock \ 7000 :
        IF
          t < 300
            SKIP
          TRUE
            VAL dx IS ((life.clock / 1900) \ 3) - 1 :
            SEQ i = 0 FOR 2
              SEQ
                ball.at (c.grey, 6, FALSE, 39 + (i * 9), 49, 6)
                box (c.grey, -9, (38 + (i * 9)) + dx, 48, 2, 2)
        --}}}
      TRUE
        SEQ
          --{{{  dirt
          SEQ i = 0 FOR most.dirt
            IF
              dirt[i][0] < 0
                SKIP
              TRUE
                VAL x IS dirt[i][0] :
                VAL y IS dirt[i][1] :
                SEQ
                  stick (c.wood, -3, TRUE, x - 3, y - 1, 5, x + 3, y - 1, 5)
                  stick (c.wood, -3, TRUE, x - 1, y - 4, 4, x + 1, y - 4, 4)
                  ball.at (c.wood, -2, TRUE, x, y - 7, 3)
          --}}}
          --{{{  food
          SEQ i = 0 FOR most.food
            IF
              food[i][0] < 0
                SKIP
              TRUE
                biscuit (food[i][0], (food[i][1] - 4) - food[i][2])
          --}}}
          --{{{  animals, the ones in front last
          SEQ i = 0 FOR number
            order[i] := i
          SEQ i = 0 FOR number
            SEQ k = 0 FOR (number - 1) - i
              INT a, b :
              SEQ
                a := order[k]
                b := order[k + 1]
                IF
                  animals[a][a.y] > animals[b][a.y]
                    SEQ
                      order[k] := b
                      order[k + 1] := a
                  TRUE
                    SKIP
          SEQ i = 0 FOR number
            paint.one (animals[order[i]])
          --}}}
          --{{{  ball
          IF
            (ball.left > 0) AND ((ball.left > 1500) OR ((ball.left /\ 128) = 0))
              VAL x IS ball.x / 256 :
              VAL y IS ((ball.y - ball.h) / 256) - 5 :
              SEQ
                ball.at (c.red, 0, TRUE, x, y, 12)
                stick (c.sun, 3, FALSE, x - 3, y + 3, 4, x + 3, y - 3, 4)
            TRUE
              SKIP
          --}}}
          --{{{  cold water
          IF
            shower > 0
              SEQ i = 0 FOR 16
                VAL x IS ((i * 37) \ (pen.x - 8)) + 4 :
                VAL y IS (((i * 23) + ((1600 - shower) / 7)) \ 76) + 3 :
                stick (c.water, 3, FALSE, x, y, 2, x - 1, y + 6, 3)
            TRUE
              SKIP
          --}}}
:
--}}}
--{{{  PROC send.changes
PROC send.changes (VAL INT me, CHAN OF UP out)
  -- the smallest rectangle around everything that is different
  [pen.y][pen.words]INT now RETYPES work :
  INT x0, x1, y0, y1 :
  SEQ
    x0 := pen.words
    x1 := -1
    y0 := pen.y
    y1 := -1
    SEQ y = 0 FOR pen.y
      VAL [pen.words]INT a IS now[y] :
      VAL [pen.words]INT b IS shown[y] :
      INT l, r :
      SEQ
        l := 0
        WHILE (l < pen.words) AND (a[l] = b[l])
          l := l + 1
        IF
          l = pen.words
            SKIP
          TRUE
            SEQ
              r := pen.words - 1
              WHILE a[r] = b[r]
                r := r - 1
              IF
                l < x0
                  x0 := l
                TRUE
                  SKIP
              IF
                r > x1
                  x1 := r
                TRUE
                  SKIP
              IF
                y < y0
                  y0 := y
                TRUE
                  SKIP
              y1 := y
    IF
      y1 < 0
        SKIP
      TRUE
        VAL wide IS (x1 - x0) + 1 :
        VAL most IS (most.up / 4) / wide :
        [most.up / 4]INT part :
        INT y, n :
        SEQ
          y := y0
          WHILE y <= y1
            SEQ
              n := (y1 - y) + 1
              IF
                n > most
                  n := most
                TRUE
                  SKIP
              SEQ j = 0 FOR n
                [part FROM j * wide FOR wide] := [now[y + j] FROM x0 FOR wide]
              VAL [most.up]BYTE bytes RETYPES part :
              out ! ((x0 * 4) \/ (y << 8)) \/ ((wide * 4) << 16); me; ((n * wide) * 4)::bytes
              y := y + n
          shown := now
:
--}}}
--{{{  PROC report
PROC report (VAL INT me, CHAN OF UP out)
  [done.words]INT words :
  SEQ
    SEQ i = 0 FOR done.words
      words[i] := 0
    words[0] := number
    words[1] := dirts
    words[2] := events
    events := 0
    SEQ i = 0 FOR number
      VAL at IS 3 + (i * 6) :
      VAL a IS animals[i] :
      SEQ
        words[at] := a[a.who]
        words[at + 1] := a[a.hunger]
        words[at + 2] := a[a.heat]
        words[at + 3] := a[a.bored]
        IF
          a[a.error] <> 0
            words[at + 4] := st.error
          ((a[a.who] <> me) AND (a[a.side] < 0)) AND (a[a.bored] < 12000)
            words[at + 4] := st.home
          TRUE
            words[at + 4] := 0
        words[at + 5] := a[a.mood]
    VAL [done.words * 4]BYTE bytes RETYPES words :
    out ! u.done; me; (done.words * 4)::bytes
:
--}}}
