-- TBMIDI.INC - plays .MID files with the AdLib card
-- needs TBSOUND.INC and all that it needs. Before #INCLUDE the program says how much memory the
-- files may take together:  VAL tb.midi.size IS 32 * 1024 :
--
-- Begin:   tb.sound.find, then tb.midi.voices, then tb.midi.load for each file, as long as nothing
--          else uses fs and ts
-- Play:    tb.midi.start, and then tb.midi.tick as often as possible. It looks at the clock and
--          puts the notes that are due into the queue of TBSOUND. The program sends the queue
-- Pause:   tb.midi.quiet, and do not call tb.midi.tick. Later it goes on at the same place
-- Mix:     tb.midi.mute takes an instrument away and brings it back. It goes on counting, so it
--          comes back at the right place. tb.midi.control does what a controller in the file does:
--          7 volume, 74 brightness
--          tb.midi.speed: 100 as in the file, 200 twice as fast
--
-- A file can have up to 24 tracks. Channels have the numbers 1 to 16, as musicians count. Channel
-- 10 is the drums. AdLib has nine voices, or six and the drums. If more notes sound at the same
-- time, the oldest one ends.
-- It knows: notes, programs, pitch bend, tempo, the controllers 7, 11 (volume), 64 (pedal), 68
-- (legato: the next note only changes the pitch), 74, 120, 121, 123, and 111: here a loop begins.
-- There are 32 instruments, each for four programs of General MIDI. A file can bring its own:
--   FF 7F 0F 7D 54 42, channel 0 .. 15, and the 11 values of tb.instrument

