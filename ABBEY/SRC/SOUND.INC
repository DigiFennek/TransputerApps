-- SOUND.INC - music and noises, needs TBSOUND.INC and switch.sound
-- The program calls sound.tick with each picture, everything else follows the clock

--{{{  channels and instruments
VAL pad   IS 0 :                     -- 0, 1, 2: low voices far away
VAL voice IS 3 :                     -- sings the chant
VAL hiss  IS 4 :
VAL thump IS 5 :
VAL chime IS 6 :
VAL i.pad   IS [#21, #24, #41, #24, #00,  #21, #1A, #42, #24, #00,  #04] :
VAL i.voice IS [#21, #1E, #54, #26, #00,  #61, #14, #53, #26, #00,  #06] :
VAL i.thump IS [#01, #10, #F6, #F8, #00,  #00, #04, #F5, #F8, #00,  #06] :
VAL i.chime IS [#07, #22, #F2, #24, #00,  #02, #10, #F2, #24, #00,  #00] :
--}}}
--{{{  music: eight bars in D dorian, my own
VAL chords IS [[38, 50, 57], [38, 50, 57], [36, 48, 55], [38, 50, 57],
               [41, 53, 57], [43, 50, 59], [45, 52, 60], [38, 50, 57]] :
VAL chant  IS [[62, 0, 0, 65, 64, 0, 62, 0], [60, 0, 62, 0, 0, 0, 0, 0],
               [64, 0, 0, 67, 65, 0, 64, 0], [62, 0, 0, 0, 0, 0, 0, 0],
               [69, 0, 67, 0, 65, 0, 0, 67], [69, 0, 71, 0, 69, 0, 67, 0],
               [64, 0, 65, 64, 62, 0, 60, 0], [62, 0, 0, 0, 0, 0, 0, 0]] :
--}}}
--{{{  short melodies, 0: end
VAL m.start IS 0 :
VAL m.hurt  IS 1 :
VAL m.death IS 2 :
VAL m.exit  IS 3 :
VAL m.plate IS 4 :
VAL m.end   IS 5 :
VAL m.foe   IS 6 :
VAL m.clash IS 7 :
VAL m.won   IS 8 :
VAL tunes IS [[62, 69, 74, 0, 0, 0, 0, 0, 0], [58, 52, 0, 0, 0, 0, 0, 0, 0], [62, 61, 57, 53, 50, 0, 0, 0, 0],
              [62, 65, 69, 74, 72, 74, 77, 81, 0], [86, 90, 0, 0, 0, 0, 0, 0, 0],
              [50, 57, 62, 66, 69, 74, 78, 86, 0],
              [57, 58, 57, 0, 0, 0, 0, 0, 0], [98, 0, 0, 0, 0, 0, 0, 0, 0], [62, 69, 0, 0, 0, 0, 0, 0, 0]] :
--}}}
--{{{  state
BOOL sound :
INT tick.at, frame, step, bar :
INT hiss.level, hiss.pitch, hiss.fall :      -- level: 0 loud .. 63 silence
INT thump.note :                     -- to be played next, 0: nothing
INT tune, tune.at, tune.wait :       -- tune -1: none
--}}}

--{{{  PROC play.hiss
PROC play.hiss (VAL INT level, tenths, fall)
  IF
    level < hiss.level
      SEQ
        hiss.level := level
        hiss.pitch := tenths
        hiss.fall := fall
    TRUE
      SKIP
:
--}}}
--{{{  PROC play.tune
PROC play.tune (VAL INT number)
  SEQ
    tune := number
    tune.at := 0
    tune.wait := 0
:
--}}}
--{{{  PROC sound.tick
PROC sound.tick ()
  VAL tick IS 469 :                  -- 30 milliseconds
  VAL ticks.per.step IS 15 :
  TIMER clock :
  INT now :
  SEQ
    IF
      switch.sound
        SEQ
          switch.sound := FALSE
          sound := tb.card AND (NOT sound)
          SEQ i = 0 FOR 7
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
                      step = 0
                        SEQ i = 0 FOR 3
                          tb.strike (pad + i, chords[bar][i], i - 1)
                      TRUE
                        SKIP
                    IF
                      chant[bar][step] <> 0
                        tb.strike (voice, chant[bar][step], 0)
                      (bar = 1) OR ((bar = 3) OR (bar = 7))
                        IF
                          step = 4
                            tb.release (voice)
                          TRUE
                            SKIP
                      TRUE
                        SKIP
                    step := step + 1
                    IF
                      step = 8
                        SEQ
                          step := 0
                          bar := (bar + 1) \ (SIZE chords)
                      TRUE
                        SKIP
                TRUE
                  SKIP
              frame := (frame + 1) \ ticks.per.step
              --}}}
              --{{{  short melodies
              IF
                tune < 0
                  SKIP
                tune.wait > 0
                  tune.wait := tune.wait - 1
                tunes[tune][tune.at] = 0
                  SEQ
                    tb.release (chime)
                    tune := -1
                TRUE
                  SEQ
                    tb.strike (chime, tunes[tune][tune.at], 0)
                    tune.at := tune.at + 1
                    tune.wait := 3
              --}}}
              --{{{  thump
              IF
                thump.note > 0
                  SEQ
                    tb.strike (thump, thump.note, 0)
                    thump.note := 0
                TRUE
                  SKIP
              --}}}
              --{{{  hiss
              IF
                hiss.level < 63
                  SEQ
                    tb.level (hiss, hiss.level)
                    tb.hertz (hiss, hiss.pitch)
                    hiss.pitch := (hiss.pitch * 15) / 16
                    hiss.level := hiss.level + hiss.fall
                TRUE
                  SEQ
                    hiss.level := 63
                    tb.level (hiss, 63)
                    tb.release (hiss)
              --}}}
          TRUE
            SEQ
              hiss.level := 63
              thump.note := 0
              tune := -1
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
    tb.instrument (voice, i.voice)
    tb.instrument (hiss, tb.hiss)
    tb.instrument (thump, i.thump)
    tb.instrument (chime, i.chime)
    tb.sound.send ()
    frame := 0
    step := 0
    bar := 0
    hiss.level := 63
    hiss.pitch := 1000
    hiss.fall := 8
    thump.note := 0
    tune := -1
    tune.at := 0
    tune.wait := 0
    clock ? tick.at
:
--}}}
