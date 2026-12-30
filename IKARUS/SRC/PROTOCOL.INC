-- PROTOCOL.INC - what the root and the workers tell each other
--
-- Everything goes in packets of words, the first one says what it is. Packets of the root
-- reach all workers in the same order. The memory of the workers is planned by the root, they
-- only keep what they are told: their lines of the picture, the textures, the panel and some
-- objects of the scenery.
--
-- One picture:
--   root      d.view, d.steps, d.items ..   where is the observer, what is to be seen
--   workers   u.shapes .. u.done            the visible polygons as they are on the screen
--   root      d.shapes ..                   all of them, sorted from far to near
--   root      d.panel                       that was all, and the state of the cockpit
--   workers   u.runs .. u.done              the parts of their lines that have changed

VAL packet.max IS 256 :              -- words
PROTOCOL PACKET IS INT::[]INT :

--{{{  from the root
VAL d.setup   IS 1 :                 -- shares, lines, texture table and panel start empty
VAL d.store   IS 2 :                 -- who, place in the store, words ..
VAL d.texture IS 3 :                 -- number, place in the store, width, height
VAL d.view    IS 4 :                 -- position, angles, hide, dots per visit: x and z of the areas
VAL d.steps   IS 5 :                 -- first step, steps ..
VAL d.items   IS 6 :                 -- number of the first item, items ..
VAL d.shapes  IS 7 :                 -- shapes ..
VAL d.panel   IS 8 :                 -- flags and numbers, see below
VAL d.go      IS 9 :                 -- no more items
--}}}
--{{{  to the root
VAL u.shapes  IS 1 :                 -- number of the item, size, time, shapes ..
VAL u.runs    IS 2 :                 -- (place on the screen \/ (words << 16)), words ..
VAL u.done    IS 3 :                 -- who, how long did it take, 0: his lines, 1: the shapes
--}}}
--{{{  who gets a d.store?
VAL to.all    IS -1 :                -- 0 and more: all workers with this share
VAL to.one    IS 1000 :              -- + number: only this worker
--}}}
--{{{  steps: how an object of the helicopter gets into the scenery
VAL step.size IS 7 :                 -- order, three angles, three distances
VAL steps.max IS 80 :
VAL turn.none IS 0 :                 -- only the distances. Else these bits, in this order:
VAL turn.x    IS 1 :
VAL turn.z    IS 2 :
VAL turn.y    IS 4 :
--}}}
--{{{  items
-- word 0: place of the object in the store \/ (worker << 24)
-- word 1: visit \/ (first step << 8) \/ (second step << 16), 255: none
--
-- an object in the store: radius (-1: not known), x, y and z of its middle, then polygons.
-- Each: points \/ (type << 8) \/ (check << 12) \/ (distance << 16), colour \/ (second << 16),
-- then x, y and z of all points, two numbers in each word. A zero is the end
VAL item.size IS 2 :
VAL visits.max IS 32 :
VAL no.step   IS 255 :
-- a visit in d.view: (x + 32) \/ ((z + 32) << 8) of the area, seen from the observer. Or
VAL v.sky     IS 1 << 16 :           -- around the observer, does not turn with him
VAL v.sun     IS 2 << 16 :           -- around him, but it turns
--}}}
--{{{  shapes on the screen
-- word 0: kind \/ (points << 8) \/ (first line << 16) \/ (last line << 24)
-- word 1: colour \/ (second colour << 16), or number of the texture
-- then for each point x \/ (y << 16)
VAL s.poly    IS 1 :
VAL s.line    IS 2 :
VAL s.dot     IS 3 :
VAL s.circle  IS 4 :                 -- the second point is (diameter, 0)
VAL s.texture IS 5 :
VAL s.same    IS 6 :                 -- s.poly with the same colour for the edges
-- the first point of s.poly and s.same is the highest one
--}}}
--{{{  what d.panel brings
VAL p.flags   IS 1 :
VAL p.angle.x IS 2 :
VAL p.angle.y IS 3 :
VAL p.angle.z IS 4 :
VAL p.speed   IS 5 :
VAL p.climb   IS 6 :
VAL p.power   IS 7 :
VAL p.height  IS 8 :
VAL p.fuel    IS 9 :
VAL p.dir.x   IS 10 :
VAL p.dir.y   IS 11 :
VAL p.size    IS 12 :
VAL f.cracks  IS 1 :                 -- the front window is broken
VAL f.panel   IS 2 :
VAL f.pilot   IS 4 :
VAL f.landing IS 8 :
VAL f.off     IS 16 :
VAL f.all     IS 32 :                -- send all lines, whatever has changed
--}}}
--{{{  polygons of the scenery and the helicopter
VAL k.polygon  IS 1 :
VAL k.polyline IS 2 :
VAL k.pixel    IS 3 :
VAL k.circle   IS 4 :
VAL k.texture  IS 5 :
VAL c.no       IS 0 :
VAL c.check    IS 1 :
VAL c.contact  IS 2 :
VAL c.surface  IS 3 :
VAL c.midpoint IS 4 :
VAL c.ground   IS 5 :
VAL c.windbag  IS 6 :
--}}}
VAL wide IS 320 :
VAL high IS 200 :
VAL texture.max IS 65 :              -- 64 of the scenery, the last one is the compass
VAL compass.number IS 64 :
VAL area.wide IS 4000 :
VAL points.max IS 40 :
