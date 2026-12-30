-- KERNEL.INC - the innermost loops, most of the time is spent here
--
-- In assembler, because the compiler lets the FPU wait: here the CPU calculates the next
-- addresses while the FPU still multiplies. The occam meaning is written above each one.
-- Needs the option /g of oc

--{{{  PROC multiply
PROC multiply (REAL32 sum, VAL [dim]REAL32 row, x)
  -- sum := (row[0] * x[0]) + (row[1] * x[1]) + ... + (row[63] * x[63])
  ASM
    LDL x
    LDL row
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 1
    LDL row
    LDNLP 1
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 2
    LDL row
    LDNLP 2
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 3
    LDL row
    LDNLP 3
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 4
    LDL row
    LDNLP 4
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 5
    LDL row
    LDNLP 5
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 6
    LDL row
    LDNLP 6
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 7
    LDL row
    LDNLP 7
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 8
    LDL row
    LDNLP 8
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 9
    LDL row
    LDNLP 9
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 10
    LDL row
    LDNLP 10
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 11
    LDL row
    LDNLP 11
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 12
    LDL row
    LDNLP 12
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 13
    LDL row
    LDNLP 13
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 14
    LDL row
    LDNLP 14
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 15
    LDL row
    LDNLP 15
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 16
    LDL row
    LDNLP 16
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 17
    LDL row
    LDNLP 17
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 18
    LDL row
    LDNLP 18
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 19
    LDL row
    LDNLP 19
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 20
    LDL row
    LDNLP 20
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 21
    LDL row
    LDNLP 21
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 22
    LDL row
    LDNLP 22
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 23
    LDL row
    LDNLP 23
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 24
    LDL row
    LDNLP 24
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 25
    LDL row
    LDNLP 25
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 26
    LDL row
    LDNLP 26
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 27
    LDL row
    LDNLP 27
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 28
    LDL row
    LDNLP 28
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 29
    LDL row
    LDNLP 29
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 30
    LDL row
    LDNLP 30
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 31
    LDL row
    LDNLP 31
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 32
    LDL row
    LDNLP 32
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 33
    LDL row
    LDNLP 33
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 34
    LDL row
    LDNLP 34
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 35
    LDL row
    LDNLP 35
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 36
    LDL row
    LDNLP 36
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 37
    LDL row
    LDNLP 37
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 38
    LDL row
    LDNLP 38
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 39
    LDL row
    LDNLP 39
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 40
    LDL row
    LDNLP 40
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 41
    LDL row
    LDNLP 41
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 42
    LDL row
    LDNLP 42
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 43
    LDL row
    LDNLP 43
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 44
    LDL row
    LDNLP 44
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 45
    LDL row
    LDNLP 45
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 46
    LDL row
    LDNLP 46
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 47
    LDL row
    LDNLP 47
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 48
    LDL row
    LDNLP 48
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 49
    LDL row
    LDNLP 49
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 50
    LDL row
    LDNLP 50
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 51
    LDL row
    LDNLP 51
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 52
    LDL row
    LDNLP 52
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 53
    LDL row
    LDNLP 53
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 54
    LDL row
    LDNLP 54
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 55
    LDL row
    LDNLP 55
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 56
    LDL row
    LDNLP 56
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 57
    LDL row
    LDNLP 57
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 58
    LDL row
    LDNLP 58
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 59
    LDL row
    LDNLP 59
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 60
    LDL row
    LDNLP 60
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 61
    LDL row
    LDNLP 61
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 62
    LDL row
    LDNLP 62
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    LDL x
    LDNLP 63
    LDL row
    LDNLP 63
    FPADD
    FPLDNLSN
    FPLDNLMULSN
    FPADD
    LDL sum
    FPSTNLSN
:
--}}}
--{{{  PROC add.part
PROC add.part ([dim]REAL32 out, VAL REAL32 factor, VAL [dim]REAL32 row)
  -- out[i] := out[i] + (factor * row[i])
  REAL32 f :
  SEQ
    f := factor
    ASM
      LDL row
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 1
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 1
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 2
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 2
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 3
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 3
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 4
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 4
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 5
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 5
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 6
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 6
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 7
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 7
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 8
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 8
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 9
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 9
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 10
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 10
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 11
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 11
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 12
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 12
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 13
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 13
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 14
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 14
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 15
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 15
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 16
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 16
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 17
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 17
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 18
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 18
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 19
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 19
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 20
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 20
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 21
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 21
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 22
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 22
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 23
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 23
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 24
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 24
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 25
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 25
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 26
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 26
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 27
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 27
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 28
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 28
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 29
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 29
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 30
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 30
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 31
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 31
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 32
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 32
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 33
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 33
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 34
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 34
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 35
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 35
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 36
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 36
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 37
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 37
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 38
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 38
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 39
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 39
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 40
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 40
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 41
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 41
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 42
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 42
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 43
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 43
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 44
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 44
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 45
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 45
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 46
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 46
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 47
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 47
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 48
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 48
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 49
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 49
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 50
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 50
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 51
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 51
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 52
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 52
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 53
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 53
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 54
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 54
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 55
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 55
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 56
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 56
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 57
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 57
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 58
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 58
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 59
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 59
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 60
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 60
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 61
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 61
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 62
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 62
      DUP
      FPLDNLADDSN
      LDL row
      LDNLP 63
      REV
      FPSTNLSN
      LDLP f
      FPLDNLSN
      FPLDNLMULSN
      LDL out
      LDNLP 63
      DUP
      FPLDNLADDSN
      FPSTNLSN
:
--}}}
--{{{  REAL32 FUNCTION power.e
VAL thirty.second IS [1.000000000(REAL32), 1.021897149(REAL32), 1.044273782(REAL32),
                  1.067140401(REAL32), 1.090507733(REAL32), 1.114386743(REAL32),
                  1.138788635(REAL32), 1.163724859(REAL32), 1.189207115(REAL32),
                  1.215247360(REAL32), 1.241857812(REAL32), 1.269050957(REAL32),
                  1.296839555(REAL32), 1.325236643(REAL32), 1.354255547(REAL32),
                  1.383909882(REAL32), 1.414213562(REAL32), 1.445180807(REAL32),
                  1.476826146(REAL32), 1.509164428(REAL32), 1.542210825(REAL32),
                  1.575980845(REAL32), 1.610490332(REAL32), 1.645755478(REAL32),
                  1.681792831(REAL32), 1.718619298(REAL32), 1.756252160(REAL32),
                  1.794709075(REAL32), 1.834008086(REAL32), 1.874167634(REAL32),
                  1.915206561(REAL32), 1.957144124(REAL32)] :
REAL32 FUNCTION power.e (VAL REAL32 x)
  -- e to the power of x, good to 6 digits: a power of two, a number from the table for the
  -- next five bits, and a small polynomial for the rest
  REAL32 result :
  VALOF
    IF
      x < (-80.0(REAL32))
        result := 0.0(REAL32)
      TRUE
        REAL32 y, f :
        INT n :
        SEQ
          IF
            x > 80.0(REAL32)
              y := 3693.0(REAL32)
            TRUE
              y := x * 46.1662413(REAL32)       -- 32 / ln 2
          n := INT ROUND y
          f := y - (REAL32 ROUND n)
          result := thirty.second[n /\ 31]
          result := result + ((result * f) * (0.0216608494(REAL32) + (f * 0.000234596199(REAL32))))
          INT bits RETYPES result :
          bits := bits + ((n >> 5) << 23)
    RESULT result
:
--}}}
--{{{  PROC look.back
PROC look.back ([look.size]REAL32 sum, VAL [dim]REAL32 query, VAL [dim]REAL32 past,
                VAL [32]REAL32 table)
  -- past: key and value of one position. The better a key fits to the query of a head,
  -- the more of its value is added: for each of the 8 heads
  --   w := power.e ((the 8 products of query and key) / root of 8)
  --   sum := sum + (w * value), 8 numbers
  -- table: thirty.second, see power.e, which does the same as the second part
  VAL REAL32 scale.v IS 16.3222310(REAL32) :      -- 32 / ln 2, divided by the root of 8
  REAL32 scale, low, c1, c2 :
  INT n, power, w :                               -- w is a REAL32
  SEQ
    scale := scale.v
    low := -3693.0(REAL32)                        -- less is zero, nearly
    c1 := 0.0216608494(REAL32)
    c2 := 0.000234596199(REAL32)
    ASM
      -- head 0: the fit w := query * key
      LDL past
      LDL query
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 1
      LDL query
      LDNLP 1
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 2
      LDL query
      LDNLP 2
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 3
      LDL query
      LDNLP 3
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 4
      LDL query
      LDNLP 4
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 5
      LDL query
      LDNLP 5
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 6
      LDL query
      LDNLP 6
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 7
      LDL query
      LDNLP 7
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDLP scale
      FPADD
      -- weight w := e to the power of w
      FPLDNLMULSN
      FPDUP
      LDLP low
      FPLDNLSN
      FPGT
      EQC 0
      CJ :fits0
      LDLP n
      FPSTNLSN
      LDLP low
      FPLDNLSN
      :fits0
      FPDUP
      FPINT
      FPDUP
      LDLP n
      FPSTNLI32
      FPSUB
      FPDUP
      LDLP c2
      FPLDNLMULSN
      LDL n
      LDC -32
      AND
      LDC 18
      SHL
      STL power
      LDLP c1
      FPLDNLADDSN
      LDL n
      LDC 31
      AND
      LDL table
      WSUB
      DUP
      FPMUL
      FPLDNLMULSN
      LDLP w
      REV
      FPLDNLADDSN
      FPSTNLSN
      LDL w
      LDL power
      SUM
      STL w
      -- sum := sum + (w * value), and all weights together
      LDL past
      LDNLP 32
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 33
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 1
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 34
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 2
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 35
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 3
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 36
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 4
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 37
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 5
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 38
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 6
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 39
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 7
      DUP
      FPLDNLADDSN
      FPSTNLSN
      LDL sum
      LDNLP 64
      DUP
      FPLDNLSN
      LDLP w
      FPLDNLADDSN
      FPSTNLSN
      -- head 1: the fit w := query * key
      LDL past
      LDL query
      LDNLP 8
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 1
      LDL query
      LDNLP 9
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 2
      LDL query
      LDNLP 10
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 3
      LDL query
      LDNLP 11
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 4
      LDL query
      LDNLP 12
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 5
      LDL query
      LDNLP 13
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 6
      LDL query
      LDNLP 14
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 7
      LDL query
      LDNLP 15
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDLP scale
      FPADD
      -- weight w := e to the power of w
      FPLDNLMULSN
      FPDUP
      LDLP low
      FPLDNLSN
      FPGT
      EQC 0
      CJ :fits1
      LDLP n
      FPSTNLSN
      LDLP low
      FPLDNLSN
      :fits1
      FPDUP
      FPINT
      FPDUP
      LDLP n
      FPSTNLI32
      FPSUB
      FPDUP
      LDLP c2
      FPLDNLMULSN
      LDL n
      LDC -32
      AND
      LDC 18
      SHL
      STL power
      LDLP c1
      FPLDNLADDSN
      LDL n
      LDC 31
      AND
      LDL table
      WSUB
      DUP
      FPMUL
      FPLDNLMULSN
      LDLP w
      REV
      FPLDNLADDSN
      FPSTNLSN
      LDL w
      LDL power
      SUM
      STL w
      -- sum := sum + (w * value), and all weights together
      LDL past
      LDNLP 32
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 8
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 33
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 9
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 34
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 10
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 35
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 11
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 36
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 12
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 37
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 13
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 38
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 14
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 39
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 15
      DUP
      FPLDNLADDSN
      FPSTNLSN
      LDL sum
      LDNLP 65
      DUP
      FPLDNLSN
      LDLP w
      FPLDNLADDSN
      FPSTNLSN
      -- head 2: the fit w := query * key
      LDL past
      LDNLP 8
      LDL query
      LDNLP 16
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 9
      LDL query
      LDNLP 17
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 10
      LDL query
      LDNLP 18
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 11
      LDL query
      LDNLP 19
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 12
      LDL query
      LDNLP 20
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 13
      LDL query
      LDNLP 21
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 14
      LDL query
      LDNLP 22
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 15
      LDL query
      LDNLP 23
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDLP scale
      FPADD
      -- weight w := e to the power of w
      FPLDNLMULSN
      FPDUP
      LDLP low
      FPLDNLSN
      FPGT
      EQC 0
      CJ :fits2
      LDLP n
      FPSTNLSN
      LDLP low
      FPLDNLSN
      :fits2
      FPDUP
      FPINT
      FPDUP
      LDLP n
      FPSTNLI32
      FPSUB
      FPDUP
      LDLP c2
      FPLDNLMULSN
      LDL n
      LDC -32
      AND
      LDC 18
      SHL
      STL power
      LDLP c1
      FPLDNLADDSN
      LDL n
      LDC 31
      AND
      LDL table
      WSUB
      DUP
      FPMUL
      FPLDNLMULSN
      LDLP w
      REV
      FPLDNLADDSN
      FPSTNLSN
      LDL w
      LDL power
      SUM
      STL w
      -- sum := sum + (w * value), and all weights together
      LDL past
      LDNLP 40
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 16
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 41
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 17
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 42
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 18
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 43
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 19
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 44
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 20
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 45
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 21
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 46
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 22
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 47
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 23
      DUP
      FPLDNLADDSN
      FPSTNLSN
      LDL sum
      LDNLP 66
      DUP
      FPLDNLSN
      LDLP w
      FPLDNLADDSN
      FPSTNLSN
      -- head 3: the fit w := query * key
      LDL past
      LDNLP 8
      LDL query
      LDNLP 24
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 9
      LDL query
      LDNLP 25
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 10
      LDL query
      LDNLP 26
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 11
      LDL query
      LDNLP 27
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 12
      LDL query
      LDNLP 28
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 13
      LDL query
      LDNLP 29
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 14
      LDL query
      LDNLP 30
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 15
      LDL query
      LDNLP 31
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDLP scale
      FPADD
      -- weight w := e to the power of w
      FPLDNLMULSN
      FPDUP
      LDLP low
      FPLDNLSN
      FPGT
      EQC 0
      CJ :fits3
      LDLP n
      FPSTNLSN
      LDLP low
      FPLDNLSN
      :fits3
      FPDUP
      FPINT
      FPDUP
      LDLP n
      FPSTNLI32
      FPSUB
      FPDUP
      LDLP c2
      FPLDNLMULSN
      LDL n
      LDC -32
      AND
      LDC 18
      SHL
      STL power
      LDLP c1
      FPLDNLADDSN
      LDL n
      LDC 31
      AND
      LDL table
      WSUB
      DUP
      FPMUL
      FPLDNLMULSN
      LDLP w
      REV
      FPLDNLADDSN
      FPSTNLSN
      LDL w
      LDL power
      SUM
      STL w
      -- sum := sum + (w * value), and all weights together
      LDL past
      LDNLP 40
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 24
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 41
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 25
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 42
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 26
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 43
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 27
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 44
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 28
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 45
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 29
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 46
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 30
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 47
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 31
      DUP
      FPLDNLADDSN
      FPSTNLSN
      LDL sum
      LDNLP 67
      DUP
      FPLDNLSN
      LDLP w
      FPLDNLADDSN
      FPSTNLSN
      -- head 4: the fit w := query * key
      LDL past
      LDNLP 16
      LDL query
      LDNLP 32
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 17
      LDL query
      LDNLP 33
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 18
      LDL query
      LDNLP 34
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 19
      LDL query
      LDNLP 35
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 20
      LDL query
      LDNLP 36
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 21
      LDL query
      LDNLP 37
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 22
      LDL query
      LDNLP 38
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 23
      LDL query
      LDNLP 39
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDLP scale
      FPADD
      -- weight w := e to the power of w
      FPLDNLMULSN
      FPDUP
      LDLP low
      FPLDNLSN
      FPGT
      EQC 0
      CJ :fits4
      LDLP n
      FPSTNLSN
      LDLP low
      FPLDNLSN
      :fits4
      FPDUP
      FPINT
      FPDUP
      LDLP n
      FPSTNLI32
      FPSUB
      FPDUP
      LDLP c2
      FPLDNLMULSN
      LDL n
      LDC -32
      AND
      LDC 18
      SHL
      STL power
      LDLP c1
      FPLDNLADDSN
      LDL n
      LDC 31
      AND
      LDL table
      WSUB
      DUP
      FPMUL
      FPLDNLMULSN
      LDLP w
      REV
      FPLDNLADDSN
      FPSTNLSN
      LDL w
      LDL power
      SUM
      STL w
      -- sum := sum + (w * value), and all weights together
      LDL past
      LDNLP 48
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 32
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 49
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 33
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 50
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 34
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 51
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 35
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 52
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 36
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 53
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 37
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 54
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 38
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 55
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 39
      DUP
      FPLDNLADDSN
      FPSTNLSN
      LDL sum
      LDNLP 68
      DUP
      FPLDNLSN
      LDLP w
      FPLDNLADDSN
      FPSTNLSN
      -- head 5: the fit w := query * key
      LDL past
      LDNLP 16
      LDL query
      LDNLP 40
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 17
      LDL query
      LDNLP 41
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 18
      LDL query
      LDNLP 42
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 19
      LDL query
      LDNLP 43
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 20
      LDL query
      LDNLP 44
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 21
      LDL query
      LDNLP 45
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 22
      LDL query
      LDNLP 46
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 23
      LDL query
      LDNLP 47
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDLP scale
      FPADD
      -- weight w := e to the power of w
      FPLDNLMULSN
      FPDUP
      LDLP low
      FPLDNLSN
      FPGT
      EQC 0
      CJ :fits5
      LDLP n
      FPSTNLSN
      LDLP low
      FPLDNLSN
      :fits5
      FPDUP
      FPINT
      FPDUP
      LDLP n
      FPSTNLI32
      FPSUB
      FPDUP
      LDLP c2
      FPLDNLMULSN
      LDL n
      LDC -32
      AND
      LDC 18
      SHL
      STL power
      LDLP c1
      FPLDNLADDSN
      LDL n
      LDC 31
      AND
      LDL table
      WSUB
      DUP
      FPMUL
      FPLDNLMULSN
      LDLP w
      REV
      FPLDNLADDSN
      FPSTNLSN
      LDL w
      LDL power
      SUM
      STL w
      -- sum := sum + (w * value), and all weights together
      LDL past
      LDNLP 48
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 40
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 49
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 41
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 50
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 42
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 51
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 43
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 52
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 44
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 53
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 45
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 54
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 46
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 55
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 47
      DUP
      FPLDNLADDSN
      FPSTNLSN
      LDL sum
      LDNLP 69
      DUP
      FPLDNLSN
      LDLP w
      FPLDNLADDSN
      FPSTNLSN
      -- head 6: the fit w := query * key
      LDL past
      LDNLP 24
      LDL query
      LDNLP 48
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 25
      LDL query
      LDNLP 49
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 26
      LDL query
      LDNLP 50
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 27
      LDL query
      LDNLP 51
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 28
      LDL query
      LDNLP 52
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 29
      LDL query
      LDNLP 53
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 30
      LDL query
      LDNLP 54
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 31
      LDL query
      LDNLP 55
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDLP scale
      FPADD
      -- weight w := e to the power of w
      FPLDNLMULSN
      FPDUP
      LDLP low
      FPLDNLSN
      FPGT
      EQC 0
      CJ :fits6
      LDLP n
      FPSTNLSN
      LDLP low
      FPLDNLSN
      :fits6
      FPDUP
      FPINT
      FPDUP
      LDLP n
      FPSTNLI32
      FPSUB
      FPDUP
      LDLP c2
      FPLDNLMULSN
      LDL n
      LDC -32
      AND
      LDC 18
      SHL
      STL power
      LDLP c1
      FPLDNLADDSN
      LDL n
      LDC 31
      AND
      LDL table
      WSUB
      DUP
      FPMUL
      FPLDNLMULSN
      LDLP w
      REV
      FPLDNLADDSN
      FPSTNLSN
      LDL w
      LDL power
      SUM
      STL w
      -- sum := sum + (w * value), and all weights together
      LDL past
      LDNLP 56
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 48
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 57
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 49
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 58
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 50
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 59
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 51
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 60
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 52
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 61
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 53
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 62
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 54
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 63
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 55
      DUP
      FPLDNLADDSN
      FPSTNLSN
      LDL sum
      LDNLP 70
      DUP
      FPLDNLSN
      LDLP w
      FPLDNLADDSN
      FPSTNLSN
      -- head 7: the fit w := query * key
      LDL past
      LDNLP 24
      LDL query
      LDNLP 56
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 25
      LDL query
      LDNLP 57
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 26
      LDL query
      LDNLP 58
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 27
      LDL query
      LDNLP 59
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 28
      LDL query
      LDNLP 60
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 29
      LDL query
      LDNLP 61
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 30
      LDL query
      LDNLP 62
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDL past
      LDNLP 31
      LDL query
      LDNLP 63
      FPADD
      FPLDNLSN
      FPLDNLMULSN
      LDLP scale
      FPADD
      -- weight w := e to the power of w
      FPLDNLMULSN
      FPDUP
      LDLP low
      FPLDNLSN
      FPGT
      EQC 0
      CJ :fits7
      LDLP n
      FPSTNLSN
      LDLP low
      FPLDNLSN
      :fits7
      FPDUP
      FPINT
      FPDUP
      LDLP n
      FPSTNLI32
      FPSUB
      FPDUP
      LDLP c2
      FPLDNLMULSN
      LDL n
      LDC -32
      AND
      LDC 18
      SHL
      STL power
      LDLP c1
      FPLDNLADDSN
      LDL n
      LDC 31
      AND
      LDL table
      WSUB
      DUP
      FPMUL
      FPLDNLMULSN
      LDLP w
      REV
      FPLDNLADDSN
      FPSTNLSN
      LDL w
      LDL power
      SUM
      STL w
      -- sum := sum + (w * value), and all weights together
      LDL past
      LDNLP 56
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 56
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 57
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 57
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 58
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 58
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 59
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 59
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 60
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 60
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 61
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 61
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 62
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 62
      DUP
      FPLDNLADDSN
      LDL past
      LDNLP 63
      REV
      FPSTNLSN
      LDLP w
      FPLDNLSN
      FPLDNLMULSN
      LDL sum
      LDNLP 63
      DUP
      FPLDNLADDSN
      FPSTNLSN
      LDL sum
      LDNLP 71
      DUP
      FPLDNLSN
      LDLP w
      FPLDNLADDSN
      FPSTNLSN
:
--}}}
