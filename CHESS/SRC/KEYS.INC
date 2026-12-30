-- KEYS.INC - keys on their way to the game

--{{{  PROC key.buffer
PROC key.buffer (CHAN OF INT in, request, out)
  -- never lets the display wait
  VAL size IS 16 :
  [size]INT keys :
  INT first, number, key, any :
  SEQ
    first := 0
    number := 0
    WHILE TRUE
      ALT
        in ? key
          IF
            number < size
              SEQ
                keys[(first + number) \ size] := key
                number := number + 1
            TRUE
              SKIP                 -- too fast
        (number > 0) & request ? any
          SEQ
            out ! keys[first]
            first := (first + 1) \ size
            number := number - 1
:
--}}}
--{{{  PROC key.postman
PROC key.postman (CHAN OF INT request, in, out)
  INT key :
  WHILE TRUE
    SEQ
      request ! 0
      in ? key
      out ! key
:
--}}}