--{{{  instruments: one for programs 0 .. 3, one for 4 .. 7 and so on
VAL tb.midi.bank IS
  ["*#01*#50*#F1*#53*#00*#01*#04*#D2*#74*#00*#06",    -- piano
   "*#07*#5C*#F2*#64*#00*#01*#04*#D3*#65*#00*#00",    -- electric piano
   "*#07*#20*#F2*#24*#00*#02*#0A*#F2*#24*#00*#00",    -- bells, music box
   "*#04*#26*#F7*#77*#00*#01*#04*#F5*#55*#00*#00",    -- marimba, xylophone
   "*#21*#1C*#F0*#0F*#00*#22*#0A*#F0*#0F*#00*#07",    -- organ
   "*#21*#1B*#82*#25*#01*#21*#08*#82*#26*#00*#08",    -- accordion, harmonica
   "*#01*#1A*#F3*#53*#00*#01*#04*#D3*#55*#00*#06",    -- guitar
   "*#21*#10*#F2*#24*#00*#21*#0A*#F2*#26*#01*#0C",    -- guitar with distortion
   "*#01*#1A*#F4*#55*#00*#01*#02*#F4*#56*#00*#04",    -- bass
   "*#21*#12*#F4*#55*#00*#21*#06*#F5*#48*#00*#0A",    -- synth bass
   "*#21*#1E*#61*#15*#01*#61*#08*#72*#17*#00*#0A",    -- violin, cello
   "*#01*#1C*#F5*#56*#01*#01*#04*#F4*#56*#00*#08",    -- pizzicato, harp
   "*#21*#20*#51*#14*#01*#61*#0A*#52*#15*#00*#0A",    -- strings
   "*#21*#1E*#54*#26*#00*#61*#0A*#53*#26*#00*#06",    -- choir
   "*#21*#17*#93*#26*#00*#21*#06*#84*#27*#00*#0C",    -- trumpet, trombone
   "*#61*#17*#A3*#35*#01*#61*#08*#F4*#26*#00*#08",    -- brass
   "*#31*#16*#83*#26*#01*#21*#08*#73*#27*#00*#0A",    -- saxophone
   "*#22*#1E*#84*#26*#00*#21*#08*#83*#27*#00*#08",    -- oboe, clarinet
   "*#21*#2A*#94*#26*#00*#21*#06*#83*#27*#00*#00",    -- flute
   "*#21*#30*#72*#25*#00*#61*#08*#72*#26*#00*#04",    -- pan flute, ocarina
   "*#21*#12*#F0*#05*#00*#21*#0A*#F0*#06*#02*#0A",    -- synth, sharp
   "*#21*#10*#F1*#05*#01*#61*#08*#F1*#06*#00*#0C",    -- synth, full
   "*#21*#22*#31*#14*#00*#61*#08*#42*#14*#00*#06",    -- soft, swells
   "*#61*#1E*#31*#14*#01*#61*#0A*#32*#14*#00*#08",    -- soft, bright
   "*#07*#24*#A1*#13*#00*#21*#0A*#A2*#14*#00*#02",    -- crystal
   "*#23*#22*#51*#13*#00*#61*#0A*#52*#14*#00*#06",    -- echoes
   "*#03*#16*#F4*#44*#00*#01*#04*#F3*#45*#00*#0A",    -- sitar, koto
   "*#31*#14*#73*#06*#01*#21*#0A*#83*#07*#00*#0C",    -- bagpipe, fiddle
   "*#07*#16*#F5*#55*#00*#02*#06*#F4*#55*#00*#04",    -- steel drums
   "*#01*#10*#F6*#F8*#00*#00*#02*#F5*#F8*#00*#06",    -- deep drums
   "*#21*#00*#93*#05*#00*#21*#10*#83*#06*#00*#0E",    -- breath, wind
   "*#21*#00*#F0*#00*#00*#21*#0C*#F5*#06*#00*#0E"] :  -- noise
--}}}
--{{{  the files
VAL tb.midi.songs  IS 16 :
VAL tb.midi.tracks IS 24 :
[tb.midi.size]BYTE tb.midi.bytes :
INT tb.midi.used, tb.midi.count :              -- bytes and songs
[tb.midi.songs][2]INT tb.midi.song :           -- first byte, and the one behind the last
--}}}
--{{{  the song that plays
BOOL tb.midi.playing, tb.midi.again :          -- again: from the beginning when it is over
INT tb.midi.parts :                            -- tracks
-- for each track: place in tb.midi.bytes, end, time of its next event (-1: none), last command
VAL tb.midi.at      IS 0 :
VAL tb.midi.end     IS 1 :
VAL tb.midi.time    IS 2 :
VAL tb.midi.command IS 3 :
[tb.midi.tracks][4]INT tb.midi.track, tb.midi.mark :     -- mark: as they were where the loop begins
INT tb.midi.mark.time :
INT tb.midi.now :                              -- time in the song, all times in parts of a quarter
INT tb.midi.division :                         -- so many parts has a quarter
INT tb.midi.tempo, tb.midi.percent :           -- microseconds for a quarter
BOOL tb.midi.fixed :                           -- the file counts pictures, not quarters
INT tb.midi.due, tb.midi.rest :                -- at this time of the clock, 64 microseconds each
INT tb.midi.hits :                             -- drums for now
--}}}
--{{{  channels, 0 .. 15
[16][11]INT tb.midi.patch :
[16]INT tb.midi.volume, tb.midi.expression, tb.midi.bright, tb.midi.bend :
[16]BOOL tb.midi.pedal, tb.midi.legato, tb.midi.muted :
--}}}
--{{{  voices of the card
INT tb.midi.first, tb.midi.many :              -- these belong to the music
BOOL tb.midi.drums :
[9]INT tb.midi.owner, tb.midi.note, tb.midi.force :      -- channel, note and how hard. note -1: free
[9]BOOL tb.midi.held :                         -- only the pedal holds it
[9]INT tb.midi.age :
INT tb.midi.ages :
--}}}

