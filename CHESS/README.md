# Chess

A chess program for the TransputerBox, written in occam 2. All transputers but
two search for the best move, the board shows live what each of them is thinking about. The
rooks are columns, of course.

![Chess](CHESS.PNG)

(Picture from the simulated network the program was developed with.)

## Start

    cd BIN
    iserver /sb chess.btl

It needs a graphics card that can show 640 x 480 with 256 colours (VESA).

You play white, the box plays black.

| Key            | Action                                                  |
|----------------|---------------------------------------------------------|
| Cursor keys    | move the frame                                          |
| Enter or space | choose a piece, then its target. While the box is thinking: move now |
| I              | idea: the box shows what it would play in your place    |
| G              | go: the box plays the side that is to move, press it at the beginning to play black |
| U              | take back                                               |
| N              | new game                                                |
| T              | turn the board                                          |
| S              | show the last move, on and off                          |
| L              | level: 1, 3, 5, 10, 20, 40 or 90 seconds for a move     |
| D              | demo, the box plays against itself. D again: stop       |
| ESC, H or F1   | menu and pause: choose a line with the cursor keys and Enter, or click it. ESC again closes it |
| M              | sound on and off                                        |
| Q              | quit                                                    |

With a mouse: click a piece, then its target, or drag it there. The right button lets go of
the piece. Click the button with the three lines for the menu and one of its lines
to do what it says, and `YES` or `NO` to answer a question. The mouse needs a driver
under DOS, without it the keyboard works as always.

Q asks before it quits, N and D ask if a game is running: Enter means yes, any
other key no. Before the program ends, all transputers stop searching.
While there is a window the box makes a pause: the transputers finish their jobs and wait.
ESC five times within five seconds always quits at once, as in all programs, see `TBESC.INC`.

A pawn always becomes a queen. The box knows castling, en passant, draws by
repetition, by the 50 moves rule and by too few pieces, and the first five moves
of some openings.

**The last move** is a line of brass in the wood: it begins with a point and ends in
a ring around the piece. S or the menu switches it off.

**The end:** two seconds after the last move a window tells who has won, or why it is a draw.
N begins a new game, any other key goes back to the board.

**The panel:** depth in half moves, value of the position for white in pawns, the
line the box expects, positions per second (N=S), and MASTER: how busy the transputer
is that distributes the work, in percent. Near 100 it would slow down all others. Below, one cell for each worker with
the move it is looking at (with more than 27 workers only the colour):

| Colour | Meaning                                                       |
|--------|---------------------------------------------------------------|
| blue   | test: is this move better than the best one?                  |
| orange | value of the main line                                        |
| green  | work in advance, or closer looks at good candidates           |
| grey   | nothing to do                                                 |

## Build

Needs the occam 2 toolset (IMS D7205), a `make` and the directory `TBLIB` next to
this directory. `BUILD` creates `BIN\CHESS.BTL`, `BIN\CHESS.RSC` and `BIN\CHIEF.RSC`, `CLEAN` deletes the intermediate files in `SRC`.

## How it works

Only the root is booted by `iserver`. It explores the network and loads `CHESS.RSC`
into all transputers it finds, see `TBLIB`. The number and the wiring do not matter, 2
are enough. The root draws the picture and reads the keyboard. From 8 transputers on,
one next to the root gets `CHIEF.RSC` instead: it plays the game and is the master who
distributes the work, for that it needs 256 KB. In a smaller network the root does this,
too. All others are workers.

Each worker is a complete chess program: move generator, evaluation, alpha-beta
search with null move, late move reductions, killer moves, history and a hash
table of 4096 positions. occam has no recursion, so the search is a loop with its
own stack.

Alpha-beta is hard to share: it is fast because the result of one move makes the
next one short. So the master cuts the work into pieces that do not depend on each
other:

- **Path:** the best line of the last step leads into the tree. The value of its
  end is found first. Then at each level all other moves only have to be tested:
  better or not? These tests can run at the same time.
- **Answers:** if the last step has shown how the enemy answers a bad move, only
  this answer is tried. Several workers share what we can do next: each generates
  all moves, but only searches its own part. So the master has little to do.
- **Helpers:** if a job takes too long, idle workers share its moves. Who knows the
  answer first stops the others.
- **In advance:** whoever has nothing to do tests moves for the next, deeper step.

**The network:** all links of the box are used, not only a tree. The master chooses a
random way for each job, and another one for the result, which the job already knows.
So the link LEDs show who is talking with whom. The transputers on the way do not know
the network, they only read the next link in the packet. A way can have two steps more
than necessary. The router of each transputer takes every packet at once, so packets
never wait for each other in a circle.

The pieces, the wood and the letters are pictures in `FINEPICS.OCC`, made by a
program that follows the light to each point of a turned piece. The game itself thinks
in a coarse grid of 320 x 200, see `logical` in `SCREEN.INC` and `FINE.INC`. Only parts of lines
that have changed are sent to the PC, without a wait for each answer (`tb.screen.post`).

The mouse is read with interrupt 33h through `iserver`, see `TBMOUSE.INC`. The pointer and the
piece it drags are painted by the root: it puts them into the lines on their way to the PC.

The line of the last move lies in the wood, below pieces and shadows: brass and its dark edge
have their own colours for each tone of the wood. Only the squares it touches are painted
again, see `f.way` in `FINE.INC`.

With an AdLib card a piece slides over the board, a longer way takes longer. A piece
that is taken says plop, and two notes mean check. Checkmate has a tune: it rises if you win, and falls if the
box wins. See `SLIDE.INC`.

## Files in SRC

| File                       | Content                                      |
|----------------------------|----------------------------------------------|
| `CHESS.PGM`                | only the root                                |
| `ROOT.OCC`                 | loads the others, display and keyboard       |
| `CHIEF.OCC`                | game and distribution of the work            |
| `WORKER.OCC`               | a transputer that searches                   |
| `PROTOCOL.INC`             | common definitions and protocols             |
| `ROUTES.INC`               | finds random ways through the network        |
| `ROUTER.INC`               | passes packets on                            |
| `RULES.INC`                | board, moves, attacks                        |
| `EVALUATE.INC`             | value of a position                          |
| `SEARCH.INC`               | alpha-beta search                            |
| `ENGINE.INC`               | process of a worker                          |
| `MASTER.INC`               | shares the search between the workers        |
| `BOOK.INC`                 | openings                                     |
| `GAME.INC`                 | player, clock, messages                      |
| `KEYS.INC`                 | keys on their way to the game                |
| `PANEL.INC`                | colours, marks and keys                      |
| `PAINTER.OCC`              | board, pieces, panel, on its own to save memory of the compiler |
| `FINE.INC`                 | draws squares, texts and windows             |
| `FINEPICS.OCC`             | pieces, wood, letters and colours for it     |
| `SCREEN.INC`               | what painter and display have in common      |
| `DISPLAY.INC`              | screen, keyboard and mouse through `iserver` |
| `SLIDE.INC`                | the sound of a move, with `TBSOUND.INC`      |

All transputers but the root have to be T8 with at least 128 KB, the root needs 1 MB.
