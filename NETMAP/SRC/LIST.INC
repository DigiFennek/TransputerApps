-- LIST.INC - the network as text, in the same columns as the program CHECK
-- needs hostio.lib, TBNET.INC and LOOK.INC

--{{{  PROC add
PROC add ([]BYTE line, INT length, VAL []BYTE text)
  SEQ i = 0 FOR SIZE text
    IF
      length < (SIZE line)
        SEQ
          line[length] := text[i]
          length := length + 1
      TRUE
        SKIP
:
--}}}
--{{{  PROC add.int
PROC add.int ([]BYTE line, INT length, VAL INT value, wide)
  -- right in a column of this width, 0: as short as possible
  [12]BYTE digits :
  INT n, rest :
  SEQ
    n := 0
    rest := value
    WHILE (n = 0) OR (rest > 0)
      SEQ
        digits[n] := BYTE ((INT '0') + (rest \ 10))
        rest := rest / 10
        n := n + 1
    SEQ i = n FOR 12 - n
      IF
        i < wide
          add (line, length, " ")
        TRUE
          SKIP
    SEQ i = 1 FOR n
      add (line, length, [digits FROM n - i FOR 1])
:
--}}}
--{{{  PROC add.tenths
PROC add.tenths ([]BYTE line, INT length, VAL INT value)
  -- 175 gives 17.5, 200 gives 20
  SEQ
    add.int (line, length, value / 10, 0)
    IF
      (value \ 10) = 0
        SKIP
      TRUE
        SEQ
          add (line, length, ".")
          add.int (line, length, value \ 10, 0)
:
--}}}
--{{{  PROC add.rate
PROC add.rate ([]BYTE line, INT length, VAL INT rate)
  -- kilobytes per second as MB/s with two digits
  VAL n IS (rate + 5) / 10 :
  IF
    rate = 0
      add (line, length, "  - ")
    TRUE
      SEQ
        add.int (line, length, n / 100, 0)
        add (line, length, ".")
        add.int (line, length, (n / 10) \ 10, 0)
        add.int (line, length, n \ 10, 0)
:
--}}}
--{{{  PROC add.name
PROC add.name ([]BYTE line, INT length, VAL [i.size]INT info)
  -- T805d-25
  SEQ
    IF
      info[i.type] = 0
        add (line, length, "T???")
      TRUE
        SEQ
          add (line, length, "T")
          add.int (line, length, info[i.type], 0)
    IF
      info[i.rev] = 0
        SKIP
      TRUE
        add (line, length, [BYTE info[i.rev]])
    IF
      info[i.clock] = 0
        SKIP
      TRUE
        SEQ
          add (line, length, "-")
          add.tenths (line, length, info[i.clock])
:
--}}}
--{{{  PROC add.wire
PROC add.wire ([]BYTE line, INT length, VAL INT wire)
  -- 12:3, always 7 characters
  CASE wire
    w.host
      add (line, length, "   HOST")
    w.open
      add (line, length, "    ...")
    w.unknown
      add (line, length, "      ?")
    ELSE
      SEQ
        add.int (line, length, wire >> 2, 5)
        add (line, length, ":")
        add.int (line, length, wire /\ 3, 0)
:
--}}}
--{{{  PROC list
PROC list (CHAN OF SP fs, ts, VAL [][n.size]INT net, VAL [][i.size]INT info,
           VAL [][4]INT rate, VAL INT problem)
  [90]BYTE line :
  INT n :
  SEQ
    so.write.string.nl (fs, ts, "   # Part rate Mb Bt [  Link0  Link1  Link2  Link3 ] RAM,cycle")
    SEQ i = 0 FOR SIZE net
      SEQ
        n := 0
        add.int (line, n, i, 4)
        add (line, n, " ")
        add.name (line, n, info[i])
        WHILE n < 14
          add (line, n, " ")
        IF
          i = 0
            add (line, n, "  -  0")
          TRUE
            SEQ
              add.rate (line, n, rate[net[i][n.parent]][net[i][n.link]])
              add (line, n, " ")
              add.int (line, n, net[i][n.boot], 0)
        add (line, n, " [")
        SEQ k = 0 FOR 4
          add.wire (line, n, net[i][n.wires + k])
        add (line, n, " ] ")
        CASE info[i][i.type]
          0
            SKIP
          400, 414
            add (line, n, "2K,1+")
          ELSE
            add (line, n, "4K,1+")
        add.int (line, n, info[i][i.memory], 0)
        add (line, n, "K")
        IF
          info[i][i.cycles] = 0
            SKIP
          TRUE
            SEQ
              add (line, n, ",")
              add.int (line, n, (info[i][i.cycles] + 5) / 10, 0)
        so.write.string.nl (fs, ts, [line FROM 0 FOR n])
    CASE problem
      0
        SKIP
      1
        so.write.string.nl (fs, ts, "There are more than 64 transputers")
      2
        so.write.string.nl (fs, ts, "Some transputers are too far away from the root")
      ELSE
        so.write.string.nl (fs, ts, "The next transputer does not answer any more")
:
--}}}
