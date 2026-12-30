-- ITEMS.INC - the menus of MENU.C, in the form of the other programs: one list, and a list
-- for each group

--{{{  what a line does
VAL o.none         IS 0 :
VAL o.text         IS 1 :
VAL o.exitmenu     IS 2 :            -- from here on it can be chosen
VAL o.exitdos      IS 3 :
VAL o.mainmenu     IS 4 :
VAL o.views        IS 5 :
VAL o.scenery      IS 6 :
VAL o.winds        IS 7 :
VAL o.settings     IS 8 :
VAL o.files        IS 9 :
VAL o.help         IS 10 :
VAL o.about        IS 11 :
VAL o.more         IS 12 :           -- the next files
VAL o.verycomplex  IS 13 :           -- from here on they have a box
VAL o.complex      IS 14 :
VAL o.sparse       IS 15 :
VAL o.verysparse   IS 16 :
VAL o.dynamic      IS 17 :
VAL o.frontview    IS 18 :
VAL o.leftview     IS 19 :
VAL o.rightview    IS 20 :
VAL o.backview     IS 21 :
VAL o.towerview    IS 22 :
VAL o.spotview     IS 23 :
VAL o.easycontrol  IS 24 :
VAL o.autopilot    IS 25 :
VAL o.landme       IS 26 :
VAL o.collision    IS 27 :
VAL o.nowinds      IS 28 :
VAL o.lightwinds   IS 29 :
VAL o.strongwinds  IS 30 :
VAL o.cockpit      IS 31 :
VAL o.grounddots   IS 32 :
VAL o.clouds       IS 33 :
VAL o.adlibsound   IS 34 :
VAL o.file IS 100 :                  -- + number of the file
--}}}
VAL main.menu     IS 0 :
VAL views.menu    IS 1 :
VAL scenery.menu  IS 2 :
VAL winds.menu    IS 3 :
VAL settings.menu IS 4 :
VAL help.menu     IS 5 :
VAL about.menu    IS 6 :
VAL files.menu    IS 7 :            -- its lines are the files
VAL menu.first IS [0, 10, 17, 25, 29, 34, 46, 57] :
VAL menu.title IS ["IKARUS               ",
                   "VIEW                 ",
                   "SCENERY              ",
                   "WINDS                ",
                   "SETTINGS             ",
                   "HELP                 ",
                   "ABOUT                "] :
--{{{  key (letter, or 300 + scan code), what it does
VAL menu.items IS
  [[27, o.exitmenu],
   [65, o.autopilot],
   [76, o.landme],
   [0, o.views],
   [0, o.scenery],
   [0, o.winds],
   [0, o.settings],
   [70, o.files],
   [359, o.help],
   [345, o.exitdos],
   [372, o.frontview],
   [375, o.leftview],
   [377, o.rightview],
   [380, o.backview],
   [84, o.towerview],
   [83, o.spotview],
   [0, o.mainmenu],
   [404, o.verycomplex],
   [405, o.complex],
   [406, o.sparse],
   [407, o.verysparse],
   [408, o.dynamic],
   [409, o.grounddots],
   [410, o.clouds],
   [0, o.mainmenu],
   [0, o.nowinds],
   [0, o.lightwinds],
   [0, o.strongwinds],
   [0, o.mainmenu],
   [0, o.easycontrol],
   [0, o.collision],
   [9, o.cockpit],
   [403, o.adlibsound],
   [0, o.mainmenu],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.about],
   [0, o.mainmenu],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.text],
   [0, o.mainmenu]] :
--}}}
--{{{  texts. With the key they have 21 letters, those of o.text up to 24
VAL menu.text IS
  ["BACK TO FLIGHT    ESC   ",
   "AUTOPILOT           A   ",
   "LAND ME             L   ",
   "VIEW                >   ",
   "SCENERY             >   ",
   "WINDS               >   ",
   "SETTINGS            >   ",
   "LOAD SCENERY      F >   ",
   "HELP             F1 >   ",
   "QUIT            ALT X   ",
   "COCKPIT            UP   ",
   "LEFT             LEFT   ",
   "RIGHT           RIGHT   ",
   "BACK             DOWN   ",
   "TOWER               T   ",
   "SPOT                S   ",
   "MENU              ESC   ",
   "VERY COMPLEX   ALT F1   ",
   "COMPLEX        ALT F2   ",
   "SPARSE         ALT F3   ",
   "VERY SPARSE    ALT F4   ",
   "MOVING OBJECTS ALT F5   ",
   "DOTS           ALT F6   ",
   "CLOUDS         ALT F7   ",
   "MENU              ESC   ",
   "STILL                   ",
   "LIGHT                   ",
   "STRONG                  ",
   "MENU              ESC   ",
   "EASY CONTROL            ",
   "COLLISION               ",
   "COCKPIT           TAB   ",
   "SOUND        CTRL F10   ",
   "MENU              ESC   ",
   "MOUSE          DIRECTION",
   "LEFT BUTTON   POWER DOWN",
   "RIGHT BUTTON    POWER UP",
   "BOTH BUTTONS        MENU",
   "ARROWS T S          VIEW",
   "TAB              COCKPIT",
   "A              AUTOPILOT",
   "L                LAND ME",
   "F           LOAD SCENERY",
   "ESC 5 TIMES          END",
   "ABOUT               >   ",
   "MENU              ESC   ",
   "HELICOPTER SIMULATOR    ",
   "WRITTEN BY STEFAN NAEF  ",
   "FOR THE IBM COMPETITION ",
   "IN 1995                 ",
   "VERSION 2.1B            ",
   "ON TRANSPUTERS          ",
   "IN OCCAM 2              ",
   "COPYRIGHT 1994          ",
   "BY PRISCUS SOFTART      ",
   "ZURICH                  ",
   "MENU              ESC   "] :
--}}}
