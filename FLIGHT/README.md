# Flight

A flight simulator for the TransputerBox, written in occam 2: a runway in the
Alps, a sunset, and a temple from 1993.

![Flight](FLIGHT.PNG)

(Pictures from the simulated network the program was developed with.)

## Start

    cd BIN
    iserver /sb flight.btl

| Key       | Action                                             |
|-----------|----------------------------------------------------|
| mouse     | the stick: back is nose up, to the side banks      |
| buttons   | left more, right less power                        |
| 2 / 1     | more / less power, no power = brakes on the ground |
| Y / down  | pull: nose up                                      |
| W / up    | push: nose down                                    |
| A / left  | turn left, steers on the ground                    |
| S / right | turn right                                         |
| V         | view: cockpit, from the tower, from behind        |
| T         | show which transputer renders what, time per picture in milliseconds |
| M         | sound on and off                                   |
| ESC       | menu and pause, ESC again: back to the flight. H and F1 do the same. ESC five times within five seconds quits at once |

**Mouse:** the place of the mouse is the place of the stick, the small box shows it.
Little happens near the middle and much at the edge. In the middle the plane keeps
its nose where it is and slowly levels its wings. The menu switches the mouse off or
turns it round (`PULL FOR`). The keys always work, too: they move the stick softly and
bank up to 58 degrees.

**Take off:** full power. Pull gently from 130 km/h on, the plane lifts off at about 140.
Then climb with 150 km/h or more.

**Landing:** touch the ground with wings level, the nose not below the horizon
and less than 4.5 m/s of descent. The bar left of the artificial horizon shows
the climb, one pixel for each m/s. Flat meadows are fine too. Then take away the
power to brake.

A hard touch down lets the plane bounce. Close to the ground the wings carry a bit
better. Grass rumbles and slows down.

**Stall:** with too little speed or in a very hard pull the flow breaks away, and one
wing falls first. Push, give power, then pull out gently. That takes about 100 m.

**Loop:** full power, 230 km/h or more and at least 100 m high: pull fully and hold it
until the horizon comes back. It takes about 18 seconds and 220 m above you.

![Loop](LOOP.PNG)

**Roll:** mouse fully to the side. The plane loses height on its back.

And somebody should check whether a plane fits between the columns of the temple.

**Menu:** everything waits while it is open. Choose a line with the mouse, or with the
cursor keys and Enter. A click beside the menu or the right button closes it.

![Menu](MENU.PNG)

**Views:** V leads from the cockpit to the tower and on to a view from behind. The
tower follows the plane and zooms, so it stays visible far away. The instruments
stay in all views.

![From the tower](TOWER.PNG)

## Build

Needs the occam 2 toolset (IMS D7205), a `make` and the directory `TBLIB` next to
`FLIGHT`. `BUILD` creates `BIN\FLIGHT.BTL` and `BIN\FLIGHT.RSC`, `CLEAN` deletes the
intermediate files in `SRC`.

## How it works

The structure comes from TEMPEL, a 3D program for transputers from January 1993:
database -> geometry -> polyfill -> scanfill. There each step had its own
transputers in a pipeline. Here all transputers but the root are workers. They
form a tree and each one does a share of all steps:

- **Database:** every worker creates the whole scenery, about 1100 polygons, but
  keeps only its share, with 27 workers every 27th. So the work is shared equally wherever the plane flies.
- **Geometry:** drops what is invisible, transforms the rest, clips it at five
  planes and projects it. The root collects the polygons and sorts them by layer.
- **Polyfill:** the picture is cut into tiles so that all workers draw about the same
  number of columns, 6 of 160 with 27 workers, with a depth buffer.
  1/z is linear on the screen, so it needs only one addition per pixel.
- **Scanfill:** sky, clouds, sun and meadows, one ray for each pixel.
- **Loader:** only the root is booted by `iserver`. It explores the network and loads
  `FLIGHT.RSC` into all transputers it finds, see `TBLIB`. The wiring does not matter.
- **Root:** flight model, cockpit, keyboard and VGA through `iserver`.

Three things happen at the same time: the geometry of the next picture, the
rendering of the current one, and the transfer of the previous one to the PC.

The plane seen from outside belongs to the scenery too, but in its own coordinates.
Instead of moving the plane, the workers move the camera into the system of the
plane, so the same code draws both. From the cockpit it is skipped and costs nothing.

The temple uses the original coordinates of TEMPEL.

An AdLib card plays the engine, see `ENGINE.INC`. It follows the power lever slowly, and
a dive makes it turn faster.

## Files in SRC

| File                       | Content                                  |
|----------------------------|------------------------------------------|
| `FLIGHT.PGM`               | only the root                            |
| `ROOT.OCC`                 | the root: loads the others, then flies   |
| `WORKER.OCC`               | runs in all the others                   |
| `GRAPHICS.INC`             | common definitions and protocols         |
| `WORLD.INC`                | shape of the landscape                   |
| `DATABASE.INC`             | scenery                                  |
| `PLANE.INC`                | the plane from outside, its shadow       |
| `GEOMETRY.INC`             | transformation, clipping, perspective    |
| `POLYFILL.INC`             | polygons                                 |
| `SCANFILL.INC`             | sky, ground, the tiles of a worker       |
| `FLYER.INC`                | flight model, sine and cosine            |
| `COCKPIT.INC`              | instruments and messages                 |
| `MENU.INC`                 | the menu, with `TBMENU.INC`              |
| `PILOT.INC`                | main loop                                |
| `DISPLAY.INC`              | VGA, keyboard and mouse through `iserver` |
| `ENGINE.INC`               | engine and wind, with `TBSOUND.INC`      |
| `MATHS.INC`                | square root                              |

At least 4 transputers are needed, because the workers share the scenery. All but the
root have to be T8 with at least 128 KB, the root needs 1 MB.
