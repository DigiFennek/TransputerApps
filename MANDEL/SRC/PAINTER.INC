-- PAINTER.INC - has the picture, gives the tiles to the transputers, zooms
-- needs PROTOCOL.INC, DISPLAY.INC, TBPOINT.INC, TBMENU.INC and TBNET.INC

VAL max.wide IS 1024 :
VAL max.high IS 768 :

--{{{  font 5 x 7: 0 .. 9, A .. Z, + - .
VAL font IS [[14, 17, 19, 21, 25, 17, 14], [ 4, 12,  4,  4,  4,  4, 14], [14, 17,  1,  6,  8, 16, 31],
             [30,  1,  1, 14,  1,  1, 30], [ 2,  6, 10, 18, 31,  2,  2], [31, 16, 30,  1,  1, 17, 14],
             [ 6,  8, 16, 30, 17, 17, 14], [31,  1,  2,  4,  8,  8,  8], [14, 17, 17, 14, 17, 17, 14],
             [14, 17, 17, 15,  1,  2, 12], [14, 17, 17, 31, 17, 17, 17], [30, 17, 17, 30, 17, 17, 30],
             [14, 17, 16, 16, 16, 17, 14], [30, 17, 17, 17, 17, 17, 30], [31, 16, 16, 30, 16, 16, 31],
             [31, 16, 16, 30, 16, 16, 16], [14, 17, 16, 23, 17, 17, 15], [17, 17, 17, 31, 17, 17, 17],
             [14,  4,  4,  4,  4,  4, 14], [ 7,  2,  2,  2,  2, 18, 12], [17, 18, 20, 24, 20, 18, 17],
             [16, 16, 16, 16, 16, 16, 31], [17, 27, 21, 21, 17, 17, 17], [17, 25, 21, 19, 17, 17, 17],
             [14, 17, 17, 17, 17, 17, 14], [30, 17, 17, 30, 16, 16, 16], [14, 17, 17, 17, 21, 18, 13],
             [30, 17, 17, 30, 20, 18, 17], [15, 16, 16, 14,  1,  1, 30], [31,  4,  4,  4,  4,  4,  4],
             [17, 17, 17, 17, 17, 17, 14], [17, 17, 17, 17, 17, 10,  4], [17, 17, 17, 21, 21, 21, 10],
             [17, 17, 10,  4, 10, 17, 17], [17, 17, 10,  4,  4,  4,  4], [31,  1,  2,  4,  8, 16, 31],
             [ 0,  4,  4, 31,  4,  4,  0], [ 0,  0,  0, 31,  0,  0,  0], [ 0,  0,  0,  0,  0, 12, 12]] :
--}}}

--{{{  famous places
VAL place.names IS ["BACK TO PICTURE   ESC", "SEAHORSE VALLEY      ", "ELEPHANT VALLEY      ", "SATELLITE            ",
                    "LIGHTNING            ", "STARFISH             ", "DOUBLE SPIRAL        ", "SUN                  ",
                    "HIDDEN MANDEL        ", "SNAIL SHELL          ", "END OF THE WORLD     "] :
-- middle and width of the picture, if its shape is 4 to 3. The first one is not used
VAL places IS [[0.0(REAL64), 0.0(REAL64), 1.0(REAL64)],
               [-0.7463(REAL64), 0.1102(REAL64), 0.012(REAL64)],
               [0.293(REAL64), 0.0175(REAL64), 0.028(REAL64)],
               [-0.1592(REAL64), 1.0338(REAL64), 0.03(REAL64)],
               [-1.315180982097868(REAL64), 0.073481649996795(REAL64), 0.004(REAL64)],
               [-0.374004139(REAL64), 0.659792175(REAL64), 0.0012(REAL64)],
               [-0.7445398603559084(REAL64), 0.12172377389442482(REAL64), 0.0001(REAL64)],
               [-0.776592847(REAL64), -0.136640848(REAL64), 0.00008(REAL64)],
               [-0.743643887037151(REAL64), 0.131825904205330(REAL64), 0.00004(REAL64)],
               [0.2549870375144766(REAL64), -0.0005679790528465(REAL64), 0.0000004(REAL64)],
               [-1.99999911758738(REAL64), 0.0(REAL64), 0.000000000001(REAL64)]] :
--}}}

