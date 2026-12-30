-- PROTOCOL.INC - common definitions and protocols

VAL tile.x    IS 32 :
VAL tile.y    IS 16 :
VAL tile.size IS tile.x * tile.y :

--{{{  colours
VAL c.inside  IS 0 :                 -- the set itself
VAL c.first   IS 1 :                 -- then the colours for the number of iterations
VAL c.many    IS 240 :
VAL c.white   IS 241 :
VAL c.black   IS 242 :
VAL c.gold    IS 243 :
VAL c.colours IS 244 :
--}}}
--{{{  job: one tile
VAL job.node   IS 0 :                -- who has to do it
VAL job.serial IS 1 :                -- number of the picture, -1: nobody wants it any more
VAL job.x      IS 2 :                -- place in the picture
VAL job.y      IS 3 :
VAL job.most   IS 4 :                -- iterations
VAL job.spare  IS 5 :
VAL job.left   IS 6 :                -- REAL64: first pixel of the tile, distance of the pixels
VAL job.top    IS 8 :
VAL job.step   IS 10 :
VAL job.size   IS 12 :
--}}}

PROTOCOL DOWN
  CASE
    d.job;  [job.size]INT
    d.stop; INT                      -- the picture with this number is the new one
:

PROTOCOL UP
  CASE
    u.tile; INT; INT; INT; INT; [tile.size]BYTE     -- node, serial, x, y, colours
    u.skip; INT                      -- node: the tile was not needed any more
:
