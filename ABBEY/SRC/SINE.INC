-- SINE.INC - sine for angles that are not too big

VAL pi IS 3.14159265(REAL32) :

--{{{  REAL32 FUNCTION sine
REAL32 FUNCTION sine (VAL REAL32 x)
  REAL32 result :
  VALOF
    INT turns :
    REAL32 r, q :
    SEQ
      turns := INT ROUND (x / pi)
      r := x - ((REAL32 ROUND turns) * pi)
      q := r * r
      r := r * (1.0(REAL32) - (q * (0.1666667(REAL32) - (q * (0.0083333(REAL32) - (q * 0.000195(REAL32)))))))
      IF
        (turns /\ 1) = 0
          result := r
        TRUE
          result := -r
    RESULT result
:
--}}}
--{{{  REAL32 FUNCTION cosine
REAL32 FUNCTION cosine (VAL REAL32 x)
  REAL32 result :
  VALOF
    result := sine (x + (pi / 2.0(REAL32)))
    RESULT result
:
--}}}
