-- TBMENU.INC - the menu: lines of text for keys and mouse, boxes for switches
--
-- The library has the lines, paints them and knows what keys and mouse mean, so the menus of all
-- programs look and feel the same. Only the way of the pixels to the PC stays in the program,
-- because each one has another way. Needs TBFONT.INC
--
-- Open:    tb.menu.start with title and colours, tb.menu.add for each line, then tb.menu.open.
--          Other letters: set tb.menu.font before tb.menu.open
-- Paint:   tb.menu.paint puts the menu over a line of the picture, like tb.pointer
-- Send:    tb.menu.changed tells which lines of the screen have to go to the PC again. Call it
--          until count is 0. After a step up or down it is only the old and the new line
-- Keys:    tb.menu.press with the scan code
-- Mouse:   tb.menu.point with place and buttons, each time they are known
--          Both tell the line that was chosen, tb.menu.none, tb.menu.esc or tb.menu.beside
-- Close:   nothing to call. Send the lines tb.menu.y .. tb.menu.y + tb.menu.high - 1 again
--
-- tb.menu.line and tb.menu.box can be used alone, too, for a program that paints its own menu.

VAL tb.menu.most   IS 16 :           -- lines
VAL tb.menu.long   IS 24 :           -- letters in a line
VAL tb.menu.none   IS -1 :           -- nothing to do
VAL tb.menu.esc    IS -2 :           -- ESC
VAL tb.menu.beside IS -3 :           -- right button, or a click beside the menu
--{{{  kinds of lines
VAL tb.menu.plain IS 0 :             -- it does something
VAL tb.menu.off   IS 1 :             -- with a box
VAL tb.menu.on    IS 2 :             -- with a cross in it
VAL tb.menu.text  IS 3 :             -- only text, can not be chosen
--}}}
--{{{  the menu
INT tb.menu.x, tb.menu.y, tb.menu.wide, tb.menu.high :         -- place on the screen, in pixels
INT tb.menu.large :                  -- 1, or 2 for a large screen: everything twice as large
INT tb.menu.font :                   -- see TBFONT.INC. tb.menu.start takes tb.font.plain, and for a
                                     -- large screen it becomes tb.font.large. tb.font.tiny is
                                     -- for large = 1
INT tb.menu.left :                   -- where the text of a line begins, times large
INT tb.menu.step, tb.menu.head :     -- from one line to the next, above the first one. Times large
INT tb.menu.lines, tb.menu.chosen :
[tb.menu.most][tb.menu.long]BYTE tb.menu.string :
[tb.menu.most]INT tb.menu.size, tb.menu.kind, tb.menu.code :
[tb.menu.long]BYTE tb.menu.title :
INT tb.menu.title.size :
INT tb.menu.back, tb.menu.ink, tb.menu.bar :                   -- colours. bar: title, edge and chosen line
INT tb.menu.news :                   -- a bit for each line that has changed, -1: everything
[400]BYTE tb.menu.row :              -- the last row that was painted
INT tb.menu.row.at :                 -- which one, -1: none. With large letters two rows are the same
INT tb.menu.rest.x, tb.menu.rest.y : -- mouse: it has to leave this place before it chooses. x < 0:
                                     -- not known yet
BOOL tb.menu.moves :                 -- it has left it
INT tb.menu.buttons :                -- as they were the last time
--}}}

--{{{  INT FUNCTION tb.menu.line
INT FUNCTION tb.menu.line (VAL INT x, y, VAL INT left, top, wide, step, lines)
  -- which line is at (x, y)? -1: none. step: from one line to the next
  INT line :
  VALOF
    IF
      ((x < left) OR (x >= (left + wide))) OR ((y < top) OR (y >= (top + (lines * step))))
        line := -1
      TRUE
        line := (y - top) / step
    RESULT line
:
--}}}
--{{{  PROC tb.menu.box
PROC tb.menu.box ([]BYTE line, VAL INT first, y, VAL INT left, top, size, VAL BOOL on, VAL INT ink, inside)
  -- a box in front of a line, with a cross if it is on. For a program that paints line by line,
  -- like tb.pointer: line is a part of the picture line y, its pixels begin at column first,
  -- and what is outside of it is left out. For every line, or at least top .. top + size - 1.
  -- size: 9 for 320 x 200, 18 for 640 x 480, then all strokes are twice as thick.
  -- ink: colour of frame and cross. inside: colour behind the cross, -1: leave what is there
  INT thick, last, i, j :
  IF
    (y < top) OR (y >= (top + size))
      SKIP
    TRUE
      SEQ
        thick := size / 9
        IF
          thick < 1
            thick := 1
          TRUE
            SKIP
        last := (size - 1) / thick
        j := (y - top) / thick
        SEQ k = 0 FOR size
          VAL x IS (left + k) - first :
          IF
            (x < 0) OR (x >= (SIZE line))
              SKIP
            TRUE
              SEQ
                i := k / thick
                IF
                  ((i = 0) OR (i = last)) OR ((j = 0) OR (j = last))
                    line[x] := BYTE ink
                  on AND ((i = j) OR ((i + j) = last))
                    line[x] := BYTE ink
                  inside >= 0
                    line[x] := BYTE inside
                  TRUE
                    SKIP
:
--}}}

