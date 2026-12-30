-- DISPLAY.INC - VGA with 256 colours and keyboard of the PC through iserver
-- needs VOXEL.INC, TBVGA.INC, TBSOUND.INC, TBMOUSE.INC, TBESC.INC, WIND.INC, hostio and msdos

--{{{  PROC pc.display
PROC pc.display (CHAN OF SP fs, ts, CHAN OF PICTURES from.root, CHAN OF ORDERS to.root)
  VAL block.size IS 500 :            -- fits into one packet
  VAL video      IS #10(INT16) :
  VAL sequencer  IS #3C4(INT16) :
  VAL crtc       IS #3D4(INT16) :

  #INCLUDE "tbexit.inc"
  #INCLUDE "tbvga.inc"
  #INCLUDE "tbsound.inc"
  #INCLUDE "wind.inc"
  #INCLUDE "tbmouse.inc"
  #INCLUDE "tbesc.inc"
  --{{{  PROC mix
  PROC mix (VAL []INT a, b, VAL INT part, all, []INT rgb)
    -- part = 0: a, part = all: b
    SEQ i = 0 FOR 3
      rgb[i] := ((a[i] * (all - part)) + (b[i] * part)) / all
  :
  --}}}
  --{{{  PROC init.palette
  PROC init.palette ()
    -- red, green, blue: 0 .. 63
    VAL sky.pos IS [0, 7, 17, 27, 38, 47] :
    VAL sky.rgb IS [[63, 61, 42], [63, 48, 22], [60, 31, 19], [41, 18, 31], [18, 13, 37], [6, 7, 26]] :
    VAL mist IS [62, 45, 24] :
    -- in the shadow, in between, in the sun
    VAL dark  IS [[ 3, 11, 10], [ 9,  6, 14], [22, 15, 12], [20, 20, 36], [ 3,  8, 24]] :
    VAL medium IS [[17, 33,  9], [33, 20, 16], [50, 37, 19], [45, 41, 50], [22, 20, 34]] :
    VAL light IS [[46, 50, 14], [60, 41, 25], [63, 56, 34], [63, 61, 55], [63, 54, 26]] :
    [3]INT rgb, misty :
    SEQ
      --{{{  sky
      SEQ s = 0 FOR 5
        SEQ i = sky.pos[s] FOR (sky.pos[s + 1] - sky.pos[s]) + 1
          SEQ
            mix (sky.rgb[s], sky.rgb[s + 1], i - sky.pos[s], sky.pos[s + 1] - sky.pos[s], rgb)
            tb.colour (i, rgb)
      --}}}
      --{{{  surfaces
      SEQ s = 0 FOR surfaces
        SEQ l = 0 FOR light.colours
          SEQ
            IF
              l < 2
                mix (dark[s], medium[s], l, 2, rgb)
              TRUE
                mix (medium[s], light[s], l - 2, 2, rgb)
            SEQ m = 0 FOR mist.colours
              SEQ
                mix (rgb, mist, m, mist.colours - 1, misty)
                tb.colour (sky.colours + ((((s * mist.colours) + m) * light.colours) + l), misty)
      --}}}
      --{{{  instruments
      tb.colour (hud.back, [4, 5, 16])
      tb.colour (hud.text, [63, 56, 24])
      tb.colour (hud.sight, [63, 63, 48])
      tb.colour (hud.mark, [20, 58, 24])
      tb.colour (hud.mark + 1, [58, 24, 20])
      tb.colour (hud.mark + 2, [63, 58, 20])
      tb.colour (hud.edge, [24, 24, 38])
      --}}}
  :
  --}}}

  INT keys, pressed, last.code :     -- pressed: since the last picture
  BOOL running, menu :               -- menu: it is open

  --{{{  PROC read.keyboard
  PROC read.keyboard ()
    -- iserver only reports typed characters. The keyboard port also tells when
    -- a key is released, so keys can be held, even several at the same time
    BYTE value, result :
    INT code, bit, opposite :
    SEQ
      dos.port.read (fs, ts, #60(INT16), value, result)
      code := INT value
      IF
        code = last.code
          SKIP
        TRUE
          SEQ
            last.code := code
            IF
              code < #80
                tb.escape (code)             -- five times: the end
              TRUE
                SKIP
            opposite := 0
            CASE code /\ #7F
              #11, #48               -- W, up
                SEQ
                  bit := key.dive
                  opposite := key.climb
              #2C, #15, #50          -- Y, Y on a US keyboard, down
                SEQ
                  bit := key.climb
                  opposite := key.dive
              #1E, #4B               -- A, left
                SEQ
                  bit := key.left
                  opposite := key.right
              #1F, #4D               -- S, right
                SEQ
                  bit := key.right
                  opposite := key.left
              #02, #4A               -- 1, keypad -
                SEQ
                  bit := key.slow
                  opposite := key.fast
              #03, #4E               -- 2, keypad +
                SEQ
                  bit := key.fast
                  opposite := key.slow
              #14                    -- T
                bit := key.show
              #13                    -- R
                bit := key.rows
              #32                    -- M
                SEQ
                  bit := 0
                  IF
                    code < #80
                      wind.on.off ()
                    TRUE
                      SKIP
              #23, #3B               -- H, F1
                bit := key.menu
              #1C, #39               -- Enter, space
                bit := key.choose
              #01                    -- ESC
                IF
                  menu
                    bit := key.back
                  TRUE
                    bit := key.menu
              ELSE
                bit := 0
            IF
              (code /\ #80) = 0
                SEQ
                  keys := (keys /\ (~ opposite)) \/ bit
                  pressed := pressed \/ bit
              TRUE
                keys := keys /\ (~ bit)
  :
  --}}}

  --{{{  mouse
  BOOL mouse :                       -- there is one
  INT mouse.x, mouse.y, last.buttons :

  --{{{  PROC centre
  PROC centre ()
    -- the mouse is a stick now: into the middle, with the same way to all sides
    [dos.interrupt.regs.size]BYTE regs :
    IF
      mouse
        SEQ
          tb.mouse.call (#07, 120, 520, regs)          -- the driver counts columns twice
          tb.mouse.call (#04, 320, 100, regs)
      TRUE
        SKIP
  :
  --}}}
  --{{{  PROC put.pointer
  PROC put.pointer ([]BYTE screen, VAL INT rows)
    -- a small one, the pixels are large
    VAL arrow IS ["1    ", "11   ", "111  ", "1111 ", "11111", "111  ", "1    "] :
    VAL times IS rows / 100 :
    SEQ r = 0 FOR SIZE arrow
      SEQ i = 0 FOR SIZE arrow[r]
        VAL x IS (mouse.x / 2) + i :
        VAL y IS (mouse.y / 2) + r :
        IF
          (arrow[r][i] = ' ') OR ((x >= 160) OR (y >= 100))
            SKIP
          TRUE
            SEQ j = y * times FOR times
              screen[((((x /\ 1) * rows) + j) * row.bytes) + (x >> 1)] := BYTE hud.text
  :
  --}}}
  --{{{  PROC read.mouse
  PROC read.mouse ()
    INT buttons :
    IF
      mouse
        SEQ
          tb.mouse.look (mouse.x, mouse.y, buttons)
          VAL new IS buttons /\ (~ last.buttons) :
          IF
            (new /\ 1) <> 0
              pressed := pressed \/ key.click
            ((new /\ 2) <> 0) AND menu
              pressed := pressed \/ key.back
            TRUE
              SKIP
          keys := keys /\ (~ (key.left.button \/ key.right.button))
          IF
            menu
              last.buttons := buttons
            (last.buttons /\ #100) <> 0          -- this was the click that closed the menu
              IF
                buttons = 0
                  last.buttons := 0
                TRUE
                  SKIP
            TRUE
              SEQ
                last.buttons := buttons
                IF
                  (buttons /\ 1) <> 0
                    keys := keys \/ key.left.button
                  (buttons /\ 2) <> 0
                    keys := keys \/ key.right.button
                  TRUE
                    SKIP
      TRUE
        SKIP
  :
  --}}}
  --}}}

  VAL words IS block.size / 4 :
  [max.picture]BYTE picture :
  [max.picture / 4]INT before :      -- this is on the screen, if it is known
  BOOL known :
  [n.orders]INT orders :
  INT rows, old.rows, length :
  [n.sounds]INT hear :

  --{{{  PROC get.picture
  PROC get.picture ()
    -- waits for the next one. If that takes long, look at the keyboard
    VAL long IS 1562 :               -- 0.1 seconds
    BOOL waiting :
    INT now :
    TIMER clock :
    SEQ
      waiting := TRUE
      WHILE waiting AND running
        SEQ
          clock ? now
          ALT
            from.root ? hear; rows; length::picture
              waiting := FALSE
            clock ? AFTER now PLUS long
              read.keyboard ()
  :
  --}}}
  SEQ
    so.write.string.nl (fs, ts, "  W dive   Y climb   A left   S right   (or cursor keys)")
    so.write.string.nl (fs, ts, "  1 slower  2 faster   R resolution")
    so.write.string.nl (fs, ts, "  T show transputers   M sound   ESC menu")
    so.write.string.nl (fs, ts, "  Mouse: direction, its buttons: speed")
    so.write.string.nl (fs, ts, "")
    so.write.string.nl (fs, ts, "All transputers are building the landscape ...")
    tb.exit.start ()
    start.wind ()
    keys := 0
    pressed := 0
    last.code := 0
    tb.escape.start ()
    running := TRUE
    menu := FALSE
    known := FALSE
    read.keyboard ()                 -- forget the Enter key
    keys := 0
    pressed := 0
    running := TRUE
    old.rows := 0
    get.picture ()     -- arrives when all landscapes are ready
    keys := 0
    pressed := 0
    --{{{  VGA: 320 x 200, 256 colours, chain 4 off
    tb.exit.text (tb.exit.screen)
    tb.interrupt (video, #0013, 0, 0, 0)
    init.palette ()
    tb.port (sequencer, 4, #06)
    tb.port (crtc, #14, #00)
    tb.port (crtc, #17, #E3)
    --}}}
    mouse.x := 160
    mouse.y := 100
    last.buttons := 0
    tb.mouse.find (320, 200, mouse)
    centre ()
    WHILE running
      SEQ
        --{{{  orders
        read.mouse ()
        orders[o.keys] := keys
        IF
          sound
            orders[o.keys] := keys \/ key.sound
          TRUE
            SKIP
        orders[o.pressed] := pressed
        orders[o.mouse] := -1
        IF
          mouse
            orders[o.mouse] := mouse.x \/ (mouse.y << 16)
          TRUE
            SKIP
        pressed := 0
        to.root ! orders
        --}}}
        wind (hear)
        --{{{  menu
        IF
          (hear[s.menu] <> 0) = menu
            SKIP
          menu
            SEQ
              menu := FALSE
              known := FALSE
              centre ()
              last.buttons := #103
          TRUE
            SEQ
              menu := TRUE
              keys := 0              -- whoever leaves DOSBox may have let go a key there
              last.buttons := 3      -- a button may still be down
              IF
                mouse
                  [dos.interrupt.regs.size]BYTE regs :
                  tb.mouse.call (#07, 0, 639, regs)
                TRUE
                  SKIP
        IF
          menu AND mouse
            put.pointer (picture, rows)
          TRUE
            SKIP
        IF
          rows <> old.rows
            known := FALSE
          TRUE
            SKIP
        --}}}
        --{{{  100 rows: the VGA shows each row four times instead of twice
        IF
          rows = old.rows
            SKIP
          rows = 100
            tb.port (crtc, 9, #43)
          TRUE
            tb.port (crtc, 9, #41)
        old.rows := rows
        --}}}
        --{{{  picture to the screen, look at the keyboard in between
        VAL half.size IS rows * row.bytes :
        SEQ half = 0 FOR 2
          SEQ
            -- planes 0 and 1 are the even pixels, planes 2 and 3 the odd pixels
            tb.port (sequencer, 2, 3 << (half * 2))
            SEQ i = 0 FOR half.size / block.size
              VAL offset IS i * block.size :
              VAL first IS (half * (half.size / 4)) + (i * words) :
              VAL block IS [picture FROM (half * half.size) + offset FOR block.size] :
              INT sent :
              BYTE result :
              BOOL same :
              SEQ
                --{{{  behind the menu most of the picture stays the same
                same := known
                IF
                  known
                    VAL [max.picture / 4]INT picture.4 RETYPES picture :
                    INT difference :
                    SEQ
                      difference := 0
                      SEQ w = first FOR words
                        difference := difference \/ (picture.4[w] >< before[w])
                      same := difference = 0
                  TRUE
                    SKIP
                --}}}
                IF
                  same
                    SKIP
                  TRUE
                    dos.send.block (fs, ts, #A0000000(INT32) + (INT32 offset), block, sent, result)
                IF
                  (i /\ 7) = 7
                    read.keyboard ()
                  TRUE
                    SKIP
        --}}}
        IF
          menu
            VAL [max.picture / 4]INT picture.4 RETYPES picture :
            SEQ
              before := picture.4
              known := TRUE
          TRUE
            SKIP
        tb.interrupt (#21(INT16), #0C00, 0, 0, 0)      -- empty the keyboard buffer
        get.picture ()
        IF
          hear[s.switch] <> 0
            wind.on.off ()
          TRUE
            SKIP
        IF
          hear[s.quit] <> 0
            running := FALSE
          TRUE
            SKIP
    tb.clean ()                      -- silence and text
    so.write.string.nl (fs, ts, "Landed.")
    tb.exit ()
:
--}}}
