# Running the game: command line and `wox.cfg`

> Part of the public source tree (adapted from the development project's documentation). References to "Phase NNN"
> mark when a behaviour was introduced in the project's development history; the phase reports themselves are not
> part of this tree.

The player-facing startup contract of `wox` (Windows: `wox.exe`; named `xeen_explore` before Phase 309) since Phase 270. Test-only
options (`--headless`, `--commands`, `--evidence`, ...) are listed by `wox --help`.

## Quick start

1. Put `wox` (and its music libraries: on Windows `xeen_sbpro.dll`, `xeen_sc55.dll`, `xeen_mt32.dll`; on Linux
   `libxeen_sbpro.so.1`, `libxeen_sc55.so.1`, `libmt32emu.so.2`) anywhere. Since Phase 335 SDL is linked into `wox`:
   no `SDL2.dll`. The folders come from `tools/windows/package.sh` and `tools/linux/package.sh`.
2. Start it **from the game data directory** (the folder holding `XEEN.CC` and `DARK.CC`; `INTRO.CC` is optional),
   or name that folder with `--data-dir DIR` or `[files] data_dir` in `wox.cfg`.
3. The first window run creates `wox.cfg` beside the executable with the defaults below (or run `setup` first: the
   settings tool beside `wox`, [below](#the-setup-tool-setup-phase-331)). The game's save slots go
   into the working directory (Phase 287: `[files] save_dir = auto`; `save_dir = DIR` or `--save-dir DIR` chooses
   another).
4. The window opens at the main menu (Load, New game, ...).

## Command line (player options)

| Option | Meaning |
|---|---|
| `--data-dir DIR` | The game data directory. Overrides `[files] data_dir`. A relative `DIR` is relative to the working directory. A missing directory is an error (no other place is tried). |
| `--fullscreen` | Start fullscreen (overrides `[display] fullscreen`). Without it the game starts in a window; Alt+Enter toggles. |
| `--menu` | Start at the main menu. This is already the default in a window; the option is kept for scripts. |
| `--no-menu` | Window: skip the menu and load the saves `--cloud-save FILE` / `--dark-save FILE` (default `DIR/XEEN01.WOX`, `DIR/DARK01.WOX` in the data directory). |
| `--save-dir DIR` | Where the game writes its save slots. Overrides `[files] save_dir`; created when missing. |
| `--wox-config FILE` | Use `FILE` instead of `wox.cfg` beside the executable (it must exist). |
| `--no-audio` | No audio engine. |
| `--addon NAME...`, `--bugfix NAME...` | Enable optional add-ons / bug fixes (not original behaviour), in addition to `wox.cfg`. |
| `--help` | Print the usage and exit. |
| `--version` | Print the version number (for example `1.0.1`) and a newline on stdout and exit with status 0 (Phase 338). Nothing else runs: no `wox.cfg`, `wox.log`, save or other file is read or written, no data, display or audio is needed, and the other arguments are ignored. |

**Renamed in Phase 336:** `--data` is `--data-dir` (rejected with that hint).

**Removed in Phase 270** (each is rejected with a hint): `--windowed` (a window is the default), `--scale`,
`--aspect` and `--authentic-cursor` (now `wox.cfg` `[display]`), `--resources` (renamed `--data`, `--data-dir` since Phase 336), `--cd-test`.

## Screenshots (Phase 342)

Press **Print Screen** while the game window has focus to save a PNG in
`./screenshot/`, relative to the process's working directory. The folder is
created when needed. This is a built-in host feature, not an add-on
or configuration entry is needed.

The prefix is the current custom Save/Load title, with spaces replaced by
hyphens. Unsafe filename characters also become hyphens. Example:
`My-Save-2026-11-25-15-04-32-127.png` (local date/time with milliseconds).
Before a save is loaded and during movies, the prefix is `wox`. If a name already
exists, `-001`, `-002`, etc. are added; an existing screenshot is never overwritten.

The saved image is the native **320x200** game picture with the displayed add-ons
and game cursor, without window borders, desktop contents or screenshot notices.
A four-second message in the upper-right corner reports the saved path or an
error, such as failure to create the folder or write the file. Errors do not stop
the game. The notice uses the original font and current palette, so it follows
palette fades. Print Screen does not become a game command or dismiss a dialog.
The F10 calculator keeps its existing key handling.

The operating system/desktop must deliver Print Screen to the game; this feature
does not alter global screenshot shortcuts. Windows is handled on key release
(which also covers systems that send no key-down); X11 uses a fresh press.

## `wox.cfg`

Found beside the executable (or `--wox-config FILE`); it never depends on the data directory. Created with the
defaults on the first window run when absent and never overwritten. Since Phase 335, on Windows a
question first recommends running `setup.exe` and asks whether to create the default `wox.cfg` and start (No ends
the game, status 0, without creating it; **Run setup** starts `setup.exe` beside the game and ends wox); elsewhere the advice goes to stderr and `wox.log`. Lines are `key = value` under `[section]`;
`#`/`;` start comments, values may be quoted, unknown or duplicate keys and unknown values are errors.
**Phase 336:** every key is spelled with `_` and read exactly as listed (lower case; no `-` spelling),
every switch is `on`/`off` (`auto` or an empty value = off; `true`/`false` are refused), and the renamed keys are
refused under their former names (no aliases): `[audio] music` is `music_override`; `[files]` `data`, `save-dir`,
`XEEN_CFG_location`, `mt32-roms`, `sc55-roms`, `cd-tracks` are `data_dir`, `save_dir`, `xeen_cfg_dir`,
`mt32_roms_dir`, `sc55_roms_dir`, `cd_tracks_dir`; the former XEEN.EXE player's `no-music`, `windowed`, retired movie
keys and `music = none` are gone. A `wox.cfg` written before Phase 336 stops the start (`wox.cfg:LINE: unknown setting:
NAME`): delete it (the next window start creates a new one) or run `setup`.
**Relative paths in `wox.cfg` are relative to `wox.cfg`'s own directory.**

| Section | Key | Default | Values |
|---|---|---|---|
| `[display]` | `scale` | `6` in a created file (3 before Phase 335); `3` without the line | `1`..`10` (up to 6 before Phase 333): the 320x200 picture times this, in the screen's own pixels (on Windows the game is DPI aware since Phase 333, so the display scaling setting does not enlarge it) (`auto` = 3). Phase 335: the most the window uses: when it does not fit the screen (Windows: the work area less the frame; X11: the screen less 80 lines for the title bar and panels; 240 lines a scale with `aspect`), the window opens at the largest scale that does, noted in `wox.log` |
| `[display]` | `aspect` | `off` | `on`/`off` (`auto` = off): `on` shows 4:3 as on a CRT |
| `[display]` | `authentic_cursor` | `off` | `on`/`off` (`auto` = off): `on` moves the cursor only when the game shows a frame, as the original (the add-on `pointer_overscan` then has no visible effect: Phase 403) |
| `[display]` | `locked_scale` | `off` | `on`/`off` (`auto` = off; a host option, not original, Phase 332): `on` keeps the picture at `scale` (with `aspect`) in a larger window or in fullscreen, centred with black borders, and the window cannot be made smaller than that; a screen smaller than the locked size (fullscreen) still shows the largest scale that fits. `off`: the largest whole scale that fits the window |
| `[display]` | `fullscreen` | `off` | `on`/`off` (`auto` = off) |
| `[files]` | `data_dir` | `auto` | `auto` = the working directory at launch (`.`); otherwise a directory (relative to `wox.cfg`; write `./auto` for a folder named `auto`) |
| `[files]` | `save_dir` | `auto` | Phase 287: `auto` = the working directory at launch (`.`); otherwise an existing writable directory (relative to `wox.cfg`), never created: a missing or read-only one stops the start (exit status 1) |
| `[files]` | `xeen_cfg_dir` | `auto` | Phase 287: the directory holding the game's `XEEN.CFG` (as `XEEN.CFG` or `xeen.cfg`): `auto` = the data directory (`--data-dir` / `[files] data_dir`), never the save directory nor a `GAME*.GOG` image; otherwise an existing directory (relative to `wox.cfg`; a missing one stops the start, exit status 1). Every reader (the game's configuration, `music_override = auto`, `speech = auto`) takes this one file, and the game writes it back there (Other Options D, an ending). Phase 336: `XEEN_CFG_location` before |
| `[files]` | `mt32_roms_dir`, `sc55_roms_dir`, `cd_tracks_dir` | `auto` | ROM and CD-rip directories: `auto` = `roms/mt32`, `roms/sc55` and `music` beside `wox.cfg` (Phase 331: no environment override, and `cd_tracks_dir = auto` no longer searches the data directory); otherwise a directory relative to `wox.cfg`. Phase 398: `cd_tracks_dir` is ignored (not read, its value kept) while the data directory's CUE/BIN images supply the CD audio (below) |
| `[audio]` | `music_override` | `system` | `auto` (the game's XEEN.CFG selection; any other value overrides it), `system`, `mt32`, `sc55`, `sbpro`, `sb`, `pas`, `adlib`, `wave`, `tap10`, `off` (Phase 286; below) |
| `[audio]` | `speech` | `auto` | `auto`, `on`, `off` (Phase 286; below) |
| `[audio]` (other keys), `[addons]`, `[bugfix]` | ... | | unchanged; see the comments in the generated file |

### `[audio] music_override` and `speech` (Phase 286)

`music_override` (named `music` before Phase 336) names the original DOS music driver (every one from INTRO.CC) and
what plays it. `speech` decides the spoken voices. `auto` reads the game's XEEN.CFG (the DOS installer's choice); every
other value of either key overrides XEEN.CFG. A missing `music_override` key keeps `system`, as before Phase 286; a
missing `speech` key is `auto`.

| `music_override =` | DOS card (XEEN.CFG music) | Driver | Plays on |
|---|---|---|---|
| `auto` | the installer's choice | as XEEN.CFG says | the row below for that driver; PC speaker, None or no XEEN.CFG: no music (reported) |
| `mt32` | Roland LAPC-1 / MT-32 (4) | rolmus | Munt (`mt32_roms_dir`) |
| `sc55` | Roland Canvas / GS (5) | canmus | Nuked-SC55 (`sc55_roms_dir`) |
| `sbpro` | Sound Blaster Pro (3) | promus | two OPL2 chips, stereo |
| `sb` | Sound Blaster (2) | blastmus | one OPL2, mono |
| `pas` | Pro-Audio Spectrum (6) | specmus (the Sound Blaster driver) | one OPL2, mono |
| `adlib` | AdLib (1) | admus | one OPL2, mono |
| `wave` | Wave Blaster (8) | wavemus | Nuked-SC55 (`sc55_roms_dir`) |
| `tap10` | Roland TAP-10 (9) | tapmus | Nuked-SC55 (`sc55_roms_dir`) |
| `system` | (native) | rolmus | the system MIDI device (`midi_device`, `midi_port`) |
| `off` | None (0) | nullmus | nothing |

The PC speaker's music driver is not available. A missing ROM directory or INTRO.CC means no music, with the reason
reported; no other driver stands in.

**The floppy edition** (Phase 373) reads its own INTRO.CC and its own music switch: XEEN.CFG music 1..8 select the same
drivers as above, and **9 is `nullmus`** (the floppy switch has eight cases; its INTRO.CC has no `tapmus`): `auto` then
plays no music and reports "XEEN.CFG music 9 selects nullmus: no music", as any other None. An explicit
`music_override = tap10` is a host setting and is still tried (the floppy INTRO.CC has no `tapmus`: no music, the
reason reported). The floppy INTRO.CC's `canmus` and `wavemus` are other builds than the CD's (Phase 373 analysis).
Since Phase 374 its **`canmus` plays** (XEEN.CFG music 5 or `music_override = sc55`, on
Nuked-SC55 with the SC-55 ROMs; without them the ROM message, as with the CD): as its own build, which differs from
the CD's in the song-volume channels, one more All Notes Off and its init's SB Pro mixer writes; its init's first
message carries a byte XEEN.DAT's start-up leaves from comparing XEEN.CFG's Clouds-ending mark (an original quirk,
reproduced). Since Phase 375 its **`wavemus` (Wave Blaster) plays** too (XEEN.CFG music 8 or
`music_override = wave`, on Nuked-SC55 with the SC-55 ROMs; without them the ROM message, as with the CD): as its own
build, whose bytes on the wire differ from the CD's (a stray D0h byte before every message, raw exclusive messages, its
own rhythm and effect-channel note handling, fade and sweep limit; the module's MIDI receiver parses them as the real
one did). Its `specmus` plays with the model of the CD build (they differ in the FM port and one mixer register,
hardware routing the native model does not have).

| `speech =` | Spoken voices | Cutscene subtitles, dialogue text |
|---|---|---|
| `auto` | as XEEN.CFG's sound card: None plays none; the PC speaker's are not played; the others play | as the original (shown when the card plays no voice) |
| `on` | always (the Sound Blaster driver's timing stands in for None and the PC speaker) | as the original |
| `off` | none (the CD speech too) | always shown; the control panel's Speech stays off |

```ini
[audio]
# the DOS installer's choices (XEEN.CFG)
music_override = auto
speech = auto
```

```ini
[audio]
# the AdLib arrangement, no voices but every line's text
music_override = adlib
speech = off
```

A minimal file with the Phase 270 keys (and Phase 287's `[files]` keys, in the generated file's order):

```ini
[display]
scale = 3
aspect = off
authentic_cursor = off
locked_scale = off

[files]
data_dir = auto
save_dir = auto
xeen_cfg_dir = auto
```

### The `[files]` directories: `data_dir`, `save_dir`, `xeen_cfg_dir` (Phase 287)

The generated `wox.cfg` lists `[files]` as `data_dir`, `save_dir`, `xeen_cfg_dir`, then `mt32_roms_dir`, `sc55_roms_dir`,
`cd_tracks_dir`. The order is documentation only: the parser accepts the keys in any order, and older files without the
new keys keep working (each missing key is `auto`).

| Key | `auto` (the default) | An explicit value | What uses it |
|---|---|---|---|
| `data_dir` | the working directory at launch | a directory (relative to `wox.cfg`); `--data-dir DIR` overrides both | the game's archives `XEEN.CC`, `DARK.CC`, `INTRO.CC` (Phase 398: from the original CDs' CUE/BIN images in it, else from `GAME1.GOG` or `GAME2.GOG` when one holds all three, else the loose files; below); with CUE/BIN images also the CD audio; the default saves of `--no-menu` |
| `save_dir` | the working directory at launch (a window); none in a headless test run | an existing writable directory (relative to `wox.cfg`), never created; `--save-dir DIR` overrides both | the save slots (`XEENnn.WOX`, `DARKnn.WOX`), the add-ons' `ADDONnn.WOX`; the slot list also shows the data directory's saves |
| `xeen_cfg_dir` | the `data_dir` directory (after `--data-dir`) | an existing directory holding `XEEN.CFG` (relative to `wox.cfg`) | the game's configuration (the installer's choices), `music_override = auto`, `speech = auto`; the game writes `XEEN.CFG` back there |
| `[audio] music_override = auto` | — | any other `music_override` value overrides XEEN.CFG's music word | XEEN.CFG offset 4 (the music driver) |
| `[audio] speech = auto` | — | `on` / `off` override XEEN.CFG's sound word | XEEN.CFG offset 0 (the digital driver) |

