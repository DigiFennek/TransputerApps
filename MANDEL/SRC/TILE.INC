-- TILE.INC - calculates one tile, needs PROTOCOL.INC and KERNEL.INC

--{{{  REAL32 FUNCTION log2
REAL32 FUNCTION log2 (VAL REAL32 value)
  -- good for two digits, that is enough for a colour
  REAL32 result :
  VALOF
    INT bits, whole :
    REAL32 part :
    SEQ
      VAL INT raw RETYPES value :
      SEQ
        whole := ((raw >> 23) /\ #FF) - 127
        bits := (raw /\ #7FFFFF) \/ #3F800000
      VAL REAL32 m RETYPES bits :
      part := ((((-0.33333(REAL32)) * m) + 2.0(REAL32)) * m) - 1.66667(REAL32)
      result := (REAL32 ROUND whole) + part
    RESULT result
:
--}}}
--{{{  PROC calculate
PROC calculate (VAL [job.size]INT job, [tile.size]BYTE tile, CHAN OF INT ask, reply, BOOL ok)
  -- ok: FALSE if nobody wants the tile any more
  VAL [2]INT left.words IS [job FROM job.left FOR 2] :
  VAL [2]INT top.words  IS [job FROM job.top FOR 2] :
  VAL [2]INT step.words IS [job FROM job.step FOR 2] :
  VAL REAL64 left RETYPES left.words :
  VAL REAL64 top  RETYPES top.words :
  VAL REAL64 step RETYPES step.words :
  VAL most IS job[job.most] :
  VAL unknown IS #FF(BYTE) :
  VAL patience IS 12000 :            -- iterations, then ask again if the tile is still wanted
  BOOL short :                       -- 32 bits are enough
  INT done :

  --{{{  PROC pixel
  PROC pixel (VAL INT i, j)
    VAL at IS (j * tile.x) + i :
    IF
      (tile[at] <> unknown) OR (NOT ok)
        SKIP
      TRUE
        REAL64 cx, cy, u, v, p :
        INT rest :
        REAL32 size :
        SEQ
          cx := left + (step * (REAL64 ROUND i))
          cy := top - (step * (REAL64 ROUND j))
          -- the two biggest parts of the set need no iterations
          v := cy * cy
          u := cx - 0.25(REAL64)
          p := (u * u) + v
          IF
            ((p * (p + u)) < (v * 0.25(REAL64))) OR
              ((((cx + 1.0(REAL64)) * (cx + 1.0(REAL64))) + v) < 0.0625(REAL64))
              tile[at] := BYTE c.inside
            TRUE
              SEQ
                IF
                  short
                    iterate.32 (REAL32 ROUND cx, REAL32 ROUND cy, most, rest, size)
                  TRUE
                    iterate.64 (cx, cy, most, rest, size)
                IF
                  rest = 0
                    tile[at] := BYTE c.inside
                  TRUE
                    -- the fraction makes the colours smooth. The root of the number of
                    -- iterations: fine steps far away, not too wild near the set
                    VAL REAL32 n IS ((REAL32 ROUND (most - rest)) + 5.0(REAL32)) - log2 (log2 (size)) :
                    tile[at] := BYTE (c.first + ((INT TRUNC (SQRT (n) * 24.0(REAL32))) \ c.many))
                --{{{  still wanted?
                done := done + (most - rest)
                IF
                  done > patience
                    INT serial :
                    SEQ
                      done := 0
                      ask ! 1
                      reply ? serial
                      ok := serial = job[job.serial]
                  TRUE
                    SKIP
                --}}}
  :
  --}}}

  -- If the whole border of a rectangle belongs to the set, everything inside does too.
  -- Otherwise cut it into halves and look again
  VAL room IS 24 :
  [room][4]INT todo :
  INT number :
  SEQ
    ok := TRUE
    done := 0
    short := step > 0.00002(REAL64)
    SEQ i = 0 FOR tile.size
      tile[i] := unknown
    todo[0] := [0, 0, tile.x - 1, tile.y - 1]
    number := 1
    WHILE (number > 0) AND ok
      INT x0, y0, x1, y1, inside, border :
      SEQ
        number := number - 1
        x0 := todo[number][0]
        y0 := todo[number][1]
        x1 := todo[number][2]
        y1 := todo[number][3]
        --{{{  the border
        inside := 0
        border := 2 * ((x1 - x0) + (y1 - y0))
        SEQ i = x0 FOR (x1 - x0) + 1
          SEQ
            pixel (i, y0)
            pixel (i, y1)
        SEQ j = y0 FOR (y1 - y0) + 1
          SEQ
            pixel (x0, j)
            pixel (x1, j)
        SEQ i = x0 FOR (x1 - x0)
          SEQ
            IF
              tile[(y0 * tile.x) + i] = (BYTE c.inside)
                inside := inside + 1
              TRUE
                SKIP
            IF
              tile[((y1 * tile.x) + i) + 1] = (BYTE c.inside)
                inside := inside + 1
              TRUE
                SKIP
        SEQ j = y0 FOR (y1 - y0)
          SEQ
            IF
              tile[((j + 1) * tile.x) + x0] = (BYTE c.inside)
                inside := inside + 1
              TRUE
                SKIP
            IF
              tile[(j * tile.x) + x1] = (BYTE c.inside)
                inside := inside + 1
              TRUE
                SKIP
        --}}}
        IF
          inside = border
            SEQ j = y0 + 1 FOR (y1 - y0) - 1
              SEQ i = x0 + 1 FOR (x1 - x0) - 1
                tile[(j * tile.x) + i] := BYTE c.inside
          (inside = 0) OR (((x1 - x0) < 4) OR ((y1 - y0) < 4))
            SEQ j = y0 + 1 FOR (y1 - y0) - 1
              SEQ i = x0 + 1 FOR (x1 - x0) - 1
                pixel (i, j)
          (x1 - x0) >= (y1 - y0)
            VAL m IS (x0 + x1) / 2 :
            SEQ
              todo[number] := [m, y0, x1, y1]
              todo[number + 1] := [x0, y0, m, y1]
              number := number + 2
          TRUE
            VAL m IS (y0 + y1) / 2 :
            SEQ
              todo[number] := [x0, m, x1, y1]
              todo[number + 1] := [x0, y0, x1, m]
              number := number + 2
:
--}}}
