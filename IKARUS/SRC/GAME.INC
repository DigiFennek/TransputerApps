-- GAME.INC - the main loop of IKARUS2.C

VAL tick.length IS 858 :             -- 18.2 in a second, like the clock of the PC
INT flash.step :

--{{{  PROC start.settings
PROC start.settings ()
  TIMER clock :
  SEQ
    clock ? chance.first
    IF
      testing
        chance.first := 1
      TRUE
        SKIP
    complexity := very.complex
    view.mode := front.view
    winds := 0
    cockpit.on := TRUE
    easy := FALSE
    dynamic := TRUE
    dots := TRUE
    clouds := TRUE
    pilot.on := FALSE
    land.me := FALSE
    collision := TRUE
    wind.angle := 0
    wind.new.angle := 0
    pictures := 0
    seconds := 0
    tb.escape.start ()
:
--}}}
--{{{  PROC say.goodbye
PROC say.goodbye ()
  IF
    seconds > 0
      SEQ
        so.write.string (fs, ts, "pictures/second : ")
        so.write.int (fs, ts, pictures / seconds, 0)
        so.write.nl (fs, ts)
        so.write.string.nl (fs, ts, "hope you enjoyed it - STN")
    TRUE
      so.write.string.nl (fs, ts, "hope you enjoyed it - STN")
:
--}}}
--{{{  PROC flash
PROC flash ()
  -- checkFlashLight: one of eight lamps is on
  SEQ
    IF
      flash.step <= 7
        add.colour (#F0 + flash.step, 0, 0, 0)
      TRUE
        SKIP
    flash.step := (flash.step + 1) /\ 15
    IF
      flash.step <= 7
        add.colour (#F0 + flash.step, 63, 63, 63)
      TRUE
        SKIP
:
--}}}
--{{{  PROC play
PROC play ([4]CHAN OF PACKET from.child, to.child, VAL [4]BOOL child, VAL INT workers,
           CHAN OF FRAME frames, CHAN OF EVENTS events)
  -- until the end, or until another scenery has to come
  TIMER clock :
  INT next, now, begin, ticks, stick.x, stick.y, what, test.time :
  BOOL first, fifth :                -- first: the screen is black
  BOOL fresh, ready :                -- fresh: the next picture has to be sent as a whole.
                                     -- ready: the workers wait for the shapes of a picture
  INT next.one :                     -- which of the two, see SHAPES.INC
  SEQ
    load := -1
    start.frame ()
    on.way := FALSE
    key.waits := 0
    key := -1
    buttons := 0
    mouse.x := 320
    mouse.y := 100
    wind.power := 0
    wind.speed := 0
    SEQ i = 0 FOR 64
      SEQ
        drawing[i] := 0
        showing[i] := 0
    told := [drawing, showing]
    items := 0
    work := 0
    SEQ i = 0 FOR visits.all
      order.of[i] := -1
    SEQ i = 0 FOR items.max
      time.of[i] := 0
    flash.step := 0
    test.time := 0
    tower.now := -1
    eye.a := 0
    eye.b := 0
    eye.c := 0
    eye.in := -1
    SEQ i = 0 FOR fliers.max
      rotor[i] := 0
    SEQ i = 0 FOR voices
      last.dist[i] := 0
    BOOL on :
    SEQ
      on := sound.on
      switch.sound (on)
    fly[0][h.want] := 700
    fly[0][h.power] := 700
    stick.x := 0
    stick.y := 0
    first := TRUE
    fresh := TRUE
    ready := FALSE
    next.one := 0
    clear.runs ()
    SEQ i = 0 FOR items.max
      SEQ
        nobody[i] := -1
        nothing[i] := 0
    ticks := 1
    new.view := NOT testing
    IF
      load.failed
        key := INT 'F'                       -- show the files again
      TRUE
        SKIP
    clock ? next
    begin := next
    WHILE (NOT quit) AND (load < 0)
      SEQ
        --{{{  the ticks since the last picture
        SEQ i = 0 FOR ticks
          SEQ
            IF
              testing
                --{{{  always the same flight
                SEQ
                  IF
                    test.time > 60
                      IF
                        test.time < 260
                          fly[0][h.want] := 740
                        TRUE
                          fly[0][h.want] := 704
                    TRUE
                      SKIP
                  IF
                    test.time < 150
                      stick.x := 0
                    TRUE
                      stick.x := 55
                  CASE (test.time / 200) \ 3
                    1
                      stick.y := 40
                    2
                      stick.y := -60
                    ELSE
                      stick.y := 0
                  test.time := test.time + 1
                --}}}
              pilot.on OR land.me
                SKIP
              TRUE
                SEQ
                  stick.x := 100 - mouse.y
                  stick.y := 320 - mouse.x
                  IF
                    buttons = 1
                      fly[0][h.want] := fly[0][h.want] - 1
                    buttons = 2
                      fly[0][h.want] := fly[0][h.want] + 1
                    TRUE
                      SKIP
            tick (stick.x, stick.y)
        --}}}
        --{{{  a while after a crash: start again at home
        IF
          (fly[0][h.crash] <> 0) AND (fly[0][h.timer] = 0)
            SEQ
              IF
                testing
                  SKIP
                TRUE
                  SEQ
                    mute.sound ()
                    add.sound (tb.queue.size)
                    fade (frames, events, main.palette, FALSE, -100)
                    first := TRUE
                    fresh := TRUE
                    ready := FALSE
              reset.flier (fly[0])
          TRUE
            SKIP
        --}}}
        check.view ()
        check.touch ()
        SEQ i = 0 FOR smaller (fliers, voices)
          check.sound (fly[i], (i = 0) OR dynamic)
        new.view := FALSE
        --{{{  draw one picture and prepare the next one
        start.picture (next.one, fresh)
        IF
          next.one = 0
            both (from.child, to.child, child, workers, ready, 0, shapes[0], chunk.first[0], chunk.last[0], time.of,
                  shapes[1], chunk.first[1])
          TRUE
            both (from.child, to.child, child, workers, ready, 1, shapes[1], chunk.first[1], chunk.last[1], time.of,
                  shapes[0], chunk.first[0])
        items.of[next.one] := items
        next.one := 1 - next.one
        --}}}
        --{{{  off to the PC
        IF
          ready
            SEQ
              pictures := pictures + 1
              SEQ i = 0 FOR ticks
                IF
                  first
                    SKIP
                  TRUE
                    flash ()
              add.sound (12)
              add.runs (frames, events)
              clear.runs ()
              IF
                testing
                  add.port (#80, test.time)
                TRUE
                  SKIP
              wait.events (events)           -- of the picture before, so there is a new key
              add.questions (fly[0][h.y] <= 0)
              ship (frames, events)
              IF
                first
                  SEQ
                    fade (frames, events, main.palette, FALSE, 30)
                    first := FALSE
                    clock ? next
                TRUE
                  SKIP
          TRUE
            SKIP
        ready := TRUE
        fresh := FALSE
        --}}}
        --{{{  keyboard and mouse
        what := o.none
        IF
          first
            SKIP                             -- the menu needs a picture behind it
          key >= 0
            SEQ
              IF
                key = 27
                  SEQ
                    tb.escape.count (1, fifth)
                    IF
                      fifth
                        quit := TRUE
                      TRUE
                        SKIP
                TRUE
                  tb.escape.count (0, fifth)
              ask.key (what)
              key := -1
          buttons = 3
            what := o.exitmenu
          TRUE
            SKIP
        IF
          (what = o.none) OR quit
            SKIP
          (what = o.exitmenu) OR ((what = o.help) OR (what = o.files))
            --{{{  menu
            SEQ
              CASE what
                o.help
                  menu (frames, events, help.menu)
                o.files
                  menu (frames, events, files.menu)
                ELSE
                  menu (frames, events, main.menu)
              clock ? begin
              next := begin
            --}}}
          TRUE
            do.item (what)
        --}}}
        --{{{  when is the next tick? At most four at once, then the simulator gets slower
        clock ? now
        ticks := 0
        IF
          testing
            next := now
          TRUE
            SKIP
        WHILE ticks = 0
          SEQ
            IF
              (now MINUS next) < 0
                SEQ
                  clock ? AFTER next
                  clock ? now
              TRUE
                SKIP
            WHILE ((now MINUS next) >= 0) AND (ticks < 4)
              SEQ
                next := next PLUS tick.length
                ticks := ticks + 1
        IF
          testing
            ticks := 1
          (now MINUS next) > 0
            next := now
          TRUE
            SKIP
        IF
          first
            SKIP
          (now MINUS begin) >= 15625
            SEQ
              seconds := seconds + 1
              begin := begin PLUS 15625
          TRUE
            SKIP
        --}}}
    mute.sound ()
    add.sound (tb.queue.size)
    IF
      first
        SKIP
      TRUE
        fade (frames, events, main.palette, FALSE, -30)
    ship (frames, events)
    wait.events (events)
    frames ! 0; 0; 0; 0; 0::frame
:
--}}}