Resolution, in this order: the data directory; `xeen_cfg_dir`; `XEEN.CFG` read from it; `music_override = auto` and
`speech = auto` take its words (an explicit `music_override` / `speech` wins). The save directory is resolved on its own and
never decides which `XEEN.CFG` is read.

| Situation | Data | Saves | XEEN.CFG |
|---|---|---|---|
| Everything `auto`, started in the game folder | the game folder | the game folder | the game folder's |
| Everything `auto`, started elsewhere (e.g. `cd C:\ && "D:\Might and Magic 4-5\wox.exe"`) | `C:\`: no archives there, so the start stops and names `.\XEEN.CC` | — | — |
| `data_dir = "D:\Might and Magic 4-5"`, the rest `auto`, started elsewhere | the game folder | the working directory | the game folder's |
| As above with `save_dir = "D:\Might and Magic 4-5\saves"` | the game folder | that folder (it must exist) | the game folder's |

A Windows installation with spaces in its path, its saves in their own folder, and `XEEN.CFG` beside the game (the
example GOG folder `D:\Might and Magic 4-5` holds `XEEN.CC`, `DARK.CC`, `INTRO.CC`, `XEEN.CFG` and the disc images
`GAME1.GOG`, `GAME2.GOG`):

```ini
[files]
data_dir = "D:\Might and Magic 4-5"
save_dir = "D:\Might and Magic 4-5\saves"
xeen_cfg_dir = auto
```

Saves elsewhere, a separate `XEEN.CFG` (relative paths are relative to `wox.cfg`'s folder):

```ini
[files]
data_dir = "D:\Might and Magic 4-5"
save_dir = my saves
xeen_cfg_dir = "D:\Games\xeen config"

