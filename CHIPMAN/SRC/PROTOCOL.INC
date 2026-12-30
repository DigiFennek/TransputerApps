-- PROTOCOL.INC - common definitions
--
-- The temple has 10 x 8 cells of 22 x 22 pixels. A wall is on the left (wall.v)
-- or on the upper side (wall.h) of a cell, a column stands on every corner.

VAL x.size    IS 320 :
VAL y.size    IS 200 :
VAL cell      IS 22 :
VAL cells.x   IS 10 :
VAL cells.y   IS 8 :
VAL left.edge IS 3 :                 -- of the temple in the picture
VAL top.edge  IS 12 :
VAL field.x   IS 226 :               -- the panel is on the right
VAL nest.x    IS 4 :                 -- cells (4, 3) and (5, 3)
VAL nest.y    IS 3 :

--{{{  walls
VAL w.none    IS 0 :
VAL w.wall    IS 1 :
VAL w.gate    IS 2 :
VAL size.v    IS (cells.x + 1) * cells.y :
VAL size.h    IS cells.x * (cells.y + 1) :
VAL walls     IS size.v + size.h :
-- number of the wall on the left and on the upper side of cell (i, j):
-- (i * cells.y) + j and size.v + ((i * (cells.y + 1)) + j)
--}}}

PROTOCOL PLAN  IS [walls]BYTE :
PROTOCOL LINES IS INT; [x.size]BYTE :          -- y, pixels
PROTOCOL WAY   IS INT; INT :                   -- bug, direction

--{{{  question to a bug: which way next?
VAL max.bugs IS 8 :
VAL q.bug    IS 0 :                  -- number of the bug, it lives in worker bug \ workers
VAL q.x      IS 1 :                  -- the cell where it has to decide
VAL q.y      IS 2 :
VAL q.dir    IS 3 :                  -- direction in which it gets there
VAL q.goal.x IS 4 :                  -- cell of the player
VAL q.goal.y IS 5 :
VAL q.goal.d IS 6 :                  -- and the direction in which the player walks
VAL q.kind   IS 7 :                  -- character of the bug
VAL q.scared IS 8 :                  -- 1: it runs away
VAL q.dice   IS 9 :                  -- random number, 0 .. 4095
VAL q.size   IS 10 :

VAL k.hunter IS 0 :                  -- red: always runs after the player
VAL k.fox    IS 1 :                  -- violet: cuts off the way in front of the player
VAL k.coward IS 2 :                  -- yellow: loses its courage when it gets close
VAL k.stray  IS 3 :                  -- green: often goes just anywhere
VAL kinds    IS 4 :
--}}}

PROTOCOL ORDERS                      -- down the tree, for all transputers
  CASE
    o.plan; [walls]BYTE              -- build this temple
    o.start                          -- the game begins in the last one
    o.ask; [q.size]INT
:

PROTOCOL REPORTS                     -- up the tree
  CASE
    r.line; INT; [x.size]BYTE
    r.way; INT; INT                  -- bug, direction
:
