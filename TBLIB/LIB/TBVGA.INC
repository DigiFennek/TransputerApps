-- TBVGA.INC - VGA of the PC through iserver
-- needs hostio.inc, msdos.inc, hostio.lib and msdos.lib, and the channels fs and ts

--{{{  PROC tb.interrupt
PROC tb.interrupt (VAL INT16 number, VAL INT ax, bx, cx, dx)
  [dos.interrupt.regs.size]BYTE regs.in, regs.out :
  BYTE carry, result :
  SEQ
    SEQ i = 0 FOR dos.interrupt.regs.size
      regs.in[i] := 0(BYTE)
    regs.in[0]  := BYTE (ax /\ #FF)
    regs.in[1]  := BYTE (ax >> 8)
    regs.in[4]  := BYTE (bx /\ #FF)
    regs.in[5]  := BYTE (bx >> 8)
    regs.in[8]  := BYTE (cx /\ #FF)
    regs.in[9]  := BYTE (cx >> 8)
    regs.in[12] := BYTE (dx /\ #FF)
    regs.in[13] := BYTE (dx >> 8)
    dos.call.interrupt (fs, ts, number, regs.in, carry, regs.out, result)
:
--}}}
--{{{  PROC tb.port
PROC tb.port (VAL INT16 address, VAL INT index, value)
  -- VGA register: select it, then write the value
  BYTE result :
  SEQ
    dos.port.write (fs, ts, address, BYTE index, result)
    dos.port.write (fs, ts, address + 1(INT16), BYTE value, result)
:
--}}}
--{{{  PROC tb.colour
PROC tb.colour (VAL INT number, VAL []INT rgb)
  tb.interrupt (#10(INT16), #1010, number, (rgb[1] << 8) \/ rgb[2], rgb[0] << 8)
:
--}}}
