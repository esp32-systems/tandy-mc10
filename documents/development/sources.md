# Sources

No code was copied from another emulator.

## The framework

| Source | Used for |
| --- | --- |
| dai, `787922a` (the owner's) | Everything but the machine : the 8080 and its debugger, common, display, usb, hid, keyboard, sound, storage, roms, control, the build, the runtime, the menu and settings |
| zx81 (the owner's) | How samples are queued |

## Others' work

| Source | Used for |
| --- | --- |
| The Interact's ROM listing, `/aux/claude/interact-family-computer/documents` | The memory, the keyboard, the tape's timing, the ROM's variables |
| MAME 0.239, `hec2hrp` and its sound and video (BSD-3-Clause), by JJ Stacino | Read for facts : the colours, the joysticks, how the sound chip is wired and what was measured. Its programs were compared with ours |
| Texas Instruments' data sheet for the SN76477, as MAME's `sn76477` describes it | How the chip works |
| github.com/superzazu/8080, `cpu_tests` | The 8080's test programs. Downloaded when they are run, and not in the repository |

## What may be published

- **MIT** (`LICENSE`), with the parts by others in `NOTICE`.
- **The ROM and the tapes aren't ours to publish**, so they aren't in the repository, and never were. The tapes are in `/aux/claude/interact-family-computer/software`.
