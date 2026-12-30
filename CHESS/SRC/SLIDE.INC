-- SLIDE.INC - a piece slides over the board: schhhht, takes another one: plop, and gives check
-- needs TBSOUND.INC and PANEL.INC

VAL felt IS 0 :                      -- channels: the felt under the piece, the wood below
VAL wood IS 1 :
VAL stop IS 2 :
VAL pop  IS 3 :                      -- a piece is taken off the board
VAL bell IS 4 :                      -- check

-- the noise rises quickly, stays, and ends short
VAL i.felt IS [#21, #02, #F0, #00, #00,  #21, #18, #60, #0A, #00,  #0E] :
VAL i.wood IS [#2F, #0E, #F0, #00, #00,  #21, #21, #60, #0A, #00,  #0E] :
VAL i.stop IS [#01, #14, #F9, #F9, #00,  #01, #0C, #F8, #F8, #00,  #08] :
VAL i.plop IS [#21, #3F, #F0, #0F, #00,  #21, #0A, #F0, #0A, #00,  #00] :
VAL i.bell IS [#04, #1C, #F4, #F4, #00,  #01, #0A, #F4, #F5, #00,  #04] :

BOOL sound, sliding :                -- sliding: the piece is still on its way
INT began, last.change, long, pitch :
INT noise :                          -- what else can be heard, see PANEL.INC
INT arrived, plops, bells :          -- when the piece was there, what has been played since

--{{{  PROC start.slide
PROC start.slide ()
  SEQ
    tb.sound.find (sound)
    tb.instrument (felt, i.felt)
    tb.instrument (wood, i.wood)
    tb.instrument (stop, i.stop)
    tb.instrument (pop, i.plop)
    tb.instrument (bell, i.bell)
    tb.sound.send ()
    sliding := FALSE
    noise := 0
:
--}}}
--{{{  PROC arrive
PROC arrive ()
  -- the piece stands on its square
  TIMER clock :
  SEQ
    sliding := FALSE
    clock ? arrived
    plops := 0
    bells := 0
    tb.release (felt)
    tb.release (wood)
    tb.release (stop)
    tb.hertz (stop, 1700)
:
--}}}
--{{{  PROC slide
PROC slide (VAL INT what)
  -- what: see PANEL.INC. More than 7 squares: it is already there
  VAL squares IS what /\ noise.way :
  TIMER clock :
  IF
    NOT sound
      SKIP
    TRUE
      SEQ
        noise := what
        tb.release (pop)
        tb.release (bell)
        IF
          squares > 7
            arrive ()
          TRUE
            SEQ
              sliding := TRUE
              clock ? began
              last.change := began
              long := 3400 + (squares * 900)       -- 64 microseconds: 0.28 to 0.62 seconds
              pitch := 1500
              tb.release (felt)
              tb.release (wood)
              tb.release (stop)
              tb.hertz (felt, 9000)
              tb.hertz (wood, pitch)
        tb.sound.send ()
:
--}}}
--{{{  PROC slide.on
PROC slide.on ()
  -- call it often: what comes next?
  VAL plop.step IS 125 :             -- 8 milliseconds
  VAL plop.last IS 9 :
  TIMER clock :
  INT now :
  SEQ
    clock ? now
    IF
      sliding
        IF
          (now MINUS began) > long
            arrive ()
          (now MINUS last.change) > 600
            SEQ
              last.change := now
              pitch := pitch + 130
              tb.hertz (wood, pitch)
          TRUE
            SKIP
      noise = 0
        SKIP
      TRUE
        VAL time IS now MINUS arrived :
        SEQ
          --{{{  plop: a tone that quickly rises
          IF
            (noise /\ noise.takes) = 0
              SKIP
            time > (plop.step * plop.last)
              SEQ
                tb.release (pop)
                noise := noise /\ (~ noise.takes)
            time >= (plop.step * plops)
              SEQ
                plops := (time / plop.step) + 1
                tb.hertz (pop, 2400 + ((plops * plops) * 110))
            TRUE
              SKIP
          --}}}
          --{{{  check: two notes
          IF
            (noise /\ noise.check) = 0
              SKIP
            (bells = 0) AND (time > 3100)
              SEQ
                bells := 1
                tb.strike (bell, 81, 0)
            (bells = 1) AND (time > 5300)
              SEQ
                bells := 2
                tb.strike (bell, 86, 0)
            time > 15000
              SEQ
                tb.release (bell)
                noise := noise /\ (~ noise.check)
            TRUE
              SKIP
          --}}}
          IF
            (noise /\ (noise.takes \/ noise.check)) = 0
              noise := 0
            TRUE
              SKIP
    tb.sound.send ()
:
--}}}
--{{{  PROC slide.on.off
PROC slide.on.off ()
  SEQ
    sound := tb.card AND (NOT sound)
    sliding := FALSE
    noise := 0
    SEQ i = felt FOR 5
      tb.release (i)
    tb.sound.send ()
:
--}}}
