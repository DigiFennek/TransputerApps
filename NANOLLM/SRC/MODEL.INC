-- MODEL.INC - reads the files of the model and distributes it
-- needs LLM.INC, hostio, the channels fs, ts and post

--{{{  PROC read.bytes
PROC read.bytes (VAL INT32 stream, [512]BYTE block, INT at, size, []BYTE to, BOOL ok)
  -- at, size: what is left in block
  INT done :
  SEQ
    done := 0
    WHILE ok AND (done < (SIZE to))
      IF
        at = size
          SEQ
            so.read (fs, ts, stream, size, block)
            at := 0
            ok := size > 0
        TRUE
          INT n :
          SEQ
            n := size - at
            IF
              n > ((SIZE to) - done)
                n := (SIZE to) - done
              TRUE
                SKIP
            [to FROM done FOR n] := [block FROM at FOR n]
            done := done + n
            at := at + n
:
--}}}
--{{{  PROC read.model
PROC read.model (VAL []BYTE name, [vocab][dim]REAL32 words,
                 [layers][dim]REAL32 look.norm, think.norm, [dim]REAL32 last.norm, BOOL ok)
  -- the layout of llama2.c: seven numbers, then one kind of matrix after the other
  [512]BYTE block :
  INT at, size, percent, done :
  INT32 stream :
  BYTE result :

  --{{{  PROC numbers
  PROC numbers ([]REAL32 row)
    []BYTE bytes RETYPES row :
    read.bytes (stream, block, at, size, bytes, ok)
  :
  --}}}
  --{{{  PROC send
  PROC send (VAL INT part, layer, row, VAL []REAL32 numbers)
    post ! o.row; part; layer; row; (SIZE numbers)::numbers
  :
  --}}}
  --{{{  PROC matrix
  PROC matrix (VAL INT part, first, rows, columns)
    [hidden]REAL32 row :
    SEQ layer = 0 FOR layers
      SEQ
        SEQ r = 0 FOR rows
          IF
            ok
              SEQ
                numbers ([row FROM 0 FOR columns])
                send (part, layer, first + r, [row FROM 0 FOR columns])
            TRUE
              SKIP
        done := done + (rows * columns)
        VAL now IS (done * 100) / 226560 :
        IF
          now >= (percent + 10)
            SEQ
              percent := now
              so.write.char (fs, ts, '.')
          TRUE
            SKIP
  :
  --}}}

  SEQ
    at := 0
    size := 0
    percent := 0
    done := 0
    so.open (fs, ts, name, spt.binary, spm.input, stream, result)
    ok := result = spr.ok
    IF
      ok
        [7]INT shape :
        BYTE closed :
        SEQ
          []BYTE bytes RETYPES shape :
          read.bytes (stream, block, at, size, bytes, ok)
          IF
            ok
              SEQ i = 0 FOR 7
                ok := ok AND (shape[i] = [dim, hidden, layers, heads, shared, vocab, longest][i])
            TRUE
              SKIP
          SEQ i = 0 FOR vocab
            IF
              ok
                SEQ
                  numbers (words[i])
                  send (part.words, 0, i, words[i])
              TRUE
                SKIP
          SEQ i = 0 FOR layers
            numbers (look.norm[i])
          matrix (part.qkv, 0, dim, dim)
          matrix (part.qkv, dim, half, dim)
          matrix (part.qkv, dim + half, half, dim)
          matrix (part.out, 0, dim, dim)
          SEQ i = 0 FOR layers
            numbers (think.norm[i])
          matrix (part.up, 0, hidden, dim)
          matrix (part.down, 0, dim, hidden)
          matrix (part.gate, 0, hidden, dim)
          numbers (last.norm)
          so.close (fs, ts, stream, closed)
      TRUE
        SKIP
:
--}}}
