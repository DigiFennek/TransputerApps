# The Abbey

A climbing game in the spirit of the great ones from 1989. A novice explores an abbey at
night. Written in occam 2 for the TransputerBox, with its own code, figure, levels and music.

![The Abbey](ABBEY.PNG)

(Picture from the simulated network the program was developed with.)

## Start

    cd BIN
    iserver /sb abbey.btl

| Key                             | Action                                           |
|---------------------------------|--------------------------------------------------|
| Left, right                     | run, the other way: turn                         |
| Shift or Ctrl with left, right  | a careful step, stops at an edge, safe on spikes |
| Up                              | climb up, or hop. At the bright door: go out     |
| Up with left, right             | jump, farther when running                       |
| Down                            | climb down at an edge, let go, duck              |
| Enter, Space                    | after an accident: try again                     |
| **With a guard:** Enter, Shift  | strike                                           |
| Up                              | hold the sword up against his strike             |
| Left, right                     | a step forward or back                           |
| Down                            | put the sword away, Enter: draw it again         |
| N, B                            | next level, level before                         |
| L, R                            | level from the start, back to the last room      |
| T, M                            | pictures per second, sound on and off            |
| Q                               | menu with End, Q again: end                      |
| ESC                             | menu and pause, again: back. The mouse works too |
| D                               | show how it goes: the novice plays by himself    |
| ESC five times                  | ends the game at once                            |

- If a jump is a bit too short, the hands get hold of the edge: keep the arrow, Up or Shift
  pressed.
- **Loose floors** have cracks. They fall a moment after you step on them, or if you hop
  below them.
- **Spikes** come out when you are near. Jump over them or walk with careful steps.
- **Plates** open gates for seven seconds. If a loose floor falls on a plate, its gate stays
  open: hop below the loose floor and get out of the way.
- **Guards** wake up when you come near on the same floor, then the novice draws his sword by
  himself. A guard lifts his arm before he strikes: that is the moment for Up. After that he
  staggers and you can strike. His hearts are at the right side. A beaten guard gives you
  one heart back and stays beaten, also if you have to try again. A loose floor on his head
  helps too.
- Falling one floor is nothing, two floors cost a heart, three are the end. After an accident
  it goes on where you last stood still in a new room, with everything in the level as at the
  start. The menu also has the level from the start, and the next one if you are stuck.

- **Show how it goes** plays the whole level, fights included. Any key for the novice stops it
  and you go on from there. At the exit the level begins again, now for you.

## Levels

Twelve, from the cellar up to the bell tower. A program with the same rules as the game has
solved each of them, also from every place where it can go on after an accident.

They are in `BIN\ABBEY.LVL`, one character for each tile. Change them with any editor and
start the game again, there is nothing to build. The file explains the characters.

`BIN\ABBEY.WAY` has the ways for "Show how it goes", found by a program on a PC. A way only fits
the level it was made for, so a changed or new level has none and the game says so. The order
and the names of the levels do not matter.

## Music

`BIN\ABBEY.MID`, channels 1 to 3 are the pad and 4 is the voice. Any other .MID file with this name
plays as well, without it there are only the noises.

## Needs

- DOSBox with `machine=svga_s3`: the game uses its screen mode #150 (320 x 200, 256 colours).
- A root with 1 MB and at least one worker.

## Build

Needs the occam 2 toolset (IMS D7205), a `make` and `TBLIB` with `TBEXIT.INC` next to `ABBEY`.
The compiler needs 4 MB of memory for `ROOT.OCC`, 2 MB are not enough
(with the emulator T4: `-sm 22`). `BUILD` creates `BIN\ABBEY.BTL` and `BIN\ABBEY.RSC`, `CLEAN` deletes the intermediate files.

## How it works

- **Novice:** 388 poses. `JOINTS.INC` only says where 14 joints are, the workers paint body
  and clothes around them at the start.
- **Movements:** `MOVES.INC` is a table: pose, steps forward, steps up, 30 times per second.
  All ways are whole pixels, so a jump always has the same length.
- **Guards:** the same poses in other colours. `FIGHT.INC` has the rules of fencing, the root
  only draws the two swords as lines.
- **Show how it goes:** `ABBEY.WAY` only has the keys for each tick, 2 KB for all levels. The
  rules use whole numbers only, so the same keys always lead to the same end.
- **Scarf:** seven points on a string, calculated for each picture.
- **Rooms:** the workers paint every stone from the characters, and all rooms ahead. A new
  room only has to come over the links.
- **Torches:** each stone has eight steps from cold to warm light. The light flickers only by
  changing colours, without sending a pixel.
- **Screen:** three pages in the video memory. Only parts of lines that have changed are sent.
