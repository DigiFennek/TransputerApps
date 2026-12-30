-- TBSTART.INC - what every program does first, needs all the other files of TBLIB
--
-- After tb.start the root talks to its children like this:
--
--   [4]CHAN OF REPORTS from.child RETYPES in.at :     -- any protocols
--   [4]CHAN OF ORDERS  to.child   RETYPES out.at :
--
-- but only at the links n with child[n].

--{{{  PROC tb.children
PROC tb.children (VAL [][n.size]INT net, VAL INT id, [4]BOOL child)
  -- at which links of transputer id are its children?
  SEQ
    SEQ i = 0 FOR 4
      child[i] := FALSE
    SEQ i = 1 FOR (SIZE net) - 1
      IF
        net[i][n.parent] = id
          child[net[i][n.link]] := TRUE
        TRUE
          SKIP
:
--}}}
--{{{  PROC tb.start.two
PROC tb.start.two (CHAN OF SP fs, ts, VAL []BYTE name, second, VAL INT enough, memory,
                   INT single, []BYTE buffer, [tb.max][n.size]INT net, INT found,
                   [4]BOOL child, [4]INT in.at, out.at, BOOL ok)
  -- finds the network, loads the program into all transputers and starts it.
  -- If there are enough transputers, one gets the program second: a child of the root
  -- that has so many kilobytes of memory. single tells which one it is, 0: nobody.
  -- If something is wrong, the reason is on the screen and ok is FALSE
  INT problem :
  SEQ
    so.write.string (fs, ts, "Network: ")
    tb.explore (net, found, problem)
    so.write.int (fs, ts, found, 0)
    so.write.string.nl (fs, ts, " transputers")
    --{{{  who gets the second program? The one with the most neighbours
    single := 0
    INT best, links :
    SEQ
      best := 0
      SEQ i = 1 FOR found - 1
        IF
          (found >= enough) AND ((net[i][n.parent] = 0) AND (net[i][n.memory] >= memory))
            SEQ
              links := 0
              SEQ k = 0 FOR 4
                IF
                  net[i][n.wires + k] >= 0
                    links := links + 1
                  TRUE
                    SKIP
              IF
                links > best
                  SEQ
                    best := links
                    single := i
                TRUE
                  SKIP
          TRUE
            SKIP
    --}}}
    IF
      problem = 0
        tb.load (fs, ts, name, second, single, net, found, buffer, problem)
      TRUE
        SKIP
    ok := FALSE
    CASE problem
      0
        IF
          found > 1
            ok := TRUE
          TRUE
            so.write.string.nl (fs, ts, "At least 2 transputers are needed")
      1
        so.write.string.nl (fs, ts, "There are too many transputers")
      2
        so.write.string.nl (fs, ts, "A transputer is too far away from the root")
      3
        so.write.string.nl (fs, ts, "A transputer does not answer any more")
      4
        SEQ
          so.write.string (fs, ts, "A program file is missing: ")
          so.write.string (fs, ts, name)
          IF
            single > 0
              SEQ
                so.write.string (fs, ts, " or ")
                so.write.string.nl (fs, ts, second)
            TRUE
              so.write.nl (fs, ts)
      5
        so.write.string.nl (fs, ts, "The program file is damaged or too big")
      6
        so.write.string.nl (fs, ts, "The program file was made with other options")
      7
        so.write.string.nl (fs, ts, "A transputer does not have enough memory")
      8
        so.write.string.nl (fs, ts, "A T4 can not run this program")
      9
        so.write.string.nl (fs, ts, "The memory of a transputer is faulty")
      ELSE
        so.write.string.nl (fs, ts, "The network can not be used")
    SEQ i = 0 FOR 4
      SEQ
        out.at[i] := (MOSTNEG INT) PLUS (i * 4)
        in.at[i] := (MOSTNEG INT) PLUS (16 + (i * 4))
    tb.children ([net FROM 0 FOR found], 0, child)
:
--}}}
--{{{  PROC tb.start
PROC tb.start (CHAN OF SP fs, ts, VAL []BYTE name, []BYTE buffer,
               [tb.max][n.size]INT net, INT found,
               [4]BOOL child, [4]INT in.at, out.at, BOOL ok)
  -- the same if there is only one program
  INT single :
  tb.start.two (fs, ts, name, name, tb.max + 1, 0, single, buffer, net, found,
                child, in.at, out.at, ok)
:
--}}}