--{{{  PROC tb.menu.start
PROC tb.menu.start (VAL []BYTE title, VAL INT back, ink, bar)
  -- a new menu without lines, and its colours
  SEQ
    tb.menu.lines := 0
    tb.menu.chosen := -1
    tb.menu.title.size := SIZE title
    [tb.menu.title FROM 0 FOR SIZE title] := title
    tb.menu.back := back
    tb.menu.ink := ink
    tb.menu.bar := bar
    tb.menu.font := tb.font.plain
:
--}}}
--{{{  PROC tb.menu.add
PROC tb.menu.add (VAL []BYTE string, VAL INT key, kind)
  -- one more line. key: scan code that chooses it from any place in the menu, 0: none. Write its
  -- name into the string. Capital letters, digits and + - . : > / ! ? , = *
  SEQ
    [tb.menu.string[tb.menu.lines] FROM 0 FOR SIZE string] := string
    tb.menu.size[tb.menu.lines] := SIZE string
    tb.menu.code[tb.menu.lines] := key
    tb.menu.kind[tb.menu.lines] := kind
    IF
      (tb.menu.chosen < 0) AND (kind <> tb.menu.text)
        tb.menu.chosen := tb.menu.lines
      TRUE
        SKIP
    tb.menu.lines := tb.menu.lines + 1
:
--}}}
--{{{  PROC tb.menu.open
PROC tb.menu.open (VAL INT wide, high, large, step)
  -- in the middle of a picture with this size. large: 1 for 320 x 200, 2 from 640 x 400 on.
  -- step: from one line to the next, 9 .. 13, tiny letters 7 .. 9. The height is
  -- (((lines + 1) * step) + (step / 2)) + 5, times large
  INT letters, letter, edges :
  SEQ
    letters := tb.menu.title.size
    SEQ i = 0 FOR tb.menu.lines
      INT size :
      SEQ
        size := tb.menu.size[i]
        IF
          tb.menu.kind[i] = tb.menu.text
            size := size - 3             -- these begin where the others have the box
          TRUE
            SKIP
        IF
          size > letters
            letters := size
          TRUE
            SKIP
    tb.menu.large := large
    letter := 6
    edges := 40
    tb.menu.left := 28
    IF
      tb.menu.font = tb.font.tiny
        SEQ
          letter := 4
          edges := 24
          tb.menu.left := 18
      (tb.menu.font = tb.font.plain) AND (large > 1)
        tb.menu.font := tb.font.large
      TRUE
        SKIP
    tb.menu.step := step
    tb.menu.head := step + 5
    tb.menu.wide := ((letters * letter) + edges) * large
    tb.menu.high := ((tb.menu.head + (tb.menu.lines * step)) + (step / 2)) * large
    tb.menu.x := (wide - tb.menu.wide) / 2
    tb.menu.y := (high - tb.menu.high) / 2
    tb.menu.news := -1
    tb.menu.row.at := -1
    tb.menu.rest.x := -1
    tb.menu.moves := FALSE
    tb.menu.buttons := 3                 -- the click that opened it does not count
:
--}}}
--{{{  PROC tb.menu.renew
PROC tb.menu.renew (VAL INT line)
  -- this line looks different now
  SEQ
    tb.menu.row.at := -1
    IF
      line >= 0
        tb.menu.news := tb.menu.news \/ (1 << line)
      TRUE
        SKIP
:
--}}}
--{{{  PROC tb.menu.choose
PROC tb.menu.choose (VAL INT line)
  IF
    line = tb.menu.chosen
      SKIP
    TRUE
      SEQ
        tb.menu.renew (tb.menu.chosen)
        tb.menu.chosen := line
        tb.menu.renew (line)
:
--}}}
--{{{  PROC tb.menu.set
PROC tb.menu.set (VAL INT line, VAL BOOL on)
  -- the box of this line
  INT kind :
  SEQ
    kind := tb.menu.off
    IF
      on
        kind := tb.menu.on
      TRUE
        SKIP
    IF
      kind = tb.menu.kind[line]
        SKIP
      TRUE
        SEQ
          tb.menu.kind[line] := kind
          tb.menu.renew (line)
:
--}}}
--{{{  PROC tb.menu.write
PROC tb.menu.write (VAL INT line, at, VAL []BYTE string)
  -- other letters in this line, a value. The same ones once more: nothing happens
  text IS [tb.menu.string[line] FROM at FOR SIZE string] :
  BOOL same :
  SEQ
    same := TRUE
    SEQ i = 0 FOR SIZE string
      IF
        text[i] = string[i]
          SKIP
        TRUE
          SEQ
            text[i] := string[i]
            same := FALSE
    IF
      same
        SKIP
      TRUE
        tb.menu.renew (line)
:
--}}}
--{{{  PROC tb.menu.changed
PROC tb.menu.changed (INT y, count)
  -- the next lines of the screen that have to be sent again. count = 0: that was all
  INT line, lines :
  IF
    tb.menu.news = (-1)
      SEQ
        y := tb.menu.y
        count := tb.menu.high
        tb.menu.news := 0
    tb.menu.news = 0
      count := 0
    TRUE
      SEQ
        line := 0
        WHILE ((tb.menu.news >> line) /\ 1) = 0
          line := line + 1
        lines := 0
        WHILE ((tb.menu.news >> (line + lines)) /\ 1) <> 0
          SEQ
            tb.menu.news := tb.menu.news >< (1 << (line + lines))
            lines := lines + 1
        y := tb.menu.y + ((tb.menu.head + (line * tb.menu.step)) * tb.menu.large)
        count := (lines * tb.menu.step) * tb.menu.large
:
--}}}
--{{{  PROC tb.menu.press
PROC tb.menu.press (VAL INT key, INT line)
  -- a key goes down, scan code as from port #60. Up and down, Enter or space, ESC, or the key of a line
  INT next, step :
  SEQ
    line := tb.menu.none
    step := 0
    CASE key
      #01
        line := tb.menu.esc
      #1C, #39
        line := tb.menu.chosen
      #48
        step := tb.menu.lines - 1
      #50
        step := 1
      0
        SKIP
      ELSE
        SEQ i = 0 FOR tb.menu.lines
          IF
            tb.menu.code[i] = key
              line := i
            TRUE
              SKIP
    IF
      (step = 0) OR (tb.menu.chosen < 0)
        SKIP
      TRUE
        SEQ
          next := (tb.menu.chosen + step) \ tb.menu.lines
          WHILE tb.menu.kind[next] = tb.menu.text
            next := (next + step) \ tb.menu.lines
          tb.menu.choose (next)
          -- a mouse that lies still does not take it back
          tb.menu.moves := FALSE
          tb.menu.rest.x := -1
:
--}}}
--{{{  PROC tb.menu.point
PROC tb.menu.point (VAL INT x, y, buttons, INT line)
  -- the mouse. The line below it is chosen as soon as it moves, a click uses it
  INT new, at :                      -- new: buttons that go down
  SEQ
    line := tb.menu.none
    new := buttons /\ (BITNOT tb.menu.buttons)
    tb.menu.buttons := buttons
    IF
      tb.menu.rest.x < 0
        SEQ
          tb.menu.rest.x := x
          tb.menu.rest.y := y
      TRUE
        VAL dx IS x - tb.menu.rest.x :
        VAL dy IS y - tb.menu.rest.y :
        tb.menu.moves := tb.menu.moves OR (((dx * dx) + (dy * dy)) > 9)
    at := tb.menu.line (x, y, tb.menu.x + (6 * tb.menu.large), tb.menu.y + (tb.menu.head * tb.menu.large),
                        tb.menu.wide - (12 * tb.menu.large), tb.menu.step * tb.menu.large, tb.menu.lines)
    IF
      at < 0
        SKIP
      tb.menu.kind[at] = tb.menu.text
        at := -1
      tb.menu.moves OR ((new /\ 1) <> 0)
        tb.menu.choose (at)
      TRUE
        SKIP
    IF
      (new /\ 2) <> 0
        line := tb.menu.beside
      (new /\ 1) = 0
        SKIP
      at >= 0
        line := at
      tb.menu.line (x, y, tb.menu.x, tb.menu.y, tb.menu.wide, tb.menu.high, 1) < 0
        line := tb.menu.beside
      TRUE
        SKIP                             -- the title or the edge
:
--}}}
--{{{  PROC tb.menu.fill
PROC tb.menu.fill (VAL INT left, wide, colour)
  -- a part of the row in one colour. Moving blocks is faster than single pixels
  INT done, more :
  SEQ
    tb.menu.row[left] := BYTE colour
    done := 1
    WHILE done < wide
      SEQ
        more := done
        IF
          more > (wide - done)
            more := wide - done
          TRUE
            SKIP
        [tb.menu.row FROM left + done FOR more] := [tb.menu.row FROM left FOR more]
        done := done + more
:
--}}}
--{{{  PROC tb.menu.make
PROC tb.menu.make (VAL INT row)
  -- one row into tb.menu.row
  VAL large IS tb.menu.large :
  VAL wide IS tb.menu.wide :
  VAL head IS tb.menu.head * large :
  VAL step IS tb.menu.step * large :
  VAL high IS tb.font.high[tb.menu.font] :
  INT line, place, y, ink, left :
  SEQ
    --{{{  background and edge
    IF
      (row < large) OR (row >= (tb.menu.high - large))
        tb.menu.fill (0, wide, tb.menu.bar)
      TRUE
        SEQ
          tb.menu.fill (0, wide, tb.menu.back)
          SEQ i = 0 FOR large
            SEQ
              tb.menu.row[i] := BYTE tb.menu.bar
              tb.menu.row[(wide - 1) - i] := BYTE tb.menu.bar
    --}}}
    IF
      row < head
        --{{{  title
        SEQ
          y := row - ((((tb.menu.head + 1) - (high / large)) / 2) * large)
          IF
            (y >= 0) AND (y < high)
              tb.font.write (tb.menu.row, (wide - (tb.menu.title.size * tb.font.wide[tb.menu.font])) / 2, y, tb.menu.bar,
                             [tb.menu.title FROM 0 FOR tb.menu.title.size], tb.menu.font)
            TRUE
              SKIP
        --}}}
      row >= (head + (tb.menu.lines * step))
        SKIP
      TRUE
        SEQ
          line := (row - head) / step
          place := (row - head) \ step
          ink := tb.menu.ink
          IF
            line = tb.menu.chosen
              SEQ
                ink := tb.menu.back
                left := (tb.menu.left - 1) / 4                 -- 6, or 4 for tiny letters
                tb.menu.fill (left * large, wide - ((2 * left) * large), tb.menu.bar)
            TRUE
              SKIP
          --{{{  text
          left := tb.menu.left
          IF
            tb.menu.kind[line] = tb.menu.text
              left := ((left * 2) / 5)                         -- 11 or 7
            TRUE
              SKIP
          y := place - (((tb.menu.step - (high / large)) / 2) * large)
          IF
            (y >= 0) AND (y < high)
              tb.font.write (tb.menu.row, left * large, y, ink,
                             [tb.menu.string[line] FROM 0 FOR tb.menu.size[line]], tb.menu.font)
            TRUE
              SKIP
          --}}}
          --{{{  box
          IF
            (tb.menu.kind[line] = tb.menu.off) OR (tb.menu.kind[line] = tb.menu.on)
              INT size :
              SEQ
                size := 9
                IF
                  tb.menu.step < 9
                    size := 5
                  tb.menu.step < 11
                    size := 7
                  TRUE
                    SKIP
                VAL right IS (tb.menu.left * 3) / 4 :          -- 21 or 13
                tb.menu.box (tb.menu.row, 0, place, (right - size) * large, ((tb.menu.step - size) / 2) * large,
                             size * large, tb.menu.kind[line] = tb.menu.on, ink, -1)
            TRUE
              SKIP
          --}}}
    tb.menu.row.at := row
:
--}}}
--{{{  PROC tb.menu.paint
PROC tb.menu.paint ([]BYTE line, VAL INT first, y)
  -- put the menu over a part of line y of the picture, its pixels begin at column first. What is
  -- outside of the menu stays as it is. The second line of large letters is only copied
  INT x0, x1, row :
  IF
    (y < tb.menu.y) OR (y >= (tb.menu.y + tb.menu.high))
      SKIP
    ((first + (SIZE line)) <= tb.menu.x) OR (first >= (tb.menu.x + tb.menu.wide))
      SKIP
    TRUE
      SEQ
        row := y - tb.menu.y
        IF
          tb.menu.font = tb.font.large
            row := row /\ (BITNOT 1)
          TRUE
            SKIP
        IF
          row = tb.menu.row.at
            SKIP
          TRUE
            tb.menu.make (row)
        x0 := tb.menu.x
        x1 := tb.menu.x + tb.menu.wide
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
        [line FROM x0 - first FOR x1 - x0] := [tb.menu.row FROM x0 - tb.menu.x FOR x1 - x0]
:
--}}}
