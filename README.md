# mc-10

### Tandy MC-10 emulation on the ESP32-P4-PC board

This is an emulator for the TRS-80 MC-10 Micro Color Computer, the small, cheap home computer that Tandy sold in 1983, with a 6803 and the Color Computer's picture chip. In France, Matra's Alice was made from it. It runs on the Olimex ESP32-P4-PC (HDMI, USB keyboard and gamepads, SD card) and, with the same code, on a PC. Its ROM isn't here : `documents/roms.md` says which it is, and where it goes. `documents/limits.md` says how close it is to a real one.

| | |
| :-: | --- |
| **Tapes** | `.c10` and `.cas`. They load in a moment, or at their real speed. What a program saves is kept. |
| **The picture** | All of the 6847's modes : text, blocks of nine colours, and graphics up to 256 x 192. |
| **Sound** | The one bit that it has. |
| **Memory** | 20K, with the 16K pack, or 4K. |
| **Gamepads** | They press keys, as the MC-10 has no joysticks. There are eight sets to choose from. |
| **The menu (Print Screen)** | Tapes, memory, the gamepad's keys, the volume and the speed. |
| **The debugger (Scroll Lock)** | The registers, code disassembled, the stack and memory. Step, step over, run to a breakpoint, reset. |

```
make -C source/mc10 run         on the PC
make -C source/mc10 upload      on the board
```

## Documents

| In `documents/` | |
| --- | --- |
| `install.md` | Putting a ready made version on the board, or on Windows |
| `roms.md` | The ROM it needs, and where it goes |
| `usage.md` | How to build it and use it, the options, tapes and the keys |
| `control.md` | `control.py`, which controls it from a PC |
| `limits.md` | What isn't emulated, or isn't exactly |
| `enhancements.md` | What it has that a real one doesn't |
| `validation.md` | Programs that were tried |
| `todo.md` | What is left to do |
| `components/` | A page for each part |
| `development/` | For working on it. Start with `aistatus.md` |

It is under the MIT licence (`LICENSE`), with some parts by others (`NOTICE`).
