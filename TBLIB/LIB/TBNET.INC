-- TBNET.INC - describes the network that was found

VAL tb.max IS 64 :                   -- transputers

--{{{  one line for each transputer, line 0 is the root
VAL n.memory IS 0 :                  -- kilobytes, 0: not known (root)
VAL n.type   IS 1 :                  -- 4: T4, 8: T8, 0: not known (root)
VAL n.parent IS 2 :                  -- the transputer it was booted from
VAL n.link   IS 3 :                  -- the link of the parent
VAL n.boot   IS 4 :                  -- the own link to the parent
VAL n.depth  IS 5 :                  -- steps from the root
VAL n.wires  IS 6 :                  -- for each link: (number * 4) + link of the neighbour,
VAL n.size   IS 10 :                 -- or one of these:
VAL w.open   IS -1 :                 -- not connected
VAL w.host   IS -2 :
VAL w.unknown IS -3 :
--}}}
