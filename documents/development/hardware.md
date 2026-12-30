# Tandy MC-10 : hardware

From the data sheets, the ROM, and MAME's driver (read for facts), and from running programs. Nothing was measured on a real one. `sources.md` has where they are.

| | |
| --- | --- |
| Processor | 6803 at 0.894886MHz (3.579545MHz / 4), with 128 bytes of memory in it |
| RAM | 4K, and 16K more with the pack. The screen is in it |
| ROM | 8K, Microcolor BASIC 1.0 |
| Picture | 6847 |
| Sound | One bit |
| Tape | 1500 baud, with no motor control |
| Other | 48 keys, RS232 |

## Memory

| Address | |
| --- | --- |
| $0000-$001F | The 6803's ports, timer and serial port |
| $0080-$00FF | The memory in the 6803 |
| $4000-$4FFF | 4K. The screen is at its start |
| $5000-$8FFF | The 16K pack |
| $9000-$BFFF read | The keyboard : bits 0-5, for the rows that port 1 has low. The ROM uses $BFFF |
| $9000-$BFFF write | The latch |
| $C000-$DFFF | The ROM again |
| $E000-$FFFF | The ROM |

## The latch

| Bit | |
| --- | --- |
| 2 | The 6847's GM2, and INT/EXT |
| 3, 4 | GM1, GM0 |
| 5 | A/G : 1 is graphics |
| 6 | CSS |
| 7 | The sound |

## The 6803's ports

| | |
| --- | --- |
| Port 1, 0-7 | The keyboard's rows : 0 chooses one |
| Port 2, 0 | The tape's output, and the serial port's |
| Port 2, 1 | SHIFT (row 7), CONTROL (row 0) and BREAK (row 2) |
| Port 2, 2 | The printer isn't ready |
| Port 2, 3 | Serial input |
| Port 2, 4 | The tape's input |

## The tape

A bit is one cycle : 2400Hz is a 1, and 1200Hz a 0, the low bit first. A block is a leader of $55, $3C, a type, a length, the data, their sum, and a $55. Types : 0 is the name, 1 is data, $FF is the end. In a name's block, the byte after the 8 letters is 0 for BASIC, 2 for machine code, and others for data.

The 6847 has no interrupt that the 6803 can see. Programs keep time by counting cycles, or with the 6803's timer.
