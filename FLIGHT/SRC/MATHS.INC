-- MATHS.INC - square root

--{{{  FUNCTION root
REAL32 FUNCTION root (VAL REAL32 square)
  -- only used while building the scenery
  REAL32 result :
  VALOF
    IF
      square <= 0.0(REAL32)
        result := 0.0(REAL32)
      TRUE
        SEQ
          result := (square + 1.0(REAL32)) * 0.5(REAL32)
          SEQ i = 0 FOR 32
            result := (result + (square / result)) * 0.5(REAL32)
    RESULT result
:
--}}}
