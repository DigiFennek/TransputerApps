-- DISPLAY.INC - VGA with 256 colours and keyboard of the PC through iserver
-- needs GRAPHICS.INC, FLYER.INC, TBMOUSE.INC, TBESC.INC, TBVGA.INC, TBSOUND.INC, ENGINE.INC, hostio and msdos

--{{{  PROC pc.display
PROC pc.display (CHAN OF SP fs, ts, CHAN OF PICTURES from.root, CHAN OF ORDERS to.root)
  VAL block.size IS 500 :            -- fits into one packet
  VAL video      IS #10(INT16) :
  VAL sequencer  IS #3C4(INT16) :
  VAL crtc       IS #3D4(INT16) :

  #INCLUDE "tbexit.inc"
  #INCLUDE "tbvga.inc"
  #INCLUDE "tbsound.inc"
  #INCLUDE "engine.inc"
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
    VAL sky.pos IS [0, 6, 16, 25, 35, 43] :
    VAL sky.rgb IS [[63, 61, 44], [63, 49, 25], [60, 33, 22], [42, 21, 33], [20, 17, 42], [8, 10, 32]] :
    VAL mist IS [60, 45, 29] :
    -- grass, rock, snow, water, marble, asphalt, roof, wood
    VAL dark   IS [[ 4, 12, 10], [11,  9, 17], [22, 24, 41], [ 5, 10, 26], [20, 17, 30], [ 8,  8, 14], [14,  5,  9], [10,  7,  9]] :
    VAL medium IS [[19, 34, 11], [35, 26, 24], [46, 43, 52], [23, 25, 42], [49, 43, 42], [22, 21, 26], [41, 15, 11], [31, 20, 12]] :
    VAL light  IS [[46, 50, 17], [60, 46, 32], [63, 61, 56], [63, 51, 31], [63, 61, 50], [37, 35, 35], [61, 31, 17], [53, 38, 23]] :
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
            CASE l
              0
                rgb := dark[s]
              1
                mix (dark[s], medium[s], 2, 3, rgb)
              2
                mix (medium[s], light[s], 1, 3, rgb)
              ELSE
                rgb := light[s]
            SEQ m = 0 FOR mist.colours
              SEQ
                mix (rgb, mist, m, mist.colours - 1, misty)
                tb.colour (sky.colours + ((((s * mist.colours) + m) * light.colours) + l), misty)
      --}}}
      --{{{  instruments
      tb.colour (hud.black, [2, 2, 5])
      tb.colour (hud.panel, [17, 16, 20])
      tb.colour (hud.edge, [31, 29, 33])
      tb.colour (hud.text, [63, 52, 20])
      tb.colour (hud.white, [60, 60, 56])
      tb.colour (hud.red, [62, 18, 14])
      tb.colour (hud.green, [20, 56, 24])
      tb.colour (hud.blue, [18, 34, 58])
      tb.colour (hud.brown, [38, 23, 11])
      tb.colour (hud.dark, [8, 8, 11])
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
              #2F                    -- V
                bit := key.view
              #32                    -- M
                SEQ
                  bit := 0
                  IF
                    code < #80
                      engine.on.off ()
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
  PROC put.pointer ([picture.size]BYTE screen)
    -- a small one, the pixels are large. Yellow is seen on all colours of the menu
    VAL arrow IS ["1    ", "11   ", "111  ", "1111 ", "11111", "111  ", "1    "] :
    SEQ r = 0 FOR SIZE arrow
      SEQ i = 0 FOR SIZE arrow[r]
        VAL x IS (mouse.x / 2) + i :
        VAL y IS (mouse.y / 2) + r :
        IF
          (arrow[r][i] = ' ') OR ((x >= xScreenWide) OR (y >= yScreenWide))
            SKIP
          TRUE
            plot (screen, x, y, hud.text)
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
  [picture.size]BYTE picture :
  [picture.size / 4]INT before :     -- this is on the screen, if it is known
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
            from.root ? hear; picture
              waiting := FALSE
            clock ? AFTER now PLUS long
              read.keyboard ()
  :
  --}}}
  [n.orders]INT orders :
  BOOL known :
  SEQ
    so.write.string.nl (fs, ts, "  W dive   Y climb   A left   S right   (or cursor keys)")
    so.write.string.nl (fs, ts, "  1 less power   2 more power")
    so.write.string.nl (fs, ts, "  V view: cockpit, tower, behind   T show transputers   M sound")
    so.write.string.nl (fs, ts, "  Mouse: stick, its buttons: power   ESC menu")
    so.write.string.nl (fs, ts, "")
    so.write.string.nl (fs, ts, "All transputers are building the Alps ...")
    tb.exit.start ()
    start.engine ()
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
    get.picture ()              -- arrives when the scenery is ready
    keys := 0
    pressed := 0
    --{{{  VGA: 320 x 200, 256 colours, chain 4 off
    tb.exit.text (tb.exit.screen)
    tb.interrupt (video, #0013, 0, 0, 0)
    init.palette ()
    tb.port (sequencer, 4, #06)
    tb.port (crtc, #14, #00)
    tb.port (crtc, #17, #E3)
    tb.port (crtc, 9, #43)              -- show each row four times: 100 rows
    --}}}
    --{{{  mouse
    mouse.x := 160
    mouse.y := 100
    last.buttons := 0
    tb.mouse.find (320, 200, mouse)
    centre ()
    --}}}
    WHILE running
      SEQ
        --{{{  orders for the pilot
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
        engine (hear)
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
            put.pointer (picture)
          TRUE
            SKIP
        --}}}
        --{{{  picture to the screen, look at the keyboard in between
        VAL half.size IS picture.size / 2 :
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
                    VAL [picture.size / 4]INT picture.4 RETYPES picture :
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
            VAL [picture.size / 4]INT picture.4 RETYPES picture :
            SEQ
              before := picture.4
              known := TRUE
          TRUE
            SKIP
        tb.interrupt (#21(INT16), #0C00, 0, 0, 0)      -- empty the keyboard buffer
        get.picture ()
        IF
          hear[s.switch] <> 0
            engine.on.off ()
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
