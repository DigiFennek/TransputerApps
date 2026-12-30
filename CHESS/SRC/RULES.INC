-- RULES.INC - board, moves and attacks
-- needs PROTOCOL.INC and the constants max.undo and max.moves
--
-- Squares are rank * 16 + file. If a step leaves the board, one of the bits #88 is set.
--
-- Move: from, to << 7, captured piece << 14, promotion << 18 and the flags below

--{{{  constants
VAL m.ep       IS #200000 :
VAL m.castle   IS #400000 :
VAL m.double   IS #800000 :
VAL m.identity IS #1C3FFF :          -- from, to and promotion

VAL knight.steps IS [33, 31, 18, 14, -33, -31, -18, -14] :
VAL king.steps   IS [1, -1, 16, -16, 17, 15, -17, -15] :     -- first straight, then diagonal
--}}}
--{{{  variables
[128]INT board :
[128]INT slot :                      -- where is the piece of this square in list
[2][16]INT list :                    -- squares of the pieces
[2]INT count :
[2]INT king.at :
INT side, castle, ep, fifty, key :
INT values :                         -- midgame * 65536 + endgame, white - black
INT phase :                          -- 24: all pieces, 0: only pawns and kings

-- [piece][square]: value of a piece, [piece][square + 8]: random number for the key
[2048]INT table :
[128]INT castle.mask :
[240]INT line :                      -- [a - b + 120]: <> 0 if a queen could move from b to a
INT side.key :

[max.undo]INT undo.move, undo.castle, undo.ep, undo.fifty, undo.key, undo.values, undo.phase :
INT top :                            -- number of moves in undo

[max.moves]INT moves, marks :
INT moves.end :
--}}}

