-- MATHS.INC - what GEOMETRY.ASM did, with the same results
-- needs SINE.INC. Angles are tenths of a degree

--{{{  INT FUNCTION sine
INT FUNCTION sine (VAL INT angle)
  INT a, s :
  VALOF
    SEQ
      a := angle
      IF
        a < 0
          a := a + 3600
        a >= 3600
          a := a - 3600
        TRUE
          SKIP
      IF
        a <= 900
          s := sine.quarter[a]
        a <= 1800
          s := sine.quarter[1800 - a]
        TRUE
          SEQ
            IF
              a < 2700
                s := sine.quarter[a - 1800]
              TRUE
                s := sine.quarter[3600 - a]
            IF
              s = 32767
                s := -32768
              TRUE
                s := -s
    RESULT s
:
--}}}
--{{{  INT FUNCTION cosine
INT FUNCTION cosine (VAL INT angle)
  INT s :
  VALOF
    s := sine (angle + 900)
    RESULT s
:
--}}}
--{{{  INT FUNCTION part
INT FUNCTION part (VAL INT product)
  -- a product with a sine back to normal size. Rounded like the assembler: down, to even
  INT p :
  VALOF
    p := (((product >> 16) >< #8000) - #8000)
    RESULT p + p
:
--}}}
--{{{  INT FUNCTION sine.of
INT FUNCTION sine.of (VAL INT angle, v)
  INT p :
  VALOF
    p := part (sine (angle) * v)
    RESULT p
:
--}}}
--{{{  INT FUNCTION cosine.of
INT FUNCTION cosine.of (VAL INT angle, v)
  INT p :
  VALOF
    p := part (sine (angle + 900) * v)
    RESULT p
:
--}}}
--{{{  INT FUNCTION down
INT FUNCTION down (VAL INT value, places)
  -- shift to the right, the sign stays
  INT v :
  VALOF
    IF
      value >= 0
        v := value >> places
      TRUE
        v := ~ ((~ value) >> places)
    RESULT v
:
--}}}
--{{{  INT FUNCTION minmax
INT FUNCTION minmax (VAL INT value, low, up)
  INT v :
  VALOF
    IF
      value < low
        v := low
      value > up
        v := up
      TRUE
        v := value
    RESULT v
:
--}}}
--{{{  INT FUNCTION smaller
INT FUNCTION smaller (VAL INT a, b)
  INT n :
  VALOF
    IF
      a < b
        n := a
      TRUE
        n := b
    RESULT n
:
--}}}
--{{{  INT FUNCTION bigger
INT FUNCTION bigger (VAL INT a, b)
  INT n :
  VALOF
    IF
      a > b
        n := a
      TRUE
        n := b
    RESULT n
:
--}}}
--{{{  INT FUNCTION size.of
INT FUNCTION size.of (VAL INT a)
  -- without its sign
  INT n :
  VALOF
    IF
      a < 0
        n := - a
      TRUE
        n := a
    RESULT n
:
--}}}
