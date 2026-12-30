-- PAINTER.INC - figures and text, needs PICTURES.INC and the variables of GAME.INC
--
-- There are three pictures: clean is the empty temple, stage also has the packets and
-- the text, picture is what the screen shows, with the figures.

--{{{  PROC touch
PROC touch (VAL INT x, y, wide, high)
  -- this area has to be sent to the screen
  SEQ
    IF
      n.areas = max.areas
        show ()
      TRUE
        SKIP
    areas[n.areas][0] := x
    areas[n.areas][1] := y
    areas[n.areas][2] := wide
    areas[n.areas][3] := high
    n.areas := n.areas + 1
:
--}}}
--{{{  PROC put
PROC put ([]BYTE to, VAL INT edge, x, y, VAL [][]BYTE figure)
  -- nothing is painted right of the edge, so a figure can disappear in the tunnel
  SEQ j = 0 FOR SIZE figure
    SEQ i = 0 FOR SIZE figure[0]
      VAL c IS figure[j][i] :
      IF
        (c <> '.') AND (((x + i) >= 0) AND ((x + i) < edge))
          to[((y + j) * x.size) + (x + i)] := colour.of[INT c]
        TRUE
          SKIP
:
--}}}
--{{{  PROC text
PROC text (VAL INT x, y, colour, VAL []BYTE string)
  -- 6 x 9 pixels for each character
  VAL wide IS (SIZE string) * 6 :
  SEQ
    SEQ j = y FOR 9
      [stage FROM (j * x.size) + x FOR wide] := [clean FROM (j * x.size) + x FOR wide]
    SEQ i = 0 FOR SIZE string
      INT c :
      SEQ
        c := INT string[i]
        IF
          (c >= (INT 'A')) AND (c <= (INT 'Z'))
            c := (c - (INT 'A')) + 10
          (c >= (INT '0')) AND (c <= (INT '9'))
            c := c - (INT '0')
          TRUE
            c := -1
        IF
          c < 0
            SKIP
          TRUE
            SEQ r = 0 FOR 7
              VAL bits IS font[c][r] :
              VAL at IS ((((y + r) + 1) * x.size) + x) + (i * 6) :
              SEQ b = 0 FOR 5
                IF
                  ((bits >> (4 - b)) /\ 1) <> 0
                    stage[at + b] := BYTE colour
                  TRUE
                    SKIP
    SEQ j = y FOR 9
      [picture FROM (j * x.size) + x FOR wide] := [stage FROM (j * x.size) + x FOR wide]
    touch (x, y, wide, 9)
:
--}}}
--{{{  PROC number
PROC number (VAL INT x, y, colour, value)
  [8]BYTE string :
  INT rest, n :
  SEQ
    SEQ i = 0 FOR SIZE string
      string[i] := ' '
    n := 1
    rest := value
    WHILE rest > 9
      SEQ
        rest := rest / 10
        n := n + 1
    rest := value
    WHILE n > 0
      SEQ
        n := n - 1
        string[n] := BYTE ((rest \ 10) + (INT '0'))
        rest := rest / 10
    text (x, y, colour, string)
:
--}}}
--{{{  PROC cut
PROC cut (VAL INT from, to, top, tall)
  -- touches the part that is inside of the temple
  INT a, b :
  SEQ
    a := from
    b := to
    IF
      a < 0
        a := 0
      TRUE
        SKIP
    IF
      b > field.x
        b := field.x
      TRUE
        SKIP
    IF
      a < b
        touch (a, top, b - a, tall)
      TRUE
        SKIP
:
--}}}
--{{{  figures that move
-- All figures have the same size. In the tunnel a figure is on both sides, so each one
-- has two places. First lift takes all of them away, then place puts them down again:
-- the last one is on top.
--{{{  PROC dress
PROC dress (VAL INT number)
  -- colours of the bugs that are painted next
  SEQ
    colour.of[INT 'r'] := BYTE dresses[number][0]
    colour.of[INT 'm'] := BYTE dresses[number][1]
    colour.of[INT 'n'] := BYTE dresses[number][2]
:
--}}}
--{{{  PROC lift
PROC lift ()
  SEQ f = 0 FOR figures
    SEQ
      SEQ k = 0 FOR 2
        SEQ j = old.y[f] FOR chip.y
          SEQ i = old.x[f][k] FOR chip.x
            IF
              visible[f] AND ((i >= 0) AND (i < field.x))
                picture[(j * x.size) + i] := stage[(j * x.size) + i]
              TRUE
                SKIP
:
--}}}
--{{{  PROC place
PROC place (VAL INT f, x, y, look, VAL [][]BYTE figure)
  -- look: another number means that the figure or its colours are different. What
  -- does not change is not sent again
  VAL full IS cell * cells.x :
  [2]INT new.x :
  SEQ
    new.x[0] := x
    IF
      x < 60
        new.x[1] := x + full
      TRUE
        new.x[1] := x - full
    IF
      visible[f]
        SKIP
      TRUE
        SEQ
          old.x[f] := new.x
          old.y[f] := y
          old.look[f] := -1
    SEQ k = 0 FOR 2
      put (picture, field.x, new.x[k], y, figure)
    --{{{  old and new place together, if they are near
    VAL dx IS new.x[0] - old.x[f][0] :
    VAL dy IS y - old.y[f] :
    IF
      ((dx = 0) AND (dy = 0)) AND (look = old.look[f])
        SKIP
      ((dx > (-13)) AND (dx < 13)) AND
      (((dy > (-13)) AND (dy < 13)) AND ((x < 60) = (old.x[f][0] < 60)))
        INT left, right, top, bottom :
        SEQ
          top := y
          bottom := old.y[f]
          IF
            old.y[f] < y
              SEQ
                top := old.y[f]
                bottom := y
            TRUE
              SKIP
          SEQ k = 0 FOR 2
            SEQ
              left := new.x[k]
              right := old.x[f][k]
              IF
                left > right
                  SEQ
                    left := old.x[f][k]
                    right := new.x[k]
                TRUE
                  SKIP
              cut (left, right + chip.x, top, (bottom + chip.y) - top)
      TRUE
        SEQ k = 0 FOR 2
          SEQ
            cut (old.x[f][k], old.x[f][k] + chip.x, old.y[f], chip.y)
            cut (new.x[k], new.x[k] + chip.x, y, chip.y)
    --}}}
    old.x[f] := new.x
    old.y[f] := y
    old.look[f] := look
    visible[f] := TRUE
:
--}}}
--}}}
