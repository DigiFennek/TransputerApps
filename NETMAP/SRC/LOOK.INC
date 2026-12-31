-- LOOK.INC - type, clock and memory of each transputer, and the speed of each link
-- needs hostio.lib, TBNET, TBWORM, TBLINK, TBFIND and PROBE.INC
--
-- After tb.explore the worm is still waiting in every transputer. It gets the probe, a
-- small program, and starts it as often as there are questions. See PROBE.ASM

--{{{  what is known about a transputer
VAL i.type   IS 0 :                  -- number after the T, 0: not known
VAL i.rev    IS 1 :                  -- letter of the revision, 0: not known
VAL i.clock  IS 2 :                  -- tenths of MHz
VAL i.cycles IS 3 :                  -- memory outside of the chip: tenths of cycles for a word
VAL i.memory IS 4 :                  -- kilobytes
VAL i.size   IS 5 :
--}}}
VAL bench.size IS 1024 :             -- bytes that go over each link in each direction

--{{{  PROC ask.root
PROC ask.root (VAL INT mode, link, other, [6]INT result)
  -- the root answers itself. mode 1: who are you, 2: send and receive
  [128]INT space :
  [2048]INT room :
  SEQ
    space[40 + 3] := mode
    space[40 + 4] := link
    space[40 + 5] := bench.size
    space[40 + 8] := other
    INT code, work, at :
    SEQ
      ASM
        LD ADDRESSOF room
        ST at
      space[40 + 6] := at
      space[40 + 7] := at
      ASM
        LD ADDRESSOF space
        LDNLP 40
        ST work
        LD ADDRESSOF probe.words
        LDC probe.core
        BSUB
        ST code
      PRI PAR
        ASM
          LDL code
          LDL work
          GAJW
          REV
          GCALL
        SKIP
    result := [space FROM 40 + 10 FOR 6]
:
--}}}
--{{{  PROC root.memory
PROC root.memory (INT kilobytes)
  -- how much memory does the root have? The program itself needs 1 MB. One word is written
  -- further and further away: if this changes the word here, the memory has begun again.
  -- Whatever was there is put back
  VAL pattern IS #5A3C96E1 :
  [2048]INT room :                   -- its end is outside of the chip. On the chip nothing
  INT here, there, old, seen, alias :          -- begins again
  BOOL more :
  SEQ
    ASM
      LD ADDRESSOF room
      LDNLP 2047
      ST here
    kilobytes := 1024
    more := TRUE
    WHILE more
      SEQ
        there := here PLUS (kilobytes << 10)
        ASM
          LDC 0
          LDL here
          STNL 0
          LDL there
          LDNL 0
          ST old
          LDC pattern
          LDL there
          STNL 0
          LDL here
          LDNL 0
          ST alias
          -- another value on the bus: without memory the old one might still be there
          LDC 0
          LDL here
          STNL 0
          LDL there
          LDNL 0
          ST seen
        IF
          (seen <> pattern) OR (alias <> 0)
            more := FALSE                      -- nobody there, or the beginning again
          TRUE
            SEQ
              ASM
                LDL old
                LDL there
                STNL 0
              kilobytes := kilobytes * 2
              more := kilobytes < (64 * 1024)
:
--}}}
--{{{  where the probe lies
VAL probe.code.at IS #80000800 :
VAL probe.work.at IS #80000A00 :         -- workspace, 64 words higher the one of the fast part
VAL probe.room.at IS #80000C00 :
VAL probe.far.at  IS #80002000 :
--}}}
--{{{  PROC ask
PROC ask (VAL [tb.max][n.size]INT net, VAL INT n, mode, link, other, INT problem, [6]INT result)
  -- starts the probe in transputer n. mode 1: who are you, 2: send and receive, 3: receive
  -- and send, 4: error flag on, 5: error flag off, 6: a wire from link to other of the same
  -- transputer. mode 3: only the other one gets a result
  IF
    n = 0
      ask.root (mode, link, other, result)
    TRUE
      [tb.p.size]INT packet :
      SEQ
        packet[tb.p.order] := tb.o.start
        packet[tb.p.arg] := probe.work.at
        packet[tb.p.arg + 1] := probe.code.at
        packet[tb.p.arg + 2] := probe.work.at PLUS 32
        packet[tb.p.arg + 3] := net[n][n.boot]
        tb.call (net, n, packet, problem)
        IF
          problem = 0
            SEQ
              packet[tb.p.order] := mode
              packet[tb.p.arg] := link
              packet[tb.p.arg + 1] := bench.size
              packet[tb.p.arg + 2] := probe.room.at
              packet[tb.p.arg + 3] := probe.far.at
              packet[tb.p.arg + 4] := other
              tb.call (net, n, packet, problem)
              result := [packet FROM tb.p.arg FOR 6]
          TRUE
            SKIP
:
--}}}
--{{{  PROC use.link
PROC use.link (VAL [tb.max][n.size]INT net, VAL INT i, k, [6]INT there, INT sender, problem)
  -- sends data over link k of transputer i, in both directions. there: how long it took, at
  -- the sender. sender: who was that? -1: nobody
  --
  -- One end listens, the other one is the active part and measures. The one that listens
  -- can not pass on questions meanwhile, so it must not be on the way to the other: it is
  -- never the one that is nearer to the root
  VAL wire IS net[i][n.wires + k] :
  VAL other IS wire >> 2 :
  VAL link IS wire /\ 3 :
  INT hears, hears.at, sends.at :
  SEQ
    sender := -1
    IF
      (wire < 0) OR (problem <> 0)
        SKIP
      other = i
        SEQ
          sender := i
          ask (net, i, 6, k, link, problem, there)
      TRUE
        SEQ
          IF
            (net[i][n.depth] > net[other][n.depth]) OR ((net[i][n.depth] = net[other][n.depth]) AND (i > other))
              SEQ
                sender := other
                sends.at := link
                hears := i
                hears.at := k
            TRUE
              SEQ
                sender := i
                sends.at := k
                hears := other
                hears.at := link
          ask (net, hears, 3, hears.at, 0, problem, there)
          IF
            problem = 0
              ask (net, sender, 2, sends.at, 0, problem, there)
            TRUE
              SKIP
:
--}}}
--{{{  PROC error.light
PROC error.light (VAL [tb.max][n.size]INT net, VAL INT n, VAL BOOL on, INT problem)
  -- the error light of transputer n. The root can not go on with its flag on, because the
  -- libraries stop then: it only flashes for a moment, there is no off
  [6]INT result :
  IF
    n > 0
      ask (net, n, 5 - (INT on), 0, 0, problem, result)
    on
      ASM
        CLRHALTERR
        SETERR
        LDTIMER
        LDC 1250                     -- 80 ms, the program always runs with low priority
        SUM
        TIN
        TESTERR
        SETHALTERR
    TRUE
      SKIP
:
--}}}
--{{{  PROC look.around
PROC look.around ([tb.max][n.size]INT net, VAL INT found, [tb.max][i.size]INT info,
                  [tb.max][4]INT rate, INT problem)
  -- rate: kilobytes per second that this transputer sends over the link, 0: not measured
  -- problem: 0: none, 3: a transputer does not answer any more
  --{{{  PROC tree
  PROC tree (VAL BOOL all)
    -- does each transputer pass on what it gets, or nobody?
    [tb.p.size]INT packet :
    INT children :
    SEQ i = 1 FOR found - 1
      SEQ
        children := 0
        SEQ k = 1 FOR found - 1
          IF
            all AND (net[k][n.parent] = i)
              children := children \/ (1 << net[k][n.link])
            TRUE
              SKIP
        IF
          problem = 0
            SEQ
              packet[tb.p.order] := tb.o.tree
              packet[tb.p.arg] := children
              tb.call (net, i, packet, problem)
          TRUE
            SKIP
  :
  --}}}
  --{{{  PROC spread
  PROC spread ()
    -- the probe into all transputers at once
    [tb.p.size]INT packet :
    BOOL ok :
    VAL []BYTE code RETYPES probe.words :
    SEQ
      tree (TRUE)
      packet[tb.p.route] := 1
      packet[tb.p.order] := tb.o.flood
      packet[tb.p.arg] := probe.code.at
      packet[tb.p.arg + 1] := SIZE code
      SEQ i = 1 FOR found - 1
        IF
          (problem = 0) AND (net[i][n.parent] = 0)
            []BYTE bytes RETYPES packet :
            SEQ
              tb.send (net[i][n.link], bytes, tb.long, ok)
              IF
                ok
                  tb.send (net[i][n.link], code, tb.long, ok)
                TRUE
                  SKIP
              IF
                ok
                  SKIP
                TRUE
                  problem := 3
          TRUE
            SKIP
      tree (FALSE)
  :
  --}}}
  --{{{  PROC name
  PROC name (VAL [6]INT result, [i.size]INT info)
    -- from the answers of lddevid. The numbers are in EXH21.OCC of the toolset
    VAL types IS [425, 805, 801, 0, 225, 400] :
    VAL id IS result[0] :
    SEQ
      info[i.type] := 0
      info[i.rev] := 0
      CASE result[1]
        0
          IF
            (id >= 0) AND (id < ((SIZE types) * 10))
              SEQ
                info[i.type] := types[id / 10]
                info[i.rev] := (INT 'a') + (id \ 10)
            TRUE
              SKIP
        1
          info[i.type] := 414
        2
          SEQ
            info[i.type] := 800
            IF
              result[2] <> 0
                info[i.rev] := INT 'c'
              TRUE
                info[i.rev] := INT 'd'
        ELSE
          SKIP
      --{{{  the clock: 20000 cycles took so many microseconds
      IF
        result[3] > 0
          VAL tenths IS (200000 + (result[3] / 2)) / result[3] :
          VAL whole IS ((tenths + 5) / 10) * 10 :
          IF
            (tenths >= (whole - 2)) AND (tenths <= (whole + 2))
              info[i.clock] := whole                 -- quartz and clock are not that exact
            TRUE
              info[i.clock] := tenths
        TRUE
          info[i.clock] := 0
      --}}}
      -- 1024 words were read and written
      info[i.cycles] := ((result[4] * info[i.clock]) + 1024) / 2048
  :
  --}}}

  [6]INT result :
  SEQ
    problem := 0
    SEQ i = 0 FOR tb.max
      rate[i] := [0, 0, 0, 0]
    --{{{  the root
    ask.root (1, 0, 0, result)
    name (result, info[0])
    root.memory (info[0][i.memory])
    --}}}
    spread ()
    SEQ i = 1 FOR found - 1
      IF
        problem = 0
          SEQ
            ask (net, i, 1, 0, 0, problem, result)
            name (result, info[i])
            info[i][i.memory] := net[i][n.memory]
        TRUE
          SEQ
            info[i] := [0, 0, 0, 0, 0]
            info[i][i.memory] := net[i][n.memory]
    --{{{  the links
    SEQ i = 0 FOR found
      SEQ k = 0 FOR 4
        VAL wire IS net[i][n.wires + k] :
        INT sender :
        IF
          (wire < 0) OR (wire < ((i * 4) + k))
            SKIP                     -- nobody, or the other end has done it
          TRUE
            SEQ
              use.link (net, i, k, result, sender, problem)
              IF
                ((sender < 0) OR (problem <> 0)) OR ((result[0] <= 0) OR (result[1] <= 0))
                  SKIP
                sender = i
                  SEQ
                    rate[i][k] := (bench.size * 1000) / result[0]
                    rate[wire >> 2][wire /\ 3] := (bench.size * 1000) / result[1]
                TRUE
                  SEQ
                    rate[wire >> 2][wire /\ 3] := (bench.size * 1000) / result[0]
                    rate[i][k] := (bench.size * 1000) / result[1]
    --}}}
:
--}}}
