# Chipman

A chip on little legs eats data packets in a temple full of columns. Written in
occam 2 for the TransputerBox.

![Chipman](CHIPMAN.PNG)

(Picture from the simulated network the program was developed with.)

**Step 3:** the whole pack is awake. You have three lives.

| Bug    | Character                                                          |
|--------|--------------------------------------------------------------------|
| red    | hunter: always takes the shortest way to you                       |
| violet | fox: runs to a place in front of you to cut off your way            |
| yellow | coward: hunts you, but loses its courage when it gets close         |
| green  | stray: often goes just anywhere                                    |

There are two bugs in the first temple, three in the second, four in the third, then
one more in every second temple, up to eight.

A **quartz** overclocks the chip for 7 seconds, in later temples for less. It runs
faster, all bugs get scared and turn blue: catch them for 200, 400, 800 and 1600 points.
When they flicker white, the time is nearly over. A bug that was caught comes back out
of the nest, and it is not scared any more.

## Start

    cd BIN
    iserver /sb chipman.btl

| Key                      | Action                       |
|--------------------------|------------------------------|
| Cursor keys or W A S D   | move                         |
| T                        | show pictures per second     |
| M                        | sound on and off             |
| ESC                      | menu and pause, again: go on |

ESC five times within five seconds quits at once, as in all programs, see `TBESC.INC`.

After GAME OVER a direction key starts a new game. A direction can be chosen before the crossing, the chip remembers it. A tunnel
connects the left and the right side.

## Build

Needs the occam 2 toolset (IMS D7205), a `make` and the directory `TBLIB` next to
`CHIPMAN`. `BUILD` creates `BIN\CHIPMAN.BTL` and `BIN\CHIPMAN.RSC`, `CLEAN` deletes the intermediate files in `SRC`.

## How it works

- **Network:** only the root is booted by `iserver`. It explores the network and loads
  `CHIPMAN.RSC` into all transputers it finds, see `TBLIB`. The number and the wiring do
  not matter, 2 are enough, but then the first temple takes minutes.
- **Temple:** the root invents a new temple for each level. Left and right are
  the same, every place can be reached and there are no dead ends.
- **Picture:** all other transputers trace rays through the temple, four for each pixel,
  with shadows. With 27 of them, each one calculates every 27th line. The lines appear on the
  screen as they get ready.
- **Next temple:** while you play, the transputers already build the temple of the
  next level at low priority. The lines wait in the root until they are needed.
- **Bugs:** each bug has its own transputer, if there are enough of them. Whenever a bug heads for a cell, the root
  asks which way it wants to take there. The transputer lets the distance to its
  goal spread through the temple like water and takes the shortest way, or the longest
  one when it runs away. A bug only turns round when it gets scared.
- **Movement:** only the pixels around the figures that moved are sent to the PC. The
  packets for `iserver` are sent without waiting for the replies.

- **Sound:** an AdLib card (OPL2, port 388) plays `BIN\CHIPMAN.MID`, and only its
  arpeggio while the first temple is built: melody and echo join in when you start. A register is
  only sent when its value changes, at most 10 of them with each picture. The clock
  tells how far the music is, so it keeps its speed when the pictures get slower. Without a
  card the game is silent.
- **Your own music:** put another `CHIPMAN.MID` into `BIN`, there is nothing to build. Channels 1
  and 2 (melody and echo) wait until you start to play, then 3 (bass), 4 (arpeggio) and 10 (drums)
  join them. Four voices at once, the rest of the card is for the noises.

## Files in SRC

| File                      | Content                                     |
|---------------------------|---------------------------------------------|
| `CHIPMAN.PGM`             | only the root                               |
| `ROOT.OCC`                | the root: loads the others, then the game   |
| `COLLECT.INC`             | takes lines and decisions from the tree     |
| `GAME.INC`                | the game                                    |
| `MAZE.INC`                | invents a temple                            |
| `MENU.INC`                | ESC: menu and pause                         |
| `MUSIC.INC`               | music and noises, uses `TBMIDI.INC`         |
| `PAINTER.INC`             | figures and text                            |
| `PICTURES.INC`            | figures and their colours                   |
| `ISERVER.INC`             | VGA and keyboard through `iserver`          |
| `WORKER.OCC`              | runs in all the others                      |
| `TEMPLE.INC`              | ray tracer                                  |
| `BRAIN.INC`               | how a bug thinks                            |
| `PALETTE.INC`             | colours of the temple                       |
| `PROTOCOL.INC`            | common definitions and protocols            |

All transputers but the root have to be T8 with at least 128 KB, the root needs 1 MB.
