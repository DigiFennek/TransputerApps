-- PANEL.INC - colours, marks and keys, for the painter and the game

--{{{  FUNCTION workers.of
INT FUNCTION workers.of (VAL INT found, chief)
  -- how many transputers search. chief: the one with the game, 0: it is the root
  INT n :
  VALOF
    IF
      chief = 0
        n := found - 1
      TRUE
        n := found - 2
    RESULT n
:
--}}}

--{{{  colours, f.colour in FINE.INC makes numbers of the palette out of them
VAL p.cursor IS 0 :
VAL p.target IS 1 :
VAL p.check  IS 2 :
VAL p.panel  IS 3 :
VAL p.edge   IS 4 :
VAL p.text   IS 5 :
VAL p.gold   IS 6 :
VAL p.dim    IS 7 :
VAL p.cell   IS 8 :                 -- idle, test, value, guess
VAL p.ink    IS 12 :
--}}}
--{{{  marks of a square
VAL k.cursor IS 1 :
VAL k.chosen IS 2 :
VAL k.last   IS 4 :                  -- the last move: its target
VAL k.target IS 8 :
VAL k.check  IS 16 :
VAL k.idea   IS 32 :
VAL k.from   IS 64 :                 -- the last move: where it began
--}}}
--{{{  keys, scan codes of the PC keyboard
VAL key.left  IS #4B :
VAL key.right IS #4D :
VAL key.up    IS #48 :
VAL key.down  IS #50 :
VAL key.enter IS #1C :
VAL key.space IS #39 :
VAL key.esc   IS #01 :
VAL key.new   IS #31 :               -- N
VAL key.undo  IS #16 :               -- U
VAL key.go    IS #22 :               -- G
VAL key.turn  IS #14 :               -- T
VAL key.last  IS #1F :               -- S
VAL key.level IS #26 :               -- L
VAL key.demo  IS #20 :               -- D
VAL key.idea  IS #17 :               -- I
VAL key.help  IS #23 :               -- H
VAL key.f1    IS #3B :
VAL key.sound IS #32 :               -- M
VAL key.quit  IS #10 :               -- Q
--}}}
--{{{  sound of a move: how many squares, and
VAL noise.way   IS #0F :
VAL noise.takes IS #10 :
VAL noise.check IS #20 :
VAL noise.switch IS #40 :            -- no move: sound on or off
VAL noise.mate  IS #80 :
VAL noise.lost  IS #100 :            -- with noise.mate: the box has won
--}}}
--{{{  mouse
-- Buttons come to the game like keys: one of these, \/ (y << 9) \/ x
VAL mouse.press   IS #100000 :
VAL mouse.release IS #200000 :
VAL mouse.right   IS #400000 :
VAL mouse.any     IS #700000 :
-- to the painter: mouse.any \/ (left button << 17) \/ (y << 9) \/ x
VAL mouse.down    IS #20000 :
--}}}
--{{{  INT FUNCTION square.at
INT FUNCTION square.at (VAL INT mouse)
  -- which square of the screen, -1: none
  VAL x IS (mouse /\ #1FF) - 4 :
  VAL y IS ((mouse >> 9) /\ #FF) - 4 :
  INT n :
  VALOF
    IF
      ((x < 0) OR (x >= 192)) OR ((y < 0) OR (y >= 192))
        n := -1
      TRUE
        n := ((y / 24) * 8) + (x / 24)
    RESULT n
:
--}}}
--{{{  lines of the help, 0: nothing happens when it is clicked
VAL help.key IS [0, 0, key.idea, key.go, key.undo, key.new, key.turn, key.last, key.level, key.demo,
                 key.sound, key.help, key.quit] :
VAL help.left IS 15 :
VAL help.top  IS 23 :
VAL help.wide IS 170 :
VAL help.step IS 9 :
--}}}
--{{{  lines of a question: YES and NO
VAL ask.left IS 34 :
VAL ask.top  IS 94 :
VAL ask.wide IS 132 :
VAL ask.step IS 13 :
VAL ask.yes  IS 0 :
VAL ask.lines IS 2 :
--}}}
--{{{  the button that opens the help
VAL icon.left IS 304 :
VAL icon.top  IS 2 :
VAL icon.wide IS 14 :
VAL icon.high IS 11 :
--}}}
--{{{  windows on the board
VAL no.window   IS 0 :
VAL help.window IS 1 :
VAL ask.quit    IS 2 :
VAL ask.new     IS 3 :
VAL ask.demo    IS 4 :
VAL the.end     IS 5 :               -- and above: how the game ended, see end.text in PAINTER.OCC
--}}}
