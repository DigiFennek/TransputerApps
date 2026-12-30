-- SOUND.INC - SOUNDS.C: three helicopters with three voices each
-- needs TBSOUND.INC, FLYER.INC, VIEW.INC and MATHS.INC
--
-- The numbers are those of the original. tb.opl only sends what changes, and the queue of
-- TBSOUND travels with the picture.

VAL voices IS 3 :
[voices]INT last.dist :
[voices]BOOL mute :

--{{{  PROC adsr
PROC adsr (VAL INT operator, a, d, s, r)
  SEQ
    tb.opl (#60 + operator, (a << 4) + d)
    tb.opl (#80 + operator, (s << 4) + r)
:
--}}}
--{{{  PROC frequency
PROC frequency (VAL INT channel, f)
  SEQ
    IF
      f <> 0
        SEQ
          tb.opl (#A0 + channel, f /\ #FF)
          tb.opl (#B0 + channel, (#20 \/ (f >> 8)) /\ #FF)
      TRUE
        tb.opl (#B0 + channel, 0)
:
--}}}
--{{{  PROC six
PROC six (VAL INT number, release)
  -- all six operators of a helicopter, and its three voices are silent
  SEQ
    SEQ i = 0 FOR 6
      adsr ((number * 8) + i, 15, 0, 0, release)
    SEQ i = 0 FOR 3
      frequency ((number * 3) + i, 0)
:
--}}}
--{{{  PROC mute.sound
PROC mute.sound ()
  SEQ i = 0 FOR voices
    SEQ
      IF
        sound.on
          six (i, 15)
        TRUE
          SKIP
      mute[i] := TRUE
:
--}}}
--{{{  PROC switch.sound
PROC switch.sound (VAL BOOL on)
  BOOL new :
  SEQ
    new := on
    sound.on := TRUE
    mute.sound ()
    sound.on := new AND tb.card
:
--}}}
--{{{  PROC ding
PROC ding ()
  IF
    sound.on
      SEQ
        adsr (0, 15, 7, 0, 7)
        adsr (3, 15, 4, 7, 7)
        frequency (0, 0)
        tb.opl (#20, 0)
        tb.opl (#C0, 0)
        frequency (0, #1A00)
        tb.opl (#40, 30)
        tb.opl (#43, 10)
    TRUE
      SKIP
:
--}}}
--{{{  PROC rotor.sound
PROC rotor.sound (VAL INT number, f, volume, VAL BOOL outside)
  -- adLib_makeChopperSound
  VAL a IS number * 3 :
  VAL b IS number * 8 :
  INT motor, noise, blades :
  SEQ
    motor := 40
    noise := 35
    blades := 50
    tb.opl (#20 + b, #01)
    tb.opl (#C0 + a, #0E)
    frequency (a, #1910)
    tb.opl (#40 + b, 0)
    tb.opl (#21 + b, 0)
    tb.opl (#C1 + a, 0)
    frequency (1 + a, 6300 + f)
    tb.opl (#41 + b, 0)
    tb.opl (#22 + b, #01)
    tb.opl (#C2 + a, #08)
    frequency (2 + a, 100 + down (f, 2))
    tb.opl (#42 + b, (63 - volume) >> 1)
    IF
      outside
        SEQ
          motor := (volume << 1) - 90
          noise := (volume << 1) - 100
          blades := volume
      TRUE
        SKIP
    IF
      f < 700
        blades := blades + (down (f, 2) - 175)
      TRUE
        SKIP
    IF
      f < 50
        SEQ
          motor := motor + (f - 50)
          noise := noise + (f - 50)
      TRUE
        SKIP
    tb.opl (#43 + b, 63 - bigger (0, noise))
    tb.opl (#44 + b, 63 - bigger (0, motor))
    tb.opl (#45 + b, 63 - bigger (0, blades))
:
--}}}
--{{{  PROC check.sound
PROC check.sound (VAL [h.size]INT f, VAL BOOL there)
  -- there: it is in the scenery at the moment
  VAL n IS f[h.number] :
  INT tone, volume :
  SEQ
    volume := 0
    tone := 0
    IF
      NOT (there AND (f[h.power] > 0))
        SKIP
      n = eye.in
        SEQ
          tone := f[h.power]
          volume := 63
      (size.of (f[h.ax] - eye.ax) <= view.wide) AND (size.of (f[h.az] - eye.az) <= view.wide)
        VAL dx IS (f[h.x] + (area.wide * (f[h.ax] - eye.ax))) - eye.x :
        VAL dy IS f[h.y] - eye.y :
        VAL dz IS (f[h.z] + (area.wide * (f[h.az] - eye.az))) - eye.z :
        VAL dist IS ((dx * dx) + (dy * dy)) + (dz * dz) :
        INT doppler :
        SEQ
          doppler := 0
          IF
            new.view
              SKIP
            TRUE
              doppler := (last.dist[n] - dist) / 25000
          last.dist[n] := dist
          tone := bigger (f[h.power] + minmax (doppler, -1000, 100), 0)
          volume := 63 - smaller (dist / 5000000, 63)
      TRUE
        SKIP
    IF
      NOT sound.on
        SKIP
      volume > 0
        SEQ
          IF
            mute[n]
              SEQ
                six (n, 0)
                mute[n] := FALSE
            TRUE
              SKIP
          rotor.sound (n, tone, volume, n <> eye.in)
      NOT mute[n]
        SEQ
          six (n, 15)
          mute[n] := TRUE
      TRUE
        SKIP
:
--}}}
