# ZOO

Every animal in this zoo is a real transputer of your box. It feels hunger, heat and boredom,
decides what to do next, and paints itself. You are the keeper.

![Zoo](ZOO.PNG)

## Start

    cd bin
    iserver /sb zoo.btl

It needs the VESA mode 640 x 480 with 256 colours, a root with 1 MB and at least one T8 with 128 KB.
A mouse is needed to play. Without one, press D and watch.

## How to play

Choose a tool, then click into a pen. The bubble shows what the animal wants.

| Key | Tool | Costs | What for |
|---|---|---|---|
| 1 | biscuit with 8 bits | 2 | hunger. A transputer with a small memory is hungry sooner |
| 2 | cold water | 1 | heat. A fast clock gets hot sooner |
| 3 | ball | 1 | boredom |
| 4 | broom | 0 | what goes in comes out |
| 5 | whistle | 0 | calls visitors home, and also the animal that lives in this pen |

- **Visitors** are PCs, of course. They pay 5 bits for a happy animal, and nothing for a sad one.
- **Crates** are for sale: click on one, and the transputer inside moves in. Each one costs
  8 bits more than the one before.
- **Error flag:** an animal that is hungry or hot for too long halts, with smoke and a red LED. Any
  tool makes a reset, for 10 bits. Nobody dies.
- **Boredom:** a bored animal walks through a golden gate to its neighbour. The gates are real wires.
- **Goal:** all pens open, and four stars in the evening.

| Key | |
|---|---|
| ESC | menu and pause. Five times: the end |
| D | auto keeper, the zoo runs itself |
| H | help |
| S | noises on or off |
| M | music on or off |
| T | pictures per second |

## How it works

The root sits in the hut and knows very little: it has the plan, the money and the visitors.
With each picture it says "so many milliseconds are over" to all others.

Each worker then lives these milliseconds. It moves its animal, paints the whole pen in its own
memory, compares it with what the PC already shows and sends only the rectangle that is
different, with a short report. Who is not ready yet is not asked again. So a slow link makes the
animals less smooth, but never slower.

An animal is a record of 23 words. When it goes through a gate, its transputer forgets it, and
the next one goes on with it. So the animal has really moved to another processor. The record
travels over the root, not directly through the gate: the links are used by the tree of the program.

An animal is a list of about 20 to 30 sausages (`ANIMALS.INC`). `PAINT.INC` turns the parts of the body around
their joints and paints them. Each of the 16 colours has 16 shades, so soft edges and shadows only
count down the shade. In the evening nothing is painted again: only the palette gets dark.

The plan comes from NETMAP: the root looks for a grid in which as many transputers as possible are
beside their real neighbours. Up to 28 get a pen.

## Numbers to play with

`SRC\KEEPER.INC`, at the top: length of a day, bits at the start, prices.
`SRC\LIFE.INC`, PROC feel: how fast hunger, heat and boredom grow.
`BIN\ZOO.MID`: the music, nothing to build for that one. Channels 1 to 3 play by day, 4 and 5 at night.
Then `BUILD`. The directory TBLIB has to be next to ZOO.
