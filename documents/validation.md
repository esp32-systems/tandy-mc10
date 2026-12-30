# Validation

Programs from outside that were tried, and what was seen. On 30th December 2026, on the PC but for the next part.

## On the board

- **It runs at full speed**, 60.0 frames a second, all of them drawn. That is 15% of core 0 in BASIC, and 18% in games. Flat out it is 14.9 times real speed. In turbo the 6803 runs at 15.1MHz.
- Without its ROM it says so, and it started once `control.py roms` had sent it.
- `lift`, `scramble` and `asteroids` were loaded from the card with the menu. `lift` was played for a few seconds.
- A program was saved with `CSAVE` to a new tape on the card, and loaded again at the fast speed and the real one.
- `SOUND 128` is 313Hz, as in MAME. 4K, the debugger, the menu and keeping the settings work.
- The owner tried it, and it seems to work.
- A gamepad wasn't tried there : its keys were pressed by `control.py`.

## Against MAME 0.289

`source/tests/mame/compare.py` runs the same thing in both.

| | |
| --- | --- |
| The 6803 | 219 instructions, 64 times each with random values : the results, flags and cycles are the same, but for `tap` (`limits.md`) |
| The 6847 | 32 pictures of random memory, one for each value of the latch : the same |
| BASIC | Lines typed at it : the same screen |
| `SOUND` | Five pitches : the length is within 0.01 seconds, and the frequency within 1% |

## Tapes

The 1,449 different tapes in the Color Computer Archive's MC-10 software were each loaded and run, for 15 seconds after loading, with nothing pressed (`source/tests/tapes.py`) :

| | |
| --- | --- |
| 1,344 | Run |
| 24 | Ended, and were back at BASIC |
| 57 | `?FM ERROR` : they are data for another program, and not programs |
| 23 | Another error |
| 1 | Seen as not started : it is another version of BASIC, which looks the same |

The 24 tapes in the last two rows were tried in MAME too, and 23 end in the same way there (in three, the cursor was at the other half of its flash). `STARXTRA` needs more memory (`limits.md`), and stops in a different way in each.

**"Run" only means that there was no error on the screen.** The pictures of 40 were looked at, and all were as they should be. Two (`Lift` and `Ascend`, by Inufuto) were played for a few seconds, with a gamepad's keys. The others weren't played.

## The rest

- A program was typed in, saved with `CSAVE`, and loaded again, at the fast speed and the real one.
- With 4K, `PRINT MEM` gives 3142.
- The debugger's test passes : stopping, stepping, a breakpoint, and reset.
- The Windows version was run under Wine with a game : its picture and memory were the same as the Linux one's. It hasn't been run on Windows.
