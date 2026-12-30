-- WIND.INC - the wind, as a bird hears it: the faster, the louder and brighter
-- needs VOXEL.INC and TBSOUND.INC

VAL rush    IS 0 :                   -- channels
VAL whistle IS 1 :
VAL rumble  IS 2 :

VAL i.whistle IS [#2F, #0E, #F0, #00, #00,  #21, #3F, #F0, #06, #00,  #0E] :
VAL i.rumble  IS [#21, #0C, #F0, #00, #00,  #20, #3F, #F0, #06, #00,  #0E] :

BOOL sound, quiet :
INT gust, gust.to, gust.time, dice, turn, loud :
INT howl, deep :                     -- pitch of whistle and rumble

--{{{  PROC glide
PROC glide (INT value, VAL INT to, part)
  INT most, way :
  SEQ
    most := value / part
    way := to - value
    IF
      way > most
        way := most
      way < (-most)
        way := -most
      TRUE
        SKIP
    value := value + way
:
--}}}

--{{{  PROC start.wind
PROC start.wind ()
  SEQ
    quiet := FALSE
    tb.sound.find (sound)
    tb.instrument (rush, tb.hiss)
    tb.instrument (whistle, i.whistle)
    tb.instrument (rumble, i.rumble)
    tb.sound.send ()
    gust := 0
    gust.to := 0
    gust.time := 0
    dice := 4711
    turn := 0
    loud := 0
    howl := 3600
    deep := 500
:
--}}}
--{{{  PROC wind
PROC wind (VAL [n.sounds]INT hear)
  -- once for each picture, a few registers each time
  INT level, high :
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
              SEQ i = rush FOR 3
                tb.release (i)
        --}}}
      TRUE
        SEQ
          quiet := FALSE
          --{{{  gusts
          IF
            gust.time = 0
              SEQ
                dice := ((dice * 25173) + 13849) /\ #FFFF
                gust.to := ((dice >> 7) \ 13) * 8          -- 0 .. 96
                gust.time := 6 + ((dice >> 4) /\ 15)
            TRUE
              gust.time := gust.time - 1
          gust := gust + ((gust.to - gust) / 6)
          --}}}
          --{{{  loud: 0 .. 24, half as loud again for 4 more
          level := (hear[s.speed] - 30) / 10
          level := level + (((hear[s.roll] / 15) - (hear[s.pitch] / 9)) + (gust / 16))
          IF
            level < 0
              level := 0
            level > 26
              level := 26
            TRUE
              SKIP
          IF
            loud < level
              loud := loud + 1
            loud > level
              loud := loud - 1
            TRUE
              SKIP
          --}}}
          -- The pitch glides, a little with each picture: nobody shall hear steps
          high := (hear[s.speed] * 20) + (gust * 8)
          glide (howl, 2200 + high, 128)
          glide (deep, 380 + (high / 12), 64)
          tb.hertz (whistle, howl)
          tb.hertz (rumble, deep)
          turn := turn + 1
          CASE turn /\ 3
            0, 2
              SEQ
                tb.level (rush, 41 - loud)
                tb.hertz (rush, 6000)
            1
              tb.level (whistle, 42 - loud)
            ELSE
              tb.level (rumble, 29 - (loud / 2))
    tb.sound.some (6)
:
--}}}
--{{{  PROC wind.on.off
PROC wind.on.off ()
  SEQ
    sound := tb.card AND (NOT sound)
    IF
      sound
        SKIP
      TRUE
        SEQ i = rush FOR 3
          tb.release (i)
:
--}}}
