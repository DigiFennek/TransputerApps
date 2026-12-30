-- LLM.INC - shape of the model and protocols

--{{{  the model stories260K
VAL dim     IS 64 :
VAL hidden  IS 172 :
VAL layers  IS 5 :
VAL heads   IS 8 :
VAL shared  IS 4 :                   -- heads for keys and values, each is used twice
VAL head    IS 8 :                   -- dim / heads
VAL half    IS 32 :                  -- shared * head
VAL vocab   IS 512 :                 -- pieces of text the model knows
VAL longest IS 512 :                 -- positions it was trained for
VAL shortest IS 128 :                -- less makes no story
--}}}
--{{{  memory of a worker
VAL pool.size IS 24500 :             -- for numbers of the model and for what it remembers
--}}}
--{{{  parts of the model, they are sent row by row
VAL part.qkv    IS 0 :               -- 64 rows q, 32 rows k, 32 rows v
VAL part.out    IS 1 :
VAL part.up     IS 2 :               -- w1
VAL part.gate   IS 3 :               -- w3
VAL part.down   IS 4 :               -- w2
VAL part.words  IS 5 :               -- the table of all pieces
VAL qkv.rows    IS 128 :             -- dim + half + half
--}}}
--{{{  steps, the root waits for the answer to each of them
VAL step.qkv    IS 0 :               -- answer: rows of query, key, value
VAL step.look   IS 1 :               -- sum: 64 numbers, 8 weights
VAL step.out    IS 2 :               -- rows
VAL step.think  IS 3 :               -- sum: 64 numbers
VAL step.words  IS 4 :               -- rows: how likely is each piece
VAL look.size   IS 80 :              -- dim + heads, a multiple of slice
--}}}

-- Numbers travel in slices: each transputer passes a slice on while the next one arrives.
-- So the way through the tree takes hardly longer than one link
VAL slice       IS 16 :
VAL slices.of   IS [4, 8, 4, 4, 4] :     -- for each step
VAL slices.sum  IS [0, 5, 0, 4, 0] :     -- in the answer, 0: rows

PROTOCOL ORDERS
  CASE
    o.row;  INT; INT; INT; INT::[]REAL32     -- part, layer, row, numbers
    o.step; [3]INT                           -- step, layer, position
    o.slice; [slice]REAL32                   -- after a step: all numbers in slices
:
PROTOCOL ANSWERS IS INT::[]REAL32 :