--{{{  PROC init.rules
PROC init.rules ()
  INT seed :
  --{{{  PROC random
  PROC random (INT r)
    SEQ
      r := 0
      SEQ i = 0 FOR 3
        SEQ
          seed := (seed TIMES 1103515245) PLUS 12345
          r := (r << 11) >< (seed >> 13)
  :
  --}}}
  --{{{  PROC value
  PROC value (VAL INT piece, file, rank, INT mid, end)
    -- piece on this square, seen by its own side
    VAL pawn.mid IS [0, 0, 3, 8, 16, 30, 55, 0] :
    VAL pawn.end IS [0, 0, 5, 12, 26, 50, 85, 0] :
    VAL king.mid IS [12, 28, 20, -4, 0, -8, 32, 20] :
    INT fx, rx, centre :
    SEQ
      fx := file
      IF
        fx > 3
          fx := 7 - file
        TRUE
          SKIP
      rx := rank
      IF
        rx > 3
          rx := 7 - rank
        TRUE
          SKIP
      centre := fx + rx
      CASE piece
        pawn
          SEQ
            mid := 88 + pawn.mid[rank]
            end := 108 + pawn.end[rank]
            IF
              fx = 0
                mid := mid - 6
              (fx = 3) AND (rank = 1)
                mid := mid - 14
              (fx = 3) AND (rank < 5)
                mid := mid + 13
              (fx = 2) AND (rank = 3)
                mid := mid + 5
              TRUE
                SKIP
        knight
          SEQ
            mid := 300 + (centre * 7)
            end := 285 + (centre * 6)
            IF
              (fx = 0) OR (rx = 0)
                mid := mid - 14
              TRUE
                SKIP
        bishop
          SEQ
            mid := 322 + (centre * 4)
            end := 312 + (centre * 3)
            IF
              rank = 0
                mid := mid - 12
              TRUE
                SKIP
        rook
          SEQ
            mid := 484 + (fx * 4)
            end := 520
            IF
              rank = 6
                SEQ
                  mid := mid + 18
                  end := end + 12
              TRUE
                SKIP
        queen
          SEQ
            mid := 960 + (centre * 2)
            end := 960 + (centre * 5)
        king
          SEQ
            mid := king.mid[file] - (rank * 24)
            end := (centre * 11) - 34
        ELSE
          SEQ
            mid := 0
            end := 0
  :
  --}}}
  SEQ
    seed := 1993
    SEQ i = 0 FOR SIZE table
      table[i] := 0
    SEQ p = pawn FOR 6
      SEQ rank = 0 FOR 8
        SEQ file = 0 FOR 8
          VAL at IS (rank << 4) + file :
          INT mid, end :
          SEQ
            value (p, file, rank, mid, end)
            table[(p << 7) + at] := (mid * 65536) + end
            value (p, file, 7 - rank, mid, end)
            table[((p + 8) << 7) + at] := -((mid * 65536) + end)
            random (table[((p << 7) + at) + 8])
            random (table[(((p + 8) << 7) + at) + 8])
    -- keys of castling rights and en passant files are in the unused piece 0
    SEQ i = 1 FOR 23
      random (table[i])
    random (side.key)
    SEQ i = 0 FOR 128
      castle.mask[i] := 15
    castle.mask[#04] := 12
    castle.mask[#00] := 13
    castle.mask[#07] := 14
    castle.mask[#74] := 3
    castle.mask[#70] := 7
    castle.mask[#77] := 11
    SEQ i = 0 FOR 240
      line[i] := 0
    SEQ d = 0 FOR 8
      SEQ n = 1 FOR 7
        line[120 + (n * king.steps[d])] := king.steps[d]
:
--}}}
--{{{  FUNCTION attacked
BOOL FUNCTION attacked (VAL INT at, by)
  -- can side "by" capture on this square
  BOOL found :
  VALOF
    VAL colour IS by << 3 :
    INT d, to, p :
    SEQ
      found := FALSE
      --{{{  pawns
      VAL back IS (by * 32) - 16 :
      SEQ
        to := (at + back) + 1
        IF
          (to /\ #88) <> 0
            SKIP
          board[to] = (colour + pawn)
            found := TRUE
          TRUE
            SKIP
        to := (at + back) - 1
        IF
          (to /\ #88) <> 0
            SKIP
          board[to] = (colour + pawn)
            found := TRUE
          TRUE
            SKIP
      --}}}
      --{{{  knights
      d := 0
      WHILE (d < 8) AND (NOT found)
        SEQ
          to := at + knight.steps[d]
          IF
            (to /\ #88) <> 0
              SKIP
            board[to] = (colour + knight)
              found := TRUE
            TRUE
              SKIP
          d := d + 1
      --}}}
      --{{{  lines
      d := 0
      WHILE (d < 8) AND (NOT found)
        INT step :
        SEQ
          step := king.steps[d]
          to := at + step
          IF
            (to /\ #88) <> 0
              SKIP
            board[to] = (colour + king)
              found := TRUE
            TRUE
              SEQ
                p := 0
                WHILE (to /\ #88) = 0
                  SEQ
                    p := board[to]
                    IF
                      p = 0
                        to := to + step
                      TRUE
                        to := #88
                IF
                  p = (colour + queen)
                    found := TRUE
                  (d < 4) AND (p = (colour + rook))
                    found := TRUE
                  (d >= 4) AND (p = (colour + bishop))
                    found := TRUE
                  TRUE
                    SKIP
          d := d + 1
      --}}}
    RESULT found
:
--}}}
--{{{  FUNCTION phase.of
VAL phases IS [0, 0, 1, 1, 2, 4, 0, 0] :
INT FUNCTION phase.of (VAL INT piece) IS phases[piece /\ 7] :
--}}}
--{{{  PROC remember
PROC remember (VAL INT move)
  SEQ
    undo.move[top] := move
    undo.castle[top] := castle
    undo.ep[top] := ep
    undo.fifty[top] := fifty
    undo.key[top] := key
    undo.values[top] := values
    undo.phase[top] := phase
    top := top + 1
:
--}}}
--{{{  PROC recall
PROC recall ()
  SEQ
    top := top - 1
    castle := undo.castle[top]
    ep := undo.ep[top]
    fifty := undo.fifty[top]
    key := undo.key[top]
    values := undo.values[top]
    phase := undo.phase[top]
    side := 1 - side
:
--}}}
--{{{  PROC make
PROC make (VAL INT move)
  VAL from  IS move /\ #7F :
  VAL to    IS (move >> 7) /\ #7F :
  VAL taken IS (move >> 14) /\ 15 :
  VAL promoted IS (move >> 18) /\ 7 :
  INT piece, us, them, new, k, v :
  SEQ
    piece := board[from]
    us := side
    them := 1 - us
    remember (move)
    k := key >< side.key
    v := values
    new := piece
    fifty := fifty + 1
    IF
      ep <> 0
        SEQ
          k := k >< table[16 + (ep /\ 7)]
          ep := 0
      TRUE
        SKIP
    --{{{  capture
    IF
      taken <> 0
        INT at :
        SEQ
          at := to
          IF
            (move /\ m.ep) <> 0
              SEQ
                at := (from /\ #70) + (to /\ 7)
                board[at] := 0
            TRUE
              SKIP
          VAL t IS (taken << 7) + at :
          SEQ
            v := v - table[t]
            k := k >< table[t + 8]
          count[them] := count[them] - 1
          INT last, hole :
          SEQ
            last := list[them][count[them]]
            hole := slot[at]
            slot[last] := hole
            list[them][hole] := last
          phase := phase - phase.of (taken)
          fifty := 0
      TRUE
        SKIP
    --}}}
    --{{{  pawns
    IF
      (piece /\ 7) = pawn
        SEQ
          fifty := 0
          IF
            (move /\ m.double) <> 0
              --{{{  en passant only counts if a pawn is there
              VAL enemy IS (them << 3) + pawn :
              BOOL there :
              SEQ
                there := FALSE
                IF
                  ((to + 1) /\ #88) = 0
                    there := board[to + 1] = enemy
                  TRUE
                    SKIP
                IF
                  (NOT there) AND ((to /\ 7) > 0)
                    there := board[to - 1] = enemy
                  TRUE
                    SKIP
                IF
                  there
                    SEQ
                      ep := (from + to) >> 1
                      k := k >< table[16 + (ep /\ 7)]
                  TRUE
                    SKIP
              --}}}
            promoted <> 0
              SEQ
                new := (us << 3) + promoted
                phase := phase + phase.of (promoted)
            TRUE
              SKIP
      (piece /\ 7) = king
        SEQ
          king.at[us] := to
          IF
            (move /\ m.castle) <> 0
              --{{{  the rook
              VAL r IS (us << 3) + rook :
              INT a, b :
              SEQ
                IF
                  to > from
                    SEQ
                      a := to + 1
                      b := to - 1
                  TRUE
                    SEQ
                      a := to - 2
                      b := to + 1
                board[a] := 0
                board[b] := r
                slot[b] := slot[a]
                list[us][slot[b]] := b
                VAL ra IS (r << 7) + a :
                VAL rb IS (r << 7) + b :
                SEQ
                  v := (v - table[ra]) + table[rb]
                  k := (k >< table[ra + 8]) >< table[rb + 8]
              --}}}
            TRUE
              SKIP
      TRUE
        SKIP
    --}}}
    --{{{  the move itself
    VAL a IS (piece << 7) + from :
    VAL b IS (new << 7) + to :
    SEQ
      v := (v - table[a]) + table[b]
      k := (k >< table[a + 8]) >< table[b + 8]
    board[from] := 0
    board[to] := new
    slot[to] := slot[from]
    list[us][slot[to]] := to
    --}}}
    IF
      castle <> 0
        SEQ
          k := k >< table[castle]
          castle := castle /\ (castle.mask[from] /\ castle.mask[to])
          k := k >< table[castle]
      TRUE
        SKIP
    key := k
    values := v
    side := them
:
--}}}
--{{{  PROC unmake
PROC unmake ()
  INT move :
  SEQ
    recall ()
    move := undo.move[top]
    VAL from  IS move /\ #7F :
    VAL to    IS (move >> 7) /\ #7F :
    VAL taken IS (move >> 14) /\ 15 :
    VAL us    IS side :
    VAL them  IS 1 - side :
    SEQ
      IF
        ((move >> 18) /\ 7) <> 0
          board[from] := (us << 3) + pawn
        TRUE
          board[from] := board[to]
      slot[from] := slot[to]
      list[us][slot[from]] := from
      board[to] := 0
      IF
        (board[from] /\ 7) = king
          SEQ
            king.at[us] := from
            IF
              (move /\ m.castle) <> 0
                INT a, b :
                SEQ
                  IF
                    to > from
                      SEQ
                        a := to + 1
                        b := to - 1
                    TRUE
                      SEQ
                        a := to - 2
                        b := to + 1
                  board[a] := board[b]
                  board[b] := 0
                  slot[a] := slot[b]
                  list[us][slot[a]] := a
              TRUE
                SKIP
        TRUE
          SKIP
      IF
        taken <> 0
          INT at :
          SEQ
            at := to
            IF
              (move /\ m.ep) <> 0
                at := (from /\ #70) + (to /\ 7)
              TRUE
                SKIP
            board[at] := taken
            slot[at] := count[them]
            list[them][count[them]] := at
            count[them] := count[them] + 1
        TRUE
          SKIP
:
--}}}
--{{{  PROC generate
PROC generate (VAL BOOL quiet)
  -- appends the moves to the list, some can leave the own king in check.
  -- quiet = FALSE: only captures and promotions
  VAL us    IS side :
  VAL enemy IS (1 - side) << 3 :
  --{{{  PROC add
  PROC add (VAL INT move, mark)
    SEQ
      moves[moves.end] := move
      marks[moves.end] := mark
      moves.end := moves.end + 1
  :
  --}}}
  --{{{  PROC pawn.move
  PROC pawn.move (VAL INT move, mark)
    VAL to IS (move >> 7) /\ #7F :
    IF
      ((to /\ #70) = 0) OR ((to /\ #70) = #70)
        SEQ
          add (move \/ (queen << 18), mark + 9000)
          add (move \/ (knight << 18), mark + 1)
          add (move \/ (rook << 18), mark)
          add (move \/ (bishop << 18), mark)
      TRUE
        add (move, mark)
  :
  --}}}
  VAL captures IS 100000 :           -- captures come first: valuable victim, cheap attacker
  SEQ i = 0 FOR count[us]
    VAL from IS list[us][i] :
    VAL piece IS board[from] /\ 7 :
    INT to, p :
    SEQ
      CASE piece
        pawn
          --{{{
          VAL ahead IS 16 - (us * 32) :
          SEQ
            SEQ k = 0 FOR 2
              SEQ
                to := (from + ahead) + ((k * 2) - 1)
                IF
                  (to /\ #88) <> 0
                    SKIP
                  board[to] <> 0
                    IF
                      (board[to] /\ 8) = enemy
                        pawn.move ((from \/ (to << 7)) \/ (board[to] << 14),
                                   captures + (((board[to] /\ 7) << 4) - pawn))
                      TRUE
                        SKIP
                  (to = ep) AND (ep <> 0)
                    add (((from \/ (to << 7)) \/ ((enemy + pawn) << 14)) \/ m.ep, captures + 15)
                  TRUE
                    SKIP
            to := from + ahead
            IF
              board[to] <> 0
                SKIP
              ((to /\ #70) = 0) OR ((to /\ #70) = #70)
                pawn.move (from \/ (to << 7), captures)
              quiet
                SEQ
                  add (from \/ (to << 7), 0)
                  IF
                    ((from >> 4) = (1 + (us * 5))) AND (board[to + ahead] = 0)
                      add ((from \/ ((to + ahead) << 7)) \/ m.double, 0)
                    TRUE
                      SKIP
              TRUE
                SKIP
          --}}}
        knight
          --{{{
          SEQ d = 0 FOR 8
            SEQ
              to := from + knight.steps[d]
              IF
                (to /\ #88) <> 0
                  SKIP
                TRUE
                  SEQ
                    p := board[to]
                    IF
                      p = 0
                        IF
                          quiet
                            add (from \/ (to << 7), 0)
                          TRUE
                            SKIP
                      (p /\ 8) = enemy
                        add ((from \/ (to << 7)) \/ (p << 14), captures + (((p /\ 7) << 4) - knight))
                      TRUE
                        SKIP
          --}}}
        king
          --{{{
          SEQ
            SEQ d = 0 FOR 8
              SEQ
                to := from + king.steps[d]
                IF
                  (to /\ #88) <> 0
                    SKIP
                  TRUE
                    SEQ
                      p := board[to]
                      IF
                        p = 0
                          IF
                            quiet
                              add (from \/ (to << 7), 0)
                            TRUE
                              SKIP
                        (p /\ 8) = enemy
                          add ((from \/ (to << 7)) \/ (p << 14), captures + (((p /\ 7) << 4) - king))
                        TRUE
                          SKIP
            --{{{  castling
            VAL rights IS (castle >> (us * 2)) /\ 3 :
            IF
              quiet AND (rights <> 0)
                IF
                  attacked (from, 1 - us)
                    SKIP
                  TRUE
                    SEQ
                      IF
                        ((rights /\ 1) <> 0) AND ((board[from + 1] = 0) AND (board[from + 2] = 0))
                          IF
                            attacked (from + 1, 1 - us)
                              SKIP
                            TRUE
                              add ((from \/ ((from + 2) << 7)) \/ m.castle, 20)
                        TRUE
                          SKIP
                      IF
                        ((rights /\ 2) <> 0) AND
                          ((board[from - 1] = 0) AND ((board[from - 2] = 0) AND (board[from - 3] = 0)))
                          IF
                            attacked (from - 1, 1 - us)
                              SKIP
                            TRUE
                              add ((from \/ ((from - 2) << 7)) \/ m.castle, 20)
                        TRUE
                          SKIP
              TRUE
                SKIP
            --}}}
          --}}}
        ELSE
          --{{{  rook, bishop, queen
          INT first, number :
          SEQ
            first := 0
            number := 8
            IF
              piece = rook
                number := 4
              piece = bishop
                SEQ
                  first := 4
                  number := 4
              TRUE
                SKIP
            SEQ d = first FOR number
              VAL step IS king.steps[d] :
              SEQ
                to := from + step
                WHILE (to /\ #88) = 0
                  SEQ
                    p := board[to]
                    IF
                      p = 0
                        SEQ
                          IF
                            quiet
                              add (from \/ (to << 7), 0)
                            TRUE
                              SKIP
                          to := to + step
                      TRUE
                        SEQ
                          IF
                            (p /\ 8) = enemy
                              add ((from \/ (to << 7)) \/ (p << 14), captures + (((p /\ 7) << 4) - piece))
                            TRUE
                              SKIP
                          to := #88
          --}}}
:
--}}}
--{{{  FUNCTION legal
BOOL FUNCTION legal () IS NOT attacked (king.at[1 - side], side) :
  -- after make: the side that has moved is not in check
--}}}
--{{{  PROC set.position
PROC set.position (VAL []INT p)
  SEQ
    count[0] := 0
    count[1] := 0
    values := 0
    phase := 0
    key := 0
    SEQ i = 0 FOR 128
      board[i] := 0
    SEQ i = 0 FOR 64
      VAL piece IS p[pos.board + i] :
      IF
        piece <> 0
          VAL at IS ((i /\ #38) << 1) + (i /\ 7) :
          VAL c IS piece >> 3 :
          SEQ
            board[at] := piece
            slot[at] := count[c]
            list[c][count[c]] := at
            count[c] := count[c] + 1
            values := values + table[(piece << 7) + at]
            phase := phase + phase.of (piece)
            key := key >< table[((piece << 7) + at) + 8]
            IF
              (piece /\ 7) = king
                king.at[c] := at
              TRUE
                SKIP
        TRUE
          SKIP
    side := p[pos.side]
    castle := p[pos.castle]
    ep := p[pos.ep]
    fifty := p[pos.fifty]
    IF
      castle <> 0
        key := key >< table[castle]
      TRUE
        SKIP
    IF
      ep <> 0
        key := key >< table[16 + (ep /\ 7)]
      TRUE
        SKIP
    IF
      side = 1
        key := key >< side.key
      TRUE
        SKIP
    -- earlier positions, only to find repetitions
    top := p[pos.known]
    SEQ i = 0 FOR top
      undo.key[i] := p[pos.keys + i]
:
--}}}
--{{{  FUNCTION repeated
INT FUNCTION repeated ()
  -- how often did this position occur before
  INT times :
  VALOF
    INT i, first :
    SEQ
      times := 0
      first := top - fifty
      IF
        first < 0
          first := 0
        TRUE
          SKIP
      i := top - 4
      WHILE i >= first
        SEQ
          IF
            undo.key[i] = key
              times := times + 1
            TRUE
              SKIP
          i := i - 2
    RESULT times
:
--}}}
