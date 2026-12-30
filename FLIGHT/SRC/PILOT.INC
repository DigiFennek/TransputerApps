-- PILOT.INC - sends the orders to the workers and collects the picture
-- needs all other files

--{{{  PROC pilot
PROC pilot (CHAN OF ORDERS from.display, CHAN OF PICTURES to.display,
            [4]CHAN OF UP from.child, [4]CHAN OF DOWN to.child,
            VAL [4]BOOL child, VAL INT workers)
  VAL ticks.per.second IS 15625 :

  --{{{  variables
  [noise.size * noise.size]BYTE noise :
  [grid.size][grid.size]INT height :
  [picture.size]BYTE panel :
  [2][picture.size]BYTE picture :

  -- polygons for the next picture, sorted by layer
  VAL space IS [[0, 400], [400, 400], [800, 1000], [1800, 3900]] :
  [5700]INT list :
  [layers]INT used :
  INT wide, tiles :                  -- see TBTILES.INC

  [3]REAL32 position :
  [3][3]REAL32 axes :                -- of the plane, see FLYER.INC
  [f.size]REAL32 state :
  BOOL flying, stalled :
  INT message, title.time, title.shown :

  [cam.size]REAL32 view, next :      -- view: to be rendered, next: to be transformed
  VAL v.cockpit IS 0 :               -- where is the camera
  VAL v.tower   IS 1 :
  VAL v.behind  IS 2 :
  VAL n.views   IS 3 :
  INT outside :
  REAL32 follow.x, follow.z :        -- direction from the camera behind the plane
  --}}}

  --{{{  PROC level.way
  PROC level.way (REAL32 x, z)
    -- where the plane is going on the map, even if the nose points to the sky
    [3]REAL32 way :
    VAL REAL32 y IS axes[forward][Y] :
    SEQ
      IF
        y > 0.97(REAL32)
          SEQ i = 0 FOR 3
            way[i] := -axes[up][i]
        y < (-0.97(REAL32))
          way := axes[up]
        TRUE
          way := axes[forward]
      way[Y] := 0.0(REAL32)
      unit (way)
      x := way[X]
      z := way[Z]
  :
  --}}}
  --{{{  PROC look
  PROC look (VAL REAL32 time, VAL BOOL show, VAL INT outside, turn)
    -- camera of the next picture. outside: see v.cockpit ...
    VAL [9]REAL32 plane RETYPES axes :      -- right, up and forward
    VAL REAL32 y IS position[Y] + state[f.bump] :
    --{{{  PROC look.at
    PROC look.at (VAL REAL32 x, high, z, zoom)
      -- from (x, y, z) to the plane, the horizon is level
      REAL32 dx, dy, dz, flat, far, focus, slant :
      SEQ
        dx := position[X] - x
        dy := (position[Y] + 2.2(REAL32)) - high
        dz := position[Z] - z
        flat := root (((dx * dx) + (dz * dz)) + 0.01(REAL32))
        far := root ((flat * flat) + (dy * dy))
        next[cam.pos + X] := x
        next[cam.pos + Y] := high
        next[cam.pos + Z] := z
        next[cam.right + X] := dz / flat
        next[cam.right + Y] := 0.0(REAL32)
        next[cam.right + Z] := -(dx / flat)
        next[cam.fwd + X] := dx / far
        next[cam.fwd + Y] := dy / far
        next[cam.fwd + Z] := dz / far
        next[cam.up + X] := -((dx * dy) / (flat * far))
        next[cam.up + Y] := flat / far
        next[cam.up + Z] := -((dz * dy) / (flat * far))
        focus := far * zoom
        IF
          focus < wide.angle
            focus := wide.angle
          TRUE
            SKIP
        slant := root ((focus * focus) + 6400.0(REAL32))      -- 80 pixels to the edge
        next[cam.focus] := focus
        next[cam.slant] := slant + 1.0(REAL32)
    :
    --}}}
    --{{{  PROC seen.from
    PROC seen.from (VAL [9]REAL32 axes, VAL REAL32 high, VAL INT at)
      -- the camera in another system of coordinates, its origin is below or at the plane
      [12]REAL32 eye :
      SEQ
        eye := [next FROM cam.pos FOR 12]
        eye[X] := eye[X] - position[X]
        eye[Y] := eye[Y] - high
        eye[Z] := eye[Z] - position[Z]
        SEQ k = 0 FOR 3
          VAL a IS [axes FROM k * 3 FOR 3] :
          SEQ i = 0 FOR 4
            VAL v IS i * 3 :
            next[(at + v) + k] := ((a[X] * eye[v + X]) + (a[Y] * eye[v + Y])) + (a[Z] * eye[v + Z])
    :
    --}}}
    SEQ
      next[cam.time] := time
      IF
        show
          next[cam.show] := 1.0(REAL32)
        TRUE
          next[cam.show] := 0.0(REAL32)
      next[cam.plane] := 0.0(REAL32)
      next[cam.dark] := 0.0(REAL32)
      --{{{  where is the camera
      CASE outside
        v.cockpit
          SEQ
            next[cam.pos + X] := position[X]
            next[cam.pos + Y] := y + 2.5(REAL32)
            next[cam.pos + Z] := position[Z]
            [next FROM cam.right FOR 9] := plane
            next[cam.focus] := wide.angle
            next[cam.slant] := 141.0(REAL32)
        v.tower
          -- below the roof. Walls are invisible from the inside
          look.at (170.0(REAL32), 28.0(REAL32), 20.0(REAL32), 3.6(REAL32))
        v.behind
          REAL32 x, eye, z, ground :
          BOOL flat :
          SEQ
            x := position[X] - (follow.x * 34.0(REAL32))
            z := position[Z] - (follow.z * 34.0(REAL32))
            eye := position[Y] + 9.0(REAL32)
            ground.height (height, x, z, ground, flat)
            ground := ground + 3.0(REAL32)
            IF
              eye < ground
                eye := ground
              TRUE
                SKIP
            look.at (x, eye, z, 0.0(REAL32))
      --}}}
      IF
        outside = v.cockpit
          SKIP
        TRUE
          --{{{  the plane and its shadow
          REAL32 ground, sh, ch :
          BOOL flat :
          SEQ
            next[cam.plane] := REAL32 ROUND (turn + 1)
            seen.from (plane, y, cam.body)
            SEQ k = 0 FOR 3
              VAL a IS [plane FROM k * 3 FOR 3] :
              next[cam.sun + k] := ((a[X] * light.x) + (a[Y] * light.y)) + (a[Z] * light.z)
            ground.height (height, position[X], position[Z], ground, flat)
            IF
              flat AND (position[Y] < 300.0(REAL32))
                SEQ
                  level.way (sh, ch)
                  next[cam.dark] := 1.0(REAL32)
                  seen.from ([ch, 0.0(REAL32), -sh, 0.0(REAL32), 1.0(REAL32), 0.0(REAL32),
                              sh, 0.0(REAL32), ch], 0.0(REAL32), cam.floor)
              TRUE
                SKIP
          --}}}
  :
  --}}}
  --{{{  PROC pull.stick
  PROC pull.stick (VAL INT pixels, REAL32 value)
    -- soft in the middle, full at 100 pixels
    REAL32 x, size :
    SEQ
      x := (REAL32 ROUND pixels) / 95.0(REAL32)
      size := x
      IF
        x < 0.0(REAL32)
          size := -x
        TRUE
          SKIP
      size := size - 0.05(REAL32)
      limit (size, 0.0(REAL32), 1.0(REAL32))
      value := size * (0.35(REAL32) + ((size * size) * 0.65(REAL32)))
      IF
        x < 0.0(REAL32)
          value := -value
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC store
  PROC store (VAL []INT block)
    -- sort the polygons by layer
    INT at, size, layer :
    SEQ
      at := 0
      WHILE at < (SIZE block)
        SEQ
          size := q.points + (block[at] /\ #FF)
          layer := (block[at] >> 8) /\ #FF
          IF
            (used[layer] + size) <= space[layer][1]
              SEQ
                [list FROM space[layer][0] + used[layer] FOR size] := [block FROM at FOR size]
                used[layer] := used[layer] + size
            TRUE
              SKIP
          at := at + size
  :
  --}}}
  --{{{  PROC insert
  PROC insert ([picture.size]BYTE screen, VAL [max.tile]BYTE tile, VAL INT column, bytes)
    -- MOVE2D needs to know the size of both arrays
    VAL rows IS 2 * yScreenWide :
    VAL [rows][4]BYTE tile.4 RETYPES tile :
    VAL [rows][3]BYTE tile.3 RETYPES [tile FROM 0 FOR rows * 3] :
    VAL [rows][2]BYTE tile.2 RETYPES [tile FROM 0 FOR rows * 2] :
    VAL [rows][1]BYTE tile.1 RETYPES [tile FROM 0 FOR rows] :
    [rows][row.bytes]BYTE to RETYPES screen :
    CASE wide
      4
        MOVE2D (tile.4, 0, 0, to, column, 0, bytes, rows)
      3
        MOVE2D (tile.3, 0, 0, to, column, 0, bytes, rows)
      2
        MOVE2D (tile.2, 0, 0, to, column, 0, bytes, rows)
      1
        MOVE2D (tile.1, 0, 0, to, column, 0, bytes, rows)
  :
  --}}}
  --{{{  PROC render
  PROC render ([picture.size]BYTE screen)
    [blockSize]INT block :
    [max.tile]BYTE tile :
    INT size, number, length, open :
    SEQ
      --{{{  orders
      PAR i = 0 FOR 4
        IF
          child[i]
            to.child[i] ! d.frame; view
          TRUE
            SKIP
      SEQ layer = 0 FOR layers
        INT at :
        SEQ
          at := 0
          WHILE at < used[layer]
            INT part :
            SEQ
              part := used[layer] - at
              IF
                part > blockSize
                  part := blockSize
                TRUE
                  SKIP
              VAL some IS [list FROM space[layer][0] + at FOR part] :
              PAR i = 0 FOR 4
                IF
                  child[i]
                    to.child[i] ! d.polys; part::some
                  TRUE
                    SKIP
              at := at + part
          used[layer] := 0
      PAR i = 0 FOR 4
        IF
          child[i]
            to.child[i] ! d.end; next
          TRUE
            SKIP
      --}}}
      --{{{  results
      open := workers + tiles         -- each worker reports the end of its polygons
      WHILE open > 0
        BOOL is.tile :
        SEQ
          is.tile := FALSE
          ALT i = 0 FOR 4
            child[i] & from.child[i] ? CASE
              u.polys; size::block
                store ([block FROM 0 FOR size])
              u.polyEnd
                open := open - 1
              u.tile; number; length::tile
                is.tile := TRUE
          IF
            is.tile
              --{{{  tile and picture: first the even, then the odd pixels
              VAL column IS number * wide :
              SEQ
                IF
                  (column + wide) <= row.bytes
                    insert (screen, tile, column, wide)
                  TRUE
                    insert (screen, tile, column, row.bytes - column)
                open := open - 1
              --}}}
            TRUE
              SKIP
      --}}}
  :
  --}}}

  TIMER clock :
  [n.orders]INT orders :
  INT keys, pressed, orders.before :
  INT menu, selected, place, chosen, turn :
  BOOL again, mouse.on, invert, mouse :      -- mouse: there is one and it flies
  [2]REAL32 stick :
  REAL32 sr, cr, level, compass :
  INT now, last, start, frame, fps, cpu.ticks, cpu.ms, crashed :
  REAL32 time, dt :
  BOOL show :
  [n.sounds]INT hear :
  SEQ
    --{{{  init
    tb.cut (row.bytes, max.wide, workers, wide, tiles)
    make.noise (noise)
    make.mountains (noise, height)
    init.panel (panel)
    flyer.init (position, axes, state, flying, stalled)
    SEQ b = 0 FOR 2
      SEQ i = 0 FOR picture.size
        picture[b][i] := BYTE hud.black
    SEQ l = 0 FOR layers
      used[l] := 0
    menu := menu.closed
    selected := l.back
    place := -1
    turn := 0
    orders.before := 0
    mouse := FALSE
    fps := 0
    cpu.ms := 0
    frame := 0
    crashed := 0
    message := m.ready
    title.shown := m.ready
    title.time := 0
    show := FALSE
    time := 0.0(REAL32)
    orders := [0, 0, -1]
    hear := [0, 0, 0, 0, 0, 0]
    outside := v.cockpit
    follow.x := 0.0(REAL32)
    follow.z := 1.0(REAL32)
    mouse.on := TRUE
    invert := FALSE
    stick := [0.0(REAL32), 0.0(REAL32)]
    look (time, show, outside, 0)
    view := next
    clock ? last
    start := last
    --}}}
    WHILE TRUE
      SEQ
        --{{{  the workers render one picture while the PC gets the previous one
        VAL new IS frame /\ 1 :
        VAL old IS 1 - new :
        [picture.size]BYTE screen IS picture[new] :
        [picture.size]BYTE shown IS picture[old] :
        VAL BOOL sounds IS (orders.before /\ key.sound) <> 0 :
        PAR
          INT t0, t1 :
          SEQ
            clock ? t0
            render (screen)
            bank.of (axes, sr, cr, level)
            direction (axes[forward][X], axes[forward][Z], compass)
            cockpit (screen, panel, state[f.speed], position[Y], compass, axes[forward][Y], sr, cr,
                     state[f.climb], state[f.lever], fps, title.shown, show, cpu.ms)
            IF
              mouse
                show.stick (screen, state[f.x], state[f.y])
              TRUE
                SKIP
            IF
              menu = menu.closed
                SKIP
              TRUE
                paint.menu (screen, menu, selected, outside, sounds, show, mouse.on, invert)
            clock ? t1
            cpu.ticks := t1 MINUS t0
          SEQ
            to.display ! hear; shown
            from.display ? orders
        --}}}
        view := next
        keys := orders[o.keys]
        pressed := orders[o.pressed]
        orders.before := keys
        mouse := mouse.on AND (orders[o.mouse] >= 0)
        stick := [0.0(REAL32), 0.0(REAL32)]
        IF
          mouse
            --{{{  the mouse is the stick, its buttons are the lever
            SEQ
              pull.stick ((orders[o.mouse] /\ #FFFF) - 160, stick[0])
              pull.stick ((orders[o.mouse] >> 16) - 100, stick[1])
              IF
                invert
                  stick[1] := -stick[1]
                TRUE
                  SKIP
              IF
                (keys /\ key.left.button) <> 0
                  keys := keys \/ key.fast
                (keys /\ key.right.button) <> 0
                  keys := keys \/ key.slow
                TRUE
                  SKIP
            --}}}
          TRUE
            SKIP
        --{{{  menu
        again := FALSE
        hear[s.switch] := 0
        hear[s.quit] := 0
        IF
          menu <> menu.closed
            SEQ
              use.menu (orders, menu, selected, place, chosen)
              CASE chosen
                l.back
                  menu := menu.closed
                l.view
                  pressed := pressed \/ key.view
                l.sound
                  hear[s.switch] := 1
                l.transputers
                  pressed := pressed \/ key.show
                l.mouse
                  mouse.on := NOT mouse.on
                l.nose
                  invert := NOT invert
                l.start
                  SEQ
                    again := TRUE
                    menu := menu.closed
                l.keys
                  menu := menu.keys
                l.quit
                  hear[s.quit] := 1
                ELSE
                  SKIP
          ((pressed /\ key.menu) <> 0) OR (((pressed /\ key.click) <> 0) AND (NOT mouse))
            SEQ
              menu := menu.open
              selected := l.back
              place := -1
          TRUE
            SKIP
        hear[s.menu] := menu
        --}}}
        IF
          (pressed /\ key.show) <> 0
            show := NOT show
          TRUE
            SKIP
        IF
          (pressed /\ key.view) <> 0
            outside := (outside + 1) \ n.views
          TRUE
            SKIP
        clock ? now
        INT steps, ticks :
        SEQ
          ticks := now MINUS last
          last := now
          --{{{  fly in small steps, at the same speed for any frame rate
          dt := (REAL32 ROUND ticks) / (REAL32 ROUND ticks.per.second)
          IF
            dt > 0.5(REAL32)
              dt := 0.5(REAL32)
            TRUE
              SKIP
          IF
            menu <> menu.closed
              dt := 0.0(REAL32)
            TRUE
              turn := frame \ 3
          time := time + dt
          IF
            again
              SEQ
                crashed := 0
                flyer.init (position, axes, state, flying, stalled)
                follow.x := 0.0(REAL32)
                follow.z := 1.0(REAL32)
                title.shown := m.ready
                title.time := 0
            menu <> menu.closed
              SKIP                   -- everything waits
            crashed > 0
              --{{{  wait three seconds, then start again
              SEQ
                crashed := crashed - ticks
                IF
                  crashed <= 0
                    SEQ
                      crashed := 0
                      flyer.init (position, axes, state, flying, stalled)
                      title.shown := m.ready
                      title.time := 0
                  TRUE
                    SKIP
              --}}}
            TRUE
              SEQ
                steps := (INT TRUNC (dt * 30.0(REAL32))) + 1
                SEQ i = 0 FOR steps
                  IF
                    crashed = 0
                      SEQ
                        fly (keys, stick, dt / (REAL32 ROUND steps), height, position, axes, state,
                             flying, stalled, message)
                        IF
                          message = m.crash
                            SEQ
                              crashed := 3 * ticks.per.second
                              title.shown := m.crash
                          message <> m.none
                            SEQ
                              title.shown := message
                              IF
                                (message = m.landed) OR (message = m.temple)
                                  title.time := 3 * ticks.per.second
                                TRUE
                                  title.time := ticks.per.second / 4
                          TRUE
                            SKIP
                    TRUE
                      SKIP
                --{{{  messages disappear after a while
                IF
                  crashed > 0
                    SKIP
                  title.time > 0
                    title.time := title.time - ticks
                  TRUE
                    title.shown := m.none
                --}}}
          --}}}
        hear[s.power] := INT ROUND (state[f.lever] * 100.0(REAL32))
        hear[s.speed] := INT ROUND state[f.speed]
        hear[s.crashed] := crashed
        --{{{  the camera behind the plane comes round a bit later
        -- in a loop it waits until the plane is upright again
        [3]REAL32 way :
        REAL32 part :
        SEQ
          level.way (way[X], way[Z])
          way[Y] := 0.0(REAL32)
          part := dt * 1.8(REAL32)
          IF
            (part > 1.0(REAL32)) OR (outside <> v.behind)
              part := 1.0(REAL32)
            axes[up][Y] < 0.0(REAL32)
              part := 0.0(REAL32)
            TRUE
              SKIP
          way[X] := follow.x + ((way[X] - follow.x) * part)
          way[Z] := follow.z + ((way[Z] - follow.z) * part)
          unit (way)
          follow.x := way[X]
          follow.z := way[Z]
        --}}}
        look (time, show, outside, turn)
        frame := frame + 1
        --{{{  pictures per second
        IF
          (frame /\ 15) = 0
            SEQ
              fps := ((16 * ticks.per.second) + (ticks.per.second / 2)) / ((now MINUS start) + 1)
              IF
                fps > 99
                  fps := 99
                TRUE
                  SKIP
              start := now
              cpu.ms := ((cpu.ticks * 1000) / ticks.per.second) \ 1000
          TRUE
            SKIP
        --}}}
:
--}}}
