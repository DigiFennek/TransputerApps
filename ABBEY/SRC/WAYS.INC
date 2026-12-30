-- WAYS.INC - the novice shows how it goes: reads ABBEY.WAY, needs LEVEL.INC
--
-- For each level the file has the keys of a whole game, found by a program with the same
-- rules. The rules only use whole numbers and ticks, so the same keys always lead to the
-- same end, with every fight on the way. A way begins with = and the check number of its
-- level. It does not fit any more if a level is changed. After that: a character for the
-- keys (64 + 1 left, 2 right, 4 up, 8 down, 16 careful, 32 strike) and for how many ticks.

VAL max.ways IS 16 * 1024 :
[max.ways]BYTE ways :
INT ways.size :
INT way.at :                         -- of this level, -1: there is none
INT way.next, way.left, way.keys :
BOOL demo, ask.demo :                -- it is running, it is wanted

--{{{  PROC read.ways
PROC read.ways ()
  INT32 stream :
  BYTE result :
  [512]BYTE block :
  INT size :
  SEQ
    ways.size := 0
    way.at := -1
    demo := FALSE
    ask.demo := FALSE
    so.open (fs, ts, "abbey.way", spt.binary, spm.input, stream, result)
    IF
      result = spr.ok
        SEQ
          size := 1
          WHILE size > 0
            SEQ
              so.read (fs, ts, stream, size, block)
              IF
                (ways.size + size) > max.ways
                  size := 0
                TRUE
                  SEQ
                    [ways FROM ways.size FOR size] := [block FROM 0 FOR size]
                    ways.size := ways.size + size
          so.close (fs, ts, stream, result)
      TRUE
        SKIP
:
--}}}
--{{{  PROC way.number
PROC way.number (INT at, n)
  -- the number at this place
  BOOL more :
  SEQ
    n := 0
    more := TRUE
    WHILE more
      IF
        at >= ways.size
          more := FALSE
        (ways[at] >= '0') AND (ways[at] <= '9')
          SEQ
            n := (n * 10) + ((INT ways[at]) - (INT '0'))
            at := at + 1
        TRUE
          more := FALSE
:
--}}}
--{{{  PROC find.way
PROC find.way ()
  -- right after open.level, while the map is as in the file
  INT check, at, n :
  SEQ
    check := 17
    SEQ r = 0 FOR map.h
      SEQ c = 0 FOR map.w
        check := ((check * 31) + (INT map[(r * max.w) + c])) /\ #FFFFFF
    check := ((check * 31) + start.c) /\ #FFFFFF
    check := ((check * 31) + start.r) /\ #FFFFFF
    SEQ i = 0 FOR guards
      SEQ
        check := ((check * 31) + g.c[i]) /\ #FFFFFF
        check := ((check * 31) + g.row[i]) /\ #FFFFFF
        check := ((check * 31) + g.skill[i]) /\ #FFFFFF
    way.at := -1
    at := 0
    WHILE at < ways.size
      IF
        ways[at] = '='
          SEQ
            at := at + 1
            way.number (at, n)
            IF
              n = check
                SEQ
                  way.at := at
                  at := ways.size
              TRUE
                SKIP
        TRUE
          at := at + 1
    way.next := way.at
    way.left := 0
    way.keys := 0
:
--}}}
--{{{  PROC next.keys
PROC next.keys ()
  -- way.keys for the next tick. After the end nothing is pressed
  SEQ
    WHILE (way.left = 0) AND ((way.next < ways.size) AND (ways[way.next] < '@'))
      IF
        ways[way.next] = '='
          SEQ
            way.keys := 0
            way.left := 1000000
        TRUE
          way.next := way.next + 1           -- end of a line
    IF
      way.left > 0
        SKIP
      way.next >= ways.size
        SEQ
          way.keys := 0
          way.left := 1000000
      TRUE
        SEQ
          way.keys := (INT ways[way.next]) /\ 63
          way.next := way.next + 1
          way.number (way.next, way.left)
    way.left := way.left - 1
:
--}}}
