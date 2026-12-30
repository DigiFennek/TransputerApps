-- FLYER.INC - flight model, head-up display,
-- collects the picture. Needs VOXEL.INC and TBTILES.INC

--{{{  PROC voxel.root
PROC voxel.root (CHAN OF ORDERS from.host, CHAN OF PICTURES to.host,
                  [4]CHAN OF TILES from.child, [4]CHAN OF PARAMS to.child,
                  VAL [4]BOOL child, VAL INT workers)

  #INCLUDE "terrain.inc"
  #INCLUDE "tbtiles.inc"

  INT wide, tiles :                  -- see TBTILES.INC

  -- to the display:   pictures, first all even, then all odd pixels
  -- from the display: after each picture the pressed keys
  VAL ticks.per.second IS 15625 :
  --{{{  font 3 x 5: digits, then A D F G H L P S T C U N K
  VAL font IS [#7B6F, #2C97, #73E7, #73CF, #5BC9, #79CF, #79EF, #7249, #7BEF, #7BCF,
               #7BED, #6B6E, #79E4, #796F, #5BED, #4927, #7BE4, #79CF, #7492,
               #7927, #5B6F, #6B6D, #5BAD] :
  VAL f.a IS 10 :
  VAL f.d IS 11 :
  VAL f.f IS 12 :
  VAL f.g IS 13 :
  VAL f.h IS 14 :
  VAL f.l IS 15 :
  VAL f.p IS 16 :
  VAL f.s IS 17 :
  VAL f.t IS 18 :
  VAL f.c IS 19 :
  VAL f.u IS 20 :
  VAL f.n IS 21 :
  VAL f.k IS 22 :
  --}}}

  [map.size * map.size]BYTE map :
  [2][max.picture]BYTE picture :
  [2]INT shift.of :
  [14 * row.bytes]BYTE empty.bar :
  [n.params]INT p :
  REAL32 x, y, height, heading, roll, pitch, speed :

  --{{{  REAL32 FUNCTION sine
  REAL32 FUNCTION sine (VAL REAL32 angle)
    -- for -2 pi .. 2 pi
    REAL32 a, result :
    VALOF
      SEQ
        a := angle
        IF
          a > 3.14159265(REAL32)
            a := a - 6.2831853(REAL32)
          a < (-3.14159265(REAL32))
            a := a + 6.2831853(REAL32)
          TRUE
            SKIP
        IF
          a > 1.57079633(REAL32)
            a := 3.14159265(REAL32) - a
          a < (-1.57079633(REAL32))
            a := (-3.14159265(REAL32)) - a
          TRUE
            SKIP
        VAL q IS a * a :
        result := a * (1.0(REAL32) - ((q / 6.0(REAL32)) * (1.0(REAL32) - ((q / 20.0(REAL32)) *
                       (1.0(REAL32) - (q / 42.0(REAL32)))))))
      RESULT result
  :
  --}}}
  --{{{  REAL32 FUNCTION cosine
  REAL32 FUNCTION cosine (VAL REAL32 angle)
    REAL32 a, result :
    VALOF
      SEQ
        a := angle + 1.57079633(REAL32)
        IF
          a > 6.2831853(REAL32)
            a := a - 6.2831853(REAL32)
          TRUE
            SKIP
        result := sine (a)
      RESULT result
  :
  --}}}

  --{{{  PROC init.flight
  PROC init.flight ()
    SEQ
      x := 40.0(REAL32)
      y := 60.0(REAL32)
      height := 200.0(REAL32)
      heading := 0.35(REAL32)
      roll := 0.0(REAL32)
      pitch := 0.0(REAL32)
      speed := 7.0(REAL32)
  :
  --}}}

  BOOL mouse :                       -- there is one and it flies
  [2]REAL32 stick :                  -- where it is, -1.0 .. 1.0: to the right, pulled

  --{{{  PROC pull.stick
  PROC pull.stick (VAL INT pixels, REAL32 value)
    -- soft in the middle, full at 100 pixels
    REAL32 at, size :
    SEQ
      at := (REAL32 ROUND pixels) / 95.0(REAL32)
      size := at
      IF
        at < 0.0(REAL32)
          size := -at
        TRUE
          SKIP
      size := size - 0.05(REAL32)
      IF
        size < 0.0(REAL32)
          size := 0.0(REAL32)
        size > 1.0(REAL32)
          size := 1.0(REAL32)
        TRUE
          SKIP
      value := size * (0.35(REAL32) + ((size * size) * 0.65(REAL32)))
      IF
        at < 0.0(REAL32)
          value := -value
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC fly
  PROC fly (VAL INT keys, VAL REAL32 dt)
    -- units: seconds, map cells, radians. 9 height units are one map cell
    REAL32 target, quick :
    SEQ
      IF
        mouse                        -- it is already soft by itself
          quick := 3.5(REAL32)
        TRUE
          quick := 2.2(REAL32)
      --{{{  roll: follows the keys and levels itself
      IF
        (keys /\ key.left) <> 0
          target := -0.75(REAL32)
        (keys /\ key.right) <> 0
          target := 0.75(REAL32)
        TRUE
          target := stick[0] * 0.75(REAL32)
      roll := roll + ((target - roll) * (dt * quick))
      --}}}
      --{{{  pitch
      IF
        (keys /\ key.climb) <> 0
          target := 0.42(REAL32)
        (keys /\ key.dive) <> 0
          target := -0.42(REAL32)
        TRUE
          target := stick[1] * 0.42(REAL32)
      pitch := pitch + ((target - pitch) * (dt * (quick * 0.75(REAL32))))
      --}}}
      --{{{  speed: throttle, and gravity
      IF
        (keys /\ key.fast) <> 0
          speed := speed + (dt * 5.0(REAL32))
        (keys /\ key.slow) <> 0
          speed := speed - (dt * 5.0(REAL32))
        TRUE
          SKIP
      speed := speed - ((sine (pitch) * dt) * 3.0(REAL32))
      IF
        speed < 3.0(REAL32)
          speed := 3.0(REAL32)
        speed > 20.0(REAL32)
          speed := 20.0(REAL32)
        TRUE
          SKIP
      --}}}
      --{{{  heading: a banked wing turns the plane
      heading := heading + ((sine (roll) / cosine (roll)) * (dt * 0.75(REAL32)))
      IF
        heading >= 6.2831853(REAL32)
          heading := heading - 6.2831853(REAL32)
        heading < 0.0(REAL32)
          heading := heading + 6.2831853(REAL32)
        TRUE
          SKIP
      --}}}
      --{{{  position
      VAL v IS (speed * cosine (pitch)) * dt :
      SEQ
        x := x + (v * cosine (heading))
        y := y + (v * sine (heading))
      height := height + ((speed * sine (pitch)) * (dt * 9.0(REAL32)))
      IF
        x >= 256.0(REAL32)
          x := x - 256.0(REAL32)
        x < 0.0(REAL32)
          x := x + 256.0(REAL32)
        TRUE
          SKIP
      IF
        y >= 256.0(REAL32)
          y := y - 256.0(REAL32)
        y < 0.0(REAL32)
          y := y + 256.0(REAL32)
        TRUE
          SKIP
      --}}}
      --{{{  stay above the ground, also above the next cells ahead
      VAL dx IS cosine (heading) :
      VAL dy IS sine (heading) :
      SEQ i = 0 FOR 3
        VAL ahead IS REAL32 ROUND i :
        VAL ix IS (INT TRUNC ((x + 256.0(REAL32)) + (ahead * dx))) /\ #FF :
        VAL iy IS (INT TRUNC ((y + 256.0(REAL32)) + (ahead * dy))) /\ #FF :
        VAL ground IS REAL32 ROUND (INT map[(iy << 8) + ix]) :
        IF
          height < (ground + 9.0(REAL32))
            SEQ
              height := ground + 9.0(REAL32)
              IF
                pitch < 0.0(REAL32)
                  pitch := 0.0(REAL32)
                TRUE
                  SKIP
          height > 330.0(REAL32)
            height := 330.0(REAL32)
          TRUE
            SKIP
      --}}}
  :
  --}}}

  --{{{  PROC set.params
  PROC set.params (VAL INT time, flags, shift)
    VAL s IS sine (heading) :
    VAL c IS cosine (heading) :
    SEQ
      p[p.x] := INT TRUNC (x * 65536.0(REAL32))
      p[p.y] := INT TRUNC (y * 65536.0(REAL32))
      p[p.height] := INT ROUND (height * 16.0(REAL32))
      p[p.fx] := INT ROUND (c * 256.0(REAL32))
      p[p.fy] := INT ROUND (s * 256.0(REAL32))
      p[p.horizon] := 84 + (INT ROUND ((sine (pitch) / cosine (pitch)) * 256.0(REAL32)))
      p[p.slope] := INT ROUND ((sine (roll) / cosine (roll)) * 1024.0(REAL32))
      IF
        c > 0.2(REAL32)
          p[p.sun] := 160 - (INT ROUND ((s / c) * 256.0(REAL32)))
        TRUE
          p[p.sun] := -10000
      p[p.time] := time
      p[p.flags] := flags
      p[p.shift] := shift
  :
  --}}}

  --{{{  PROC hud
  PROC hud ([]BYTE screen, VAL INT shift, frames.per.10s, flags, cpu.ms, link.ms)
    -- positions for 160 x 100 pixels, with 200 rows everything is drawn twice
    VAL half.size IS (max.rows >> shift) * row.bytes :
    --{{{  PROC plot
    PROC plot (VAL INT x, y, colour)
      VAL a IS ((x /\ 1) * half.size) + (x >> 1) :
      IF
        shift = 0
          SEQ
            screen[a + ((y * 2) * row.bytes)] := BYTE colour
            screen[a + (((y * 2) + 1) * row.bytes)] := BYTE colour
        TRUE
          screen[a + (y * row.bytes)] := BYTE colour
    :
    --}}}
    --{{{  PROC char
    PROC char (VAL INT x, code)
      SEQ r = 0 FOR 5
        VAL bits IS (font[code] >> ((4 - r) * 3)) /\ 7 :
        SEQ i = 0 FOR 3
          IF
            ((bits >> (2 - i)) /\ 1) <> 0
              plot (x + i, 94 + r, hud.text)
            TRUE
              SKIP
    :
    --}}}
    --{{{  PROC number
    PROC number (VAL INT x, digits, value)
      INT v :
      SEQ
        v := value
        SEQ i = 0 FOR digits
          SEQ
            char (x + (((digits - 1) - i) * 4), v \ 10)
            v := v / 10
    :
    --}}}
    --{{{  PROC text
    PROC text (VAL INT x, a, b, c)
      SEQ
        char (x, a)
        char (x + 4, b)
        char (x + 8, c)
    :
    --}}}
    SEQ
      --{{{  bar
      VAL first IS (186 >> shift) * row.bytes :
      SEQ half = 0 FOR 2
        [screen FROM (half * half.size) + first FOR half.size - first] :=
          [empty.bar FROM 0 FOR half.size - first]
      SEQ x = 0 FOR 160
        plot (x, 93, hud.mark + 1)
      --}}}
      text (4, f.a, f.l, f.t)
      number (18, 4, INT ROUND ((height - (REAL32 ROUND sea)) * 10.0(REAL32)))
      IF
        (flags /\ 1) = 0
          SEQ
            text (44, f.s, f.p, f.d)
            number (58, 3, INT ROUND (speed * 40.0(REAL32)))
            text (82, f.h, f.d, f.g)
            number (96, 3, (INT TRUNC (heading * 57.29578(REAL32))) \ 360)
        TRUE
          -- where does the time go? milliseconds per picture
          SEQ
            text (44, f.c, f.p, f.u)
            number (58, 3, cpu.ms)
            text (82, f.l, f.n, f.k)
            number (96, 3, link.ms)
      text (120, f.f, f.p, f.s)
      number (134, 3, (frames.per.10s + 5) / 10)
      --{{{  gun sight
      SEQ i = 0 FOR 6
        SEQ
          plot (68 + i, 50, hud.sight)
          plot (86 + i, 50, hud.sight)
      plot (73, 51, hud.sight)
      plot (86, 51, hud.sight)
      plot (79, 50, hud.sight)
      plot (80, 50, hud.sight)
      --}}}
  :
  --}}}

  --{{{  PROC insert
  PROC insert ([]BYTE screen, VAL []BYTE tile, VAL INT column, bytes, rows)
    -- MOVE2D needs to know the size of both arrays
    VAL [2 * max.rows][4]BYTE tile.4 RETYPES [tile FROM 0 FOR max.tile] :
    VAL [2 * max.rows][3]BYTE tile.3 RETYPES [tile FROM 0 FOR (2 * max.rows) * 3] :
    VAL [2 * max.rows][2]BYTE tile.2 RETYPES [tile FROM 0 FOR (2 * max.rows) * 2] :
    VAL [2 * max.rows][1]BYTE tile.1 RETYPES [tile FROM 0 FOR 2 * max.rows] :
    [2 * max.rows][row.bytes]BYTE to RETYPES screen :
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
  PROC render ([]BYTE screen)
    [max.tile]BYTE tile :
    INT n, length :
    SEQ
      PAR i = 0 FOR 4
        IF
          child[i]
            to.child[i] ! p
          TRUE
            SKIP
      SEQ i = 0 FOR tiles
        SEQ
          ALT i = 0 FOR 4
            child[i] & from.child[i] ? n; length::tile
              SKIP
          -- tile and picture: first the even, then the odd pixels
          VAL column IS n * wide :
          IF
            (column + wide) <= row.bytes
              insert (screen, tile, column, wide, length / wide)
            TRUE
              insert (screen, tile, column, row.bytes - column, length / wide)
  :
  --}}}

  TIMER clock :
  INT now, last, start, frame, keys, pressed, flags, rate, time :
  INT menu, selected, place, chosen :
  BOOL sounds, mouse.on, invert :    -- sounds: the sound is on
  [n.orders]INT orders :
  [n.sounds]INT hear :
  INT cpu.ticks, link.ticks, cpu.ms, link.ms, shift :
  SEQ
    tb.cut (row.bytes, max.wide, workers, wide, tiles)
    make.map (map)
    init.flight ()
    keys := 0
    menu := menu.closed
    selected := l.back
    place := -1
    sounds := FALSE
    mouse := FALSE
    mouse.on := TRUE
    invert := FALSE
    stick := [0.0(REAL32), 0.0(REAL32)]
    flags := 0
    rate := 0
    frame := 0
    time := 0
    cpu.ms := 0
    link.ms := 0
    shift := 1
    SEQ i = 0 FOR SIZE empty.bar
      empty.bar[i] := BYTE hud.back
    SEQ b = 0 FOR 2
      SEQ
        shift.of[b] := shift
        SEQ i = 0 FOR max.picture
          picture[b][i] := BYTE hud.back
    set.params (0, 0, shift)
    hear := [70, 0, 0, 0, 0, 0]
    clock ? last
    start := last
    WHILE TRUE
      SEQ
        --{{{  the workers render one picture while the PC gets the previous one
        VAL new IS frame /\ 1 :
        VAL old IS 1 - new :
        VAL old.shift IS shift.of[old] :
        [max.picture]BYTE next IS picture[new] :
        [max.picture]BYTE shown IS picture[old] :
        PAR
          --{{{  picture from the workers
          INT t0, t1 :
          SEQ
            clock ? t0
            render (next)
            hud (next, shift, rate, flags, cpu.ms, link.ms)
            IF
              mouse
                show.stick (next, shift, stick[0], stick[1])
              TRUE
                SKIP
            IF
              menu = menu.closed
                SKIP
              TRUE
                paint.menu (next, shift, menu, selected, sounds, (flags /\ 1) <> 0, mouse.on, invert)
            clock ? t1
            cpu.ticks := t1 MINUS t0
          --}}}
          --{{{  picture to the PC
          INT t0, t1 :
          SEQ
            clock ? t0
            to.host ! hear; max.rows >> old.shift; (max.picture >> old.shift)::shown
            from.host ? orders
            clock ? t1
            link.ticks := t1 MINUS t0
          --}}}
        --}}}
        shift.of[frame /\ 1] := shift
        keys := orders[o.keys]
        pressed := orders[o.pressed]
        sounds := (keys /\ key.sound) <> 0
        mouse := mouse.on AND (orders[o.mouse] >= 0)
        stick := [0.0(REAL32), 0.0(REAL32)]
        IF
          mouse
            --{{{  the mouse is the stick, its buttons change the speed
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
        hear[s.switch] := 0
        hear[s.quit] := 0
        IF
          menu <> menu.closed
            SEQ
              use.menu (orders, menu, selected, place, chosen)
              CASE chosen
                l.back
                  menu := menu.closed
                l.sound
                  hear[s.switch] := 1
                l.transputers
                  pressed := pressed \/ key.show
                l.rows
                  pressed := pressed \/ key.rows
                l.mouse
                  mouse.on := NOT mouse.on
                l.nose
                  invert := NOT invert
                l.start
                  SEQ
                    init.flight ()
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
          (pressed /\ key.rows) <> 0
            shift := 1 - shift
          TRUE
            SKIP
        IF
          (pressed /\ key.show) <> 0
            flags := flags >< 1
          TRUE
            SKIP
        --{{{  time: the plane has the same speed at any frame rate
        clock ? now
        VAL ticks IS now MINUS last :
        VAL dt IS (REAL32 ROUND ticks) / (REAL32 ROUND ticks.per.second) :
        SEQ
          IF
            menu <> menu.closed
              SKIP                   -- everything waits
            dt > 0.25(REAL32)
              fly (keys, 0.25(REAL32))
            TRUE
              fly (keys, dt)
          IF
            menu = menu.closed
              time := time PLUS ((ticks * 16) / ticks.per.second)
            TRUE
              SKIP
        --{{{  for the sound
        hear[s.speed] := INT ROUND (speed * 10.0(REAL32))
        hear[s.pitch] := INT ROUND (pitch * 100.0(REAL32))
        hear[s.roll] := INT ROUND (roll * 100.0(REAL32))
        IF
          hear[s.roll] < 0
            hear[s.roll] := -hear[s.roll]
          TRUE
            SKIP
        --}}}
        last := now
        frame := frame + 1
        IF
          (frame /\ 15) = 0
            SEQ
              -- 16 pictures, 1/10 pictures per second
              rate := (160 * ticks.per.second) / ((now MINUS start) + 1)
              IF
                rate > 9990
                  rate := 9990
                TRUE
                  SKIP
              start := now
              cpu.ms := ((cpu.ticks * 1000) / ticks.per.second) \ 1000
              link.ms := ((link.ticks * 1000) / ticks.per.second) \ 1000
          TRUE
            SKIP
        --}}}
        set.params (time, flags, shift)
:
--}}}
