# Sources

No code was copied from another emulator.

## The framework

| Source | Used for |
| --- | --- |
| interact, `3c32871` (the owner's) | The build, the runtime, scripts and the shape of the project |
| components, `df78cc8` (the owner's) | common, display, usb, hid, sound, storage, network, roms, `control.py` |
| coco-dragon, `76bef6e` (the owner's) | The 6847, tapes, sound, menu, settings and debugger, changed for the MC-10 |

## Others' work

| Source | Used for |
| --- | --- |
| MAME 0.289, `mc10.cpp`, `mc6847.cpp`, `m6801.cpp` | Read for facts : addresses, the latch, the timer. It was run, to compare with |
| Motorola's 6803 and 6847 data sheets | How the chips work |
| The MC-10's ROM | What BASIC does with the keyboard and the tape |

## What may be published

- **MIT** (`LICENSE`), with the parts by others in `NOTICE`.
- **The ROM and the tapes aren't ours to publish**, so they aren't in the repository, and never were. The tapes are from https://colorcomputerarchive.com/repo/MC-10/.
