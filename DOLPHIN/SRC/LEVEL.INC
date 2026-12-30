-- LEVEL.INC - everything that belongs to the levels: colours, ground, puzzles, texts, music
-- needs PROTOCOL.INC. Most tables have one part for each level. Two things that a level
-- does not need are far away on the left, there nobody sees them

VAL levels IS 8 :                    -- 0: warm bay, 1: open sea, 2: dark cave, 3: ice water, 4: antiquity, 5: time travel,
                                     -- 6: the machine, 7: home, the end of the story
VAL bay    IS 0 :
VAL sea    IS 1 :
VAL cave   IS 2 :
VAL ice    IS 3 :
VAL city   IS 4 :
VAL time   IS 5 :                    -- left half: long ago, right half: the same place today
VAL machine IS 6 :
VAL home   IS 7 :                    -- the bay in the evening
VAL half   IS world.x / 2 :
INT lev :                            -- the one that is played or painted
VAL nowhere IS -1000 :
VAL surface IS [140, 140, -100, 140, 140, 140, 60, 140] :    -- the first line with water

--{{{  numbers of the colours
VAL c.body    IS 1 :                 -- 12 for the dolphin, from dark to bright
VAL c.eye     IS 13 :
VAL c.shadow  IS 14 :
VAL c.text    IS 15 :                -- 14 and 15 stay as they are when it gets dark
VAL c.sky     IS 16 :                -- 16 from the top to the horizon
VAL c.cloud   IS 32 :                -- 8
VAL c.hills   IS 40 :                -- 2
VAL c.water   IS 42 :                -- 12 depths, 8 phases of the light for each. Moving
VAL c.sand    IS 138 :               -- 4 depths, 8 from dark to bright for each
VAL c.rock    IS 170 :               -- the same
VAL c.coral   IS 202 :               -- 2 kinds, 8 for each
VAL c.weed    IS 218 :               -- 8
VAL c.caustic IS 226 :               -- 2 depths, 8 phases for each. Moving
VAL c.foam    IS 242 :               -- 2
VAL c.fish    IS 244 :               -- 4
VAL c.glitter IS 248 :               -- 8 phases, the surface. Moving
--}}}
--{{{  colours: red, green, blue, 0 .. 63. If there are four: warm, in the ice, in the city, long ago
VAL kind.of IS [0, 0, 0, 1, 2, 3, 4, 0] :     -- which one for each level
VAL body.colours  IS [[6, 8, 14], [14, 20, 30], [24, 33, 44], [38, 47, 55], [60, 62, 63]] :
VAL sky.colours   IS [[[14, 32, 58], [26, 44, 61], [46, 56, 62], [60, 58, 50]],
                      [[10, 18, 44], [30, 30, 54], [56, 44, 46], [63, 54, 32]],
                      [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]],
               [[3, 5, 16], [5, 12, 28], [10, 26, 40], [26, 44, 50]],
               [[18, 28, 54], [38, 42, 56], [60, 50, 44], [63, 56, 32]],
               [[34, 16, 34], [52, 26, 28], [62, 42, 24], [63, 58, 34]],
               [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]],
               [[24, 16, 42], [48, 24, 42], [62, 40, 28], [63, 57, 34]]] :
VAL cloud.colours IS [[[40, 52, 61], [58, 60, 62], [63, 63, 63]],
                      [[4, 16, 24], [10, 46, 32], [44, 63, 46]],
               [[48, 44, 52], [62, 54, 50], [63, 62, 54]],
               [[32, 22, 28], [46, 34, 34], [60, 48, 42]],
               [[20, 24, 40], [40, 46, 60], [60, 62, 63]]] :
VAL hill.colours  IS [[[30, 44, 50], [26, 42, 42]],
                      [[24, 34, 46], [14, 22, 36]],
               [[46, 36, 34], [34, 28, 30]],
               [[30, 20, 24], [18, 13, 18]],
               [[8, 10, 20], [6, 8, 16]]] :
VAL water.colours IS [[[20, 56, 56], [8, 44, 54], [3, 30, 48], [2, 18, 38], [1, 9, 26], [0, 4, 15]],
                      [[22, 46, 52], [8, 34, 50], [3, 23, 43], [2, 14, 33], [1, 8, 23], [0, 4, 14]],
                      [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]],
               [[24, 56, 58], [8, 42, 52], [3, 26, 44], [1, 15, 34], [0, 8, 24], [0, 4, 16]],
               [[30, 58, 50], [12, 46, 48], [5, 34, 44], [2, 22, 36], [1, 12, 26], [0, 5, 16]],
               [[34, 58, 46], [12, 46, 44], [4, 33, 40], [2, 21, 33], [1, 12, 25], [0, 5, 15]],
               [[26, 40, 63], [14, 26, 56], [8, 16, 46], [5, 10, 36], [3, 6, 28], [2, 3, 20]],
               [[46, 50, 48], [18, 42, 52], [6, 30, 48], [3, 18, 38], [1, 9, 26], [0, 4, 15]]] :
