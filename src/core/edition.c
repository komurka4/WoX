/*
 * Phase 362: the edition profile (xeen/edition.h): the archives' release, and the few values the floppy release
 * changes for the native's CD-layout state. Evidence: xeen_dat_evidence/phase362 (census/signatures.py, the floppy
 * Save/Load route) and tools/floppy/edition_texts.py; Phase 359 section 5 (party and XEEN.CFG lengths).
 */
#include "xeen/edition.h"
#include "xeen/resources.h"
#include "xeen/program_data.h"
#include <stdio.h>
#include <string.h>
#include "floppy_data.inc"
/* FNV-1a, 64 bits, over N bytes at P. */
static uint64_t fnv1a64(const uint8_t *p, size_t n)
{
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; ++i) {
        h = (h ^ p[i]) * 0x100000001b3ull;
    }
    return h;
}
/* One CC directory entry I decoded with the archive reader's xeen_directory_decode (src/core/resources.c): its
 * 24-bit offset and 16-bit size. */
static void entry(const uint8_t *cc, size_t i, uint32_t *offset, uint16_t *size)
{
    uint8_t e[8];
    for (size_t j = 0; j < 8u; ++j) {
        e[j] = xeen_directory_decode(cc[2u + 8u * i + j], 8u * i + j);
    }
    *offset = (uint32_t)e[2] | (uint32_t)e[3] << 8 | (uint32_t)e[4] << 16;
    *size = (uint16_t)(e[5] | e[6] << 8);
}
/* The initial-state template of CC (N bytes): its first K members, contiguous from the end of the directory; the
 * template's start and length into *START / *LENGTH, or 0 when the archive does not have that shape. */
