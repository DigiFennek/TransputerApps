TBLIB 1.7 - common parts of all programs for the TransputerBox

LIB        the parts, a program takes them with #INCLUDE
DEMO       a small program for each part, to read and to copy from
BIN        the demos, ready to start: iserver /sb tbmouse.btl
BUILD.BAT  builds all demos, BUILD TBMOUSE only one (in small letters: build tbmouse)
CLEAN.BAT  deletes what BUILD leaves in DEMO

LIB
TBNET.INC   describes the network that was found
TBESC.INC   ESC five times cleans up and ends a program at once
TBEXIT.INC  cleans up at the end: silence, text mode and what the program adds
TBFIND.INC  finds all transputers and how they are connected
TBFONT.INC  letters in three looks: tiny, plain and large
TBLOAD.INC  loads one program into all of them and starts it
TBSTART.INC find, load and start in one call, says what is wrong
TBLINK.INC  links of the root while the network is explored
TBMENU.INC  the whole menu: paints it, knows keys and mouse, tells what has changed
TBMIDI.INC  plays .MID files with the AdLib card, needs TBSOUND
TBMOUSE.INC mouse of the PC through iserver, for any size of the picture
TBPOINT.INC paints a pointer for the mouse
TBSOUND.INC AdLib card (OPL2) through iserver: instruments, notes and drums
TBTILES.INC cuts a picture into tiles for any number of workers
TBVESA.INC  256 colours from 320 x 200 to 1280 x 1024 through iserver, needs TBVGA
TBVGA.INC   VGA registers, colours and interrupts of the PC
TBWORM.INC  the worm as a table, made from WORM.ASM
WORM.ASM    source of the worm

DEMO
TBFIND     finds all transputers, shows memory and wires        TBFIND TBNET TBWORM TBLINK
TBSTART    loads a program into all transputers, they answer    TBSTART TBLOAD
TBTILES    all transputers paint a moving picture               TBTILES
TBVGA      a picture with 320 x 200, its colours turn           TBVGA
TBVESA     which sizes the card has, test picture (VESATEST)    TBVESA
TBPOST     300 stars, many small parts without a wait           TBVESA, tb.screen.post
TBMOUSE    the mouse leaves a trail, space: steps for games     TBMOUSE
TBPOINT    a mouse pointer over a picture                       TBPOINT
TBFONT     all letters in their three looks                     TBFONT
TBMENU     a menu for keys and mouse                            TBMENU TBFONT
TBESC      ESC for pause, five times for the end                TBESC
TBSOUND    a song with the AdLib card, then a small piano       TBSOUND TBESC
TBMIDI     plays TBMIDI.MID or your own file, see below         TBMIDI TBSOUND TBESC
TBEXIT     a picture and a tone, one call ends both             TBEXIT

TBFIND, TBSTART and TBTILES use the whole box, all others only the root transputer.

How a program finds LIB: put it into ISEARCH, see BUILD.BAT. The programs next to TBLIB use
..\..\TBLIB\LIB\

A program needs hostio.inc, hostio.lib, xlink.lib and then TBNET, TBWORM, TBLINK,
TBFIND, TBLOAD and TBSTART in this order. tb.start does everything: it fills the table
net and starts the program in all transputers. That program is a file of its own.
See TBSTART.OCC and TBSTARTW.OCC in DEMO.

Limits: 64 transputers, 15 steps from the root.

TBVESA: tb.screen.write, send, area and rows return when the PC has everything. Programs
with many small parts use tb.screen.post instead: it does not wait. tb.screen.answers has to
run in parallel, it reads the answers and waits for the last ones at the end. Keyboard and
mouse only after that. The comment in TBVESA.INC shows how, DISPLAY.INC of MANDEL does it.

TBMENU: the same menu for all programs, in the colours of each one. The program says which lines
there are, and sends the pixels to the PC. TBMENU does the rest. CHESS is the exception: there one
transputer has the game and another one the picture, so it paints its menu itself and only takes
tb.menu.line and tb.menu.box.

TBFONT: all looks have the same characters: digits, capital letters and + - . : > / ! ? , = *
Tiny has 3 x 5 pixels, plain 5 x 7, and large is plain twice as big. TBMENU needs TBFONT.INC
before it. It takes plain or large letters. VOXEL and FLIGHT have the tiny ones, with
tb.menu.font. NETMAP and CHESS have letters of their own.

TBMIDI: plays .MID files of type 0 and 1. The demo takes a file of yours:
    iserver /sb tbmidi.btl song.mid
Keys 1 to 9, 0 and Q to T turn the channels off and on, cursor up and down change the speed,
ENTER is the end. The card has six voices at once and five drums (channel 10), the 128 usual
instruments share 32 sounds. In a program a channel can be silent until something happens: the
music goes on, tb.midi.mute lets you hear it or not. In CHIPMAN the tune joins in when the game
starts. A file can bring its own AdLib sounds along, other players skip them. The comment in
TBMIDI.INC tells how, and which controllers it knows.

ESC is the same in all programs: once opens the menu and makes a pause, again closes it.
Five times within five seconds ends the program at once. The comment in TBESC.INC shows how.

The way out is the same too: tb.exit.start at the beginning, tb.exit at the end. TBSOUND and
TBVESA put on its list what has to be done, and tb.escape calls it when ESC comes five times.
So TBEXIT.INC has to be included before them.