VAL light.colour  IS [[9, 11, 9],
                      [5, 11, 9],
               [15, 12, 5],
               [13, 13, 5],
               [8, 8, 12]] :    -- what a ray of light adds
VAL sand.colours  IS [[[26, 20, 12], [46, 38, 24], [60, 53, 36], [63, 60, 48]],
                      [[20, 32, 46], [38, 50, 58], [54, 60, 63], [63, 63, 63]],
               [[30, 22, 14], [50, 40, 26], [62, 55, 38], [63, 62, 50]],
               [[18, 18, 15], [36, 34, 26], [52, 48, 36], [60, 58, 48]],
               [[8, 10, 18], [16, 20, 32], [28, 34, 48], [44, 50, 60]]] :
VAL rock.colours  IS [[[6, 5, 7], [18, 16, 17], [34, 31, 28], [52, 48, 40]],
                      [[6, 18, 32], [14, 36, 50], [30, 52, 60], [54, 62, 63]],
               [[18, 13, 11], [36, 29, 23], [54, 48, 38], [63, 61, 54]],
               [[7, 7, 10], [20, 18, 21], [35, 31, 32], [52, 47, 43]],
               [[6, 8, 15], [15, 19, 30], [30, 36, 48], [54, 59, 63]]] :
VAL tints         IS [[100, 100, 100], [67, 90, 94], [36, 71, 84], [17, 45, 72]] :  -- percent
VAL red.colours   IS [[18, 2, 14], [48, 10, 26], [63, 34, 38]] :
VAL gold.colours  IS [[[20, 8, 4], [56, 30, 6], [63, 56, 26]],
                      [[8, 26, 42], [30, 50, 60], [60, 63, 63]],
               [[20, 8, 4], [56, 30, 6], [63, 58, 30]],
               [[20, 10, 4], [54, 32, 6], [63, 60, 30]],
               [[18, 9, 3], [48, 30, 8], [63, 58, 32]]] :
VAL weed.colours  IS [[[1, 10, 10], [6, 30, 16], [30, 52, 20]], [[1, 10, 10], [6, 30, 16], [30, 52, 20]],
                      [[8, 18, 22], [28, 40, 38], [58, 60, 50]],
               [[2, 12, 6], [12, 36, 10], [44, 60, 20]],
               [[0, 0, 0], [0, 0, 0], [0, 0, 0]]] :
VAL caustic.dark  IS [[[38, 46, 40], [14, 30, 42]],
                      [[26, 48, 56], [12, 32, 46]],
               [[34, 24, 10], [26, 24, 18]],
               [[30, 36, 30], [14, 26, 34]],
               [[14, 18, 30], [8, 10, 22]]] :
VAL caustic.light IS [[[60, 63, 54], [24, 44, 54]],
                      [[58, 63, 63], [28, 50, 60]],
               [[63, 52, 24], [44, 42, 28]],
               [[54, 58, 42], [24, 40, 44]],
               [[30, 36, 50], [18, 24, 40]]] :
VAL foam.colours  IS [[63, 63, 63], [44, 58, 63]] :
VAL fish.colours  IS [[63, 54, 8], [60, 34, 4], [6, 6, 12], [63, 63, 40]] :
VAL glitter.dark  IS [[34, 58, 60],
                      [16, 42, 48],
               [44, 50, 44],
               [30, 34, 60],
               [14, 18, 44]] :
