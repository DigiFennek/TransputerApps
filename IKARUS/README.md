# IKARUS II

The helicopter simulator by Stefan Naef from 1994, on transputers. The original was written in
Borland C and assembler for DOS, this one in occam 2 for the TransputerBox. The rules of
flying, the scenery file, the pictures and the sounds are those of the original. All
transputers of the box draw together.

![IKARUS II](IKARUS.PNG)

(Picture from the simulated network the program was developed with.)

## Start

    cd BIN
    iserver /sb ikarus.btl

With `other` behind it, it starts with `OTHER.SCN` instead of `IKARUS.SCN`.

| Mouse, keys             |                                                  |
|-------------------------|--------------------------------------------------|
| Mouse                   | direction, like a stick                          |
| Left, right button      | power down, up                                   |
| Both buttons, ESC       | menu, again: back. All keys work there too       |
| A                       | autopilot, on and off                            |
| L                       | land me: flies home and lands                    |
| Arrows                  | up: cockpit, down: back, left, right             |
| T, S                    | view from a tower, view from behind              |
| Tab                     | cockpit on and off                               |
| F                       | choose another scenery                           |
| F1                      | help                                             |
| Alt X, ESC five times   | ends the program                                 |

## More sceneries

Copy other `.SCN` files into `BIN`, at most 24. Then press F, or choose LOAD SCENERY in the
menu, and click on one. The title picture and the scenery come out of the file. If a file is not a scenery the menu says so and the old one stays.

## What is different from the original

- **Autopilot and Land me** work, see below.
- **Connect** (two PCs with a cable) is not there. The menu has LOAD SCENERY instead.
- The time runs like in the original, 18.2 steps per second. If the pictures take longer there
  are several steps for each picture.
- **Menu:** a window over the picture like in the other programs, with a list for each group.
  It works with the mouse and with the arrows, Enter and ESC. The picture that a scenery has
  for the old menu is not shown any more.
- A calculation with 16 bits that ran over near the viewer is repaired.

### The bugs in the autopilot

1. The timer interrupt wrote the last position of the mouse over what the autopilot steered.
2. Near the target it should have slowed down when it did not point there. It compared with 450,
   but the value was already divided by 10. So it circled around the helipad for ever.
3. Far away it only used whole areas for the direction, that is up to 30 degrees wrong.
4. After taking off it went down to 1000, but there are hills with 1476.
5. It did not know about wind, and lost height in turns.
6. A helicopter that is parking started again at once if the ground was higher than 0.

Tried with a C version of these routines, 600 landings from different places for each of the
three winds: before 19 of 1800 worked, now 1798.

## Needs

- A VGA card (320 x 200 with 256 colours), a mouse, and AdLib if you want to hear something.
- A root with 1 MB, T800. The scenery is divided among the other transputers, so there have to
  be enough: `IKARUS.SCN` runs on 7 transputers and more, up to 64, T8 only.
  128 KB for each are enough. With 28 transputers there are about 10 to 20 pictures per second
  in the simulated network.

## Build

Needs the occam 2 toolset (IMS D7205), a `make` and `TBLIB` with `tb.menu.box` in `TBMENU.INC` next to `IKARUS`.
The compiler needs 4 MB of memory for `ROOT.OCC` (with the emulator T4: `-sm 22`). `BUILD`
creates `BIN\IKARUS.BTL` and `BIN\IKARUS.RSC`, `CLEAN` deletes the intermediate files.

## How it works

- **Root:** flies all helicopters, looks which objects can be seen, and puts the pictures
  together. It is the only one that knows the whole scenery file.
- **Workers:** each has a part of the objects. It turns and clips them and sends back shapes
  with whole pixels.
- **Drawing:** the root sends all shapes in the right order to everybody. Each worker draws its
  own lines of the picture and compares them with those of the picture before. Only what has
  changed goes to the PC.
- **At the same time:** while the workers draw one picture, the objects of the next one are
  calculated and the one before is on its way to the PC.
- `testing` in `ROOT.OCC`: always the same flight. Its pictures were compared with those of the
  C version, pixel by pixel.
