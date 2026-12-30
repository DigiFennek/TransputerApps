-- ENGINE.INC - one worker: gets a position and a line of moves, and searches from there
-- needs PROTOCOL.INC

--{{{  PROC engine
PROC engine (VAL INT id, CHAN OF PACKET in, out)
  VAL max.undo  IS 192 :
  VAL max.moves IS 1280 :

  #INCLUDE "rules.inc"
  #INCLUDE "evaluate.inc"
  #INCLUDE "search.inc"

  [packed.size]INT packed :
  [pos.size]INT position :
  [packet.size]INT packet :
  [res.size]INT result :
  INT route, size, score, cancelled :
  SEQ
    init.rules ()
    init.search ()
    SEQ i = 0 FOR packed.size
      packed[i] := 0
    cancelled := -1
    WHILE TRUE
      SEQ
        in ? route; size::packet
        CASE packet[0]
          k.position
            --{{{  a part of the position
            SEQ
              SEQ i = part.words FOR size - part.words
                packed[(packet[part.first] + i) - part.words] := packet[i]
              result[res.kind] := k.ready
              out ! packet[part.back]; 1::result
            --}}}
          k.stop
            cancelled := packet[stop.number]   -- maybe it was faster than its job
          k.job
            --{{{  search
            [packet.size]INT job :
            SEQ
              job := packet
              SEQ i = 0 FOR 64
                position[pos.board + i] := (packed[i >> 3] >> ((i /\ 7) * 4)) /\ 15
              SEQ i = 0 FOR pos.size - pos.side
                position[pos.side + i] := packed[8 + i]
              set.position (position)
              SEQ i = 0 FOR job[job.length]
                make (job[job.moves + i])
              nodes := 0
              moves.end := 0
              pv.length[0] := 0
              score := 0
              IF
                cancelled = job[job.number]
                  stopped := TRUE
                TRUE
                  search (job[job.depth], job[job.alpha], job[job.beta],
                          job[job.parts], job[job.part], job[job.number], score, in)
              --{{{  mates are counted from the position, not from the job
              IF
                score > mates
                  score := score - job[job.length]
                score < (-mates)
                  score := score + job[job.length]
                TRUE
                  SKIP
              --}}}
              result[res.kind] := k.result
              result[res.worker] := id
              result[res.score] := score
              result[res.nodes] := nodes
              IF
                stopped
                  result[res.valid] := 0
                TRUE
                  result[res.valid] := 1
              result[res.length] := pv.length[0]
              SEQ i = 0 FOR pv.max
                IF
                  i < pv.length[0]
                    result[res.moves + i] := pv[0][i]
                  TRUE
                    result[res.moves + i] := 0
              -- the master has already chosen the way back
              out ! job[job.back]; res.size::result
            --}}}
          ELSE
            SKIP
:
--}}}
