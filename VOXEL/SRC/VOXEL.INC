-- VOXEL.INC - common definitions
--
-- The picture has 160 x 100 or 160 x 200 pixels. The VGA runs without chain 4:
-- one byte sets two of the four planes, that makes two pixels on the screen

VAL cols       IS 320 :
VAL row.bytes  IS 80 :      -- each half: 80 of 160 pixels, first the even, then the odd ones
VAL max.wide   IS 4 :       -- a tile has up to 2 * 4 of 160 pixels, see TBTILES.INC
VAL max.rows   IS 200 :
VAL max.tile   IS 2 * (max.rows * max.wide) :
VAL max.picture IS 2 * (max.rows * row.bytes) :
VAL map.size   IS 256 :     -- must be 256
VAL sea        IS 70 :      -- height of the water
VAL focus      IS 256 :     -- focal length in pixels

--{{{  frame parameters, broadcast to all workers
VAL p.x       IS 0 :        -- position, 16.16 map cells
VAL p.y       IS 1 :
VAL p.height  IS 2 :        -- 1/16 height units
VAL p.fx      IS 3 :        -- view direction * 256
VAL p.fy      IS 4 :
VAL p.horizon IS 5 :        -- row of the horizon in the middle of the screen
VAL p.slope   IS 6 :        -- tilt of the horizon * 1024
VAL p.sun     IS 7 :        -- column of the sun
VAL p.time    IS 8 :
VAL p.flags   IS 9 :        -- bit 0: show who renders what
VAL p.shift   IS 10 :       -- 0: 200 rows, 1: 100 rows
VAL n.params  IS 11 :
--}}}

--{{{  what the ear and the display need to know
VAL s.speed   IS 0 :        -- 30 .. 200
VAL s.pitch   IS 1 :        -- down: < 0, -42 .. 42
VAL s.roll    IS 2 :        -- 0 .. 75
VAL s.menu    IS 3 :        -- <> 0: the menu is open
VAL s.switch  IS 4 :        -- <> 0: sound on or off
VAL s.quit    IS 5 :
VAL n.sounds  IS 6 :
--}}}
--{{{  what the display tells the root
VAL o.keys    IS 0 :        -- keys that are down
VAL o.pressed IS 1 :        -- keys that went down since the last picture
VAL o.mouse   IS 2 :        -- x + (y << 16) of 320 x 200, -1: there is none
VAL n.orders  IS 3 :

VAL key.climb  IS #01 :
VAL key.dive   IS #02 :
VAL key.left   IS #04 :
VAL key.right  IS #08 :
VAL key.fast   IS #10 :
VAL key.slow   IS #20 :
VAL key.show   IS #40 :
VAL key.rows   IS #80 :
VAL key.menu   IS #100 :
VAL key.back   IS #200 :    -- ESC in the menu
VAL key.choose IS #400 :
VAL key.click  IS #800 :    -- mouse
VAL key.sound  IS #1000 :   -- not a key: the sound is on
VAL key.left.button  IS #2000 :
VAL key.right.button IS #4000 :
--}}}

PROTOCOL ORDERS IS [n.orders]INT :
PROTOCOL PARAMS IS [n.params]INT :
PROTOCOL TILES  IS INT; INT::[]BYTE :        -- number, pixels
PROTOCOL PICTURES IS [n.sounds]INT; INT; INT::[]BYTE :      -- for the sound; rows; pixels

--{{{  palette
VAL sky.colours  IS 48 :                      -- 0 .. 47: sky
VAL surfaces     IS 5 :                       -- then [surface][mist][light]
VAL mist.colours IS 8 :
VAL light.colours IS 5 :
VAL hud.back     IS 248 :
VAL hud.text     IS 249 :
VAL hud.sight    IS 250 :
VAL hud.mark     IS 251 :                     -- 3 colours
VAL hud.edge     IS 254 :
--}}}