static int template_span(const uint8_t *cc, size_t n, unsigned k, size_t *start, size_t *length)
{
    size_t count, at, total = 0;
    if (!cc || n < 2u) {
        return 0;
    }
    count = (size_t)(cc[0] | cc[1] << 8);
    at = 2u + 8u * count;
    if (count < k || at > n) {
        return 0;
    }
    for (size_t i = 0; i < k; ++i) {
        uint16_t size;
        uint32_t offset;
        entry(cc, i, &offset, &size);
        if (offset != at + total || size > n - offset) {
            return 0;
        }
        total += size;
    }
    *start = at;
    *length = total;
    return 1;
}
/* The known releases (census/signatures.py over dos/ and the supplied floppy files). */
typedef struct {
    xeen_cc_role role;
    xeen_archive_release release;
    size_t length; /* the template's length (XEEN.CC, DARK.CC) or the directory's (INTRO.CC) */
    uint64_t digest;
} known_archive;
static const known_archive KNOWN[] = {
        {XEEN_CC_XEEN, XEEN_ARCHIVE_CD, 286045u, 0x9d9838d9b3bee66dull},
        {XEEN_CC_DARK, XEEN_ARCHIVE_CD, 386264u, 0x4e644f75ccb721dfull},
        {XEEN_CC_INTRO, XEEN_ARCHIVE_CD, 3250u, 0xc834bcfbca975d40ull},
        {XEEN_CC_XEEN, XEEN_ARCHIVE_FLOPPY, 283796u, 0x695b0b73fb0d2342ull},
        {XEEN_CC_DARK, XEEN_ARCHIVE_FLOPPY, 381671u, 0x47195263c42c792eull},
        {XEEN_CC_INTRO, XEEN_ARCHIVE_FLOPPY, 2346u, 0xaac95dcc8b1a9a24ull},
};
xeen_archive_release xeen_edition_classify(xeen_cc_role role, const uint8_t *bytes, size_t n)
{
    size_t start = 0, length = 0;
    uint64_t digest;
    if (!bytes || n < 2u) {
        return XEEN_ARCHIVE_UNKNOWN;
    }
    if (role == XEEN_CC_INTRO) {
        length = 2u + 8u * (size_t)(bytes[0] | bytes[1] << 8);
        if (length > n) {
            return XEEN_ARCHIVE_UNKNOWN;
        }
    } else if (!template_span(bytes, n, role == XEEN_CC_XEEN ? 5u : 6u, &start, &length)) {
        return XEEN_ARCHIVE_UNKNOWN;
    }
    digest = fnv1a64(bytes + start, length);
    for (size_t i = 0; i < sizeof KNOWN / sizeof *KNOWN; ++i) {
        if (KNOWN[i].role == role && KNOWN[i].length == length && KNOWN[i].digest == digest) {
            return KNOWN[i].release;
        }
    }
    return XEEN_ARCHIVE_UNKNOWN;
}
static int refuse(char *why, size_t n, const char *text)
{
    if (why && n) {
        (void)snprintf(why, n, "%s", text);
    }
    return 0;
}
int xeen_edition_detect(const uint8_t *xeen_cc, size_t xeen_size, const uint8_t *dark_cc, size_t dark_size,
                        const uint8_t *intro_cc, size_t intro_size, xeen_edition *out, char *why, size_t why_size)
{
    /* DARK.CC first: it decides; the others must belong to the same release. */
    const struct {
        xeen_cc_role role;
        const char *name;
        const uint8_t *bytes;
        size_t size;
    } cc[3] = {{XEEN_CC_DARK, "DARK.CC", dark_cc, dark_size},
               {XEEN_CC_XEEN, "XEEN.CC", xeen_cc, xeen_size},
               {XEEN_CC_INTRO, "INTRO.CC", intro_cc, intro_size}};
    xeen_archive_release release = XEEN_ARCHIVE_UNKNOWN;
    char text[160];
    if (!out || !dark_cc) {
        return refuse(why, why_size, "DARK.CC is required to tell the game's release");
    }
    for (unsigned k = 0; k < 3u; ++k) {
        xeen_archive_release c;
        if (!cc[k].bytes) {
            continue;
        }
        if ((c = xeen_edition_classify(cc[k].role, cc[k].bytes, cc[k].size)) == XEEN_ARCHIVE_UNKNOWN) {
            (void)snprintf(text, sizeof text, "%s is not an archive of a known World of Xeen release (CD or floppy)",
                           cc[k].name);
            return refuse(why, why_size, text);
        }
        if (release != XEEN_ARCHIVE_UNKNOWN && c != release) {
            (void)snprintf(text, sizeof text, "%s belongs to the %s release, DARK.CC to the %s release (mixed archives)",
                           cc[k].name, c == XEEN_ARCHIVE_CD ? "CD" : "floppy",
                           release == XEEN_ARCHIVE_CD ? "CD" : "floppy");
            return refuse(why, why_size, text);
        }
        release = c;
    }
    *out = release == XEEN_ARCHIVE_FLOPPY ? XEEN_EDITION_FLOPPY : XEEN_EDITION_CD;
    if (why && why_size) {
        why[0] = 0;
    }
    return 1;
}
const char *xeen_edition_name(xeen_edition e)
{
    return e == XEEN_EDITION_FLOPPY ? "floppy" : "CD";
}
/* Phase 359 section 5: the floppy party block DS:F094 is 5F8h bytes (the pair carry 17E69, the backup at 293F8),
 * the CD's DS:ED8C 5FAh; maze.pty in DARK.CUR the same (the floppy Load 19775 reads 1528 bytes, Phase 360 C2). */
size_t xeen_edition_party_bytes(xeen_edition e, unsigned world)
{
    return !world ? 812u : e == XEEN_EDITION_FLOPPY ? 1528u : 1530u;
}
/* Phase 359 D1: the floppy 15CC8 memset(9074h, 0, 1Ch) and reads 1Ch; writes 1Ch at 16D7E and 2E83C. CD: reads 1Dh
 * (47C1F), writes 1Eh (16EBE, 33525). */
size_t xeen_edition_config_read_bytes(xeen_edition e)
{
    return e == XEEN_EDITION_FLOPPY ? 28u : 29u;
}
size_t xeen_edition_config_write_bytes(xeen_edition e)
{
    return e == XEEN_EDITION_FLOPPY ? 28u : 30u;
}
/* Install the original floppy rows in the native CD-layout DS. Shorter tables/texts keep their unused CD
 * tail, including the button arrays after their sentinel. Check every span before writing any span, accepting
 * either the original CD bytes or the already-installed prefix (idempotence). External strings are guarded but
 * never copied over an adjacent CD entry. Provenance and source bytes: src/data_floppy/edition.json. */
