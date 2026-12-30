# RAYTRACE

Mirror balls on a chess floor, every picture is calculated with ray tracing by all transputers
of the box while the balls move. However many transputers there are and whatever the wiring
is, the program finds them itself.

![RAYTRACE](RAYTRACE.PNG)

    cd BIN
    iserver /sb raytrace.btl             320 x 200
    iserver /sb raytrace.btl 640x480     320x200, 640x400, 640x480, 800x600 or 1024x768

All with 256 colours. If the graphics card does not have the mode, it is 320 x 200.
The root transputer needs 1 MB, there must be at least one more, and all of them T8.

| Mouse, keys        |                                                         |
|--------------------|---------------------------------------------------------|
| left button, drag  | turn the camera, up and down                            |
| right button, space| stop and go                                             |
| 1, 2, 3            | jumping balls, carousel, juggler                        |
| cursor keys, +, -  | camera: around, up and down, near and far               |
| O                  | the camera flies around by itself, on and off           |
| F                  | fast (one ray for 2 x 2 pixels) or sharp                |
| R                  | how often a ray is reflected, 0 to 5                    |
| I                  | line with the numbers on and off                        |
| ESC                | menu and pause: choose a line with the cursor keys and Enter or click it. ESC again closes it. A box with a cross: this is on |

ESC five times within five seconds quits at once, as in all programs, see `TBESC.INC`.

**Press space and wait:** as soon as nothing moves, the same picture is calculated again with
16 rays for each pixel, tile by tile. All edges become smooth.

The line at the bottom: pictures and thousands of rays per second, reflections, transputers.

## How it works

- The root moves the balls and sends the whole scene to all transputers, that is less than
  2 KB. The transputers know nothing about scenes, only about balls: place, radius, colour,
  mirror. A new scene is a new PROC in `SCENES.INC`.
- The picture has tiles of 16 x 8 pixels. Every transputer estimates how expensive each tile
  is and deals them out like cards. All get the same result, so nobody has to ask for work.
- While the PC still gets one picture, the transputers calculate the next one.
- `TRACER.INC` follows the rays. A ray that hits a ball asks if there is another ball between
  it and the sun, then it goes on in the new direction until it finds the sky, the floor or no
  more reflections. The floor reflects the balls, too.
- What needs no search is calculated line by line: the squares of the floor, the edges of the
  shadows on it, the sky.
- `KERNEL.INC` has the two loops over all balls in assembler.
- The colours of the scenes are mixed out of 248 fixed ones with a pattern of 4 x 4 pixels
  (`PALETTE.INC`, `NEAREST.INC`).
- The root compares each tile with the picture before, only what has changed goes to the PC.

`BUILD` makes `BIN\RAYTRACE.BTL` and `BIN\RAYTRACE.RSC`, it needs `TBLIB` next to this directory.