[audio]
music_override = auto
speech = auto
```

An invalid value stops the game before anything opens (`wox.cfg:LINE: reason`, exit status 2).

### `[addons] please_wait_skip` (Phase 310)

The original game shows a small framed **"Please Wait..."** box over the bottom of the screen while a map loads after
leaving a shop, a town gate or the inn, taking stairs, crossing an outdoor map edge, Town Portal, Lloyd's Beacon or
Mr Wizard (and during a new game's set-up); a fall shows **"Oops..."** in the same box. The original has no timer for
it: the box is visible from the screen refresh after it is drawn until the load finishes (on period hardware the
disk made that noticeable). The native load takes a few milliseconds, so the game holds the box on screen for
**200 ms** (a project decision, not original timing; "Please Wait..." and "Oops..." alike), then the load runs. A menu
Load or a control-panel Load shows no box (as the original).

```ini
[addons]
# off (the default): the original box is shown
please_wait_skip = off
```

`please_wait_skip = on` (or `--addon please_wait_skip`) never shows the "Please Wait..." box. Nothing else changes:
the map load, the game state, saves, sound and input are identical, and the 200 ms hold is skipped with the box; the
fall's "Oops..." is always shown (and held 200 ms) whatever the setting. Like
every add-on it is not original behaviour, it is off by default, and `--addon` adds to `wox.cfg` (an `off` in
`wox.cfg` does not turn off a command-line `--addon`). Headless test runs apply only `--addon`.

### `[addons] protection_skip` (Phase 363)

**Not original behaviour; floppy edition only; off by default.** The floppy World of Xeen asks for a word from the
game's manual at a few doors (event operation 47: "Please turn to page %u, go to line %u, and type in word %u.";
three tries, then the door stays shut). The CD edition has no such question, and the add-on has no effect there.

```ini
[addons]
protection_skip = off
```

`protection_skip = on` (or `--addon protection_skip`) passes the question without asking: nothing is shown, nothing is
typed, no sound plays and there is no wait; the game continues exactly as after a correct word. The question's answer
table is still loaded and its one random draw is still made, so the game's later random numbers are those of a
correct answer. The add-on keeps no
state and is never written to a save or an `ADDONnn` file. As for every add-on, `--addon` adds to `wox.cfg`; an `off`
in `wox.cfg` does not cancel it. The setup tool lists it only when its data folder holds the floppy edition.

### `[addons] pointer_overscan` (Phase 403)

An add-on, NOT original behavior; off by default:

```ini
[addons]
# pointer_overscan: the mouse cursor may move past the right and bottom edges
# of the screen until one pixel of it is visible (and to the left and top
# edges). Clicks act as at the original's edge: only the drawn cursor moves.
# The window's cursor only: no effect with [display] authentic_cursor = on.
pointer_overscan = off
```

The original holds the mouse in its INT 33h range (x 2..318 − cursor width, y 2..198 − cursor height: x 2..309,
y 2..187 for the 9x11 arrow), so the arrow is always whole on screen. With `pointer_overscan = on` (or
`--addon pointer_overscan`, or setup's "Pointer overscan: the cursor slides past the screen edges") the window draws the
arrow where the mouse really is, up to x 319 and y 199: at the right edge one column of the arrow stays visible, at
the bottom edge one row, in the bottom-right corner only its tip (the hotspot pixel); at the left and top edges the
tip reaches 0. Everything the game reads stays in the original range: a click past the old limit acts exactly as a
click at that limit (a click at the bottom-right corner is a click at 309,187), and the game, its saves and its random
numbers are the same with the add-on on or off. It changes only the window's own cursor (`authentic_cursor = off`, the
default). With `[display] authentic_cursor = on` the game draws the original cursor into its pages, which needs the
whole arrow on screen, so the add-on has no visible effect there (`wox.log` notes it); headless runs draw no window
cursor. A pointer outside the picture (the black borders of a larger window) moves nothing, as before.

### `[addons] broken_gear_icons` (Phase 341)

Optional new presentation, off by default. Enable `--addon broken_gear_icons`, or:

```ini
[addons]
broken_gear_icons = on
```

The setup tool also lists **Broken gear icons on the character portraits**. A red
broken sword, breastplate or pendant at a portrait's lower-right corner indicates
any broken weapon, armor or accessory carried by that character. All three can
appear together. Carried and equipped gear count; empty inventory rows,
miscellaneous items and Cursed alone do not. The icons update from the current
inventory, use the game's resolution and palette, and leave the HP gems visible.
The display is suppressed where an open window covers it, and during menus,
cutscenes, game-over and movie hand-offs. No gameplay rules or save data change.

### `[addons] wizard_eye_plus` (Phase 318)

With the Wizard Eye spell on, the original minimap (upper right) shows the whole map around the party, places never
visited included. A click on the minimap (the `=` automap) turns the normal minimap back on, which in the original
hides the cells the party has not seen again: indoors behind the minimap's fog tile, outdoors as the empty backdrop.
With this add-on those cells stay visible through a checkerboard, so the map reads as "known by magic, not yet
visited":

```ini
[addons]
wizard_eye_plus = off
# the style for each kind of map: 1px, 2px or black (the default)
wizard_eye_plus.indoor = black
wizard_eye_plus.outdoor = black
wizard_eye_plus.sky = black
```

| Style | Unseen cells |
|---|---|
| `1px` | every other pixel shows what is there, the others the original's fog (or backdrop) |
| `2px` | the same in 2x2 blocks |
| `black` | every other pixel shows what is there, the others are black |

- **Sky maps** take `.sky`, whether indoor or outdoor: every map where the party can fall, that is, step onto a
  `sky.srf` cell (or a `cloud.srf` cell without Levitate). From the original state archives
  (`src/addon/wizard_eye_plus/make_table.py`): Clouds maps 25–27 (the cloud maps; slot 4's map 26) and 200–204,
  Darkside's Skyroad (maps 89–112), the Elemental Planes (25–28), Olympus and its sewer (37–38), Castle Alamar
  (49–51), the Dungeon of Death level 124, Dragon Clouds (128), the Clouds of the Ancients (129) and their alternate
  mazes. Sky walled in from the walkable floor does not count (Ellinger's, the Western, Southern, Eastern, Northern,
  Darkstone and Dragon Towers, Castles Kalindra and Blackfang), nor operation 52's scripted pits (the Troll Holes'
  holes on Darkside's outdoor maps, the towers' trapdoors). **Outdoor maps** (the rest of the surface) take
  `.outdoor`; every other map `.indoor`.
- Only the cells hidden by the click change; seen cells, the minimap's frame and the party's arrow are the
  original's. Without Wizard Eye, or with the automap off (the original then already shows everything), nothing
  changes.
- Display only: the minimap is drawn by the game exactly as the original; the add-on shows its version on a copy of
  the displayed page, cell by cell, wherever that minimap is on screen: it stays while turning and while a window or
  the control panel is open (a cell a window covers shows the window). The game state, saves, sound, input and the
  game's own frames (captures, traces) are unchanged.
- `--addon wizard_eye_plus` turns it on as well; the three styles are read from `wox.cfg` (an explicit
  `--wox-config` too, also headless). A value other than `1px`, `2px` or `black` stops the start (`wox.cfg:LINE:
  wizard_eye_plus.indoor must be 1px, 2px or black: VALUE`, exit status 2).

### `[addons] world_map` and `character_details`: mouse and keyboard (Phase 396)

Not original behaviour; both add-ons stay off by default (`world_map = on`,
`character_details = on`, or `--addon NAME`). Phase 396 makes every part of them usable with the mouse alone and with
the keyboard alone:

- **world_map:** the world map screen has three buttons at the right of its title row: `-` (zoom out), `+` (zoom in)
  and `Esc` (close). A click shows the button pressed for one pass, then acts. `+` is disabled at 100 % and `-` at
  the whole world (dimmed label; a click does nothing). Zoom: the `-` and `+` buttons, PgUp/PgDn, `+` (or `=`) and
  `-`, or the wheel. Zooming in by a key or the `+` button puts the party in the middle (as far as the map's edges
  allow); the wheel zooms in at the pointer; zooming out keeps the middle. Close: the `Esc` button or Esc (from the map (M) both the world map and the map close; from the
  Quests dialog, with `quest_journal`, it goes back to the dialog). Arrows or a drag pan.
- **character_details:** in the Skills and Conditions popups of the character view, a click, or Up/Down (the
  keypad's 8 and 2 too), on a skill, a condition or a party effect shows what it does in a window beside the popup.
  Down or Up with nothing chosen picks the first such line; at the first or last line they do nothing. "None" and
  "Good" are never chosen; a popup without such a line closes on an arrow, as the original. Any other key or click
  closes the popup, as the original.

### The add-ons in the Ludmeister mod edition (Mod Phase 018)

In a Ludmeister mod session (a data folder with the mod's files, AGENTS.md §1B) every add-on reads the mod's own
facts (since 1.2.0, for the seven add-ons that were off there before).
Their facts come at run time from the mod's files and the native mod rules; no mod table or text is stored in the
program. Controls, keys, layout and settings are those of the CD version.

- `training_preview`: the ladder ends at the mod's town top levels (the game's own training rule).
- The bug fix `spell_description`: a correction replaces the mod's description only where it holds for the mod (the
  mod kept the CD's text and the spell's code): 9 of its 17 corrections; the other 8 spells show the mod's own text.
- `spell_short_description`: the box describes the mod's spell: the CD text where the mod kept the spell, else
  the same wording with the mod's numbers, target, element or effect (spell 67's four conditions do not fit the
  box: it names their count).
- `spell_list_sort`: the same groups and order; an Attack spell's dots show the mod's target (Inferno hits every
  monster in front in the mod). The setting is saved with the mod's saves (`ADDONnn.WOX` in its save folder).
- `character_details`: the explanations name the mod's classes, give the attacks a round by the combat's own
  divisors, and name the mod's spells that cure Heart Broken, Insane, Depressed, Confused and Cursed.
- `prevent_duplicate_learning`: the mod's own teaching sites (found in the mod's scripts when the session starts,
  including the mod's new one in Vertigo) and the guilds.
- `world_map` (with `quest_journal`'s places): the same entrances (checked against the mod's own scripts and its
  guardians' destination); the maps drawn are the mod's.

Setup no longer grays any add-on or bug fix row for a mod data folder.

## Precedence and resolution

- **Data directory:** `--data-dir DIR` > an explicit `[files] data_dir` > `auto` (= `.`, the working directory).
- **Save directory (Phase 287):** `--save-dir DIR` > an explicit `[files] save_dir` > `auto` (= `.`, the working
  directory; before Phase 287 a `saves` folder beside the executable: existing saves there are not moved, so name it
  with `save_dir` to keep using it). A headless test run has no save directory with `auto` (read-only).
- **XEEN.CFG (Phase 287):** the data directory is resolved first, then `xeen_cfg_dir` (`auto` = that data
  directory), then `XEEN.CFG` is read from it, then `music_override = auto` and `speech = auto` take its words; an explicit
  `music_override`/`speech` value overrides them. The save directory plays no part (before Phase 287 a window read the save
  directory's `XEEN.CFG` first). A missing `XEEN.CFG` is reported and the game starts with an empty configuration.
  A headless test run without an explicit location keeps the earlier developer model (the save directory's file,
  else the data directory's; writes into the save directory).
- **Display:** `wox.cfg` `[display]` only; `--fullscreen` overrides `fullscreen`.
- **Start:** `--menu`/`--no-menu` (the last one given) > the default (a window: the main menu; a headless test run:
  the saves).
- **Headless test runs** (`--headless`) read no `wox.cfg` unless `--wox-config FILE` names one; then its `[display]`
  and `[files] data_dir` apply (its audio settings only with `--audio-capture`; its add-ons never).

## Data sources: CUE/BIN images, `GAME1.GOG`, `GAME2.GOG` (Phase 287, Phase 398)

The game reads its three archives straight from a CD image in the data directory, read-only, member by member (the
image is neither extracted nor loaded whole; memory use is that of the three archives, as with loose files). The
choice, in this order, is made for the three archives together, never mixed; `wox` and `setup`
apply the same rules to the same folder (one implementation, `src/app/host_iso.c` / `host_cue.c`):

1. **Phase 398: the original CDs' CUE/BIN images**, when the folder's `*.cue` files (any case; not in subfolders)
   hold exactly one valid CD1 and one valid CD2 (below). The archives come from CD1's `/GAME`, and the CD voice
   audio from the discs' BINs: `[files] cd_tracks_dir` and the OGG rips are then not used.
2. else `GAME1.GOG`, when it is a supported image holding `XEEN.CC`, `DARK.CC` and `INTRO.CC` in one directory (the root,
   else `GAME`), each readable and a CC archive the game can read;
3. else `GAME2.GOG`, by the same rules;
4. else the loose `XEEN.CC`, `DARK.CC` and the optional `INTRO.CC` of the data directory, as before.

**A valid CUE/BIN disc** (Phase 398; a host adaptation: the game's behaviour is unchanged):

- The CUE: `FILE "name" BINARY` (quoted or not; a file beside the CUE, its name matched in any case), `TRACK nn`
  `MODE1/2352`, `MODE1/2048` or `AUDIO`, `INDEX 00` / `INDEX 01` (`02`..`99` accepted, ignored) `mm:ss:ff`, `PREGAP`,
  `POSTGAP`; `REM`, `CATALOG`, `PERFORMER`, `TITLE`, `SONGWRITER`, `FLAGS`, `ISRC` are ignored. One BIN for the whole
  disc and one BIN per track (Redump style) are both accepted and give every track the same position. `PREGAP` and
  `POSTGAP` sectors are not in any BIN; they play as silence.
- Refused, with the reason: other track modes (`MODE2/*`, `CDG`, 2336-byte sectors), a `FILE` type other than
  `BINARY`, malformed lines or times, unknown keywords, track numbers out of order, a missing BIN, a BIN that is not a
  whole number of sectors, an `INDEX 01` missing or past the end of its BIN, lines over 1023 characters, CUEs over
  64 KB, more than 99 tracks or files, more than 16 CUE files in the folder.
- Track 1 is the `MODE1` data track, an ISO 9660 volume (read by the same reader as the GOG images) whose label is
  `NEW_WORLD_1_WORLD_OF_XEEN` (CD1) or `NEW_WORLD_2_WORLD_OF_XEEN` (CD2), with `XEEN.CC`, `DARK.CC` and `INTRO.CC` in
  `/GAME`. The disc is told by its label, as the original does (the label's digit), not by the file names.
- CD1 has exactly 31 tracks, CD2 exactly 30; every other track is `AUDIO` with at least one sector. No track length
  or checksum is fixed, so any correct dump of the two discs is accepted.
- **The set:** exactly one valid CD1 and one valid CD2. One disc only, two CD1s, or a further valid disc: the set is
  not used and the next source is tried. An extra invalid CUE beside a valid pair is ignored; its reason is logged
  (`note: CUE file ignored beside the CUE/BIN set: ...`). A refused set never stops the start: `wox.log` and stderr
  name each CUE and its reason (`note: CUE/BIN images not used: WOX2.cue: the volume label is ..., expected
  NEW_WORLD_1_WORLD_OF_XEEN or NEW_WORLD_2_WORLD_OF_XEEN; ...`).

The CD audio from the images: a track starts at its `INDEX 01`; the game's segments (CD frames, 588 stereo samples
each) run back to back across the disc's audio tracks as with the rips (a segment before its track starts in the
previous track's tail, one past its end continues into the next; clamped to the first and last audio tracks); the
16-bit stereo 44,100 Hz samples are read as stored, a few kilobytes at a time. Measured on the dumps used in development (Phase
398): the BIN's audio lies about 50 ms later than the OGG rips' (a read offset); the BIN is played as
stored.

Supported: ISO 9660 with 2048-byte sectors, and raw CD images of 2352-byte mode-1 sectors (the GOG release's
`GAME1.GOG`/`GAME2.GOG` and a BIN of the original CD are raw mode 1, with the archives in `GAME`). Names match in any
case, with or without the `;1` version. Refused, with the reason: other sector layouts (mode 2, 2336 bytes), other
block sizes, a truncated or malformed image, a member outside the image, duplicate names, multi-extent members, a
member that is not a CC archive. A refused image is named on stderr (`note: archive image not used: ...GAME1.GOG: reason`) and the
next source is tried; when nothing is usable the start stops and lists what it tried (with `CUE/BIN (not usable:
above), ` first when the folder holds a CUE file):

```text
cannot read D:\Might and Magic 4-5/XEEN.CC (the game data directory: --data-dir DIR or wox.cfg [files] data_dir)
game archives tried: GAME1.GOG (not usable: above), GAME2.GOG (absent), then the loose files
```

Only `XEEN.CC`, `DARK.CC` and `INTRO.CC` come from a GOG image (and, from CUE/BIN images, also the CD audio).
`XEEN.CFG` (`xeen_cfg_dir = auto` is the data directory itself, never inside an image), the saves, `wox.cfg`, the CD
voice rips (`[files] cd_tracks_dir`, unless CUE/BIN images are used) and the ROM directories are still read from their
directories. On the GOG installation used in development, the loose CC files beside the images are other builds than the images' (and the original CD's) ones;
with the images present the CD's archives are used.

## Floppy and CD-ROM archives

The game was reconstructed from the CD-ROM release; since Phase 362 it also plays the combined **floppy release** of
World of Xeen, recognised from its archives (never mixed with the CD's: such a folder is refused before anything is
written). With the floppy data the game uses the floppy XEEN.DAT's own title, main menu and credits (Phase 377), the
floppy saves (`.SAV`) and the floppy's 28-byte `XEEN.CFG` (Phase 362), its manual-word copy protection (Phase 363; the
add-on `protection_skip` passes it), its own texts and tables where they differ from the CD's (Phase 364 onward) and its
music drivers (Phases 373–375). The floppy XEEN.EXE's start-up (logos and intro), Other Options' intros and the three
endings play as in the original (Phases 384–388). The floppy edition has no CD audio: `[files] cd_tracks_dir` is
not needed. The GOG.com installation's main folder holds a complete floppy edition (its `XEEN.DAT` is the floppy
program); its `GAME1.GOG` / `GAME2.GOG` images hold the CD edition.

The two releases' archives hold different members (for example the CD's title animation `world0.int`..`world2.int`
against the floppy's `world.int`). When the game stops because a member it needs is not in a CC file, the stop's
message names it (Phase 271; since Phase 288 that sentence is the message itself, followed by the technical line):

```text
Cannot read world0.int from D:\Might and Magic 4-5/DARK.CC (possible floppy/CD-ROM version mismatch)
Technical details: native stop at 16662 status=1 (next=16662) stop=MENU_STOP_START_SPRITES category=resource basis=rule:sprite-load
```

The same line follows the other failures that a missing CC member causes (a rejected start, a failed session start
or Load, the original's fatal driver exit, an audio driver that cannot be loaded). Use one release's complete set of
files (the CD-ROM release's or the floppy release's, not a mixture).

## Ludmeister's Monster Spawn Mod (release 1.2.0)

Since 1.2.0 wox also plays **Ludmeister's Monster Spawn Mod v1.0** (Jeff Ludwig, 2011), a modified floppy World of
Xeen with more and stronger monsters, respawning towns and changed rules. Put the mod's files in the data folder:
its `XEEN.CC`, `DARK.CC` and its own `XEEN.DAT` (the mod's program: wox reads the mod's data and rules from it, read
only); the floppy `INTRO.CC` may be there too, or none. wox checks each file by SHA-256 and refuses any other or
modified file, a partial set, or a mixture with CD or floppy files, with a message naming the problem:

| File | SHA-256 |
|---|---|
| `XEEN.DAT` | `2e6dbb65a05ed572ec8cebab0490b3b239b248943af99e0b9e39250563b9d870` |
| `XEEN.CC` | `45a81e92983db3a01a2fc6d5be42a28cfd8e1d57d4ed484bc1bd9eac96357892` |
| `DARK.CC` | `ff38fcd954ab7fa7a07b8801fe252bd24904d8fb6f428819a4808233f8dae2df` |

A mod session starts at the main menu (no saved start), uses the floppy edition's `XEEN.CFG` format and keeps its
saves apart: in the `ludmeister` folder inside the save directory (created when missing). A mod save is refused in a
CD or floppy session and the reverse. The mod's files are never distributed with wox; the CD and floppy editions
never read any `XEEN.DAT`. The setup tool recognises a mod folder and shows the save folder it uses.

## When the game stops (Phase 288)

Where the native engine cannot go on, the game stops and reports two lines (on stderr, in `wox.log`, and on Windows in
the error dialog):

1. a sentence for the player: the missing file's name when one was found missing; else what the stop is known to be
   (for example `The game could not load the graphics it needs here, so it cannot continue.`, `The game could not
   display this screen, so it cannot continue.`, `This game operation is not yet supported by the native engine.`);
   a stop whose cause has not been reviewed says `The game reached a point the native engine cannot continue from.`
   and anything else `The game stopped because an unexpected operation could not be completed. See the technical
   details for support.`
2. `Technical details: native stop at ADDRESS status=S (next=N) stop=NAMES category=C basis=B`: the original
   address of the step, the engine's status, the next boundary, the stop's symbolic names and how its category was
   established. Quote this line when reporting a problem.

The sentences come from a catalogue of every registered stop that the development project generates; they do not
change what the game does.

Since Phase 289 more stops say where the game stopped, for example `The game could not move the party across the edge
of the map, so it cannot continue.` (the step onto the next map failed), or that an event uses something no event of
the released game uses (`This event gives the party a kind of thing that no event of the released game gives, and the
native engine does not support it.`). `A required game service is unavailable, so the game cannot continue.`
(`category=host`) comes only from a program that does not provide a service the game needs, such as a test harness;
the shipped program always provides it.

## Messages, `wox.log` and errors (Phase 272)

**Windows:** `wox.exe` is a GUI-subsystem program: started from Explorer, a shortcut or `cmd`, it opens
no console window. Its messages go to `wox.log`; a redirection still receives them
(`wox.exe --help > help.txt`, `2> err.txt`). `--help` therefore prints nothing visible without a
redirection, but its usage text is also written to `wox.log`. `--version` writes no log, so on Windows read it
through a redirection or a pipe: `wox.exe --version > version.txt`, `wox.exe --version | more` (cmd) or
`.\wox.exe --version | Write-Output` (PowerShell); the version is also in the executable's Properties > Details.

**`wox.log`** (every window session; Linux too, besides the terminal; a `--headless` test run never writes it):

- Location: beside the executable (the directory of the default `wox.cfg`, also when `--wox-config` names another
  file; independent of `--data-dir`). When that directory is not writable: `%LOCALAPPDATA%\WoX\wox.log`
  (Windows) or `$XDG_STATE_HOME/wox/wox.log`, else `~/.local/state/wox/wox.log`. The second line of each session
  names the file in use. The first line names the game's version (Phase 338).
- Appended, never truncated (delete it to start over). Each entry is one line,
  `YYYY-MM-DD HH:MM:SS.mmm LEVEL text` (local time, milliseconds; `INFO`, `WARN` or `ERROR`):

  ```text
  2026-11-16 20:54:47.396 INFO  session start: WoX (1.0.0)
  2026-11-16 20:54:47.396 INFO  log file: C:\Games\wox\wox.log
  2026-11-16 20:54:47.396 INFO  command line: C:\Games\wox\wox.exe --data-dir D:\nowhere
  2026-11-16 20:54:47.396 ERROR game data directory not found: D:\nowhere (from --data-dir)
  2026-11-16 20:54:47.396 ERROR fatal error: exit status 1
  2026-11-16 20:54:47.398 INFO  session end: exit status 1
  ```

- The game's own messages keep their wording (the same text as on stderr). Lines that other parts write to stdout
  or stderr (the MIDI, MT-32, SC-55 and SB Pro back ends) appear as `[stdout] LINE` / `[stderr] LINE`; a
  `[stderr]` line that reports a failure (`unavailable`, `cannot`, `failed`, `missing`, ...) is `WARN`, others `INFO`.
- If no log can be written, the game still runs; a fatal error is still shown (dialog, stderr).

**Fatal errors** (a window session ending with a nonzero status: a missing data directory or CC file, an unknown
option, a `wox.cfg` error, no display, an unsupported game continuation, the original's fatal driver exit):

- Windows: one standard error dialog (error icon, **OK** only) with the error and the log's path. When the game
  window already shows a picture, the dialog belongs to it and the window keeps showing that last picture behind
  it (it is repainted, e.g. after Alt+Tab; nothing is cleared, the game does not advance, the audio is paused).
  **OK** closes the game, with the same exit status. Before a window exists, the dialog appears alone.
- Linux: no dialog; the message on stderr (as before) and in `wox.log`.
- No dialog for a normal end: the window closed, Ctrl+Q, the game's own "Exit to DOS", the XEEN.EXE hand-off at the
  ending (status 3, logged), `--help`, and never in a `--headless` run.

**`--diagnostic-state`** (developer/test control, off by default; not a `wox.cfg` setting): prints the state-summary
records (`program-start accepted=0 map=... boundary=... volleyend=...`, one per host event such as `main-menu`,
`menu-quit`, `host-shutdown`, `combat-state`, `stopped`, with their `combat-rng-sequence=` lines and the
`game-over frames=` summary) on stdout, exactly as every run printed them before Phase 272. In a window session
they also appear in `wox.log` as `INFO  [stdout] RECORD` (the record after `[stdout] ` is the exact payload). The
development test suites pass it with every headless run.

## Environment variables

The developer capture/trace variables `XEEN_RASTER_TRACE`, `XEEN_RASTER_SKIP_TRACE`, `XEEN_EFFECT_FRAMES`,
`XEEN_SKY_CHECK` and the `*_CAPTURE`/`*_LOG` variables of damage_numbers, monster_difficulty,
spell_short_description, mouse_scroll, town_icons and character_details were removed in Phase 270
and have no effect. Phase 331 removed the installation overrides `XEEN_CD_TRACKS`, `XEEN_MT32_ROMS`
and `XEEN_SC55_ROMS`: they have no effect; name the directories in `wox.cfg` `[files]`. The library paths and the
test/evidence variables are unchanged.

## The setup tool (`setup`, Phase 331)

`setup` (Windows `setup.exe`) sits beside `wox` and its DLLs and edits the two configuration files: `wox.cfg` beside
it and the game's `XEEN.CFG`. It is a host tool, not part of the original game and not the original
`INSTALL.EXE`. Windows: native controls, the standard folder dialog, no extra DLL. Linux: GTK 3 (a build dependency
of `setup` only; without the GTK 3 development files CMake skips the target with a message).

**First run** (no `wox.cfg` beside `setup`, or one with an error and the user agrees to recreate it; or the settings
window's **Initial setup...**, Phase 335, after a question that the current `wox.cfg` will be overwritten: the
settings window hides meanwhile, and closing the first run leaves everything as it was):

1. "GOG version" or "Other version" (its note: "You will have to pick the data, save and XEEN.CFG locations
   yourself."). "Recommended" is shown under GOG when `GAME1.GOG` is in `setup`'s folder. GOG
   sets `save_dir` and `xeen_cfg_dir` to `cloud_saves\WORLD` (`cloud_saves/WORLD` on Linux), creates that
   folder and, when it holds no `XEEN.CFG`, the default one (below).
2. "Vanilla version" (every add-on and bug fix off) or "Enhanced version" (all on except `damage_numbers.stack`;
   the three `wizard_eye_plus` styles `black`; its note names Identify and the World map).
3. `wox.cfg` is written from the defaults with these choices and `music_override = auto`; closing the window before the second
   choice writes nothing.

**Settings window** (then, and on every later start; Phase 404: compact enough to fit 900 screen pixels at 150 % display scaling, placed inside the screen area above the taskbar), titled `WoX - Setup (1.0.1)` with the setup tool's
own version (Phase 338; the first-run screens and the questions keep their titles). Since Phase 373
the data folder comes first: setup detects its edition (CD or floppy) with the game's own detector, then reads the
XEEN.CFG location for that edition, then shows that edition's speech and music settings.

| Frame | Field | wox.cfg / XEEN.CFG |
|---|---|---|
| Game data | Data location (Browse...), and under it what will be used (Phase 398, the same order as wox): "CD edition: CUE/BIN images WOX1.cue (CD1) and WOX2.cue (CD2). Game data and CD audio tracks will be read from them.", "CD edition: GAME1.GOG.", "CD edition: XEEN.CC, DARK.CC and INTRO.CC." or "Floppy edition: XEEN.CC, DARK.CC and INTRO.CC.", with a second line when a CUE/BIN set or a GOG image present was not used ("CUE/BIN not used: WOX2.cue: the volume label is ..."); or why nothing is usable (no folder, no DARK.CC, archives of no known release or of two, and each rejected image's reason). Phase 398 fixed a folder holding only `GAME1.GOG` / `GAME2.GOG` (before: "no DARK.CC") | `[files] data_dir` (auto shown as `.`) |
| XEEN.CFG | XEEN.CFG location (Browse...); disabled until the data folder's edition is detected. Phase 403: changing the Data location never changes this field (before, a field equal to the old Data text followed it); only an empty field takes the first data folder chosen. XEEN.CFG is still read again for the new data folder's edition, without the create question: a missing file or one of the other edition shows the field's note and Create default... | `[files] xeen_cfg_dir`; `auto` shows the Data location's text and is written back while they are equal; a field that kept another folder is written explicitly (e.g. `auto` with `data_dir = A`, Data changed to B: `xeen_cfg_dir = A`, `data_dir = B`). A folder without `XEEN.CFG` offers the edition's default one; Create default... also replaces an unusable one after a question (Phase 335): empty, longer than 30 bytes, or for the floppy edition longer than 28 (a CD one) |
| XEEN.CFG | CD: Speech: on / off | XEEN.CFG word 0: None (0), PC speaker (1) and 3, 4 (no driver) or unknown values are off |
| XEEN.CFG | CD: Music (Roland Sound Canvas marked **recommended**, Phase 335): No music, AdLib, Sound Blaster, Sound Blaster Pro, Roland MT-32 / LAPC-1, Roland Sound Canvas / GS (SC-55), Pro-Audio Spectrum, Wave Blaster, Roland TAP-10, System MIDI | XEEN.CFG word 4 (None, the PC speaker and unknown values show No music); System MIDI is `music_override = system` |
| XEEN.CFG | Floppy: Speech hardware: None, Adlib, Sound Blaster, Sound Blaster Pro, Pro-Audio Spectrum, Disney Sound Source, Covox Sound Master 2, Sound Blaster 16 (the floppy INSTALL.EXE's "Select Speech Hardware" names) | XEEN.CFG word 0 and its port, as the floppy installer writes them (below) |
| XEEN.CFG | Floppy: Music and effects: None, Adlib, Sound Blaster, Sound Blaster Pro, Pro-Audio Spectrum, Roland Canvas / GS (marked **recommended**; Phase 374), Roland LAPC-1 / MT-32, Wave Blaster (Phase 375), System MIDI (the installer's "Select Music and Effects" names; no Roland TAP-10) | XEEN.CFG word 4 and its port; System MIDI is `music_override = system` |
| Game files | Save, MT-32 roms, SC-55 roms, CD tracks location (Browse...); while the data folder holds a valid CUE/BIN set the CD tracks path and its Browse... are hidden and the row reads "CD audio tracks will be read from the CUE/BIN images." (Phase 398; the saved value is kept); likewise while the data folder is the floppy edition the row reads "The floppy edition has no CD audio tracks." (Phase 403; the saved value is kept and shown again with a CD data folder) | `save_dir` (auto shown as `.`), `mt32_roms_dir` (`roms/mt32`; `roms\mt32` on Windows), `sc55_roms_dir` (`roms/sc55`; `roms\sc55` on Windows), `cd_tracks_dir` (`music`); the default text (on Windows with either separator) is written back as `auto`; Browse... opens at the field's folder, or its nearest existing parent; a chosen folder inside `setup`'s folder is written relative to it |

The floppy lists leave out the installer's device wox plays nothing for with the floppy data: PC Speaker (music and speech; never listed). Pro-Audio Spectrum and Roland Canvas / GS are listed
since Phase 374, Wave Blaster since Phase 375 (word 8, 330h, as the floppy installer's menu stores it); Canvas and Wave
Blaster show the SC-55 ROM warning and Download as on the CD. A floppy XEEN.CFG that selects an unlisted device shows
no entry and a note ("XEEN.CFG selects PC Speaker for music, which setup does not offer with the floppy edition: it is
kept unless you choose another"):
its word is kept unless another device is chosen. A word that is no floppy device (music 9, the CD's TAP-10, or past
it; speech past 10) shows a note asking for a choice, and Save refuses until one is made. Changing the data folder
detects the edition again and reads XEEN.CFG again for it (from the XEEN.CFG location, which since Phase 403 stays as it is).
| Display | Fullscreen, Lock scale, Window scale 1..10, CRT aspect ("Best at scale 5 or 10"; Phase 404: one line, the note before it "Recommended to set window scale to 5 or 10") | `fullscreen`, `locked_scale`, `scale`, `aspect` |
| Bottom row | Initial setup..., Addons..., Bugfixes... (Phase 404: before in an Enhancements frame), Save, Cancel. Addons... and Bugfixes... open a list of each flag with its wox.cfg key (the Addons list in two columns since Phase 404; the three Wizard Eye+ styles 1px / 2px / black) | `[addons]`, `[bugfix]`; their OK keeps the change until Save |

Speech and Music are enabled only while a usable `XEEN.CFG` is loaded: 1 to 30 bytes (Phase 335; before it 29 or 30).
The game's start-up (XEEN.DAT 47C1F) zero-fills its 29-byte image and reads at most 29 bytes without checking the
count, so a shorter file (GOG's is 28 bytes) is valid; setup writes a changed one back at its own length (at least 8
bytes, through the music port). Choosing MT-32 or an SC-55
card without the ROMs shows a warning (Save is not blocked), for example "SC-55 ROM directory (D:\\Games\\Xeen\\roms\\sc55) not found - wave plays on Nuked-SC55. The game will not start with this music until the ROMs are there." The system named is the chosen card's (`sc55`, `wave`, `tap10`; `mt32` plays on Munt, whose two ROM files are named when the folder exists but one is missing) (Phase 333A).

**Download** (Phase 335, left of that warning and shown with it) fetches the ROMs from archive.org and puts them in
the MT-32 or SC-55 roms location, creating it: MT-32 `MT-32_v1.07_legacy_ROM_files.zip` (its `MT32_CONTROL.ROM` and
`MT32_PCM.ROM`); SC-55 `Nuked-SC55-CLAP-ROM-files.zip` (the five `.bin` files of
`Nuked-SC55-Resources/ROMs/SC-55-v1.00/`, Nuked-SC55's `mk1-v1.00` set). Every member is checked (CRC-32, size, the
expected count) before anything is written; a ROM file already there is kept. Windows downloads with WinHTTP into
memory (no file is left); Linux runs `curl` (or `wget`) into a temporary file that is deleted afterwards. A failure
shows its reason.

**Save** writes `wox.cfg` in place: comments, blank lines, line endings and every key `setup` does not manage stay
as they were, and only the values that changed are rewritten (a missing key is added to its section). The new text
is checked with the game's own parser before it replaces the file, and `[audio] music_override = auto` (or `system`) and
`speech = auto` are set so that XEEN.CFG's choices take effect. A missing save or XEEN.CFG folder is created on
request. Then `XEEN.CFG` (same file name and length) gets only the changed fields:

- Speech off: word 0 = 0 (the port kept). Speech on when it was off: Sound Blaster Pro (7) at port 220h.
- A changed Music: its word and the port `INSTALL.EXE`'s detection gives that card (AdLib and Sound Blaster 388h,
  Sound Blaster Pro 220h, Pro-Audio Spectrum, Canvas, MT-32 and Wave Blaster 330h; TAP-10 340h, a project choice:
  the installer never detects it). No music: word 0. System MIDI: XEEN.CFG's music is left alone.
- Floppy edition (Phase 373): a changed device writes the floppy INSTALL.EXE's word and the port its detection or its
  own menu gives it. Speech: None 0, Adlib 2 (388h), Sound Blaster 6 (220h), Sound Blaster Pro 7 (220h), Pro-Audio
  Spectrum 8 (388h), Disney Sound Source 5 (378h), Covox Sound Master 2 9 (22Fh), Sound Blaster 16 10 (220h). Music
  and effects: None 0, Adlib 1 (388h), Sound Blaster 2 (388h), Sound Blaster Pro 3 (220h), Pro-Audio Spectrum 6
  (port 0: the floppy installer never sets that device's port slot, no detection does, and choosing it stores 388h in
  the Canvas slot instead (06D16), so its writer writes 0; Phase 374), Roland Canvas / GS 5 (330h, its menu's 06D38;
  Phase 374), Roland LAPC-1 / MT-32 4 (330h). An unchanged device (a PAS file keeps the port it has), System MIDI,
  and a device setup does not offer write nothing.

**Cancel** (or closing the window) writes nothing; it asks first only when something Save would write was changed
(Phase 335).

**The default XEEN.CFG** is the fresh genuine file's 29 bytes with speech and music Sound Blaster Pro (7 and 3, both at
220h), IRQ 7, DMA 1, no ending seen and the intro not played. With floppy data (Phase 373) it is 28 bytes: the floppy
INSTALL.EXE's write for the same choices (a Sound Blaster at 220h, speech and music Sound Blaster Pro, its IRQ and DMA
menus' defaults 7 and 1, "update your Sound Blaster Pro volumes" answered Y, a 386 or later), no ending seen, the
intro not played; the floppy XEEN.CFG has no CD drive byte. Its fields, from INSTALL.EXE's code (Phase 331; the
floppy installer's are the same through 1B, Phase 373):

| Offset | Field |
|---|---|
| 00, 02 | speech driver, its port |
| 04, 06 | music driver, its port |
| 08 | speech IRQ (`/SI#`) |
| 0A..11 | the Clouds ending's mark |
| 12 | an installer flag (role not established; never changed by `setup`) |
| 14 | `/V1`: adjust the Sound Blaster volumes (XEEN.DAT's promus mixer flag) |
| 16, 17 | the Darkside and World endings seen |
| 18 | speech DMA channel (`/SD#`) |
| 1A | the intro played |
| 1C | the CD drive (`/CDx`: letter - `A`) |
