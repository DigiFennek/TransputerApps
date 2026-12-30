-- SCREEN.INC - from the picture to the PC, and keyboard and mouse back
-- needs PROTOCOL.INC, PALETTE.INC, FONT.INC, TILE.INC, TBVESA.INC, TBSOUND.INC, TBMOUSE.INC
--
-- picture is the field without the ball. Ball, shadow, pointer and menu are put on it on the
-- way to the PC, so nothing has to be restored and nothing flickers: a changed part of the
-- screen is always sent as it has to be at the end.
--
-- All packets of a frame are put together as they go over the link, two bytes for the length,
-- then the packet. PROC sender gives them to the link with one output while the game already
-- calculates the next frame. DOLPHIN does the same.

--{{{  picture
VAL wide  IS 640 :
VAL high  IS 480 :
VAL bar.y IS field.y * cell :        -- below the field: a bar with text
[high][wide]BYTE picture :
[high][2]INT news :                  -- for each line 40 bits: these 16 pixels have changed
BOOL any.news :
INT news.at :                        -- the next line to look at
VAL bands IS bar.y / tile.y :        -- lines of tiles
[bands]INT band :                    -- how many tiles have come since it was sent
[mix.rows][256]BYTE mix :            -- see MIX.INC
--}}}
--{{{  ball, shadow and pointer
BOOL ball.on, shadow.on :
INT ball.left, ball.top :            -- the square with the ball
[ball.size]BYTE ball.colour :
[ball.size]BYTE ball.much :          -- how much of it: 0 .. 4
VAL shade.x IS 38 :                  -- square with the shadow, it begins at the ball + shade.at
VAL shade.at IS 1 :
INT shade.dx, shade.dy :             -- not zero: it moves below the ball while that sinks
VAL shade.edge IS 9 :                -- so far at most
[shade.x][shade.x]BYTE shade :       -- 0 no shadow .. 3
[shade.x][2]INT shade.part :         -- of each line: first column, one behind the last
VAL reach IS shade.at + shade.x :    -- ball and shadow together
INT point.x, point.y :               -- place of the mouse
INT point.kind :                     -- 0 no pointer, 1 arrow
VAL point.size IS 15 :
--}}}
--{{{  panel: menu or a message, on top of everything
VAL panel.x IS 288 :
VAL panel.y IS 200 :
VAL panel.left IS (wide - panel.x) / 2 :
VAL panel.top  IS (bar.y - panel.y) / 2 :
[panel.y][panel.x]BYTE panel :
INT panel.high :                     -- so many lines are shown, 0: no panel
--}}}
--{{{  protocols
VAL max.frame IS 20000 :
PROTOCOL FRAME IS INT; INT; INT; INT; INT::[]BYTE :
                                     -- packets, which of them asks for key, mouse and steps of
                                     -- the mouse (-1: none), bytes. No packets: the end
PROTOCOL EVENTS IS INT; INT; INT; INT; INT; INT :    -- key, x, y, buttons, steps x and y
[max.frame]BYTE frame :
INT frame.size, packets, key.at, mouse.at, steps.at :
--}}}

