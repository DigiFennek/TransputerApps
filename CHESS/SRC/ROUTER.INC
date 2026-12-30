-- ROUTER.INC - passes packets on, runs on each transputer
-- needs PROTOCOL.INC, TBNET.INC and the constant places: room for so many packets
--
-- The router does not know anything about the network, each packet brings its route along.
-- It takes every packet at once, so packets never wait for each other in a circle.

--{{{  PROC sender
PROC sender (CHAN OF INT request, CHAN OF PACKET in, out)
  -- one for each link: gets a packet from the router when the link is free
  [packet.size]INT packet :
  INT route, size :
  WHILE TRUE
    SEQ
      request ! 0
      in ? route; size::packet
      out ! route; size::packet
:
--}}}
--{{{  PROC router
PROC router (VAL [n.size]INT line, [4]CHAN OF PACKET in, out, CHAN OF PACKET from.here, to.here)
  -- line: of this transputer in the table of the network
  VAL here IS 4 :                    -- number of the way to the own process, 0 .. 3: links
  --{{{  PROC centre
  PROC centre ([4]CHAN OF PACKET in, CHAN OF PACKET from.here,
               [5]CHAN OF INT request, [5]CHAN OF PACKET ready)
    [places][packet.size]INT store :
    [places]INT size, route, next :
    [5]INT first, last :             -- a chain of packets for each way out, -1: empty
    [4]BOOL wired :                  -- is there somebody at this link?
    INT free, n, any :               -- chain of free places. n: the first of them
    --{{{  PROC accept
    PROC accept ()
      -- there is a new packet at place n
      INT way :
      SEQ
        IF
          route[n] = 1
            way := here
          TRUE
            SEQ
              way := route[n] /\ 3
              route[n] := route[n] >> 2
        free := next[n]
        next[n] := -1
        IF
          first[way] < 0
            first[way] := n
          TRUE
            next[last[way]] := n
        last[way] := n
        n := free
    :
    --}}}
    SEQ
      SEQ i = 0 FOR places
        next[i] := i + 1
      next[places - 1] := -1
      n := 0
      SEQ i = 0 FOR 5
        SEQ
          first[i] := -1
          last[i] := -1
      SEQ i = 0 FOR 4
        wired[i] := line[n.wires + i] >= 0
      WHILE TRUE
        ALT
          ALT i = 0 FOR 5
            (first[i] >= 0) & request[i] ? any
              INT p :
              SEQ
                p := first[i]
                ready[i] ! route[p]; size[p]::store[p]
                first[i] := next[p]
                next[p] := n
                n := p
          ((n >= 0) AND wired[0]) & in[0] ? route[n]; size[n]::store[n]
            accept ()
          ((n >= 0) AND wired[1]) & in[1] ? route[n]; size[n]::store[n]
            accept ()
          ((n >= 0) AND wired[2]) & in[2] ? route[n]; size[n]::store[n]
            accept ()
          ((n >= 0) AND wired[3]) & in[3] ? route[n]; size[n]::store[n]
            accept ()
          (n >= 0) & from.here ? route[n]; size[n]::store[n]
            accept ()
  :
  --}}}
  [5]CHAN OF INT request :
  [5]CHAN OF PACKET ready :
  PAR
    centre (in, from.here, request, ready)
    sender (request[0], ready[0], out[0])
    sender (request[1], ready[1], out[1])
    sender (request[2], ready[2], out[2])
    sender (request[3], ready[3], out[3])
    sender (request[4], ready[4], to.here)
:
--}}}
