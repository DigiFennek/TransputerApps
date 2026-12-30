-- TBFIND.INC - finds all transputers and how they are connected
-- needs TBNET.INC, TBWORM.INC and TBLINK.INC
--
-- The worm waits in every transputer that was found for packets of 8 words from its
-- parent. It answers each one, also for the transputers behind it. The root does the
-- thinking: transputer by transputer and link by link it asks who is there. A fresh
-- transputer gets the worm too, all others answer with their number.

--{{{  packet
VAL tb.p.route IS 0 :                -- 2 bits for each step, 1 is left at the target
VAL tb.p.order IS 1 :
VAL tb.p.arg   IS 2 :
VAL tb.p.size  IS 8 :
VAL tb.o.hello IS 1 :                -- number -> memory, address of the code
VAL tb.o.probe IS 2 :                -- link -> 0: nobody, 1: known, 2: fresh; answer
VAL tb.o.pass  IS 3 :                -- link, n, up to 16 bytes for this link
VAL tb.o.flood IS 4 :                -- address, n: n bytes follow for the whole tree, no answer
VAL tb.o.tree  IS 5 :                -- bit n: there is a child at link n
VAL tb.o.sum   IS 6 :                -- address, n words -> sum
VAL tb.o.start IS 7 :                -- workspace, code, parameters, link to the parent
VAL tb.max.depth IS 15 :             -- longest route
--}}}

VAL tb.long IS 31250 :               -- ticks of 64 microseconds, 2 seconds

--{{{  PROC tb.call
PROC tb.call (VAL [tb.max][n.size]INT net, VAL INT n, [tb.p.size]INT packet, INT problem)
  -- sends the order to transputer n and waits for the answer
  INT at, first, route :
  BOOL ok :
  SEQ
    at := n
    route := 1
    first := 0
    WHILE at <> 0
      SEQ
        IF
          net[at][n.parent] = 0
            first := net[at][n.link]
          TRUE
            route := (route << 2) \/ net[at][n.link]
        at := net[at][n.parent]
    packet[tb.p.route] := route
    []BYTE bytes RETYPES packet :
    SEQ
      tb.send (first, bytes, tb.long, ok)
      IF
        ok
          tb.wait (first, bytes, tb.long, ok)
        TRUE
          SKIP
    IF
      ok
        SKIP
      TRUE
        problem := 3
:
--}}}
--{{{  PROC tb.explore
PROC tb.explore ([tb.max][n.size]INT net, INT found, problem)
  -- problem: 0: none, 1: more than tb.max transputers, 2: too far away from the root,
  -- 3: a transputer does not answer any more (net then shows the ones before)
  VAL short IS 800 :                 -- ticks of 64 microseconds
  VAL fresh IS #00112233 :

  --{{{  PROC probe
  PROC probe (VAL INT n, link, INT state, answer)
    -- who is connected to this link of transputer n? The question is a poke and a peek
    [tb.p.size]INT packet :
    IF
      n > 0
        SEQ
          packet[tb.p.order] := tb.o.probe
          packet[tb.p.arg] := link
          tb.call (net, n, packet, problem)
          state := packet[tb.p.arg + 1]
          answer := packet[tb.p.arg + 2]
      TRUE
        VAL question IS [0(BYTE), 0(BYTE), #04(BYTE), 0(BYTE), #80(BYTE),
                         #33(BYTE), #22(BYTE), #11(BYTE), 0(BYTE),
                         1(BYTE), 0(BYTE), #04(BYTE), 0(BYTE), #80(BYTE)] :
        BOOL ok :
        SEQ
          tb.send (link, question, short, ok)
          IF
            ok
              []BYTE bytes RETYPES answer :
              tb.wait (link, bytes, short, ok)
            TRUE
              SKIP
          IF
            NOT ok
              state := 0
            answer = fresh
              state := 2
            TRUE
              state := 1
  :
  --}}}
  --{{{  PROC boot
  PROC boot (VAL INT n, link)
    IF
      n = 0
        BOOL ok :
        SEQ
          tb.send (link, tb.worm, tb.long, ok)
          IF
            ok
              SKIP
            TRUE
              problem := 3
      TRUE
        INT done :
        SEQ
          done := 0
          WHILE (done < (SIZE tb.worm.words)) AND (problem = 0)
            [tb.p.size]INT packet :
            INT n.words :
            SEQ
              n.words := (SIZE tb.worm.words) - done
              IF
                n.words > 4
                  n.words := 4
                TRUE
                  SKIP
              packet[tb.p.order] := tb.o.pass
              packet[tb.p.arg] := link
              packet[tb.p.arg + 1] := n.words * 4
              SEQ i = 0 FOR n.words
                packet[(tb.p.arg + 2) + i] := tb.worm.words[done + i]
              tb.call (net, n, packet, problem)
              done := done + n.words
  :
  --}}}

  INT n :
  SEQ
    problem := 0
    SEQ i = 0 FOR tb.max
      SEQ k = 0 FOR n.size
        IF
          k < n.wires
            net[i][k] := 0
          TRUE
            net[i][k] := w.unknown
    net[0][n.wires] := w.host
    found := 1
    n := 0
    WHILE (n < found) AND (problem = 0)
      SEQ
        SEQ link = 0 FOR 4
          IF
            (net[n][n.wires + link] = w.unknown) AND (problem = 0)
              INT state, answer :
              SEQ
                probe (n, link, state, answer)
                IF
                  problem <> 0
                    SKIP
                  state = 0
                    net[n][n.wires + link] := w.open
                  state = 1
                    --{{{  we know it already
                    VAL other IS (answer >> 8) /\ #FF :
                    VAL there IS answer /\ 3 :
                    IF
                      ((answer /\ #FFFF0000) = #54420000) AND (other < found)
                        SEQ
                          net[n][n.wires + link] := (other * 4) + there
                          net[other][n.wires + there] := (n * 4) + link
                      TRUE
                        net[n][n.wires + link] := w.open
                    --}}}
                  found = tb.max
                    problem := 1
                  net[n][n.depth] = tb.max.depth
                    problem := 2
                  TRUE
                    --{{{  a new one
                    [tb.p.size]INT packet :
                    SEQ
                      net[found][n.parent] := n
                      net[found][n.link] := link
                      net[found][n.depth] := net[n][n.depth] + 1
                      boot (n, link)
                      IF
                        problem = 0
                          SEQ
                            packet[tb.p.order] := tb.o.hello
                            packet[tb.p.arg] := found
                            tb.call (net, found, packet, problem)
                        TRUE
                          SKIP
                      IF
                        problem = 0
                          SEQ
                            net[found][n.memory] := packet[tb.p.arg] >> 10
                            IF
                              (packet[tb.p.arg + 1] /\ #FFF) = (#70 + tb.worm.type)
                                net[found][n.type] := 8
                              TRUE
                                net[found][n.type] := 4
                            net[found][n.boot] := packet[tb.p.arg + 2]
                            net[n][n.wires + link] := (found * 4) + net[found][n.boot]
                            net[found][n.wires + net[found][n.boot]] := (n * 4) + link
                            found := found + 1
                        TRUE
                          SKIP
                    --}}}
            TRUE
              SKIP
        n := n + 1
:
--}}}
