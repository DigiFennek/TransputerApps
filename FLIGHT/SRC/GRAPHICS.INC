-- GRAPHICS.INC - common definitions and protocols
--
-- The structure follows TEMPEL (1993): database -> geometry -> polyfill -> scanfill

VAL X IS 0 :
VAL Y IS 1 :
VAL Z IS 2 :

--{{{  picture: 160 x 100 pixels, one byte sets two pixels of the VGA
VAL xScreenWide  IS 160 :
VAL yScreenWide  IS 100 :
VAL viewRows     IS 76 :             -- the cockpit covers the rest
VAL xCentre      IS 80 :
VAL yCentre      IS 38 :
VAL row.bytes    IS 80 :             -- first all even, then all odd pixels
VAL max.wide     IS 4 :              -- a tile has up to 2 * 4 columns, see TBTILES.INC
VAL max.tile     IS 2 * (yScreenWide * max.wide) :
VAL picture.size IS 2 * (yScreenWide * row.bytes) :
VAL REAL32 wide.angle IS 115.0(REAL32) : -- focus of the cockpit, in pixels
VAL REAL32 nearClip IS 1.5(REAL32) :
--}}}
--{{{  camera: position, then the directions right, up and forward
VAL cam.pos   IS 0 :
VAL cam.right IS 3 :
VAL cam.up    IS 6 :
VAL cam.fwd   IS 9 :
VAL cam.time  IS 12 :
VAL cam.show  IS 13 :                -- <> 0: show who renders what
VAL cam.focus IS 14 :                -- in pixels, grows with the zoom
VAL cam.slant IS 15 :                -- distance from the eye to the left edge of the view
VAL cam.plane IS 16 :                -- 0: we are in it, 1 .. 3: draw it, position of the propellers
VAL cam.dark  IS 17 :                -- <> 0: draw its shadow
VAL cam.body  IS 18 :                -- position and directions of the camera as seen from the plane
VAL cam.sun   IS 30 :                -- the sun, too
VAL cam.floor IS 33 :                -- and the camera as seen from the shadow
VAL cam.size  IS 45 :
--}}}
--{{{  direction of the light on the scenery
VAL REAL32 light.x IS 0.66(REAL32) :
VAL REAL32 light.y IS 0.62(REAL32) :
VAL REAL32 light.z IS -0.30(REAL32) :
--}}}
--{{{  projected polygon, a record of 7 + size words
VAL q.size    IS 0 :                 -- number of points, layer << 8, colour table << 16
VAL q.columns IS 1 :                 -- first column, last column << 16
VAL q.depth   IS 2 :                 -- 1/z = a * column + b * row + c, REAL32
VAL q.far     IS 5 :                 -- smallest and largest 1/z of the corners, REAL32
VAL q.near    IS 6 :
VAL q.points  IS 7 :                 -- x + (y * 65536), 1/16 pixels
VAL maxPolySize IS 12 :
VAL q.max     IS q.points + maxPolySize :
--}}}
VAL layers    IS 4 :                 -- 0 .. 2: flat on the ground, 3: with depth
VAL blockSize IS 256 :               -- words per message
VAL listSize  IS 6000 :

PROTOCOL DOWN
  CASE
    d.frame;  [cam.size]REAL32       -- render this view ...
    d.polys;  INT::[]INT             -- ... with these polygons
    d.end;    [cam.size]REAL32       -- and transform the polygons for the next view
:

PROTOCOL UP
  CASE
    u.polys;  INT::[]INT
    u.polyEnd
    u.tile;   INT; INT::[]BYTE       -- number, pixels
:

--{{{  what the ear and the display need to know
VAL s.power   IS 0 :                 -- 0 .. 100
VAL s.speed   IS 1 :                 -- metres per second
VAL s.crashed IS 2 :                 -- <> 0: it is over
VAL s.menu    IS 3 :                 -- <> 0: the menu is open
VAL s.switch  IS 4 :                 -- <> 0: sound on or off
VAL s.quit    IS 5 :
VAL n.sounds  IS 6 :
--}}}

--{{{  what the display tells the pilot
VAL o.keys    IS 0 :                 -- keys that are down, see FLYER.INC
VAL o.pressed IS 1 :                 -- keys that went down since the last picture
VAL o.mouse   IS 2 :                 -- x + (y << 16) of 320 x 200, -1: there is none
VAL n.orders  IS 3 :
--}}}

PROTOCOL ORDERS IS [n.orders]INT :
PROTOCOL PICTURES IS [n.sounds]INT; [picture.size]BYTE :

--{{{  surfaces and palette
VAL grass    IS 0 :
VAL rock     IS 1 :
VAL snow     IS 2 :
VAL water    IS 3 :
VAL marble   IS 4 :
VAL asphalt  IS 5 :
VAL roof     IS 6 :
VAL wood     IS 7 :
VAL surfaces IS 8 :

VAL mists     IS 18 :                -- 0: clear .. 17: horizon
VAL levels    IS 33 :                -- 0: shadow .. 32: sun
VAL mist.size IS levels * 4 :
VAL ramp.size IS mists * mist.size :
VAL air       IS surfaces * ramp.size :

VAL sky.colours   IS 44 :            -- palette: sky, [surface][mist][light], cockpit
VAL mist.colours  IS 6 :
VAL light.colours IS 4 :
VAL hud           IS sky.colours + (surfaces * (mist.colours * light.colours)) :
VAL hud.black  IS hud :
VAL hud.panel  IS hud + 1 :
VAL hud.edge   IS hud + 2 :
VAL hud.text   IS hud + 3 :
VAL hud.white  IS hud + 4 :
VAL hud.red    IS hud + 5 :
VAL hud.green  IS hud + 6 :
VAL hud.blue   IS hud + 7 :
VAL hud.brown  IS hud + 8 :
VAL hud.dark   IS hud + 9 :
--}}}
