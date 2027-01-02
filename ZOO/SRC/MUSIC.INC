-- MUSIC.INC - a quiet tune for a walk in the zoo, it is in ZOO.MID
-- needs TBMIDI.INC, uses the channels 6 to 8 of the card
--
-- By day it is a walk: bass, a pluck between the steps and the melody. At night the same tune is
-- a lullaby, slow and without the pluck. ZOO.MID has both, and one of them is always mute.

BOOL music :
INT song :                           -- -1: ZOO.MID is not there

--{{{  PROC music.quiet
PROC music.quiet ()
  tb.midi.quiet ()
:
--}}}
--{{{  PROC music.start
PROC music.start ()
  -- from the first bar
  BOOL ok :
  SEQ
    tb.midi.voices (6, 3, FALSE)
    tb.midi.load ("zoo.mid", song, ok)
    tb.midi.start (song, TRUE)
:
--}}}
--{{{  PROC music.tick
PROC music.tick (VAL BOOL night)
  IF
    NOT music
      SKIP
    TRUE
      SEQ
        SEQ i = 1 FOR 3              -- tune, bass and pluck
          tb.midi.mute (i, night)
        SEQ i = 4 FOR 2              -- tune and bass for the night
          tb.midi.mute (i, NOT night)
        IF
          night
            tb.midi.speed (62)
          TRUE
            tb.midi.speed (100)
        tb.midi.tick ()
:
--}}}
