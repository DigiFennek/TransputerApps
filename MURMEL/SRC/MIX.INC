-- MIX.INC - from true colours to the palette, needs PROTOCOL.INC, PALETTE.INC and NEAREST.INC

VAL fine.size IS 32 * (32 * 32) :

--{{{  PROC make.fine
PROC make.fine ([fine.size]BYTE fine)
  -- the nearest colour for each of 32 x 32 x 32. Only the eight neighbours in the rough table
  -- are asked, not all 248: that is nearly as good and takes one second instead of twenty
  SEQ r = 0 FOR 32
    SEQ g = 0 FOR 32
      SEQ b = 0 FOR 32
        VAL r0 IS (r * 15) / 31 :
        VAL g0 IS (g * 15) / 31 :
        VAL b0 IS (b * 15) / 31 :
        VAL r1 IS ((r * 15) + 30) / 31 :
        VAL g1 IS ((g * 15) + 30) / 31 :
        VAL b1 IS ((b * 15) + 30) / 31 :
        VAL red IS (r * 63) / 31 :
        VAL green IS (g * 63) / 31 :
        VAL blue IS (b * 63) / 31 :
        VAL four IS [(r0 << 8) \/ (g0 << 4), (r0 << 8) \/ (g1 << 4),
                     (r1 << 8) \/ (g0 << 4), (r1 << 8) \/ (g1 << 4)] :
        VAL two IS [b0, b1] :
        INT best, found, last :
        SEQ
          best := MOSTPOS INT
          found := 0
          last := -1
          SEQ i = 0 FOR 8
            VAL c IS INT nearest[four[i >> 1] \/ two[i /\ 1]] :
            IF
              c = last
                SKIP
              TRUE
                VAL p IS palette[c] :
                VAL dr IS (p >> 16) - red :
                VAL dg IS ((p >> 8) /\ #FF) - green :
                VAL db IS (p /\ #FF) - blue :
                VAL d IS ((dr * dr) + (dg * dg)) + (db * db) :
                SEQ
                  last := c
                  IF
                    d < best
                      SEQ
                        best := d
                        found := c
                    TRUE
                      SKIP
          fine[(r << 10) \/ ((g << 5) \/ b)] := BYTE found
:
--}}}
--{{{  PROC mix.row
PROC mix.row (VAL [fine.size]BYTE fine, VAL INT number, []BYTE out)
  -- below 256: this colour half and half with all others, then three shadows
  VAL dark IS [21, 15, 10] :         -- of 25
  SEQ i = 0 FOR 256
    INT c, r, g, b :
    SEQ
      c := i
      IF
        c >= c.all
          c := c.black
        TRUE
          SKIP
      r := palette[c] >> 16
      g := (palette[c] >> 8) /\ #FF
      b := palette[c] /\ #FF
      IF
        number >= 256
          VAL d IS dark[number - 256] :
          SEQ
            r := (r * d) / 25
            g := (g * d) / 25
            b := (b * d) / 25
        number < c.all
          VAL p IS palette[number] :
          SEQ
            r := (r + (p >> 16)) >> 1
            g := (g + ((p >> 8) /\ #FF)) >> 1
            b := (b + (p /\ #FF)) >> 1
        TRUE
          SKIP
      out[i] := fine[((r >> 1) << 10) \/ (((g >> 1) << 5) \/ (b >> 1))]
:
--}}}
