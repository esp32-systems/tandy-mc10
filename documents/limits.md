# Limits

What isn't emulated, or isn't exactly.

## Not done

- **The printer and the RS232 port.** The port always says that it is ready, so `LPRINT` and `LLIST` go nowhere, and don't stop the program. Nothing is received.
- **The MCX-128 and other big memories.** Programs for them don't run. `STARXTRA` is one : it loads 24K from $5000, which goes past the end of the 16K pack.
- **Cartridges**, and other things on the back's connector.
- **The Alice**, which has another picture chip after the first model.
- **The 6803's own serial port** never sends or receives. The MC-10 has nothing joined to it.

## The machine

No real MC-10 was measured. What is known is from the data sheets of the 6803 and the 6847, from the ROM, and from MAME.

- **`tap`** leaves CC's top two bits at 1, as the manual says. MAME's keep what was in A.
- **When the timer is read**, in the instruction, was taken from the manual. It is a few cycles from MAME's, always by the same amount.
- **In semigraphics 6 with external characters**, bit 6 inverts them, as in the 6847's data sheet. MAME doesn't.
- **The characters** were drawn for this, to look as the chip's do. `roms.md` has how to use the chip's own.
- **The picture is made a line at a time**, so a change in the middle of a line shows on the next.
- **The false colours** of the finest graphics are two flat ones, not a television's blur. Which comes first is by chance on a real one too, so the menu has both.
- **How loud** the sound is, is a guess.

## Tapes

- **There is no play button**, so the tape turns when a program looks for it, and stops when it hasn't for a fifth of a second. A program that looks in some unusual way might not start it.
- **At fast speed there is no sound** while the tape turns.
- **A recording of a real tape** (`.wav`) can't be used, nor `.k7`.
- **A program in text** (`.bas`) can't be loaded.
