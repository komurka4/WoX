#ifndef XEEN_MOD_MOD_OVERLAY_H
#define XEEN_MOD_MOD_OVERLAY_H
/*
 * Mod Phase 002 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the mod edition profile and the mod
 * data overlay. For src/mod/ and its tests only (tests/test_mod_phase001.py checks the include census).
 *
 * Profile (W1). Mod mode is represented as the floppy edition profile (XEEN_EDITION_FLOPPY) with the mod overlay on
 * top, not as a third xeen_edition value. Basis: the mod program's own readers give the floppy value for every value
 * the floppy profile changes (tools/mod/profile.py; docs/mod/phases/MODPHASE002_*.md): the 27 rows of
 * src/data_floppy/edition.json (the .SAV names, the control panel's seven buttons and texts, the spell target text,
 * the Who-will format, the title's one animation sheet, the manual-word check's texts, the credits page), each located
 * through the mod reader aligned with the row's floppy reader and equal to the floppy bytes; XEEN.CFG read and written
 * in 1Ch bytes (mod 15CCA, 15D0F, 16D21, 32BFD); the party 32Ch / 5F8h bytes (812 / 1528: mod 17EDE, 17EEF, 17FA3,
 * 19791, 29290); op 47's handler (mod 329FE) calling the manual-word check (lcall 1503:0007 = mod 25037), while the
 * mod's scripts carry no op-47 record (Mod Phase 001). So every existing `edition == XEEN_EDITION_FLOPPY` variant
 * point already has the mod's value; a third value would need a mod case at each of them to reproduce the same.
 * xeen_mod_profile_establish re-checks all of it against the user's image at run time.
 *
 * Overlay (W2). The mod's changed program data copied from the user's mod XEEN.DAT (never from the repository) into
 * the native CD-layout DS, on top of the floppy installation (xeen_edition_apply_data): the map's DS rule tables
 * (xeen/mod/mod_data_map.h; element type = src/data's, so the bytes are copied element for element), the texts of its
 * name (far-pointer) tables written into the CD slots the native pointers name, and its two texts. A text longer than
 * its CD slot is kept out of the slot, in the overlay (xeen_mod_overlay_text), as xeen_edition_text does for the
 * floppy; so is a changed text whose CD slot another table shares (Phase 408: the rating "Good"), keyed by its table
 * entry. The far tables are not in the native DS (the CD's far data are constants of native functions): the overlay
 * keeps their typed bytes for the rule batches (xeen_mod_overlay_far). Transactional and preimage-checked: every span
 * is checked before any is written; the DS must be the floppy-installed compiled DS or the already-installed mod DS
 * (idempotent); anything else, an unverified image or a span outside its place is refused without a write.
 *
 * Not connected to a session (the session gate stays closed: xeen_mod_session_check returns IN_DEVELOPMENT). The only
 * entry that runs all of it is the labelled developer/test path xeen_mod_developer_prepare (headless).
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/edition.h"
#include "xeen/mod/mod_data_map.h"
#include "xeen/mod/mod_image.h"
#include "xeen/mod/mod_rules.h"
#include "xeen/mod/addon/addon_facts.h"

typedef enum {
    XEEN_MOD_PROFILE_OVERLAY,    /* a floppy overlay row: its bytes in the floppy-installed DS at the CD offset */
    XEEN_MOD_PROFILE_EXTERNAL,   /* a floppy external text: xeen_edition_text(FLOPPY, cd offset) */
    XEEN_MOD_PROFILE_PROTECTION, /* a manual-word check text: xeen_edition_protection_text(FLOPPY, role) */
    XEEN_MOD_PROFILE_TEXT        /* a floppy-only title text: xeen_edition_floppy_text(FLOPPY, role) */
} xeen_mod_profile_kind;
typedef struct {
    const char *id;         /* the src/data_floppy/edition.json row */
    xeen_mod_profile_kind kind;
    uint16_t key;           /* the CD offset (OVERLAY, EXTERNAL) or the role (PROTECTION, TEXT) */
    uint16_t mod_offset;    /* the mod DS offset its mod reader names */
    uint16_t size;
    uint32_t reader;        /* the mod reader's analysis address */
} xeen_mod_profile_row;
typedef struct {
    const char *id;
    uint32_t address;       /* the mod instruction's analysis address */
    uint8_t bytes[6];       /* its bytes: the opcode and the profile immediate */
    uint8_t length;
    const char *use;        /* the profile value it establishes */
} xeen_mod_profile_fact;
typedef struct {
    xeen_edition edition;   /* XEEN_EDITION_FLOPPY: the mod program's profile values are the floppy ones */
    unsigned rows, facts;   /* checked against the image */
} xeen_mod_profile;
/* The profile rows and code facts (src/mod/mod_profile.inc). */
const xeen_mod_profile_row *xeen_mod_profile_rows(size_t *count);
const xeen_mod_profile_fact *xeen_mod_profile_facts(size_t *count);
/* Establishes the mod profile from IMG: every fact's bytes are at its mod address, and every row's mod bytes equal
 * the floppy row (an overlay row as the floppy installer writes it over CD_DS, CD_SIZE bytes of the compiled DS; a
 * text as edition.c returns it). 1 with *OUT set, else 0 with WHY. */
