-- SOUND.INC - music and noises, needs TBSOUND.INC, TBMIDI.INC and switch.sound
-- The music is in ABBEY.MID: eight bars in D dorian, my own
-- The program calls sound.tick with each picture, everything else follows the clock

--{{{  channels and instruments
-- the music has the channels 0 to 3
VAL hiss  IS 4 :
VAL thump IS 5 :
VAL chime IS 6 :
VAL i.thump IS [#01, #10, #F6, #F8, #00,  #00, #04, #F5, #F8, #00,  #06] :
VAL i.chime IS [#07, #22, #F2, #24, #00,  #02, #10, #F2, #24, #00,  #00] :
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
INT tick.at, song :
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
  TIMER clock :
  INT now :
  SEQ
    IF
      switch.sound
        SEQ
          switch.sound := FALSE
          sound := tb.card AND (NOT sound)
          tb.midi.quiet ()
          SEQ i = hiss FOR 3
            tb.release (i)
      TRUE
        SKIP
    IF
      sound
        tb.midi.tick ()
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
  BOOL ok :
  SEQ
    tb.sound.find (sound)
    switch.sound := FALSE
    tb.midi.voices (0, 4, FALSE)
    tb.midi.load ("abbey.mid", song, ok)         -- not there: no music, only noises
    tb.midi.start (song, TRUE)
    tb.instrument (hiss, tb.hiss)
    tb.instrument (thump, i.thump)
    tb.instrument (chime, i.chime)
    tb.sound.send ()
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
