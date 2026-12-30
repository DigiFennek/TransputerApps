# MANDEL

The Mandelbrot set on all transputers of the box, with VESA graphics and a mouse to zoom.
However many transputers there are and whatever the wiring is, the program finds them itself.

![MANDEL](MANDEL.PNG)

    cd BIN
    iserver /sb mandel.btl             640 x 480
    iserver /sb mandel.btl 800x600     320x200, 640x400, 640x480, 800x600 or 1024x768

All with 256 colours. If the graphics card does not have the mode, it is 320 x 200.
The root transputer needs 1 MB, there must be at least one more T8.

| Mouse, keys        |                                                         |
|--------------------|---------------------------------------------------------|
| left button, drag  | draw a frame, it fills the screen when you let go       |
| left click         | 4 times bigger around this point                        |
| right button       | back to the last view, or forget the frame              |
| Enter or +, -      | zoom in and out by 2                                    |
| cursor keys        | move by a quarter of the screen                         |
| Backspace or U     | back, up to 64 views                                    |
| W or Home          | the whole set                                           |
| 1, 2               | half or twice as many iterations                        |
| C                  | other colours                                           |
| I                  | line with the numbers on and off                        |
| ESC                | menu: choose a line with the cursor keys and Enter or click it. ESC again closes it |

The transputers go on with the picture behind the menu. ESC five times within five seconds
quits at once, as in all programs, see `TBESC.INC`.

You never have to wait: any new view stops the old one at once. Until the new pixels arrive
the old picture is shown in the new size.

## How it works

- The root cuts the picture into tiles of 32 x 16 pixels and gives them out, the middle first.
  Each transputer always has two of them, so it never waits for the next one.
- A worker calculates the border of a rectangle. If all of it belongs to the set, the inside
  does too, otherwise it cuts the rectangle into halves. The two biggest parts of the set are
  recognised by a formula.
- The loop is written in assembler (`KERNEL.INC`), with REAL32 as long as this is exact
  enough, with REAL64 when you zoom deeper. The end is at a zoom of about 1E13.
- The number of iterations grows with the zoom. If black areas look too round, press 2.
- Only parts of lines that have changed are sent to the PC. For 25 ms at a time they go out
  without a wait for each answer (`tb.screen.post`), then it looks at keyboard and mouse.

`BUILD` makes `BIN\MANDEL.BTL` and `BIN\MANDEL.RSC`, it needs `TBLIB` next to this directory.
