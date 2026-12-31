-- MENU.INC - MENU.C as a window over the picture, like in RAYTRACE, and the choice of another
-- scenery
-- needs ITEMS.INC, SCREEN.INC, SOUND.INC and TBMENU.INC

VAL files.max IS 24 :
VAL files.lines IS 10 :              -- at once in the menu
[files.max][16]BYTE file.name :      -- with spaces at the end
INT files, file.now :                -- file.now: this one is loaded
INT file.page :                      -- the first one in the menu
BOOL load.failed :                   -- the last choice was not a scenery
INT active :                         -- the menu on the screen
BOOL quit :
INT load :                           -- number of the file to load, -1: none
[wide * high]BYTE behind :           -- the picture without the menu
INT c.black, c.white, c.gold :       -- colours that this picture does not need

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
--{{{  PROC make.menu
PROC make.menu ()
  -- another menu for the library
  VAL lines IS lines.of (active) :
  SEQ
    IF
      active <> files.menu
        INT size :
        SEQ
          size := SIZE menu.title[active]
          WHILE (size > 1) AND (menu.title[active][size - 1] = ' ')
            size := size - 1
          tb.menu.start ([menu.title[active] FROM 0 FOR size], c.black, c.white, c.gold)
      load.failed
        tb.menu.start ("THAT IS NOT A SCENERY", c.black, c.white, c.gold)
      TRUE
        tb.menu.start ("LOAD SCENERY", c.black, c.white, c.gold)
    SEQ i = 0 FOR lines
      VAL what IS what.of (i) :
      IF
        what = o.text
          tb.menu.add (menu.text[menu.first[active] + i], 0, tb.menu.text)
        active <> files.menu
          tb.menu.add ([menu.text[menu.first[active] + i] FROM 0 FOR 21], 0, tb.menu.plain)
        what = o.mainmenu
          tb.menu.add ("MENU              ESC", 0, tb.menu.plain)
        what = o.more
          tb.menu.add ("MORE FILES           ", 0, tb.menu.plain)
        TRUE
          [21]BYTE string :
          SEQ
            string := "                     "
            [string FROM 0 FOR 16] := file.name[what - o.file]
            IF
              i < 9
                string[20] := BYTE ((INT '1') + i)
              TRUE
                SKIP
            tb.menu.add (string, 0, tb.menu.plain)
    tb.menu.open (wide, high, 1, 13)
:
--}}}
--{{{  PROC draw.menu
PROC draw.menu ()
  SEQ
    --{{{  boxes
    SEQ i = 0 FOR tb.menu.lines
      VAL what IS what.of (i) :
      IF
        what >= o.verycomplex
          tb.menu.set (i, is.set (what))
        TRUE
          SKIP
    --}}}
    IF
      tb.menu.news = 0
        SKIP
      TRUE
        SEQ
          tb.menu.news := 0          -- PROC show.canvas finds out itself what is different
          canvas := behind
          SEQ j = tb.menu.y FOR tb.menu.high
            tb.menu.paint ([canvas FROM j * wide FOR wide], 0, j)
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
  INT what, line, before.x, before.y :
  BOOL fifth :
  --{{{  PROC up
  PROC up ()
    -- back to the menu before, on the line that opened this one
    INT from :
    SEQ
      from := active
      active := main.menu
      make.menu ()
      IF
        from = about.menu
          SEQ
            active := help.menu
            make.menu ()
            tb.menu.chosen := lines.of (help.menu) - 2
        TRUE
          SEQ i = 0 FOR lines.of (main.menu)
            IF
              ((what.of (i) - o.views) = (from - views.menu)) AND (from <= settings.menu)
                tb.menu.chosen := i
              (what.of (i) = o.files) AND (from = files.menu)
                tb.menu.chosen := i
              (what.of (i) = o.help) AND (from = help.menu)
                tb.menu.chosen := i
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
                make.menu ()
              TRUE
                SKIP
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
    --{{{  the picture as it is
    []BYTE dots RETYPES screen :
    behind := dots
    --}}}
    find.colours ()
    make.menu ()
    draw.menu ()
    IF
      have.mouse
        add.interrupt (#33, #04, 0, 320, 100, 0)
      TRUE
        SKIP
    add.questions (FALSE)
    ship (frames, events)
    wait.events (events)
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
          (key = 372) OR ((key = 380) OR ((key = 13) OR (key = 32)))
            --{{{  up, down, Enter, space
            SEQ
              CASE key
                372
                  tb.menu.press (#48, line)
                380
                  tb.menu.press (#50, line)
                ELSE
                  tb.menu.press (#1C, line)
              IF
                line >= 0
                  SEQ
                    what := what.of (line)
                    use ()
                TRUE
                  SKIP
            --}}}
          key = 377
            SEQ
              what := what.of (tb.menu.chosen)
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
            SEQ
              tb.menu.point (mouse.x / 2, mouse.y, buttons, line)
              IF
                line = tb.menu.beside
                  what := o.exitmenu
                line >= 0
                  SEQ
                    what := what.of (line)
                    use ()
                TRUE
                  SKIP
        --}}}
        draw.menu ()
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
