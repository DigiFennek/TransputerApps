-- TBTILES.INC - cuts a picture into tiles for any number of workers
--
-- Worker n renders the tiles n, n + workers, n + 2 * workers and so on

--{{{  PROC tb.cut
PROC tb.cut (VAL INT across, max.wide, workers, INT wide, tiles)
  -- across: size of the picture. wide: size of a tile, at most max.wide, so that the
  -- worker with the most work has as little as possible. If there is a choice, the tiles
  -- are big: less work for the root. The last tile can be smaller
  INT best, most, n :
  SEQ
    best := across + 1
    SEQ w = 1 FOR max.wide
      SEQ
        n := (across + (w - 1)) / w
        most := ((n + (workers - 1)) / workers) * w
        IF
          most <= best
            SEQ
              best := most
              wide := w
              tiles := n
          TRUE
            SKIP
:
--}}}
