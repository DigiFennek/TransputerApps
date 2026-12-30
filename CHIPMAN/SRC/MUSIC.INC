-- MUSIC.INC - the music and all noises of CHIPMAN
-- needs TBSOUND.INC. The program only calls music.tick now and then: it looks at the clock.
-- Melody, instruments and drums come from ADLIB.OCC by Stefan

VAL lead   IS 0 :                    -- channels
VAL echo   IS 1 :
VAL bass   IS 2 :
VAL arp    IS 3 :
VAL noise  IS 4 :

--{{{  what to play
VAL m.silence IS 0 :
VAL m.wait    IS 1 :                 -- bass and drums, while everybody waits
VAL m.play    IS 2 :
VAL m.fast    IS 3 :                 -- overclocked
VAL m.ring    IS 4 :                 -- only the arpeggio, while the first temple is built
INT mode :
BOOL sound, switch.sound :           -- key M
--}}}
--{{{  instruments
VAL i.lead IS [#61, #17, #A3, #35, #01,  #61, #08, #F4, #26, #00,  #08] :
VAL i.echo IS [#61, #1C, #A3, #35, #01,  #61, #18, #F4, #26, #00,  #08] :
VAL i.bass IS [#21, #12, #F4, #55, #00,  #21, #08, #F5, #48, #00,  #0A] :
VAL i.arp  IS [#22, #28, #F1, #14, #00,  #21, #14, #F1, #15, #00,  #0C] :
VAL i.noise IS [#22, #1A, #F1, #05, #01,  #21, #04, #F1, #07, #00,  #0A] :
--}}}
--{{{  song: 8 bars of 16 steps, from ADLIB.OCC
VAL bars IS 8 :
VAL chords IS                        -- three notes for the arpeggio, one for the bass
  [[69,72,76,45],              -- Am
   [69,72,77,41],              -- F
   [67,72,76,48],              -- C
   [67,71,74,43],              -- G
   [69,72,76,45],              -- Am
   [69,72,77,41],              -- F
   [69,74,77,38],              -- Dm
   [68,71,76,40]] :             -- E
VAL melody IS                        -- 0: the note goes on
  [[76,0,0,72, 0,0,74,0, 76,0,0,0, 69,0,71,0],
   [72,0,0,0, 77,0,76,0, 74,0,72,0, 0,0,69,0],
   [76,0,0,79, 0,0,76,0, 72,0,0,0, 74,0,76,0],
   [74,0,0,0, 0,0,71,0, 67,0,0,0, 69,0,71,0],
   [72,0,0,76, 0,0,81,0, 81,0,79,0, 76,0,72,0],
   [77,0,0,0, 76,0,74,0, 72,0,0,0, 69,0,72,0],
   [74,0,0,77, 0,0,81,0, 79,0,77,0, 76,0,74,0],
   [76,0,0,0, 0,0,0,0, 71,0,74,0, 76,0,80,0]] :
VAL bass.line IS [0,-1,-1,0, -1,-1,12,-1, 0,-1,-1,0, -1,12,-1,7] :  -- -1: goes on
VAL beat IS [#11,0,#01,0, #09,0,#01,#10, #01,0,#11,0, #09,0,#01,#01] :
VAL fill IS [#11,0,#01,0, #09,0,#01,#10, #08,#08,#04,#04, #0C,#04,#0C,#18] :
--}}}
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
INT tick.at, frame, step, bar, chord, count :
[3]INT delay :                       -- the echo plays the melody three steps later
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
  SEQ
    IF
      (new = m.silence) OR ((new = m.wait) AND (mode <> m.wait))
        SEQ
          SEQ i = lead FOR 4
            tb.release (i)
          SEQ i = 0 FOR SIZE delay
            delay[i] := 0
      TRUE
        SKIP
    IF
      (mode = m.silence) OR ((mode = m.ring) OR ((mode = m.wait) AND (new = m.play)))
        SEQ                                  -- from the beginning
          frame := 0
          step := 0
          bar := 0
      TRUE
        SKIP
    mode := new
:
--}}}
--{{{  PROC music.step
PROC music.step ()
  -- a sixteenth
  INT note :
  SEQ
    chord := bar
    --{{{  the arpeggio opens and closes
    INT p :
    IF
      mode = m.ring
        SEQ
          p := (count / 4) \ 64
          IF
            p >= 32
              p := 63 - p
            TRUE
              SKIP
          tb.opl (#48, #2C - p)
          tb.level (arp, #08)                -- alone it has to be louder
      TRUE
        SEQ
          tb.opl (#48, i.arp[1])
          tb.level (arp, i.arp[6])
    --}}}
    --{{{  melody and echo
    note := 0
    IF
      (mode = m.wait) OR (mode = m.ring)
        SKIP
      TRUE
        note := melody[bar][step]
    IF
      note <> 0
        tb.strike (lead, note, 0)
      TRUE
        SKIP
    IF
      delay[2] <> 0
        tb.strike (echo, delay[2], 1)
      TRUE
        SKIP
    delay[2] := delay[1]
    delay[1] := delay[0]
    delay[0] := note
    --}}}
    IF
      (mode <> m.ring) AND (bass.line[step] >= 0)
        tb.strike (bass, chords[chord][3] + bass.line[step], 0)
      TRUE
        SKIP
    IF
      mode = m.ring
        SKIP
      (mode <> m.wait) AND ((bar \ 4) = 3)
        tb.drums (fill[step])
      TRUE
        tb.drums (beat[step])
    step := step + 1
    IF
      step = 16
        SEQ
          step := 0
          bar := (bar + 1) \ bars
      TRUE
        SKIP
:
--}}}
--{{{  PROC music.tick
PROC music.tick ()
  -- as many steps as the clock allows
  VAL tick      IS 469 :             -- 30 milliseconds, low priority
  VAL tick.fast IS 350 :
  TIMER clock :
  INT now :
  SEQ
    clock ? now
    IF
      (now MINUS tick.at) > (8 * tick)
        tick.at := now                       -- the program had something better to do
      TRUE
        SKIP
    WHILE NOT (tick.at AFTER now)
      SEQ
        IF
          mode = m.fast
            tick.at := tick.at PLUS tick.fast
          TRUE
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
        IF
          mode = m.silence
            SKIP
          TRUE
            SEQ
              IF
                frame = 0
                  music.step ()
                TRUE
                  SKIP
              tb.pitch (arp, chords[chord][count \ 3], 0)
              count := count + 1
              frame := (frame + 1) \ 4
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
        SEQ i = lead FOR 5
          tb.release (i)
:
--}}}
--{{{  PROC start.sound
PROC start.sound ()
  BOOL found :
  TIMER clock :
  SEQ
    tb.sound.find (found)
    sound := found
    mode := m.ring
    noise.now := -1
    chew := 0
    count := 0
    frame := 0
    step := 0
    bar := 0
    chord := 0
    switch.sound := FALSE
    SEQ i = 0 FOR SIZE delay
      delay[i] := 0
    tb.instrument (lead, i.lead)
    tb.instrument (echo, i.echo)
    tb.instrument (bass, i.bass)
    tb.instrument (arp, i.arp)
    tb.instrument (noise, i.noise)
    tb.drum.set ()
    tb.sound.send ()
    clock ? tick.at
:
--}}}
