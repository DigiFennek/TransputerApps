-- ROOTKERN.INC - loops of the root, for one slice of 16 numbers each
-- In assembler for the same reason as in KERNEL.INC. The occam meaning is written above

--{{{  PROC scale.slice
PROC scale.slice ([slice]REAL32 to, VAL REAL32 factor, VAL [slice]REAL32 a, weight)
  -- to[i] := (factor * a[i]) * weight[i]
  REAL32 f :
  SEQ
    f := factor
    ASM
      LDL a
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      FPLDNLMULSN
      LDL a
      LDNLP 1
      LDL to
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 1
      FPLDNLMULSN
      LDL a
      LDNLP 2
      LDL to
      LDNLP 1
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 2
      FPLDNLMULSN
      LDL a
      LDNLP 3
      LDL to
      LDNLP 2
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 3
      FPLDNLMULSN
      LDL a
      LDNLP 4
      LDL to
      LDNLP 3
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 4
      FPLDNLMULSN
      LDL a
      LDNLP 5
      LDL to
      LDNLP 4
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 5
      FPLDNLMULSN
      LDL a
      LDNLP 6
      LDL to
      LDNLP 5
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 6
      FPLDNLMULSN
      LDL a
      LDNLP 7
      LDL to
      LDNLP 6
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 7
      FPLDNLMULSN
      LDL a
      LDNLP 8
      LDL to
      LDNLP 7
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 8
      FPLDNLMULSN
      LDL a
      LDNLP 9
      LDL to
      LDNLP 8
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 9
      FPLDNLMULSN
      LDL a
      LDNLP 10
      LDL to
      LDNLP 9
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 10
      FPLDNLMULSN
      LDL a
      LDNLP 11
      LDL to
      LDNLP 10
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 11
      FPLDNLMULSN
      LDL a
      LDNLP 12
      LDL to
      LDNLP 11
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 12
      FPLDNLMULSN
      LDL a
      LDNLP 13
      LDL to
      LDNLP 12
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 13
      FPLDNLMULSN
      LDL a
      LDNLP 14
      LDL to
      LDNLP 13
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 14
      FPLDNLMULSN
      LDL a
      LDNLP 15
      LDL to
      LDNLP 14
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL weight
      LDNLP 15
      FPLDNLMULSN
      LDL to
      LDNLP 15
      FPSTNLSN
:
--}}}
--{{{  PROC scale.head
PROC scale.head ([head]REAL32 to, VAL REAL32 factor, VAL [head]REAL32 a)
  -- to[i] := factor * a[i]
  REAL32 f :
  SEQ
    f := factor
    ASM
      LDL a
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL a
      LDNLP 1
      LDL to
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL a
      LDNLP 2
      LDL to
      LDNLP 1
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL a
      LDNLP 3
      LDL to
      LDNLP 2
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL a
      LDNLP 4
      LDL to
      LDNLP 3
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL a
      LDNLP 5
      LDL to
      LDNLP 4
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL a
      LDNLP 6
      LDL to
      LDNLP 5
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL a
      LDNLP 7
      LDL to
      LDNLP 6
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL to
      LDNLP 7
      FPSTNLSN
:
--}}}
--{{{  PROC turn
PROC turn ([slice]REAL32 n, VAL [4]REAL32 cos, sin)
  -- the position is a rotation of each pair of numbers: that is how the model knows
  -- how far away something is. For each pair a, b:
  --   a, b := (a * cos) - (b * sin), (a * sin) + (b * cos)
  REAL32 t :
  ASM
    LDL cos
    LDL n
    FPLDNLSN
    FPLDNLMULSN
    LDL sin
    LDL n
    LDNLP 1
    FPLDNLSN
    FPLDNLMULSN
    FPSUB
    LDLP t
    FPSTNLSN
    LDL sin
    LDL n
    FPLDNLSN
    FPLDNLMULSN
    LDL cos
    LDL n
    LDNLP 1
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL n
    LDNLP 1
    FPSTNLSN
    LDL t
    LDL n
    STNL 0
    LDL cos
    LDNLP 1
    LDL n
    LDNLP 2
    FPLDNLSN
    FPLDNLMULSN
    LDL sin
    LDNLP 1
    LDL n
    LDNLP 3
    FPLDNLSN
    FPLDNLMULSN
    FPSUB
    LDLP t
    FPSTNLSN
    LDL sin
    LDNLP 1
    LDL n
    LDNLP 2
    FPLDNLSN
    FPLDNLMULSN
    LDL cos
    LDNLP 1
    LDL n
    LDNLP 3
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL n
    LDNLP 3
    FPSTNLSN
    LDL t
    LDL n
    STNL 2
    LDL cos
    LDNLP 2
    LDL n
    LDNLP 4
    FPLDNLSN
    FPLDNLMULSN
    LDL sin
    LDNLP 2
    LDL n
    LDNLP 5
    FPLDNLSN
    FPLDNLMULSN
    FPSUB
    LDLP t
    FPSTNLSN
    LDL sin
    LDNLP 2
    LDL n
    LDNLP 4
    FPLDNLSN
    FPLDNLMULSN
    LDL cos
    LDNLP 2
    LDL n
    LDNLP 5
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL n
    LDNLP 5
    FPSTNLSN
    LDL t
    LDL n
    STNL 4
    LDL cos
    LDNLP 3
    LDL n
    LDNLP 6
    FPLDNLSN
    FPLDNLMULSN
    LDL sin
    LDNLP 3
    LDL n
    LDNLP 7
    FPLDNLSN
    FPLDNLMULSN
    FPSUB
    LDLP t
    FPSTNLSN
    LDL sin
    LDNLP 3
    LDL n
    LDNLP 6
    FPLDNLSN
    FPLDNLMULSN
    LDL cos
    LDNLP 3
    LDL n
    LDNLP 7
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL n
    LDNLP 7
    FPSTNLSN
    LDL t
    LDL n
    STNL 6
    LDL cos
    LDL n
    LDNLP 8
    FPLDNLSN
    FPLDNLMULSN
    LDL sin
    LDL n
    LDNLP 9
    FPLDNLSN
    FPLDNLMULSN
    FPSUB
    LDLP t
    FPSTNLSN
    LDL sin
    LDL n
    LDNLP 8
    FPLDNLSN
    FPLDNLMULSN
    LDL cos
    LDL n
    LDNLP 9
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL n
    LDNLP 9
    FPSTNLSN
    LDL t
    LDL n
    STNL 8
    LDL cos
    LDNLP 1
    LDL n
    LDNLP 10
    FPLDNLSN
    FPLDNLMULSN
    LDL sin
    LDNLP 1
    LDL n
    LDNLP 11
    FPLDNLSN
    FPLDNLMULSN
    FPSUB
    LDLP t
    FPSTNLSN
    LDL sin
    LDNLP 1
    LDL n
    LDNLP 10
    FPLDNLSN
    FPLDNLMULSN
    LDL cos
    LDNLP 1
    LDL n
    LDNLP 11
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL n
    LDNLP 11
    FPSTNLSN
    LDL t
    LDL n
    STNL 10
    LDL cos
    LDNLP 2
    LDL n
    LDNLP 12
    FPLDNLSN
    FPLDNLMULSN
    LDL sin
    LDNLP 2
    LDL n
    LDNLP 13
    FPLDNLSN
    FPLDNLMULSN
    FPSUB
    LDLP t
    FPSTNLSN
    LDL sin
    LDNLP 2
    LDL n
    LDNLP 12
    FPLDNLSN
    FPLDNLMULSN
    LDL cos
    LDNLP 2
    LDL n
    LDNLP 13
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL n
    LDNLP 13
    FPSTNLSN
    LDL t
    LDL n
    STNL 12
    LDL cos
    LDNLP 3
    LDL n
    LDNLP 14
    FPLDNLSN
    FPLDNLMULSN
    LDL sin
    LDNLP 3
    LDL n
    LDNLP 15
    FPLDNLSN
    FPLDNLMULSN
    FPSUB
    LDLP t
    FPSTNLSN
    LDL sin
    LDNLP 3
    LDL n
    LDNLP 14
    FPLDNLSN
    FPLDNLMULSN
    LDL cos
    LDNLP 3
    LDL n
    LDNLP 15
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL n
    LDNLP 15
    FPSTNLSN
    LDL t
    LDL n
    STNL 14
:
--}}}
