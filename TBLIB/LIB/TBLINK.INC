-- TBLINK.INC - links 1 to 3 of the root while the network is explored
-- needs xlink.lib. The program must not use these links in another way

-- Each channel has its own name: in an array oc would only place pointers to the channels
CHAN OF ANY tb.out.1, tb.out.2, tb.out.3 :
PLACE tb.out.1 AT 1 :
PLACE tb.out.2 AT 2 :
PLACE tb.out.3 AT 3 :
CHAN OF ANY tb.in.1, tb.in.2, tb.in.3 :
PLACE tb.in.1 AT 5 :
PLACE tb.in.2 AT 6 :
PLACE tb.in.3 AT 7 :

VAL tb.answer IS #54420000 :         -- from the root: number 0, link

--{{{  PROC tb.send
PROC tb.send (VAL INT link, VAL []BYTE data, VAL INT ticks, BOOL ok)
  -- gives up after some time, then nobody is connected
  TIMER clock :
  INT now :
  BOOL aborted :
  SEQ
    clock ? now
    CASE link
      1
        OutputOrFail.t (tb.out.1, data, clock, now PLUS ticks, aborted)
      2
        OutputOrFail.t (tb.out.2, data, clock, now PLUS ticks, aborted)
      ELSE
        OutputOrFail.t (tb.out.3, data, clock, now PLUS ticks, aborted)
    ok := NOT aborted
:
--}}}
--{{{  PROC tb.wait
PROC tb.wait (VAL INT link, []BYTE data, VAL INT ticks, BOOL ok)
  -- waits for data from this link. A transputer that explores its links can ask on the
  -- others who is here
  TIMER clock :
  INT end :
  BOOL waiting :
  [14]BYTE question :
  SEQ
    clock ? end
    end := end PLUS ticks
    waiting := TRUE
    ok := FALSE
    WHILE waiting
      ALT
        (link = 1) & tb.in.1 ? data
          SEQ
            ok := TRUE
            waiting := FALSE
        (link = 2) & tb.in.2 ? data
          SEQ
            ok := TRUE
            waiting := FALSE
        (link = 3) & tb.in.3 ? data
          SEQ
            ok := TRUE
            waiting := FALSE
        (link <> 1) & tb.in.1 ? question
          VAL INT answer IS tb.answer \/ 1 :
          VAL [4]BYTE bytes RETYPES answer :
          tb.out.1 ! bytes
        (link <> 2) & tb.in.2 ? question
          VAL INT answer IS tb.answer \/ 2 :
          VAL [4]BYTE bytes RETYPES answer :
          tb.out.2 ! bytes
        (link <> 3) & tb.in.3 ? question
          VAL INT answer IS tb.answer \/ 3 :
          VAL [4]BYTE bytes RETYPES answer :
          tb.out.3 ! bytes
        clock ? AFTER end
          waiting := FALSE
:
--}}}
