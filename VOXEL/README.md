# Voxel

A voxel landscape flight for the TransputerBox, written in occam 2.

![Voxel running on the TransputerBox](VOXEL.PNG)

All transputers work on every picture: one flies the plane, the others
render the landscape with sunlight, haze, glittering water and clouds.
The picture goes through the standard INMOS `iserver` to a VGA with 256 colours.

## Start

    cd BIN
    VOXEL

`VOXEL.BAT` runs `iserver /sb voxel.btl`. After booting, all transputers build
the landscape first, that takes a few seconds.

| Key          | Action                                                      |
|--------------|-------------------------------------------------------------|
| mouse        | direction: back climbs, to the side turns                   |
| buttons      | left faster, right slower                                   |
| W / up       | dive                                                        |
| Y / down     | climb                                                       |
| A / left     | turn left                                                   |
| S / right    | turn right                                                  |
| 1 / 2        | slower / faster                                             |
| R            | resolution: 160 x 100 (default) or 160 x 200                |
| T            | show which transputer renders what, and the time per picture |
| M            | sound on and off                                            |
| ESC          | menu and pause, ESC again: back to the flight. H and F1 do the same. ESC five times within five seconds quits at once |

**Menu:** everything waits while it is open. Choose a line with the mouse, or with the
cursor keys and Enter. A click beside the menu or the right button closes it. `QUIT` is
here, and the mouse can be switched off or turned round (`PULL FOR`).

The small box shows where the mouse holds the stick. In the middle the plane flies straight on.

The plane keeps its distance to the ground, it can't crash. If it keeps turning
after a key was released, tap that key once more.

## Build

Needs the occam 2 toolset (IMS D7205), a `make` and the directory `TBLIB` next to
`VOXEL`. In this directory:

    BUILD

This runs `imakef` and `make` in `SRC` and copies `VOXEL.BTL` and
`VOXEL.RSC` to `BIN`.
`CLEAN` deletes the intermediate files in `SRC`, `BIN` stays as it is.

## Speed

Measured on a TransputerBox with 28 transputers, a mix of T800-20 and T805-25:

| Resolution | Bytes per picture | Pictures per second |
|------------|-------------------|---------------------|
| 160 x 100  | 16000             | 24                  |
| 160 x 200  | 32000             | 13                  |

With T the display shows two times in milliseconds: `CPU` until all tiles are
rendered and collected, `LNK` until the display has taken the picture.

## How it works

- **Landscape:** midpoint displacement on a 256 x 256 map. Every transputer
  calculates the same map by itself, so nothing has to be distributed. It needs
  64 kB and fits into a TRAM with 128 kB.
- **Rendering:** one ray per column runs from near to far over the map. The picture
  is cut into tiles so that all workers get about the same number of columns: 6 of
  160 with 27 workers. Light, haze and dithering come
  from one table.
- **Loader:** only the root is booted by `iserver`. It explores the network and loads
  `VOXEL.RSC` into all transputers it finds, see `TBLIB`. The number and the wiring do
  not matter, 2 are enough.
- **Network:** the frame parameters go down a tree of transputers, the finished
  tiles come back up the same way.
- **Pipeline:** while the workers render a picture, the root already sends the
  previous one to the PC.
- **VGA:** 320 x 200 with chain 4 switched off. One byte sets two of the four
  planes, that makes two pixels. For 100 rows the VGA repeats the rows itself.
- **Keyboard:** `iserver` only reports typed characters, so the program reads
  the scan codes from port 60h. That way keys can be held.
- **Sound:** wind from an AdLib card, as a bird hears it: `WIND.INC` makes it louder and brighter
  with the speed, in turns and dives, and adds gusts.

## Files in SRC

| File                      | Content                                        |
|---------------------------|------------------------------------------------|
| `VOXEL.PGM`               | only the root                                  |
| `ROOT.OCC`                | the root: loads the others, then the flight    |
| `FLYER.INC`               | flight model, instruments, collects the tiles  |
| `DISPLAY.INC`             | VGA, keyboard and mouse through `iserver`      |
| `MENU.INC`                | the menu, with `TBMENU.INC`                    |
| `WIND.INC`                | the wind, with `TBSOUND.INC`                   |
| `WORKER.OCC`              | runs in all the others                         |
| `RENDER.INC`              | renderer                                       |
| `TERRAIN.INC`             | landscape                                      |
| `VOXEL.INC`               | common definitions and protocols               |

All transputers but the root have to be T8 with at least 128 KB, the root needs 1 MB.
