-- SOUND.INC - noises. Needs TBSOUND.INC and MUSIC.INC, the noises have the channels 0 to 5
-- The game starts a noise, sound.tick with each picture does the rest

--{{{  channels and instruments
VAL n.hit   IS 0 :                   -- 0 and 1 in turn: knock, a crate, a bite
VAL n.ding  IS 2 :                   -- 2 and 3: coins
VAL n.air   IS 4 :                   -- whoosh, cold water
VAL n.tone  IS 5 :                   -- voices of the animals
VAL i.klong IS [#05, #14, #F5, #88, #00,  #01, #00, #F5, #88, #00,  #02] :
VAL i.ding  IS [#07, #20, #F3, #33, #00,  #02, #04, #F3, #33, #00,  #00] :
VAL i.tone  IS [#21, #18, #F0, #0A, #00,  #21, #06, #F0, #0A, #00,  #06] :
--}}}
--{{{  state
BOOL sound :
INT tick.at, hit.next :
INT air.now :                        -- step of the whoosh, -1: none
INT ding.now, ding.notes :           -- how many more dings
INT tone.now, tone.pitch, tone.step :        -- steps left, tenths of Hertz, sixteenths for each step
--}}}

--{{{  PROC klong
PROC klong (VAL INT speed, note)
  -- speed: 0 .. 15, the faster the louder
  IF
    sound
      SEQ
        hit.next := 1 - hit.next
        tb.level (n.hit + hit.next, 20 - speed)
        tb.strike (n.hit + hit.next, note, 0)
    TRUE
      SKIP
:
--}}}
--{{{  PROC ding
PROC ding (VAL INT notes)
  SEQ
    ding.now := 0
    ding.notes := notes
:
--}}}
--{{{  PROC whoosh
PROC whoosh ()
  air.now := 0
:
--}}}
--{{{  PROC tone
PROC tone (VAL INT steps, tenths, step)
  -- a tone that rises (step > 0) or falls
  SEQ
    tone.now := steps
    tone.pitch := tenths
    tone.step := step
:
--}}}
--{{{  PROC sound.tick
PROC sound.tick (VAL BOOL night)
  VAL tick IS 312 :                  -- 20 milliseconds
  VAL levels IS [46, 36, 27, 20, 14, 10, 8, 8, 10, 13, 17, 22, 28, 35, 43, 52, 60, 63] :
  TIMER clock :
  INT now :
  SEQ
    clock ? now
    IF
      (now MINUS tick.at) > (8 * tick)
        tick.at := now
      TRUE
        SKIP
    WHILE NOT (tick.at AFTER now)
      SEQ
        tick.at := tick.at PLUS tick
        music.tick (night)
        IF
          sound
            SEQ
              --{{{  whoosh: rises and falls again
              IF
                air.now < 0
                  SKIP
                air.now < (SIZE levels)
                  SEQ
                    tb.level (n.air, levels[air.now])
                    IF
                      air.now < 8
                        tb.hertz (n.air, 3000 + (air.now * 1500))
                      TRUE
                        tb.hertz (n.air, 15000 - ((air.now - 8) * 1200))
                    air.now := air.now + 1
                TRUE
                  SEQ
                    tb.release (n.air)
                    air.now := -1
              --}}}
              --{{{  ding, ding
              IF
                ding.notes = 0
                  SKIP
                TRUE
                  SEQ
                    IF
                      (ding.now \ 7) = 0
                        SEQ
                          tb.strike (n.ding + ((ding.now / 7) /\ 1), 84 + ((ding.now / 7) * 5), 0)
                          ding.notes := ding.notes - 1
                      TRUE
                        SKIP
                    ding.now := ding.now + 1
              --}}}
              --{{{  tone
              IF
                tone.now < 0
                  SKIP
                tone.now = 0
                  SEQ
                    tb.release (n.tone)
                    tone.now := -1
                TRUE
                  SEQ
                    tb.hertz (n.tone, tone.pitch)
                    tone.pitch := tone.pitch + ((tone.pitch * tone.step) / 64)
                    tone.now := tone.now - 1
              --}}}
          TRUE
            SEQ
              air.now := -1
              ding.notes := 0
              tone.now := -1
:
--}}}
--{{{  PROC voice
PROC voice (VAL INT kind)
  -- lion, elephant, penguin, flamingo, crocodile, giraffe, monkey, panda, worm
  VAL voices IS [[22, 1100, -2], [20, 3300, 3], [8, 5200, -5], [7, 6400, 4], [14, 700, 1],
                 [10, 2100, -1], [9, 7000, 7], [14, 1700, 2], [16, 3000, -4]] :
  tone (voices[kind][0], voices[kind][1], voices[kind][2])
:
--}}}
--{{{  PROC be.quiet
PROC be.quiet ()
  SEQ
    SEQ i = 0 FOR 6
      tb.release (i)
    air.now := -1
    ding.notes := 0
    tone.now := -1
:
--}}}
--{{{  PROC start.sound
PROC start.sound ()
  TIMER clock :
  SEQ
    tb.sound.find (sound)
    music := sound
    music.start ()
    tb.instrument (n.hit, i.klong)
    tb.instrument (n.hit + 1, i.klong)
    tb.instrument (n.ding, i.ding)
    tb.instrument (n.ding + 1, i.ding)
    tb.instrument (n.air, tb.hiss)
    tb.instrument (n.tone, i.tone)
    tb.level (n.air, 63)
    tb.sound.send ()
    hit.next := 0
    air.now := -1
    ding.now := 0
    ding.notes := 0
    tone.now := -1
    tone.pitch := 0
    tone.step := 0
    clock ? tick.at
:
--}}}
