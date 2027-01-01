# Using the Tandy MC-10 emulator

This emulates the TRS-80 MC-10. It runs on the Olimex ESP32-P4-PC board, and on a PC with Linux or Windows.

`install.md` has how to install a ready made version. `roms.md` has the ROM it needs.

## Building it

For the PC it needs CMake, a C compiler, SDL3 and libcurl. For the board it needs PlatformIO.

```
make -C source/mc10 run          build it for the PC, and run it with disks/ as its storage
make -C source/mc10 emulator     only build it : build/mc10
make -C source/mc10 upload       build it for the board, and send it over USB-C
make -C source/mc10 compile      only build that
```

`disks/` isn't in the repository : put tapes there. https://colorcomputerarchive.com/repo/MC-10/ has many.

Options go after `ARGS=`, in quotes : `make -C source/mc10 run ARGS="-load game.c10"`.

## Starting

BASIC starts at once. Try `CLS4`, `SOUND 100,5` or `PRINT MEM`.

**The quickest way to a game** : Ctrl-F11 for the menu, "Tape" to choose one, then "Restart, and load the tape". It types `CLOAD` and `RUN`, or `CLOADM:EXEC` for machine code.

By hand : choose the tape, then type `CLOAD` and Enter. "F" and its name appear when it is found. Then `RUN`.

**Saving** : `CSAVE"NAME"` adds the program at the end of the tape that is in. Choose "Empty", or `-tape` with a new name, for a new one. "Rewind the tape" before you load it.

There is no play or record button. The tape turns while the MC-10 looks at it.

## Options

| Option | Does |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-load <tape>` | Put a tape in, load it, and run it |
| `-tape <path>` | Only put it in, from the storage. If it isn't there, it is a new one |
| `-realtape` | Tapes at their real speed |
| `-ram <4 or 20>` | How much memory, in K |
| `-pad <n>` | Which keys a gamepad presses, from 0, in the menu's order |
| `-colours <n>` | The false colours of the finest graphics on a television : 0 none, 1 blue first, 2 red first |
| `-turbo` | The 6803 as fast as it will go, with the picture at its real speed |
| `-type <text>` | Type this, once BASIC is ready. `\n` is ENTER |
| `-speed <n>` | Run at n times the speed, 1 to 16. 0 is as fast as it will go |
| `-frames <n>` | Close after n frames (a 60th of a second each) |
| `-screenshot <file>` | Save the display, as a PPM file, when it closes |
| `-dump <file>` | Save all 64K of memory, when it closes |
| `-control [port]` | Listen for `control.py` on TCP port 6565, or another |
| `-debug` | Start in the debugger, stopped |
| `-headless` | No window or sound |
| `-storage <dir>` | The storage directory, instead of the current one |

`build/mc10 --help` lists them all.

```
build/mc10 -load game.c10
build/mc10 -headless -type 'PRINT 6*7\n' -speed 0 -frames 700 -screenshot out.ppm
```

## Keys

| Key | Does |
| --- | --- |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger : stop, and run again |
| Ctrl-F12 | Turbo : the 6803 as fast as it will go, and back to normal |
| Ctrl-Escape | Restart : turn it off and on, clearing the memory |
| Escape | BREAK |
| Ctrl | CONTROL |
| Backspace, or Left | CONTROL A, which rubs out |
| Right, Up, Down | CONTROL S, W, Z, the MC-10's arrows |

The other keys give what is printed on them (on a US keyboard), if the MC-10 has it. `[` is `@`. Shift with a letter is a graphics character, as on a real one : its letters are always capitals.

CONTROL with a key types a whole BASIC word, as printed above the real one's keys.

The reset button is in the menu. It keeps the memory.

**BASIC loses keys that are pressed while it is busy**, as on a real one.

## Gamepads

The MC-10 has no joysticks, so games use keys. "Gamepad's keys" in the menu chooses which the stick presses : A S W Z (the arrows), A D W S, A D W X, A S P L, O P Q A, J L I M, `,` `.` Q A, or the arrows with CONTROL. A or X is the space bar, and B or Y is ENTER.

On the keyboard's numeric pad, 4 6 8 2 0 and `.` do the same.

## The debugger

Scroll Lock stops the machine, and shows the 6803's registers, its code, the stack and memory.

| Key | Does |
| --- | --- |
| F5, Escape | Run |
| F7, F8 | One instruction, or over a call |
| F9 | A breakpoint at the top line, or none |
| F2 | Back to where it is |
| F1 | Restart |
| 0-9, A-F | The code's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab, held | The picture |

A program can stop itself with the opcode $02.

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py type 'PRINT 6*7\n'   type
control.py shot                 save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher, Shift-Pause does nothing (but the first restarts the board, if the launcher has been on it since it was last turned off).
