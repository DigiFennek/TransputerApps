# Dolphin

A dolphin on its way through the seas. Written in occam 2 for the TransputerBox.

![Dolphin](DOLPHIN.PNG)

(The bay. Picture from the simulated network the program was developed with.)

**Level 1, the warm bay.** Deep in the bay a gate of crystal closes a cave. It hums a
song, and three shells know its notes. Sing to them in the right order.

- **Sing** to everything. Shells answer, fish come along, jellyfish fall asleep.
- **Breathe:** the bar at the top is your air. It fills at the surface. Three short notes warn
  you when it gets low, and they come faster the less is left.
- **Jellyfish** sting, that costs air.
- The lamps on the gate show the song from top to bottom. Sing to the gate to hear it
  again. A wrong shell starts the song from the beginning.

**Level 2, the open sea.** Three calves got lost. Sing to them and they come along, and
each one knows where another one is. East of here an island is in the way, with a tunnel
below it. The current in there is too strong for one dolphin, but not for four.

- **Sharks** hunt you if you come near. The song makes them dizzy for some seconds.
- **Currents** take you along, the bright lines show where.

**Level 3, the dark cave.** It is pitch dark, only the song lights up the walls for a
moment. Three crystals sleep in the tunnels. Wake them, then the gate in the east opens.

- **Air** comes out of the ground in some places. Stay in the bubbles.
- **Eyes** in the dark belong to sharks.
- A crystal that is awake shines, so you find your way back.

**Level 4, the ice water.** A thick roof of ice lies on the sea, only in the holes there is
air. In the east a wall of ice closes the way. Break the thin ice in three places at full
speed, then light falls in and the wall melts.

- **Thin ice** glitters. Take a run from below, or fall on it.
- **Icicles** fall down if you swim below them. The song brings them down from afar.
- The cold water needs more air.

**Level 5, the sunken city.** Temples older than the songs. A golden sun lies between the
columns. Bring it to the three bowls, then fires wake and the door of bronze opens.

- **The sun** follows your song for some seconds, sing again to keep it. You can also push
  it with your nose. If something hurts you, it falls down.
- **Stones** fall from the old roofs if you swim below them.

**Level 6, the time travel.** Today this sea is empty, and rocks cut it into pieces. Each
ring leads to the same place long ago, when it was full of life. What you wake there has
grown up today, and three of them open the door.

- **Rings** glitter. Swim through one: today is blue, long ago is green.
- **Sprouts** glitter like the rings. Find three of them long ago and sing to them.
- A rock that closes the way today may not be there long ago, and the other way round.

**Level 7, the machine.** The voice of the sea was a computer with 28 cores, and it sleeps.
Wake all of them, then the silence is over and the way leads home.

- **The golden root** comes first. Another core only wakes if it has a link to one that is
  awake already. A core that wakes by your song wakes a neighbour as well.
- **Sing again** to a core that is awake: it tries to wake one more neighbour.
- **Shadows** put cores to sleep. One song and a shadow is gone for good.
- The music and the light come back, a little with each core.

At the end the dolphin swims by itself for a minute. After that the bay is yours, without
any danger. Behind the cave in the east the story begins again.

## Start

    cd BIN
    iserver /sb dolphin.btl

| Key                      | Action                      |
|--------------------------|-----------------------------|
| Cursor keys or W A S D   | swim, two keys: diagonal    |
| Space or Ctrl            | faster                      |
| Enter, E or X            | sing                        |
| 1, 2, 3, 4, 5, 6, 7      | go to this level            |
| T                        | show pictures per second    |
| M                        | sound on and off            |
| ESC                      | menu and pause, again: back |
| ESC five times           | ends the game at once       |

With the mouse: the dolphin swims to the pointer, the farther away the faster. Left button:
faster, right button: sing. Keys and mouse can be mixed. In the menu the pointer selects a
line and the left button takes it, the right button closes the menu.

For a high jump: dive, then come up fast. From deep enough it gets over the rock.

## Needs

- DOSBox with `machine=svga_s3`: the game uses its screen mode #150 (320 x 200, 256
  colours, long lines) and 2 MB of video memory.
- Many transputers. They paint the bay at the start, with 27 workers it takes some
  seconds, with two or three it takes minutes. For each
  new level they do it again, with a text on the screen meanwhile.

## Build

Needs the occam 2 toolset (IMS D7205), a `make` and `TBLIB` with `TBEXIT.INC` next to
`DOLPHIN`. `BUILD` creates `BIN\DOLPHIN.BTL` and `BIN\DOLPHIN.RSC`, `CLEAN` deletes the
intermediate files in `SRC`.

The compiler needs more than 2 MB of memory for `ROOT.OCC`.

## Music

`BIN\DOLPHIN1.MID` to `DOLPHIN8.MID`, one for each level. Channels 1 to 3 are the pad, and the bells
on 4, 5, 6, 7, 8, 9 and 11 join in with the cores. Other .MID files with these names play as well,
all of them together can have 9 KB. Without them there are only the noises.

## How it works

- **Network:** only the root is booted by `iserver`. It explores the network and loads
  `DOLPHIN.RSC` into all transputers it finds, see `TBLIB`.
- **Bay:** the workers calculate its 432 lines of 1280 pixels, and 153 pictures of the
  dolphin in different directions.
- **Scrolling:** the whole bay is in the video memory, three times. One is shown, in the
  next one only what has moved is changed. Then the card shows that one, from the new
  place. So scrolling costs one packet and nothing flickers.
- **Sending:** iserver wants a packet for each part of a line, more than a hundred for
  each picture. All packets of a picture go over the link with one output, while the next
  picture is already calculated.
- **Light:** the rays, the glitter and the light on the sand move by changing colours.
- **Levels:** colours, ground, fish, shells, song and texts are data in `LEVEL.INC`.
- **Cave:** 30 lamps nobody can see, each with seven colours of its own, and each pixel
  belongs to one of the nearest four. The song lights up the walls only by changing colours.
- **Time travel:** both times are in the same world, left and right. A ring moves dolphin
  and view by half a world, and the colours get another tint.
- **Machine:** each core has two colours of its own, so it can glow without sending a pixel.
- **Mouse:** one packet with each picture asks for its place and the buttons.
- **Menu:** the picture stands still meanwhile, only the lines that change are sent.
