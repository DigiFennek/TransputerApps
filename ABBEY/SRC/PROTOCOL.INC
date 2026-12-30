-- PROTOCOL.INC - common definitions
--
-- A level is a matrix of characters, see ABBEY.LVL. One room of 10 x 3 of them fills the
-- screen, the rest of the 200 lines is for the hearts.

VAL world.x IS 320 :
VAL world.y IS 200 :
VAL tile.x  IS 32 :
VAL tile.y  IS 60 :
VAL cols    IS 10 :                  -- of a room
VAL rows    IS 3 :
VAL room.y  IS rows * tile.y :

--{{{  a floor: from top to bottom of the tile
VAL slab.top  IS 48 :                -- first line of the floor
VAL slab.high IS tile.y - slab.top :
VAL feet      IS 51 :                -- here somebody stands
VAL alt.lines IS rows * slab.high :  -- lines with the loose floors, see WORKER.OCC
VAL lines     IS room.y + alt.lines :
--}}}
--{{{  a level
VAL max.w IS 80 :                    -- characters
VAL max.h IS 24 :
VAL max.map IS max.w * max.h :
VAL t.none   IS '.' :
VAL t.floor  IS '=' :
VAL t.wall   IS '#' :
VAL t.loose  IS '~' :
VAL t.spikes IS '^' :
VAL t.torch  IS '!' :
VAL t.window IS 'o' :
VAL t.hole   IS '**' :               -- a window without floor
VAL t.pillar IS 'i' :
VAL t.start  IS '@' :
VAL t.exit   IS '>' :
--}}}
--{{{  pictures of the novice, two pixels in each byte
VAL pose.x     IS 64 :               -- before the empty border is cut off
VAL pose.bytes IS pose.x * ((pose.x / 2) + 2) :
VAL pose.foot  IS 32 :               -- the feet: this column, and
VAL pose.base  IS 57 :               -- the ground is below line 56
--}}}
--{{{  colours
VAL c.black  IS 0 :
VAL c.stone  IS 16 :                 -- 8 times 16: cold .. in the light of a torch
VAL c.novice IS 144 :
VAL c.flame  IS 160 :                -- 12
VAL c.sky    IS 176 :                -- 8
VAL c.metal  IS 184 :                -- 6
VAL c.moon   IS 190 :
VAL c.star   IS 191 :
VAL c.scarf  IS 192 :                -- 4
VAL c.gate.of.light IS 200 :         -- 8
VAL c.guard  IS 208 :                 -- 16, like those of the novice
VAL c.text   IS 224 :
VAL c.dim    IS 225 :
VAL c.box    IS 226 :
VAL c.bright IS 227 :
--}}}

PROTOCOL ORDERS                      -- down the tree
  CASE
    o.poses                          -- paint the novice
    o.map; INT; INT; [max.map]BYTE   -- a new level: width, height. Paint it ahead
    o.room; INT; INT                 -- send this room: column, row
:
PROTOCOL REPORTS                     -- up the tree
  CASE
    r.line; INT; [world.x]BYTE       -- number, pixels
    r.pose; INT; [4]INT; INT::[]BYTE -- number, left, top, wide, high, pixels
:
