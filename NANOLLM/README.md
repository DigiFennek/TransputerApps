# Nano-LLM

A small language model for the TransputerBox, written in occam 2. It writes stories
for children, piece by piece, each piece calculated by all transputers together.

## Start

    cd BIN
    iserver /sb nanollm.btl

Write how a story begins and press Enter. Enter alone starts a new story, any key stops
it.

| Command | Action                                                                  |
|---------|-------------------------------------------------------------------------|
| `/t 8`  | courage from 0 to 20. 0: always the most likely piece, 10: as trained     |
| `/q`    | quit                                                                    |
| ESC     | shows the commands, deletes a line, or stops a story                     |

ESC five times within five seconds quits, as in all programs, see `TBESC.INC`.

## The model

`stories260K` by Andrej Karpathy, trained on the TinyStories data set: a Llama 2 with
260000 parameters, 5 layers, 8 heads and 512 pieces of text. `STORIES.BIN` and
`TOK512.BIN` in `BIN` are his files `stories260K.bin` and `tok512.bin`, unchanged.
The calculation follows his `run.c` (https://github.com/karpathy/llama2.c, MIT license).

## Build

Needs the occam 2 toolset (IMS D7205), a `make` and the directory `TBLIB` next to
`NANOLLM`. `BUILD` creates `BIN\NANOLLM.BTL` and `BIN\NANOLLM.RSC`, `CLEAN` deletes the
intermediate files in `SRC`.

## How it works

- **Loader:** only the root is booted by `iserver`. It explores the network and loads
  `NANOLLM.RSC` into all transputers it finds, see `TBLIB`. The wiring does not matter.
- **Distribution:** every worker keeps some rows of each matrix, about 40 KB with 27
  workers. The root reads the file and sends every row down the tree, the workers pick
  out their own.
- **Attention:** the memory of the model is shared by position: with 27 workers each
  one remembers every 27th piece. All compare the question with what they remember, the
  sums are added on the way up the tree.
- **Four steps per layer:** query, key and value - look back - mix the heads - think.
  For each step the root sends 64 or 128 numbers down and gets the answer back.
- **Slices:** the workers need little time to calculate, the way through the tree is what
  takes long. So the numbers travel in slices of 64 bytes: each transputer passes one on
  while the next one arrives. Sums come back in the same way.
- **Assembler:** the innermost loops in `KERNEL.INC` are written in assembler. There the
  CPU calculates the next addresses while the FPU still multiplies, so the FPU hardly
  ever waits.
- **Root:** text to pieces and back, normalization, and the choice of the next piece.
  Screen and keyboard run beside it, while the workers are busy, and the next slice is
  calculated while the last one is on its way.

At least 14 transputers are needed, or the model does not fit into 128 KB per worker.
With 14 a story ends after 143 pieces, from 21 on the full 512 are possible. All but
the root have to be T8, the root needs 1 MB.

## Files in SRC

| File          | Content                                               |
|---------------|-------------------------------------------------------|
| `NANOLLM.PGM` | only the root                                         |
| `ROOT.OCC`    | the root: loads the others, keyboard and screen       |
| `WORKER.OCC`  | runs in all the others                                |
| `LLM.INC`     | shape of the model, protocols                         |
| `SPLIT.INC`   | who keeps which rows                                  |
| `KERNEL.INC`  | the innermost loops, in assembler                     |
| `TREE.INC`    | numbers on their way through the tree                 |
| `ROOTKERN.INC`| the same for the root                                 |
| `THINK.INC`   | from one piece to the next, choice of the piece       |
| `MODEL.INC`   | reads and distributes the model                       |
| `TEXT.INC`    | text to pieces and back                               |
