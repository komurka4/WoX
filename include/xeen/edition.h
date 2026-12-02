#ifndef XEEN_EDITION_H
#define XEEN_EDITION_H
/*
 * Phase 362: the release the game's archives belong to (the edition profile). The CD release (World of Xeen CD,
 * the one the compiled program data is from) and the combined floppy release are told apart by their archives alone,
 * never by save names, XEEN.CFG's length or directory names, and never by XEEN.DAT (not read at run time).
 *
 * XEEN.CC and DARK.CC: the initial-state template each one carries (its first 5 / 6 members, laid out contiguously
 * after the directory; the 19314 copy that makes XEEN.CUR / DARK.CUR, game_pairs.c's cur_create) holds every map's
 * event script, so it differs wherever the releases' scripts do (the floppy's op-47 records: Phase 361's census). Its
 * length and FNV-1a 64 digest identify the release. INTRO.CC (optional) by the digest of its stored directory.
 * Anything else, or archives of two releases, is refused before the game starts (before any save or configuration
 * write).
 *
 * The native's DS keeps the CD layout in both editions. What the floppy edition changes is listed in edition.c and
 * the Phase 362 report: the Darkside party file's length (1528 bytes, the CD's 1530 without its Text/Speech bytes,
 * which the floppy edition neither reads nor writes), XEEN.CFG's 28 bytes, the slot files' .SAV names (the CD texts
 * replaced by the floppy's), the control panel's T and P (no Text/Speech options), op 47 (the manual-word check, Phase
 * 363: its texts and answer tables below, the check in game_protection.c), the title menu's one animation sheet and
 * single credits page (Phase 377: game_menu.c), and no floppy movies yet (refused by the host).
 */
#include <stddef.h>
#include <stdint.h>
typedef enum {
    XEEN_EDITION_CD = 0, /* the default of every zeroed structure: the CD release */
    XEEN_EDITION_FLOPPY = 1
} xeen_edition;
/* An archive's release, from its contents. */
typedef enum {
    XEEN_ARCHIVE_UNKNOWN,
    XEEN_ARCHIVE_CD,
    XEEN_ARCHIVE_FLOPPY
} xeen_archive_release;
typedef enum {
    XEEN_CC_XEEN,
    XEEN_CC_DARK,
    XEEN_CC_INTRO
} xeen_cc_role;
/* The release of archive BYTES (N bytes) in ROLE; XEEN_ARCHIVE_UNKNOWN for a malformed or unrecognised one. */
xeen_archive_release xeen_edition_classify(xeen_cc_role role, const uint8_t *bytes, size_t n);
/* The edition of the archives: DARK.CC required; XEEN.CC and INTRO.CC when given (non-NULL). Returns 1 with *OUT set,
 * else 0 with the reason in WHY (WHY_SIZE bytes; may be NULL): an unrecognised archive, or archives of two
 * releases. */
int xeen_edition_detect(const uint8_t *xeen_cc, size_t xeen_size, const uint8_t *dark_cc, size_t dark_size,
                        const uint8_t *intro_cc, size_t intro_size, xeen_edition *out, char *why, size_t why_size);
/* "CD" or "floppy". */
const char *xeen_edition_name(xeen_edition);
/* The party file maze.pty of world 0 (Clouds: 812 bytes in both) or 1 (Darkside: CD 1530, floppy 1528). */
size_t xeen_edition_party_bytes(xeen_edition, unsigned world);
/* XEEN.CFG: the bytes the program reads (CD 29, floppy 28) and writes (CD 30, floppy 28). */
size_t xeen_edition_config_read_bytes(xeen_edition);
size_t xeen_edition_config_write_bytes(xeen_edition);
/* Original floppy data in native CD-layout slots (src/data_floppy): transactional, idempotent; refuses an
 * unexpected row preimage or initialized CD base without writing. CD is a no-op; floppy needs a 65536-byte DS. */
