-- MUSIC.INC - a quiet tune for a walk in the zoo. Needs TBSOUND.INC, uses the channels 6 to 8
--
-- One tune with 24 bars, eight eighths each. By day it is a walk: bass, a pluck between the
-- steps and the melody. At night the same tune is a lullaby, slow and without the pluck.

--{{{  channels and instruments
VAL m.bass   IS 6 :
VAL m.pluck  IS 7 :
VAL m.tune   IS 8 :
-- the 7th number is how quiet it is: 0 loud .. 63 nothing, 8 more are half as loud
VAL i.bass   IS [#01, #1A, #F4, #55, #00,  #01, 25, #F4, #56, #00,  #04] :
VAL i.pluck  IS [#02, #22, #F8, #88, #00,  #01, 32, #F7, #77, #00,  #00] :
VAL i.wood   IS [#04, #26, #F7, #77, #00,  #01, 26, #F5, #55, #00,  #00] :
VAL i.flute  IS [#21, #24, #94, #26, #00,  #21, 31, #83, #27, #00,  #00] :
VAL i.night  IS [#07, #30, #F4, #44, #00,  #01, 31, #F3, #33, #00,  #00] :
VAL i.sleep  IS [#01, #20, #F3, #44, #00,  #01, 29, #F3, #44, #00,  #02] :
--}}}
--{{{  the tune
VAL bars IS 8 :                      -- of each part
VAL eighths IS 8 :
VAL parts IS [0, 1, 2, 1, 3] :       -- 3: nobody sings
-- chord of each bar: two notes for the bass, two for the pluck
VAL chord.c IS 0 :
VAL chord.a IS 1 :
VAL chord.f IS 2 :
VAL chord.g IS 3 :
VAL chord.d IS 4 :
VAL chord.e IS 5 :                   -- D with an F sharp, it wants to go to G
VAL chords IS [[48, 43, 64, 67], [45, 40, 60, 64], [41, 48, 60, 65], [43, 50, 59, 65],
               [50, 45, 62, 65], [50, 45, 60, 66]] :
VAL plan IS [[chord.c, chord.a, chord.f, chord.g, chord.c, chord.a, chord.d, chord.g],
             [chord.c, chord.a, chord.f, chord.g, chord.c, chord.a, chord.g, chord.c],
             [chord.f, chord.c, chord.d, chord.g, chord.f, chord.c, chord.e, chord.g],
             [chord.c, chord.a, chord.f, chord.g, chord.c, chord.a, chord.g, chord.c]] :
-- 0: goes on, 1: a rest, everything else is a note. 72 is c''
VAL tune IS [[[76,0,79,0,76,74,72,0], [69,0,72,0,69,0,1,0], [69,0,72,0,77,76,74,0], [71,0,0,0,1,0,67,0],
              [76,0,79,0,76,74,72,0], [76,0,81,0,79,0,76,0], [77,0,76,74,0,0,69,0], [74,0,0,0,1,0,67,0]],
             [[76,0,79,0,76,74,72,0], [69,0,72,0,69,0,1,0], [69,0,72,0,77,76,74,0], [71,0,0,0,1,0,67,0],
              [76,0,79,0,76,74,72,0], [76,0,81,0,79,0,76,0], [77,0,74,0,71,72,74,0], [72,0,0,0,1,0,1,0]],
             [[81,0,0,79,77,0,81,0], [79,0,0,76,72,0,76,0], [77,0,74,0,77,0,81,0], [79,0,0,0,1,0,79,0],
              [81,0,0,79,77,0,81,0], [79,0,76,0,72,0,76,0], [78,0,74,0,69,0,74,0], [79,0,77,0,74,0,71,0]]] :
--}}}
--{{{  state
BOOL music :
INT m.left, m.eighth, m.bar, m.part :        -- ticks until the next eighth, and where we are
INT m.look :                                 -- instruments now: 0 wood, 1 flute, 2 night, -1 none
--}}}

--{{{  PROC music.quiet
PROC music.quiet ()
  SEQ i = m.bass FOR 3
    tb.release (i)
:
--}}}
--{{{  PROC music.start
PROC music.start ()
  -- from the first bar
  SEQ
    m.left := 25
    m.eighth := 0
    m.bar := 0
    m.part := 0
    m.look := -1
:
--}}}
--{{{  PROC music.dress
PROC music.dress (VAL INT look)
  -- other instruments, if they are other ones
  IF
    look = m.look
      SKIP
    TRUE
      SEQ
        music.quiet ()
        m.look := look
        CASE look
          0
            tb.instrument (m.tune, i.wood)
          1
            tb.instrument (m.tune, i.flute)
          ELSE
            tb.instrument (m.tune, i.night)
        IF
          look = 2
            tb.instrument (m.bass, i.sleep)
          TRUE
            SEQ
              tb.instrument (m.bass, i.bass)
              tb.instrument (m.pluck, i.pluck)
:
--}}}
--{{{  PROC music.tick
PROC music.tick (VAL BOOL night)
  -- every 20 milliseconds
  IF
    NOT music
      SKIP
    m.left > 1
      m.left := m.left - 1
    TRUE
      INT part :
      [4]INT chord :
      SEQ
        part := parts[m.part]
        chord := chords[plan[part][m.bar]]
        --{{{  wood, and a flute in the middle
        IF
          m.eighth <> 0
            SKIP
          night
            music.dress (2)
          part = 2
            music.dress (1)
          TRUE
            music.dress (0)
        --}}}
        --{{{  bass and pluck take turns
        IF
          (m.eighth /\ 3) = 0
            tb.strike (m.bass, chord[m.eighth >> 2], 0)
          ((m.eighth /\ 1) = 0) AND (m.look <> 2)
            tb.strike (m.pluck, chord[2 + (m.eighth >> 2)], 0)
          TRUE
            SKIP
        --}}}
        --{{{  melody
        IF
          part = 3
            IF
              m.eighth = 0
                tb.release (m.tune)
              TRUE
                SKIP
          TRUE
            VAL note IS tune[part][m.bar][m.eighth] :
            CASE note
              0
                SKIP
              1
                tb.release (m.tune)
              ELSE
                tb.strike (m.tune, note, 0)
        --}}}
        --{{{  next eighth
        IF
          m.look = 2
            m.left := 21
          (m.eighth /\ 1) = 0
            m.left := 15                     -- a little swing, elephants cannot walk straight
          TRUE
            m.left := 11
        m.eighth := m.eighth + 1
        IF
          m.eighth = eighths
            SEQ
              m.eighth := 0
              m.bar := m.bar + 1
              IF
                m.bar = bars
                  SEQ
                    m.bar := 0
                    m.part := (m.part + 1) \ (SIZE parts)
                TRUE
                  SKIP
          TRUE
            SKIP
        --}}}
:
--}}}
