-- MENU.INC - MENU.C as a window over the picture, like in RAYTRACE, and the choice of another
-- scenery
-- needs ITEMS.INC, FONT.INC, SCREEN.INC, SOUND.INC and TBMENU.INC

VAL files.max IS 24 :
VAL files.lines IS 10 :              -- at once in the menu
[files.max][16]BYTE file.name :      -- with spaces at the end
INT files, file.now :                -- file.now: this one is loaded
INT file.page :                      -- the first one in the menu
BOOL load.failed :                   -- the last choice was not a scenery
INT active :                         -- the menu on the screen
INT chosen :                         -- its line
BOOL quit :
INT load :                           -- number of the file to load, -1: none
[wide * high]BYTE behind :           -- the picture without the menu
INT c.black, c.white, c.gold :       -- colours that this picture does not need

VAL menu.step IS 13 :                -- from one line to the next
VAL menu.wide IS 166 :
VAL menu.head IS 18 :
VAL menu.x    IS (wide - menu.wide) / 2 :

--{{{  INT FUNCTION lines.of
INT FUNCTION lines.of (VAL INT menu)
  INT n :
  VALOF
    IF
      menu <> files.menu
        n := menu.first[menu + 1] - menu.first[menu]
      files > files.lines
        n := smaller (files - file.page, files.lines) + 2
      TRUE
        n := files + 1
    RESULT n
:
--}}}
--{{{  INT FUNCTION what.of
INT FUNCTION what.of (VAL INT line)
  -- what does this line of the menu do?
  INT what :
  VALOF
    IF
      active <> files.menu
        what := menu.items[menu.first[active] + line][1]
      line = (lines.of (active) - 1)
        what := o.mainmenu
      line >= smaller (files - file.page, files.lines)
        what := o.more
      TRUE
        what := o.file + (file.page + line)
    RESULT what
:
--}}}
--{{{  INT FUNCTION top.of
INT FUNCTION top.of (VAL INT lines) IS (high - ((menu.head + 6) + (lines * menu.step))) / 2 :
--}}}
--{{{  PROC text
PROC text (VAL INT x, y, ink, VAL []BYTE string)
  -- into the canvas
  SEQ i = 0 FOR SIZE string
    VAL c IS INT string[i] :
    INT n :
    SEQ
      IF
        (c >= (INT '0')) AND (c <= (INT '9'))
          n := c - (INT '0')
        (c >= (INT 'A')) AND (c <= (INT 'Z'))
          n := (c - (INT 'A')) + 10
        c = (INT '-')
          n := 37
        c = (INT ':')
          n := 39
        c = (INT '>')
          n := 40
        c = (INT ' ')
          n := -1
        TRUE
          n := 38
      IF
        n < 0
          SKIP
        TRUE
          SEQ j = 0 FOR 7
            VAL bits IS font[n][j] :
            SEQ k = 0 FOR 5
              IF
                ((bits >> (4 - k)) /\ 1) <> 0
                  canvas[((y + j) * wide) + ((x + (i * 6)) + k)] := BYTE ink
                TRUE
                  SKIP
:
--}}}
--{{{  PROC bar
PROC bar (VAL INT x, y, size, lines, colour)
  SEQ j = y FOR lines
    SEQ i = x FOR size
      canvas[(j * wide) + i] := BYTE colour
:
--}}}
--{{{  BOOL FUNCTION is.set
BOOL FUNCTION is.set (VAL INT what)
  BOOL on :
  VALOF
    CASE what
      o.verycomplex
        on := complexity = very.complex
      o.complex
        on := complexity = complex
      o.sparse
        on := complexity = sparse
      o.verysparse
        on := complexity = very.sparse
      o.dynamic
        on := dynamic
      o.cockpit
        on := cockpit.on
      o.clouds
        on := clouds
      o.grounddots
        on := dots
      o.nowinds
        on := winds = 0
      o.lightwinds
        on := winds = 1
      o.strongwinds
        on := winds = 2
      o.easycontrol
        on := easy
      o.adlibsound
        on := sound.on
      o.landme
        on := land.me
      o.autopilot
        on := pilot.on
      o.collision
        on := collision
      ELSE
        IF
          (what >= o.frontview) AND (what <= o.spotview)
            on := view.mode = (what - o.frontview)
          what >= o.file
            on := (what - o.file) = file.now
          TRUE
            on := FALSE
    RESULT on
:
--}}}
--{{{  PROC draw.menu
PROC draw.menu ()
  VAL lines IS lines.of (active) :
  VAL top IS top.of (lines) :
  VAL tall IS (menu.head + 6) + (lines * menu.step) :
  --{{{  PROC title
  PROC title (VAL []BYTE string)
    -- in the middle
    INT size :
    SEQ
      size := SIZE string
      WHILE (size > 1) AND (string[size - 1] = ' ')
        size := size - 1
      text ((wide - (size * 6)) / 2, top + 6, c.gold, [string FROM 0 FOR size])
  :
  --}}}
  SEQ
    canvas := behind
    bar (menu.x, top, menu.wide, tall, c.gold)
    bar (menu.x + 1, top + 1, menu.wide - 2, tall - 2, c.black)
    IF
      active <> files.menu
        title (menu.title[active])
      load.failed
        title ("THAT IS NOT A SCENERY")
      TRUE
        title ("LOAD SCENERY")
    SEQ i = 0 FOR lines
      VAL y IS (top + menu.head) + (i * menu.step) :
      VAL what IS what.of (i) :
      INT ink :
      SEQ
        ink := c.white
        IF
          (i = chosen) AND (what >= o.exitmenu)
            SEQ
              bar (menu.x + 6, y, menu.wide - 12, menu.step, c.gold)
              ink := c.black
          TRUE
            SKIP
        IF
          what = o.text
            text (menu.x + 11, y + 3, ink, menu.text[menu.first[active] + i])
          active <> files.menu
            text (menu.x + 28, y + 3, ink, [menu.text[menu.first[active] + i] FROM 0 FOR 21])
          what = o.mainmenu
            text (menu.x + 28, y + 3, ink, "MENU              ESC")
          what = o.more
            text (menu.x + 28, y + 3, ink, "MORE FILES")
          TRUE
            SEQ
              text (menu.x + 28, y + 3, ink, file.name[what - o.file])
              IF
                i < 9
                  text (menu.x + 148, y + 3, ink, [BYTE ((INT '1') + i)])
                TRUE
                  SKIP
        IF
          what >= o.verycomplex
            VAL on IS is.set (what) :
            SEQ j = y + 2 FOR 9
              [wide]BYTE dots RETYPES [canvas FROM j * wide FOR wide] :
              tb.menu.box (dots, 0, j, menu.x + 12, y + 2, 9, on, ink, -1)
          TRUE
            SKIP
:
--}}}
--{{{  PROC ask.key
PROC ask.key (INT what)
  -- which line belongs to the key? It does not matter in which menu it is
  SEQ
    what := o.none
    SEQ i = 0 FOR SIZE menu.items
      IF
        menu.items[i][0] = key
          what := menu.items[i][1]
        TRUE
          SKIP
:
--}}}
--{{{  PROC do.item
PROC do.item (INT what)
  -- checkSettings. If the menu has to go, what is o.exitmenu afterwards
  CASE what
    o.verycomplex
      complexity := very.complex
    o.complex
      complexity := complex
    o.sparse
      complexity := sparse
    o.verysparse
      complexity := very.sparse
    o.dynamic
      dynamic := NOT dynamic
    o.exitdos
      SEQ
        quit := TRUE
        what := o.exitmenu
    o.cockpit
      cockpit.on := NOT cockpit.on
    o.nowinds
      winds := 0
    o.lightwinds
      winds := 1
    o.strongwinds
      winds := 2
    o.grounddots
      dots := NOT dots
    o.clouds
      clouds := NOT clouds
    o.easycontrol
      easy := NOT easy
    o.autopilot
      SEQ
        pilot.on := NOT pilot.on
        land.me := FALSE
    o.landme
      SEQ
        land.me := NOT land.me
        pilot.on := FALSE
    o.collision
      collision := NOT collision
    o.adlibsound
      BOOL on :
      SEQ
        on := NOT sound.on
        switch.sound (on)
    o.mainmenu
      active := main.menu
    o.views
      active := views.menu
    o.scenery
      active := scenery.menu
    o.winds
      active := winds.menu
    o.settings
      active := settings.menu
    o.help
      active := help.menu
    o.more
      IF
        (file.page + files.lines) < files
          file.page := file.page + files.lines
        TRUE
          file.page := 0
    o.about
      active := about.menu
    o.files
      SEQ
        active := files.menu
        file.page := 0
    ELSE
      IF
        (what >= o.frontview) AND (what <= o.spotview)
          SEQ
            view.mode := what - o.frontview
            new.view := TRUE
        what >= o.file
          SEQ
            load := what - o.file
            what := o.exitmenu
        TRUE
          SKIP
:
--}}}
--{{{  colours
--{{{  PROC find.colours
PROC find.colours ()
  -- three that the picture does not need. The lamps #F0 .. #F7 change by themselves
  [256]BOOL used :
  INT at :
  [3]INT found :
  SEQ
    SEQ i = 0 FOR 256
      used[i] := (i >= #F0) AND (i <= #F7)
    SEQ i = 0 FOR SIZE behind
      used[INT behind[i]] := TRUE
    at := 255
    SEQ i = 0 FOR 3
      SEQ
        WHILE used[at] AND (at > 0)
          at := at - 1
        found[i] := at
        used[at] := TRUE
    c.black := found[0]
    c.white := found[1]
    c.gold := found[2]
    add.colour (c.black, 2, 2, 4)
    add.colour (c.white, 63, 63, 63)
    add.colour (c.gold, 63, 50, 16)
:
--}}}
--{{{  PROC old.colour
PROC old.colour (VAL INT c)
  VAL at IS 3 * c :
  add.colour (c, (INT main.palette[at + 2]) >> 2, (INT main.palette[at + 1]) >> 2, (INT main.palette[at]) >> 2)
:
--}}}
--}}}
--{{{  PROC menu
PROC menu (CHAN OF FRAME frames, CHAN OF EVENTS events, VAL INT first)
  -- the game waits. Afterwards the picture and the mouse are as before
  TIMER clock :
  INT what, old.buttons, old.x, old.y, before.x, before.y :
  BOOL fifth, changed :
  --{{{  PROC up
  PROC up ()
    -- back to the menu before, on the line that opened this one
    INT from :
    SEQ
      from := active
      active := main.menu
      chosen := 0
      IF
        from = about.menu
          SEQ
            active := help.menu
            chosen := lines.of (help.menu) - 2
        TRUE
          SEQ i = 0 FOR lines.of (main.menu)
            IF
              ((what.of (i) - o.views) = (from - views.menu)) AND (from <= settings.menu)
                chosen := i
              (what.of (i) = o.files) AND (from = files.menu)
                chosen := i
              (what.of (i) = o.help) AND (from = help.menu)
                chosen := i
              TRUE
                SKIP
  :
  --}}}
  --{{{  PROC choose
  PROC choose (VAL BOOL go.on, VAL INT line, step)
    -- this one, or the next one that is not only text. go.on: from the chosen one
    VAL lines IS lines.of (active) :
    INT at :
    SEQ
      at := line
      IF
        go.on
          at := ((chosen + step) + lines) \ lines
        TRUE
          SKIP
      WHILE what.of (at) < o.exitmenu
        at := ((at + step) + lines) \ lines
      IF
        at <> chosen
          SEQ
            chosen := at
            changed := TRUE
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC use
  PROC use ()
    -- do it
    INT from :
    SEQ
      from := active
      IF
        what = o.mainmenu
          up ()
        TRUE
          SEQ
            do.item (what)
            IF
              (active <> from) OR (what = o.more)
                SEQ
                  chosen := -1
                  choose (FALSE, 0, 1)
              TRUE
                SKIP
      changed := TRUE
      IF
        quit
          what := o.exitmenu
        what = o.exitmenu
          SKIP
        TRUE
          ding ()
  :
  --}}}
  SEQ
    wait.events (events)
    before.x := mouse.x
    before.y := mouse.y
    mute.sound ()
    active := first
    file.page := 0
    chosen := -1
    choose (FALSE, 0, 1)
    --{{{  the picture as it is
    []BYTE dots RETYPES screen :
    behind := dots
    --}}}
    find.colours ()
    draw.menu ()
    IF
      have.mouse
        add.interrupt (#33, #04, 0, 320, 100, 0)
      TRUE
        SKIP
    add.questions (FALSE)
    ship (frames, events)
    wait.events (events)
    old.buttons := buttons
    old.x := mouse.x
    old.y := mouse.y
    what := o.none
    WHILE what <> o.exitmenu
      SEQ
        --{{{  a picture, 50 times in a second
        INT now :
        SEQ
          clock ? now
          clock ? AFTER now PLUS 300
        show.canvas (frames, events, have.mouse, c.black, c.white)
        add.sound (tb.queue.size)
        add.questions (FALSE)
        ship (frames, events)
        wait.events (events)
        --}}}
        what := o.none
        changed := FALSE
        --{{{  keyboard
        IF
          key < 0
            SKIP
          key = 27
            SEQ
              tb.escape.count (1, fifth)
              IF
                fifth
                  SEQ
                    quit := TRUE
                    what := o.exitmenu
                active = main.menu
                  what := o.exitmenu
                TRUE
                  SEQ
                    what := o.mainmenu
                    use ()
          key = 372
            choose (TRUE, 0, -1)
          key = 380
            choose (TRUE, 0, 1)
          (key = 13) OR (key = 32)
            SEQ
              what := what.of (chosen)
              use ()
          key = 377
            SEQ
              what := what.of (chosen)
              IF
                (what >= o.views) AND (what <= o.about)
                  use ()
                TRUE
                  what := o.none
          key = 375
            IF
              active = main.menu
                SKIP
              TRUE
                SEQ
                  what := o.mainmenu
                  use ()
          ((active = files.menu) AND (key >= (INT '1'))) AND (key < ((INT '1') + smaller (files - file.page, 9)))
            SEQ
              what := o.file + (file.page + (key - (INT '1')))
              use ()
          TRUE
            SEQ
              ask.key (what)
              IF
                what <> o.none
                  use ()
                TRUE
                  SKIP
        key := -1
        --}}}
        --{{{  mouse
        IF
          (NOT have.mouse) OR (what <> o.none)
            SKIP
          TRUE
            VAL x IS mouse.x / 2 :
            VAL click IS (buttons <> 0) AND (old.buttons = 0) :
            INT line, lines, top :
            SEQ
              lines := lines.of (active)
              top := top.of (lines)
              line := tb.menu.line (x, mouse.y, menu.x + 6, top + menu.head, menu.wide - 12, menu.step, lines)
              IF
                (buttons = 3) AND (old.buttons <> 3)
                  what := o.exitmenu
                line >= 0
                  IF
                    (what.of (line) >= o.exitmenu) AND (click OR ((mouse.x <> old.x) OR (mouse.y <> old.y)))
                      SEQ
                        choose (FALSE, line, 1)
                        IF
                          click
                            SEQ
                              what := what.of (line)
                              use ()
                          TRUE
                            SKIP
                    TRUE
                      SKIP
                click AND (tb.menu.line (x, mouse.y, menu.x, top, menu.wide, high - (2 * top), 1) < 0)
                  what := o.exitmenu                 -- beside it
                TRUE
                  SKIP
        old.buttons := buttons
        old.x := mouse.x
        old.y := mouse.y
        --}}}
        IF
          changed
            draw.menu ()
          TRUE
            SKIP
    --{{{  as before
    load.failed := FALSE
    mute.sound ()
    canvas := behind
    show.canvas (frames, events, FALSE, 0, 0)
    add.sound (tb.queue.size)
    old.colour (c.black)
    old.colour (c.white)
    old.colour (c.gold)
    mouse.x := before.x
    mouse.y := before.y
    buttons := 0
    IF
      have.mouse
        add.interrupt (#33, #04, 0, before.x, before.y, 0)
      TRUE
        SKIP
    ship (frames, events)
    clear.runs ()
    --}}}
:
--}}}
