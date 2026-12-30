-- SHAPES.INC - the polygons of all workers, sorted, back to all workers
-- needs PROTOCOL.INC, VIEW.INC and SCREEN.INC
--
-- Two pictures are on their way: while the workers draw one, they and the root already do the
-- geometry of the next one. So there are two of everything

VAL shapes.max IS 14000 :            -- words, IKARUS.SCN needs about 6000
INT pictures, seconds :               -- how many until now
[2][shapes.max + packet.max]INT shapes :
[2][items.max]INT chunk.first, chunk.last :  -- of each item, -1: none
[2]INT items.of :                    -- how many items
[2][p.size]INT panel.of :            -- the last packet: state of the cockpit
[2]BOOL fog :                        -- is he inside of a cloud?

[items.max]INT nobody, nothing :     -- all -1, all 0
[items.max]INT time.of :             -- how long the workers needed for each item
[2][64]INT told :                    -- drawing and showing, new
--{{{  PROC start.picture
PROC start.picture (VAL INT which, VAL BOOL all)
  -- what the workers have to know at the end of this picture. all: send all lines
  VAL [h.size]INT f IS fly[0] :
  INT flags :
  SEQ
    --{{{  flags
    flags := 0
    IF
      (view.mode = front.view) AND (f[h.crash] <> 0)
        flags := flags \/ f.cracks
      TRUE
        SKIP
    IF
      (view.mode = front.view) AND cockpit.on
        flags := flags \/ f.panel
      TRUE
        SKIP
    IF
      pilot.on
        flags := flags \/ f.pilot
      land.me
        flags := flags \/ f.landing
      TRUE
        SKIP
    IF
      f[h.power] = 0
        flags := flags \/ f.off
      TRUE
        SKIP
    IF
      all
        flags := flags \/ f.all
      TRUE
        SKIP
    --}}}
    panel.of[which] := [d.panel, flags, f[h.a], f[h.b], f[h.c], f[h.speed], f[h.climb], f[h.power],
                        f[h.y], f[h.fuel], f[h.dir.x], f[h.dir.y]]
    --{{{  displayCloudFog
    fog[which] := FALSE
    IF
      (NOT clouds) OR (((eye.ax < 0) OR (eye.ax >= areas)) OR ((eye.az < 0) OR (eye.az >= areas)))
        SKIP
      TRUE
        fog[which] := (cloud.map[eye.ax][eye.az] <> 0) AND ((eye.y > 7000) AND (eye.y < 9000))
    --}}}
    chunk.first[which] := nobody
    drawing := told[0]
    showing := told[1]
    --{{{  how long did the parts take? About the same it will be in the next picture
    IF
      (pictures /\ 3) = 0
        VAL []INT mine IS [item.part FROM 0 FOR items] :
        VAL []INT time IS time.of :
        [][2]INT part IS part.of :
        INT sum :
        SEQ
          SEQ i = 0 FOR items
            part[mine[i]][1] := 0
          sum := 0
          SEQ i = 0 FOR items
            INT cost IS part[mine[i]][1] :
            VAL t IS time[i] + 2 :
            SEQ
              sum := sum + t
              IF
                t > cost                     -- an object can be in more than one area
                  cost := t
                TRUE
                  SKIP
          work := sum
      TRUE
        SKIP
    time.of := nothing
    --}}}
:
--}}}
--{{{  PROC take.packets
PROC take.packets ([4]CHAN OF PACKET from.child, VAL [4]BOOL child, VAL INT workers, VAL BOOL runs,
                   []INT shapes, first, last, time)
  -- the shapes of this picture and, with runs, the lines of the one before, from all workers
  INT size, used, waiting :
  SEQ
    used := 0
    waiting := workers
    IF
      runs
        waiting := workers + workers
      TRUE
        SKIP
    WHILE waiting > 0
      SEQ
        ALT i = 0 FOR 4
          child[i] & from.child[i] ? size::[shapes FROM used FOR packet.max]
            SKIP
        CASE shapes[used]
          u.done
            SEQ
              told[shapes[used + 3]][shapes[used + 1]] := shapes[used + 2]
              waiting := waiting - 1
          u.runs
            put.runs ([shapes FROM used FOR size])
          u.shapes
            --{{{  chunks: number of the item, words, shapes. The number makes place for the next chunk
            INT at, end :
            SEQ
              at := used + 1
              end := used + size
              WHILE at < end
                INT number :
                SEQ
                  number := shapes[at]
                  shapes[at] := -1
                  IF
                    first[number] < 0
                      first[number] := at
                    TRUE
                      shapes[last[number]] := at
                  last[number] := at
                  time[number] := time[number] + shapes[at + 2]
                  at := (at + 3) + shapes[at + 1]
              IF
                end <= shapes.max
                  used := end
                TRUE
                  SKIP                       -- too many, never seen
            --}}}
:
--}}}
--{{{  PROC send.shapes
PROC send.shapes ([4]CHAN OF PACKET to.child, VAL [4]BOOL child, VAL INT which, VAL []INT shapes, first)
  -- from far to near, then the state of the cockpit
  [packet.max]INT words :
  INT size :
  SEQ
    words[0] := d.shapes
    size := 1
    SEQ i = 0 FOR items.of[which]
      INT at :
      SEQ
        at := first[i]
        WHILE at >= 0
          INT n :
          SEQ
            n := shapes[at + 1]
            IF
              (size + n) > packet.max
                SEQ
                  broadcast (to.child, child, [words FROM 0 FOR size])
                  size := 1
              TRUE
                SKIP
            [words FROM size FOR n] := [shapes FROM at + 3 FOR n]
            size := size + n
            at := shapes[at]
    IF
      fog[which]
        SEQ
          broadcast (to.child, child, [words FROM 0 FOR size])
          size := 7
          words[1] := (s.poly \/ (4 << 8)) \/ (199 << 24)
          words[2] := #01CF01CF
          words[3] := 0
          words[4] := 319
          words[5] := 319 \/ (199 << 16)
          words[6] := 199 << 16
      TRUE
        SKIP
    broadcast (to.child, child, [words FROM 0 FOR size])
    broadcast (to.child, child, panel.of[which])
:
--}}}
--{{{  PROC both
PROC both ([4]CHAN OF PACKET from.child, to.child, VAL [4]BOOL child, VAL INT workers, VAL BOOL ready,
           VAL INT next.one, []INT shapes, first, last, time, VAL []INT old.shapes, old.first)
  -- the workers draw the old picture, if there is one, and everybody prepares the next one
  CHAN OF PACKET post, next.post :
  CHAN OF BOOL ask :
  PRI PAR
    PAR                                      -- whatever comes or goes is more urgent
      --{{{  to the workers: first the shapes, then what is to be seen in the next picture
      [packet.max]INT words :
      INT size :
      SEQ
        IF
          ready
            send.shapes (to.child, child, 1 - next.one, old.shapes, old.first)
          TRUE
            SKIP
        words[0] := d.view
        WHILE words[0] <> d.go
          SEQ
            ask ! TRUE
            next.post ? size::words
            broadcast (to.child, child, [words FROM 0 FOR size])
      --}}}
      --{{{  a queue, so nobody has to wait for the links
      VAL room IS 24 :
      [room][packet.max]INT queue :
      [room]INT length :
      INT in, out :
      BOOL any, going :
      SEQ
        in := 0
        out := 0
        going := TRUE
        WHILE going
          ALT
            (in < room) & post ? length[in]::queue[in]
              in := in + 1
            (out < in) & ask ? any
              SEQ
                next.post ! length[out]::queue[out]
                going := queue[out][0] <> d.go
                out := out + 1
      --}}}
      take.packets (from.child, child, workers, ready, shapes, first, last, time)
    show.world (post, workers)
:
--}}}
