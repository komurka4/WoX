#ifndef XEEN_ADDON_PROTECTION_SKIP_H
#define XEEN_ADDON_PROTECTION_SKIP_H
/* Owner-approved add-on protection_skip (Phase 363; NOT original XEEN.DAT behavior, off unless --addon
 * protection_skip or wox.cfg [addons] protection_skip = on; owner decisions after Phases 359 and 360,
 * docs/reference/FLOPPY_PROTECTION_SKIP.md sections 5 and 6).
 *
 * The floppy edition's operation 47 asks for a word from the game's manual (the check 251BE; src/game/
 * game_protection.c). With the add-on on, the check still loads the world's answer table and XOR-decodes it into the
 * work buffer DS:9FA7 (the CD layout's 9C6F) and makes its one random(0, 4Ah) / random(0, 5Ah) draw, so the game's
 * later random numbers and the buffer are those of a correct answer; then the script continues exactly as after a
 * correct answer (the next record). Nothing is shown: no window 0Bh, prompt, input poll, sound (14h or 15h) or wait.
 *
 * The CD edition has no operation 47 (the CD XEEN.DAT skips the record): the add-on has no effect there. It keeps no
 * state and is never written to a save or an ADDONnn file.
 *
 * The flag is read in src/game/game_protection.c (protection_begin), its only hook. */

/* Nonzero while the add-on is on (set by the host from --addon / wox.cfg). */
extern int xeen_protection_skip_on;
#endif
