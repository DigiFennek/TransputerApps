-- COLLECT.INC - takes everything that comes up the tree, needs PROTOCOL.INC

PROTOCOL WAYS IS [max.bugs]INT :

--{{{  PROC collector
PROC collector ([4]CHAN OF REPORTS from.child, VAL [4]BOOL child,
                CHAN OF INT want.line, CHAN OF LINES lines,
                CHAN OF INT want.ways, CHAN OF WAYS ways)
  -- While the player is busy, the lines of the next temple arrive here. The game gets
  -- them in the same order, and the decisions of the bugs when it asks for them
  [y.size][x.size]BYTE picture :
  [y.size]INT order :
  INT arrived, taken :
  [max.bugs]INT way :
  [x.size]BYTE line :
  INT y, bug, choice, any :
  PROC store ()
    SEQ
      picture[y] := line
      order[arrived] := y
      arrived := arrived + 1
  :
  SEQ
    arrived := 0
    taken := 0
    SEQ i = 0 FOR max.bugs
      way[i] := -1
    WHILE TRUE
      PRI ALT
        want.ways ? any
          SEQ
            ways ! way
            SEQ i = 0 FOR max.bugs
              way[i] := -1
        (taken < arrived) & want.line ? any
          SEQ
            lines ! order[taken]; picture[order[taken]]
            taken := taken + 1
            IF
              taken = y.size                 -- ready for the next temple
                SEQ
                  arrived := 0
                  taken := 0
              TRUE
                SKIP
        ALT i = 0 FOR 4
          child[i] & from.child[i] ? CASE
            r.line; y; line
              store ()
            r.way; bug; choice
              way[bug] := choice
:
--}}}
