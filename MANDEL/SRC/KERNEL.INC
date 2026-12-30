-- KERNEL.INC - z := z * z + c, as fast as a T800 can do it
--
-- left: iterations that were not needed, 0: the point belongs to the set
-- size: square of the distance from zero at the end

VAL REAL64 far.64 IS 256.0(REAL64) :
VAL REAL32 far.32 IS 256.0(REAL32) :

--{{{  PROC iterate.64
PROC iterate.64 (VAL REAL64 cx, cy, VAL INT most, INT left, REAL32 size)
  REAL64 x, y, xx, yy, a, b, limit :
  INT n :
  SEQ
    a := cx
    b := cy
    x := 0.0(REAL64)
    y := 0.0(REAL64)
    xx := 0.0(REAL64)
    yy := 0.0(REAL64)
    limit := far.64
    n := most
    ASM
      :loop
      -- y := 2xy + b, stays on the stack
      LDLP x
      FPLDNLDB
      LDLP y
      FPLDNLMULDB
      FPDUP
      FPADD
      LDLP b
      FPLDNLADDDB
      -- x := xx - yy + a
      LDLP xx
      FPLDNLDB
      LDLP yy
      FPLDNLDB
      FPSUB
      LDLP a
      FPLDNLADDDB
      FPDUP
      LDLP x
      FPSTNLDB
      -- the squares
      FPDUP
      FPMUL
      FPDUP
      LDLP xx
      FPSTNLDB
      FPREV
      FPDUP
      LDLP y
      FPSTNLDB
      FPDUP
      FPMUL
      FPDUP
      LDLP yy
      FPSTNLDB
      -- far away?
      FPADD
      LDLP limit
      FPLDNLDB
      FPGT
      EQC 0
      CJ :out
      LDL n
      ADC -1
      STL n
      LDL n
      CJ :out
      J :loop
      :out
    left := n
    size := REAL32 ROUND (xx + yy)
:
--}}}
--{{{  PROC iterate.32
PROC iterate.32 (VAL REAL32 cx, cy, VAL INT most, INT left, REAL32 size)
  REAL32 x, y, xx, yy, a, b, limit :
  INT n :
  SEQ
    a := cx
    b := cy
    x := 0.0(REAL32)
    y := 0.0(REAL32)
    xx := 0.0(REAL32)
    yy := 0.0(REAL32)
    limit := far.32
    n := most
    ASM
      :loop
      -- y := 2xy + b, stays on the stack
      LDLP x
      FPLDNLSN
      LDLP y
      FPLDNLMULSN
      FPDUP
      FPADD
      LDLP b
      FPLDNLADDSN
      -- x := xx - yy + a
      LDLP xx
      FPLDNLSN
      LDLP yy
      FPLDNLSN
      FPSUB
      LDLP a
      FPLDNLADDSN
      FPDUP
      LDLP x
      FPSTNLSN
      -- the squares
      FPDUP
      FPMUL
      FPDUP
      LDLP xx
      FPSTNLSN
      FPREV
      FPDUP
      LDLP y
      FPSTNLSN
      FPDUP
      FPMUL
      FPDUP
      LDLP yy
      FPSTNLSN
      -- far away?
      FPADD
      LDLP limit
      FPLDNLSN
      FPGT
      EQC 0
      CJ :out
      LDL n
      ADC -1
      STL n
      LDL n
      CJ :out
      J :loop
      :out
    left := n
    size := xx + yy
:
--}}}
