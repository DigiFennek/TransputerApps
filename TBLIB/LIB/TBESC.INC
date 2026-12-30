-- TBESC.INC - the ESC key, the same in all programs
-- needs TBEXIT.INC, include that one first
--
--   ESC once              opens the menu and the program makes a pause. ESC again closes it
--   ESC five times        within five seconds: the program ends at once, whatever it is doing
--
-- The menu belongs to the program, here is only the second part. How to use it:
--
--   tb.exit.start ()      at the beginning, see TBEXIT.INC
--   tb.escape.start ()
--   tb.escape (key)       for every key that goes down: its scan code, #01 is ESC
--
-- The fifth time tb.escape calls tb.exit and does not come back. So nobody else is asked, maybe
-- nobody listens any more. It has to be called where nothing else uses fs and ts: a program
-- that sends packets without waiting collects all answers first, then it calls tb.escape.
-- If another process always uses them: tb.escape.count (key, fifth), and the program ends
-- itself. DOLPHIN does it.
-- Where a program waits for others, it should use an ALT with a clock and look at the
-- keyboard now and then. Only for processes with low priority.

--{{{  state
VAL tb.escape.times IS 5 :
VAL tb.escape.ticks IS 5 * 15625 :           -- five seconds
[tb.escape.times]INT tb.escape.at :          -- when it was pressed, the last one at the end
INT tb.escapes :                             -- how often in a row, at most tb.escape.times
--}}}
--{{{  PROC tb.escape.start
PROC tb.escape.start ()
  tb.escapes := 0
:
--}}}
--{{{  PROC tb.escape.count
PROC tb.escape.count (VAL INT key, BOOL fifth)
  -- only counts, for programs where another process uses fs and ts at the same time.
  -- fifth: leave now, stop that process and call tb.exit
  TIMER clock :
  INT now :
  SEQ
    fifth := FALSE
    IF
      key <> #01
        tb.escapes := 0
      TRUE
        SEQ
          SEQ i = 0 FOR tb.escape.times - 1
            tb.escape.at[i] := tb.escape.at[i + 1]
          clock ? now
          tb.escape.at[tb.escape.times - 1] := now
          IF
            tb.escapes < tb.escape.times
              tb.escapes := tb.escapes + 1
            TRUE
              SKIP
          fifth := (tb.escapes = tb.escape.times) AND ((now MINUS tb.escape.at[0]) <= tb.escape.ticks)
:
--}}}
--{{{  PROC tb.escape
PROC tb.escape (VAL INT key)
  TIMER clock :
  INT now :
  BOOL fifth :
  SEQ
    tb.escape.count (key, fifth)
    IF
      fifth
        SEQ
          tb.exit ()
          WHILE TRUE                         -- iserver has gone, nothing may follow
            SEQ
              clock ? now
              clock ? AFTER now PLUS 15625
      TRUE
        SKIP
:
--}}}
