-- PEN.INC - the pens: a fence, plants, ponds. Needs PAINT.INC

INT random :
--{{{  PROC dice
PROC dice (INT n, VAL INT below)
  SEQ
    random := (random TIMES 1103515245) PLUS 12345
    n := ((random >> 16) /\ #7FFF) \ below
:
--}}}
--{{{  PROC pond
PROC pond (VAL INT ramp, cx, cy, rx, ry)
  INT q, k, wave :
  SEQ y = cy - ry FOR (2 * ry) + 1
    IF
      (y < 0) OR (y >= pen.y)
        SKIP
      TRUE
        SEQ x = cx - rx FOR (2 * rx) + 1
          IF
            (x < 0) OR (x >= pen.x)
              SKIP
            TRUE
              SEQ
                q := (((x - cx) * (x - cx)) * 256) / (rx * rx)
                q := q + ((((y - cy) * (y - cy)) * 256) / (ry * ry))
                IF
                  q > 256
                    SKIP
                  q > 205
                    work[y][x] := BYTE ((c.path << 4) \/ (6 + ((y - (cy - ry)) / 3)))
                  TRUE
                    SEQ
                      k := 7 + (((y - cy) * 3) / ry)
                      wave := ((x + (y * 7)) \ 23)
                      IF
                        ((y \ 5) = 0) AND (wave < 7)
                          k := k + 3
                        TRUE
                          SKIP
                      clamp (k, 1, 15)
                      work[y][x] := BYTE ((ramp << 4) \/ k)
:
--}}}
--{{{  plants and stones
--{{{  PROC bush
PROC bush (VAL INT x, y)
  SEQ
    ball.at (c.leaf, -2, TRUE, x - 6, y, 11)
    ball.at (c.leaf, -1, TRUE, x + 6, y, 11)
    ball.at (c.leaf, 0, TRUE, x, y - 3, 13)
    ball.at (c.red, 2, FALSE, x - 5, y, 2)
    ball.at (c.red, 2, FALSE, x + 3, y - 4, 2)
:
--}}}
--{{{  PROC tree
PROC tree (VAL INT x, y, high)
  SEQ
    stick (c.wood, -2, TRUE, x, y, 6, x + 1, y - high, 4)
    ball.at (c.leaf, -2, TRUE, x - 8, (y - high) + 2, 16)
    ball.at (c.leaf, -1, TRUE, x + 9, (y - high) + 1, 16)
    ball.at (c.leaf, 0, TRUE, x, y - (high + 5), 20)
:
--}}}
--{{{  PROC flat.tree
PROC flat.tree (VAL INT x, y, high)
  -- as in the savanna
  SEQ
    stick (c.wood, -2, TRUE, x, y, 5, x + 3, y - high, 3)
    stick (c.wood, -2, TRUE, x + 2, y - (high / 2), 3, x - 6, y - high, 2)
    stick (c.leaf, -1, TRUE, x - 11, y - high, 8, x + 13, y - high, 8)
    stick (c.leaf, 0, TRUE, x - 4, y - (high + 4), 8, x + 7, y - (high + 4), 7)
:
--}}}
--{{{  PROC rock
PROC rock (VAL INT x, y, size)
  SEQ
    stick (c.path, -4, TRUE, x - size, y, size, x + size, y, size + 3)
    ball.at (c.path, -2, TRUE, x, y - (size / 2), size * 2)
:
--}}}
--{{{  PROC reeds
PROC reeds (VAL INT x, y)
  SEQ i = 0 FOR 4
    VAL a IS x + (i * 4) :
    VAL h IS 11 + ((i * 5) \ 7) :
    SEQ
      stick (c.leaf, 0, FALSE, a, y, 2, a + 1, y - h, 1)
      stick (c.wood, -1, FALSE, a + 1, y - h, 3, a + 1, y - (h + 3), 3)
:
--}}}
--{{{  PROC bamboo
PROC bamboo (VAL INT x, y, high)
  SEQ
    stick (c.leaf, 2, TRUE, x, y, 4, x, y - high, 4)
    SEQ i = 1 FOR (high / 8)
      SEQ
        box (c.leaf, -7, x - 2, y - (i * 8), 4, 1)
        IF
          (i /\ 1) = 0
            stick (c.leaf, 1, FALSE, x, y - (i * 8), 2, x + 7, y - ((i * 8) + 4), 1)
          TRUE
            stick (c.leaf, 1, FALSE, x, y - (i * 8), 2, x - 7, y - ((i * 8) + 3), 1)
:
--}}}
--{{{  PROC mushroom
PROC mushroom (VAL INT x, y, size)
  SEQ
    stick (c.ice, 1, TRUE, x, y, size, x, y - size, size - 1)
    stick (c.red, 0, TRUE, x - (size / 2), y - (size + 1), size + 2, x + (size / 2), y - (size + 1), size + 2)
    ball.at (c.ice, 4, FALSE, x - 2, y - (size + 2), 3)
    ball.at (c.ice, 4, FALSE, x + 3, y - (size + 1), 2)
:
--}}}
--}}}
--{{{  PROC fence
PROC fence (VAL INT y)
  SEQ
    SEQ i = 0 FOR 2
      stick (c.wood, 1, TRUE, -4, (y + 4) + (i * 7), 3, pen.x + 4, (y + 4) + (i * 7), 3)
    SEQ i = 0 FOR 6
      stick (c.wood, 2, TRUE, 4 + (i * 16), y, 5, 4 + (i * 16), y + 15, 5)
:
--}}}
--{{{  PROC paint.pen
PROC paint.pen (VAL INT style, seed)
  VAL ground IS [c.sand, c.grass, c.ice, c.grass, c.leaf, c.sand, c.grass, c.grass, c.earth,
                 c.grass, c.grass, c.grass] :
  VAL ramp IS ground[style] :
  INT n, k, a, b :
  SEQ
    random := (seed * 7919) + 31
    --{{{  the ground, a bit uneven
    SEQ y = 0 FOR pen.y
      SEQ x = 0 FOR pen.x
        SEQ
          dice (n, 12)
          k := 8 + ((y - 30) / 24)
          IF
            n < 2
              k := k - 1
            n > 9
              k := k + 1
            TRUE
              SKIP
          IF
            style = 4
              k := k - 1
            TRUE
              SKIP
          work[y][x] := BYTE ((ramp << 4) \/ k)
    IF
      (ramp = c.grass) OR (ramp = c.leaf)
        SEQ i = 0 FOR 22
          SEQ
            dice (a, pen.x - 4)
            dice (b, pen.y - 26)
            VAL x IS a + 2 :
            VAL y IS b + 22 :
            SEQ
              work[y][x] := BYTE ((ramp << 4) \/ 5)
              work[y - 1][x] := BYTE ((ramp << 4) \/ 13)
              work[y - 1][x + 1] := BYTE ((ramp << 4) \/ 6)
              work[y - 2][x + 1] := BYTE ((ramp << 4) \/ 12)
      TRUE
        SEQ i = 0 FOR 7
          SEQ
            dice (a, pen.x - 4)
            dice (b, pen.y - 26)
            ball.at (ramp, 1, TRUE, a + 2, b + 22, 2)
    --}}}
    CASE style
      0
        SEQ
          fence (8)
          flat.tree (18, 32, 22)
          rock (72, 28, 7)
      1
        SEQ
          fence (8)
          pond (c.water, 62, 40, 23, 9)
          tree (12, 28, 13)
      2
        SEQ
          pond (c.water, 30, 40, 27, 11)
          SEQ i = 0 FOR 6
            SEQ
              dice (n, 9)
              box (c.ice, 1 - (i /\ 1), (i * 16) - 3, 14 - n, 17, 14 + n)
              box (c.ice, -6, (i * 16) - 3, 28, 17, 1)
          rock (70, 40, 5)
      3
        SEQ
          fence (8)
          pond (c.water, 46, 44, 36, 13)
          reeds (6, 40)
          reeds (70, 38)
      4
        SEQ
          fence (8)
          pond (c.water, 40, 44, 34, 12)
          stick (c.wood, -2, TRUE, 60, 34, 8, 82, 38, 9)
          ball.at (c.sand, 0, FALSE, 82, 38, 5)
          reeds (4, 38)
      5
        SEQ
          fence (8)
          flat.tree (70, 38, 30)
          bush (14, 30)
      6
        SEQ
          fence (8)
          tree (13, 34, 18)
          tree (72, 36, 20)
          stick (c.sand, -2, TRUE, 16, 14, 2, 44, 24, 2)
          stick (c.sand, -2, TRUE, 44, 24, 2, 70, 14, 2)
          ball.at (c.gold, 1, TRUE, 44, 27, 7)
      7
        SEQ
          fence (8)
          SEQ i = 0 FOR 4
            bamboo (6 + (i * 7), 30 + ((i /\ 1) * 5), 26 - (i * 2))
          rock (68, 30, 7)
      8
        SEQ
          fence (8)
          mushroom (14, 32, 8)
          mushroom (27, 36, 5)
          bush (68, 26)
      9
        --{{{  a crate, and somebody is waiting inside
        SEQ
          fence (8)
          box (c.grass, -8, 22, 68, 50, 5)
          box (c.wood, -7, 21, 33, 46, 38)
          SEQ i = 0 FOR 4
            box (c.wood, 1, 22, 34 + (i * 9), 44, 8)
          box (c.wood, 2, 22, 34, 6, 35)
          box (c.wood, 0, 60, 34, 6, 35)
          box (c.grey, -8, 33, 45, 22, 9)
          SEQ i = 0 FOR 5
            box (c.gold, 1, 25 + (i * 9), 70, 3, 4)
        --}}}
      10
        --{{{  the hut of the root, with the PC at the window
        SEQ
          tree (8, 40, 20)
          tree (80, 44, 22)
          box (c.grass, -8, 14, 72, 62, 5)
          box (c.sand, 0, 16, 30, 56, 44)
          SEQ i = 0 FOR 8
            box (c.sand, -3, 16 + (i * 7), 36, 1, 38)
          SEQ i = 0 FOR 13
            stick (c.red, (i /\ 1) * 2, TRUE, 44, 10, 3, 10 + ((i * 68) / 12), 32, 5)
          box (c.wood, -4, 22, 42, 28, 20)
          box (c.water, -5, 24, 44, 24, 16)
          box (c.path, 2, 28, 45, 16, 13)
          box (c.grey, -9, 30, 47, 12, 8)
          box (c.path, 0, 26, 58, 20, 3)
          box (c.wood, 1, 20, 61, 32, 3)
          box (c.wood, -3, 56, 46, 13, 28)
          box (c.wood, 0, 57, 47, 11, 27)
          ball.at (c.gold, 2, FALSE, 59, 61, 3)
        --}}}
      ELSE
        SEQ
          bush (20, 30)
          bush (64, 50)
:
--}}}