VAL glitter.light IS [63, 63, 63] :
--}}}
VAL tints.of.time IS [[64, 64, 64], [64, 62, 52], [38, 47, 56], [30, 34, 40]] :   -- of 64. 1: long ago, 2: today, 3: machine
--{{{  colours of the figures: they have other numbers in the cave
VAL foam       IS [c.foam, c.foam, 40, c.foam, c.foam, c.foam, c.foam, c.foam] :                 -- 2
VAL fish.first IS [c.fish, c.fish, 42, c.fish, c.fish, c.fish, c.fish, c.fish] :                 -- 4
VAL red.first  IS [c.coral, c.coral, 16, c.coral, c.coral, c.coral, c.coral, c.coral] :               -- 8
VAL gate.first IS [c.caustic, c.caustic, 24, c.caustic, c.caustic, c.caustic, c.caustic, c.caustic] :           -- 8, these are solid
VAL gate.edge  IS [c.rock + 24, c.rock + 24, 24, c.foam + 1, c.rock + 24, c.rock + 24, c.rock + 24, c.rock + 24] :
VAL violet.colours  IS [[10, 3, 22], [34, 10, 50], [58, 30, 63]] :
VAL crystal.colours IS [[2, 14, 18], [8, 40, 46], [46, 62, 63]] :
--}}}
--{{{  light in the cave
-- There are 30 lamps nobody can see, 80 pixels from left to right and 67 from top to
-- bottom. Each one has 7 colours of its own, and each pixel belongs to one of the four
-- lamps around it, the nearer the more likely. So the song can light up a wall only by
-- changing colours. 30 are enough, the same lamp is never on the screen twice.
VAL lamp.x      IS 80 :
VAL lamp.y      IS 67 :
VAL lamps.x     IS 6 :
VAL lamps.y     IS 5 :
VAL lamps       IS lamps.x * lamps.y :
VAL c.lamps     IS 46 :
VAL shades      IS 7 :               -- 0: water, then rock from dark to bright
VAL cave.colours IS [[1, 9, 15], [4, 6, 9], [10, 14, 17], [19, 25, 27], [31, 38, 37], [45, 51, 46], [60, 63, 56]] :
--}}}
--{{{  the ground: points on a line, x and y
VAL ground IS [[[0, 112], [120, 130], [210, 185], [340, 245], [480, 330], [600, 396], [760, 398],
                [900, 388], [1010, 400], [1100, 340], [1170, 220], [1200, 120], [1240, 84], [1280, 70]],
               [[0, 300], [130, 350], [250, 392], [330, 330], [410, 226], [470, 290], [560, 402],
                [680, 412], [780, 390], [860, 382], [1140, 385], [1200, 372], [1240, 345], [1280, 330]],
               [[0, 420], [100, 420], [200, 420], [300, 420], [400, 420], [500, 420], [600, 420],
                [700, 420], [800, 420], [900, 420], [1000, 420], [1100, 420], [1200, 420], [1280, 420]],
               [[0, 320], [100, 345], [200, 338], [330, 368], [480, 396], [600, 402], [700, 392],
                [800, 375], [900, 330], [990, 326], [1090, 306], [1160, 274], [1220, 268], [1280, 266]],
               [[0, 262], [60, 262], [138, 262], [142, 330], [418, 330], [422, 372], [646, 372], [756, 306],
                [858, 306], [864, 386], [1036, 386], [1122, 330], [1200, 330], [1280, 330]],
               [[0, 250], [70, 330], [215, 372], [340, 392], [470, 362], [600, 342], [639, 338],
                [640, 250], [710, 330], [855, 372], [980, 392], [1110, 362], [1240, 342], [1280, 338]],
               [[0, 80], [40, 160], [90, 330], [170, 398], [300, 412], [500, 416], [700, 414],
                [900, 416], [1040, 412], [1110, 390], [1170, 300], [1200, 180], [1235, 90], [1280, 70]],
               [[0, 112], [120, 130], [210, 185], [340, 245], [480, 330], [600, 396], [760, 398],
                [900, 388], [1010, 400], [1100, 340], [1170, 220], [1200, 120], [1240, 84], [1280, 70]]] :
VAL pillar.x IS [640, 1015, 640, 640, 640, 640, 640, 640] :        -- a rock that looks out of the water, or an island
VAL cliff.x  IS [1060, 1290, 1290, 1290, 1290, 1290, 0, 1060] :       -- right of it the ground is rock
--}}}
--{{{  the cave: tunnels from x, y to x, y, and how wide on each side
VAL tunnels IS [[60, 80, 235, 90, 31], [235, 90, 255, 230, 29], [255, 230, 85, 325, 28], [85, 325, 330, 380, 28],
                [255, 230, 430, 178, 27], [490, 150, 625, 172, 62], [625, 172, 705, 62, 28], [705, 62, 890, 66, 30],
                [330, 380, 560, 350, 29], [560, 350, 556, 200, 28], [560, 350, 790, 362, 30], [830, 330, 965, 285, 62],
                [965, 285, 1005, 130, 29], [1005, 130, 900, 160, 26], [965, 300, 1130, 385, 30],
                [1005, 130, 1110, 200, 29], [1110, 200, 1300, 215, 34]] :
VAL vents   IS [[190, 80], [410, 360], [690, 355], [905, 330], [1090, 190]] :      -- air comes out of the ground
--}}}
--{{{  the ice: a roof on the water with holes, and what hangs down from it
VAL holes  IS [[40, 150], [400, 448], [716, 790], [838, 886], [1082, 1130]] :      -- from x to x
VAL plates IS [1, 3, 4] :            -- these holes are closed with thin ice
VAL keels  IS [[270, 95, 268], [600, 115, 318], [982, 92, 250]] :     -- middle, half the width, lowest line
VAL loose IS [[[205, 150], [335, 150], [490, 150], [700, 150], [812, 150], [912, 150], [1055, 150], [1150, 150]],
              [[470, 250], [530, 250], [655, 250], [797, 220], [905, 250], [950, 250], [1040, 250], [1150, 215]]] :
                                     -- icicles or stones that fall down: x, and a line inside the roof
--}}}
--{{{  the sunken city
VAL walls IS [[440, 236, 692, 262], [560, 260, 584, 312], [781, 110, 814, 234],        -- from x, y to x, y
              [888, 240, 1064, 264], [968, 262, 990, 324], [1112, 104, 1290, 234]] :
VAL gables IS [[566, 192, 236], [976, 200, 240]] :     -- middle, top and bottom of a roof
VAL columns IS [[186, 262, 0], [236, 226, 1], [286, 226, 1], [336, 248, 0], [386, 286, 0],      -- x, top, 1: not broken
                [458, 262, 1], [500, 262, 1], [542, 262, 1], [606, 262, 1], [644, 262, 1], [678, 262, 1],
                [748, 252, 0], [838, 266, 0],
                [902, 264, 1], [940, 264, 1], [1012, 264, 1], [1050, 264, 1],
                [1100, 270, 0], [1136, 234, 1], [1164, 234, 1], [1226, 234, 1], [1262, 234, 1]] :
VAL ball.at IS [200, 300] :          -- the golden sun
--}}}
--{{{  time travel: rings that lead to the same place in the other time, in both halves
VAL rings IS [[215, 300], [385, 300], [505, 285]] :    -- middle
VAL ring.x IS 15 :                   -- half of its size
VAL ring.y IS 30 :
VAL barriers IS [[960, -60, 432, 20], [455, -60, 432, 18], [1095, 332, 432, 20], [1195, -60, 252, 24], [640, -60, 432, 15]] :
                                     -- rocks: middle, top, bottom, half the width
--}}}
--{{{  the machine: 28 cores, each has links to some of its neighbours
VAL cores.x IS 7 :
VAL cores.y IS 4 :
VAL cores   IS cores.x * cores.y :
VAL core.x0 IS 250 :                 -- the first one, the golden root
VAL core.y0 IS 130 :
VAL core.dx IS 130 :                 -- from one to the next one
VAL core.dy IS 76 :
VAL links IS [[0, 1], [1, 2], [2, 9], [8, 9], [7, 8], [7, 14], [14, 21], [21, 22], [15, 22], [15, 16],
              [16, 23], [23, 24], [17, 24], [10, 17], [3, 10], [3, 4], [4, 11], [11, 18], [18, 25], [25, 26],
              [19, 26], [12, 19], [5, 12], [5, 6], [6, 13], [13, 20], [20, 27],
              [9, 10], [1, 8], [18, 19], [26, 27], [14, 15], [4, 5]] :
-- each core has two colours of its own: its window (solid) and the glow around it
VAL c.window IS c.sand :             -- 28
VAL c.glow   IS c.sky :              -- 26, the last two are the first ones of the weeds
VAL core.colours IS [[[30, 63, 63], [34, 63, 38], [63, 58, 24], [63, 38, 52]],      -- window, for each line
                     [[6, 34, 48], [8, 38, 26], [42, 32, 10], [44, 14, 36]]] :      -- glow
VAL core.asleep  IS [[24, 17, 6], [7, 10, 16]] :     -- window: the root, the others
VAL core.scale   IS [69, 72, 74, 76, 79, 81, 84] :
--}}}
--{{{  currents: left, top, right, bottom, speed to the right and downwards
-- the first one is weaker if the calves are with the dolphin
VAL zones IS 3 :
VAL current IS [[[nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0]],
                [[870, 262, 1165, 400, -340, 0], [730, 290, 870, 390, -110, 0], [470, 172, 760, 226, 130, 0]],
                [[nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0]],
               [[nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0], [500, 296, 700, 400, -90, 0]],
               [[nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0]],
               [[nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0]],
               [[nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0]],
               [[nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0], [nowhere, 0, nowhere, 0, 0, 0]]] :
VAL together IS [100, 94, 88, 12] :  -- percent of the first one with 0 .. 3 calves
--}}}
--{{{  start of the game
VAL start.x IS [330, 110, 75, 95, 80, 720, 150, 330] :
VAL start.y IS [185, 190, 82, 175, 190, 185, 170, 185] :
-- at the beginning of a level somebody throws the dolphin into the water: from x, y with
-- this speed to the right and up. No speed: it is in the water, the cave has no sky
VAL throw IS [[185, 120, 112, 190], [45, 120, 60, 190], [75, 82, 0, 0], [60, 118, 38, 190],
              [45, 120, 62, 190], [675, 120, 60, 190], [70, 36, 90, 10], [185, 120, 112, 190]] :
VAL fish.at IS [[[840, 335], [856, 345], [830, 351], [560, 250], [548, 262], [574, 260], [562, 272],
                 [1000, 200], [1014, 210], [990, 212], [420, 190], [432, 200]],
                [[250, 250], [266, 258], [246, 268], [262, 274], [840, 210], [852, 220], [832, 224],
                 [1190, 200], [nowhere, 0], [nowhere, 0], [nowhere, 0], [nowhere, 0]],
                [[nowhere, 0], [nowhere, 0], [nowhere, 0], [nowhere, 0], [nowhere, 0], [nowhere, 0],
                 [nowhere, 0], [nowhere, 0], [nowhere, 0], [nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[330, 300], [344, 308], [326, 314], [340, 320], [752, 230], [766, 238], [748, 244], [760, 252],
                 [1100, 230], [1112, 238], [nowhere, 0], [nowhere, 0]],
               [[300, 200], [314, 208], [296, 214], [310, 222], [620, 290], [634, 298], [616, 304],
                 [1010, 180], [1024, 188], [1006, 194], [nowhere, 0], [nowhere, 0]],
               [[120, 230], [134, 238], [116, 244], [130, 252], [300, 250], [314, 258], [296, 264], [310, 272],
                 [560, 240], [574, 248], [556, 254], [570, 262]],
               [[130, 230], [144, 238], [126, 244], [140, 252], [1100, 200], [1114, 208], [1096, 214], [1110, 222],
                 [nowhere, 0], [nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[840, 335], [856, 345], [830, 351], [420, 200], [408, 212], [434, 210], [422, 222],
                 [1000, 200], [1014, 210], [990, 212], [560, 250], [574, 262]]] :
--}}}
--{{{  the puzzle: the gate in the cave hums a song, three shells know its notes
VAL gate.x     IS [1184, nowhere, 1184, 1184, 1184, 1184, nowhere, nowhere] :      -- its left side
VAL gate.from  IS [285, 0, 212, 230, 280, 300, 0, 0] :     -- there is water in this line
VAL exit.x     IS 1236 :             -- the end of the level
VAL shell.at   IS [[[306, 150], [700, 350], [880, 150]],     -- on the first ground below this place
                   [[nowhere, 0], [nowhere, 0], [nowhere, 0]],
                   [[85, 320], [868, 62], [1118, 370]],
               [[nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[600, 340], [838, 280], [1010, 340]],
               [[105, 250], [290, 300], [585, 280]],
               [[nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[nowhere, 0], [nowhere, 0], [nowhere, 0]]] :
VAL shell.colour IS [[c.coral + 8, c.cloud, c.coral],        -- gold, white, red
                     [c.coral + 8, c.cloud, c.coral], [24, 24, 24],
                         [c.cloud, c.cloud, c.cloud],
                     [c.coral + 8, c.coral + 8, c.coral + 8],
                     [c.coral + 8, c.coral + 8, c.coral + 8],
                     [c.coral + 8, c.coral + 8, c.coral + 8],
                     [c.coral + 8, c.cloud, c.coral]] :
VAL shell.note IS [72, 76, 81] :
VAL song       IS [1, 2, 0] :        -- numbers of the shells
--}}}
--{{{  jellyfish: middle, and how far they go up and down
VAL jelly.at IS [[[735, 300, 40], [1030, 290, 46], [520, 220, 34], [950, 180, 24]],
                 [[230, 330, 30], [640, 330, 50], [805, 300, 60], [1195, 260, 50]],
                 [[250, 160, 40], [560, 280, 44], [985, 215, 40], [705, 100, 22]],
               [[180, 262, 40], [462, 270, 60], [770, 300, 40], [1010, 284, 22]],
               [[420, 270, 50], [760, 200, 34], [866, 330, 34], [1090, 280, 34]],
               [[160, 270, 34], [345, 230, 40], [545, 210, 26], [nowhere, 0, 0]],
               [[445, 250, 90], [705, 170, 80], [835, 330, 60], [1030, 250, 100]],
               [[nowhere, 0, 0], [nowhere, 0, 0], [nowhere, 0, 0], [nowhere, 0, 0]]] :
--}}}
--{{{  the open sea: three calves that got lost, and sharks
VAL calf.at  IS [[[nowhere, 0], [nowhere, 0], [nowhere, 0]],
                 [[262, 365], [592, 386], [815, 178]],
                 [[nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[nowhere, 0], [nowhere, 0], [nowhere, 0]],
               [[290, 205], [270, 190], [300, 225]]] :
VAL shark.at IS [[[nowhere, 0], [nowhere, 0]],
                 [[560, 300], [760, 335]],
                 [[560, 150], [900, 300]],
               [[800, 320], [nowhere, 0]],
               [[540, 200], [nowhere, 0]],
               [[270, 210], [nowhere, 0]],
               [[620, 250], [900, 170]],
               [[nowhere, 0], [nowhere, 0]]] :
--}}}
--{{{  what is written on the screen: A .. Z, 0 .. 9, + - . = ?
VAL text.size IS 36 :
VAL texts IS ["ENTER SINGS. SING TO EVERYTHING.    ",
              "THE GATE HUMS A SONG.               ",
              "WRONG NOTE. LOOK AT THE LAMPS.      ",
              "THE GATE OPENS. THE SEA GOES SILENT.",
              "YOU NEED AIR.                       ",
              "DOLPHINS BREATHE AIR. TRY AGAIN.    ",
              "SOMETHING TOOK THE VOICE OF THE SEA.",
              "FOLLOW IT INTO THE OPEN SEA...      ",
              "THREE CALVES ARE LOST. SING TO THEM.",
              "ONE IS BEHIND THE FIRST MOUNTAIN.   ",
              "ONE IS DOWN IN THE DARK VALLEY.     ",
              "ONE PLAYS IN FRONT OF THE ISLAND.   ",
              "TOGETHER WE ARE STRONG. EAST NOW.   ",
              "ALONE THE CURRENT IS TOO STRONG.    ",
              "THE WATER GETS COLDER AND COLDER.   ",
              "THE ICE COMES LATER. BACK HOME...   ",
              "THREE SHELLS IN THE BAY KNOW IT.    ",
              "ITS LAMPS SHOW WHO SINGS FIRST.     ",
              "RIGHT. TWO MORE NOTES.              ",
              "RIGHT. ONE MORE NOTE.               ",
              "THIS SHELL SINGS. ARE THERE MORE?   ",
              "THE CALVES WAIT. THE CAVE IS DARK.  ",
              "YOUR SONG BRINGS LIGHT.             ",
              "SING TO SEE. WAKE THREE CRYSTALS.   ",
              "THE GATE SLEEPS. CRYSTALS WAKE IT.  ",
              "ONE CRYSTAL SHINES. TWO TO GO.      ",
              "TWO CRYSTALS SHINE. ONE TO GO.      ",
              "ALL THREE SHINE. THE GATE OPENS.    ",
              "ICE ABOVE. LOOK FOR HOLES TO BREATHE",
              "ONLY THE HOLES GIVE YOU AIR.        ",
              "THIN ICE. RAM IT AT FULL SPEED.     ",
              "LIGHT FALLS IN. TWO MORE HOLES.     ",
              "MORE LIGHT. ONE MORE HOLE.          ",
              "THE LIGHT MELTS THE WALL OF ICE.    ",
              "A WALL OF ICE. ONLY LIGHT MELTS IT. ",
              "BREAK THE THIN ICE IN THREE PLACES. ",
              "SOMETHING OLD SLEEPS BEHIND THE ICE.",
              "THAT STORY COMES LATER. BACK HOME...",
              "A CITY. IT IS OLDER THAN THE SONGS. ",
              "A GOLDEN SUN. PLAY WITH IT. SING.   ",
              "IT FOLLOWS YOUR SONG FOR A WHILE.   ",
              "A FIRE WAKES. TWO MORE BOWLS.       ",
              "TWO FIRES BURN. ONE MORE BOWL.      ",
              "THE SUN IS BACK. THE DOOR OPENS.    ",
              "A DOOR OF BRONZE. IT WAITS FOR FIRE.",
              "BRING THE SUN TO THE THREE BOWLS.   ",
              "WHO BUILT ALL THIS? ONLY TIME KNOWS.",
              "TIME IS A SEA TOO. FIND THE RINGS.  ",
              "THE SEA IS EMPTY. WHERE IS EVERYONE?",
              "LONG AGO. THE SEA IS FULL OF LIFE.  ",
              "SING TO THE THREE LITTLE SPROUTS.   ",
              "TODAY AGAIN. WHAT HAS CHANGED?      ",
              "IT WILL GROW. TWO MORE SPROUTS.     ",
              "TWO WILL GROW. ONE MORE SPROUT.     ",
              "A FOREST HAS GROWN. THE DOOR OPENS. ",
              "A DOOR. IT WAITS FOR THE FOREST.    ",
              "THE FOREST REMEMBERS A MACHINE.     ",
              "28 CORES. THEY WERE THE SEAS VOICE. ",
              "SILENCE. SING TO THE GOLDEN ROOT.   ",
              "IT IS AWAKE. FOLLOW ITS LINKS.      ",
              "NO LINK YET. WAKE A NEIGHBOUR FIRST.",
              "SEVEN CORES HUM. HEAR THE MUSIC?    ",
              "14 CORES. THE SEA GETS BRIGHTER.    ",
              "21 CORES. NEARLY THE WHOLE SONG.    ",
              "SHADOWS PUT CORES TO SLEEP. SING.   ",
              "THE SHADOW IS GONE.                 ",
              "ALL 28 CORES ARE AWAKE.             ",
              "THE SEA HAS ITS VOICE BACK.         ",
              "THE SILENCE IS OVER. LET US GO HOME.",
              "THE CALVES ARE WAITING IN THE BAY.  ",
              "EVERY END IS A NEW TIDE.            ",
              "BACK TO THE WARM BAY...             ",
              "TRANSPUTER DOLPHIN                  ",
              "AN IDEA BY STEFAN                   ",
              "MADE BY STEFAN AND CLAUDE           ",
              "WRITTEN IN OCCAM 2                  ",
              "FOR 28 TRANSPUTERS IN ONE BOX       ",
              "THEY PAINTED ALL THESE SEAS.        ",
              "YOU SANG TO THEM. THEY WOKE UP.     ",
              "NO SHARK WAS HARMED.                ",
              "THE CALVES SAY HELLO.               ",
              "THANK YOU FOR SINGING.              ",
              "THE END                             ",
              "NOW THE SEA IS YOURS. SWIM.         "] :
VAL t.start  IS 0 :
VAL t.gate   IS 1 :
VAL t.wrong  IS 2 :
VAL t.open   IS 3 :
VAL t.air    IS 4 :
VAL t.again  IS 5 :
VAL t.end    IS 6 :
VAL t.next   IS 7 :
VAL t.lost   IS 8 :
VAL t.calf   IS 9 :
VAL t.calf2  IS 10 :
VAL t.calf3  IS 11 :
VAL t.all    IS 12 :
VAL t.strong IS 13 :
VAL t.cold   IS 14 :
VAL t.soon   IS 15 :
VAL t.shell  IS 16 :
VAL t.order  IS 17 :
VAL t.right1 IS 18 :
VAL t.right2 IS 19 :
VAL t.first  IS 20 :
VAL t.dark   IS 21 :
VAL t.see    IS 22 :
VAL t.wake   IS 23 :
VAL t.sleep  IS 24 :
VAL t.one    IS 25 :
VAL t.two    IS 26 :
VAL t.bright IS 27 :
VAL t.holes  IS 28 :
VAL t.only   IS 29 :
VAL t.ram    IS 30 :
VAL t.crack1 IS 31 :
VAL t.crack2 IS 32 :
VAL t.melt   IS 33 :
VAL t.wall   IS 34 :
VAL t.thin   IS 35 :
VAL t.old    IS 36 :
VAL t.later  IS 37 :
VAL t.city   IS 38 :
VAL t.sun    IS 39 :
VAL t.push   IS 40 :
VAL t.fire1  IS 41 :
VAL t.fire2  IS 42 :
VAL t.fire3  IS 43 :
VAL t.door   IS 44 :
VAL t.bowls  IS 45 :
VAL t.who    IS 46 :
VAL t.river   IS 47 :
VAL t.silent  IS 48 :
VAL t.ago     IS 49 :
VAL t.sprout  IS 50 :
VAL t.today   IS 51 :
VAL t.grow1   IS 52 :
VAL t.grow2   IS 53 :
VAL t.grow3   IS 54 :
VAL t.waits   IS 55 :
VAL t.machine IS 56 :
VAL t.old28   IS 57 :
VAL t.root    IS 58 :
VAL t.links   IS 59 :
VAL t.none    IS 60 :
VAL t.seven   IS 61 :
VAL t.half    IS 62 :
VAL t.three   IS 63 :
VAL t.shade   IS 64 :
VAL t.gone    IS 65 :
VAL t.all28   IS 66 :
VAL t.voice   IS 67 :
VAL t.over    IS 68 :
VAL t.friends IS 69 :
VAL t.tide    IS 70 :
VAL t.bay     IS 71 :
VAL t.credits IS 72 :
VAL t.c1      IS 73 :
VAL t.c2      IS 74 :
VAL t.c3      IS 75 :
VAL t.c4      IS 76 :
VAL t.c5      IS 77 :
VAL t.c6      IS 78 :
VAL t.c7      IS 79 :
VAL t.c8      IS 80 :
VAL t.c9      IS 81 :
VAL t.fin     IS 82 :
VAL t.free    IS 83 :
VAL credits    IS [t.c1, t.c2, t.c3, t.c4, t.c5, t.c6, t.c7, t.c8, t.c9, t.fin, t.free] :
VAL first.text IS [t.start, t.lost, t.wake, t.holes, t.sun, t.silent, t.root, t.credits] :
VAL cards      IS [[t.tide, t.bay], [t.end, t.next], [t.dark, t.see], [t.cold, t.only], [t.old, t.city], [t.who, t.river],
                [t.machine, t.old28], [t.over, t.friends]] :     -- while the level is painted
--}}}
--{{{  music: a chord for each bar, 8 steps with a bell. 0: nothing
VAL chords IS [[[45, 57, 64], [41, 57, 60], [48, 55, 64], [43, 55, 62],
               [45, 57, 64], [41, 53, 60], [38, 57, 62], [40, 56, 59]],
               [[38, 57, 65], [38, 57, 64], [46, 58, 65], [46, 58, 62],
                [43, 58, 62], [43, 57, 62], [45, 57, 64], [45, 55, 61]],
               [[33, 45, 52], [33, 45, 51], [33, 45, 52], [34, 46, 53],
                [33, 45, 52], [33, 45, 51], [31, 43, 50], [32, 44, 51]],
               [[40, 52, 59], [40, 54, 61], [48, 55, 64], [47, 54, 62],
                [45, 52, 60], [43, 55, 62], [48, 52, 59], [47, 54, 63]],
               [[38, 50, 57], [38, 50, 57], [36, 48, 55], [38, 50, 57],
                [41, 53, 60], [36, 48, 55], [43, 50, 58], [45, 52, 57]],
               [[40, 52, 56], [42, 54, 58], [44, 56, 60], [42, 54, 58],
                [40, 52, 56], [38, 50, 54], [36, 48, 52], [38, 50, 54]],
               [[45, 57, 64], [41, 57, 60], [48, 55, 64], [43, 55, 62],
                [45, 57, 64], [41, 53, 60], [38, 57, 62], [40, 56, 59]],
               [[45, 57, 64], [41, 57, 60], [48, 55, 64], [43, 55, 62],
                [45, 57, 64], [41, 53, 60], [38, 57, 62], [40, 56, 59]]] :
VAL bells IS [[[76, 0, 0, 72, 0, 0, 0, 0], [0, 0, 77, 0, 76, 0, 0, 0],
              [79, 0, 0, 0, 0, 76, 0, 0], [0, 0, 74, 0, 0, 0, 71, 0],
              [72, 0, 0, 76, 0, 0, 81, 0], [0, 0, 0, 0, 84, 0, 0, 0],
              [81, 0, 0, 77, 0, 0, 74, 0], [0, 0, 80, 0, 0, 0, 0, 0]],
              [[74, 0, 69, 0, 77, 0, 76, 0], [0, 0, 69, 0, 72, 0, 0, 0],
               [74, 0, 70, 0, 77, 0, 81, 0], [0, 0, 77, 0, 74, 0, 0, 0],
               [79, 0, 74, 0, 70, 0, 74, 0], [0, 0, 69, 0, 74, 0, 0, 0],
               [76, 0, 72, 0, 81, 0, 79, 0], [0, 0, 73, 0, 76, 0, 0, 0]],
              [[0, 0, 0, 93, 0, 0, 0, 0], [0, 88, 0, 0, 0, 0, 0, 0],       -- drops of water
               [0, 0, 0, 0, 0, 95, 0, 94], [0, 0, 0, 0, 0, 0, 0, 0],
               [0, 0, 91, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 93, 92],
               [0, 0, 0, 0, 87, 0, 0, 0], [0, 96, 0, 0, 0, 0, 0, 0]],
               [[95, 0, 88, 0, 90, 0, 0, 0], [0, 0, 97, 0, 0, 0, 90, 0],
               [91, 0, 88, 0, 95, 0, 0, 0], [0, 0, 90, 0, 86, 0, 0, 0],
               [88, 0, 84, 0, 91, 0, 100, 0], [0, 0, 98, 0, 0, 0, 95, 0],
               [95, 0, 91, 0, 88, 0, 0, 0], [0, 0, 87, 0, 0, 0, 90, 0]],
               [[74, 0, 69, 70, 69, 0, 62, 0], [65, 0, 67, 0, 69, 0, 0, 0],
               [72, 0, 67, 69, 67, 0, 60, 0], [62, 0, 65, 64, 62, 0, 0, 0],
               [77, 0, 72, 0, 74, 72, 69, 0], [67, 0, 70, 69, 67, 0, 64, 0],
               [70, 0, 74, 0, 79, 77, 74, 0], [76, 0, 73, 0, 69, 0, 0, 0]],
               [[76, 0, 80, 0, 84, 0, 88, 0], [90, 0, 0, 86, 0, 82, 0, 0],
               [80, 0, 84, 0, 88, 0, 92, 0], [94, 0, 0, 90, 0, 86, 0, 0],
               [88, 0, 84, 0, 80, 0, 76, 0], [74, 0, 0, 78, 0, 82, 0, 0],
               [84, 0, 80, 0, 76, 0, 72, 0], [74, 0, 0, 78, 0, 0, 86, 0]],
               [[76, 72, 69, 72, 76, 0, 81, 0], [77, 0, 76, 72, 69, 0, 72, 0],
               [79, 76, 72, 76, 79, 0, 76, 0], [74, 71, 67, 71, 74, 0, 79, 0],
               [72, 69, 72, 76, 81, 0, 84, 83], [81, 77, 74, 77, 84, 0, 81, 0],
               [81, 77, 74, 69, 74, 77, 81, 0], [80, 76, 71, 76, 80, 83, 88, 0]],
               [[76, 72, 69, 72, 76, 0, 81, 0], [77, 0, 76, 72, 69, 0, 72, 0],
               [79, 76, 72, 76, 79, 0, 76, 0], [74, 71, 67, 71, 74, 0, 79, 0],
               [72, 69, 72, 76, 81, 0, 84, 83], [81, 77, 74, 77, 84, 0, 81, 0],
               [81, 77, 74, 69, 74, 77, 81, 0], [80, 76, 71, 76, 80, 83, 88, 0]]] :
--}}}
