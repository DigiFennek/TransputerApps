-- ENGINE.INC - the engine of the plane, and the wind around it
-- needs GRAPHICS.INC and TBSOUND.INC

VAL motor IS 0 :                     -- channels
VAL prop  IS 1 :
VAL air   IS 2 :
VAL bang  IS 3 :
VAL boom  IS 4 :

-- each overtone is weaker than the one before, so none of them whistles
VAL i.motor IS [#21, #22, #F0, #04, #00,  #21, #3F, #F0, #04, #00,  #0E] :
VAL i.prop  IS [#21, #20, #F0, #04, #00,  #21, #3F, #F0, #04, #00,  #0E] :
VAL i.bang  IS [#21, #00, #F0, #00, #00,  #01, #04, #F3, #F3, #00,  #0E] :
VAL i.boom  IS [#01, #0C, #F4, #F4, #00,  #00, #00, #F3, #F3, #00,  #0C] :

BOOL sound, broken, quiet :
INT turns, shake :                   -- turns: of the engine, slowly follows the lever

--{{{  PROC start.engine
PROC start.engine ()
  SEQ
    tb.sound.find (sound)
    tb.instrument (motor, i.motor)
    tb.instrument (prop, i.prop)
    tb.instrument (air, tb.hiss)
    tb.instrument (bang, i.bang)
    tb.instrument (boom, i.boom)
    tb.sound.send ()
    turns := 0
    shake := 0
    broken := FALSE
    quiet := FALSE
:
--}}}
--{{{  PROC engine
PROC engine (VAL [n.sounds]INT hear)
  -- once for each picture, a few registers each time
  INT to :
  SEQ
    IF
      NOT sound
        SKIP
      hear[s.menu] <> 0
        --{{{  the menu is open
        IF
          quiet
            SKIP
          TRUE
            SEQ
              quiet := TRUE
              SEQ i = motor FOR 5
                tb.release (i)
        --}}}
      hear[s.crashed] <> 0
        --{{{  the end
        IF
          broken
            SKIP
          TRUE
            SEQ
              broken := TRUE
              turns := 0
              SEQ i = motor FOR 3
                tb.release (i)
              tb.release (bang)
              tb.release (boom)
              tb.hertz (bang, 3000)
              tb.hertz (boom, 550)
        --}}}
      TRUE
        SEQ
          broken := FALSE
          quiet := FALSE
          -- in a dive the wind turns the propeller faster
          to := (260 + (hear[s.power] * 5)) + (hear[s.speed] * 2)     -- 1/10 Hz
          IF
            turns < to
              turns := turns + (((to - turns) + 7) / 8)
            TRUE
              turns := turns - (((turns - to) + 7) / 8)
          shake := shake + 1
          IF
            (shake /\ 1) = 0
              SEQ
                -- an engine never runs quite evenly
                tb.hertz (motor, turns + ((shake >> 1) /\ 3))
                tb.hertz (prop, turns + (4 + (turns / 128)))      -- nearly the same: they beat
            (shake /\ 2) = 0
              SEQ
                tb.opl (#40, #22 - (hear[s.power] / 25))     -- under load it growls
                tb.level (motor, 18 - (hear[s.power] / 10))
                tb.level (prop, 34 - (hear[s.power] / 7))
            TRUE
              SEQ
                tb.level (air, 48 - (hear[s.speed] / 5))
                tb.hertz (air, 6000)
    tb.sound.some (6)
:
--}}}
--{{{  PROC engine.on.off
PROC engine.on.off ()
  SEQ
    sound := tb.card AND (NOT sound)
    IF
      sound
        SKIP
      TRUE
        SEQ i = motor FOR 5
          tb.release (i)
:
--}}}
