-- TBLOAD.INC - loads one program into all transputers that were found, and starts it
-- needs hostio.lib, TBNET.INC, TBWORM.INC, TBLINK.INC and TBFIND.INC
--
-- The program is a file made by icollect with the options /t /k. It is a PROC like this:
--
--   PROC worker (CHAN OF ORDERS  from.parent,       -- any protocols
--                CHAN OF REPORTS to.parent,
--                [4]CHAN OF REPORTS from.child,     -- the four links. One of them is the
--                [4]CHAN OF ORDERS  to.child,       -- parent, do not use that one here
--                VAL INT id, found,                 -- own line in net, number of lines
--                VAL [][n.size]INT net)
--
-- If there is a second program for one single transputer, it has the same parameters.
--
-- Memory of a worker, the addresses are the same in all of them:
--   workspace, parameters, places of the links, code, net, vector space
-- The worm lies where the workspace will be. So it is only overwritten after the start.

--{{{  PROC tb.load
PROC tb.load (CHAN OF SP fs, ts, VAL []BYTE name, second, VAL INT single,
              [tb.max][n.size]INT net, VAL INT found, []BYTE buffer, INT problem)
  -- single: this transputer, a child of the root, gets the program second. 0: nobody
  -- net: afterwards it describes the tree of the program, see balance
  -- buffer: room for the file and 3 kilobytes more
  -- problem: 0: none, 3: a transputer does not answer any more, 4: no such file,
  -- 5: file is damaged or too big for the buffer, 6: made for another kind of program,
  -- 7: a transputer has not enough memory, 8: a transputer can not run this program,
  -- 9: the memory of a transputer is faulty
  VAL mem.start IS #80000070 :
  VAL worm.top  IS #80000560 :
  VAL chunk     IS 512 :
  VAL n.param   IS 11 :              -- return address, the 7 parameters, size of net,
                                     -- vector space, one more to be safe
  VAL n.places  IS 8 :               -- where the links are
  INT file.size, code.at, code.size, work.size, vector.size, entry :
  INT place, length, code.place :
  [2][2]INT begin :                  -- workspace and code of both programs
  [tb.max][n.size]INT tree :         -- like net, but with the parents for the program

  --{{{  PROC read.file
  PROC read.file (VAL []BYTE name)
    INT32 stream :
    INT n, start :
    BYTE result :
    BOOL more :
    SEQ
      file.size := 0
      start := (n.param + n.places) * 4    -- they will be in front of the code
      so.open (fs, ts, name, spt.binary, spm.input, stream, result)
      IF
        result <> spr.ok
          problem := 4
        TRUE
          SEQ
            more := TRUE
            WHILE more
              INT at, room :
              SEQ
                at := start + file.size
                room := (SIZE buffer) - at
                IF
                  room > 500
                    room := 500
                  TRUE
                    SKIP
                IF
                  room <= 0
                    SEQ
                      problem := 5
                      more := FALSE
                  TRUE
                    SEQ
                      so.read (fs, ts, stream, n, [buffer FROM at FOR room])
                      file.size := file.size + n
                      more := n > 0
            so.close (fs, ts, stream, result)
      code.at := start
  :
  --}}}
  --{{{  PROC read.header
  PROC read.header ()
    PROC word (INT value)
      SEQ
        IF
          (code.at + 4) <= (SIZE buffer)
            VAL [4]BYTE b IS [buffer FROM code.at FOR 4] :
            value := ((INT b[0]) \/ ((INT b[1]) << 8)) \/
                     (((INT b[2]) << 16) \/ ((INT b[3]) << 24))
          TRUE
            SEQ
              value := 0
              problem := 5
        code.at := code.at + 4
    :
    PROC over ()
      INT n :
      SEQ
        word (n)
        IF
          (n < 0) OR (n > file.size)
            problem := 5
          TRUE
            code.at := code.at + n
    :
    INT target, version, first :
    SEQ
      first := code.at
      over ()                        -- description of the parameters
      IF
        problem = 0
          over ()                    -- name of the compiler
        TRUE
          SKIP
      IF
        problem = 0
          SEQ
            word (target)
            word (version)
            word (work.size)
            word (vector.size)
            IF
              version <> 10
                problem := 6
              TRUE
                SKIP
            word (entry)
            word (code.size)
        TRUE
          SKIP
      IF
        problem <> 0
          SKIP
        (code.size <= 0) OR (((code.at - first) + code.size) > file.size)
          problem := 5
        ((((n.param + n.places) + (found * n.size)) * 4) + (code.size + 4)) > (SIZE buffer)
          problem := 5
        TRUE
          SKIP
  :
  --}}}
  --{{{  PROC arrange
  PROC arrange (VAL INT only)
    -- builds the parameters in front of the code and the table behind it
    VAL head IS n.param + n.places :
    PROC put (VAL INT at, value)
      VAL [4]BYTE b RETYPES value :
      [buffer FROM at * 4 FOR 4] := b
    :
    SEQ
      place := mem.start PLUS (work.size * 4)
      IF
        place < worm.top
          place := worm.top
        TRUE
          SKIP
      code.size := (code.size + 3) /\ (~ 3)
      code.place := place PLUS (head * 4)
      length := ((head + (found * n.size)) * 4) + code.size
      --{{{  the code may be anywhere in the buffer, move it down
      VAL to IS head * 4 :
      SEQ i = 0 FOR code.size
        IF
          (code.at + i) < (SIZE buffer)
            buffer[to + i] := buffer[code.at + i]
          TRUE
            SKIP
      --}}}
      VAL places IS place PLUS (n.param * 4) :
      VAL table  IS code.place PLUS code.size :
      VAL vector IS place PLUS length :
      SEQ
        put (0, place PLUS 40)       -- a worker that ends finds a stopp there
        put (1, 0)                   -- each worm fills in the link to the parent
        put (2, 0)
        put (3, places)
        put (4, places PLUS 16)
        put (5, 0)                   -- and its number
        put (6, found)
        put (7, table)
        put (8, found)
        put (9, vector)
        put (10, #F521)
        SEQ i = 0 FOR 4
          SEQ
            put (n.param + i, (MOSTNEG INT) PLUS (16 + (i * 4)))
            put (n.param + (4 + i), (MOSTNEG INT) PLUS (i * 4))
        SEQ i = 0 FOR found
          SEQ k = 0 FOR n.size
            put ((head + (code.size / 4)) + ((i * n.size) + k), tree[i][k])
      --{{{  does it fit?
      VAL needed IS ((place PLUS length) PLUS (vector.size * 4)) PLUS #80000000 :
      SEQ i = 1 FOR found - 1
        IF
          (only = 0) = (i = single)
            SKIP                     -- gets the other program
          net[i][n.type] <> 8
            problem := 8
          needed > (net[i][n.memory] << 10)
            problem := 7
          TRUE
            SKIP
      --}}}
  :
  --}}}
  --{{{  PROC tell.children
  PROC tell.children (VAL INT i, VAL BOOL all)
    -- at which links does this transputer pass the program on? all = FALSE: nowhere
    [tb.p.size]INT packet :
    INT children :
    SEQ
      children := 0
      SEQ k = 1 FOR found - 1
        IF
          all AND (net[k][n.parent] = i)
            children := children \/ (1 << net[k][n.link])
          TRUE
            SKIP
      packet[tb.p.order] := tb.o.tree
      packet[tb.p.arg] := children
      tb.call (net, i, packet, problem)
  :
  --}}}
  --{{{  PROC spread
  PROC spread (VAL INT only)
    -- all children of the root pass the program on. Or only one of them gets it: it
    -- has already passed on the first program, and may overwrite it now
    INT done, sum :
    BOOL ok :
    SEQ
      IF
        only = 0
          SEQ i = 1 FOR found - 1
            tell.children (i, TRUE)
        TRUE
          tell.children (only, FALSE)
      done := 0
      WHILE (done < length) AND (problem = 0)
        [tb.p.size]INT packet :
        INT n :
        SEQ
          n := length - done
          IF
            n > chunk
              n := chunk
            TRUE
              SKIP
          packet[tb.p.route] := 1
          packet[tb.p.order] := tb.o.flood
          packet[tb.p.arg] := place PLUS done
          packet[tb.p.arg + 1] := n
          SEQ i = 1 FOR found - 1
            IF
              (net[i][n.parent] = 0) AND ((only = 0) OR (i = only))
                []BYTE bytes RETYPES packet :
                SEQ
                  tb.send (net[i][n.link], bytes, tb.long, ok)
                  IF
                    ok
                      tb.send (net[i][n.link], [buffer FROM done FOR n], tb.long, ok)
                    TRUE
                      SKIP
                  IF
                    ok
                      SKIP
                    TRUE
                      problem := 3
              TRUE
                SKIP
          done := done + n
      --{{{  has everybody got it?
      sum := 0
      SEQ i = 0 FOR length / 4
        VAL INT word RETYPES [buffer FROM i * 4 FOR 4] :
        sum := sum PLUS word
      SEQ i = 1 FOR found - 1
        IF
          (problem = 0) AND ((only = 0) OR (i = only))
            [tb.p.size]INT packet :
            SEQ
              packet[tb.p.order] := tb.o.sum
              packet[tb.p.arg] := place
              packet[tb.p.arg + 1] := length / 4
              tb.call (net, i, packet, problem)
              IF
                (problem = 0) AND (packet[tb.p.arg] <> sum)
                  problem := 9
                TRUE
                  SKIP
          TRUE
            SKIP
      --}}}
      IF
        only = 0
          SKIP
        TRUE
          tell.children (only, TRUE)     -- for the start
  :
  --}}}
  --{{{  PROC start
  PROC start ()
    -- first the ones that are far away, because the others have to pass their answers on.
    -- Then all of them wait for one byte
    BOOL ok :
    SEQ
      SEQ k = 1 FOR found - 1
        IF
          problem = 0
            VAL i IS found - k :
            [tb.p.size]INT packet :
            INT which :
            SEQ
              which := 0
              IF
                i = single
                  which := 1
                TRUE
                  SKIP
              packet[tb.p.order] := tb.o.start
              packet[tb.p.arg] := begin[which][0]
              packet[tb.p.arg + 1] := begin[which][1]
              packet[tb.p.arg + 2] := begin[which][0] PLUS 4
              packet[tb.p.arg + 3] := tree[i][n.boot]
              tb.call (net, i, packet, problem)
          TRUE
            SKIP
      SEQ i = 1 FOR found - 1
        IF
          (problem = 0) AND (net[i][n.parent] = 0)
            SEQ
              tb.send (net[i][n.link], [0(BYTE)], tb.long, ok)
              IF
                ok
                  SKIP
                TRUE
                  problem := 3
          TRUE
            SKIP
  :
  --}}}

  --{{{  PROC balance
  PROC balance ()
    -- The worm took the first way to each transputer. Often there is another parent, just
    -- as near to the root. Take it if all links get about the same work: the sum of
    -- (transputers behind the link) to the power of three gets as small as possible
    [tb.max]INT size :
    BOOL more :
    PROC add (VAL INT from, number)
      -- so many transputers more at this one and all above
      INT at :
      SEQ
        at := from
        WHILE at > 0
          SEQ
            size[at] := size[at] + number
            at := tree[at][n.parent]
    :
    PROC cost (VAL INT from, number, INT sum)
      -- how much does the sum grow then?
      INT at :
      SEQ
        sum := 0
        at := from
        WHILE at > 0
          SEQ
            VAL old IS size[at] :
            VAL new IS old + number :
            sum := sum + (((new * new) * new) - ((old * old) * old))
            at := tree[at][n.parent]
    :
    SEQ
      tree := net
      SEQ i = 0 FOR found
        size[i] := 0
      SEQ i = 1 FOR found - 1
        add (i, 1)
      more := TRUE
      WHILE more
        SEQ
          more := FALSE
          SEQ i = 1 FOR found - 1
            SEQ k = 0 FOR 4
              INT wire, new, old, behind, now, then :
              SEQ
                wire := tree[i][n.wires + k]
                new := wire >> 2
                old := tree[i][n.parent]
                behind := size[i]
                IF
                  (wire < 0) OR (new = old)
                    SKIP
                  tree[new][n.depth] <> (tree[i][n.depth] - 1)
                    SKIP
                  TRUE
                    SEQ
                      add (old, -behind)
                      cost (old, behind, now)
                      cost (new, behind, then)
                      IF
                        then < now
                          SEQ
                            add (new, behind)
                            tree[i][n.parent] := new
                            tree[i][n.link] := wire /\ 3
                            tree[i][n.boot] := k
                            more := TRUE
                        TRUE
                          add (old, behind)
  :
  --}}}

  --{{{  PROC bring
  PROC bring (VAL []BYTE name, VAL INT only, [2]INT begin)
    -- one program: from the file to all transputers or to a single one
    SEQ
      IF
        problem = 0
          read.file (name)
        TRUE
          SKIP
      IF
        problem = 0
          read.header ()
        TRUE
          SKIP
      IF
        problem = 0
          arrange (only)
        TRUE
          SKIP
      IF
        problem = 0
          spread (only)
        TRUE
          SKIP
      begin[0] := place
      begin[1] := code.place PLUS entry
  :
  --}}}

  SEQ
    problem := 0
    balance ()
    bring (name, 0, begin[0])
    IF
      single > 0
        bring (second, single, begin[1])
      TRUE
        SKIP
    IF
      problem = 0
        start ()
      TRUE
        SKIP
    net := tree
:
--}}}
