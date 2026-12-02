# Floppy edition data (`src/data_floppy/`)

The game plays both releases of World of Xeen: the CD-ROM release and the floppy release (the GOG.com installation's
main folder holds a complete floppy edition). The engine's data segment always has the CD program's layout
([`src/data`](../data/README.md), generated from your own CD `XEEN.DAT`). The floppy program differs from it in a few
places; those differences are kept here, as rows taken from the floppy `XEEN.DAT`:

- texts of the floppy program: the save-slot texts, the control panel's settings and title, the spell target text,
  the manual-word copy protection's texts, the "On Who?" (Who will) format, the credits page and its background;
- small tables: the control panel's buttons (the floppy has seven, the CD nine) and its draw list, the title's
  animation sheet.

`edition.json` holds the rows (each with its offset in both programs, its bytes and the code that reads it);
`manifest.json` holds the file's digest. Unlike `src/data`, these few rows are part of the source, so building needs
only the CD edition's `XEEN.DAT`.

The build turns them into C with `tools/floppy/program_data.py --data src/data_floppy --c BUILD/generated/floppy_data.inc`
(automatic). At run time, with floppy game files, the engine checks every row against the CD data segment and writes
the floppy values in their CD slots before the game starts; with CD game files nothing changes. No file is read at run
time and no original executable is opened.

The rows were extracted from the two original programs with `tools/floppy/program_data.py --extract --cd CD_XEEN.DAT
--floppy FLOPPY_XEEN.DAT` (both unpacked; the recipe is `tools/floppy/data_roles.json`); `--check-original` with the
same two files checks the rows against them. Neither is needed for building. Do not edit the values by hand.
