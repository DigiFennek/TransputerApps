-- SCREEN.INC - from the picture to the PC, and keyboard and mouse back. Made from the one of MURMEL
-- needs PROTOCOL.INC, PALETTE.INC, TBFONT.INC, TBVESA.INC, TBSOUND.INC, TBMOUSE.INC
--
-- picture is the zoo without the visitors. Visitors, pointer and menu are put on it on the
-- way to the PC, so nothing has to be restored and nothing flickers: a changed part of the
-- screen is always sent as it has to be at the end.
--
-- All packets of a frame are put together as they go over the link, two bytes for the length,
-- then the packet. PROC sender gives them to the link with one output while the game already
-- makes the next frame.

--{{{  picture
VAL wide  IS 640 :
VAL high  IS 480 :
VAL cell.x IS 91 :                   -- from one pen to the next
VAL cell.y IS 108 :                  -- below each pen is a path
VAL bar.y IS rows * cell.y :         -- below the zoo: tools and text
[high][wide]BYTE picture :
[high][2]INT news :                  -- for each line 40 bits: these 16 pixels have changed
BOOL any.news :
INT news.at :                        -- the next line to look at
INT point.x, point.y :               -- place of the mouse
INT point.kind :                     -- 0 no pointer, 1 arrow
VAL point.size IS 15 :
--}}}
--{{{  sprites: visitors, coins
VAL look.x IS 20 :
VAL look.y IS 24 :
VAL kinds IS 5 :                     -- of visitors, each with two steps and two directions
VAL look.coin IS kinds * 4 :
VAL look.cloud IS look.coin + 1 :    -- not happy
VAL looks IS look.cloud + 1 :
[looks][look.y][look.x]BYTE look :
VAL most.visitors IS 14 :
VAL sprites IS 2 * most.visitors :   -- each visitor has a coin
[sprites]INT sprite.x, sprite.y, sprite.look :       -- look: -1 not there
VAL sprite.top IS 56 :               -- between two pens they are only below this line
[rows][sprites]INT in.row :          -- who has to be looked at
[rows]INT in.rows :
--}}}
--{{{  panel: a message, on top of everything but the menu
VAL panel.x IS 336 :
VAL panel.y IS 230 :
VAL panel.left IS (wide - panel.x) / 2 :
VAL panel.top  IS (bar.y - panel.y) / 2 :
[panel.y][panel.x]BYTE panel :
BOOL hurry :                         -- a panel comes or goes, longer frames then
INT panel.high :                     -- so many lines are shown, 0: no panel
BOOL menu :                          -- the menu is open, TBMENU.INC paints it
--}}}
--{{{  protocols
VAL max.frame IS 30000 :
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
  -- the picture from (x, y), then visitors, panel and pointer on it
  VAL end IS x + (SIZE line) :
  VAL r IS y / cell.y :
  SEQ
    line := [picture[y] FROM x FOR SIZE line]
    IF
      (r < rows) AND ((y \ cell.y) >= sprite.top)
        SEQ k = 0 FOR in.rows[r]
          VAL i IS in.row[r][k] :
          VAL sx IS sprite.x[i] :
          VAL j IS y - sprite.y[i] :
          IF
            ((sx >= end) OR ((sx + look.x) <= x)) OR ((j < 0) OR (j >= look.y))
              SKIP
            TRUE
              INT from, to :
              SEQ
                from := sx
                to := sx + look.x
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
                VAL []BYTE dots IS [look[sprite.look[i]][j] FROM from - sx FOR to - from] :
                []BYTE there IS [line FROM from - x FOR to - from] :
                SEQ q = 0 FOR SIZE dots
                  IF
                    dots[q] = (BYTE ui.nothing)
                      SKIP
                    TRUE
                      there[q] := dots[q]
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
    IF
      menu
        tb.menu.paint (line, x, y)
      TRUE
        SKIP
    IF
      point.kind = 1
        tb.pointer (line, x, y, point.x, point.y, ui.black, ui.white)
      TRUE
        SKIP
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
    IF
      any.news
        SKIP
      TRUE
        news.at := y                         -- nothing else waits: begin here
    any.news := TRUE
:
--}}}
--{{{  PROC send.news
PROC send.news ()
  -- what has changed, until the frame has so many bytes. A panel is in a hurry
  INT seen, most :
  SEQ
    most := [9000, 14000][INT hurry]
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
            SEQ
              any.news := FALSE              -- once around, nothing is left
              hurry := FALSE
          TRUE
            SKIP
:
--}}}
--{{{  PROC text.line
PROC text.line ([]BYTE line, VAL INT x, dy, VAL []BYTE string, VAL INT size, ink)
  -- line dy of these letters, into a line of pixels. size: 1 small, 2 big
  VAL fonts IS [tb.font.plain, tb.font.large] :
  tb.font.write (line, x, dy, ink, string, fonts[size - 1])
:
--}}}
--{{{  PROC panel.text
PROC panel.text (VAL INT y, VAL []BYTE string, VAL INT size, ink)
  -- in the middle of the panel
  VAL x IS (panel.x - ((SIZE string) * (6 * size))) / 2 :
  SEQ j = 0 FOR 7 * size
    text.line (panel[y + j], x, j, string, size, ink)
:
--}}}
--{{{  PROC clear.panel
PROC clear.panel (VAL INT lines)
  -- so high will it be. It only gets visible with show.panel
  [panel.x]BYTE gold, line :
  SEQ
    SEQ i = 0 FOR panel.x
      SEQ
        gold[i] := BYTE ui.gold
        line[i] := BYTE ui.panel
    SEQ i = 0 FOR 2
      SEQ
        line[i] := BYTE ui.gold
        line[(panel.x - 1) - i] := BYTE ui.gold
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
    hurry := TRUE
:
--}}}
--{{{  PROC renew.menu
PROC renew.menu ()
  -- the lines of the menu that have changed
  INT y, count :
  SEQ
    tb.menu.changed (y, count)
    WHILE count > 0
      SEQ
        mark (tb.menu.x, y, tb.menu.wide, count)
        hurry := TRUE
        tb.menu.changed (y, count)
:
--}}}
--{{{  PROC close.menu
PROC close.menu ()
  SEQ
    menu := FALSE
    mark (tb.menu.x, tb.menu.y, tb.menu.wide, tb.menu.high)
    hurry := TRUE
:
--}}}
--{{{  PROC start.screen
PROC start.screen ()
  -- after tb.screen.open
  SEQ
    SEQ i = 0 FOR SIZE palette
      VAL c IS palette[i] :
      tb.colour (i, [c >> 16, (c >> 8) /\ #FF, c /\ #FF])
    SEQ j = 0 FOR high
      SEQ
        SEQ i = 0 FOR wide
          picture[j][i] := BYTE ui.black
        news[j] := [0, 0]
    any.news := FALSE
    news.at := 0
    panel.high := 0
    menu := FALSE
    hurry := FALSE
    point.kind := 0
    point.x := wide / 2
    point.y := high / 2
    SEQ i = 0 FOR sprites
      SEQ
        sprite.x[i] := 0
        sprite.y[i] := 0
        sprite.look[i] := -1
    SEQ r = 0 FOR rows
      in.rows[r] := 0
:
--}}}
