-- TBEXIT.INC - cleans up and ends the program, the same way out for all
-- needs hostio.inc, msdos.inc, hostio.lib and msdos.lib, and the channels fs and ts.
-- Include it before TBSOUND.INC and TBVESA.INC, they use it
--
--   tb.exit.start ()       at the beginning, before all others of TBLIB
--   tb.exit ()             does everything on the list, then the program ends
--   tb.clean ()            only the list. For a program that wants to say good-bye:
--                          tb.clean (), so.write.string.nl (...), tb.exit ()
--
-- occam can not keep a PROC in a list, a PROC is not a value. But everything that has to be
-- done at the end are writes to a port and interrupts of the PC, and these are numbers:
--
--   tb.exit.add.ports     (owner, port, first, count, value)
--                          count registers get this value, the first one is number first
--   tb.exit.add.interrupt (owner, number, ax)
--   tb.exit.text (owner)   the interrupt for the text mode
--   tb.exit.remove (owner) forget what this owner has put on the list
--
-- tb.sound.find and tb.screen.open put their part on the list themselves. A program can add
-- its own things with the owner tb.exit.own or higher. The list is done in the order in
-- which it was filled.
--
-- When tb.exit is called, all answers of iserver have to be there: nothing else may use fs
-- and ts, no tb.screen.post may be on its way.

--{{{  list
VAL tb.exit.sound  IS 1 :            -- owners
VAL tb.exit.screen IS 2 :
VAL tb.exit.own    IS 3 :
VAL tb.exit.room IS 32 :
[tb.exit.room][6]INT tb.exit.list :  -- owner, 0: ports 1: interrupt, up to four numbers
INT tb.exits :                       -- entries
--}}}
--{{{  PROC tb.exit.start
PROC tb.exit.start ()
  tb.exits := 0
:
--}}}
--{{{  PROC tb.exit.remove
PROC tb.exit.remove (VAL INT owner)
  INT kept :
  SEQ
    kept := 0
    SEQ i = 0 FOR tb.exits
      INT who :
      SEQ
        who := tb.exit.list[i][0]
        IF
          who = owner
            SKIP
          TRUE
            SEQ
              SEQ k = 0 FOR 6
                tb.exit.list[kept][k] := tb.exit.list[i][k]
              kept := kept + 1
    tb.exits := kept
:
--}}}
--{{{  PROC tb.exit.add
PROC tb.exit.add (VAL [6]INT entry)
  -- if there is no room, the program stops here: better now than a noise at the end
  IF
    tb.exits < tb.exit.room
      SEQ
        SEQ k = 0 FOR 6
          tb.exit.list[tb.exits][k] := entry[k]
        tb.exits := tb.exits + 1
:
--}}}
--{{{  PROC tb.exit.add.ports
PROC tb.exit.add.ports (VAL INT owner, port, first, count, value)
  -- port: where the number of the register is written, port + 1: its value
  tb.exit.add ([owner, 0, port, first, count, value])
:
--}}}
--{{{  PROC tb.exit.add.interrupt
PROC tb.exit.add.interrupt (VAL INT owner, number, ax)
  tb.exit.add ([owner, 1, number, ax, 0, 0])
:
--}}}
--{{{  PROC tb.exit.text
PROC tb.exit.text (VAL INT owner)
  tb.exit.add.interrupt (owner, #10, #0003)
:
--}}}
--{{{  PROC tb.clean
PROC tb.clean ()
  BYTE carry, result :
  [dos.interrupt.regs.size]BYTE regs, regs.out :
  SEQ
    SEQ i = 0 FOR tb.exits
      VAL kind IS tb.exit.list[i][1] :
      VAL a IS tb.exit.list[i][2] :
      VAL b IS tb.exit.list[i][3] :
      VAL count IS tb.exit.list[i][4] :
      VAL value IS tb.exit.list[i][5] :
      IF
        kind = 0
          SEQ r = b FOR count
            SEQ
              dos.port.write (fs, ts, INT16 a, BYTE r, result)
              dos.port.write (fs, ts, INT16 (a + 1), BYTE value, result)
        TRUE
          SEQ
            SEQ k = 0 FOR dos.interrupt.regs.size
              regs[k] := 0(BYTE)
            regs[dos.interrupt.regs.ax] := BYTE (b /\ #FF)
            regs[dos.interrupt.regs.ax + 1] := BYTE (b >> 8)
            dos.call.interrupt (fs, ts, INT16 a, regs, carry, regs.out, result)
    tb.exits := 0                    -- done, a second call does nothing
:
--}}}
--{{{  PROC tb.exit
PROC tb.exit ()
  SEQ
    tb.clean ()
    so.exit (fs, ts, sps.success)
:
--}}}
