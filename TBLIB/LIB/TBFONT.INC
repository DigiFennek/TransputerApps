-- TBFONT.INC - letters in three looks: capital letters, digits and + - . : > / ! ? , = *
--
--   tb.font.tiny    3 x  5 pixels, 4 to the next letter    for 160 x 100, or where space is short
--   tb.font.plain   5 x  7 pixels, 6 to the next letter    for 320 x 200, and small text elsewhere
--   tb.font.large  10 x 14 pixels, 12 to the next letter   the plain ones with pixels twice as large
--
-- Write:  for each y from 0 to tb.font.high[font] - 1
--           tb.font.write (line of the picture, left, y, colour, string, font)
--         A string is (SIZE string) * tb.font.wide[font] pixels wide
-- Own way: tb.font.find gives the number of a letter, the tables have its pixels

VAL tb.font.tiny  IS 0 :
VAL tb.font.plain IS 1 :
VAL tb.font.large IS 2 :
VAL tb.font.wide IS [4, 6, 12] :               -- from one letter to the next
VAL tb.font.high IS [5, 7, 14] :
VAL tb.font.dots IS [3, 5, 10] :               -- pixels of a letter

--{{{  tables: 0 .. 9, A .. Z, + - . : > / ! ? , = *
--{{{  tiny: 5 rows with 3 bits in one word, the first row has the highest bits
VAL tb.letters.tiny IS [#7B6F, #2C97, #73E7, #72CF, #5BC9, #79CF, #79EF, #7249,
                        #7BEF, #7BCF, #7BED, #6BAE, #7927, #6B6E, #79A7, #79A4,
                        #796F, #5BED, #7497, #126F, #5BAD, #4927, #5FED, #7B6D,
                        #7B6F, #7BE4, #7B79, #7BAD, #79CF, #7492, #5B6F, #5B6A,
                        #5BFD, #5AAD, #5A92, #72A7, #05D0, #01C0, #0002, #0410,
                        #4454, #12A4, #2482, #72C2, #0014, #0E38, #55D5] :
--}}}
--{{{  plain: a byte for each row, bit 4 is on the left
VAL tb.letters.plain IS ["*#0E*#11*#13*#15*#19*#11*#0E", "*#04*#0C*#04*#04*#04*#04*#0E", "*#0E*#11*#01*#06*#08*#10*#1F",
                         "*#1E*#01*#01*#0E*#01*#01*#1E", "*#02*#06*#0A*#12*#1F*#02*#02", "*#1F*#10*#1E*#01*#01*#11*#0E",
                         "*#06*#08*#10*#1E*#11*#11*#0E", "*#1F*#01*#02*#04*#08*#08*#08", "*#0E*#11*#11*#0E*#11*#11*#0E",
                         "*#0E*#11*#11*#0F*#01*#02*#0C", "*#0E*#11*#11*#1F*#11*#11*#11", "*#1E*#11*#11*#1E*#11*#11*#1E",
                         "*#0E*#11*#10*#10*#10*#11*#0E", "*#1E*#11*#11*#11*#11*#11*#1E", "*#1F*#10*#10*#1E*#10*#10*#1F",
                         "*#1F*#10*#10*#1E*#10*#10*#10", "*#0E*#11*#10*#17*#11*#11*#0F", "*#11*#11*#11*#1F*#11*#11*#11",
                         "*#0E*#04*#04*#04*#04*#04*#0E", "*#07*#02*#02*#02*#02*#12*#0C", "*#11*#12*#14*#18*#14*#12*#11",
                         "*#10*#10*#10*#10*#10*#10*#1F", "*#11*#1B*#15*#15*#11*#11*#11", "*#11*#19*#15*#13*#11*#11*#11",
                         "*#0E*#11*#11*#11*#11*#11*#0E", "*#1E*#11*#11*#1E*#10*#10*#10", "*#0E*#11*#11*#11*#15*#12*#0D",
                         "*#1E*#11*#11*#1E*#14*#12*#11", "*#0F*#10*#10*#0E*#01*#01*#1E", "*#1F*#04*#04*#04*#04*#04*#04",
                         "*#11*#11*#11*#11*#11*#11*#0E", "*#11*#11*#11*#11*#11*#0A*#04", "*#11*#11*#11*#15*#15*#15*#0A",
                         "*#11*#11*#0A*#04*#0A*#11*#11", "*#11*#11*#0A*#04*#04*#04*#04", "*#1F*#01*#02*#04*#08*#10*#1F",
                         "*#00*#04*#04*#1F*#04*#04*#00", "*#00*#00*#00*#1F*#00*#00*#00", "*#00*#00*#00*#00*#00*#0C*#0C",
                         "*#00*#0C*#0C*#00*#0C*#0C*#00", "*#08*#04*#02*#01*#02*#04*#08", "*#00*#01*#02*#04*#08*#10*#00",
                         "*#04*#04*#04*#04*#04*#00*#04", "*#0E*#11*#01*#02*#04*#00*#04", "*#00*#00*#00*#00*#0C*#04*#08",
                         "*#00*#00*#1F*#00*#1F*#00*#00", "*#04*#04*#1F*#0E*#0E*#1B*#11"] :
--}}}
--}}}

--{{{  PROC tb.font.find
PROC tb.font.find (VAL BYTE letter, INT n)
  -- its number in the tables, -1: a space, or not there. Small letters become capital ones
  VAL more IS "+-.:>/!?,=**" :
  VAL c IS INT letter :
  IF
    (c >= (INT 'A')) AND (c <= (INT 'Z'))
      n := (c - (INT 'A')) + 10
    (c >= (INT '0')) AND (c <= (INT '9'))
      n := c - (INT '0')
    (c >= (INT 'a')) AND (c <= (INT 'z'))
      n := (c - (INT 'a')) + 10
    TRUE
      SEQ
        n := -1
        IF
          c = (INT ' ')
            SKIP
          TRUE
            SEQ i = 0 FOR SIZE more
              IF
                more[i] = letter
                  n := 36 + i
                TRUE
                  SKIP
:
--}}}
--{{{  PROC tb.font.write
PROC tb.font.write ([]BYTE line, VAL INT left, y, ink, VAL []BYTE string, VAL INT font)
  -- row y of these letters into a line of the picture. What is between the pixels stays as it
  -- is, and a letter that is not completely inside of the line is left out
  VAL step IS tb.font.wide[font] :
  VAL last IS tb.font.dots[font] - 1 :
  VAL BYTE colour IS BYTE ink :
  SEQ i = 0 FOR SIZE string
    INT n, bits, at :
    SEQ
      at := (left + (i * step)) + last         -- from right to left
      tb.font.find (string[i], n)
      IF
        ((n < 0) OR (at < last)) OR (at >= (SIZE line))
          bits := 0
        font = tb.font.plain
          bits := INT tb.letters.plain[n][y]
        font = tb.font.large
          bits := INT tb.letters.plain[n][y >> 1]
        TRUE
          bits := (tb.letters.tiny[n] >> ((4 - y) * 3)) /\ 7
      IF
        font = tb.font.large
          WHILE bits <> 0
            SEQ
              IF
                (bits /\ 1) <> 0
                  SEQ
                    line[at] := colour
                    line[at - 1] := colour
                TRUE
                  SKIP
              bits := bits >> 1
              at := at - 2
        TRUE
          WHILE bits <> 0
            SEQ
              IF
                (bits /\ 1) <> 0
                  line[at] := colour
                TRUE
                  SKIP
              bits := bits >> 1
              at := at - 1
:
--}}}
