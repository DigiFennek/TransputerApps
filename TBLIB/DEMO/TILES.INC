-- TILES.INC - common definitions of TBTILES.OCC and TBTILESW.OCC

VAL high     IS 200 :
VAL across   IS 320 :
VAL max.lines IS 16 :                -- of a tile, it is as wide as the picture
VAL max.tile  IS max.lines * across :

PROTOCOL TIME  IS INT :              -- milliseconds, the picture depends on it
PROTOCOL TILE  IS INT; INT::[]BYTE : -- number, pixels line by line
