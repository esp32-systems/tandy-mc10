# AI status

**It works on the PC and on the board, at full speed** (30th December 2026). **Version 1.0 is released**, and its own files were tried on Linux, Windows (Wine) and the board. It is at https://github.com/esp32-systems/interact, which is public, on the web page, and in the launcher (v1.4).

Read this first. It is for whoever picks the project up.

## What it is

An emulator of the Interact Family Computer for the Olimex ESP32-P4-PC, and for the PC with SDL3. It follows the reference design, `/aux/systems/common/reference.md`.

## Where things are

| | |
| --- | --- |
| `source/interact` | The application : options, the ROM, keys, menu, settings |
| `source/components/interact` | The machine : `components/interact.md` has its files |
| `source/components/sn76477`, `cpu8080` | The sound chip, and the processor |
| The other components | The DAI's, and the same as in the other systems |
| `hardware.md` | How the Interact works |
| `/aux/claude/interact-family-computer` | The ROM, its listing, and the tapes. Only to be read |

## Working rules

- **The board is shared.** Use it only when the owner says so for that time. `make compile` is always all right.
- Build for the PC and the board, and run `tests.md`, before each commit. Commit at the end of each stage.
- Change a document in the same commit as what it describes. Take things out of `todo.md` when they are done.
- **Z80 names for the 8080's instructions**, everywhere.
- No code is copied from other emulators.

## Known traps

- **`DSPRowOutput()` does at most `DSP_ROW_LINES` lines on the board**, and crashed with more, while the PC's does any number. The compiler checks it now.
- **MAME's cassette doesn't play by itself** : a script has to call `play()`, and press L. Otherwise every picture is the prompt.
- **The ROM writes $3000 at each interrupt**, so what is poked there is soon lost. Tests stop it first, with `di` and a loop.
- **BASIC throws away keys that are pressed while it is busy.** That is why typing waits after RETURN.
- **Level II BASIC's tape needs `NEW` first** (`usage.md`). It isn't a fault here.
- The emulator can't be built while it is running ("text file busy").
