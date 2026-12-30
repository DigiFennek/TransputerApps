-- TREE.INC - numbers on their way through the tree, for the root and the workers
-- needs LLM.INC, the number of children in kids and their channels in down and up

--{{{  PROC announce
PROC announce (VAL [3]INT what)
  CASE kids
    0
      SKIP
    1
      down[0] ! o.step; what
    2
      PAR
        down[0] ! o.step; what
        down[1] ! o.step; what
    3
      PAR
        down[0] ! o.step; what
        down[1] ! o.step; what
        down[2] ! o.step; what
:
--}}}
--{{{  PROC give
PROC give (VAL [slice]REAL32 numbers)
  -- to all children
  CASE kids
    0
      SKIP
    1
      down[0] ! o.slice; numbers
    2
      PAR
        down[0] ! o.slice; numbers
        down[1] ! o.slice; numbers
    3
      PAR
        down[0] ! o.slice; numbers
        down[1] ! o.slice; numbers
        down[2] ! o.slice; numbers
:
--}}}
--{{{  PROC collect
PROC collect ([3][vocab]REAL32 part, [3]INT got)
  -- from all children
  CASE kids
    0
      SKIP
    1
      up[0] ? got[0]::part[0]
    2
      PAR
        up[0] ? got[0]::part[0]
        up[1] ? got[1]::part[1]
    3
      PAR
        up[0] ? got[0]::part[0]
        up[1] ? got[1]::part[1]
        up[2] ? got[2]::part[2]
:
--}}}
--{{{  PROC add
PROC add ([slice]REAL32 to, VAL [slice]REAL32 more)
  -- to[i] := to[i] + more[i]
  ASM
    LDL more
    FPLDNLSN
    LDL to
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 1
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 1
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 2
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 2
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 3
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 3
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 4
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 4
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 5
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 5
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 6
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 6
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 7
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 7
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 8
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 8
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 9
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 9
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 10
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 10
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 11
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 11
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 12
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 12
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 13
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 13
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 14
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 14
    DUP
    FPLDNLADDSN
    LDL more
    LDNLP 15
    REV
    FPSTNLSN
    FPLDNLSN
    LDL to
    LDNLP 15
    DUP
    FPLDNLADDSN
    FPSTNLSN
:
--}}}
--{{{  PROC put.together
PROC put.together (VAL INT all, VAL [3][vocab]REAL32 part, VAL [3]INT got, []REAL32 rows)
  -- the rows of the children to their places
  SEQ i = 0 FOR kids
    IF
      got[i] > 0
        [rows FROM first.row (all, kid.rank[i], workers) FOR got[i]] := [part[i] FROM 0 FOR got[i]]
      TRUE
        SKIP
:
--}}}
