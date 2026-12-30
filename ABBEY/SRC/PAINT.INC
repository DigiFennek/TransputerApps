-- PAINT.INC - paints the abbey, line by line. Needs PROTOCOL.INC and NOISE.INC
--
-- All stones have the same 16 shades. In front of a torch they get other colours, that are 8
-- steps from cold to warm. So the light of the torches flickers without sending a pixel: only
-- the warm colours change.

[max.map]BYTE map :
INT map.w, map.h :                   -- characters

--{{{  BYTE FUNCTION tile
BYTE FUNCTION tile (VAL INT c, r)
  -- around the level is rock
  BYTE result :
  VALOF
    IF
      ((c < 0) OR (c >= map.w)) OR ((r < 0) OR (r >= map.h))
        result := t.wall
      TRUE
        result := map[(r * max.w) + c]
    RESULT result
:
--}}}
--{{{  BOOL FUNCTION floor.at
BOOL FUNCTION floor.at (VAL INT c, r, VAL BOOL loose)
  -- does this tile have a floor? loose: that kind also
  BOOL result :
  VALOF
    VAL t IS tile (c, r) :
    result := NOT (((t = t.none) OR (t = t.hole)) OR ((t = t.wall) OR ((t = t.loose) AND (NOT loose))))
    RESULT result
:
--}}}
--{{{  INT FUNCTION hash
INT FUNCTION hash (VAL INT a, b)
  -- 0 .. 255, always the same for the same place
  INT result :
  VALOF
    result := shuffled[(shuffled[a /\ 255] + b) /\ 255]
    RESULT result
:
--}}}
--{{{  torches of the room
VAL max.torches IS 24 :
[max.torches][3]INT torch :          -- place in the room, row
INT torches, torch.room :
--}}}
--{{{  PROC find.torches
PROC find.torches (VAL INT rx, ry)
  -- also of the rooms around it
  VAL room IS (ry * 1000) + rx :
  IF
    room = torch.room
      SKIP
    TRUE
      SEQ
        torch.room := room
        torches := 0
        SEQ r = (ry * rows) - 1 FOR rows + 2
          SEQ c = (rx * cols) - 3 FOR cols + 6
            IF
              (tile (c, r) = t.torch) AND (torches < max.torches)
                SEQ
                  torch[torches][0] := ((c - (rx * cols)) * tile.x) + 16
                  torch[torches][1] := ((r - (ry * rows)) * tile.y) + 18
                  torch[torches][2] := r
                  torches := torches + 1
              TRUE
                SKIP
:
--}}}
--{{{  PROC paint.line
PROC paint.line (VAL INT rx, ry, number, [world.x]BYTE line)
  -- number: 0 .. 179 the lines of the room, without loose floors. After that only the lines
  -- where floors are, and the loose ones are painted too
  BOOL loose :
  INT y :
  --{{{  what is seen: brightness, or a colour of its own
  REAL32 light :
  INT colour :
  INT lx, ly, wx, wy, c, r :
  BYTE t :
  BOOL left.floor, right.floor, this.floor :
  --}}}
  --{{{  PROC bricks
  PROC bricks (VAL INT u, v, wide, high, VAL REAL32 base, rough, joint)
    -- rough: how different the stones are, joint: how dark it is between them
    VAL row IS v / high :
    VAL by IS v \ high :
    INT bx, col, h :
    REAL32 n :
    SEQ
      col := u + ((row /\ 1) * (wide / 2))
      bx := col \ wide
      col := col / wide
      h := hash (col, (row * 7) + wide)
      n := noise ((REAL32 ROUND u) * 0.31(REAL32), (REAL32 ROUND v) * 0.43(REAL32))
      light := base + (((REAL32 ROUND (h - 128)) * (rough * 0.004(REAL32))) + ((n - 0.5(REAL32)) * rough))
      IF
        (by = 0) OR (bx = 0)
          light := light * joint
        (by = 1) OR (bx = 1)
          light := light * 1.2(REAL32)
        (by = (high - 1)) OR (bx = (wide - 1))
          light := light * 0.78(REAL32)
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC back.wall
  PROC back.wall ()
    -- and what hangs on it
    SEQ
      bricks (wx, wy, 16, 12, 0.23(REAL32), 0.10(REAL32), 0.62(REAL32))
      --{{{  darker below a floor and beside a wall
      IF
        ly < 14
          IF
            (tile (c, r - 1) = t.wall) OR floor.at (c, r - 1, FALSE)
              light := light * (0.35(REAL32) + ((REAL32 ROUND ly) * 0.046(REAL32)))
            TRUE
              SKIP
        TRUE
          SKIP
      IF
        (lx < 7) AND (tile (c - 1, r) = t.wall)
          light := light * (0.55(REAL32) + ((REAL32 ROUND lx) * 0.06(REAL32)))
        (lx > 24) AND (tile (c + 1, r) = t.wall)
          light := light * (0.55(REAL32) + ((REAL32 ROUND (31 - lx)) * 0.06(REAL32)))
        TRUE
          SKIP
      --}}}
      --{{{  moonlight below a window
      VAL slant IS (ly - 38) / 2 :
      IF
        (ly > 38) AND (((t = t.window) AND ((lx - slant) > 8)) AND (((lx - slant) < 24) AND ((lx - slant) <> 16)))
          light := light + 0.13(REAL32)
        TRUE
          SKIP
      --}}}
      IF
        (t = t.window) OR (t = t.hole)
          --{{{  window
          VAL dx IS lx - 16 :
          VAL dy IS ly - 20 :
          INT d :
          SEQ
            d := dx * dx
            IF
              dy < 0
                d := d + (dy * dy)
              TRUE
                SKIP
            IF
              (d > 150) OR (ly > 40)
                SKIP
              (d > 82) OR (ly > 37)
                SEQ
                  light := 0.50(REAL32) + (0.03(REAL32) * (REAL32 ROUND ((hash (lx, ly) /\ 3))))
                  IF
                    ((ly \ 7) = 0) AND (dy > 0)
                      light := 0.25(REAL32)
                    (dx > 0) AND (ly < 38)
                      light := light - 0.16(REAL32)
                    TRUE
                      SKIP
              (dx = 0) OR (dy = 2)
                light := 0.07(REAL32)
              TRUE
                SEQ
                  colour := c.sky + (((ly - 9) + (hash (wx, wy) /\ 3)) / 4)
                  IF
                    colour > (c.sky + 7)
                      colour := c.sky + 7
                    TRUE
                      SKIP
                  IF
                    ((hash (c, r) /\ 3) = 1) AND ((((dx - 4) * (dx - 4)) + ((dy + 1) * (dy + 1))) < 14)
                      colour := c.moon
                    (hash (wx + 91, wy) < 4) AND (ly < 32)
                      colour := c.star
                    TRUE
                      SKIP
          --}}}
        t = t.torch
          --{{{  torch: bracket and flame
          VAL dx IS lx - 16 :
          INT w, f :
          SEQ
            w := dx
            IF
              w < 0
                w := -w
              TRUE
                SKIP
            IF
              ((ly >= 26) AND (ly <= 28)) AND (w < 4)
                colour := c.metal + (4 - w)
              ((ly > 28) AND (ly < 37)) AND (w < 2)
                colour := c.metal + (2 - w)
              (ly >= 10) AND (ly < 26)
                --{{{  each of the 12 colours comes and goes, the tips are not always there
                INT wide :
                SEQ
                  wide := 4
                  IF
                    ly < 20
                      wide := ((ly - 8) / 3) + (hash (ly, 5) /\ 1)
                    ly > 23
                      wide := 3
                    TRUE
                      SKIP
                  IF
                    w < wide
                      SEQ
                        f := (hash (lx, ly >> 1) + ly) /\ 3
                        IF
                          (ly > 17) AND (w < (wide - 1))
                            colour := c.flame + f
                          ly > 14
                            colour := c.flame + (4 + f)
                          TRUE
                            colour := c.flame + (8 + f)
                    TRUE
                      SKIP
                --}}}
              TRUE
                SKIP
          --}}}
        t = t.pillar
          --{{{  pillar
          VAL dx IS lx - 16 :
          INT w, half :
          SEQ
            w := dx
            IF
              w < 0
                w := -w
              TRUE
                SKIP
            half := 6
            IF
              ly < 9
                half := 11 - (ly / 2)
              ly > 42
                half := 6 + ((ly - 41) / 2)
              TRUE
                SKIP
            IF
              w > half
                SKIP
              TRUE
                VAL off IS REAL32 ROUND ((dx + 2) * (dx + 2)) :
                SEQ
                  light := (0.66(REAL32) - (off * 0.0060(REAL32))) + ((noise ((REAL32 ROUND wx) * 0.4(REAL32), (REAL32 ROUND wy) * 0.2(REAL32)) - 0.5(REAL32)) * 0.12(REAL32))
                  IF
                    ((ly = 8) OR (ly = 42)) OR (ly = 3)
                      light := light * 0.5(REAL32)
                    ((ly = 21) OR (ly = 32)) AND (w < 7)
                      light := light * 0.72(REAL32)
                    TRUE
                      SKIP
          --}}}
        t = t.exit
          --{{{  the way out: a big arch full of light
          VAL dx IS lx - 16 :
          VAL dy IS ly - 16 :
          INT d :
          SEQ
            d := dx * dx
            IF
              dy < 0
                d := d + (dy * dy)
              TRUE
                SKIP
            IF
              d > 226
                SKIP
              d > 145
                SEQ
                  light := 0.62(REAL32) + (0.03(REAL32) * (REAL32 ROUND (hash (lx, ly) /\ 3)))
                  IF
                    ((ly \ 8) = 0) AND (dy >= 0)
                      light := 0.28(REAL32)
                    TRUE
                      SKIP
              TRUE
                VAL far IS d + ((ly - 30) * ((ly - 30) / 3)) :
                SEQ
                  colour := c.gate.of.light + ((far + (hash (wx, wy) / 6)) / 28)
                  IF
                    colour > (c.gate.of.light + 7)
                      colour := c.gate.of.light + 7
                    TRUE
                      SKIP
          --}}}
        (t >= 'A') AND (t <= 'H')
          --{{{  slot of a gate, the bars are painted later
          IF
            ((lx > 6) AND (lx < 26)) AND (ly < 4)
              light := 0.10(REAL32)
            ((lx = 6) OR (lx = 26)) AND (ly < 48)
              light := light * 0.5(REAL32)
            TRUE
              SKIP
          --}}}
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC slab
  PROC slab ()
    VAL n IS noise ((REAL32 ROUND wx) * 0.23(REAL32), (REAL32 ROUND wy) * 0.9(REAL32)) :
    VAL joint IS (wx + (r * 9)) \ 32 :
    INT ring :
    SEQ
      IF
        ly < 54
          --{{{  the top
          SEQ
            light := (0.86(REAL32) - ((REAL32 ROUND (ly - slab.top)) * 0.035(REAL32))) + ((n - 0.5(REAL32)) * 0.22(REAL32))
            IF
              ((joint - (ly - slab.top)) = 0) OR ((joint - (ly - slab.top)) = 17)
                light := light * 0.66(REAL32)
              TRUE
                SKIP
          --}}}
        TRUE
          --{{{  the front
          SEQ
            light := (0.46(REAL32) - ((REAL32 ROUND (ly - 54)) * 0.05(REAL32))) + ((n - 0.5(REAL32)) * 0.16(REAL32))
            IF
              ly = 54
                light := 0.60(REAL32)
              (lx = 0) OR (lx = 16)
                light := light * 0.5(REAL32)
              TRUE
                SKIP
          --}}}
      IF
        t = t.window
          VAL slant IS (ly - 38) / 2 :
          IF
            ((lx - slant) > 8) AND (((lx - slant) < 24) AND (ly < 54))
              light := light + 0.14(REAL32)
            TRUE
              SKIP
        t = t.loose
          --{{{  cracks
          SEQ
            ring := (lx - 16) + ((hash (ly, 77) /\ 7) - 3)
            IF
              (ring = 0) OR ((ring = (ly - 47)) OR (ring = (-9)))
                light := light * 0.45(REAL32)
              (lx = 0) OR (lx = 31)
                light := light * 0.4(REAL32)
              TRUE
                light := light * 0.93(REAL32)
          --}}}
        TRUE
          SKIP
      --{{{  free ends
      IF
        (lx > 29) AND (NOT right.floor)
          light := light * 0.55(REAL32)
        (lx = 0) AND (NOT left.floor)
          light := light * 1.15(REAL32)
        TRUE
          SKIP
      --}}}
  :
  --}}}
  SEQ
    find.torches (rx, ry)
    loose := number >= room.y
    IF
      loose
        VAL k IS number - room.y :
        y := ((k / slab.high) * tile.y) + (slab.top + (k \ slab.high))
      TRUE
        y := number
    wy := (ry * room.y) + y
    r := wy / tile.y
    ly := wy \ tile.y
    SEQ x = 0 FOR world.x
      SEQ
        wx := (rx * world.x) + x
        lx := x /\ (tile.x - 1)
        IF
          lx = 0
            --{{{  the next tile
            SEQ
              c := wx / tile.x
              t := tile (c, r)
              this.floor := floor.at (c, r, loose)
              left.floor := floor.at (c - 1, r, loose) OR (tile (c - 1, r) = t.wall)
              right.floor := floor.at (c + 1, r, loose) OR (tile (c + 1, r) = t.wall)
            --}}}
          TRUE
            SKIP
        colour := -1
        IF
          t = t.wall
            --{{{  stones in front
            SEQ
              bricks (wx, wy, 32, 20, 0.50(REAL32), 0.17(REAL32), 0.42(REAL32))
              IF
                (lx < 2) AND (tile (c - 1, r) <> t.wall)
                  light := light * 1.3(REAL32)
                (lx > 29) AND (tile (c + 1, r) <> t.wall)
                  light := light * 0.55(REAL32)
                TRUE
                  SKIP
            --}}}
          this.floor AND (ly >= slab.top)
            slab ()
          TRUE
            back.wall ()
        IF
          colour >= 0
            line[x] := BYTE colour
          TRUE
            --{{{  how much light, how warm
            VAL dots IS [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]] :
            REAL32 warm, dot :
            INT shade, step :
            SEQ
              warm := 0.0(REAL32)
              SEQ k = 0 FOR torches
                VAL dx IS torch[k][0] - x :
                VAL dy IS torch[k][1] - y :
                VAL d IS (dx * dx) + (dy * dy) :
                IF
                  d < 9216
                    REAL32 a :
                    SEQ
                      a := 1.0(REAL32) - ((REAL32 ROUND d) / 9216.0(REAL32))
                      IF
                        torch[k][2] = r
                          warm := warm + (a * a)
                        TRUE                 -- floors keep the light back
                          warm := warm + ((a * a) * 0.35(REAL32))
                  TRUE
                    SKIP
              dot := ((REAL32 ROUND dots[y /\ 3][x /\ 3]) / 16.0(REAL32))
              IF
                warm > 1.0(REAL32)
                  warm := 1.0(REAL32)
                TRUE
                  SKIP
              light := (light * (0.80(REAL32) + (warm * 0.62(REAL32)))) * 15.0(REAL32)
              shade := INT TRUNC (light + dot)
              step := INT TRUNC ((warm * 7.0(REAL32)) + dot)
              IF
                shade > 15
                  shade := 15
                shade < 0
                  shade := 0
                TRUE
                  SKIP
              IF
                step > 7
                  step := 7
                TRUE
                  SKIP
              line[x] := BYTE (c.stone + ((step * 16) + shade))
            --}}}
:
--}}}
