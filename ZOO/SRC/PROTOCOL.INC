-- PROTOCOL.INC - what root and workers have in common

--{{{  a pen, in pixels
VAL pen.x IS 88 :
VAL pen.y IS 86 :
VAL pen.size IS pen.x * pen.y :
VAL near.y IS 83 :                   -- the animals walk between these two lines
VAL far.y  IS 58 :
--}}}
--{{{  an animal is a record of words. When it goes through a link, this is what travels
VAL a.who    IS 0 :                  -- where it is at home: number of the worker
VAL a.kind   IS 1 :
VAL a.mhz    IS 2 :                  -- of its own transputer: how quick it is
VAL a.memory IS 3 :                  -- kilobytes: how much fits into it
VAL a.x      IS 4 :                  -- 1/256 pixels
VAL a.y      IS 5 :
VAL a.to.x   IS 6 :                  -- where it wants to go
VAL a.to.y   IS 7 :
VAL a.dir    IS 8 :                  -- 1 looks to the right, -1 to the left
VAL a.mode   IS 9 :
VAL a.left   IS 10 :                 -- so many milliseconds
VAL a.phase  IS 11 :                 -- milliseconds, for the movements
VAL a.aim    IS 12 :                 -- why does it walk?
VAL a.side   IS 13 :                 -- it leaves through this side, -1: no
VAL a.hunger IS 14 :                 -- 0 .. full
VAL a.heat   IS 15 :
VAL a.bored  IS 16 :
VAL a.bad    IS 17 :                 -- milliseconds of misery
VAL a.error  IS 18 :                 -- 1: halted
VAL a.gut    IS 19 :                 -- what has to come out
VAL a.mood   IS 20 :                 -- 0 .. 100
VAL a.glad   IS 21 :                 -- milliseconds with a heart
VAL a.item   IS 22 :                 -- which food it goes for
VAL a.size   IS 23 :
VAL full IS 100000 :
VAL wants IS 60000 :                 -- from here on it asks
--}}}
--{{{  modes and aims
VAL m.idle  IS 0 :
VAL m.walk  IS 1 :
VAL m.eat   IS 2 :
VAL m.sleep IS 3 :
VAL m.jump  IS 4 :
VAL aim.none  IS 0 :
VAL aim.food  IS 1 :
VAL aim.ball  IS 2 :
VAL aim.leave IS 3 :
--}}}
--{{{  tools of the keeper
VAL t.food  IS 0 :
VAL t.cool  IS 1 :
VAL t.play  IS 2 :
VAL t.broom IS 3 :
VAL t.home  IS 4 :                   -- whistle
VAL tools   IS 5 :
VAL t.reset IS 5 :                   -- not a button: any tool does it for a halted animal
--}}}
--{{{  sides of a pen
VAL s.left  IS 0 :
VAL s.right IS 1 :
VAL s.up    IS 2 :
VAL s.down  IS 3 :
--}}}

--{{{  orders, they go down the tree
PROTOCOL DOWN IS INT::[]INT :
VAL d.tick   IS 0 :                  -- milliseconds, two words of bits: these may paint, night, pace
VAL d.wires  IS 1 :                  -- for each worker 4 words: is there a wire on this side?
VAL d.new    IS 2 :                  -- worker, kind: it moves in
VAL d.tool   IS 3 :                  -- worker, tool, x, y
VAL d.arrive IS 4 :                  -- worker, side it comes from, record
VAL d.go     IS 5 :                  -- worker, animal, side
VAL d.clear  IS 6 :                  -- a new zoo: all crates are closed again
VAL tick.words IS 6 :
VAL most.down IS 260 :
--}}}
--{{{  answers, they go up the tree
PROTOCOL UP IS INT; INT; INT::[]BYTE :
-- kind, worker, bytes. Kind is one of these, or a part of the pen: x \/ (y << 8) \/ (wide << 16)
VAL u.done  IS -1 :                  -- painted. The bytes are words: animals, dirt, events,
                                     -- then for each animal: who, hunger, heat, bored, state, mood
VAL u.leave IS -2 :                  -- side, record: it has gone through the link
VAL most.up IS 2048 :
VAL most.animals IS 3 :              -- in one pen
VAL done.words IS 3 + (most.animals * 6) :
VAL e.eat   IS 1 :                   -- events
VAL e.kick  IS 2 :
VAL e.halt  IS 4 :
VAL e.happy IS 8 :
VAL e.drop  IS 16 :
VAL st.error IS 1 :                  -- state
VAL st.home  IS 2 :                  -- wants to go home
--}}}
--{{{  the zoo seen from above
VAL cols   IS 7 :                    -- pens
VAL rows   IS 4 :
VAL nobody IS -1 :                   -- in the plan: a place without a transputer
VAL hut    IS -2 :                   -- the root
--}}}
--{{{  numbers for PICTURES.OCC
VAL style.crate IS 9 :               -- 0 .. 8 are the pens of the animals. Nobody lives here yet
VAL style.hut   IS 10 :              -- the root
VAL style.none  IS 11 :              -- there is no transputer
VAL pic.tool    IS 12 :              -- the buttons
VAL pic.visitor IS 20 :              -- five of them, with two steps
VAL pic.coin    IS 30 :
VAL pic.cloud   IS 31 :
--}}}
