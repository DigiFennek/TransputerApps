-- TBMENU.INC - lines of text that can be clicked with the mouse, and boxes for switches
--
-- The program paints the menu itself, in its own colours. Here is the question that comes up
-- twice: for the line below the pointer, and for the click. And a box with a cross for each
-- line that is on or off, so all programs look the same. A line that only does something, like
-- QUIT, gets no box.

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