--{{{  PROC sender
PROC sender (CHAN OF SP fs, ts, CHAN OF FRAME frames, CHAN OF EVENTS events)
  CHAN OF ANY to.server RETYPES ts :
  [max.frame]BYTE bytes :
  INT count, key.number, mouse.number, steps.number, size :
  INT key, x, y, buttons, dx, dy :
  BOOL going :
  SEQ
    going := TRUE
    x := wide / 2
    y := high / 2
    buttons := 0
    WHILE going
      SEQ
        frames ? count; key.number; mouse.number; steps.number; size::bytes
        IF
          count = 0
            going := FALSE
          TRUE
            SEQ
              key := -1
              dx := 0
              dy := 0
              PAR
                to.server ! [bytes FROM 0 FOR size]
                --{{{  the answers
                [512]BYTE answer :
                INT16 length :
                SEQ i = 0 FOR count
                  SEQ
                    fs ? length::answer
                    IF
                      i = key.number
                        key := INT answer[1]
                      i = mouse.number
                        SEQ
                          buttons := (INT answer[2 + dos.interrupt.regs.bx]) /\ 3
                          VAL [dos.interrupt.regs.size]BYTE regs IS [answer FROM 2 FOR dos.interrupt.regs.size] :
                          SEQ
                            x := tb.word (regs, dos.interrupt.regs.cx) / tb.mouse.fine
                            y := tb.word (regs, dos.interrupt.regs.dx) / tb.mouse.fine
                          tb.mouse.limit (x, wide)
                          tb.mouse.limit (y, high)
                      i = steps.number
                        VAL [dos.interrupt.regs.size]BYTE regs IS [answer FROM 2 FOR dos.interrupt.regs.size] :
                        SEQ
                          dx := tb.word (regs, dos.interrupt.regs.cx)
                          dy := tb.word (regs, dos.interrupt.regs.dx)
                      TRUE
                        SKIP
                --}}}
              events ! key; x; y; buttons; dx; dy
:
--}}}
--{{{  packets
--{{{  PROC start.frame
PROC start.frame ()
  SEQ
    frame.size := 0
    packets := 0
    key.at := -1
    mouse.at := -1
    steps.at := -1
:
--}}}
--{{{  PROC add.interrupt
PROC add.interrupt (VAL INT number, ax, bx, cx, dx)
  VAL size IS 4 + dos.interrupt.regs.size :
  --{{{  PROC set
  PROC set (VAL INT place, value)
    SEQ
      frame[(frame.size + 6) + place] := BYTE (value /\ #FF)
      frame[(frame.size + 7) + place] := BYTE ((value >> 8) /\ #FF)
  :
  --}}}
  SEQ
    SEQ i = 0 FOR size + 2
      frame[frame.size + i] := 0(BYTE)
    frame[frame.size] := BYTE size
    frame[frame.size + 2] := 50(BYTE)        -- sp.msdos
    frame[frame.size + 3] := 2(BYTE)         -- call.interrupt
    frame[frame.size + 4] := BYTE number
    set (dos.interrupt.regs.ax, ax)
    set (dos.interrupt.regs.bx, bx)
    set (dos.interrupt.regs.cx, cx)
    set (dos.interrupt.regs.dx, dx)
    frame.size := frame.size + (size + 2)
    packets := packets + 1
:
--}}}
--{{{  PROC add.port
PROC add.port (VAL INT command, port, value)
  -- command: 4 write, 5 read
  VAL head IS [6 \/ ((50 \/ (command << 8)) << 16), port \/ (value << 16)] :
  VAL [8]BYTE h RETYPES head :
  SEQ
    [frame FROM frame.size FOR 8] := h
    frame.size := frame.size + 8
    packets := packets + 1
:
--}}}
--{{{  PROC add.questions
PROC add.questions (VAL BOOL key, mouse, steps, put, VAL INT put.x, put.y, VAL BOOL flush)
  -- put: after the answers the pointer goes to this place
  SEQ
    IF
      key
        SEQ
          key.at := packets
          add.port (5, #60, 0)
      TRUE
        SKIP
    IF
      mouse
        SEQ
          mouse.at := packets
          add.interrupt (#33, #03, 0, 0, 0)
      TRUE
        SKIP
    IF
      steps
        SEQ
          steps.at := packets
          add.interrupt (#33, #0B, 0, 0, 0)
      TRUE
        SKIP
    IF
      put
        add.interrupt (#33, #04, 0, put.x * tb.mouse.fine, put.y * tb.mouse.fine)
      TRUE
        SKIP
    IF
      flush                                  -- the keyboard buffer of the BIOS, or it beeps
        add.interrupt (#21, #0C00, 0, 0, 0)
      TRUE
        SKIP
:
--}}}
--{{{  PROC add.sound
PROC add.sound ()
  VAL most IS 10 :                           -- registers with each frame
  INT n :
  SEQ
    n := 0
    WHILE (n < most) AND (tb.waiting > 0)
      [8]BYTE packet :
      SEQ
        SEQ part = 0 FOR 2
          SEQ
            tb.sound.packet (part, packet)
            add.port (INT packet[1], (INT packet[2]) \/ ((INT packet[3]) << 8), INT packet[4])
        n := n + 1
:
--}}}
--}}}
--{{{  PROC compose
PROC compose (VAL INT x, y, []BYTE line)
  -- the picture from (x, y), then ball, shadow, panel and pointer on it
  VAL end IS x + (SIZE line) :
  SEQ
    line := [picture[y] FROM x FOR SIZE line]
    IF
      ball.on
        SEQ
          --{{{  shadow, only on what is not a stone
          VAL j IS y - ((ball.top + shade.at) + shade.dy) :
          IF
            (NOT shadow.on) OR ((j < 0) OR (j >= shade.x))
              SKIP
            TRUE
              INT from, to, base :
              SEQ
                base := (ball.left + shade.at) + shade.dx
                from := base + shade.part[j][0]
                to := base + shade.part[j][1]
                IF
                  from < x
                    from := x
                  TRUE
                    SKIP
                IF
                  to > end
                    to := end
                  TRUE
                    SKIP
                IF
                  (from >= to) OR (y >= bar.y)
                    SKIP
                  TRUE
                    VAL line.at IS (((y / cell) + 1) * row) + 1 :
                    INT i, next :
                    SEQ
                      i := from
                      WHILE i < to
                        SEQ
                          next := (i /\ (~ (cell - 1))) + cell
                          IF
                            next > to
                              next := to
                            TRUE
                              SKIP
                          IF
                            (map[line.at + (i / cell)] /\ #FF) >= k.stone
                              SKIP
                            TRUE
                              []BYTE dots IS [line FROM i - x FOR next - i] :
                              VAL []BYTE dark IS [shade[j] FROM i - base FOR next - i] :
                              SEQ k = 0 FOR SIZE dots
                                IF
                                  dark[k] = 0(BYTE)
                                    SKIP
                                  TRUE
                                    dots[k] := mix[255 + (INT dark[k])][INT dots[k]]
                          i := next
          --}}}
          --{{{  ball
          VAL j IS y - ball.top :
          IF
            (j < 0) OR (j >= ball.x)
              SKIP
            TRUE
              INT from, to :
              SEQ
                from := ball.left
                to := ball.left + ball.x
                IF
                  from < x
                    from := x
                  TRUE
                    SKIP
                IF
                  to > end
                    to := end
                  TRUE
                    SKIP
                IF
                  from >= to
                    SKIP
                  TRUE
                    VAL base IS ((j * ball.x) - ball.left) + from :
                    []BYTE dots IS [line FROM from - x FOR to - from] :
                    VAL []BYTE colour IS [ball.colour FROM base FOR to - from] :
                    VAL []BYTE much IS [ball.much FROM base FOR to - from] :
                    SEQ k = 0 FOR SIZE dots
                      IF
                        much[k] = 4(BYTE)
                          dots[k] := colour[k]
                        much[k] = 0(BYTE)
                          SKIP
                        TRUE
                          VAL [256]BYTE with IS mix[INT colour[k]] :
                          BYTE half :
                          SEQ
                            half := with[INT dots[k]]
                            CASE INT much[k]
                              1
                                dots[k] := mix[INT half][INT dots[k]]
                              2
                                dots[k] := half
                              ELSE
                                dots[k] := with[INT half]
          --}}}
      TRUE
        SKIP
    --{{{  panel
    VAL j IS y - panel.top :
    IF
      ((j < 0) OR (j >= panel.high)) OR ((x >= (panel.left + panel.x)) OR (end <= panel.left))
        SKIP
      TRUE
        INT from, to :
        SEQ
          from := panel.left
          to := panel.left + panel.x
          IF
            from < x
              from := x
            TRUE
              SKIP
          IF
            to > end
              to := end
            TRUE
              SKIP
          [line FROM from - x FOR to - from] := [panel[j] FROM from - panel.left FOR to - from]
    --}}}
    --{{{  pointer
    CASE point.kind
      1
        tb.pointer (line, x, y, point.x, point.y, c.black, c.white)
      ELSE
        SKIP
    --}}}
:
--}}}
--{{{  PROC send.line
PROC send.line (VAL INT x, y, size)
  -- a part of one line, as one packet. Two if the window of the card ends in between
  INT from, left :
  SEQ
    from := x
    left := size
    WHILE left > 0
      INT place, window, n, even :
      SEQ
        place := (y * tb.pitch) + from
        window := place / tb.window
        n := ((window + 1) * tb.window) - place
        IF
          n > left
            n := left
          TRUE
            SKIP
        IF
          (frame.size + 1100) > max.frame
            n := left                        -- no room. That can only happen if something is wrong
          TRUE
            SEQ
              IF
                window = tb.window.now
                  SKIP
                TRUE
                  SEQ
                    tb.window.now := window
                    add.interrupt (#10, #4F05, tb.window.number, 0, window * tb.window.step)
              even := (n + 1) /\ (~ 1)
              VAL address IS (INT tb.window.at) PLUS (place \ tb.window) :
              VAL head IS [(8 + even) \/ (50 << 16), address, n] :
              VAL [12]BYTE h RETYPES head :
              SEQ
                [frame FROM frame.size FOR 10] := [h FROM 0 FOR 10]
                compose (from, y, [frame FROM frame.size + 10 FOR n])
              frame.size := frame.size + (10 + even)
              packets := packets + 1
        from := from + n
        left := left - n
:
--}}}
--{{{  PROC send.area
PROC send.area (VAL INT left, top.line, right, bottom)
  -- right and bottom are just outside
  INT x0, x1, y0, y1 :
  SEQ
    x0 := left
    x1 := right
    y0 := top.line
    y1 := bottom
    IF
      x0 < 0
        x0 := 0
      TRUE
        SKIP
    IF
      y0 < 0
        y0 := 0
      TRUE
        SKIP
    IF
      x1 > wide
        x1 := wide
      TRUE
        SKIP
    IF
      y1 > high
        y1 := high
      TRUE
        SKIP
    IF
      (x0 < x1) AND (y0 < y1)
        SEQ y = y0 FOR y1 - y0
          send.line (x0, y, x1 - x0)
      TRUE
        SKIP
:
--}}}
--{{{  PROC mark
PROC mark (VAL INT x, y, w, h)
  -- this part of the picture has changed, it is sent bit by bit when there is time
  [2]INT bits :
  SEQ
    bits[0] := 0
    bits[1] := 0
    SEQ i = x / 16 FOR (((x + w) + 15) / 16) - (x / 16)
      bits[i >> 5] := bits[i >> 5] \/ (1 << (i /\ 31))
    SEQ j = y FOR h
      SEQ
        news[j][0] := news[j][0] \/ bits[0]
        news[j][1] := news[j][1] \/ bits[1]
    any.news := TRUE
:
--}}}
--{{{  PROC send.news
PROC send.news (VAL INT most)
  -- what has changed, until the frame has so many bytes
  INT seen :
  SEQ
    seen := 0
    WHILE any.news AND (frame.size < most)
      SEQ
        INT y :
        [2]INT bits :
        SEQ
          y := news.at
          bits := news[y]
          IF
            (bits[0] \/ bits[1]) = 0
              SKIP
            TRUE
              INT i, first :
              SEQ
                news[y][0] := 0
                news[y][1] := 0
                i := 0
                first := -1
                WHILE i <= 40
                  SEQ
                    IF
                      (i < 40) AND (((bits[i >> 5] >> (i /\ 31)) /\ 1) <> 0)
                        IF
                          first < 0
                            first := i
                          TRUE
                            SKIP
                      first >= 0
                        SEQ
                          send.line (first * 16, y, (i - first) * 16)
                          first := -1
                      TRUE
                        SKIP
                    i := i + 1
        news.at := news.at + 1
        IF
          news.at = high
            news.at := 0
          TRUE
            SKIP
        seen := seen + 1
        IF
          seen > high
            any.news := FALSE                -- once around, nothing is left
          TRUE
            SKIP
:
--}}}
--{{{  PROC put.tile
PROC put.tile (VAL INT number, VAL BOOL at.once, VAL [tile.words]INT pixels)
  -- from a worker into the picture. at.once: a stone has changed. Otherwise it is one of many,
  -- and iserver needs a packet for each part of a line. So whole lines are sent, that is when
  -- all tiles beside this one are there
  VAL c IS number / per.cell :
  VAL part IS number /\ (per.cell - 1) :
  VAL x IS (((c \ field.x) * 2) + (part /\ 1)) :
  VAL y IS ((c / field.x) * cell) + ((part >> 1) * tile.y) :
  VAL b IS y / tile.y :
  INT place, bits.at :
  [tile.y][2]INT nobody :
  SEQ
    place := 0
    bits.at := 0
    VAL [wide / 4]INT line RETYPES picture[y] :
    address.of ([line FROM x * 4 FOR 2], place)
    IF
      at.once
        SEQ
          address.of (news[y], bits.at)
          any.news := TRUE
      TRUE
        address.of (nobody[0], bits.at)
    bits.at := bits.at PLUS ((x >> 5) * 4)
    exchange (pixels, place, place, wide / 4, bits.at, 1 << (x /\ 31))
    IF
      at.once
        SKIP
      TRUE
        SEQ
          band[b] := band[b] + 1
          IF
            band[b] = (wide / tile.x)
              SEQ
                band[b] := 0
                mark (0, y, wide, tile.y)
            TRUE
              SKIP
:
--}}}
--{{{  PROC text.line
PROC text.line ([]BYTE line, VAL INT x, dy, VAL []BYTE string, VAL INT ink)
  -- line dy of these letters, into a line of pixels
  VAL bit IS dy >> 1 :
  SEQ i = 0 FOR SIZE string
    INT glyph :
    SEQ
      letter (string[i], glyph)
      IF
        glyph < 0
          SKIP
        TRUE
          VAL bits IS font[glyph][bit] :
          SEQ k = 0 FOR 5
            IF
              ((bits >> (4 - k)) /\ 1) <> 0
                VAL at IS (x + (i * letter.x)) + (2 * k) :
                SEQ
                  line[at] := BYTE ink
                  line[at + 1] := BYTE ink
              TRUE
                SKIP
:
--}}}
--{{{  PROC panel.text
PROC panel.text (VAL INT y, VAL []BYTE string, VAL INT ink)
  -- in the middle of the panel
  VAL x IS (panel.x - ((SIZE string) * letter.x)) / 2 :
  SEQ j = 0 FOR letter.y
    text.line (panel[y + j], x, j, string, ink)
:
--}}}
--{{{  PROC clear.panel
PROC clear.panel (VAL INT lines)
  -- so high will it be. It only gets visible with show.panel
  [panel.x]BYTE gold, line :
  SEQ
    SEQ i = 0 FOR panel.x
      SEQ
        gold[i] := BYTE c.gold
        line[i] := BYTE c.panel
    SEQ i = 0 FOR 2
      SEQ
        line[i] := BYTE c.gold
        line[(panel.x - 1) - i] := BYTE c.gold
    SEQ j = 0 FOR lines
      IF
        (j < 2) OR (j >= (lines - 2))
          panel[j] := gold
        TRUE
          panel[j] := line
:
--}}}
--{{{  PROC show.panel
PROC show.panel (VAL INT lines)
  -- 0: away with it
  INT most :
  SEQ
    most := panel.high
    IF
      lines > most
        most := lines
      TRUE
        SKIP
    IF
      most > 0
        mark (panel.left, panel.top, panel.x, most)
      TRUE
        SKIP
    panel.high := lines
:
--}}}
--{{{  PROC start.screen
PROC start.screen ()
  -- after tb.screen.open
  REAL32 x, y, along, q, g, long :
  SEQ
    SEQ i = 0 FOR c.all
      VAL c IS palette[i] :
      tb.colour (i, [c >> 16, (c >> 8) /\ #FF, c /\ #FF])
    SEQ j = 0 FOR high
      SEQ
        SEQ i = 0 FOR wide
          picture[j][i] := BYTE c.black
        news[j][0] := 0
        news[j][1] := 0
    any.news := FALSE
    news.at := 0
    ball.on := FALSE
    shadow.on := FALSE
    shade.dx := 0
    shade.dy := 0
    ball.left := 0
    ball.top := 0
    panel.high := 0
    point.kind := 0
    point.x := wide / 2
    point.y := high / 2
    --{{{  shadow of the ball: an ellipse
    long := 1.339(REAL32)
    SEQ j = 0 FOR shade.x
      SEQ
        shade.part[j][0] := shade.x
        shade.part[j][1] := 0
        SEQ i = 0 FOR shade.x
          SEQ
            x := (((REAL32 ROUND (i + shade.at)) - 12.5(REAL32)) / 32.0(REAL32)) - (radius * lean.x)
            y := (((REAL32 ROUND (j + shade.at)) - 12.5(REAL32)) / 32.0(REAL32)) - (radius * lean.y)
            along := ((x * lean.x) + (y * lean.y)) / 0.8902(REAL32)
            q := ((x * x) + (y * y)) - (along * along)
            along := along / long
            g := (q + (along * along)) / (radius * radius)
            IF
              g < 0.85(REAL32)
                shade[j][i] := 3(BYTE)
              g < 1.0(REAL32)
                shade[j][i] := 2(BYTE)
              g < 1.15(REAL32)
                shade[j][i] := 1(BYTE)
              TRUE
                shade[j][i] := 0(BYTE)
            IF
              shade[j][i] = 0(BYTE)
                SKIP
              TRUE
                SEQ
                  shade.part[j][1] := i + 1
                  IF
                    shade.part[j][0] > i
                      shade.part[j][0] := i
                    TRUE
                      SKIP
    --}}}
:
--}}}
