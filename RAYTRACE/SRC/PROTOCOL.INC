-- PROTOCOL.INC - common definitions and protocols

VAL tile.x     IS 16 :
VAL tile.y     IS 8 :
VAL tile.size  IS tile.x * tile.y :
VAL tile.words IS tile.size / 4 :

--{{{  scene: a table of words, everything a transputer has to know for one picture
VAL s.serial IS 0 :                  -- number of the picture
VAL s.fine   IS 1 :                  -- 1, 4 for 4 x 4 rays in each pixel, 0 for a ray for 2 x 2
VAL s.wide   IS 2 :                  -- size of the picture
VAL s.high   IS 3 :
VAL s.depth  IS 4 :                  -- how often a ray may be reflected
VAL s.balls  IS 5 :                  -- how many
VAL s.eye    IS 6 :                  -- REAL32, x y z: place of the camera
VAL s.right  IS 9 :                  -- its axes. right has no y: it is never tilted
VAL s.up     IS 12 :
VAL s.ahead  IS 15 :
VAL s.focus  IS 18 :                 -- pixels at the distance 1
VAL s.head   IS 19 :                 -- so many words, then the balls
--}}}
--{{{  ball: REAL32
VAL b.x      IS 0 :                  -- y is the height, the floor is at 0
VAL b.y      IS 1 :
VAL b.z      IS 2 :
VAL b.radius IS 3 :
VAL b.mirror IS 4 :                  -- 0 .. 1, below 0.1 only the sky is reflected
VAL b.red    IS 5 :                  -- 0 .. 1
VAL b.green  IS 6 :
VAL b.blue   IS 7 :
VAL b.size   IS 8 :
VAL max.balls IS 48 :
--}}}
VAL scene.size IS s.head + (max.balls * b.size) :

PROTOCOL DOWN IS INT::[]INT :        -- a scene

PROTOCOL UP IS INT; INT; INT; [tile.words]INT :      -- serial, tile, rays, pixels
