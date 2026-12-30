-- SOUND.INC - music and noises, needs TBSOUND.INC, LEVEL.INC and switch.sound
-- The program calls sound.tick with each picture, everything else follows the clock

--{{{  channels and instruments
VAL pad    IS 0 :                    -- 0, 1, 2: a chord that swells slowly
VAL bell   IS 3 :
VAL splash IS 4 :
VAL voice  IS 5 :                    -- the dolphin
VAL chime  IS 6 :                    -- the shells and the gate
VAL alarm  IS 7 :                    -- not enough air
VAL i.alarm IS [#04, #18, #F5, #57, #00,  #02, #00, #F5, #57, #00,  #06] :
VAL i.pad   IS [#21, #23, #31, #24, #00,  #61, #16, #32, #23, #00,  #06] :
VAL i.bell  IS [#07, #26, #F2, #24, #00,  #22, #14, #F2, #24, #00,  #00] :
VAL i.chime IS [#02, #1E, #F1, #12, #00,  #01, #06, #F2, #13, #00,  #04] :
VAL i.voice IS [#22, #1C, #F4, #06, #00,  #21, #0E, #A5, #37, #00,  #04] :
--}}}
--{{{  state
BOOL sound :
INT tick.at, frame, step, bar :
INT splash.level, splash.pitch :     -- level: 0 loud .. 63 silence
INT call.now, call.number :          -- place in the call of the dolphin, -1: none
VAL calls IS [[96, 99, 103, 106, 108, 106, 101, 0, 101, 105, 109, 111, 0],
              [112, 108, 103, 97, 0, 0, 112, 108, 103, 97, 0, 0, 0],
              [92, 88, 85, 81, 78, 76, 74, 73, 0, 0, 0, 0, 0],
              [100, 100, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0]] :
VAL call.leap  IS 0 :
VAL call.sonar IS 1 :
VAL call.hurt  IS 2 :
VAL call.air   IS 3 :
INT chime.note :                     -- to be played next, 0: nothing
INT alarm.now :                      -- three short notes, -1: none
BOOL silent :                        -- no music
INT voices :                         -- 0 .. 28: how much of the melody can be heard
--}}}

--{{{  PROC play.splash
PROC play.splash (VAL INT level, tenths)
  -- level: how loud, 0 is the loudest
  IF
    level < splash.level
      SEQ
        splash.level := level
        splash.pitch := tenths
    TRUE
      SKIP
:
--}}}
--{{{  PROC play.call
PROC play.call (VAL INT number)
  SEQ
    call.now := 0
    call.number := number
:
--}}}
--{{{  PROC sound.tick
PROC sound.tick ()
  VAL tick IS 469 :                  -- 30 milliseconds
  VAL ticks.per.step IS 13 :
  TIMER clock :
  INT now :
  SEQ
    IF
      switch.sound
        SEQ
          switch.sound := FALSE
          sound := tb.card AND (NOT sound)
          SEQ i = 0 FOR 8
            tb.release (i)
      TRUE
        SKIP
    clock ? now
    IF
      (now MINUS tick.at) > (8 * tick)
        tick.at := now
      TRUE
        SKIP
    WHILE NOT (tick.at AFTER now)
      SEQ
        tick.at := tick.at PLUS tick
        IF
          sound
            SEQ
              --{{{  music
              IF
                frame = 0
                  SEQ
                    IF
                      silent
                        SKIP
                      voices = 0
                        SEQ i = 0 FOR 3      -- the chord of the level before must not go on
                          tb.release (pad + i)
                      step = 0
                        SEQ i = 0 FOR 3
                          tb.strike (pad + i, chords[lev][bar][i], i - 1)
                      TRUE
                        SKIP
                    IF
                      ((bells[lev][bar][step] <> 0) AND (NOT silent)) AND (((((bar * 8) + step) * 11) \ 28) < voices)
                        tb.strike (bell, bells[lev][bar][step], 0)
                      TRUE
                        SKIP
                    step := step + 1
                    IF
                      step = 8
                        SEQ
                          step := 0
                          bar := (bar + 1) \ (SIZE chords[0])
                      TRUE
                        SKIP
                TRUE
                  SKIP
              frame := (frame + 1) \ ticks.per.step
              --}}}
              --{{{  chime
              IF
                chime.note > 0
                  SEQ
                    tb.strike (chime, chime.note, 0)
                    chime.note := 0
                TRUE
                  SKIP
              --}}}
              --{{{  not enough air
              IF
                alarm.now < 0
                  SKIP
                TRUE
                  SEQ
                    CASE alarm.now
                      0, 4
                        tb.strike (alarm, 81, 0)
                      8
                        tb.strike (alarm, 88, 0)
                      14
                        tb.release (alarm)
                      ELSE
                        SKIP
                    alarm.now := alarm.now + 1
                    IF
                      alarm.now > 14
                        alarm.now := -1
                      TRUE
                        SKIP
              --}}}
              --{{{  splash
              IF
                splash.level < 63
                  SEQ
                    tb.level (splash, splash.level)
                    tb.hertz (splash, splash.pitch)
                    splash.pitch := (splash.pitch * 15) / 16
                    splash.level := (splash.level + 1) + (splash.level / 12)
                TRUE
                  SEQ
                    splash.level := 63
                    tb.level (splash, 63)
                    tb.release (splash)
              --}}}
              --{{{  the call
              IF
                call.now < 0
                  SKIP
                TRUE
                  SEQ
                    IF
                      calls[call.number][call.now] = 0
                        tb.release (voice)
                      TRUE
                        tb.pitch (voice, calls[call.number][call.now], 0)
                    call.now := call.now + 1
                    IF
                      call.now = (SIZE calls[0])
                        call.now := -1
                      TRUE
                        SKIP
              --}}}
          TRUE
            SEQ
              splash.level := 63
              call.now := -1
              alarm.now := -1
:
--}}}
--{{{  PROC be.silent
PROC be.silent (VAL BOOL yes)
  SEQ
    silent := yes
    IF
      yes
        SEQ
          tb.release (pad)
          tb.release (pad + 1)
          tb.release (pad + 2)
      TRUE
        SEQ
          frame := 0
          step := 0
          bar := 0
:
--}}}
--{{{  PROC start.sound
PROC start.sound ()
  TIMER clock :
  SEQ
    tb.sound.find (sound)
    switch.sound := FALSE
    SEQ i = 0 FOR 3
      tb.instrument (pad + i, i.pad)
    tb.instrument (bell, i.bell)
    tb.instrument (alarm, i.alarm)
    tb.instrument (chime, i.chime)
    tb.instrument (splash, tb.hiss)
    tb.instrument (voice, i.voice)
    tb.sound.send ()
    frame := 0
    step := 0
    bar := 0
    splash.level := 63
    splash.pitch := 0
    call.now := -1
    alarm.now := -1
    call.number := 0
    chime.note := 0
    silent := FALSE
    voices := 28
    clock ? tick.at
:
--}}}