--{{{  PROC painter
PROC painter (VAL INT wide, high, VAL [][n.size]INT net,
              [4]CHAN OF UP from.child, [4]CHAN OF DOWN to.child, VAL [4]BOOL child,
              CHAN OF EVENTS ask, CHAN OF BLOCKS out)

  VAL ticks.per.second IS 15625 :
  VAL nodes IS SIZE net :

  --{{{  picture, and what the PC does not have yet: two parts of each line
  [max.wide * max.high]BYTE picture :
  [max.high][2]INT left, right :     -- right = 0: nothing
  INT next.line :
  INT band, band.end :               -- lines to be sent before all others
  --}}}
  --{{{  view
  REAL64 mid.x, mid.y, step :        -- middle of the picture, distance of the pixels
  REAL64 whole.step :
  INT extra :                        -- iterations: twice as many for each
  INT most :
  VAL room IS 64 :
  [room][3]REAL64 history :
  INT views :
  --}}}
  --{{{  tiles
  VAL max.tiles IS (max.wide / tile.x) * (max.high / tile.y) :
  [max.tiles]INT order :             -- the middle first
  INT across, down, tiles :
  INT next.tile, missing, serial :
  [tb.max]INT waiting :              -- jobs of each transputer
  --}}}
  --{{{  mouse
  INT mouse.x, mouse.y, buttons :    -- x < 0: there is none
  INT news :                         -- last message, -1: already done
  BOOL held :                        -- the button is down
  INT press.x, press.y :
  BOOL framed :                      -- there is a frame
  INT f.x0, f.y0, f.x1, f.y1 :
  --}}}
  --{{{  line with numbers
  VAL bar.size IS 48 :
  VAL bar.wide IS (bar.size * 6) + 6 :
  VAL bar.high IS 11 :
  [bar.high][bar.wide]BYTE bar :
  BOOL shown :
  INT started, tenths :
  --}}}
  --{{{  menu
  VAL menu.lines IS ["BACK TO PICTURE   ESC", "HIGHLIGHTS          H",
                     "ZOOM IN         ENTER", "ZOOM OUT            -", "LAST VIEW   BACKSPACE",
                     "WHOLE SET           W", "MORE DEPTH          2", "LESS DEPTH          1", "COLOURS             C",
                     "NUMBERS             I", "QUIT                 "] :
  VAL menu.codes IS [#01, #23, #1C, #4A, #0E, #11, #03, #02, #2E, #17, 0] :        -- what they do: a key, 0: quit
  VAL menu.stays IS 6 :              -- from this line on it stays open
  VAL menu.step  IS 13 :
  VAL menu.wide  IS 166 :            -- times large
  VAL menu.high  IS 24 + ((SIZE menu.lines) * menu.step) :
  BOOL menu :                        -- it is open
  BOOL famous :                      -- it shows the places. They have as many lines as the menu
  INT next.place :                   -- where the list begins the next time
  INT large, menu.x, menu.y :        -- 1 or 2 pixels for each one of a letter, and its place
  INT chosen :                       -- line
  --}}}
  INT colours :
  BOOL quit :
  TIMER clock :

  --{{{  PROC touch
  PROC touch (VAL INT x, y, size)
    -- a part of a line has changed. It may be partly outside
    INT x0, x1, part :
    SEQ
      x0 := x
      x1 := x + size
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
        (x0 >= x1) OR ((y < 0) OR (y >= high))
          SKIP
        TRUE
          SEQ
            --{{{  which part? One that is near, or an empty one, or the first
            IF
              (right[y][0] > 0) AND ((x0 <= (right[y][0] + 48)) AND (x1 >= (left[y][0] - 48)))
                part := 0
              (right[y][1] > 0) AND ((x0 <= (right[y][1] + 48)) AND (x1 >= (left[y][1] - 48)))
                part := 1
              right[y][0] = 0
                part := 0
              right[y][1] = 0
                part := 1
              TRUE
                part := 0
            --}}}
            IF
              right[y][part] = 0
                SEQ
                  left[y][part] := x0
                  right[y][part] := x1
              TRUE
                SEQ
                  IF
                    x0 < left[y][part]
                      left[y][part] := x0
                    TRUE
                      SKIP
                  IF
                    x1 > right[y][part]
                      right[y][part] := x1
                    TRUE
                      SKIP
  :
  --}}}
  --{{{  PROC hurry
  PROC hurry (VAL INT x, y, size, lines)
    -- the same for some lines that shall be sent first
    INT y0, y1 :
    SEQ
      SEQ j = y FOR lines
        touch (x, j, size)
      y0 := y
      y1 := y + lines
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
        y0 >= y1
          SKIP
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
  :
  --}}}

  --{{{  frame of the part to zoom into: only its corners, so it can follow the mouse
  VAL corner IS 12 :
  --{{{  PROC touch.frame
  PROC touch.frame ()
    SEQ
      hurry (f.x0, f.y0, corner, corner)
      hurry (f.x1 - (corner - 1), f.y0, corner, corner)
      hurry (f.x0, f.y1 - (corner - 1), corner, corner)
      hurry (f.x1 - (corner - 1), f.y1 - (corner - 1), corner, corner)
  :
  --}}}
  --{{{  PROC set.frame
  PROC set.frame ()
    -- from the pressed point to the pointer, with the shape of the screen
    INT dx, dy, w, h :
    SEQ
      dx := mouse.x - press.x
      dy := mouse.y - press.y
      w := dx
      h := dy
      IF
        w < 0
          w := -w
        TRUE
          SKIP
      IF
        h < 0
          h := -h
        TRUE
          SKIP
      IF
        (w * high) < (h * wide)
          w := (h * wide) / high
        TRUE
          h := (w * high) / wide
      framed := w >= 16
      IF
        dx < 0
          SEQ
            f.x0 := press.x - w
            f.x1 := press.x
        TRUE
          SEQ
            f.x0 := press.x
            f.x1 := press.x + w
      IF
        dy < 0
          SEQ
            f.y0 := press.y - h
            f.y1 := press.y
        TRUE
          SEQ
            f.y0 := press.y
            f.y1 := press.y + h
  :
  --}}}
  --{{{  PROC draw.frame
  PROC draw.frame ([]BYTE line, VAL INT first, y)
    VAL top IS y - f.y0 :
    VAL bottom IS f.y1 - y :
    --{{{  PROC dot
    PROC dot (VAL INT x, colour)
      IF
        (x >= first) AND (x < (first + (SIZE line)))
          line[x - first] := BYTE colour
        TRUE
          SKIP
    :
    --}}}
    IF
      (top < 0) OR ((bottom < 0) OR ((top >= corner) AND (bottom >= corner)))
        SKIP
      (top = 0) OR (bottom = 0)
        SEQ i = 0 FOR corner
          SEQ
            dot (f.x0 + i, c.white)
            dot (f.x1 - i, c.white)
      (top = 1) OR (bottom = 1)
        SEQ
          dot (f.x0, c.white)
          dot (f.x1, c.white)
          SEQ i = 1 FOR corner - 1
            SEQ
              dot (f.x0 + i, c.black)
              dot (f.x1 - i, c.black)
      TRUE
        SEQ
          dot (f.x0, c.white)
          dot (f.x1, c.white)
          dot (f.x0 + 1, c.black)
          dot (f.x1 - 1, c.black)
  :
  --}}}
  --}}}

  --{{{  PROC touch.menu
  PROC touch.menu ()
    SEQ
      SEQ j = menu.y FOR menu.high * large
        touch (menu.x, j, menu.wide * large)
      band := menu.y                 -- before the rest of the picture
      band.end := menu.y + (menu.high * large)
  :
  --}}}
  --{{{  PROC choose
  PROC choose (VAL INT step)
    -- only the two lines that change are sent
    INT before :
    SEQ
      before := chosen
      chosen := (chosen + (step + (SIZE menu.lines))) \ (SIZE menu.lines)
      IF
        chosen <> before
          SEQ
            SEQ i = 0 FOR menu.step * large
              SEQ
                touch (menu.x, (menu.y + ((18 + (before * menu.step)) * large)) + i, menu.wide * large)
                touch (menu.x, (menu.y + ((18 + (chosen * menu.step)) * large)) + i, menu.wide * large)
            band := menu.y
            band.end := menu.y + (menu.high * large)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC choose.line
  PROC choose.line (VAL INT line)
    INT step :
    SEQ
      step := line - chosen
      choose (step)
  :
  --}}}
  --{{{  PROC draw.menu
  PROC draw.menu ([]BYTE line, VAL INT first, y)
    -- the part of the menu on this part of a line
    VAL row IS (y - menu.y) / large :
    INT x0, x1, ink, paper, place, bits, n :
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
                (row >= 6) AND ((row < 13) AND ((at >= 65) AND (at < 101)))
                  --{{{  title
                  VAL titles IS ["MANDEL", "PLACES"] :
                  VAL k IS at - 65 :
                  SEQ
                    c := ((INT titles[INT famous][k / 6]) - (INT 'A')) + 10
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
                            famous
                              c := INT place.names[n][col / 6]
                            TRUE
                              c := INT menu.lines[n][col / 6]
                          IF
                            (c >= (INT '0')) AND (c <= (INT '9'))
                              c := c - (INT '0')
                            (c >= (INT 'A')) AND (c <= (INT 'Z'))
                              c := (c - (INT 'A')) + 10
                            c = (INT '-')
                              c := 37
                            TRUE
                              c := -1
                          IF
                            c < 0
                              SKIP
                            ((font[c][place] >> (4 - (col \ 6))) /\ 1) <> 0
                              colour := ink
                            TRUE
                              SKIP
              line[x - first] := BYTE colour
          IF
            (NOT famous) AND ((n >= 0) AND (menu.codes[n] = #17))           -- NUMBERS is on or off
              tb.menu.box (line, first, y, menu.x + (12 * large), menu.y + ((20 + (n * menu.step)) * large), 9 * large, shown, ink, -1)
            TRUE
              SKIP
  :
  --}}}

  --{{{  PROC write.bar
  PROC write.bar ()
    -- zoom, iterations, time, transputers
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
      --{{{  zoom: 1234 or 1.2E15
      put ("ZOOM ")
      REAL64 zoom :
      INT ten :
      SEQ
        zoom := whole.step / step
        IF
          zoom < 0.95(REAL64)
            SEQ
              put ("0.")
              number (INT ROUND (zoom * 10.0(REAL64)))
          zoom < 1000000.0(REAL64)
            number (INT ROUND zoom)
          TRUE
            SEQ
              ten := 0
              WHILE zoom >= 9.95(REAL64)
                SEQ
                  zoom := zoom / 10.0(REAL64)
                  ten := ten + 1
              VAL n IS INT ROUND (zoom * 10.0(REAL64)) :
              SEQ
                number (n / 10)
                put (".")
                number (n \ 10)
                put ("E")
                number (ten)
      --}}}
      put ("  DEPTH ")
      number (most)
      IF
        missing > 0
          put ("  WORKING  ")
        TRUE
          SEQ
            put ("  ")
            number (tenths / 10)
            put (".")
            number (tenths \ 10)
            put (" SEC  ")
      number (nodes - 1)
      put (" T8")
      --{{{  as pixels
      SEQ j = 0 FOR bar.high
        SEQ i = 0 FOR bar.wide
          bar[j][i] := BYTE c.black
      SEQ n = 0 FOR bar.size
        VAL c IS INT string[n] :
        INT glyph :
        SEQ
          glyph := -1
          IF
            (c >= (INT '0')) AND (c <= (INT '9'))
              glyph := c - (INT '0')
            (c >= (INT 'A')) AND (c <= (INT 'Z'))
              glyph := (c - (INT 'A')) + 10
            c = (INT '.')
              glyph := 38
            TRUE
              SKIP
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
          SEQ j = high - bar.high FOR bar.high
            touch (0, j, bar.wide)
        TRUE
          SKIP
  :
  --}}}

  --{{{  PROC feed
  PROC feed (VAL INT node)
    -- the next tile for this transputer, two are always on their way
    WHILE (next.tile < tiles) AND (waiting[node] < 2)
      [job.size]INT job :
      REAL64 px, py :
      INT at, x, y :
      SEQ
        x := (order[next.tile] \ across) * tile.x
        y := (order[next.tile] / across) * tile.y
        next.tile := next.tile + 1
        job[job.node] := node
        job[job.serial] := serial
        job[job.x] := x
        job[job.y] := y
        job[job.most] := most
        job[job.spare] := 0
        px := mid.x + (step * (REAL64 ROUND (x - (wide / 2))))
        py := mid.y - (step * (REAL64 ROUND (y - (high / 2))))
        VAL [2]INT a RETYPES px :
        VAL [2]INT b RETYPES py :
        VAL [2]INT c RETYPES step :
        SEQ i = 0 FOR 2
          SEQ
            job[job.left + i] := a[i]
            job[job.top + i] := b[i]
            job[job.step + i] := c[i]
        --{{{  way to it
        at := node
        WHILE net[at][n.parent] <> 0
          at := net[at][n.parent]
        to.child[net[at][n.link]] ! d.job; job
        --}}}
        waiting[node] := waiting[node] + 1
  :
  --}}}
  --{{{  PROC begin
  PROC begin ()
    -- calculate the view, whatever is going on
    SEQ
      --{{{  how many iterations?
      REAL64 zoom :
      SEQ
        most := 256
        zoom := whole.step / step
        WHILE zoom >= 2.0(REAL64)
          SEQ
            zoom := zoom * 0.5(REAL64)
            most := most + 48
        IF
          extra >= 0
            most := most << extra
          TRUE
            most := most >> (-extra)
      --}}}
      serial := serial + 1
      next.tile := 0
      missing := tiles
      tenths := 0
      clock ? started
      PAR i = 0 FOR 4
        IF
          child[i]
            to.child[i] ! d.stop; serial
          TRUE
            SKIP
      SEQ i = 1 FOR nodes - 1
        feed (i)
      write.bar ()
  :
  --}}}
  --{{{  PROC stretch
  PROC stretch (VAL INT x0, y0, by)
    -- a preview: pixel (i, j) comes from (x0 + (i * by), y0 + (j * by)), all of them * 65536.
    -- Within the same picture, so the order of the lines matters: no line may be overwritten
    -- as long as another one needs it
    [max.wide]INT from :
    [max.wide]BYTE line, nothing :
    INT i0, size :                   -- the part of a line that comes from the old picture
    INT last :                       -- line that has just been made, and where it came from
    INT last.from :
    --{{{  PROC make
    PROC make (VAL INT j, source)
      SEQ
        IF
          (source < 0) OR (source >= high)
            [picture FROM j * wide FOR wide] := [nothing FROM 0 FOR wide]
          source = last.from
            [picture FROM j * wide FOR wide] := [line FROM 0 FOR wide]
          TRUE
            SEQ
              IF
                size = 0
                  SKIP
                by = 65536
                  [line FROM i0 FOR size] := [picture FROM (source * wide) + from[i0] FOR size]
                TRUE
                  VAL []BYTE row IS [picture FROM source * wide FOR wide] :
                  SEQ
                    SEQ g = 0 FOR size >> 3
                      VAL at IS i0 + (g << 3) :
                      VAL f IS [from FROM at FOR 8] :
                      to IS [line FROM at FOR 8] :
                      SEQ
                        to[0] := row[f[0]]
                        to[1] := row[f[1]]
                        to[2] := row[f[2]]
                        to[3] := row[f[3]]
                        to[4] := row[f[4]]
                        to[5] := row[f[5]]
                        to[6] := row[f[6]]
                        to[7] := row[f[7]]
                    SEQ i = i0 + (size /\ (BITNOT 7)) FOR size /\ 7
                      line[i] := row[from[i]]
              [picture FROM j * wide FOR wide] := [line FROM 0 FOR wide]
        last := j
        last.from := source
        IF
          last.from < 0
            last.from := -2
          TRUE
            SKIP
        touch (0, j, wide)
    :
    --}}}
    SEQ
      i0 := 0
      size := 0
      SEQ i = 0 FOR wide
        VAL x IS (x0 + (i * by)) >> 16 :
        SEQ
          line[i] := BYTE c.inside
          nothing[i] := BYTE c.inside
          IF
            (x >= 0) AND (x < wide)    -- >> of a negative number is a very big one
              SEQ
                IF
                  size = 0
                    i0 := i
                  TRUE
                    SKIP
                size := size + 1
                from[i] := x
            TRUE
              SKIP
      last.from := -2
      SEQ j = 0 FOR high               -- from below, from the top
        VAL s IS y0 + (j * by) :
        IF
          s < 0
            SKIP
          (s >> 16) >= j
            make (j, s >> 16)
          TRUE
            SKIP
      last.from := -2
      SEQ i = 0 FOR high               -- from above, from the bottom
        VAL j IS (high - 1) - i :
        VAL s IS y0 + (j * by) :
        IF
          s < 0
            make (j, -1)
          (s >> 16) < j
            make (j, s >> 16)
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC go.to
  PROC go.to (VAL REAL64 x, y, new.step)
    -- another view: first give the transputers their jobs, then stretch the old picture
    REAL64 by, x0, y0, old.x, old.y, old.step :
    SEQ
      old.x := mid.x
      old.y := mid.y
      old.step := step
      mid.x := x
      mid.y := y
      step := new.step
      begin ()
      by := step / old.step
      x0 := ((mid.x - old.x) / old.step) + (REAL64 ROUND (wide / 2))
      x0 := x0 - (by * (REAL64 ROUND (wide / 2)))
      y0 := ((old.y - mid.y) / old.step) + (REAL64 ROUND (high / 2))
      y0 := y0 - (by * (REAL64 ROUND (high / 2)))
      IF
        ((by > 15.0(REAL64)) OR (by < 0.0005(REAL64))) OR
          (((x0 > 15000.0(REAL64)) OR (x0 < (-15000.0(REAL64)))) OR
           ((y0 > 15000.0(REAL64)) OR (y0 < (-15000.0(REAL64)))))
          SKIP                         -- too far away
        TRUE
          VAL REAL64 k IS 65536.0(REAL64) :
          stretch (INT ROUND (x0 * k), INT ROUND (y0 * k), INT ROUND (by * k))
  :
  --}}}
  --{{{  PROC remember
  PROC remember ()
    SEQ
      IF
        views = room
          SEQ
            SEQ i = 0 FOR room - 1
              history[i] := history[i + 1]
            views := room - 1
        TRUE
          SKIP
      history[views][0] := mid.x
      history[views][1] := mid.y
      history[views][2] := step
      views := views + 1
  :
  --}}}
  --{{{  PROC visit
  PROC visit (VAL REAL64 right, up, by)
    -- a new view: its middle in pixels from the old one, and its size
    REAL64 x, y, better :
    SEQ
      remember ()
      x := mid.x + (step * right)
      y := mid.y + (step * up)
      better := step * by
      IF
        better < 0.0000000000000005(REAL64)
          better := 0.0000000000000005(REAL64)      -- REAL64 has no more digits
        better > (whole.step * 4.0(REAL64))
          better := whole.step * 4.0(REAL64)
        TRUE
          SKIP
      go.to (x, y, better)
  :
  --}}}
  --{{{  PROC back
  PROC back ()
    IF
      views > 0
        SEQ
          views := views - 1
          go.to (history[views][0], history[views][1], history[views][2])
      TRUE
        SKIP
  :
  --}}}

  --{{{  menu: open and close
  PROC open.menu ()
    SEQ
      menu := TRUE
      famous := FALSE
      chosen := 0
      IF
        framed
          touch.frame ()
        TRUE
          SKIP
      framed := FALSE
      held := FALSE
      touch.menu ()
  :
  PROC open.places ()
    SEQ
      open.menu ()
      famous := TRUE
      chosen := next.place
  :
  PROC close.menu ()
    SEQ
      menu := FALSE
      touch.menu ()
  :
  --}}}
  --{{{  PROC do.key
  PROC do.key (VAL INT code)
    VAL REAL64 way.x IS REAL64 ROUND (wide / 4) :
    VAL REAL64 way.y IS REAL64 ROUND (high / 4) :
    VAL REAL64 zero IS 0.0(REAL64) :
    VAL REAL64 one IS 1.0(REAL64) :
    CASE code
      #01                            -- ESC
        open.menu ()
      #4B
        visit (-way.x, zero, one)
      #4D
        visit (way.x, zero, one)
      #48
        visit (zero, way.y, one)
      #50
        visit (zero, -way.y, one)
      #1C, #4E                       -- Enter, +
        visit (zero, zero, 0.5(REAL64))
      #4A                            -- -
        visit (zero, zero, 2.0(REAL64))
      #0E, #16                       -- Backspace, U
        back ()
      #47, #11                       -- Home, W
        SEQ
          remember ()
          go.to (-0.65(REAL64), 0.0(REAL64), whole.step)
      #23                            -- H
        open.places ()
      #02                            -- 1
        IF
          most > 64
            SEQ
              extra := extra - 1
              begin ()
          TRUE
            SKIP
      #03                            -- 2
        IF
          most < 100000
            SEQ
              extra := extra + 1
              begin ()
          TRUE
            SKIP
      #2E                            -- C
        colours := (colours + 1) \ 4
      #17                            -- I
        SEQ
          shown := NOT shown
          SEQ j = high - bar.high FOR bar.high
            touch (0, j, bar.wide)
      ELSE
        SKIP
  :
  --}}}
  --{{{  PROC use.menu
  PROC use.menu ()
    -- do what the chosen line says
    INT code :
    SEQ
      code := menu.codes[chosen]
      IF
        famous
          SEQ
            close.menu ()
            IF
              chosen > 0
                SEQ
                  next.place := (chosen \ ((SIZE places) - 1)) + 1
                  remember ()
                  extra := 0
                  go.to (places[chosen][0], places[chosen][1],
                         (places[chosen][2] * 0.75(REAL64)) / (REAL64 ROUND high))
              TRUE
                SKIP
            code := #01                -- all done
        (chosen < menu.stays) AND (code <> #23)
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
              menu                   -- the box is another one, or all lines are
                SEQ
                  SEQ i = 0 FOR menu.step * large
                    touch (menu.x, (menu.y + ((18 + (chosen * menu.step)) * large)) + i, menu.wide * large)
                  band := menu.y
                  band.end := menu.y + (menu.high * large)
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC hear.key
  PROC hear.key (VAL INT code)
    IF
      NOT menu
        do.key (code)
      code = #01
        close.menu ()
      (code = #1C) OR (code = #39)
        use.menu ()
      code = #48
        choose (-1)
      code = #50
        choose (1)
      TRUE
        do.key (code)
  :
  --}}}
  --{{{  PROC hear.mouse
  PROC hear.mouse ()
    INT now, x, y, before, line :
    SEQ
      now := news >> 22
      x := news /\ #7FF
      y := (news >> 11) /\ #7FF
      before := buttons
      buttons := now
      --{{{  pointer
      IF
        mouse.x >= 0
          hurry (mouse.x, mouse.y, tb.arrow.x, tb.arrow.y)
        TRUE
          SKIP
      mouse.x := x
      mouse.y := y
      hurry (mouse.x, mouse.y, tb.arrow.x, tb.arrow.y)
      --}}}
      news := -1
      --{{{  menu: the picture does not get the clicks
      line := -1
      IF
        menu
          SEQ
            line := tb.menu.line ((x - menu.x) / large, (y - menu.y) / large, 6, 18, menu.wide - 12, menu.step, SIZE menu.lines)
            IF
              (x < menu.x) OR (y < menu.y)
                line := -1
              TRUE
                SKIP
            IF
              ((now /\ 2) <> 0) AND ((before /\ 2) = 0)
                close.menu ()
              ((now /\ 1) = 0) OR ((before /\ 1) <> 0)
                IF
                  line >= 0
                    choose.line (line)
                  TRUE
                    SKIP
              line < 0
                close.menu ()          -- beside it
              TRUE
                SEQ
                  choose.line (line)
                  use.menu ()
            now := 0
        TRUE
          SKIP
      --}}}
      IF
        ((now /\ 1) <> 0) AND ((before /\ 1) = 0)
          SEQ
            held := TRUE
            press.x := x
            press.y := y
        TRUE
          SKIP
      --{{{  frame
      IF
        framed
          touch.frame ()
        TRUE
          SKIP
      framed := FALSE
      IF
        held
          SEQ
            set.frame ()
            IF
              framed
                touch.frame ()
              TRUE
                SKIP
        TRUE
          SKIP
      --}}}
      IF
        held AND ((now /\ 1) = 0)
          --{{{  the button is up again
          REAL64 px, py :
          SEQ
            held := FALSE
            IF
              framed
                SEQ
                  framed := FALSE
                  px := (REAL64 ROUND (f.x0 + f.x1)) * 0.5(REAL64)
                  py := (REAL64 ROUND (f.y0 + f.y1)) * 0.5(REAL64)
                  visit (px - (REAL64 ROUND (wide / 2)), (REAL64 ROUND (high / 2)) - py,
                         (REAL64 ROUND (f.x1 - f.x0)) / (REAL64 ROUND wide))
              TRUE
                -- a click: this point stays where it is, everything grows around it
                SEQ
                  px := REAL64 ROUND (press.x - (wide / 2))
                  py := REAL64 ROUND (press.y - (high / 2))
                  visit (px * 0.75(REAL64), -(py * 0.75(REAL64)), 0.25(REAL64))
          --}}}
        ((now /\ 2) <> 0) AND ((before /\ 2) = 0)
          IF
            held
              --{{{  forget the frame
              SEQ
                held := FALSE
                IF
                  framed
                    touch.frame ()
                  TRUE
                    SKIP
                framed := FALSE
              --}}}
            TRUE
              back ()
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC store
  PROC store (VAL INT x, y, VAL [tile.size]BYTE tile)
    INT lines :
    SEQ
      lines := tile.y
      IF
        (y + lines) > high
          lines := high - y
        TRUE
          SKIP
      SEQ j = 0 FOR lines
        SEQ
          [picture FROM ((y + j) * wide) + x FOR tile.x] := [tile FROM j * tile.x FOR tile.x]
          touch (x, y + j, tile.x)
      missing := missing - 1
      IF
        missing = 0
          INT now :
          SEQ
            clock ? now
            tenths := (now MINUS started) / (ticks.per.second / 10)
            write.bar ()
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC send.line
  PROC send.line ()
    -- the next line that has changed, or nothing
    INT y, part, tries, x, size :
    SEQ
      y := -1
      --{{{  around the pointer
      WHILE (y < 0) AND (band < band.end)
        IF
          (right[band][0] > 0) OR (right[band][1] > 0)
            y := band
          TRUE
            band := band + 1
      --}}}
      --{{{  or anywhere else
      tries := 0
      WHILE (y < 0) AND (tries < high)
        IF
          (right[next.line][0] > 0) OR (right[next.line][1] > 0)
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
      --}}}
      IF
        y < 0
          out ! b.idle
        TRUE
          [block.size]BYTE line :
          SEQ
            part := 0
            IF
              right[y][0] = 0
                part := 1
              TRUE
                SKIP
            x := left[y][part]
            size := right[y][part] - x
            IF
              size > block.size
                SEQ
                  size := block.size
                  left[y][part] := x + size
              TRUE
                right[y][part] := 0
            VAL n IS size :
            SEQ
              [line FROM 0 FOR n] := [picture FROM (y * wide) + x FOR n]
              --{{{  what lies on the picture
              IF
                shown AND ((y >= (high - bar.high)) AND (x < bar.wide))
                  INT some :
                  SEQ
                    some := bar.wide - x
                    IF
                      some > n
                        some := n
                      TRUE
                        SKIP
                    [line FROM 0 FOR some] := [bar[y - (high - bar.high)] FROM x FOR some]
                TRUE
                  SKIP
              IF
                menu
                  draw.menu ([line FROM 0 FOR n], x, y)
                framed
                  draw.frame ([line FROM 0 FOR n], x, y)
                TRUE
                  SKIP
              IF
                mouse.x >= 0
                  tb.pointer ([line FROM 0 FOR n], x, y, mouse.x, mouse.y, c.black, c.white)
                TRUE
                  SKIP
              --}}}
              out ! b.pixels; x; y; n::line
  :
  --}}}

  INT old.colours :
  SEQ
    --{{{  init
    SEQ i = 0 FOR wide * high
      picture[i] := BYTE c.inside
    SEQ j = 0 FOR high
      SEQ
        right[j][0] := 0
        right[j][1] := 0
    next.line := 0
    band := 0
    band.end := 0
    mid.x := -0.65(REAL64)
    mid.y := 0.0(REAL64)
    whole.step := 2.5(REAL64) / (REAL64 ROUND high)
    step := whole.step
    extra := 0
    views := 0
    serial := 0
    SEQ i = 0 FOR tb.max
      waiting[i] := 0
    mouse.x := -1
    mouse.y := 0
    buttons := 0
    news := -1
    held := FALSE
    framed := FALSE
    menu := FALSE
    famous := FALSE
    next.place := 1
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
    tenths := 0
    colours := 0
    old.colours := 0
    quit := FALSE
    --{{{  order of the tiles: the nearest to the middle first
    across := wide / tile.x
    down := (high + (tile.y - 1)) / tile.y
    tiles := across * down
    INT n, ring :
    SEQ
      n := 0
      ring := 0
      WHILE n < tiles
        SEQ
          SEQ i = 0 FOR tiles
            VAL dx IS ((2 * (i \ across)) + 1) - across :
            VAL dy IS ((2 * (i / across)) + 1) - down :
            VAL d IS ((dx * dx) * 4) + (dy * dy) :
            IF
              (d >= (ring * ring)) AND (d < ((ring + 3) * (ring + 3)))
                SEQ
                  order[n] := i
                  n := n + 1
              TRUE
                SKIP
          ring := ring + 3
    --}}}
    --}}}
    begin ()
    WHILE NOT quit
      INT kind, value :
      PRI ALT
        ask ? kind; value
          SEQ
            CASE kind
              e.key
                hear.key (value)
              e.mouse
                SEQ
                  --{{{  a button must not get lost, a movement may
                  IF
                    (news >= 0) AND ((news >> 22) <> (value >> 22))
                      hear.mouse ()
                    TRUE
                      SKIP
                  news := value
                  --}}}
              ELSE
                SKIP
            IF
              (news >= 0) AND ((band >= band.end) OR ((news >> 22) <> buttons))
                hear.mouse ()
              TRUE
                SKIP
            IF
              quit
                out ! b.quit
              colours <> old.colours
                SEQ
                  old.colours := colours
                  out ! b.colours; colours
              TRUE
                send.line ()
        ALT i = 0 FOR 4
          INT node, number, x, y :
          [tile.size]BYTE tile :
          child[i] & from.child[i] ? CASE
            u.tile; node; number; x; y; tile
              SEQ
                waiting[node] := waiting[node] - 1
                feed (node)
                IF
                  number = serial
                    store (x, y, tile)
                  TRUE
                    SKIP
            u.skip; node
              SEQ
                waiting[node] := waiting[node] - 1
                feed (node)
:
--}}}
