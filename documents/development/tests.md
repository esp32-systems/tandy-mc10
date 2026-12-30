# Tests

They need the ROM in `build/roms/interact`, and the emulator built.

| Test | |
| --- | --- |
| `source/tests/machine/run.py [<BASIC's tape>]` | The memory, the timing, the joysticks, tapes made by the test, and with BASIC's tape typing, saving and loading. 10 seconds |
| `source/tests/sound/run.py` | Sets the sound chip in 11 ways, records what is played, and measures it. 25 seconds |
| `source/tests/mame/compare.py <directory>` | Loads tapes here and in MAME, and compares the pictures. It leaves both, side by side, to be looked at. 30 seconds for all 61, with `--jobs 14` |
| `make -C source/components/cpu8080/test quick` | Three of the 8080's test programs, which it downloads. A second. `test` has all of them, and takes over a minute |

The first two use TCP ports 6589 and 6588, so they don't get in the way of an emulator on 6565.

`validation.md` has which tapes differ from MAME's, and why.
