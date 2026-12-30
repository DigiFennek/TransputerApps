-- CHANCE.INC - random numbers

INT chance.seed, chance.first :      -- first: from the clock, so each start is different

--{{{  PROC chance.start
PROC chance.start ()
  chance.seed := chance.first
:
--}}}
--{{{  PROC chance
PROC chance (VAL INT limit, INT n)
  -- 0 .. limit - 1
  SEQ
    chance.seed := (chance.seed TIMES 1103515245) PLUS 12345
    n := ((chance.seed >> 16) /\ #7FFF) \ limit
:
--}}}
