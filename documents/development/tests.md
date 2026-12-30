# Tests

They need the emulator built. All but `cpu` and `screens` need the ROM in `build/roms/tandy-mc10`.

| Test | |
| --- | --- |
| `source/tests/mame/compare.py` | The 6803, the 6847, BASIC and `SOUND`, here and in MAME. `cpu`, `screens`, `basic` or `sound` after it does one. Each takes under 20 seconds, and they can be run together |
| `source/tests/mame/compare.py tapes <file> ...` | Loads and runs tapes in both, and compares the screens. It says "different" if something moves, or for the cursor's flash |
| `source/tests/tapes.py disks --out <directory>` | Runs every tape, and says which stopped with an error. It leaves a picture of each, to be looked at. 45 seconds for 1,449, with `--jobs 12` |
| `source/tests/debugger/debugger.py` | The debugger's keys. 12 seconds |

`validation.md` has what they gave.