int xeen_mod_profile_establish(const xeen_mod_image *img, const uint8_t *cd_ds, size_t cd_size,
                               xeen_mod_profile *out, char *why, size_t why_size);

/* One overlay span: SIZE bytes for the CD DS offset CD_OFFSET. */
typedef struct {
    const char *table;      /* the map entry id */
    uint16_t cd_offset;     /* the text's, or (external, Phase 408) the far-pointer table entry's own offset: a mod
                             * text whose CD slot another table shares, read by far_text for that entry only */
    uint16_t size;          /* bytes written (an external text: its length with the terminator) */
    uint32_t mod_at;        /* the bytes' offset in the overlay's copy */
    uint8_t external;       /* 1: a text longer than its CD slot, not written (xeen_mod_overlay_text) */
    uint8_t far;            /* 1: a far table (not in the native DS; xeen_mod_overlay_far) */
} xeen_mod_overlay_span;
typedef struct {
    uint8_t *bytes;         /* the copies of the mod bytes the spans name (owned) */
    size_t bytes_size;
    xeen_mod_overlay_span *spans;
    size_t count;
} xeen_mod_overlay;
/* Builds the overlay from IMG with the map's tables (xeen_mod_tables): IMG must be the verified mod XEEN.DAT, every
 * table's span inside its place and its readers holding, every name-table pointer a DGROUP pointer to a terminated
 * text. CD_DS (CD_SIZE bytes: the compiled initialized DS, xeen_program_ds_image) gives the CD text slots. 1, or 0
 * with WHY and nothing held. */
int xeen_mod_overlay_build(const xeen_mod_image *img, const uint8_t *cd_ds, size_t cd_size, xeen_mod_overlay *ov,
                           char *why, size_t why_size);
/* The same with TABLES (COUNT) instead of the map: the controls of the tests. */
int xeen_mod_overlay_build_tables(const xeen_mod_image *img, const xeen_mod_table *tables, size_t count,
                                  const uint8_t *cd_ds, size_t cd_size, xeen_mod_overlay *ov, char *why,
                                  size_t why_size);
void xeen_mod_overlay_free(xeen_mod_overlay *ov);
/* Installs OV into DS (DS_SIZE >= 65536). The first CD_SIZE bytes of DS must equal CD_DS with the floppy data
 * installed (xeen_edition_apply_data), apart from spans already holding the mod bytes. Returns 1 (nothing changes on
 * a second call), or 0 with WHY and DS untouched. */
int xeen_mod_overlay_apply(const xeen_mod_overlay *ov, uint8_t *ds, size_t ds_size, const uint8_t *cd_ds,
                           size_t cd_size, char *why, size_t why_size);
