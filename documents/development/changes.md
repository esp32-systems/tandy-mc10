# Changes

Newest first.

## Version 1.2, 1st January 2027

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## Version 1.1, 1st January 2027

- **On the SD card, everything but the ROMs is in `/software/tandy-mc10`**, which was `/tandy-mc10`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/tandy-mc10`.
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## Version 1.0, 31st December 2026

- The first version.
