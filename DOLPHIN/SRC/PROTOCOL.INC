-- PROTOCOL.INC - common definitions
--
-- The whole level is one big picture. It is in the memory of the VGA card three times,
-- so scrolling only means: tell the card where the screen begins.

VAL world.x IS 1280 :
VAL world.y IS 432 :
VAL view.x  IS 320 :
VAL view.y  IS 200 :

--{{{  pictures of the dolphin, two pixels in each byte
VAL pose.x     IS 56 :               -- pixels, square
VAL pose.bytes IS (pose.x * pose.x) / 2 :
VAL angles     IS 17 :               -- from straight down to straight up, looking to the right
VAL beats      IS 5 :                -- of the tail
VAL rolls      IS 5 :                -- 0: back up .. 4: belly up
VAL kinds      IS beats + (rolls - 1) :      -- first all beats without roll, then rolls 1 to 4
VAL poses      IS angles * kinds :   -- number: (angle * kinds) + kind
--}}}

PROTOCOL ORDERS IS INT :             -- down the tree: paint this level

PROTOCOL REPORTS                     -- up the tree
  CASE
    r.line; INT; [world.x]BYTE       -- y, pixels
    r.pose; INT; [pose.bytes]BYTE    -- number, pixels
:
