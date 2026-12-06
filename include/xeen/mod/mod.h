#ifndef XEEN_MOD_MOD_H
#define XEEN_MOD_MOD_H
/*
 * Mod Phase 001 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the Ludmeister mod edition's entry
 * points for the host (wox) and setup. Ludmeister's Monster Spawn Mod v1.0 installs over a floppy World of Xeen: its
 * XEEN.CC and DARK.CC replace the floppy archives (their initial-state templates identify them, as edition.c does for
 * the CD and floppy releases), INTRO.CC stays the floppy edition's (the mod ships none), and its XEEN.DAT replaces the
 * program (read at run time in mod mode only: xeen/mod/mod_image.h).
 *
 * The host asks only after xeen_edition_detect refused the archives (src/app/explore.c), so CD and floppy sessions
 * never reach this code. Mod mode does not start a game session yet: the rules are not implemented (Mod Phase 002+), so
 * after a successful detection and read the host stops with an explicit message (no playable-but-wrong mod session).
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/edition.h"

/* Whether BYTES (N) is the mod's XEEN.CC (ROLE XEEN_CC_XEEN) or DARK.CC (XEEN_CC_DARK), by its initial-state template
 * (length and FNV-1a 64 digest, the edition.c method); 0 for INTRO.CC (the mod has none) and anything else. */
int xeen_mod_archive(xeen_cc_role role, const uint8_t *bytes, size_t n);

typedef enum {
    XEEN_MOD_ARCHIVES_NONE,    /* neither XEEN.CC nor DARK.CC is the mod's: not a mod folder */
    XEEN_MOD_ARCHIVES_REFUSED, /* the mod's archives, but partial or mixed (WHY) */
    XEEN_MOD_ARCHIVES_MOD      /* the mod's XEEN.CC and DARK.CC, with the floppy INTRO.CC or none */
} xeen_mod_archives;
/* The archives' relation to the mod (any pointer may be NULL: that archive is absent). WHY (WHY_SIZE) gets the reason
 * of a refusal and is emptied otherwise. Reads only the given bytes (no file access). */
xeen_mod_archives xeen_mod_detect_archives(const uint8_t *xeen_cc, size_t xeen_size, const uint8_t *dark_cc,
                                           size_t dark_size, const uint8_t *intro_cc, size_t intro_size, char *why,
                                           size_t why_size);

typedef enum {
    XEEN_MOD_SESSION_NOT_MOD,       /* not a mod folder: the caller keeps its own refusal */
    XEEN_MOD_SESSION_REFUSED,       /* a mod folder that cannot run: partial/mixed archives, XEEN.DAT missing or wrong */
    XEEN_MOD_SESSION_IN_DEVELOPMENT, /* the mod's archives and its verified XEEN.DAT, the gate closed: not playable */
    XEEN_MOD_SESSION_READY           /* Mod Phase 013: the same with the gate open: the host starts a mod session */
} xeen_mod_session;
/* Mod Phase 013: the mod session gate (Phase 406 O-B; the owner's approval of 2026-12-04, after Mod Phase 012): the ONE
 * predicate that lets xeen_mod_session_check answer READY instead of IN_DEVELOPMENT. */
int xeen_mod_session_gate_open(void);
/* The host's check of a data folder DIR whose archives xeen_edition_detect refused: the archive relation, then (mod
 * archives only) the reader opens DIR/XEEN.DAT read-only and verifies it. MESSAGE (MESSAGE_SIZE) gets the text to
 * report for REFUSED and IN_DEVELOPMENT, the session's note for READY, and is emptied for NOT_MOD. Never starts a
 * session itself (the host does: xeen/mod/mod_session.h). */
xeen_mod_session xeen_mod_session_check(const char *dir, const uint8_t *xeen_cc, size_t xeen_size,
                                        const uint8_t *dark_cc, size_t dark_size, const uint8_t *intro_cc,
                                        size_t intro_size, char *message, size_t message_size);
/* Mod Phase 013: the mod saves' rules, owner decisions Q5 (a mod-only save folder, the mod's own file names) and Q6
 * (cross-edition saves refused both ways). A slot or CUR file's edition is its archive directory's (src/mod/mod_saves.c:
 * the mod templates' directory SHA-256; no mod content). */
typedef enum {
    XEEN_MOD_SAVE_OTHER,    /* not a mod save file (a CD or floppy save, or no archive) / not a slot or CUR name */
    XEEN_MOD_SAVE_CLOUDS,   /* the mod's Clouds state archive (XEENnn.SAV, XEEN.CUR) / a Clouds slot or CUR name */
    XEEN_MOD_SAVE_DARKSIDE  /* the mod's Darkside state archive (DARKnn.SAV, DARK.CUR) / a Darkside slot or CUR name */
} xeen_mod_save_kind;
/* The file BYTES (N) as a mod save: its directory compared with the mod templates'. */
xeen_mod_save_kind xeen_mod_save_kind_of(const uint8_t *bytes, size_t n);
/* The same for the file PATH (only its directory is read); OTHER when it cannot be read. */
xeen_mod_save_kind xeen_mod_save_file_kind(const char *path);
/* The world of a save-file NAME (any case): XEEN##.SAV, XEEN##.WOX, XEEN.CUR -> CLOUDS; DARK... -> DARKSIDE; else OTHER. */
xeen_mod_save_kind xeen_mod_slot_name(const char *name);
/* The mod-only save folder's name inside the configured save directory (one definition: wox's save path and setup's
 * Save location row, owner request after Mod Phase 016). */
#define XEEN_MOD_SAVE_FOLDER "ludmeister"
/* XEEN_MOD_SAVE_FOLDER. */
const char *xeen_mod_save_folder_name(void);
/* SAVE_DIR/ludmeister into OUT (N), created when missing. 2 when created now, 1 when it existed, 0 with WHY. */
int xeen_mod_save_folder(const char *save_dir, char *out, size_t n, char *why, size_t why_size);
/* "Ludmeister's Monster Spawn Mod v1.0" */
const char *xeen_mod_name(void);
/* Setup's sentence for a mod folder (Mod Phase 013, owner decision QS; shortened after Mod Phase 016 to fit the Windows
 * window's two-line data note): its XEEN.DAT needed too; the floppy XEEN.CFG. */
const char *xeen_mod_setup_note(void);
#endif