int xeen_edition_apply_data(xeen_edition e, uint8_t *ds, size_t ds_size)
{
    const size_t count = sizeof FLOPPY_DATA / sizeof *FLOPPY_DATA;
    uint8_t cd_base[XEEN_PROGRAM_DS_SIZE];
    if (e != XEEN_EDITION_FLOPPY) {
        return 1;
    }
    if (!ds || ds_size < 65536u) {
        return 0;
    }
    for (size_t i = 0; i < count; ++i) {
        const floppy_data_row *row = &FLOPPY_DATA[i];
        const uint8_t *at;
        size_t prefix;
        if (row->kind == FLOPPY_PROTECTION || row->kind == FLOPPY_TEXT) { /* floppy-only strings: no CD slot */
            continue;
        }
        at = ds + row->cd_offset;
        prefix = row->kind == FLOPPY_OVERLAY ? row->floppy_size : 0u;
        if (memcmp(at, row->cd, row->cd_size) != 0 &&
            (!prefix || memcmp(at, row->floppy, prefix) != 0 ||
             memcmp(at + prefix, row->cd + prefix, row->cd_size - prefix) != 0)) {
            return 0;
        }
    }
    /* Normalize only the approved prefixes in a copy, then recognize the whole initialized CD base. The
     * original DS is still untouched: corruption in an unrelated table must refuse the transaction too. */
    memcpy(cd_base, ds, sizeof cd_base);
    for (size_t i = 0; i < count; ++i) {
        const floppy_data_row *row = &FLOPPY_DATA[i];
        if (row->kind == FLOPPY_OVERLAY) {
            memcpy(cd_base + row->cd_offset, row->cd, row->floppy_size);
        }
    }
    if (fnv1a64(cd_base, sizeof cd_base) != FLOPPY_CD_BASE_FNV) {
        return 0;
    }
    for (size_t i = 0; i < count; ++i) {
        const floppy_data_row *row = &FLOPPY_DATA[i];
        if (row->kind == FLOPPY_OVERLAY) {
            memcpy(ds + row->cd_offset, row->floppy, row->floppy_size);
        }
    }
    return 1;
}
/* Compatibility entry for Phase 362 callers; all rows use the same transactional installer. */
int xeen_edition_apply_texts(xeen_edition e, uint8_t *ds, size_t ds_size)
{
    return xeen_edition_apply_data(e, ds, ds_size);
}
/* Original floppy text that cannot fit its CD slot. NULL means the caller uses its live CD-layout DS text. */
const char *xeen_edition_text(xeen_edition e, uint16_t cd_offset)
{
    if (e == XEEN_EDITION_FLOPPY) {
        for (size_t i = 0; i < sizeof FLOPPY_DATA / sizeof *FLOPPY_DATA; ++i) {
            const floppy_data_row *row = &FLOPPY_DATA[i];
            if (row->kind == FLOPPY_EXTERNAL && row->cd_offset == cd_offset) {
                return (const char *)row->floppy;
            }
        }
    }
    return NULL;
}

const char *xeen_edition_protection_text(xeen_edition e, xeen_protection_text role)
{
    if (e != XEEN_EDITION_FLOPPY || (unsigned)role >= sizeof PROTECTION_TEXTS / sizeof *PROTECTION_TEXTS) {
        return NULL;
    }
    return PROTECTION_TEXTS[role];
}
/* Phase 377: the floppy title menu's own texts (floppy DS; no CD slot holds them), by role. */
const char *xeen_edition_floppy_text(xeen_edition e, xeen_floppy_text role)
{
    if (e != XEEN_EDITION_FLOPPY || (unsigned)role >= sizeof FLOPPY_TEXTS / sizeof *FLOPPY_TEXTS) {
        return NULL;
    }
    return FLOPPY_TEXTS[role];
}
size_t xeen_edition_protection_table_bytes(unsigned world)
{
    return world ? 0x5b0u : 0x4b0u;
}
uint16_t xeen_edition_protection_bound(unsigned world)
{
    return world ? 0x5au : 0x4au;
}
void xeen_edition_protection_decode(uint8_t *table, size_t length)
{
    for (size_t i = 0; i < length; ++i) { /* XOR byte ptr es:[bx], cl; CL counts with DX (inc cl: i & FFh) */
        table[i] ^= (uint8_t)i;
    }
}
