-- PROTOCOL.INC - common definitions and protocols

VAL max.workers  IS 63 :

--{{{  pieces, + 8: black
VAL pawn   IS 1 :
VAL knight IS 2 :
VAL bishop IS 3 :
VAL rook   IS 4 :
VAL queen  IS 5 :
VAL king   IS 6 :
--}}}
--{{{  position: a block of words
VAL pos.board  IS 0 :                -- 64 pieces, a1, b1 .. h8
VAL pos.side   IS 64 :               -- 0: white, 1: black
VAL pos.castle IS 65 :               -- 1, 2: white short, long. 4, 8: black
VAL pos.ep     IS 66 :               -- square behind a pawn after its double step or 0
VAL pos.fifty  IS 67 :               -- half moves since the last capture or pawn move
VAL pos.known  IS 68 :               -- number of earlier positions, then their keys
VAL pos.keys   IS 69 :
VAL pos.size   IS pos.keys + 100 :
--}}}

--{{{  packets
-- Everything between the transputers is a packet: its route and a few words. The route is
-- made by the sender: 2 bits for each step, the link to be used. 1 is left at the target.
VAL packet.size IS 18 :

PROTOCOL PACKET IS INT; INT::[]INT : -- route; words. The first word is the kind of packet

VAL k.job      IS 1 :                -- to a worker
VAL k.stop     IS 2 :
VAL k.position IS 3 :
VAL k.result   IS 4 :                -- to the root
VAL k.ready    IS 5 :
VAL k.key      IS 6 :
VAL k.pieces   IS 7 :                -- to the display
VAL k.marks    IS 8 :
VAL k.text     IS 9 :
VAL k.cell     IS 10 :
VAL k.scale    IS 11 :
VAL k.window   IS 12 :               -- see PANEL.INC
VAL k.quit     IS 13 :
VAL k.slide    IS 14 :               -- sound of a moving piece
VAL k.turned   IS 15 :               -- 1: black is below, \/ 2: demo, \/ 4: last move
VAL k.line     IS 16 :               -- this line of the menu is bright
--}}}
--{{{  job: what a worker shall search
VAL job.kind   IS 0 :                -- k.job
VAL job.number IS 1 :
VAL job.back   IS 2 :                -- route for the result
VAL job.depth  IS 3 :
VAL job.alpha  IS 4 :
VAL job.beta   IS 5 :
VAL job.length IS 6 :                -- number of moves from the position to the job
VAL job.parts  IS 7 :                -- > 1: only one part of the moves of this position
VAL job.part   IS 8 :
VAL job.moves  IS 9 :
VAL line.max   IS 9 :
VAL job.size   IS job.moves + line.max :
--}}}
--{{{  stop: forget the job with this number
VAL stop.number IS 1 :
--}}}
--{{{  part of a position, answered with k.ready
-- The position is packed: 8 pieces in a word, then pos.side .. pos.keys + n
VAL part.back   IS 1 :               -- route for the answer
VAL part.first  IS 2 :               -- place of the first word
VAL part.words  IS 3 :
VAL part.max    IS packet.size - part.words :
VAL packed.size IS 8 + (pos.size - pos.side) :
--}}}
--{{{  result
VAL res.kind   IS 0 :                -- k.result
VAL res.worker IS 1 :                -- number of its transputer
VAL res.score  IS 2 :
VAL res.nodes  IS 3 :
VAL res.valid  IS 4 :                -- 0: stopped before the end
VAL res.length IS 5 :                -- best line, as far as known
VAL res.moves  IS 6 :
VAL pv.max     IS 8 :
VAL res.size   IS res.moves + pv.max :
--}}}

VAL infinite IS 32000 :
VAL mate     IS 30000 :              -- minus the number of half moves to the mate
VAL mates    IS 29000 :              -- scores above: somebody will be mated

PROTOCOL ANSWER IS [res.size]INT :
