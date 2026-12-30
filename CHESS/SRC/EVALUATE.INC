-- EVALUATE.INC - who stands better?
-- needs RULES.INC

--{{{  PROC evaluate
PROC evaluate (VAL INT alpha, beta, INT score)
  -- in 1/100 pawns, seen by the side to move
  INT mid, end :
  --{{{  PROC balance
  PROC balance (INT s)
    SEQ
      s := ((mid * phase) + (end * (24 - phase))) / 24
      IF
        side = 1
          s := -s
        TRUE
          SKIP
      s := s + 8                     -- it is good to have the move
  :
  --}}}
  SEQ
    end := ((values PLUS #8000) /\ #FFFF) - #8000
    mid := (values - end) / 65536
    balance (score)
    IF
      (score > (beta + 180)) OR (score < (alpha - 180))
        SKIP                         -- the details will not change it
      TRUE
        -- pawns on each file, with a border: number, most advanced and last rank
        [2][10]INT number, last :
        SEQ
          SEQ i = 0 FOR 10
            SEQ
              number[0][i] := 0
              number[1][i] := 0
              last[0][i] := 7
              last[1][i] := 0
          --{{{  find the pawns
          SEQ c = 0 FOR 2
            SEQ i = 0 FOR count[c]
              VAL at IS list[c][i] :
              IF
                (board[at] /\ 7) = pawn
                  VAL f IS (at /\ 7) + 1 :
                  VAL r IS at >> 4 :
                  SEQ
                    number[c][f] := number[c][f] + 1
                    IF
                      (c = 0) AND (r < last[0][f])
                        last[0][f] := r
                      (c = 1) AND (r > last[1][f])
                        last[1][f] := r
                      TRUE
                        SKIP
                TRUE
                  SKIP
          --}}}
          SEQ c = 0 FOR 2
            VAL them IS 1 - c :
            INT m, e, bishops :
            SEQ
              m := 0
              e := 0
              bishops := 0
              --{{{  piece by piece
              SEQ i = 0 FOR count[c]
                VAL at IS list[c][i] :
                VAL f IS (at /\ 7) + 1 :
                VAL r IS at >> 4 :
                CASE board[at] /\ 7
                  pawn
                    --{{{  doubled, isolated, passed
                    SEQ
                      IF
                        number[c][f] > 1
                          SEQ
                            m := m - 6
                            e := e - 12
                        TRUE
                          SKIP
                      IF
                        (number[c][f - 1] + number[c][f + 1]) = 0
                          SEQ
                            m := m - 11
                            e := e - 9
                        TRUE
                          SKIP
                      IF
                        c = 0
                          IF
                            (last[1][f] <= r) AND ((last[1][f - 1] <= r) AND (last[1][f + 1] <= r))
                              SEQ
                                m := m + (r * 5)
                                e := e + ((r * r) * 3)
                            TRUE
                              SKIP
                        (last[0][f] >= r) AND ((last[0][f - 1] >= r) AND (last[0][f + 1] >= r))
                          SEQ
                            m := m + ((7 - r) * 5)
                            e := e + (((7 - r) * (7 - r)) * 3)
                        TRUE
                          SKIP
                    --}}}
                  bishop
                    bishops := bishops + 1
                  rook
                    --{{{  open files
                    IF
                      number[c][f] > 0
                        SKIP
                      number[them][f] > 0
                        m := m + 10
                      TRUE
                        SEQ
                          m := m + 20
                          e := e + 6
                    --}}}
                  king
                    --{{{  pawns in front of the king
                    IF
                      (f = 4) OR (f = 5)
                        SKIP
                      TRUE
                        SEQ k = f - 1 FOR 3
                          IF
                            (k = 0) OR (k = 9)
                              SKIP
                            number[c][k] = 0
                              m := m - 22
                            (c = 0) AND (last[0][k] = 1)
                              m := m + 7
                            (c = 1) AND (last[1][k] = 6)
                              m := m + 7
                            TRUE
                              SKIP
                    --}}}
                  ELSE
                    SKIP
              --}}}
              IF
                bishops > 1
                  SEQ
                    m := m + 25
                    e := e + 40
                TRUE
                  SKIP
              IF
                c = 0
                  SEQ
                    mid := mid + m
                    end := end + e
                TRUE
                  SEQ
                    mid := mid - m
                    end := end - e
          balance (score)
:
--}}}
