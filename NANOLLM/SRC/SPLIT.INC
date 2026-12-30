-- SPLIT.INC - who does what, the root and all workers calculate it the same way
-- needs LLM.INC and TBNET.INC
--
-- Every worker gets a rank, so that each part of the tree has ranks without a gap.
-- Then the answers of a part of the tree are neighbours and need not be sorted.

--{{{  PROC split.tree
PROC split.tree (VAL [][n.size]INT net, [tb.max]INT rank, size)
  -- size: transputers in this part of the tree. The root has rank -1
  VAL found IS SIZE net :
  [tb.max]INT next :
  SEQ
    SEQ i = 0 FOR found
      size[i] := 1
    SEQ k = 1 FOR found - 1
      VAL i IS found - k :             -- a parent always has a smaller number
      VAL parent IS net[i][n.parent] :
      INT more :
      SEQ
        more := size[i]
        size[parent] := size[parent] + more
    rank[0] := -1
    next[0] := 0
    SEQ i = 1 FOR found - 1
      VAL parent IS net[i][n.parent] :
      INT r :
      SEQ
        r := next[parent]
        next[parent] := r + size[i]
        rank[i] := r
        next[i] := r + 1
:
--}}}
--{{{  INT FUNCTION first.row
INT FUNCTION first.row (VAL INT rows, rank, workers)
  VALOF
    SKIP
    RESULT (rows * rank) / workers
:
--}}}
--{{{  INT FUNCTION numbers.of
INT FUNCTION numbers.of (VAL INT rank, workers)
  -- how many numbers of the model does this worker keep
  INT qkv, out, up, words :
  VALOF
    SEQ
      qkv := first.row (qkv.rows, rank + 1, workers) - first.row (qkv.rows, rank, workers)
      out := first.row (dim, rank + 1, workers) - first.row (dim, rank, workers)
      up := first.row (hidden, rank + 1, workers) - first.row (hidden, rank, workers)
      words := first.row (vocab, rank + 1, workers) - first.row (vocab, rank, workers)
    RESULT ((layers * ((qkv + out) + (3 * up))) + words) * dim
:
--}}}
--{{{  INT FUNCTION places.for
INT FUNCTION places.for (VAL INT workers)
  -- how many positions can each worker remember. 0: the model does not fit
  INT most :
  VALOF
    SEQ
      most := 0
      SEQ r = 0 FOR workers
        VAL n IS numbers.of (r, workers) :
        IF
          n > most
            most := n
          TRUE
            SKIP
      IF
        most > pool.size
          most := 0
        TRUE
          most := (pool.size - most) / (layers * dim)
      IF
        (most * workers) > longest
          most := (longest + (workers - 1)) / workers
        TRUE
          SKIP
    RESULT most
:
--}}}
--{{{  PROC find.kids
PROC find.kids (VAL [][n.size]INT net, VAL INT id, VAL [tb.max]INT rank,
                INT kids, [4]INT kid.rank, down.at, up.at)
  -- addresses of the links to the children: only the first ones are used
  SEQ
    kids := 0
    SEQ i = 0 FOR 4
      SEQ
        kid.rank[i] := 0
        down.at[i] := MOSTNEG INT
        up.at[i] := (MOSTNEG INT) PLUS 16
    SEQ i = 1 FOR (SIZE net) - 1
      IF
        net[i][n.parent] = id
          SEQ
            kid.rank[kids] := rank[i]
            down.at[kids] := (MOSTNEG INT) PLUS (net[i][n.link] * 4)
            up.at[kids] := (MOSTNEG INT) PLUS (16 + (net[i][n.link] * 4))
            kids := kids + 1
        TRUE
          SKIP
:
--}}}
