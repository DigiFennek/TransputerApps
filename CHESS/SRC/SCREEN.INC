-- SCREEN.INC - what painter and display have in common, needs PANEL.INC

VAL x.most IS 640 :
VAL y.most IS 480 :
-- place of the mouse from the display: mouse.any \/ (left button << 19) \/ (y << 10) \/ x
VAL pointer.down IS #80000 :
VAL sound.is.on IS #40000000 :       -- comes with every message, not from the mouse

PROTOCOL SCREEN
  CASE
    s.turned; INT
    s.line; INT
    s.board; [64]BYTE; [64]BYTE
    s.text;  INT; INT; INT; INT::[]BYTE
    s.cell;  INT; INT; INT
    s.scale; INT
    s.window; INT
    s.slide; INT
    s.quit
:

PROTOCOL LINES IS INT; INT::[]BYTE :          -- offset in the picture.  No bytes: 0 nothing to do,
                                              -- -1 the end, > 0 a piece moves, how far

--{{{  PROC logical
PROC logical (VAL INT x, y, INT lx, ly)
  -- a place of the big picture as the game sees it: squares of 24 pixels, the panel begins at 200
  IF
    x >= 464
      SEQ
        lx := 200 + (((x - 479) * 3) / 4)
        ly := (y * 5) / 12
        IF
          lx < 197                   -- not on the board
            lx := 197
          TRUE
            SKIP
    TRUE
      SEQ
        lx := 0
        ly := 0
        IF
          x >= 16
            lx := (((x - 16) * 3) / 7) + 4
          TRUE
            SKIP
        IF
          y >= 16
            ly := (((y - 16) * 3) / 7) + 4
          TRUE
            SKIP
:
--}}}
