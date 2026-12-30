-- FIGHT.INC - guards and fencing. Included by HERO.INC, uses its variables
--
-- A guard is a digit in the level, it says how good he is: 1 can take two hits, 2 and 3
-- three, and they are faster and hold their sword up more often.
-- He wakes up if the novice is in the same row with a floor all the way between them.
-- Both use the same movements. A hit counts five pictures after the beginning of a.strike,
-- if the other one is near enough and does not hold his sword up (a.parry).

VAL reach IS 50 :                    -- pixels from feet to feet
VAL gap   IS 22 :                    -- nobody gets nearer
VAL hit.at IS 5 :                    -- picture of a.strike

INT g.dice :
--{{{  PROC g.random
PROC g.random (VAL INT n, INT result)
  -- 0 .. n - 1. Not PROC random: that one also flickers, as often as there are pictures
  SEQ
    g.dice := ((g.dice * 1309) + 13849) /\ #FFFF
    result := (g.dice >> 4) \ n
:
--}}}
--{{{  BOOL FUNCTION way.free
BOOL FUNCTION way.free (VAL INT x0, x1, r)
  -- good floors all the way, no wall, no closed gate
  BOOL result :
  VALOF
    INT c, last :
    SEQ
      c := x0 / tile.x
      last := x1 / tile.x
      IF
        c > last
          SEQ
            c := x1 / tile.x
            last := x0 / tile.x
        TRUE
          SKIP
      result := TRUE
      WHILE c <= last
        SEQ
          IF
            (NOT floor (c, r)) OR closed (c, r)
              result := FALSE
            (tile (c, r) = t.loose) OR (tile (c, r) = t.spikes)
              result := FALSE
            TRUE
              SKIP
          c := c + 1
    RESULT result
:
--}}}
--{{{  PROC find.foe
PROC find.foe ()
  -- the nearest guard the novice can fight with. foe.far: how far he is, + in front
  INT best :
  SEQ
    foe := -1
    foe.far := 0
    best := 171
    IF
      py = ((row * tile.y) + feet)
        SEQ i = 0 FOR guards
          INT d, away :
          SEQ
            d := (g.x[i] - px) * face
            away := d
            IF
              d < 0
                away := -d
              TRUE
                SKIP
            IF
              ((g.life[i] > 0) AND (g.row[i] = row)) AND (away < best)
                IF
                  way.free (px, g.x[i], row)
                    SEQ
                      foe := i
                      foe.far := d
                      best := away
                  TRUE
                    SKIP
              TRUE
                SKIP
      TRUE
        SKIP
:
--}}}
--{{{  PROC g.set
PROC g.set (VAL INT i, movement)
  SEQ
    g.an[i] := movement
    g.ix[i] := 0
:
--}}}
--{{{  PROC g.kill
PROC g.kill (VAL INT i)
  SEQ
    g.life[i] := 0
    g.dead[i] := TRUE
    g.set (i, a.die)
    thump.note := 35
    play.tune (m.won)
:
--}}}
--{{{  PROC g.move
PROC g.move (VAL INT i, way)
  -- he never leaves his floor and never steps on something dangerous
  INT new, c, sign :
  SEQ
    sign := way * g.face[i]
    new := g.x[i] + sign
    IF
      sign > 0
        c := (new + 10) / tile.x
      TRUE
        c := (new - 10) / tile.x
    INT d, before :
    SEQ
      d := new - px
      before := g.x[i] - px
      IF
        d < 0
          SEQ
            d := -d
            before := -before
        TRUE
          SKIP
      IF
        ((NOT floor (c, g.row[i])) OR closed (c, g.row[i])) OR ((tile (c, g.row[i]) = t.loose) OR (tile (c, g.row[i]) = t.spikes))
          SKIP
        ((row = g.row[i]) AND (lives > 0)) AND ((d < gap) AND (d < before))
          SKIP
        TRUE
          g.x[i] := new
:
--}}}
--{{{  PROC clash
PROC clash ()
  -- sword on sword
  SEQ
    play.tune (m.clash)
    play.hiss (6, 11000, 6)
:
--}}}
--{{{  PROC novice.hits
PROC novice.hits ()
  -- the strike of the novice
  IF
    (foe >= 0) AND ((foe.far > 0) AND (foe.far <= reach))
      IF
        (g.an[foe] = a.parry) AND (g.ix[foe] < 9)
          SEQ
            clash ()
            set (a.stunned)
        TRUE
          SEQ
            g.life[foe] := g.life[foe] - 1
            play.hiss (4, 5000, 5)
            thump.note := 44
            IF
              g.life[foe] = 0
                SEQ
                  g.kill (foe)
                  IF
                    lives < hearts                 -- that gives new courage
                      lives := lives + 1
                    TRUE
                      SKIP
              TRUE
                SEQ
                  g.set (foe, a.struck)
                  g.wait[foe] := (ticks /\ 7)      -- he hits back soon
    TRUE
      play.hiss (26, 9000, 9)
:
--}}}
--{{{  PROC guard.hits
PROC guard.hits (VAL INT i, VAL INT away)
  -- the strike of a guard
  IF
    ((away > 0) AND (away <= reach)) AND ((lives > 0) AND (g.row[i] = row))
      INT d :
      SEQ
        d := ((g.row[i] * tile.y) + feet) - py
        IF
          (d < 0) OR (d > 24)
            SKIP
          ((an = a.parry) AND (ix < 9)) AND (face <> g.face[i])
            SEQ
              clash ()
              g.set (i, a.stunned)
          (an = a.leave) OR (an = a.climb)
            SKIP
          TRUE
            SEQ
              hurt (1)
              play.hiss (4, 5000, 5)
              sheathed := FALSE
              IF
                d > 0
                  start.falling (0)
                lives = 0
                  set (a.die)
                TRUE
                  set (a.struck)
    TRUE
      play.hiss (26, 9000, 9)
:
--}}}
--{{{  PROC guard.thinks
PROC guard.thinks (VAL INT i, away, VAL BOOL sees)
  -- he stands ready: what next? away: + in front of him
  VAL skill IS g.skill[i] :
  INT r :
  SEQ
    g.random (100, r)
    IF
      NOT sees
        SEQ
          g.lost[i] := g.lost[i] + 1
          IF
            g.lost[i] > 60
              g.set (i, a.sheathe)
            TRUE
              SKIP
      away < 0
        g.set (i, a.turn)
      ((an = a.strike) AND (ix = 1)) AND (away <= (reach + 6))
        IF
          r < (25 + (13 * skill))
            g.set (i, a.parry)
          TRUE
            SKIP
      g.wait[i] > 0
        g.wait[i] := g.wait[i] - 1
      away > (reach - 6)
        IF
          way.free (px, g.x[i], row)
            g.set (i, a.forth)
          TRUE
            SKIP
      (away < (gap + 6)) AND (r < 30)
        g.set (i, a.back)
      TRUE
        SEQ
          IF
            r < (45 + (skill * 15))
              g.set (i, a.strike)
            r < 90
              SKIP
            TRUE
              g.set (i, a.back)
          g.random (20, r)
          g.wait[i] := (33 - (skill * 6)) + r
:
--}}}
--{{{  PROC guards.tick
PROC guards.tick ()
  SEQ i = 0 FOR guards
    INT away :
    BOOL sees :
    SEQ
      away := (px - g.x[i]) * g.face[i]
      sees := (foe = i) AND (lives > 0)
      IF
        sees
          g.lost[i] := 0
        TRUE
          SKIP
      CASE g.an[i]
        a.stand
          SEQ
            g.ix[i] := (g.ix[i] + 1) \ frames.of[a.stand]
            IF
              sees AND (away < 0)
                g.set (i, a.turn)
              sees
                SEQ
                  g.set (i, a.draw)
                  g.wait[i] := 12
                  play.tune (m.foe)
              TRUE
                SKIP
        a.ready
          SEQ
            g.ix[i] := (g.ix[i] + 1) \ frames.of[a.ready]
            guard.thinks (i, away, sees)
        a.die
          IF
            g.ix[i] < (frames.of[a.die] - 1)
              g.ix[i] := g.ix[i] + 1
            TRUE
              SKIP
        ELSE
          SEQ
            --{{{  the next picture. He lifts his arm slowly, so there is time to parry
            g.slow[i] := g.slow[i] + 1
            IF
              (g.an[i] = a.strike) AND ((g.ix[i] < 3) AND (g.slow[i] < (5 - g.skill[i])))
                SKIP
              TRUE
                SEQ
                  g.slow[i] := 0
                  g.ix[i] := g.ix[i] + 1
                  IF
                    g.ix[i] < frames.of[g.an[i]]
                      SEQ
                        INT way, one :
                        SEQ
                          way := frame.table[first.frame[g.an[i]] + g.ix[i]][1]
                          one := 1
                          IF
                            way < 0
                              SEQ
                                way := -way
                                one := -1
                            TRUE
                              SKIP
                          SEQ k = 0 FOR way
                            g.move (i, one)
                        IF
                          (g.an[i] = a.strike) AND (g.ix[i] = hit.at)
                            guard.hits (i, away)
                          TRUE
                            SKIP
                    g.an[i] = a.sheathe
                      g.set (i, a.stand)
                    g.an[i] = a.turn
                      SEQ
                        g.face[i] := -g.face[i]
                        IF
                          g.lost[i] = 0
                            g.set (i, a.ready)
                          TRUE
                            g.set (i, a.stand)
                    TRUE
                      g.set (i, a.ready)
            --}}}
:
--}}}
--{{{  PROC start.guards
PROC start.guards (VAL BOOL first)
  -- a guard who is beaten stays beaten if the novice has to try again
  SEQ
    foe := -1
    foe.far := 0
    sheathed := FALSE
    hit.used := TRUE
    want.hit := 0
    want.parry := 0
    g.dice := dice
    IF
      demo
        g.dice := 4711               -- the same fight each time
      TRUE
        SKIP
    SEQ i = 0 FOR guards
      SEQ
        IF
          first
            g.dead[i] := FALSE
          TRUE
            SKIP
        g.x[i] := (g.c[i] * tile.x) + 16
        g.face[i] := -1
        IF
          px > g.x[i]
            g.face[i] := 1
          TRUE
            SKIP
        g.life[i] := 3
        IF
          g.skill[i] = 1
            g.life[i] := 2
          TRUE
            SKIP
        g.wait[i] := 0
        g.slow[i] := 0
        g.lost[i] := 0
        g.set (i, a.stand)
        g.ix[i] := (i * 7) \ frames.of[a.stand]
        IF
          g.dead[i]
            SEQ
              g.life[i] := 0
              g.an[i] := a.die
              g.ix[i] := frames.of[a.die] - 1
          TRUE
            SKIP
:
--}}}