int xeen_edition_apply_data(xeen_edition, uint8_t *ds, size_t ds_size);
/* Compatibility entry: calls the same data installer. */
int xeen_edition_apply_texts(xeen_edition, uint8_t *ds, size_t ds_size);
/* Longer original floppy text selected by its CD role offset, or NULL for a live DS text. */
const char *xeen_edition_text(xeen_edition, uint16_t cd_offset);
/* Phase 363: the floppy manual-word check's own texts (floppy DS; the CD DS has none of them), by role. Each is the
 * floppy program's text that its reader, the check 251BE, uses (tools/floppy/edition_texts.py, FLOPPY_ONLY rows):
 *   PROMPT          DS:53B0 through the far pointer DS:5396 (the sprintf 14BA2 at 25263: page, line, word)
 *   INCORRECT_LINE  DS:54B0 (4B4CE at 252E1), then INCORRECT DS:54BC (252EF), after a wrong or empty word
 *   TABLE_DARKSIDE  DS:549D "timer.drv" and TABLE_CLOUDS DS:54A7 "cpstruct": the answer tables' archive members,
 *                   loaded by 18772 at 251EC (DS:94 nonzero: Darkside) */
typedef enum {
    XEEN_PROTECTION_PROMPT,
    XEEN_PROTECTION_INCORRECT_LINE,
    XEEN_PROTECTION_INCORRECT,
    XEEN_PROTECTION_TABLE_DARKSIDE,
    XEEN_PROTECTION_TABLE_CLOUDS
} xeen_protection_text;
/* The text of ROLE in edition E; NULL for the CD (no such texts) or an unknown role. */
const char *xeen_edition_protection_text(xeen_edition, xeen_protection_text);
/* Phase 377: the floppy title menu's own texts (floppy DS; the CD's credits are credits.bin's pages), by role. Each
 * is the floppy program's text its reader in the credits page 164D4 uses (src/data_floppy, mode "text"):
 *   CREDITS_BACKGROUND  DS:48A1 "marb.raw" (164E9, the page's raw load 1871B)
 *   CREDITS             DS:48AA, the whole page (164F7, text window 0) */
typedef enum {
    XEEN_FLOPPY_TEXT_CREDITS_BACKGROUND,
    XEEN_FLOPPY_TEXT_CREDITS
} xeen_floppy_text;
/* The text of ROLE in edition E; NULL for the CD (no such texts) or an unknown role. */
const char *xeen_edition_floppy_text(xeen_edition, xeen_floppy_text);
/* The answer table of WORLD (0 Clouds, else Darkside): the bytes 251BE XOR-decodes (byte i ^= i & FFh; Clouds 4B0h,
 * Darkside 5B0h, 25205..25216) and the upper bound of its random(0, bound) draw (Clouds 4Ah, Darkside 5Ah: 75 and 91
 * records of 16 bytes; 25218..2522A). */
size_t xeen_edition_protection_table_bytes(unsigned world);
uint16_t xeen_edition_protection_bound(unsigned world);
/* Decodes the LENGTH bytes of an answer table in place: byte i ^= i & FFh (251FA..25216). */
void xeen_edition_protection_decode(uint8_t *table, size_t length);
/* The answer table's 16-byte records: page, line and word bytes, then the answer's NUL-terminated text (251BE reads
 * record + 0..2 for the prompt and compares the input with record + 3). */
#define XEEN_PROTECTION_RECORD_BYTES 16u
#define XEEN_PROTECTION_ANSWER 3u
/* The most characters the check's line input takes (1806:0816's argument 14h at 2528B). */
#define XEEN_PROTECTION_INPUT_LIMIT 20u
/* The attempts before the check fails (25314: SI < 3) and the ticks each "Incorrect!" waits (2530E: elapsed < 32h). */
#define XEEN_PROTECTION_ATTEMPTS 3u
#define XEEN_PROTECTION_WAIT_TICKS 50u
#endif
