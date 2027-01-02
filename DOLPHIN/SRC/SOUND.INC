-- SOUND.INC - music and noises, needs TBSOUND.INC, TBMIDI.INC, LEVEL.INC and switch.sound
-- The music is in DOLPHIN1.MID to DOLPHIN8.MID, one for each level
-- The program calls sound.tick with each picture, everything else follows the clock

--{{{  channels and instruments
-- the music has the channels 0 to 3
VAL splash IS 4 :
VAL voice  IS 5 :                    -- the dolphin
VAL chime  IS 6 :                    -- the shells and the gate
VAL alarm  IS 7 :                    -- not enough air
VAL i.alarm IS [#04, #18, #F5, #57, #00,  #02, #00, #F5, #57, #00,  #06] :
VAL i.chime IS [#02, #1E, #F1, #12, #00,  #01, #06, #F2, #13, #00,  #04] :
VAL i.voice IS [#22, #1C, #F4, #06, #00,  #21, #0E, #A5, #37, #00,  #04] :
--}}}
--{{{  state
BOOL sound :
INT tick.at :
[levels]INT music.file :
INT music.now :                           -- the level of the music that plays, -1: none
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
--{{{  PROC music.tick
PROC music.tick ()
  -- in the .MID files the chord is channel 1 to 3. The melody has seven channels: the more cores
  -- are awake, the more of them can be heard
  VAL bells IS [4, 5, 6, 7, 8, 9, 11] :
  SEQ
    IF
      silent OR (music.now = lev)
        SKIP
      TRUE
        SEQ
          music.now := lev
          tb.midi.start (music.file[lev], TRUE)
    SEQ i = 1 FOR 3
      tb.midi.mute (i, voices = 0)
    SEQ i = 0 FOR SIZE bells
      tb.midi.mute (bells[i], voices <= (4 * i))
    tb.midi.tick ()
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
          SEQ i = splash FOR 4
            tb.release (i)
      TRUE
        SKIP
    IF
      sound
        music.tick ()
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
    tb.midi.stop ()
    music.now := -1                       -- from the beginning
:
--}}}
--{{{  PROC start.sound
PROC start.sound ()
  VAL name IS "dolphin1.mid" :
  TIMER clock :
  BOOL ok :
  SEQ
    tb.sound.find (sound)
    switch.sound := FALSE
    tb.midi.voices (0, 4, FALSE)
    SEQ i = 0 FOR levels
      [SIZE name]BYTE file :
      SEQ
        file := name
        file[7] := BYTE ((INT '1') + i)
        tb.midi.load (file, music.file[i], ok)        -- not there: no music, only noises
    music.now := -1
    tb.instrument (alarm, i.alarm)
    tb.instrument (chime, i.chime)
    tb.instrument (splash, tb.hiss)
    tb.instrument (voice, i.voice)
    tb.sound.send ()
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
