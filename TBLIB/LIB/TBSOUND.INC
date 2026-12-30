-- TBSOUND.INC - music and sounds with the AdLib card (OPL2) of the PC through iserver
-- needs TBEXIT.INC, hostio.inc, msdos.inc, hostio.lib and msdos.lib, and the channels fs and ts
--
-- tb.sound.find first: is there a card? Then instruments and notes. They only go to a
-- queue, there are two ways to send it:
--   tb.sound.send      simple: waits for iserver after each number, tb.sound.some only
--                      sends a few registers, for programs in a hurry
--   tb.sound.packet    for programs that build the packets for iserver themselves,
--                      see ISERVER.INC of CHIPMAN: the numbers travel with the picture
-- At the end tb.exit, see TBEXIT.INC: tb.sound.find has put the silence on its list.
-- tb.sound.stop is for silence in the middle of a program.
--
-- tb.hiss is an instrument for all kinds of noise: the first operator feeds itself so strongly
-- that it loses its rhythm.
--
-- Channels 0 to 5 play notes, 6 to 8 are the drums.

--{{{  queue
VAL tb.queue.size IS 256 :
[tb.queue.size][2]INT tb.queue :     -- register, value
INT tb.first, tb.waiting :
[256]INT tb.known :                  -- what each register will be, -1: not known
BOOL tb.card :
--}}}
VAL tb.key.on IS #20 :
VAL tb.hiss IS [#21, #00, #F0, #00, #00,  #21, #3F, #F0, #06, #00,  #0E] :

--{{{  drums, for tb.drums
VAL tb.bass.drum IS #10 :
VAL tb.snare     IS #08 :
VAL tb.tom       IS #04 :
VAL tb.cymbal    IS #02 :
VAL tb.hihat     IS #01 :
--}}}

--{{{  PROC tb.opl
PROC tb.opl (VAL INT register, value)
  -- one register, only if it changes. If the queue is full the sound suffers, not the program
  IF
    tb.card AND ((tb.known[register] <> value) AND (tb.waiting < tb.queue.size))
      INT at :
      SEQ
        at := (tb.first + tb.waiting) \ tb.queue.size
        tb.queue[at][0] := register
        tb.queue[at][1] := value
        tb.waiting := tb.waiting + 1
        tb.known[register] := value
    TRUE
      SKIP
:
--}}}
--{{{  PROC tb.sound.packet
PROC tb.sound.packet (VAL INT part, []BYTE packet)
  -- the next register of the queue as two packets for iserver, 6 bytes each.
  -- part 0: number of the register, part 1: its value, then it is out of the queue
  VAL port IS #388 + part :
  SEQ
    packet[0] := 50(BYTE)                    -- sp.msdos
    packet[1] := dos.port.write.tag
    packet[2] := BYTE (port /\ #FF)
    packet[3] := BYTE (port >> 8)
    packet[4] := BYTE tb.queue[tb.first][part]
    packet[5] := 0(BYTE)
    IF
      part = 1
        SEQ
          tb.first := (tb.first + 1) \ tb.queue.size
          tb.waiting := tb.waiting - 1
      TRUE
        SKIP
:
--}}}
--{{{  PROC tb.sound.some
PROC tb.sound.some (VAL INT most)
  -- not more than this number of registers
  BYTE result :
  INT left :
  SEQ
    left := most
    WHILE (tb.waiting > 0) AND (left > 0)
      SEQ
        left := left - 1
        dos.port.write (fs, ts, #388(INT16), BYTE tb.queue[tb.first][0], result)
        dos.port.write (fs, ts, #389(INT16), BYTE tb.queue[tb.first][1], result)
        tb.first := (tb.first + 1) \ tb.queue.size
        tb.waiting := tb.waiting - 1
:
--}}}
--{{{  PROC tb.sound.send
PROC tb.sound.send ()
  -- all that waits
  tb.sound.some (tb.queue.size)
:
--}}}
--{{{  silence
-- registers: first, count, value. The order matters: a level of zero means loud, and with a
-- release of zero a note never ends. So first all levels down, that is silent at once, then
-- the fastest release, all notes and the drums end, and after that the rest
VAL tb.silence IS [[#40, 22, #3F], [#80, 22, #FF], [#B0, 9, 0], [#BD, 1, 0],
                   [#01, #3F, 0], [#60, 22, 0], [#A0, 9, 0], [#C0, 9, 0], [#E0, 22, 0]] :
--}}}
--{{{  PROC tb.sound.stop
PROC tb.sound.stop ()
  IF
    tb.card
      SEQ
        tb.first := 0                        -- what still waits is not played any more
        tb.waiting := 0
        SEQ i = 0 FOR SIZE tb.silence
          SEQ r = tb.silence[i][0] FOR tb.silence[i][1]
            SEQ
              tb.known[r] := -1              -- send it in any case
              tb.opl (r, tb.silence[i][2])
        tb.sound.send ()                     -- less than the queue can hold
    TRUE
      SKIP
:
--}}}
--{{{  PROC tb.sound.find
PROC tb.sound.find (BOOL found)
  -- the card has a timer, that is how everybody looks for it
  --{{{  PROC now
  PROC now (VAL INT register, value)
    BYTE result :
    SEQ
      dos.port.write (fs, ts, #388(INT16), BYTE register, result)
      dos.port.write (fs, ts, #389(INT16), BYTE value, result)
  :
  --}}}
  BYTE before, after, result :
  TIMER clock :
  INT time :
  SEQ
    now (4, #60)                             -- stop both timers
    now (4, #80)
    dos.port.read (fs, ts, #388(INT16), before, result)
    now (2, #FF)                             -- the first one ends after 80 microseconds
    now (4, #21)
    clock ? time
    clock ? AFTER time PLUS 16               -- a millisecond
    dos.port.read (fs, ts, #388(INT16), after, result)
    now (4, #60)
    now (4, #80)
    found := (((INT before) /\ #E0) = 0) AND (((INT after) /\ #E0) = #C0)
    tb.card := found
    tb.first := 0
    tb.waiting := 0
    SEQ i = 0 FOR SIZE tb.known
      tb.known[i] := -1
    tb.sound.stop ()
    tb.exit.remove (tb.exit.sound)
    IF
      found
        SEQ i = 0 FOR SIZE tb.silence
          tb.exit.add.ports (tb.exit.sound, #388, tb.silence[i][0], tb.silence[i][1], tb.silence[i][2])
      TRUE
        SKIP
    tb.opl (1, #20)                          -- allow all wave forms
:
--}}}
--{{{  PROC tb.instrument
PROC tb.instrument (VAL INT channel, VAL [11]INT values)
  -- values: registers #20, #40, #60, #80 and #E0 of the first operator, the same of the
  -- second, then #C0
  VAL place IS [0, 1, 2, 8, 9, 10, 16, 17, 18] :
  VAL base  IS [#20, #40, #60, #80, #E0] :
  SEQ
    SEQ i = 0 FOR 5
      SEQ
        tb.opl (base[i] + place[channel], values[i])
        tb.opl (base[i] + (place[channel] + 3), values[5 + i])
    tb.opl (#C0 + channel, values[10])
:
--}}}
--{{{  PROC tb.pitch
PROC tb.pitch (VAL INT channel, note, detune)
  -- plays this note. If the channel already plays, only the pitch changes
  -- note: 69 is a', 12 more are an octave
  VAL numbers IS [345, 365, 387, 410, 435, 460, 488, 517, 547, 580, 615, 651] :
  VAL f IS numbers[note \ 12] + detune :
  SEQ
    tb.opl (#A0 + channel, f /\ #FF)
    tb.opl (#B0 + channel, ((((note / 12) - 1) << 2) \/ (f >> 8)) \/ tb.key.on)
:
--}}}
--{{{  PROC tb.hertz
PROC tb.hertz (VAL INT channel, tenths)
  -- like tb.pitch, for everything that is not music. tenths: 4400 is a', at most 60000
  INT f, block :
  SEQ
    f := (tenths * 8639) >> 12               -- of 49716 Hz / 2 to the power of 20
    block := 0
    WHILE f > 1023
      SEQ
        f := f >> 1
        block := block + 1
    tb.opl (#A0 + channel, f /\ #FF)
    tb.opl (#B0 + channel, ((block << 2) \/ (f >> 8)) \/ tb.key.on)
:
--}}}
--{{{  PROC tb.level
PROC tb.level (VAL INT channel, level)
  -- 0: loud .. 63: nearly nothing, 8 more are half as loud
  VAL place IS [3, 4, 5, 11, 12, 13] :
  IF
    level < 0
      tb.opl (#40 + place[channel], 0)
    level > 63
      tb.opl (#40 + place[channel], 63)
    TRUE
      tb.opl (#40 + place[channel], level)
:
--}}}
--{{{  PROC tb.release
PROC tb.release (VAL INT channel)
  -- the note fades
  INT old :
  SEQ
    old := tb.known[#B0 + channel]
    IF
      (old >= 0) AND ((old /\ tb.key.on) <> 0)
        tb.opl (#B0 + channel, old /\ (~ tb.key.on))
      TRUE
        SKIP
:
--}}}
--{{{  PROC tb.strike
PROC tb.strike (VAL INT channel, note, detune)
  -- a new note, even if it is the same as before
  SEQ
    tb.release (channel)
    tb.pitch (channel, note, detune)
:
--}}}
--{{{  PROC tb.drums
VAL tb.rhythm IS #E0 :               -- five drums, and deep vibrato and tremolo
PROC tb.drums (VAL INT hits)
  IF
    hits <> 0
      SEQ
        tb.opl (#BD, tb.rhythm)
        tb.opl (#BD, tb.rhythm \/ hits)
    TRUE
      SKIP
:
--}}}
--{{{  PROC tb.drum.set
PROC tb.drum.set ()
  -- from ADLIB.OCC by Stefan
  VAL set IS [[#30,#01], [#33,#01], [#50,#08], [#53,#03], [#70,#F6], [#73,#F6],    -- bass
              [#90,#F7], [#93,#F7], [#C6,#08],
              [#31,#01], [#51,#0A], [#71,#F9], [#91,#F9],                         -- hi-hat
              [#34,#01], [#54,#02], [#74,#F7], [#94,#F7],                         -- snare
              [#32,#05], [#52,#04], [#72,#F6], [#92,#F6],                         -- tom
              [#35,#01], [#55,#08], [#75,#F5], [#95,#F5],                         -- cymbal
              [#A6,#59], [#B6,#05], [#A7,#00], [#B7,#0E], [#A8,#44], [#B8,#0A],   -- pitch
              [#BD,tb.rhythm]] :
  SEQ i = 0 FOR SIZE set
    tb.opl (set[i][0], set[i][1])
:
--}}}
