-- COLLECT.INC - takes everything from the workers and gives them their orders, needs PROTOCOL.INC
--
-- It runs beside the game at high priority. While the game is busy the parts wait here and
-- not in the network.

--{{{  PROC collect
PROC collect ([4]CHAN OF UP from.child, VAL [4]BOOL child, CHAN OF BOOL more,
              CHAN OF UP ready, CHAN OF BOOL stop)
  -- more: TRUE asks for the next of the others, it comes over ready
  VAL room IS 40 :
  [room][most.up]BYTE store :
  [room][3]INT label :
  [most.up]BYTE bytes :
  INT first, number, kind, n, size :
  BOOL any, going, wanted :
  SEQ
    first := 0
    number := 0
    wanted := FALSE
    going := TRUE
    WHILE going
      SEQ
        PRI ALT
          ALT i = 0 FOR 4
            (child[i] AND (number < room)) & from.child[i] ? kind; n; size::bytes
              INT at :
              SEQ
                at := (first + number) \ room
                label[at][0] := kind
                label[at][1] := n
                label[at][2] := size
                [store[at] FROM 0 FOR size] := [bytes FROM 0 FOR size]
                number := number + 1
          more ? any
            wanted := TRUE
          stop ? any
            going := FALSE
        IF
          wanted AND (number > 0)
            SEQ
              ready ! label[first][0]; label[first][1]; label[first][2]::store[first]
              first := (first + 1) \ room
              number := number - 1
              wanted := FALSE
          TRUE
            SKIP
:
--}}}
--{{{  PROC stop.collect
PROC stop.collect (CHAN OF UP ready, CHAN OF BOOL stop)
  -- it may just try to give something to the game, so listen while it stops
  CHAN OF BOOL stopped :
  PAR
    SEQ
      stop ! TRUE
      stopped ! TRUE
    [most.up]BYTE bytes :
    INT kind, number, size :
    BOOL going :
    SEQ
      going := TRUE
      WHILE going
        ALT
          ready ? kind; number; size::bytes
            SKIP
          stopped ? going
            going := FALSE
:
--}}}
--{{{  PROC poster
PROC poster (CHAN OF DOWN orders, [4]CHAN OF DOWN to.child, VAL [4]BOOL child, CHAN OF BOOL posted)
  -- the game never waits until an order is on its way. It has to go on reading what comes up,
  -- or all would wait for each other. An empty order: send the rest, then stop
  VAL room IS 64 :
  CHAN OF DOWN next :
  CHAN OF BOOL ask :
  PAR
    --{{{  queue
    [room][most.down]INT queue :
    [room]INT sizes :
    INT first, number :
    BOOL going, any :
    SEQ
      first := 0
      number := 0
      going := TRUE
      WHILE going OR (number > 0)
        ALT
          (going AND (number < room)) & orders ? sizes[(first + number) \ room]::queue[(first + number) \ room]
            IF
              sizes[(first + number) \ room] = 0
                going := FALSE
              TRUE
                number := number + 1
          (number > 0) & ask ? any
            SEQ
              next ! sizes[first]::queue[first]
              first := (first + 1) \ room
              number := number - 1
      ask ? any
      next ! 0::queue[0]
      posted ! TRUE
    --}}}
    --{{{  down the tree
    [most.down]INT words :
    INT size :
    BOOL going :
    SEQ
      going := TRUE
      WHILE going
        SEQ
          ask ! TRUE
          next ? size::words
          IF
            size = 0
              going := FALSE
            TRUE
              PAR i = 0 FOR 4
                IF
                  child[i]
                    to.child[i] ! size::words
                  TRUE
                    SKIP
    --}}}
:
--}}}
