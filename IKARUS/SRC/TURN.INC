-- TURN.INC - transform of GEOMETRY.ASM
-- needs PROTOCOL.INC and MATHS.INC

VAL max IS points.max :
[max]INT px, py, pz :                -- points of a polygon
[steps.max][10]INT steps :           -- kind of turn, sines and cosines, distances

--{{{  PROC set.steps
PROC set.steps (VAL INT first, VAL []INT s)
  SEQ i = 0 FOR (SIZE s) / step.size
    VAL []INT from IS [s FROM i * step.size FOR step.size] :
    []INT step IS steps[first + i] :
    SEQ
      step[0] := from[0]
      SEQ k = 0 FOR 3
        SEQ
          step[1 + k] := sine (from[1 + k])
          step[4 + k] := cosine (from[1 + k])
          step[7 + k] := from[4 + k]
:
--}}}
--{{{  PROC do.step
PROC do.step (VAL []INT step, VAL INT size)
  -- turns and moves the points, always in the order x, z, y
  VAL kind IS step[0] :
  SEQ
    IF
      (kind /\ turn.x) = 0
        SKIP
      TRUE
        VAL s IS step[1] :
        VAL c IS step[4] :
        SEQ i = 0 FOR size
          INT y, z :
          SEQ
            y := py[i]
            z := pz[i]
            py[i] := part ((y * c) - (z * s))
            pz[i] := part ((y * s) + (z * c))
    IF
      (kind /\ turn.z) = 0
        SKIP
      TRUE
        VAL s IS step[3] :
        VAL c IS step[6] :
        SEQ i = 0 FOR size
          INT x, y :
          SEQ
            x := px[i]
            y := py[i]
            px[i] := part ((x * c) - (y * s))
            py[i] := part ((x * s) + (y * c))
    IF
      (kind /\ turn.y) = 0
        SKIP
      TRUE
        VAL s IS step[2] :
        VAL c IS step[5] :
        SEQ i = 0 FOR size
          INT x, z :
          SEQ
            x := px[i]
            z := pz[i]
            px[i] := part ((x * c) + (z * s))
            pz[i] := part ((z * c) - (x * s))
    SEQ i = 0 FOR size
      SEQ
        px[i] := px[i] + step[7]
        py[i] := py[i] + step[8]
        pz[i] := pz[i] + step[9]
:
--}}}
