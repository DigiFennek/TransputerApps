-- SCREEN.INC - what painter and display have in common, needs PANEL.INC

VAL x.most IS 640 :
VAL y.most IS 480 :
-- place of the mouse from the display: mouse.any \/ (left button << 19) \/ (y << 10) \/ x
VAL pointer.down IS #80000 :
VAL sound.is.on IS #40000000 :       -- comes with every message, not from the mouse

--{{{  palette
VAL palette IS [[12,  9, 12], [33, 29, 35], [44, 40, 42], [54, 50, 46], [60, 57, 51], [63, 62, 59],
                [ 2,  2,  6], [ 8, 10, 20], [13, 16, 30], [20, 24, 41], [31, 36, 53], [50, 54, 63],
                [49, 38, 26], [47, 36, 24], [50, 40, 28], [45, 34, 23],
                [29, 17, 14], [27, 15, 12], [31, 19, 15], [25, 14, 12],
                [58, 48, 18], [56, 46, 16], [60, 50, 20], [54, 44, 15],
                [44, 31,  8], [42, 29,  6], [46, 33, 10], [40, 28,  6],
                [36, 48, 24], [34, 46, 22], [38, 50, 26], [32, 44, 21],
                [20, 34, 14], [18, 32, 12], [22, 36, 16], [17, 30, 12],
                [20, 58, 63], [24, 54, 30], [63, 14, 10],
                [ 8,  7, 12], [18, 16, 24], [58, 56, 50], [63, 50, 20], [32, 30, 38],
                [13, 12, 18], [14, 26, 50], [60, 38,  8], [12, 34, 24], [63, 63, 63]] :
--}}}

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
PROC logical (VAL BOOL fine, VAL INT x, y, INT lx, ly)
  -- a place of the big picture in the picture of 320 x 200, the game only knows this one
  IF
    NOT fine
      SEQ
        lx := x
        ly := y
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
