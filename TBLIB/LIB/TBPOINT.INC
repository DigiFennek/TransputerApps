-- TBPOINT.INC - a pointer for the mouse, for any program that paints line by line
--
-- The pointer is never in the picture itself. It is put into the lines on their way to the
-- PC, so nothing has to be restored: when it moves, send the lines of the old and of the new
-- place again.

VAL tb.arrow.x IS 9 :
VAL tb.arrow.y IS 14 :
VAL tb.arrow IS ["1        ", "11       ", "121      ", "1221     ", "12221    ", "122221   ", "1222221  ",
                 "12222221 ", "122222221", "122221111", "1221221  ", "121 1221 ", "11  1221 ", "     11  "] :

--{{{  PROC tb.pointer
PROC tb.pointer ([]BYTE line, VAL INT first, y, VAL INT mouse.x, mouse.y, VAL INT outline, inside)
  -- line: pixels of line y, they begin at column first. outline, inside: colours
  IF
    (y >= mouse.y) AND (y < (mouse.y + tb.arrow.y))
      SEQ i = 0 FOR tb.arrow.x
        VAL x IS (mouse.x + i) - first :
        VAL dot IS tb.arrow[y - mouse.y][i] :
        IF
          (dot = ' ') OR ((x < 0) OR (x >= (SIZE line)))
            SKIP
          dot = '1'
            line[x] := BYTE outline
          TRUE
            line[x] := BYTE inside
    TRUE
      SKIP
:
--}}}
