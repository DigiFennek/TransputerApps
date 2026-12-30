-- BOOK.INC - how to begin a game
-- needs RULES.INC

VAL book.length IS 10 :              -- half moves of each line
VAL book IS ["e2e4e7e5g1f3b8c6f1b5a7a6b5a4g8f6e1g1f8e7",
             "e2e4e7e5g1f3b8c6f1c4f8c5c2c3g8f6d2d3d7d6",
             "e2e4e7e5g1f3b8c6d2d4e5d4f3d4g8f6b1c3f8b4",
             "e2e4e7e5g1f3g8f6f3e5d7d6e5f3f6e4d2d4d6d5",
             "e2e4c7c5g1f3d7d6d2d4c5d4f3d4g8f6b1c3a7a6",
             "e2e4c7c5g1f3b8c6d2d4c5d4f3d4g8f6b1c3d7d6",
             "e2e4c7c5g1f3e7e6d2d4c5d4f3d4a7a6f1d3g8f6",
             "e2e4c7c5b1c3b8c6g2g3g7g6f1g2f8g7d2d3d7d6",
             "e2e4e7e6d2d4d7d5b1c3g8f6c1g5f8e7e4e5f6d7",
             "e2e4e7e6d2d4d7d5e4e5c7c5c2c3b8c6g1f3d8b6",
             "e2e4c7c6d2d4d7d5b1c3d5e4c3e4c8f5e4g3f5g6",
             "e2e4c7c6d2d4d7d5e4e5c8f5g1f3e7e6f1e2c6c5",
             "e2e4d7d5e4d5d8d5b1c3d5a5d2d4g8f6g1f3c7c6",
             "e2e4d7d6d2d4g8f6b1c3g7g6g1f3f8g7f1e2e8g8",
             "d2d4d7d5c2c4e7e6b1c3g8f6c1g5f8e7e2e3e8g8",
             "d2d4d7d5c2c4c7c6g1f3g8f6b1c3d5c4a2a4c8f5",
             "d2d4d7d5c2c4d5c4g1f3g8f6e2e3e7e6f1c4c7c5",
             "d2d4g8f6c2c4g7g6b1c3f8g7e2e4d7d6g1f3e8g8",
             "d2d4g8f6c2c4e7e6b1c3f8b4e2e3e8g8f1d3d7d5",
             "d2d4g8f6c2c4e7e6g1f3b7b6g2g3c8b7f1g2f8e7",
             "d2d4g8f6g1f3d7d5c1f4e7e6e2e3c7c5c2c3b8c6",
             "c2c4e7e5b1c3g8f6g1f3b8c6g2g3d7d5c4d5f6d5",
             "g1f3d7d5g2g3g8f6f1g2e7e6e1g1f8e7d2d3e8g8"] :

--{{{  PROC book.move
PROC book.move (VAL INT random, INT move)
  -- move: 0 if the game does not follow any line. The game must have begun as usual
  VAL number IS SIZE book :
  INT n :
  SEQ
    move := 0
    IF
      top >= book.length
        SKIP
      TRUE
        SEQ
          n := (random /\ #FFFF) \ number
          SEQ i = 0 FOR number
            [book.length]INT line :
            BOOL same :
            INT wanted :
            SEQ
              same := move = 0
              --{{{  text to moves
              VAL text IS book[(n + i) \ number] :
              SEQ k = 0 FOR book.length
                VAL c IS [text FROM k * 4 FOR 4] :
                INT from, to :
                SEQ
                  from := (((INT c[1]) - (INT '1')) * 16) + ((INT c[0]) - (INT 'a'))
                  to := (((INT c[3]) - (INT '1')) * 16) + ((INT c[2]) - (INT 'a'))
                  line[k] := from \/ (to << 7)
              --}}}
              SEQ k = 0 FOR top
                IF
                  (undo.move[k] /\ m.identity) <> line[k]
                    same := FALSE
                  TRUE
                    SKIP
              IF
                same
                  SEQ
                    wanted := line[top]
                    moves.end := 0
                    generate (TRUE)
                    SEQ k = 0 FOR moves.end
                      IF
                        (moves[k] /\ m.identity) = wanted
                          move := moves[k]
                        TRUE
                          SKIP
                    moves.end := 0
                TRUE
                  SKIP
:
--}}}