--{{{  PROC tb.midi.byte
PROC tb.midi.byte (INT at, VAL INT end, INT value)
  -- the next one, 0 behind the end
  IF
    at < end
      SEQ
        value := INT tb.midi.bytes[at]
        at := at + 1
    TRUE
      value := 0
:
--}}}
--{{{  PROC tb.midi.number
PROC tb.midi.number (INT at, VAL INT end, INT value)
  -- 7 bits in each byte, the highest bit says that there are more
  INT b, left :
  SEQ
    value := 0
    b := #80
    left := 4
    WHILE ((b /\ #80) <> 0) AND (left > 0)
      SEQ
        tb.midi.byte (at, end, b)
        value := (value << 7) \/ (b /\ #7F)
        left := left - 1
:
--}}}
--{{{  INT FUNCTION tb.midi.big
INT FUNCTION tb.midi.big (VAL INT at, size)
  -- a number with so many bytes, the highest first
  INT value :
  VALOF
    SEQ
      value := 0
      SEQ i = at FOR size
        value := (value << 8) \/ (INT tb.midi.bytes[i])
    RESULT value
:
--}}}

--{{{  PROC tb.midi.sing
PROC tb.midi.sing (VAL INT voice)
  -- the pitch of its note, and the key goes down
  VAL numbers IS [345, 365, 387, 410, 435, 460, 488, 517, 547, 580, 615, 651, 690] :
  VAL bend IS tb.midi.bend[tb.midi.owner[voice]] :       -- 4096 is a semitone, 8192 the middle
  INT note, f :
  SEQ
    note := (tb.midi.note[voice] + (bend >> 12)) - 2
    WHILE note > 107                             -- the card cannot go higher
      note := note - 12
    WHILE note < 12
      note := note + 12
    VAL low IS numbers[note \ 12] :
    VAL high IS numbers[(note \ 12) + 1] :
    f := low + ((((high - low) * (bend /\ 4095)) + 2048) >> 12)
    tb.opl (#A0 + voice, f /\ #FF)
    tb.opl (#B0 + voice, ((((note / 12) - 1) << 2) \/ (f >> 8)) \/ tb.key.on)
:
--}}}
--{{{  PROC tb.midi.dress
PROC tb.midi.dress (VAL INT voice)
  -- instrument and volume. TBSOUND only sends what is new
  VAL quiet IS [40, 27, 21, 18, 15, 12, 10, 9, 7, 6, 5, 4, 3, 2, 1, 0] :
  VAL channel IS tb.midi.owner[voice] :
  [11]INT values :
  INT less :
  --{{{  PROC lower
  PROC lower (INT value, VAL INT by)
    INT level :
    SEQ
      level := (value /\ #3F) + by
      IF
        level > 63
          level := 63
        level < 0
          level := 0
        TRUE
          SKIP
      value := (value /\ #C0) \/ level
  :
  --}}}
  SEQ
    values := tb.midi.patch[channel]
    less := quiet[tb.midi.force[voice] >> 3] +
            (quiet[tb.midi.volume[channel] >> 3] + quiet[tb.midi.expression[channel] >> 3])
    IF
      (tb.midi.volume[channel] = 0) OR (tb.midi.expression[channel] = 0)
        less := 63
      TRUE
        SKIP
    lower (values[6], less)
    IF
      (values[10] /\ 1) = 0
        lower (values[1], 64 - tb.midi.bright[channel])
      TRUE                                       -- both operators can be heard
        lower (values[1], less)
    tb.instrument (voice, values)
:
--}}}
--{{{  PROC tb.midi.end.voice
PROC tb.midi.end.voice (VAL INT voice)
  IF
    tb.midi.note[voice] < 0
      SKIP
    TRUE
      SEQ
        tb.release (voice)
        tb.midi.note[voice] := -1
        tb.midi.held[voice] := FALSE
        tb.midi.ages := tb.midi.ages + 1
        tb.midi.age[voice] := tb.midi.ages
:
--}}}
--{{{  PROC tb.midi.end.channel
PROC tb.midi.end.channel (VAL INT channel)
  SEQ v = tb.midi.first FOR tb.midi.many
    IF
      tb.midi.owner[v] = channel
        tb.midi.end.voice (v)
      TRUE
        SKIP
:
--}}}
--{{{  PROC tb.midi.note.on
PROC tb.midi.note.on (VAL INT channel, note, force)
  INT voice, best :
  SEQ
    --{{{  which voice? The lowest number is the best one, and then the one that waits longest
    -- free and it had this channel, free, in use by this channel, in use
    voice := -1
    best := 0
    SEQ v = tb.midi.first FOR tb.midi.many
      INT worth :
      SEQ
        worth := 0
        IF
          tb.midi.note[v] >= 0
            worth := 2
          TRUE
            SKIP
        IF
          tb.midi.owner[v] <> channel
            worth := worth + 1
          TRUE
            SKIP
        IF
          tb.midi.legato[channel] AND (worth = 2)
            worth := -1
          tb.midi.note[v] = note
            IF
              worth = 2                          -- the same note once more
                worth := -1
              TRUE
                SKIP
          TRUE
            SKIP
        IF
          ((voice < 0) OR (worth < best)) OR ((worth = best) AND (tb.midi.age[v] < tb.midi.age[voice]))
            SEQ
              voice := v
              best := worth
          TRUE
            SKIP
    --}}}
    IF
      voice < 0
        SKIP                                     -- the music has no voices, only drums
      TRUE
        SEQ
          IF
            tb.midi.legato[channel] AND (best = (-1))
              SKIP
            TRUE
              tb.release (voice)
          tb.midi.owner[voice] := channel
          tb.midi.note[voice] := note
          tb.midi.force[voice] := force
          tb.midi.held[voice] := FALSE
          tb.midi.ages := tb.midi.ages + 1
          tb.midi.age[voice] := tb.midi.ages
          tb.midi.dress (voice)
          tb.midi.sing (voice)
:
--}}}
--{{{  PROC tb.midi.note.off
PROC tb.midi.note.off (VAL INT channel, note)
  SEQ v = tb.midi.first FOR tb.midi.many
    IF
      (tb.midi.owner[v] <> channel) OR (tb.midi.note[v] <> note)
        SKIP
      tb.midi.pedal[channel]
        tb.midi.held[v] := TRUE
      TRUE
        tb.midi.end.voice (v)
:
--}}}
--{{{  PROC tb.midi.drum
PROC tb.midi.drum (VAL INT note)
  -- 47 drums of General MIDI become five. From 35 on: b bass, s snare, t tom, c cymbal, h hi-hat
  VAL map IS "bbssssthththttctccchchcscttttttthhhhhhhhssstthh" :
  IF
    (note < 35) OR (note >= (35 + (SIZE map)))
      SKIP
    TRUE
      CASE map[note - 35]
        'b'
          tb.midi.hits := tb.midi.hits \/ tb.bass.drum
        's'
          tb.midi.hits := tb.midi.hits \/ tb.snare
        't'
          tb.midi.hits := tb.midi.hits \/ tb.tom
        'c'
          tb.midi.hits := tb.midi.hits \/ tb.cymbal
        ELSE
          tb.midi.hits := tb.midi.hits \/ tb.hihat
:
--}}}
--{{{  PROC tb.midi.change
PROC tb.midi.change (VAL INT channel, controller, value)
  -- channel 0 .. 15
  --{{{  PROC again
  PROC again ()
    -- for the notes that already sound
    SEQ v = tb.midi.first FOR tb.midi.many
      IF
        (tb.midi.owner[v] = channel) AND (tb.midi.note[v] >= 0)
          tb.midi.dress (v)
        TRUE
          SKIP
  :
  --}}}
  CASE controller
    7
      SEQ
        tb.midi.volume[channel] := value
        again ()
    11
      SEQ
        tb.midi.expression[channel] := value
        again ()
    74
      SEQ
        tb.midi.bright[channel] := value
        again ()
    64
      SEQ
        tb.midi.pedal[channel] := value >= 64
        IF
          value >= 64
            SKIP
          TRUE
            SEQ v = tb.midi.first FOR tb.midi.many
              IF
                (tb.midi.owner[v] = channel) AND tb.midi.held[v]
                  tb.midi.end.voice (v)
                TRUE
                  SKIP
    68
      tb.midi.legato[channel] := value >= 64
    120, 123
      tb.midi.end.channel (channel)
    121
      SEQ
        tb.midi.expression[channel] := 127
        tb.midi.bright[channel] := 64
        tb.midi.bend[channel] := 8192
        tb.midi.pedal[channel] := FALSE
        tb.midi.legato[channel] := FALSE
    ELSE
      SKIP
:
--}}}
--{{{  PROC tb.midi.program
PROC tb.midi.program (VAL INT channel, number)
  -- an instrument of the bank
  SEQ i = 0 FOR 11
    tb.midi.patch[channel][i] := INT tb.midi.bank[number >> 2][i]
:
--}}}
--{{{  PROC tb.midi.event
PROC tb.midi.event (VAL INT t, BOOL loop)
  -- the next event of track t, and the time of the one after that. loop: a loop begins here
  at      IS tb.midi.track[t][tb.midi.at] :
  end     IS tb.midi.track[t][tb.midi.end] :
  time    IS tb.midi.track[t][tb.midi.time] :
  command IS tb.midi.track[t][tb.midi.command] :
  INT first, second, size :
  BOOL over :
  SEQ
    loop := FALSE
    over := FALSE
    tb.midi.byte (at, end, first)
    IF
      first = #FF
        --{{{  tempo, end, instrument
        SEQ
          tb.midi.byte (at, end, first)
          tb.midi.number (at, end, size)
          IF
            (size < 0) OR (size > (end - at))
              over := TRUE
            TRUE
              SEQ
                IF
                  (first = #51) AND (size = 3)
                    VAL tempo IS tb.midi.big (at, 3) :
                    IF
                      tb.midi.fixed OR (tempo = 0)
                        SKIP
                      TRUE
                        tb.midi.tempo := tempo
                  first = #2F
                    over := TRUE
                  (first = #7F) AND ((size = 15) AND (tb.midi.big (at, 3) = #7D5442))
                    VAL channel IS (INT tb.midi.bytes[at + 3]) /\ 15 :
                    SEQ i = 0 FOR 11
                      tb.midi.patch[channel][i] := INT tb.midi.bytes[(at + 4) + i]
                  TRUE
                    SKIP
                at := at + size
        --}}}
      (first = #F0) OR (first = #F7)
        --{{{  for other synthesizers
        SEQ
          tb.midi.number (at, end, size)
          IF
            (size < 0) OR (size > (end - at))
              over := TRUE
            TRUE
              at := at + size
        --}}}
      TRUE
        SEQ
          IF
            first >= #80
              SEQ
                command := first
                tb.midi.byte (at, end, first)
            TRUE
              SKIP                               -- the same command as before
          first := first /\ #7F
          second := 0
          IF
            (command /\ #E0) = #C0
              SKIP
            TRUE
              tb.midi.byte (at, end, second)
          second := second /\ #7F
          VAL channel IS command /\ 15 :
          CASE command /\ #F0
            #80
              tb.midi.note.off (channel, first)
            #90
              IF
                second = 0
                  tb.midi.note.off (channel, first)
                tb.midi.muted[channel]
                  SKIP
                channel = 9
                  tb.midi.drum (first)
                TRUE
                  tb.midi.note.on (channel, first, second)
            #B0
              IF
                first = 111
                  loop := TRUE
                TRUE
                  tb.midi.change (channel, first, second)
            #C0
              tb.midi.program (channel, first)
            #E0
              SEQ
                tb.midi.bend[channel] := (second << 7) \/ first
                SEQ v = tb.midi.first FOR tb.midi.many
                  IF
                    (tb.midi.owner[v] = channel) AND (tb.midi.note[v] >= 0)
                      tb.midi.sing (v)
                    TRUE
                      SKIP
            ELSE
              SKIP
    --{{{  the time of the next one
    IF
      over OR (at >= end)
        time := -1
      TRUE
        INT more :
        SEQ
          tb.midi.number (at, end, more)
          time := time + more
    --}}}
:
--}}}

--{{{  PROC tb.midi.voices
PROC tb.midi.voices (VAL INT first, count, VAL BOOL drums)
  -- the music may use these channels of the card, 0 .. 8. The others are for the noises of the
  -- program. drums: channel 10 can be heard, then the channels 6 to 8 are the drums.
  -- Call it before the others, it also sets everything to the beginning
  SEQ
    tb.midi.first := first
    tb.midi.many := count
    tb.midi.drums := drums
    tb.midi.used := 0
    tb.midi.count := 0
    tb.midi.playing := FALSE
    tb.midi.percent := 100
    tb.midi.ages := 0
    SEQ i = 0 FOR 9
      SEQ
        tb.midi.owner[i] := -1
        tb.midi.note[i] := -1
        tb.midi.force[i] := 0
        tb.midi.held[i] := FALSE
        tb.midi.age[i] := 0
    SEQ i = 0 FOR 16
      tb.midi.muted[i] := FALSE
    IF
      drums
        tb.drum.set ()
      TRUE
        SKIP
:
--}}}
--{{{  PROC tb.midi.load
PROC tb.midi.load (VAL []BYTE name, INT song, BOOL ok)
  -- reads a file, it stays in the memory. song: its number for tb.midi.start.
  -- Not ok: it is not there, it is no .MID file, or there is no room for it. Then song is -1, and
  -- tb.midi.start does nothing with it
  INT32 stream :
  BYTE result :
  [512]BYTE block :
  INT size, from, to :
  SEQ
    song := -1
    from := tb.midi.used
    to := from
    so.open (fs, ts, name, spt.binary, spm.input, stream, result)
    ok := result = spr.ok
    IF
      ok
        SEQ
          size := 1
          WHILE size > 0
            SEQ
              so.read (fs, ts, stream, size, block)
              IF
                (to + size) > tb.midi.size
                  SEQ
                    size := 0
                    ok := FALSE
                TRUE
                  SEQ
                    [tb.midi.bytes FROM to FOR size] := [block FROM 0 FOR size]
                    to := to + size
          so.close (fs, ts, stream, result)
          ok := ok AND (((to - from) > 22) AND (tb.midi.count < tb.midi.songs))
      TRUE
        SKIP
    IF
      ok
        ok := (tb.midi.big (from, 4) = #4D546864) AND (tb.midi.big (from + 8, 2) < 2)        -- MThd
      TRUE
        SKIP
    IF
      ok
        SEQ
          song := tb.midi.count
          tb.midi.song[song][0] := from
          tb.midi.song[song][1] := to
          tb.midi.count := song + 1
          tb.midi.used := to
      TRUE
        SKIP
:
--}}}
--{{{  PROC tb.midi.quiet
PROC tb.midi.quiet ()
  -- all notes end
  SEQ v = tb.midi.first FOR tb.midi.many
    tb.midi.end.voice (v)
:
--}}}
--{{{  PROC tb.midi.stop
PROC tb.midi.stop ()
  SEQ
    tb.midi.quiet ()
    tb.midi.playing := FALSE
:
--}}}
--{{{  PROC tb.midi.start
PROC tb.midi.start (VAL INT song, VAL BOOL again)
  -- from the beginning. again: and when it is over, from the beginning of the loop once more.
  -- What tb.midi.mute and tb.midi.speed have said is still true
  TIMER clock :
  SEQ
    tb.midi.stop ()
    IF
      (song < 0) OR (song >= tb.midi.count)
        SKIP
      TRUE
        INT at, size :
        VAL end IS tb.midi.song[song][1] :
        SEQ
          --{{{  how does it count?
          at := tb.midi.song[song][0]
          tb.midi.division := tb.midi.big (at + 12, 2)
          tb.midi.tempo := 500000
          tb.midi.fixed := tb.midi.division >= #8000
          IF
            tb.midi.fixed
              SEQ
                tb.midi.tempo := 1000000
                tb.midi.division := (256 - (tb.midi.division >> 8)) * (tb.midi.division /\ #FF)
            TRUE
              SKIP
          IF
            tb.midi.division = 0
              tb.midi.division := 96
            TRUE
              SKIP
          --}}}
          --{{{  find the tracks
          tb.midi.parts := 0
          at := at + (8 + (tb.midi.big (at + 4, 4) /\ #FFFF))
          WHILE ((at + 8) < end) AND (tb.midi.parts < tb.midi.tracks)
            SEQ
              size := tb.midi.big (at + 4, 4)
              IF
                (size < 0) OR (size > (end - (at + 8)))
                  size := end - (at + 8)
                TRUE
                  SKIP
              IF
                tb.midi.big (at, 4) = #4D54726B            -- MTrk
                  INT time :
                  SEQ
                    at := at + 8
                    tb.midi.track[tb.midi.parts][tb.midi.at] := at
                    tb.midi.track[tb.midi.parts][tb.midi.end] := at + size
                    tb.midi.track[tb.midi.parts][tb.midi.command] := 0
                    tb.midi.number (tb.midi.track[tb.midi.parts][tb.midi.at], at + size, time)
                    tb.midi.track[tb.midi.parts][tb.midi.time] := time
                    at := at + size
                    tb.midi.parts := tb.midi.parts + 1
                TRUE
                  at := at + (8 + size)
          --}}}
          SEQ i = 0 FOR 16
            SEQ
              tb.midi.program (i, 0)
              tb.midi.volume[i] := 100
              tb.midi.change (i, 121, 0)
          tb.midi.now := 0
          tb.midi.mark := tb.midi.track
          tb.midi.mark.time := 0
          tb.midi.hits := 0
          tb.midi.rest := 0
          clock ? tb.midi.due
          tb.midi.again := again
          tb.midi.playing := TRUE
:
--}}}
--{{{  PROC tb.midi.mute
PROC tb.midi.mute (VAL INT channel, VAL BOOL yes)
  -- 1 .. 16
  VAL c IS channel - 1 :
  IF
    yes = tb.midi.muted[c]
      SKIP
    TRUE
      SEQ
        tb.midi.muted[c] := yes
        IF
          yes
            tb.midi.end.channel (c)
          TRUE
            SKIP
:
--}}}
--{{{  PROC tb.midi.control
PROC tb.midi.control (VAL INT channel, controller, value)
  -- 1 .. 16, and 0 .. 127 for the others. The next one in the file is stronger again
  tb.midi.change (channel - 1, controller, value)
:
--}}}
--{{{  PROC tb.midi.speed
PROC tb.midi.speed (VAL INT percent)
  tb.midi.percent := percent
:
--}}}
--{{{  PROC tb.midi.tick
PROC tb.midi.tick ()
  -- everything that is due. If nothing is, it only looks at the clock. For low priority
  VAL late IS 3750 :                             -- a quarter of a second
  TIMER clock :
  INT now, next, notes :
  BOOL loop :
  SEQ
    clock ? now
    IF
      (now MINUS tb.midi.due) > late
        tb.midi.due := now                       -- the program had something better to do
      TRUE
        SKIP
    notes := 0                                   -- loops without any time in them must end, too
    WHILE (tb.midi.playing AND (NOT (tb.midi.due AFTER now))) AND (notes < 1000)
      SEQ
        notes := notes + 1
        --{{{  all events of this time
        SEQ t = 0 FOR tb.midi.parts
          WHILE (tb.midi.track[t][tb.midi.time] >= 0) AND (tb.midi.track[t][tb.midi.time] <= tb.midi.now)
            SEQ
              tb.midi.event (t, loop)
              IF
                loop
                  SEQ
                    tb.midi.mark := tb.midi.track
                    tb.midi.mark.time := tb.midi.now
                TRUE
                  SKIP
        IF
          tb.midi.drums
            tb.drums (tb.midi.hits)
          TRUE
            SKIP
        tb.midi.hits := 0
        --}}}
        --{{{  when is the next one?
        next := -1
        SEQ t = 0 FOR tb.midi.parts
          VAL time IS tb.midi.track[t][tb.midi.time] :
          IF
            (time >= 0) AND ((next < 0) OR (time < next))
              next := time
            TRUE
              SKIP
        --}}}
        IF
          next >= 0
            --{{{  how long is that?
            VAL quarter IS ((tb.midi.tempo / 64) * 100) / tb.midi.percent :
            INT left, some :
            SEQ
              left := next - tb.midi.now
              WHILE left > 0
                SEQ
                  some := left
                  IF
                    some > 64
                      some := 64
                    TRUE
                      SKIP
                  left := left - some
                  tb.midi.rest := tb.midi.rest + (some * quarter)
                  tb.midi.due := tb.midi.due PLUS (tb.midi.rest / tb.midi.division)
                  tb.midi.rest := tb.midi.rest \ tb.midi.division
              tb.midi.now := next
            --}}}
          NOT tb.midi.again
            tb.midi.stop ()
          TRUE
            SEQ
              SEQ v = tb.midi.first FOR tb.midi.many
                IF
                  (tb.midi.note[v] < 0) OR tb.midi.legato[tb.midi.owner[v]]
                    SKIP                         -- legato goes on without a gap
                  TRUE
                    tb.midi.end.voice (v)
              tb.midi.track := tb.midi.mark
              tb.midi.now := tb.midi.mark.time
:
--}}}
