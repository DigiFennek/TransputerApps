-- MUSIC.INC - the music and all noises of CHIPMAN
-- needs TBSOUND.INC and TBMIDI.INC. The program only calls music.tick now and then: it looks at
-- the clock. The music is in CHIPMAN.MID, its melody, instruments and drums come from ADLIB.OCC
-- by Stefan

VAL lead   IS 1 :                    -- channels in CHIPMAN.MID
VAL echo   IS 2 :
VAL bass   IS 3 :
VAL arp    IS 4 :
VAL drums  IS 10 :
VAL noise  IS 4 :                    -- this one on the card: the music has 0 to 3 and the drums

--{{{  what to play
VAL m.silence IS 0 :
VAL m.wait    IS 1 :                 -- bass and drums, while everybody waits
VAL m.play    IS 2 :
VAL m.fast    IS 3 :                 -- overclocked
VAL m.ring    IS 4 :                 -- only the arpeggio, while the first temple is built
INT mode :
INT song :                           -- CHIPMAN.MID, -1: it is not there
BOOL sound, switch.sound :           -- key M
--}}}
VAL i.noise IS [#22, #1A, #F1, #05, #01,  #21, #04, #F1, #07, #00,  #0A] :
--{{{  noises: one note after the other, 0: end
VAL longest.noise IS 20 :
VAL n.chew     IS 0 :                -- and 1, in turn
VAL n.quartz   IS 2 :
VAL n.crush    IS 3 :
VAL n.caught   IS 4 :
VAL n.complete IS 5 :
VAL n.over     IS 6 :
VAL noises IS
  [[64,71,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
   [71,64,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
   [69,73,76,81,85,88,93,88,93,0,0,0,0,0,0,0,0,0,0,0],
   [88,81,90,83,92,85,94,87,96,89,98,0,0,0,0,0,0,0,0,0],
   [81,79,80,77,78,75,76,73,74,70,71,67,68,63,64,58,59,52,45,0],
   [72,72,72,76,76,76,79,79,79,84,84,84,79,79,84,84,84,84,84,0],
   [69,69,69,69,68,68,68,68,67,67,67,67,66,66,66,66,57,57,45,0]] :
--}}}
--{{{  state
INT tick.at, count :
INT noise.now, noise.at :            -- noise.now: -1: none
INT chew :
--}}}

--{{{  PROC play.noise
PROC play.noise (VAL INT number)
  -- chewing must not interrupt anything else
  IF
    (number = n.chew) AND (noise.now > (n.chew + 1))
      SKIP
    number = n.chew
      SEQ
        noise.now := n.chew + chew
        noise.at := 0
        chew := 1 - chew
    TRUE
      SEQ
        noise.now := number
        noise.at := 0
:
--}}}
--{{{  PROC play.music
PROC play.music (VAL INT new)
  -- the melody begins when somebody plays, and then the song begins once more
  VAL alone IS new = m.ring :
  VAL waits IS alone OR (new = m.wait) :
  SEQ
    tb.midi.mute (lead, waits)
    tb.midi.mute (echo, waits)
    tb.midi.mute (bass, alone)
    tb.midi.mute (drums, alone)
    IF
      new = m.fast
        tb.midi.speed (134)
      TRUE
        tb.midi.speed (100)
    IF
      new = m.silence
        tb.midi.stop ()
      (mode = m.silence) OR ((mode = m.ring) OR ((mode = m.wait) AND (new = m.play)))
        tb.midi.start (song, TRUE)
      TRUE
        SKIP
    mode := new
:
--}}}
--{{{  PROC music.tick
PROC music.tick ()
  -- as much as the clock allows
  VAL tick      IS 469 :             -- 30 milliseconds, low priority
  TIMER clock :
  INT now :
  SEQ
    tb.midi.tick ()
    clock ? now
    IF
      (now MINUS tick.at) > (8 * tick)
        tick.at := now                       -- the program had something better to do
      TRUE
        SKIP
    WHILE NOT (tick.at AFTER now)
      SEQ
        tick.at := tick.at PLUS tick
        --{{{  noise
        IF
          noise.now < 0
            SKIP
          (noise.at = longest.noise) OR (noises[noise.now][noise.at] = 0)
            SEQ
              tb.release (noise)
              noise.now := -1
          noise.at = 0
            SEQ
              tb.strike (noise, noises[noise.now][0], 0)
              noise.at := 1
          TRUE
            SEQ
              tb.pitch (noise, noises[noise.now][noise.at], 0)
              noise.at := noise.at + 1
        --}}}
        --{{{  only the arpeggio: it opens and closes, and it has to be louder
        INT p :
        IF
          mode = m.ring
            SEQ
              count := count + 1
              p := (count / 4) \ 64
              IF
                p >= 32
                  p := 63 - p
                TRUE
                  SKIP
              tb.midi.control (arp, 7, 127)
              tb.midi.control (arp, 74, 60 + p)
          TRUE
            SKIP
        --}}}
:
--}}}
--{{{  PROC sound.on.off
PROC sound.on.off ()
  SEQ
    switch.sound := FALSE
    sound := tb.card AND (NOT sound)
    IF
      sound
        SKIP
      TRUE
        SEQ
          tb.midi.quiet ()
          tb.release (noise)
:
--}}}
--{{{  PROC start.sound
PROC start.sound ()
  BOOL found, ok :
  TIMER clock :
  SEQ
    tb.sound.find (found)
    sound := found
    mode := m.silence
    noise.now := -1
    chew := 0
    count := 0
    switch.sound := FALSE
    tb.midi.voices (0, 4, TRUE)
    tb.midi.load ("chipman.mid", song, ok)
    tb.instrument (noise, i.noise)
    play.music (m.ring)
    tb.sound.send ()
    clock ? tick.at
:
--}}}
