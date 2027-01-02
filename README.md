# TransputerBox for Curious People

Thirteen programs and a library for a box full of transputers. This page explains what is in
here and how it works. You do not have to know what a transputer is. By the end you will.

![Flight](FLIGHT/FLIGHT.PNG)

(The pictures come from the simulated network the programs were developed with.)

1. [What is this thing?](#1-what-is-this-thing)
2. [Start something, right now](#2-start-something-right-now)
3. [What is in the box?](#3-what-is-in-the-box)
4. [How it works](#4-how-it-works)
   - [The worm](#the-worm)
   - [How a picture is divided](#how-a-picture-is-divided)
   - [Three pictures at the same time](#three-pictures-at-the-same-time)
   - [The straw to the PC](#the-straw-to-the-pc)
   - [Things that move without moving](#things-that-move-without-moving)
   - [Chess, or why sharing is hard](#chess-or-why-sharing-is-hard)
   - [A language model in 128 KB pieces](#a-language-model-in-128-kb-pieces)
   - [Small wonders](#small-wonders)
5. [TBLIB, the toolbox](#5-tblib-the-toolbox)
6. [Build it yourself](#6-build-it-yourself)
7. [Who made this?](#7-who-made-this)
8. [License](#8-license)

## 1. What is this thing?

A **transputer** is a processor from the 1980s, made by INMOS in Bristol. It had an idea that
was far ahead of its time: if one is too slow, take more of them. So each one has four
**links**, wires to talk to other transputers. Plug them together like toy bricks and you have
a parallel computer.

The **TransputerBox** is such a computer, built by Stefan: 28 transputers of the types T800
and T805 at 20 to 25 MHz. Most of them have 128 KB of memory. That is not a typing mistake.

Think of an office with 28 people and no telephone. Everybody can only talk to the four
neighbours at the next desks. Only one of them has a window to the outside world:

    PC  <---->  root  <---->  transputer  <---->  transputer  <----> ...
                  ^                ^
                  |                |
                  v                v
             transputer <----> transputer  <----> ...

- The one at the window is the **root**. It talks to the PC, draws the screen and hands out the
  work.
- All others are **workers**.
- The PC is only screen, keyboard, mouse, sound card and disk. A program of INMOS called
  `iserver` runs there and does what the root asks for. **All the thinking happens in the box.**

The language is **occam 2**. In occam "do these things one after the other" is `SEQ`, and "do
them all at the same time" is `PAR`. Yes, it is that easy to write. What comes after that is
the rest of this page.

## 2. Start something, right now

Nothing has to be built, everything is ready to run. Each program has a directory `BIN` with a file
that ends with `.BTL`. That is the one to start.

In DOS or DOSBox:

    cd tblib\bin
    iserver /sb tbfind.btl

This shows all transputers that were found, their memory and their wires. The same as a map, with type and
clock, every link with its speed, and a light that flashes on the board of the one you click:

    cd ..\..\netmap\bin
    iserver /sb netmap.btl

If that works, everything else will too:

    cd ..\..\voxel\bin
    iserver /sb voxel.btl

Some programs take a word more, like `iserver /sb mandel.btl 800x600`.

> **Tip:** Do you use the Norton Commander? Put this line into `NC.EXT`, then Enter on a `.BTL` starts it:
> `btl: iserver /sb !.!`

> **Remember:** ESC opens the menu and makes a pause, ESC again goes on. ESC five times within
> five seconds ends every program at once. NANOLLM has no menu, there ESC shows the commands.

> **Tip:** With DOSBox set `machine=svga_s3`. Some programs use graphics modes the other cards
> do not have.

## 3. What is in the box?

| Program | What it is | Transputers |
|---|---|---|
| [NETMAP](NETMAP/README.md) | a map of your own box: who is there, how fast, and which link goes where | 1 |
| [VOXEL](VOXEL/README.md) | fly over lakes and hills at sunset | 2 |
| [FLIGHT](FLIGHT/README.md) | flight simulator: a runway in the Alps, loops, crashes, and a temple from 1993 | 4 |
| [CHESS](CHESS/README.md) | chess. You see live what each transputer thinks about. The rooks are columns | 2 |
| [CHIPMAN](CHIPMAN/README.md) | a chip on legs eats data packets, chased by bugs | 2 |
| [NANOLLM](NANOLLM/README.md) | a tiny language model that writes stories for children | 14 |
| [DOLPHIN](DOLPHIN/README.md) | a dolphin on its way through seven seas | 2, better many |
| [MANDEL](MANDEL/README.md) | the Mandelbrot set, zoom with the mouse | 2 |
| [RAYTRACE](RAYTRACE/README.md) | mirror balls that move, up to 1024 x 768 | 2 |
| [ABBEY](ABBEY/README.md) | climb, jump and fence through an abbey at night, twelve levels | 2 |
| [MURMEL](MURMEL/README.md) | roll a mirror ball and find the pairs, make your own levels | 2 |
| [ZOO](ZOO/README.md) | every transputer is an animal: it gets hungry, hot and bored, and visits its neighbour through a real wire | 2 |
| [IKARUS](IKARUS/README.md) | the helicopter simulator IKARUS II of 1994, on transputers | 7 |

The last column is the smallest number that works, with the root. More are faster, up to 64. How they
are wired does not matter, see [the worm](#the-worm). The root needs 1 MB, all others have to
be T8 with 128 KB or more. Only NETMAP takes any 32 bit transputer. Keys, rules and secrets of each program are in its own README.

| | |
|---|---|
| ![Chess](CHESS/CHESS.PNG) | ![Dolphin](DOLPHIN/DOLPHIN.PNG) |
| ![Murmel](MURMEL/MURMEL.PNG) | ![Abbey](ABBEY/ABBEY.PNG) |
| ![Mandel](MANDEL/MANDEL.PNG) | ![Netmap](NETMAP/NETMAP.PNG) |
| ![Zoo](ZOO/ZOO.PNG) | ![Raytrace](RAYTRACE/RAYTRACE.PNG) |

## 4. How it works

### The worm

**The problem.** You switch the box on. The PC only knows the root. How many others are there?
How much memory do they have? Who is connected with whom? Nobody knows. In the old days you had
to write a file that describes all wires, and if you pulled out one card, nothing worked any
more.

**The idea.** Send somebody in to have a look. That is the worm: a program of 724 bytes that
creeps from transputer to transputer. (This page is about 29 times as long.)

**What a transputer does when it wakes up.** Nothing. It listens to all four links. The first
byte that arrives decides what happens:

| First byte | Meaning |
|---|---|
| 0 | "Write this value into your memory" |
| 1 | "Tell me what is in your memory" |
| 2 or more | "Here comes a program of so many bytes. Run it" |

So you can put a program into a transputer that has never seen you before. This is all the
magic the worm needs.

**Knock, knock.** The root knocks on a link: "Please remember the number #00112233. And now tell
me what you remember." There are only three possible answers:

| Answer | So this is |
|---|---|
| silence for 51 milliseconds | no wire, nobody there |
| `#00112233` | somebody who does what it is told: a **fresh** transputer |
| "I am number 5" | the worm has been here already, the wires make a **circle** |

A fresh one gets the worm, too. It moves in, measures the memory and gets a number. Then it
waits for orders, and the next door is tried:

    1. root knocks on its links        2. number 1 knocks on its links

          root                               root
          /  \                               /  \
         1    2                             1 -- 2     "I am number 2": a circle!
                                           /
                                          3            fresh, gets the worm

And so on, transputer by transputer, link by link, until nobody has an open door left.

The worm itself is not clever at all. It can knock, answer and pass things on to those behind
it. **All thinking is done by the root**, and at the end it has a table: who is there, how much
memory, which type, which wire leads where.

> **Technical stuff:** How do you measure memory? There is no command for it. But if you write to
> an address beyond the end, the value appears at the beginning again, like on a clock where
> 13 is 1. So the worm writes further and further away, doubles the distance each time, and
> looks whether its first number has been overwritten. That takes about ten steps, even for megabytes.

> **More technical stuff:** The program for a fresh transputer may have 255 bytes at most, because its length has to
> fit into one byte. The worm is longer. So the first part does nothing but load the second
> part behind itself.

**The end of the worm.** Now the real program can move in. The root sends it once, and
piece by piece, and everybody passes each piece on to those behind, so all get it at nearly
the same time. The root asks everybody for a checksum. Then the program starts, right on top of the worm.
The worm has done its work and disappears without a trace.

So you can pull a card out of the box, put in another one or change the wires. The next time you
start a program it just works. Stefan tried this with the real box, down to one card with four
transputers.

Read more: `TBLIB\LIB\WORM.ASM`, `TBFIND.INC`, `TBLOAD.INC`.

### How a picture is divided

A picture of 320 x 200 has 64000 pixels. One transputer would need ages. But a pixel does not care
what its neighbours are doing, so 27 workers can paint 27 pieces at the same time. The only
question is: **who gets which piece?** That is harder than it sounds. A picture is only ready when
the *last* worker is ready. If 26 are lying in the sun while one is painting a complicated
mountain, you have 27 workers and the speed of one.

There are four ways in this box, from simple to clever:

**1. Everybody a strip: VOXEL, FLIGHT.** The picture is cut into strips from top to bottom. With 27
workers each one gets 6 of the 160 columns. Every strip has a bit of sky and a bit of ground, so
all have about the same work. Press T in one of them and you see who paints what.

What if there are only 10 workers? Then `TBTILES.INC` cuts it in another way: 20 strips, and
everybody gets two of them:

    strip   1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19 20
    worker  1  2  3  4  5  6  7  8  9 10  1  2  3  4  5  6  7  8  9 10

It tries all widths and takes the one where the worker with the most work has as little as
possible.

**2. Every 27th line: CHIPMAN.** The temple is more complicated in some places than in
others. If worker 1 takes the lines 1, 28, 55 and so on, everybody gets some of the easy and some
of the hard places.

**3. Come and get it: MANDEL.** In the Mandelbrot set some places take a hundred times as long as
others, and nobody can tell before. So the root has a heap of tiles with 32 x 16 pixels. Whoever is
ready gets the next one. Each worker always has two of them, so while the next one is on its way there is
still something to do.

**4. Dealt like cards: RAYTRACE.** Asking for work takes time, too. Here each worker looks at the
scene and estimates how expensive each tile of 16 x 8 pixels will be: a mirror ball is expensive,
sky is cheap. Then the tiles are dealt like cards, the expensive ones first. The trick: **all
workers do the same calculation and get the same result.** So everybody knows its own cards, and
nobody has to say a word.

> **Remember:** FLIGHT does not only divide the picture, but the world, too. Each worker keeps
> every 27th triangle or square of the scenery. Wherever you fly, everybody has a few of the
> things in front of you.

### Three pictures at the same time

Think of a laundry with a washer, a dryer and an iron. Nobody waits until the first shirt
is ironed before washing the second one. FLIGHT works like this:

    time  ------------------------------------------------>
    turn the world        picture 3    picture 4    picture 5
    paint                 picture 2    picture 3    picture 4
    send to the PC        picture 1    picture 2    picture 3

Each picture takes three steps, but with every step one is ready. In occam this is one word:
`PAR`.

### The straw to the PC

Here is the real enemy. The box calculates like mad, and then everything has to go through one
wire to the PC. Measured with the real box in December 2026: about 400 KB per second through `iserver`. A picture of
640 x 480 would take three quarters of a second. Playing chess like that is fine. Playing
anything else is not. So:

- **Send only what has changed.** Most programs remember what is on the screen. If only the ball
  has moved, only the ball goes through the straw.
- **Do not wait for "thank you".** `iserver` answers every packet. Waiting for each answer is like
  posting one letter, waiting for the reply, then writing the next. `tb.screen.post` puts them
  all into the box, and a second process collects the replies.
- **Two for one.** VOXEL and FLIGHT use an old trick of the VGA card: one byte sets two pixels, and
  the card repeats each line by itself. So a full screen is only 16000 bytes. VOXEL reaches 24
  pictures per second with it.
- **Work ahead.** In CHIPMAN the workers build the next temple while you are still playing in this
  one. So the next level is there at once.

### Things that move without moving

The cheapest pixel is the one you do not send. In a picture with 256 colours each pixel is only a
number, and a table says which colour that is. Change one line in the table, and all pixels
with this number change at once, for a handful of bytes.

- The torches in ABBEY flicker like that, and the light on the sand in DOLPHIN.
- In the dark cave of DOLPHIN your song lights up the walls. There are 30 lamps nobody can see. Not one
  pixel is sent for it.
- And when the dolphin swims, nobody sends the sea again. The whole bay is in the memory of the
  graphics card, and the card is only told to look at another place.

### Chess, or why sharing is hard

Painting is easy to share. Chess is not. A good chess program is fast because it *does not* look
at most moves: once it knows a good one, it can throw away many others quickly. But if 26 workers
start at the same time, nobody knows a good one yet, and they all do work that a single one
would have skipped.

So one transputer is the boss. It first lets the best line be calculated. After that there is
only one question for all other moves: "Is this one better, yes or no?" Such questions are independent, and
many can be asked at the same time. Whoever has nothing to do helps the slowest one or works ahead.

> **Honest answer:** 26 workers are not 26 times as fast here. In the simulation it was more like
> 13 to 19 of them who did something useful. That is enough: Stefan reports losing every game.

The jobs do not take the shortest way to the workers but a **random** one, and the way back is
written on the job already. This uses all the links and makes the LEDs of the box flicker
beautifully. That was the point. In the simulation it even became a little faster.

### A language model in 128 KB pieces

NANOLLM is the same kind of thing as the big chat programs, only much smaller: 260000 numbers
instead of many billions. They still do not fit into one transputer, so each worker keeps
some rows of each table. For every piece of a word the root sends a question down the tree,
everybody calculates a share, and on the way back the shares are added up.

What it writes is a bit silly. But it is a machine from the 1980s that tells stories.

### Small wonders

- **CHIPMAN:** each bug has its own transputer as a brain, if there are enough of them. The way to you is found by letting
  the distance spread through the temple like water.
- **CHESS:** occam has no recursion, a procedure cannot call itself. That is like cooking without
  a pot, because a chess search is nothing but recursion. So it is a loop that keeps its own notes.
- **MURMEL:** if the ball lies still and the picture is smooth, nothing is calculated and
  nothing is sent. The box has a break until you touch the mouse.
- **RAYTRACE:** press space and wait. When nothing moves, the box uses the time and calculates 16
  rays for each pixel. All edges become smooth.
- **ABBEY:** a program has solved each level before you, also from every place where you can go on. If
  you are stuck it is not the level. Press D and watch.
- **ZOO:** an animal lives in the memory of its transputer. If it visits a friend, the first one
  forgets it and the other one goes on with it, so it has really moved to another processor.
- **IKARUS:** a whole helicopter simulator from 1994, with cockpit, sceneries, sound, wind and even
  an autopilot, written by one person. It was so well made that its rules, pictures and sounds
  moved into the box as they were. Press L, lean back and let it fly you home.
- **FLIGHT:** yes, the plane fits between the columns of the temple.

## 5. TBLIB, the toolbox

What all programs need is in one place: [TBLIB](TBLIB/README.TXT). The worm, the loader, the
tiles, screen, mouse, menus, sound, music from .MID files, and a clean way out at the end. For each part there is a small demo in
`TBLIB\DEMO`, made for reading and for copying. It is the best place to start with a program of
your own: `tb.start` finds all transputers, loads your program into them and tells you who is there.

## 6. Build it yourself

You only need this if you want to change something: the occam 2 toolset of INMOS (D7205) and a
`make`. All directories stay next to each other, because the programs look for `TBLIB` there.

| Command | Where | What it does |
|---|---|---|
| `MAKEALL` | here | builds everything and tells at the end what went wrong |
| `CLEANALL` | here | deletes the intermediate files everywhere |
| `BUILD`, `CLEAN` | in each program | the same for one program |

> **Watch out:** Start `MAKEALL` at the DOS prompt, not out of the Norton Commander. The toolset needs
> the memory. The compiler needs 4 MB for the biggest parts of ABBEY, DOLPHIN and IKARUS.

## 7. Who made this?

A human and an AI, together, in the five days from 27 to 31 December 2026.

**Stefan** built the box: boards, wiring, firmware, everything. Many of the ideas are Stefan's, too. Stefan decided what is
good and what is not, tried the programs on the real transputers and reported what went wrong,
often with a photo of the screen and a LOL.

**Claude**, the AI of Anthropic ([claude.ai](https://claude.ai)), wrote the code: all occam sources in this package,
the worm in assembler, the batch files, and nearly all pictures, levels and sounds. That is
about 67000 lines with all tables. Several Claudes worked side by side, one for each big program. None of
them has ever touched a transputer. They wrote their own simulator of the box, tried everything there
first, and then Stefan found out what the real one thinks about it.

Some of the best ideas were Stefan's, one of them at six in the morning: that one loader should do for all
programs, whatever is in the box. That a chess job should take a random way and know its way home. That the root
should only draw while another one is the boss. That levels belong into a text file.

**What is older or comes from others**

| What | From |
|---|---|
| IKARUS | Stefan's own IKARUS II of 1994, in Borland C and assembler. Rules, scenery, pictures and sounds come from there. Claude ported it to occam and repaired the autopilot |
| The temple in FLIGHT, and the steps of its graphics | TEMPEL, Stefan's first 3D program for transputers, January 1993. The coordinates of the columns are the original ones, the code is new |
| Melody, instruments and drums of CHIPMAN | Stefan's `ADLIB.OCC` |
| How to reach the graphics card through `iserver` | the idea is from Stefan's old `PCVGA.OCC` |
| The language model in NANOLLM | `stories260K` by Andrej Karpathy, trained with the TinyStories data. Both files are unchanged, the calculation follows `run.c` ([llama2.c](https://github.com/karpathy/llama2.c), MIT license) |
| Compiler, `iserver` and the libraries `hostio`, `msdos`, `convert`, `xlink` | INMOS. They are not in this package, only parts of the libraries inside the finished programs |

ABBEY and MURMEL bow to the great games of their time. The rules may look familiar, but code, pictures
and levels are their own.

**What they learned from each other.** The AI learned that a real wire is slower than a
simulated one. Stefan learned that the code from 1993 still compiles without a single error. And
both agree that there have to be columns everywhere.

## 8. License

MIT, see [LICENSE](LICENSE). In plain words: take it, use it, change it, pass it on, even sell it. Only
leave the name and the license text in it. And if something breaks, it is nobody's fault.

Two things in here belong to others, see [NOTICE.TXT](NOTICE.TXT): the language model in NANOLLM (by
Andrej Karpathy, MIT as well), and the bits of the INMOS libraries inside the finished programs.
