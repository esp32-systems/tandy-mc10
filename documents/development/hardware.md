# Interact Family Computer : hardware

From the ROM's listing, from MAME's driver and its authors' measurements (read for facts), and from running programs. Nothing was measured on a real one. `sources.md` has where they are.

| | |
| --- | --- |
| Processor | 8080A at 2MHz |
| RAM | 8K or 16K, from $4000. The screen is in it |
| ROM | 2K |
| Picture | 112 x 77 dots shown, of 128 across. Four colours at once from 8 |
| Sound | SN76477, and one bit |
| Tape | Built in, with motor control |
| Other | 52 keys, two joysticks with a fire button and a knob each |

There is no use of the 8080's `in` and `out`.

## Memory

| Address | |
| --- | --- |
| $0000-$07FF | The ROM |
| $0800-$0FFF | A second ROM. The first one jumps to it if its first byte is 0, so with none it must read as something else ($FF) |
| $1000 write | Colours 0 (bits 0-2) and 2 (3-5), the tape's motor (6), the tape's output (7) |
| $1800 write | Colours 1 (bits 0-2) and 3 (3-5), colour 2 half as bright (6), one bit sound (7) |
| $2000-$2003, $2800-$2803 write | The sound chip's pins, in bits 7 and 6 |
| $3000 write | The sound chip's mixer (bits 0-2), the A/D converter's channel (3-5) and control (6-7) |
| $3000 read | The A/D converter ; for channel 7, a counter (bits 0-6) and the tape (7) |
| $3800-$3806 read | The keyboard |
| $3807 read | The joysticks |
| $4000-$49A0 | The screen, 32 bytes a row, 77 rows |
| $4C00 | A tape's program starts here, with $31 (`ld sp,nn`) : the ROM looks for that |
| $5Fxx | The ROM's variables, if there is 8K or more. $5FD0 is not 0 when there is a key, and $5FD1 is it |

A dot is two bits, the lowest being the left one. In a colour bit 0 is red, 1 green and 2 blue.

## Interrupt

`rst $38`, once a frame. The ROM's routine reads the keyboard and the A/D converter, and sets $3000.

## Keyboard

A 0 is a key that is down. The ROM's number for a key is the row x 8, and the bit counted down from 7.

| Row | Bit 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | SHIFT | CONTROL | SHIFT LOCK | BACK SPACE | TAB | RETURN | SPACE | * |
| 1 | + ^ | , | - _ | . | / | 0 < | 1 > | 2 " |
| 2 | 3 ' | 4 $ | 5 % | 6 ! | 7 : | 8 ( | 9 ) | |
| 3 | ; | | = | | ? | | A | B |
| 4 | C | D | E | F | G | H | I | J |
| 5 | K | L | M | N | O | P | Q | R |
| 6 | S | T | U | V | W | X | Y | Z |

A letter by itself is small. A key is taken if it is seen twice, and is the only one.

## Joysticks

$3807 has a 0 for each way : bits 0-3 are left, right, up and down of the left hand one, and 4-7 of the right hand one. On the A/D converter, channel 1 is the left one's fire button and 2 its knob, 4 and 5 the right one's. A button is $80, or 0 when it is pressed. A knob is 0 to $80.

## Tape

Each bit is a cycle of the signal, and the hardware turns over bit 7 of $3000 for each. How long it was is counted in lines by the counter below it. The ROM writes 8 for a 0, 16 for a 1 and 27 for the leader, and when reading takes less than 13 as a 0, and less than 21 as a 1. Bytes have their lowest bit first.

A record is the leader, a count (0 is 256), and that many bytes. A block's header is a record of 5 bytes : where it goes, how long it is, and a flag.

| Flag | |
| --- | --- |
| $FF | The data follows, in records |
| $FE | A record of one byte follows, and the block is filled with it |
| $FD | The end |

After the motor starts the ROM wants 356 cycles of leader.

## Sound

The top of `interact_sound.c` has what each bit does, and `_SetPins()` the parts : the chip has resistors and capacitors that are switched in and out. $3000's bits 2, 0 and 1 are the mixer's A, B and C.

On a Hector, measured by MAME's authors, from the bits' four settings :

| | |
| --- | --- |
| SLF | 255, 65, 17 and 4.3Hz |
| VCO, with 0V on its pin | 5100, 1200, 570 and 120Hz |
