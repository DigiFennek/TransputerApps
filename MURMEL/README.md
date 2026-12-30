# MURMEL

A mirror ball rolls over a table of stones. Behind the golden lids there are colours: two
stones of the same colour stay open. Open them all and do not fall down. All transputers of
the box calculate the picture with ray tracing, the ball mirrors what is around it.

![MURMEL](MURMEL.PNG)

    cd BIN
    iserver /sb murmel.btl

640 x 480 with 256 colours, the graphics card needs a VESA BIOS. The root transputer needs
1 MB, there must be at least one more, and all of them T8.

| Mouse, keys     |                                                              |
|-----------------|--------------------------------------------------------------|
| mouse           | pushes the ball                                              |
| N, P            | next level, level before                                     |
| R               | start this level again                                       |
| L               | read `LEVELS.TXT` again, for people who make levels          |
| D               | the program plays by itself, on and off                      |
| S               | sound on and off                                             |
| T               | pictures per second                                          |
| ESC             | menu and pause, again: go on                                 |
| ESC five times  | ends the program at once                                     |

While you play, the mouse goes back to the middle all the time and only its steps count. But no
program can move the pointer of Windows, DOSBox has to hold the mouse. If it does not, the line
below the field says MIDDLE CLICK HOLDS MOUSE: click into the window with the middle button, or
press Ctrl F10. Ctrl F10 also lets it go again.

## Rules

- Hit a stone with a golden lid and it opens. The next one with the same colour: ding, both stay
  open. Another colour: the first one closes again.
- When all are open, the ball sinks into the floor and comes up in the next level.
- If the ball falls down, it comes back at the start. What is open stays open.

## Make your own levels

There are 20 levels, from easy to tricky. They are in `BIN\LEVELS.TXT`, 20 x 14 characters
each. Any editor will do, nothing has to be built. In the game press L, then the file is read
again.

| Character   |                                                                   |
|-------------|-------------------------------------------------------------------|
| `@`         | here the ball starts, exactly one                                 |
| `.`         | floor                                                             |
| space       | nothing, there the ball falls down                                |
| `#`         | wall                                                              |
| `o`         | hole                                                              |
| `-` and `\|` | narrow paths over the nothing                                     |
| `+`         | crossing or corner, it finds its neighbours by itself             |
| `?`         | stone, the colours are dealt anew each time. An even number       |
| `A` .. `H`  | stone with a fixed colour, two of each                            |
| `*`         | bumper, kicks the ball away                                       |
| `%`         | ice, the ball hardly slows down and hardly obeys                  |
| `:`         | thin floor, breaks behind the ball and comes back after 4 seconds  |
| `< > ^ v`   | slope, pulls the ball this way                                    |

    LEVEL Name of the level
    ####################
    #.@....?....o....?.#
    ...

When a level begins, the program looks for a way from the start to each stone. If there is
none, or a stone has no partner, the line below the field says so.

How the ball feels is at the top of `GAME.INC`: push, rub, bounce, kick.

## How it works

- **Only what changes is calculated.** When a level begins, the workers calculate the whole
  field once, 1 ray for each pixel. You can play as soon as this is there. Meanwhile they go on
  with 4 and then with 16 rays, until all edges and shadows are smooth. If a stone opens, only
  this stone is calculated again.
- **Stones** (`STONE.INC`): the camera looks straight down, so a ray hits what is below it. From
  there one more goes to the sun, each one to another point of it. That makes soft shadows.
- **Ball** (`MIRROR.INC`): calculated anew for each picture. A ray hits the ball, is reflected
  and goes from cell to cell until it finds a stone, the floor or the sky. The pixels of the
  ball are dealt to all transputers like cards.
- **A break for the box**: if the ball lies still and all rays are done, nothing is calculated
  and nothing is sent. The root only asks for keys and the mouse.
- **Root**: ball, stones and sound. It puts ball, shadow and pointer onto the picture on the way
  to the PC, so nothing flickers.
- **Demo** (key D): finds the shortest way to a stone and steers the ball with the same forces
  as the mouse. It is a good test for a new level, too.

`BUILD` makes `BIN\MURMEL.BTL` and `BIN\MURMEL.RSC`, it needs `TBLIB` next to this directory.
