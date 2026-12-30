-- TILE.INC - puts a tile into the picture, in assembler because the root gets thousands of
-- them in a second. Needs PROTOCOL.INC and the option /g of oc

--{{{  PROC address.of
PROC address.of (VAL [2]INT words, INT address)
  -- where does this begin in the memory?
  ASM
    LDL words
    LDL address
    STNL 0
:
--}}}
--{{{  PROC exchange
PROC exchange (VAL [tile.words]INT tile, VAL INT old.at, new.at, line, news.at, bit)
  -- old.at, new.at: addresses of the place in the picture that the PC has and in the new one,
  -- line: words from one line to the next. news.at: address of a word for the first line, it
  -- gets this bit if the line has changed. For the next line it is two words further on.
  -- The old pixels are only read, and both pictures may be the same one
  INT from, old, new, news, left :
  SEQ
    old := old.at
    new := new.at
    news := news.at
    left := tile.y
    ASM
      LDL tile
      STL from
      :loop
      LDL from
      LDNL 0
      LDL old
      LDNL 0
      DIFF
      EQC 0
      CJ :other
      LDL from
      LDNL 1
      LDL old
      LDNL 1
      DIFF
      EQC 0
      CJ :other
      LDL from
      LDNL 2
      LDL old
      LDNL 2
      DIFF
      EQC 0
      CJ :other
      LDL from
      LDNL 3
      LDL old
      LDNL 3
      DIFF
      EQC 0
      CJ :other
      J :copy
      :other
      LDL news
      LDNL 0
      LDL bit
      OR
      LDL news
      STNL 0
      :copy
      LDL from
      LDL new
      LDC 16
      MOVE
      LDL from
      LDNLP 4
      STL from
      LDL line
      LDL old
      WSUB
      STL old
      LDL line
      LDL new
      WSUB
      STL new
      LDL news
      LDNLP 2
      STL news
      LDL left
      ADC -1
      STL left
      LDL left
      CJ :out
      J :loop
      :out
:
--}}}
