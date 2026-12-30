# interact

### Interact Family Computer emulation on the ESP32-P4-PC board

This is an emulator for the Interact Family Computer, an American home computer of 1978 with an 8080, a tape recorder built in, and blocky colour. In France it became the Victor Lambda and the Hector 1. It runs on the Olimex ESP32-P4-PC (HDMI, USB keyboard, mouse and gamepads, SD card) and, with the same code, on a PC. Its ROM isn't here : `documents/roms.md` says which it is, and where it goes. `documents/limits.md` says how close it is to a real one.

| | |
| :-: | --- |
| **Tapes** | `.cin` and `.k7`. They load in a moment, or at their real speed. What a program saves is kept. |
| **The picture** | 112 x 77 dots, four colours at once from 8, which can change down the screen. |
| **Sound** | The SN76477, and the one bit sound. |
| **Joysticks** | Two, with their knobs : gamepads, the keyboard or the mouse. |
| **The menu (Print Screen)** | Tapes, joysticks, memory, the volume and the speed. |
| **The debugger (Scroll Lock)** | The registers, code disassembled, the stack and memory. Step, step over, run to a breakpoint, reset. |

```
make -C source/interact run         on the PC
make -C source/interact upload      on the board
```

## Documents

| In `documents/` | |
| --- | --- |
| `install.md` | Putting a ready made version on the board, or on Windows |
| `roms.md` | The ROM it needs, and where it goes |
| `usage.md` | How to build it and use it, the options, tapes, the keys, and `control.py` |
| `limits.md` | What isn't emulated, or isn't exactly |
| `enhancements.md` | What it has that a real one doesn't |
| `validation.md` | Programs that were tried |
| `todo.md` | What is left to do |
| `components/` | A page for each part |
| `development/` | For working on it. Start with `aistatus.md` |

It is under the MIT licence (`LICENSE`), with some parts by others (`NOTICE`).