/* The mod text that replaces the CD text at CD_OFFSET but does not fit its slot, or NULL (the DS text is live). */
const char *xeen_mod_overlay_text(const xeen_mod_overlay *ov, uint16_t cd_offset);
/* The typed bytes of the far table TABLE (a map entry id) and their size, or NULL. */
const uint8_t *xeen_mod_overlay_far(const xeen_mod_overlay *ov, const char *table, size_t *size);

/* DEVELOPER/TEST PATH ONLY (labelled; not a session): opens DIR/XEEN.DAT (the verified mod image), establishes the
 * profile, builds the overlay, fills DS (DS_SIZE >= 65536) from CD_DS as the game does (game_resources.c), installs the
 * floppy data and then the overlay. On success the caller owns *OV (xeen_mod_overlay_free). 1, or 0 with WHY. */
int xeen_mod_developer_prepare(const char *dir, const uint8_t *cd_ds, size_t cd_size, uint8_t *ds, size_t ds_size,
                               xeen_mod_profile *profile, xeen_mod_overlay *ov, char *why, size_t why_size);

/* Mod Phase 003: the mod's native rules (xeen/mod/mod_rules.h, xeen_mod_ludmeister_rules) established against IMG:
 * each rule's instruction at its mod address with the table's value (src/mod/mod_rules.c). 1, else 0 with WHY. */
int xeen_mod_rules_establish(const xeen_mod_image *img, char *why, size_t why_size);

/* DEVELOPER/TEST PATH ONLY (labelled; not a session; Mod Phase 003): a movement state in mod mode. DEV holds the
 * profile and the overlay the state was built with. */
struct xeen_movement;
typedef struct {
    xeen_mod_profile profile;
    xeen_mod_overlay overlay;
    /* Mod Phase 004: the data view built from the overlay (installed by xeen_mod_developer_movement; released by
     * xeen_mod_developer_free): the texts kept out of their CD slots and the creation far tables. */
    xeen_mod_text texts[16];
    xeen_mod_data data;
    /* Mod Phase 018 (owner decision Q14): the mod-aware add-ons' facts (xeen/mod/addon/addon_facts.h), built and
     * installed by the session's construction (xeen_mod_session_open), released by its close. */
    xeen_mod_addon_facts addons;
} xeen_mod_developer;
/* Mod Phase 004: builds DATA (with TEXTS, room for COUNT) from OV: every text the overlay keeps out of its CD slot and
 * the far tables of xeen/mod/mod_rules.h's XEEN_MOD_FAR_* (the map's far_46d0_class_skill, far_46d1_race_skill,
 * far_46d3_class_spells at their sizes). 1, or 0 with WHY when a table is missing or short or the texts do not fit. */
int xeen_mod_data_build(const xeen_mod_overlay *ov, xeen_mod_text *texts, size_t count, xeen_mod_data *data,
                        char *why, size_t why_size);
/* Opens DIR/XEEN.DAT (the verified mod image), establishes the rules, clears M and fills M->ds as
 * xeen_mod_developer_prepare does (the compiled DS CD_DS, the floppy data, the mod overlay), builds and installs the
 * data view (Mod Phase 004), then sets the carrier M->mod_mode = XEEN_MOD_MODE_LUDMEISTER. 1, or 0 with WHY (DEV then
 * holds nothing to free). */
int xeen_mod_developer_movement(const char *dir, const uint8_t *cd_ds, size_t cd_size, struct xeen_movement *m,
                                xeen_mod_developer *dev, char *why, size_t why_size);
void xeen_mod_developer_free(xeen_mod_developer *dev);

/* Mod Phase 004, DEVELOPER/TEST PATH ONLY: installs DATA as the Ludmeister mod's data view (xeen/mod/mod_rules.h,
 * xeen_mod_ludmeister_data; the developer entries do, before they set a mode), and releases it (only if it is the
 * installed one). The view borrows DATA: it must outlive every mod-mode game and movement that reads it. An incomplete
 * view (a far table missing) is refused (0); 1 when installed. */
int xeen_mod_data_install(const xeen_mod_data *data);
void xeen_mod_data_release(const xeen_mod_data *data);
#endif
