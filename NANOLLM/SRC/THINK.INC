-- THINK.INC - from one piece of text to the next
-- needs LLM.INC, SPLIT.INC, TREE.INC and ROOTKERN.INC, and these channels:
-- post: to post.office, wanted, in and rows: to answers.in

--{{{  PROC post.office
PROC post.office (CHAN OF ORDERS post)
  -- sends to the children while the root already calculates the next slice
  [3]INT what :
  [slice]REAL32 numbers :
  [hidden]REAL32 line :
  INT part, layer, row, n :
  WHILE TRUE
    post ? CASE
      o.row; part; layer; row; n::line
        PAR i = 0 FOR 3
          IF
            i < kids
              down[i] ! o.row; part; layer; row; n::line
            TRUE
              SKIP
      o.step; what
        announce (what)
      o.slice; numbers
        give (numbers)
:
--}}}
--{{{  PROC answers.in
PROC answers.in (CHAN OF INT wanted, [3]CHAN OF [slice]REAL32 in, CHAN OF ANSWERS rows)
  -- wanted > 0: so many slices of a sum. The next one arrives while the root adds
  -- wanted < 0: so many rows
  INT n :
  [3][vocab]REAL32 part :
  [3]INT got :
  [vocab]REAL32 all :
  WHILE TRUE
    SEQ
      wanted ? n
      IF
        n > 0
          SEQ i = 0 FOR n
            SEQ
              collect (part, got)
              SEQ k = 0 FOR kids
                in[k] ! [part[k] FROM 0 FOR slice]
        TRUE
          SEQ
            collect (part, got)
            put.together (-n, part, got, all)
            rows ! (-n)::all
:
--}}}
--{{{  PROC add.sum
PROC add.sum (VAL INT n, []REAL32 x)
  -- x := x + the sum of what all workers answer
  [slice]REAL32 more :
  SEQ
    wanted ! n
    SEQ i = 0 FOR n
      SEQ k = 0 FOR kids
        SEQ
          in[k] ? more
          add ([x FROM i * slice FOR slice], more)
:
--}}}
--{{{  PROC rows.in
PROC rows.in ([]REAL32 answer)
  INT n :
  SEQ
    wanted ! -(SIZE answer)
    rows ? n::answer
:
--}}}
--{{{  PROC norm.out
PROC norm.out (VAL INT step, layer, position, VAL [dim]REAL32 x, weight)
  -- a step begins: all workers get x with the length 1, times weight
  REAL32 sum :
  [slice]REAL32 y :
  SEQ
    multiply (sum, x, x)
    sum := 1.0(REAL32) / SQRT ((sum / 64.0(REAL32)) + 0.00001(REAL32))
    post ! o.step; [step, layer, position]
    SEQ i = 0 FOR dim / slice
      VAL at IS i * slice :
      SEQ
        scale.slice (y, sum, [x FROM at FOR slice], [weight FROM at FOR slice])
        post ! o.slice; y
:
--}}}
--{{{  PROC next.position
PROC next.position ([4]REAL64 c, s)
  -- turns a little further: 1, 0.1, 0.01 and 0.001
  VAL dc IS [0.5403023058681398(REAL64), 0.9950041652780258(REAL64),
             0.9999500004166653(REAL64), 0.9999995000000417(REAL64)] :
  VAL ds IS [0.8414709848078965(REAL64), 0.09983341664682815(REAL64),
             0.009999833334166664(REAL64), 0.0009999998333333417(REAL64)] :
  SEQ i = 0 FOR 4
    REAL64 old :
    SEQ
      old := c[i]
      c[i] := (old * dc[i]) - (s[i] * ds[i])
      s[i] := (s[i] * dc[i]) + (old * ds[i])
:
--}}}
--{{{  PROC think
PROC think (VAL INT piece, position, VAL [4]REAL64 c, s, VAL BOOL wanted, [vocab]REAL32 likely)
  -- likely: a number for each piece of text, only if wanted
  [dim]REAL32 x :
  [dim + dim]REAL32 qkv :
  [look.size]REAL32 look :
  [4]REAL32 cos, sin :
  SEQ
    SEQ i = 0 FOR 4
      SEQ
        cos[i] := REAL32 ROUND c[i]
        sin[i] := REAL32 ROUND s[i]
    x := words[piece]
    SEQ layer = 0 FOR layers
      SEQ
        --{{{  look back at the pieces before
        norm.out (step.qkv, layer, position, x, look.norm[layer])
        rows.in (qkv)
        post ! o.step; [step.look, layer, position]
        SEQ i = 0 FOR (dim + dim) / slice
          [slice]REAL32 q IS [qkv FROM i * slice FOR slice] :
          SEQ
            IF
              i < ((dim + half) / slice)     -- query and key, not the value
                turn (q, cos, sin)
              TRUE
                SKIP
            post ! o.slice; q
        SEQ i = 0 FOR look.size
          look[i] := 0.0(REAL32)
        add.sum (look.size / slice, look)
        post ! o.step; [step.out, layer, position]
        SEQ i = 0 FOR dim / slice
          [slice]REAL32 y :
          SEQ
            SEQ k = 0 FOR slice / head
              VAL h IS (i * (slice / head)) + k :
              VAL at IS h * head :
              scale.head ([y FROM k * head FOR head], 1.0(REAL32) / look[dim + h],
                          [look FROM at FOR head])
            post ! o.slice; y
        rows.in (look.out)
        SEQ i = 0 FOR dim / slice
          add ([x FROM i * slice FOR slice], [look.out FROM i * slice FOR slice])
        --}}}
        --{{{  think about it
        norm.out (step.think, layer, position, x, think.norm[layer])
        add.sum (dim / slice, x)
        --}}}
    IF
      wanted
        SEQ
          norm.out (step.words, 0, position, x, last.norm)
          rows.in (likely)
      TRUE
        SKIP
:
--}}}
--{{{  PROC choose
PROC choose (VAL [vocab]REAL32 likely, VAL INT tenths, INT seed, piece)
  -- tenths: temperature. 0: always the most likely piece. Otherwise a random one of
  -- those that make up 90 percent
  VAL most IS 64 :
  [most]REAL32 share :
  [most]INT number :
  INT n :
  REAL32 best, sum, factor :
  SEQ
    --{{{  the most likely one
    VAL [vocab]INT bits RETYPES likely :     -- faster: positive numbers have the same order
    INT most.bits, at :
    SEQ
      piece := 0
      most.bits := bits[0]
      SEQ k = 0 FOR vocab / 8
        SEQ
          at := k << 3
          VAL [8]INT b IS [bits FROM at FOR 8] :
          SEQ
            IF
              b[0] > most.bits
                SEQ
                  most.bits := b[0]
                  piece := at + 0
              TRUE
                SKIP
            IF
              b[1] > most.bits
                SEQ
                  most.bits := b[1]
                  piece := at + 1
              TRUE
                SKIP
            IF
              b[2] > most.bits
                SEQ
                  most.bits := b[2]
                  piece := at + 2
              TRUE
                SKIP
            IF
              b[3] > most.bits
                SEQ
                  most.bits := b[3]
                  piece := at + 3
              TRUE
                SKIP
            IF
              b[4] > most.bits
                SEQ
                  most.bits := b[4]
                  piece := at + 4
              TRUE
                SKIP
            IF
              b[5] > most.bits
                SEQ
                  most.bits := b[5]
                  piece := at + 5
              TRUE
                SKIP
            IF
              b[6] > most.bits
                SEQ
                  most.bits := b[6]
                  piece := at + 6
              TRUE
                SKIP
            IF
              b[7] > most.bits
                SEQ
                  most.bits := b[7]
                  piece := at + 7
              TRUE
                SKIP
      IF
        most.bits < 0
          SEQ i = 0 FOR vocab                -- all are negative
            IF
              likely[i] > likely[piece]
                piece := i
              TRUE
                SKIP
        TRUE
          SKIP
    --}}}
    IF
      tenths = 0
        SKIP
      TRUE
        SEQ
          --{{{  the best ones, sorted
          best := likely[piece]
          factor := 10.0(REAL32) / (REAL32 ROUND tenths)
          n := 0
          sum := 0.0(REAL32)
          SEQ i = 0 FOR vocab
            VAL x IS (likely[i] - best) * factor :
            IF
              x > (-9.0(REAL32))
                REAL32 e :
                INT at :
                SEQ
                  e := power.e (x)
                  sum := sum + e
                  at := n
                  IF
                    n < most
                      n := n + 1
                    e > share[most - 1]
                      at := most - 1     -- the last one has to go
                    TRUE
                      SKIP
                  IF
                    at < most
                      SEQ
                        WHILE (at > 0) AND (share[at - 1] < e)
                          SEQ
                            share[at] := share[at - 1]
                            number[at] := number[at - 1]
                            at := at - 1
                        share[at] := e
                        number[at] := i
                    TRUE
                      SKIP
              TRUE
                SKIP
          --}}}
          --{{{  90 percent
          REAL32 some, limit :
          INT k :
          SEQ
            some := 0.0(REAL32)
            limit := sum * 0.9(REAL32)
            k := 0
            WHILE (k < n) AND (some <= limit)
              SEQ
                some := some + share[k]
                k := k + 1
            n := k
            seed := (seed TIMES 1103515245) PLUS 12345
            limit := (some * (REAL32 ROUND ((seed >> 8) /\ #FFFF))) / 65536.0(REAL32)
            some := share[0]
            k := 0
            WHILE (k < (n - 1)) AND (some <= limit)
              SEQ
                k := k + 1
                some := some + share[k]
            piece := number[k]
          --}}}
:
--}}}
