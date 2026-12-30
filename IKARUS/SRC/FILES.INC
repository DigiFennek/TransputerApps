-- FILES.INC - which sceneries are there, and how a new one gets in

--{{{  PROC set.name
PROC set.name ([16]BYTE name, VAL []BYTE from)
  -- in capital letters, spaces behind it
  SEQ i = 0 FOR 16
    IF
      i >= (SIZE from)
        name[i] := ' '
      (from[i] >= 'a') AND (from[i] <= 'z')
        name[i] := BYTE ((INT from[i]) - 32)
      TRUE
        name[i] := from[i]
:
--}}}
--{{{  BOOL FUNCTION same.name
BOOL FUNCTION same.name (VAL [16]BYTE a, b)
  BOOL same :
  VALOF
    SEQ
      same := TRUE
      SEQ i = 0 FOR 16
        same := same AND (a[i] = b[i])
    RESULT same
:
--}}}
--{{{  PROC first.file
PROC first.file ([16]BYTE name)
  -- IKARUS OTHER.SCN, else IKARUS.SCN
  [256]BYTE line :
  INT length, from :
  BYTE result :
  BOOL point :
  SEQ
    set.name (name, "IKARUS.SCN")
    so.commandline (fs, ts, sp.short.commandline, length, line, result)
    IF
      result = spr.ok
        SEQ
          --{{{  the last word
          WHILE (length > 0) AND (line[length - 1] <= ' ')
            length := length - 1
          from := length
          WHILE (from > 0) AND (line[from - 1] > ' ')
            from := from - 1
          --}}}
          IF
            ((length - from) < 1) OR ((length - from) > 12)
              SKIP
            (line[from] = '/') OR (line[from] = '-')
              SKIP
            TRUE
              SEQ
                set.name (name, [line FROM from FOR length - from])
                point := FALSE
                SEQ i = 0 FOR 16
                  IF
                    name[i] = '.'
                      point := TRUE
                    TRUE
                      SKIP
                IF
                  point
                    SKIP
                  TRUE
                    [name FROM length - from FOR 4] := ".SCN"
      TRUE
        SKIP
    files := 1
    file.now := 0
    load.failed := FALSE
:
--}}}
--{{{  PROC find.files
PROC find.files ()
  -- all *.SCN of this directory, with the help of DOS. It needs some memory of the PC for
  -- that: a place behind the picture. file.name[0] stays the first one
  VAL dta IS dos.place + 64 :
  VAL pattern IS "**.SCN*#00" :
  [dos.interrupt.regs.size]BYTE regs, regs.out :
  BYTE carry, result :
  INT size :
  BOOL more :
  --{{{  PROC dos
  PROC dos (VAL INT ax, dx)
    SEQ
      SEQ i = 0 FOR dos.interrupt.regs.size
        regs[i] := 0(BYTE)
      regs[dos.interrupt.regs.ax] := BYTE (ax /\ #FF)
      regs[dos.interrupt.regs.ax + 1] := BYTE (ax >> 8)
      regs[dos.interrupt.regs.dx] := BYTE (dx /\ #FF)
      regs[dos.interrupt.regs.dx + 1] := BYTE (dx >> 8)
      regs[dos.interrupt.regs.ds + 1] := #A0(BYTE)
      dos.call.interrupt (fs, ts, #21(INT16), regs, carry, regs.out, result)
      more := (result = spr.ok) AND (carry = 0(BYTE))
  :
  --}}}
  SEQ
    dos.send.block (fs, ts, INT32 (video + dos.place), pattern, size, result)
    dos (#1A00, dta)
    dos (#4E00, dos.place)
    WHILE more AND (files < files.max)
      [14]BYTE raw :
      [16]BYTE name :
      INT length :
      SEQ
        dos.receive.block (fs, ts, INT32 ((video + dta) + #1E), size, raw, result)
        length := 0
        WHILE (length < 13) AND (raw[length] <> 0(BYTE))
          length := length + 1
        set.name (name, [raw FROM 0 FOR length])
        IF
          (length = 0) OR (same.name (name, file.name[0]))
            SKIP
          TRUE
            SEQ
              file.name[files] := name
              files := files + 1
        dos (#4F00, 0)
:
--}}}
--{{{  PROC show.title
PROC show.title (CHAN OF FRAME frames, CHAN OF EVENTS events, VAL BOOL begin, VAL INT start, time)
  -- begin: from the dark. Else wait until it was there for so many ticks of the PC, or until
  -- somebody presses a key, and then away with it
  TIMER clock :
  INT now :
  SEQ
    start.frame ()
    on.way := FALSE
    IF
      begin
        SEQ
          add.palette (title.palette, 0, 1, FALSE)
          show.canvas (frames, events, FALSE, 0, 0)
          fade (frames, events, title.palette, FALSE, 100)
      TRUE
        BOOL going :
        SEQ
          key.waits := 0
          key := -1
          buttons := 0
          clock ? now
          going := TRUE
          WHILE going
            SEQ
              add.questions (FALSE)
              ship (frames, events)
              wait.events (events)
              clock ? AFTER now PLUS 400
              clock ? now
              going := ((key < 0) AND (buttons = 0)) AND (((now MINUS start) / tick.length) < time)
          fade (frames, events, title.palette, FALSE, -50)
    frames ! 0; 0; 0; 0; 0::frame
:
--}}}
--{{{  PROC read.world
PROC read.world (VAL [16]BYTE name, VAL BOOL title.on, INT problem)
  INT length, time, start :
  BOOL title :
  BYTE result :
  TIMER clock :
  SEQ
    length := 0
    WHILE (length < 16) AND (name[length] <> ' ')
      length := length + 1
    start.world (problem)
    so.open (fs, ts, [name FROM 0 FOR length], spt.binary, spm.input, stream, result)
    IF
      result <> spr.ok
        problem := e.missing
      TRUE
        SEQ
          block.at := 0
          block.size := 0
          file.ok := TRUE
          read.records (problem, time, title)
          IF
            title AND ((problem = e.none) AND title.on)
              SEQ
                CHAN OF FRAME frames :
                CHAN OF EVENTS events :
                PRI PAR
                  sender (fs, ts, frames, events)
                  show.title (frames, events, TRUE, 0, 0)
                clock ? start
            TRUE
              SKIP
          BOOL again :
          SEQ
            again := title
            WHILE again AND (problem = e.none)
              INT other :
              read.records (problem, other, again)     -- a second title is not shown
          so.close (fs, ts, stream, result)
          IF
            title AND title.on
              CHAN OF FRAME frames :
              CHAN OF EVENTS events :
              PRI PAR
                sender (fs, ts, frames, events)
                show.title (frames, events, FALSE, start, time * 11)
            TRUE
              SKIP
          IF
            problem <> e.none
              SKIP
            (fliers = 0)
              problem := e.format
            TRUE
              finish.world (problem)
:
--}}}
--{{{  PROC change.world
PROC change.world ([4]CHAN OF PACKET to.child, VAL [4]BOOL child, VAL INT workers, INT problem)
  -- loads file number load. If that goes wrong, the old one comes back
  INT number :
  SEQ
    number := load
    read.world (file.name[number], NOT testing, problem)
    IF
      problem = e.none
        spread.world (to.child, child, workers, problem)
      TRUE
        SKIP
    load.failed := problem <> e.none
    IF
      load.failed AND (pictures > 0)
        SEQ
          number := file.now
          read.world (file.name[number], FALSE, problem)
          IF
            problem = e.none
              spread.world (to.child, child, workers, problem)
            TRUE
              SKIP
      TRUE
        SKIP
    file.now := number
:
--}}}
