-- ROUTES.INC - finds random ways through the network
-- needs PROTOCOL.INC and the table of the network

VAL detour     IS 2 :                -- a way can have so many steps more than necessary

VAL route.max  IS 15 :               -- steps in one word
VAL n.nodes    IS SIZE box :
[tb.max][tb.max]INT distance :       -- steps from one transputer to another
[tb.max][4]INT wires :               -- the neighbour at each link or -1
INT dice :

--{{{  PROC init.routes
PROC init.routes ()
  BOOL more :
  SEQ
    clock ? dice
    SEQ a = 0 FOR n.nodes
      SEQ k = 0 FOR 4
        VAL wire IS box[a][n.wires + k] :
        IF
          (wire >= 0) AND ((wire >> 2) <> a)
            wires[a][k] := wire >> 2
          TRUE
            wires[a][k] := -1
    SEQ a = 0 FOR n.nodes
      SEQ
        SEQ b = 0 FOR n.nodes
          distance[a][b] := n.nodes
        distance[a][a] := 0
    more := TRUE
    WHILE more
      SEQ
        more := FALSE
        SEQ a = 0 FOR n.nodes
          SEQ k = 0 FOR 4
            VAL b IS wires[a][k] :
            IF
              b < 0
                SKIP
              TRUE
                SEQ c = 0 FOR n.nodes
                  IF
                    (distance[b][c] + 1) < distance[a][c]
                      SEQ
                        distance[a][c] := distance[b][c] + 1
                        more := TRUE
                    TRUE
                      SKIP
:
--}}}
--{{{  PROC find.route
PROC find.route (VAL INT from, to, INT route)
  -- a random way, never twice over the same transputer
  [tb.max]BOOL visited :
  [16]INT step :
  INT at, n, left, k, tries, extra :
  SEQ
    extra := detour
    IF
      (distance[from][to] + extra) > route.max
        extra := route.max - distance[from][to]
      TRUE
        SKIP
    at := -1
    WHILE at <> to
      SEQ
        SEQ i = 0 FOR n.nodes
          visited[i] := FALSE
        at := from
        n := 0
        left := distance[from][to] + extra
        extra := 0                   -- if it ends in a corner: the shortest way always works
        tries := 0
        WHILE (at <> to) AND (tries < 4)
          SEQ
            visited[at] := TRUE
            dice := (dice TIMES 1103515245) PLUS 12345
            k := (dice >> 16) /\ 3
            tries := 0
            --{{{  the first possible link, beginning with a random one
            BOOL found :
            SEQ
              found := FALSE
              WHILE (NOT found) AND (tries < 4)
                INT b :
                SEQ
                  b := wires[at][k]
                  IF
                    b < 0
                      SKIP
                    visited[b] OR (distance[b][to] >= left)
                      SKIP
                    TRUE
                      found := TRUE
                  IF
                    found
                      SKIP
                    TRUE
                      SEQ
                        k := (k + 1) /\ 3
                        tries := tries + 1
              IF
                found
                  SEQ
                    step[n] := k
                    n := n + 1
                    left := left - 1
                    at := wires[at][k]
                TRUE
                  SKIP
            --}}}
    route := 1
    SEQ i = 1 FOR n
      route := (route << 2) \/ step[n - i]
:
--}}}
