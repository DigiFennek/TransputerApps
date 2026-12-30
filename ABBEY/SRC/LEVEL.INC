-- LEVEL.INC - reads ABBEY.LVL, the levels as matrices of characters
-- needs PROTOCOL.INC, hostio and the channels fs, ts. The file explains itself

VAL max.text IS 48 * 1024 :
VAL max.levels IS 100 :
[max.text]BYTE text :
INT text.size, levels :
[max.levels]INT level.at :           -- place in text, behind the word level

[max.map]BYTE map :
INT map.w, map.h :
[40]BYTE level.name :
INT start.c, start.r :
VAL max.guards IS 16 :
INT guards :                         -- '1' '2' '3': a guard, how good he is
[max.guards]INT g.c, g.row, g.skill :

--{{{  PROC read.file
PROC read.file (BOOL ok)
  INT32 stream :
  BYTE result :
  [512]BYTE block :
  INT size :
  BOOL new.line :
  VAL word IS "level " :
  SEQ
    text.size := 0
    levels := 0
    so.open (fs, ts, "abbey.lvl", spt.binary, spm.input, stream, result)
    ok := result = spr.ok
    IF
      ok
        SEQ
          size := 1
          WHILE size > 0
            SEQ
              so.read (fs, ts, stream, size, block)
              IF
                (text.size + size) > max.text
                  size := 0
                TRUE
                  SEQ
                    [text FROM text.size FOR size] := [block FROM 0 FOR size]
                    text.size := text.size + size
          so.close (fs, ts, stream, result)
      TRUE
        SKIP
    --{{{  where are the levels?
    new.line := TRUE
    SEQ i = 0 FOR text.size
      SEQ
        IF
          ((i + 6) < text.size) AND (new.line AND (levels < max.levels))
            IF
              IF k = 0 FOR 6
                text[i + k] <> word[k]
                  SKIP
              TRUE
                SEQ
                  level.at[levels] := i + 6
                  levels := levels + 1
              TRUE
                SKIP
          TRUE
            SKIP
        new.line := (text[i] = '*n') OR (text[i] = '*c')
    --}}}
    ok := levels > 0
:
--}}}
--{{{  PROC next.line
PROC next.line (INT at, start, length)
  -- the line at this place, without the end of the line
  SEQ
    start := at
    WHILE (at < text.size) AND ((text[at] <> '*n') AND (text[at] <> '*c'))
      at := at + 1
    length := at - start
    WHILE (length > 0) AND (text[(start + length) - 1] = ' ')
      length := length - 1
    IF
      (at < text.size) AND (text[at] = '*c')
        at := at + 1
      TRUE
        SKIP
    IF
      (at < text.size) AND (text[at] = '*n')
        at := at + 1
      TRUE
        SKIP
:
--}}}
--{{{  PROC open.level
PROC open.level (VAL INT number)
  -- fills map, what is missing at the edge becomes wall
  INT at, end, start, length :
  SEQ
    SEQ i = 0 FOR max.map
      map[i] := t.wall
    map.w := cols
    map.h := 0
    start.c := 1
    start.r := 0
    guards := 0
    at := level.at[number]
    end := text.size
    IF
      (number + 1) < levels
        end := level.at[number + 1] - 6
      TRUE
        SKIP
    --{{{  name
    next.line (at, start, length)
    SEQ i = 0 FOR SIZE level.name
      IF
        i < length
          level.name[i] := text[start + i]
        TRUE
          level.name[i] := ' '
    --}}}
    WHILE at < end
      SEQ
        next.line (at, start, length)
        IF
          (length = 0) OR (map.h = max.h)
            SKIP
          text[start] = ';'
            SKIP
          TRUE
            SEQ
              IF
                length > max.w
                  length := max.w
                TRUE
                  SKIP
              [map FROM map.h * max.w FOR length] := [text FROM start FOR length]
              SEQ i = 0 FOR length
                IF
                  text[start + i] = t.start
                    SEQ
                      start.c := i
                      start.r := map.h
                      map[(map.h * max.w) + i] := t.floor
                  (text[start + i] >= '1') AND (text[start + i] <= '3')
                    SEQ
                      map[(map.h * max.w) + i] := t.floor
                      IF
                        guards < max.guards
                          SEQ
                            g.c[guards] := i
                            g.row[guards] := map.h
                            g.skill[guards] := (INT text[start + i]) - (INT '0')
                            guards := guards + 1
                        TRUE
                          SKIP
                  TRUE
                    SKIP
              IF
                length > map.w
                  map.w := length
                TRUE
                  SKIP
              map.h := map.h + 1
    IF
      map.h = 0
        map.h := 1
      TRUE
        SKIP
    --{{{  a wall can carry somebody: right above it is always a floor
    SEQ i = 0 FOR max.w * (map.h - 1)
      IF
        map[i + max.w] <> t.wall
          SKIP
        (map[i] = t.none) OR (map[i] = t.loose)
          map[i] := t.floor
        map[i] = t.hole
          map[i] := t.window
        TRUE
          SKIP
    --}}}
    -- whole rooms
    map.w := ((map.w + (cols - 1)) / cols) * cols
    map.h := ((map.h + (rows - 1)) / rows) * rows
:
--}}}
