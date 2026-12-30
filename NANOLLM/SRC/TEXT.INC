-- TEXT.INC - text to pieces and back
-- needs MODEL.INC

VAL piece.start IS 1 :               -- a story begins, also the end of the one before
VAL text.size   IS 16 * 1024 :
[text.size]BYTE text :               -- all pieces one after the other
[vocab]INT text.at, text.length :
[vocab]REAL32 text.score :

--{{{  PROC read.words
PROC read.words (VAL []BYTE name, BOOL ok)
  [512]BYTE block :
  INT at, size, used, value :
  INT32 stream :
  BYTE result :
  SEQ
    at := 0
    size := 0
    used := 0
    so.open (fs, ts, name, spt.binary, spm.input, stream, result)
    ok := result = spr.ok
    IF
      ok
        SEQ
          [4]BYTE bytes RETYPES value :
          read.bytes (stream, block, at, size, bytes, ok)
          SEQ i = 0 FOR vocab
            IF
              ok
                SEQ
                  [4]BYTE bytes RETYPES text.score[i] :
                  read.bytes (stream, block, at, size, bytes, ok)
                  [4]BYTE bytes RETYPES value :
                  read.bytes (stream, block, at, size, bytes, ok)
                  ok := ok AND ((value >= 0) AND ((used + value) <= text.size))
                  IF
                    ok
                      SEQ
                        text.at[i] := used
                        text.length[i] := value
                        read.bytes (stream, block, at, size, [text FROM used FOR value], ok)
                        used := used + value
                    TRUE
                      SKIP
              TRUE
                SKIP
          so.close (fs, ts, stream, result)
      TRUE
        SKIP
:
--}}}
--{{{  PROC find.piece
PROC find.piece (VAL []BYTE wanted, INT piece)
  -- piece: -1 if there is none
  VAL n IS SIZE wanted :
  INT i :
  SEQ
    piece := -1
    i := 0
    WHILE i < vocab
      SEQ
        IF
          text.length[i] <> n
            SKIP
          n = 0
            SKIP
          text[text.at[i]] <> wanted[0]
            SKIP
          TRUE
            INT k :
            SEQ
              k := 1
              WHILE (k < n) AND (text[text.at[i] + k] = wanted[k])
                k := k + 1
              IF
                k = n
                  SEQ
                    piece := i
                    i := vocab
                TRUE
                  SKIP
        i := i + 1
:
--}}}
--{{{  PROC to.pieces
PROC to.pieces (VAL []BYTE line, []INT pieces, INT number)
  -- begins with single letters, then joins the neighbours with the best score
  VAL none IS -1 :
  --{{{  PROC look
  PROC look (VAL INT a, b, INT both)
    -- is there a piece for a and b together?
    [64]BYTE joined :
    VAL n IS text.length[a] :
    VAL m IS text.length[b] :
    IF
      (n + m) > 64
        both := none
      TRUE
        SEQ
          [joined FROM 0 FOR n] := [text FROM text.at[a] FOR n]
          [joined FROM n FOR m] := [text FROM text.at[b] FOR m]
          find.piece ([joined FROM 0 FOR n + m], both)
  :
  --}}}
  [longest]INT join :                -- for each piece: together with the next one
  BOOL more :
  SEQ
    pieces[0] := piece.start
    number := 1
    IF
      (SIZE line) > 0
        --{{{  letters. The text begins with a space
        SEQ
          find.piece (" ", pieces[1])
          IF
            pieces[1] = none
              pieces[1] := (INT ' ') + 3
            TRUE
              SKIP
          number := 2
          SEQ i = 0 FOR SIZE line
            IF
              number < (SIZE pieces)
                INT piece :
                SEQ
                  find.piece ([line FROM i FOR 1], piece)
                  IF
                    piece = none
                      piece := (INT line[i]) + 3
                    TRUE
                      SKIP
                  pieces[number] := piece
                  number := number + 1
              TRUE
                SKIP
        --}}}
      TRUE
        SKIP
    SEQ i = 1 FOR number - 1
      IF
        i < (number - 1)
          look (pieces[i], pieces[i + 1], join[i])
        TRUE
          join[i] := none
    join[0] := none
    more := TRUE
    WHILE more
      INT best :
      SEQ
        best := none
        SEQ i = 1 FOR number - 1
          IF
            join[i] = none
              SKIP
            best = none
              best := i
            text.score[join[i]] > text.score[join[best]]
              best := i
            TRUE
              SKIP
        IF
          best = none
            more := FALSE
          TRUE
            SEQ
              pieces[best] := join[best]
              number := number - 1
              SEQ i = best + 1 FOR (number - 1) - best
                SEQ
                  pieces[i] := pieces[i + 1]
                  join[i] := join[i + 1]
              IF
                best > 1
                  look (pieces[best - 1], pieces[best], join[best - 1])
                TRUE
                  SKIP
              IF
                best < (number - 1)
                  look (pieces[best], pieces[best + 1], join[best])
                TRUE
                  join[best] := none
:
--}}}
--{{{  PROC plain
PROC plain (VAL []BYTE word, []BYTE simple, INT size)
  -- The model writes UTF-8, DOS does not know that: curly quotes, dashes and accents become
  -- ASCII. The result is never longer. Bytes that are not UTF-8 stay, they come from the keyboard
  VAL latin IS "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty" :
  VAL length IS SIZE word :
  INT i :
  --{{{  INT FUNCTION next
  INT FUNCTION next (VAL INT at)
    -- the six bits of a byte that continues a letter, -1: it is another byte
    INT bits :
    VALOF
      IF
        at >= length
          bits := -1
        ((INT word[at]) /\ #C0) = #80
          bits := (INT word[at]) /\ #3F
        TRUE
          bits := -1
      RESULT bits
  :
  --}}}
  SEQ
    size := 0
    i := 0
    WHILE i < length
      INT c, one, two, code :
      BYTE sign :
      SEQ
        c := INT word[i]
        one := next (i + 1)
        two := next (i + 2)
        sign := word[i]
        IF
          ((c /\ #E0) = #C0) AND (one >= 0)
            --{{{  two bytes
            SEQ
              code := ((c /\ #1F) << 6) \/ one
              IF
                (code >= #C0) AND (code <= #FF)
                  sign := latin[code - #C0]
                code = #A0
                  sign := ' '
                code = #B4
                  sign := '*''
                (code = #AB) OR (code = #BB)
                  sign := '"'
                TRUE
                  sign := '?'
              i := i + 2
            --}}}
          ((c /\ #F0) = #E0) AND ((one >= 0) AND (two >= 0))
            --{{{  three bytes
            SEQ
              code := (((c /\ #0F) << 12) \/ (one << 6)) \/ two
              IF
                ((code >= #2018) AND (code <= #201B)) OR (code = #2032)
                  sign := '*''
                ((code >= #201C) AND (code <= #201F)) OR (code = #2033)
                  sign := '"'
                (code >= #2010) AND (code <= #2015)
                  sign := '-'
                code = #2026
                  SEQ
                    simple[size] := '.'
                    simple[size + 1] := '.'
                    size := size + 2
                    sign := '.'
                TRUE
                  sign := '?'
              i := i + 3
            --}}}
          ((c /\ #F8) = #F0) AND (((one >= 0) AND (two >= 0)) AND (next (i + 3) >= 0))
            SEQ
              sign := '?'
              i := i + 4
          TRUE
            i := i + 1
        simple[size] := sign
        size := size + 1
:
--}}}
--{{{  PROC end.word
PROC end.word (INT column, [80]BYTE word, INT length)
  [80]BYTE simple :
  INT size :
  SEQ
    plain ([word FROM 0 FOR length], simple, size)
    IF
      (column + size) > 78
        SEQ
          so.write.nl (fs, ts)
          column := 0
      TRUE
        SKIP
    so.write.string (fs, ts, [simple FROM 0 FOR size])
    column := column + size
    length := 0
:
--}}}
--{{{  PROC write.piece
PROC write.piece (VAL INT before, piece, INT column, [80]BYTE word, INT length)
  -- shows text word by word, so that no word is cut at the end of the line
  -- word, length: the letters that wait for the end of their word
  --{{{  PROC letter
  PROC letter (VAL BYTE c)
    IF
      c = '*n'
        SEQ
          end.word (column, word, length)
          so.write.nl (fs, ts)
          column := 0
      c = ' '
        SEQ
          end.word (column, word, length)
          IF
            column > 0
              SEQ
                so.write.char (fs, ts, ' ')
                column := column + 1
            TRUE
              SKIP
      (INT c) < 32
        SKIP
      TRUE
        SEQ
          IF
            ((length >= 70) AND ((INT c) < 128)) OR (length = 80)     -- not within a letter
              end.word (column, word, length)
            TRUE
              SKIP
          word[length] := c
          length := length + 1
  :
  --}}}
  --{{{  INT FUNCTION hex
  INT FUNCTION hex (VAL BYTE c)
    INT n :
    VALOF
      IF
        c <= '9'
          n := (INT c) - (INT '0')
        TRUE
          n := ((INT c) - (INT 'A')) + 10
      RESULT n /\ 15
  :
  --}}}

  VAL n IS text.length[piece] :
  VAL at IS text.at[piece] :
  IF
    (n = 6) AND ((text[at] = '<') AND (text[at + 1] = '0'))
      letter (BYTE ((hex (text[at + 3]) << 4) \/ hex (text[at + 4])))   -- <0x41>
    TRUE
      SEQ i = 0 FOR n
        IF
          (i = 0) AND ((before = piece.start) AND (text[at] = ' '))
            SKIP
          TRUE
            letter (text[at + i])
:
--}}}
