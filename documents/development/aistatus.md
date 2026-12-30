# AI status

**It works on the PC** (30th December 2026), and it builds for the board, but **hasn't been on one**. It has only a local repository. Nothing is released.

Read this first. It is for whoever picks the project up.

## What it is

An emulator of the Tandy MC-10 for the Olimex ESP32-P4-PC, and for the PC with SDL3. It follows the reference design, `/aux/systems/common/reference.md`.

## Where things are

| | |
| --- | --- |
| `source/mc10` | The application : options, the ROM, keys, menu, settings |
| `source/components/mc10` | The machine : `components/mc10.md` has its files |
| `source/components/cpu6803` | The processor, and its debugger |
| The other components | The same as in the other systems |
| `hardware.md` | How the MC-10 works |
| `disks/` | The Color Computer Archive's MC-10 software. Not in the repository |

The names : `mc-10` is the directory, `mc10` the program, and `tandy-mc10` its directories on the SD card, and GitHub.

## Working rules

- **The board is shared.** Use it only when the owner says so for that time. `make compile` is always all right.
- Build for the PC and the board, and run `tests.md`, before each commit. Commit at the end of each stage.
- Change a document in the same commit as what it describes. Take things out of `todo.md` when they are done.
- No code is copied from other emulators.

## Known traps

- **`/aux/systems/components` has an old `keyboard.c`**, without Shift-Pause for the launcher. `sync.py --copy` takes it away. Look for `LAUNCHER_HERE` after using it.
- **MAME's cassette doesn't play by itself** : a script has to call `play()`. It also types `RUN` into nothing if the tape hasn't finished, so give it time.
- **BASIC throws away keys that are pressed while it is busy**, in MAME too. That is why typing waits after ENTER.
- **The cursor flashes**, so two screens that are the same can differ by it.
- The emulator can't be built while it is running ("text file busy").
