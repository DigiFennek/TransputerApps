# NETMAP

Finds all transputers of the box and draws them as a map: type, clock, memory, and which link
goes where. It also writes the list that `check` and `mtest` write.

![NETMAP](NETMAP.PNG)

    cd BIN
    iserver /sb netmap.btl             the map in 800 x 600, and the list at the end
    iserver /sb netmap.btl 640x480     the same in 640 x 480
    iserver /sb netmap.btl list        only the list, it takes about half a second

The root transputer has to be a T8 with 1 MB. All the others can be T414, T425, T400, T800,
T801 or T805 with any memory. Without VESA graphics there is only the list.

| Mouse, keys         |                                                              |
|---------------------|--------------------------------------------------------------|
| mouse on a box      | details at the bottom: memory cycles, all links, way to root |
| left click          | chooses it: the way to the root gets red, and the error      |
|                     | light of its board flashes as long as it is chosen           |
| click on a link     | its number, its road or the number of the other end: both    |
|                     | ends get red, with type, memory and speed at the bottom      |
| 0, 1, 2, 3          | this link of the chosen transputer                           |
| cursor keys, Tab    | choose another one                                           |
| Space, Backspace    | choose nobody                                                |
| N                   | another map: the grid and a free one, one after the other    |
| ESC                 | end                                                          |

| On the map          |                                                              |
|---------------------|--------------------------------------------------------------|
| colour of a box     | external memory, the bottom of the picture explains it       |
| yellow road         | a link with 1.2 MB/s or more, in the slower direction        |
| white road          | a slower link                                                |
| grey road           | not measured, like the one to the PC                         |
| small numbers       | number of the link at this end                               |
| the PC              | at the link of the root it sits on. `PC` if there is no room |
| white on dark       | the link goes to this transputer, but it is not next to it.  |
|                     | Click it to see where. It may be the same transputer         |

## The list

    # Part rate Mb Bt [  Link0  Link1  Link2  Link3 ] RAM,cycle
    2 T800c-20 1.74 0 [    0:3    6:2    5:1    7:0 ] 4K,1+1024K,3

It is the format of `check 1.5 | mtest 1.5`: link 0 of number 2 goes to link 3 of number 0,
4K of internal memory with 1 cycle, 1024K external with 3 cycles.

## How it works

- The worm of `TBLIB` finds the transputers and the wires. Then a small program in assembler
  (`PROBE.ASM`) goes to all of them and is started on each one in turn.
- Type: `lddevid` gives the number of the newer ones. A T414 and a T800 do not know it, but they
  leave different things in the registers. T800c and T800d give different results for the
  remainder of infinity by infinity. This follows `EXH21.OCC` of INMOS and an idea in ispy.
- Clock: 20000 cycles of a shift against the timer. Memory cycles: a block move of 4096 bytes.
- Links: 1024 bytes in each direction on every wire, one wire after the other, a wire
  from a transputer to itself as well. `check` only measures the links it booted through.
- The mouse goes first: the map and the text at the bottom are painted in small parts, and the
  pointer moves in between.
- The error light: the chosen transputer sets its error flag and clears it again. It does not
  stop, because the worm has switched halt on error off. If a board has one light for four
  transputers, all four make the same one flash. The root can only flash for a moment, because
  the libraries do not like the flag. At the end all flags are off. `iserver /se` or a debugger
  that stops at the error flag would end the program at the first flash.
- The grid (`GRID.INC`): as many links as possible go to the next place. First it tries whether
  the box is wired like a table: the same link always to the right, another one always down. If
  that is not perfect it adds one transputer after the other where it has the most neighbours,
  then it takes parts of the map away and builds them again, many times. n transputers can not
  have more than 2n - 2 SQRT n neighbours in a grid. When this is reached the search ends.
- The grid is always the first map. Only links to a place in the same row or column with nobody
  between are drawn as a road, the others are only ports.
- The free map (`ARRANGE.INC`, key N): springs between the transputers, then random exchanges as
  long as the roads get shorter and cross less. Roads go around the boxes in their way.

## Limits

- 64 transputers, at most 15 steps from the root. If there are more it says so.
- 32 bit transputers only: a T2 is not recognised. A C004 is not recognised either.
- It measures size and speed of the memory, it does not look for errors in it.

`BUILD` makes `BIN\NETMAP.BTL`, it needs `TBLIB` 1.4 next to this directory. `PROBE.INC` and
`LETTERS.INC` are generated, `BUILD` does not change them. The letters are DejaVu Sans Mono.
