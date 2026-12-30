-- COLLECT.INC - takes everything from the workers, needs PROTOCOL.INC
--
-- It runs beside the game at high priority. While the game is busy the tiles wait here and not
-- in the network, so the pixels of the ball never have to queue behind them.

PROTOCOL BALLS IS INT; INT::[]BYTE : -- worker, its pixels

--{{{  PROC collect
PROC collect ([4]CHAN OF UP from.child, VAL [4]BOOL child, CHAN OF BOOL more,
              CHAN OF UP ready, CHAN OF BALLS balls, CHAN OF BOOL stop)
  -- more: TRUE asks for the next of the others, it comes over ready
  VAL room IS 96 :
  [room][256]BYTE store :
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
              IF
                kind = u.ball
                  balls ! n; size::bytes
                TRUE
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
