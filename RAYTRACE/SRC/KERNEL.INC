-- KERNEL.INC - the two questions that are asked most often: which ball does a ray hit, and
-- is a point in the shadow? Needs PROTOCOL.INC and COLOURS.INC and the option /g of oc
--
-- A ray begins at P and has the direction d, both squares and dots are of vectors:
--
--   q := C . d - P . d                   how far to the point that is next to the middle C
--   e := (C . C - r * r) + P . P - 2 (C . P)      from P to the edge, squared
--   it hits if q > 0 and q * q > e, the distance is q - SQRT (q * q - e)
--
-- What depends only on the ball is calculated once for each picture.

--{{{  ball for the kernel: REAL32
VAL k.middle IS 0 :                  -- x y z
VAL k.edge   IS 3 :                  -- square of the middle - square of the radius
VAL k.sun    IS 4 :                  -- middle . direction of the sun
VAL k.spare  IS 5 :                  -- 5 .. 7
VAL k.size   IS 8 :
VAL k.words  IS max.balls * k.size :
--}}}

--{{{  PROC in.shadow
PROC in.shadow (VAL [k.words]REAL32 list, VAL REAL32 x, y, z, VAL INT number, this, BOOL dark)
  -- is there a ball between this point and the sun? this: a ball that does not count, or -1
  REAL32 back, square, x2, y2, z2 :
  INT p, left, skip, found :
  SEQ
    back := -(((x * sun.x) + (y * sun.y)) + (z * sun.z))
    square := ((x * x) + (y * y)) + (z * z)
    x2 := -(x + x)
    y2 := -(y + y)
    z2 := -(z + z)
    left := number
    skip := number - this
    found := 0
    ASM
      LDL list
      STL p
      :loop
      LDL left
      CJ :out
      -- q
      LDL p
      LDNLP 4
      FPLDNLSN
      LDLP back
      FPLDNLADDSN
      FPDUP
      FPLDZEROSN
      FPGT
      CJ :next
      -- e
      FPDUP
      FPMUL
      LDL p
      FPLDNLSN
      LDLP x2
      FPLDNLMULSN
      LDL p
      LDNLP 1
      FPLDNLSN
      LDLP y2
      FPLDNLMULSN
      FPADD
      LDL p
      LDNLP 2
      FPLDNLSN
      LDLP z2
      FPLDNLMULSN
      FPADD
      LDL p
      LDNLP 3
      FPLDNLADDSN
      LDLP square
      FPLDNLADDSN
      FPGT
      CJ :next
      LDL left
      LDL skip
      DIFF
      CJ :next
      LDC 1
      STL found
      J :out
      :next
      LDL p
      LDNLP 8
      STL p
      LDL left
      ADC -1
      STL left
      J :loop
      :out
    dark := found <> 0
:
--}}}
--{{{  PROC next.ball
PROC next.ball (VAL [k.words]REAL32 list, VAL REAL32 x, y, z, dx, dy, dz, VAL INT number, this,
                INT which, REAL32 distance)
  -- the first ball on this ray, -1: none. this: the one where the ray begins
  REAL32 back, square, x2, y2, z2, q, e :
  INT p, left :
  SEQ
    back := -(((x * dx) + (y * dy)) + (z * dz))
    square := ((x * x) + (y * y)) + (z * z)
    x2 := -(x + x)
    y2 := -(y + y)
    z2 := -(z + z)
    which := -1
    distance := 1.0E+6(REAL32)
    left := number
    ASM
      LDL list
      STL p
    WHILE left > 0
      SEQ
        ASM
          :loop
          -- q
          LDL p
          FPLDNLSN
          LDLP dx
          FPLDNLMULSN
          LDL p
          LDNLP 1
          FPLDNLSN
          LDLP dy
          FPLDNLMULSN
          FPADD
          LDL p
          LDNLP 2
          FPLDNLSN
          LDLP dz
          FPLDNLMULSN
          FPADD
          LDLP back
          FPLDNLADDSN
          FPDUP
          LDLP q
          FPSTNLSN
          FPDUP
          FPLDZEROSN
          FPGT
          CJ :next
          -- q * q - e
          FPDUP
          FPMUL
          LDL p
          FPLDNLSN
          LDLP x2
          FPLDNLMULSN
          LDL p
          LDNLP 1
          FPLDNLSN
          LDLP y2
          FPLDNLMULSN
          FPADD
          LDL p
          LDNLP 2
          FPLDNLSN
          LDLP z2
          FPLDNLMULSN
          FPADD
          LDL p
          LDNLP 3
          FPLDNLADDSN
          LDLP square
          FPLDNLADDSN
          FPSUB
          FPDUP
          LDLP e
          FPSTNLSN
          FPLDZEROSN
          FPGT
          CJ :next
          J :out
          :next
          LDL p
          LDNLP 8
          STL p
          LDL left
          ADC -1
          STL left
          LDL left
          CJ :out
          J :loop
          :out
        IF
          left > 0
            SEQ
              q := q - (SQRT (e))
              IF
                (q < distance) AND ((q > 0.001(REAL32)) AND ((number - left) <> this))
                  SEQ
                    distance := q
                    which := number - left
                TRUE
                  SKIP
              left := left - 1
              ASM
                LDL p
                LDNLP 8
                STL p
          TRUE
            SKIP
:
--}}}
