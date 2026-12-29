# Changes

## WoX 1.2.1 (wox 1.2.1, setup 1.2.1)

Changes since 1.2.0.

### Fixed

- Ludmeister's Monster Spawn Mod: the **Quick Reference Chart** showed `+ 3` instead of `Good` as the condition of a
  healthy character, and the text after it had the wrong colour. The mod's rating text no longer replaces the other
  uses of the word "Good". The CD and floppy editions were not affected.

### Changed

- `setup`: `character_details` and `wizard_eye_plus` have changed places in the list of add-ons, so Wizard Eye+ now
  stands directly above its style lists.

## WoX 1.2.0 (wox 1.2.0, setup 1.2.0)

Changes since 1.1.0.

### New: Ludmeister's Monster Spawn Mod v1.0

WoX now also runs **Ludmeister's Monster Spawn Mod v1.0** (Jeff Ludwig, 2011), a fan modification of the floppy
release with more and stronger monsters, towns and dungeons that fill up again, and changed rules for spells, items,
training and time.

- Put the mod's `XEEN.CC`, `DARK.CC` and its own `XEEN.DAT` in the data folder. wox reads the mod's data and rules from
  the mod's `XEEN.DAT` (read only) and accepts only the exact files of v1.0 (checked by SHA-256); a partial or mixed
  set is refused with a message. The CD and floppy editions still never read any `XEEN.DAT`.
- A mod game starts at the main menu and uses the floppy edition's `XEEN.CFG` format. Mod saves are kept in a
  `ludmeister` folder inside the save folder, and a mod save is refused by a CD or floppy game and the reverse.
- The mod's rules were compared with the mod's own program step by step (its new game, many fights, towns, guilds,
  training, shops, saving and loading, both worlds).
- `setup` recognises a mod folder, shows the save folder it uses and writes its `XEEN.CFG` in the floppy format.
- The optional add-ons work in a mod game with the mod's own facts: the spell box, the spell list's target dots and
  the spell description fixes describe the mod's spells; the training ladder uses the mod's town limits; the
  character details name the mod's classes; duplicate learning is refused at the mod's own teachers; the world map and
  the quest journal's places work as in the original game.

### Fixed

- An item whose price works out negative (a material outside the original tables, which no shop or treasure was seen
  to produce) is now priced as the original program prices it (an unsigned division), in every edition.

## WoX 1.1.0 (wox 1.1.0, setup 1.1.0)

Changes since 1.0.0.

### New: the floppy edition of World of Xeen

WoX now also runs the **floppy release** of World of Xeen. It recognises the edition from the data files; a folder
that mixes the two editions, or holds an unknown one, is refused before anything is written.

- The floppy start-up (its XEEN.EXE logos and intro), title screen, main menu, credits and Other Options, including
  the Clouds and Darkside intros.
- All three floppy endings: Clouds, Darkside and the World of Xeen ending.
- The floppy save slots (`.SAV`) and the floppy's `XEEN.CFG` are read and written as the original does.
- The floppy's own texts, control panel, window layouts and other data where they differ from the CD, for example
  the temple's uncurse price.
- The manual-word copy protection ("type the word from page ... of the manual") works as in the original; the
  optional add-on `protection_skip` passes it without asking (below).
- The floppy music drivers: Roland Sound Canvas / GS and Wave Blaster, besides the drivers shared with the CD
  (AdLib, Sound Blaster, Roland MT-32, ...).
- The floppy edition has no CD voice and CD audio tracks; the floppy speech hardware choices are supported.
- All three endings were reached by playing through the floppy game and compared with the original program step by
  step.

### New: CD images in CUE/BIN format

- The original CDs' CUE/BIN images can be used directly as the game data: put the `.cue` and `.bin` files of both
  CDs in the data folder (one BIN per disc or one per track).
- The CD voice and audio then play straight from the images, so no separate rips of the CD tracks are needed.
- Order of preference when several are present: CUE/BIN images, then `GAME1.GOG` / `GAME2.GOG`, then the loose
  `XEEN.CC`, `DARK.CC` and `INTRO.CC`. Why an image was not used is written to `wox.log`.

### New add-ons (not original behaviour; all off by default)

- `broken_gear_icons`: red sword, armour and pendant icons on a character's portrait show broken weapons, armour or
  accessories.
- `prevent_duplicate_learning`: a skill or spell a character already knows is refused before the fee is paid.
- `protection_skip` (floppy edition only): the manual-word copy protection passes without asking.
- `quest_award_notices`: a short notice slides into the 3D view when a quest is given or completed, or a title is
  received.
- `pointer_overscan`: the mouse cursor can move past the right and bottom screen edges until only its tip is
  visible; clicks act as at the original's edge.

### Changes to existing add-ons

- `world_map`: `-`, `+` and `Esc` buttons on the world map screen, so it can be used with the mouse alone; zooming
  in with `+` centres on the party, the mouse wheel zooms at the pointer.
- `character_details`: Up and Down choose a line in the Skills and Conditions lists, as a click does.

### New: screenshots

- **Print Screen** saves the game screen as a PNG in a `screenshot` folder; the file name includes the save's
  title and the time, and a short notice confirms it.

### Setup

- The data folder is chosen first and its edition (CD or floppy) is detected; `XEEN.CFG` is then read and created
  in that edition's format, and the speech and music lists are the edition's.
- Floppy music choices: Pro Audio Spectrum, Roland Canvas / GS and Wave Blaster.
- CUE/BIN images are recognised; the data folder's note says what will be used.
- A data folder holding only `GAME1.GOG` / `GAME2.GOG` is now recognised (it said "no DARK.CC" before).
- The CD tracks row explains when it is not needed: with CUE/BIN images, and with the floppy edition.
- Changing the data location no longer changes the `XEEN.CFG` location.
- The new add-ons are listed.
- The settings and Addons windows fit on smaller screens (up to 900 pixels high at 150 % display scaling); the
  Addons list has two columns, and the windows open inside the area above the taskbar.

### Fixes: closer to the original (both editions)

- Typing in a word entry (a riddle's answer, a name) no longer shifts the prompt one pixel per key.
- "Nothing here." interrupted by a fight no longer leaves its parchment under the arrow buttons.
- Yes/no questions: the buttons are drawn before the text, the text starts at the left as in the original, and the
  shop questions use the normal font.
- Event texts: the first line after a centred text keeps the right alignment, the stat-check event shows its line in
  the bottom window, and the guide on Darkside map 121 shows its whole first page.
- The character chosen at a "Who will" or Unlock prompt is forgotten at the next event, as in the original (before,
  later treasure could go to the wrong character), and kept across a Load from the game, as the original does.
- The intro and ending movies run at the original's timing, and the Darkside intro plays its two music cues as the
  original does.
