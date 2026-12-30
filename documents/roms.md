# The ROM

The MC-10 needs one file, the 8K ROM that was in it, with Microcolor BASIC 1.0. It isn't in the repository, or built in.

| File | Bytes | What it is | MAME's name (`mc10`) | SHA-256 |
| --- | --- | --- | --- | --- |
| `mc10.rom` | 8192 | $E000-$FFFF | `mc10.rom` | `6fb9edf040a30f92d53dfe91461fca74e4c026d074fec5345878633adce18616` |
| `mc6847_charset.bin` | 280 | The 6847's own characters. **It isn't needed** : without it, some drawn for this are used, which are the same shapes | | |

## Where it goes

**`/systems/roms/tandy-mc10/` on the SD card.** Make the directories, and put it there.

- If it is missing, or is the wrong size, the display says so. It starts by itself when it is there.
- Or send it from the PC to a board that is running, even one that is waiting for it : `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, so it is `systems/roms/tandy-mc10/` in that. If it isn't there, `build/roms/tandy-mc10/`, beside the program, is looked in. That is where `getroms.py` puts it.

If you have it under another name, or in a zip file, this finds it by its SHA-256 :

```
python3 source/scripts/getroms.py <directory or .zip>
```

Only its size is checked when the emulator starts, so another version would be tried.

## May it be published?

Nothing was found that says so. The same goes for the tapes.
