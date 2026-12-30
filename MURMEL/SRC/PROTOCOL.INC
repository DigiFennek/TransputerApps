-- PROTOCOL.INC - common definitions and protocols

--{{{  the field
VAL field.x IS 20 :                  -- cells
VAL field.y IS 14 :
VAL cells   IS field.x * field.y :
VAL cell    IS 32 :                  -- pixels
VAL row     IS field.x + 2 :         -- the map has a border of nothing around the field, so
VAL map.size IS row * (field.y + 2) :        -- nobody has to look where it ends
--}}}
--{{{  a cell is one word: kind \/ (detail << 8) \/ (open << 16)
VAL k.void  IS 0 :
VAL k.floor IS 1 :
VAL k.hole  IS 2 :
VAL k.path  IS 3 :                   -- detail: which arms it has, 1 left 2 right 4 up 8 down
VAL k.slope IS 4 :                   -- detail: 0 left 1 right 2 up 3 down
VAL k.ice   IS 5 :
VAL k.thin  IS 6 :                   -- breaks behind the ball, then it is k.gone for some seconds
VAL k.wall  IS 7 :                   -- from here on they are stones, nothing gets through
VAL k.bump  IS 8 :
VAL k.pair  IS 9 :                   -- detail: colour, open: 0 closed .. 4 open
VAL k.stone IS k.wall :              -- the first one that is a stone
VAL k.gone  IS k.void \/ (1 << 8) :  -- a whole word: nothing, but the floor comes back
VAL colours IS 8 :
VAL all.open IS 4 :
--}}}
--{{{  sizes in cells
VAL REAL32 radius   IS 0.38(REAL32) :        -- of the ball
VAL REAL32 half.way IS 0.30(REAL32) :        -- half the width of a path
VAL REAL32 pit      IS 0.36(REAL32) :        -- radius of a hole
VAL REAL32 top      IS 0.80(REAL32) :        -- height of a stone
--}}}
--{{{  light: the sun stands in the upper left
VAL REAL32 sun.x IS -0.411(REAL32) :
VAL REAL32 sun.y IS -0.523(REAL32) :
VAL REAL32 sun.z IS  0.747(REAL32) :
VAL REAL32 lean.x IS 0.55(REAL32) :          -- so far goes the shadow of a height of 1
VAL REAL32 lean.y IS 0.70(REAL32) :
--}}}
--{{{  parts of the picture
VAL tile.x     IS 16 :
VAL tile.y     IS 8 :
VAL tile.size  IS tile.x * tile.y :
VAL tile.words IS tile.size / 4 :
VAL per.cell   IS 8 :                -- tiles in a cell
VAL tiles      IS cells * per.cell : -- number: (cell * per.cell) + place in the cell
VAL ball.x     IS 26 :               -- square around the ball
VAL ball.size  IS ball.x * ball.x :
VAL mix.rows   IS 256 + 3 :          -- table: two colours half and half, then three shadows
VAL most.up    IS (2 * ball.size) + 4 :
--}}}

--{{{  orders for the workers, they go down the tree
PROTOCOL DOWN IS INT::[]INT :
VAL d.level IS 0 :                   -- serial, map: paint everything, rough first, then finer
VAL d.cell  IS 1 :                   -- place in the map, new word, rays: this cell has changed
VAL d.ball  IS 2 :                   -- x, y, radius, light, axis x y z, part that is seen (REAL32)
VAL level.words IS map.size + 2 :
VAL cell.words  IS 4 :
VAL ball.words  IS 9 :
--}}}
--{{{  answers, they go up the tree
PROTOCOL UP IS INT; INT; INT::[]BYTE :
-- the first is the serial of the level: tile, pixels. Tile + #10000: a stone has
-- changed, show it at once. Or it is one of these
VAL u.ball IS -1 :                   -- worker, for each of its pixels: colour, how much of it 0 .. 4
VAL u.mix  IS -2 :                   -- row of the table, 256 colours
--}}}
