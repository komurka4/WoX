/*
 * Mod Phase 001 (AGENTS.md section 1B): the Ludmeister mod's archives (xeen/mod/mod.h). No file access: setup links
 * this without the XEEN.DAT reader. Evidence: Phase 406 W3 (the template members' sizes) and the Mod Phase 001 digests
 * (xeen_dat_evidence/mod/phase001/PROGRESS.md).
 */
#include "xeen/mod/mod.h"
#include "xeen/resources.h"
#include <stdio.h>

/* FNV-1a, 64 bits, over N bytes at P (edition.c's identity of a release's template). */
static uint64_t fnv1a64(const uint8_t *p, size_t n)
{
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; ++i) {
        h = (h ^ p[i]) * 0x100000001b3ull;
    }
    return h;
}
/* The span of CC's first K members when they lie contiguously from the end of its directory (edition.c's
 * template_span: the initial-state template), into *START / *LENGTH; 0 for another shape. */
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
        uint8_t e[8];
        uint32_t offset;
        uint16_t size;
        for (size_t j = 0; j < 8u; ++j) {
            e[j] = xeen_directory_decode(cc[2u + 8u * i + j], 8u * i + j);
        }
        offset = (uint32_t)e[2] | (uint32_t)e[3] << 8 | (uint32_t)e[4] << 16;
        size = (uint16_t)(e[5] | e[6] << 8);
        if (offset != at + total || size > n - offset) {
            return 0;
        }
        total += size;
    }
    *start = at;
    *length = total;
    return 1;
}
/* The mod's templates: XEEN.CC's first 5 members (306,840 bytes; the floppy's 283,796) and DARK.CC's first 6
 * (392,222; floppy 381,671), each member 65,535 bytes but the last (Phase 406 W3). */
static const struct {
    xeen_cc_role role;
    unsigned members;
    size_t length;
    uint64_t digest;
} MOD_TEMPLATES[] = {
        {XEEN_CC_XEEN, 5u, 306840u, 0x4cfcdb351222ff5aull},
        {XEEN_CC_DARK, 6u, 392222u, 0x525c311940d42df0ull},
};
int xeen_mod_archive(xeen_cc_role role, const uint8_t *bytes, size_t n)
{
    for (size_t i = 0; i < sizeof MOD_TEMPLATES / sizeof *MOD_TEMPLATES; ++i) {
        size_t start, length;
        if (MOD_TEMPLATES[i].role == role && template_span(bytes, n, MOD_TEMPLATES[i].members, &start, &length) &&
            length == MOD_TEMPLATES[i].length && fnv1a64(bytes + start, length) == MOD_TEMPLATES[i].digest) {
            return 1;
        }
    }
    return 0;
}
const char *xeen_mod_name(void)
{
    return "Ludmeister's Monster Spawn Mod v1.0";
}
const char *xeen_mod_setup_note(void)
{
    /* Mod Phase 013 (owner decision QS, after the session gate opened): the sentence that replaced "Mod support is in
     * development: wox cannot start it yet". Shortened (owner request after Mod Phase 016): the Windows window's data
     * note has two lines (setup_layout.h SETUP_LAYOUT_DATA_NOTE_H); the save folder now shows in the Save location row. */
    return "The mod's XEEN.DAT must be in this folder too; XEEN.CFG uses the floppy format.";
}
/* The release an archive belongs to, for a refusal's text. */
static const char *release_name(xeen_cc_role role, const uint8_t *bytes, size_t n)
{
    if (xeen_mod_archive(role, bytes, n)) {
        return "the Ludmeister mod";
    }
    switch (xeen_edition_classify(role, bytes, n)) {
    case XEEN_ARCHIVE_CD:
        return "the CD release";
    case XEEN_ARCHIVE_FLOPPY:
        return "the floppy release";
    default:
        return "no known release";
    }
}
static xeen_mod_archives refused(char *why, size_t n, const char *a, const char *b, const char *c, const char *d)
{
    if (why && n) {
        (void)snprintf(why, n, "%s%s%s%s", a, b, c, d);
    }
    return XEEN_MOD_ARCHIVES_REFUSED;
}
xeen_mod_archives xeen_mod_detect_archives(const uint8_t *xeen_cc, size_t xeen_size, const uint8_t *dark_cc,
                                           size_t dark_size, const uint8_t *intro_cc, size_t intro_size, char *why,
                                           size_t why_size)
{
    const int mod_xeen = xeen_cc && xeen_mod_archive(XEEN_CC_XEEN, xeen_cc, xeen_size);
    const int mod_dark = dark_cc && xeen_mod_archive(XEEN_CC_DARK, dark_cc, dark_size);
    if (why && why_size) {
        why[0] = 0;
    }
    if (!mod_xeen && !mod_dark) {
        return XEEN_MOD_ARCHIVES_NONE;
    }
    if (!xeen_cc || !dark_cc) {
        return refused(why, why_size, "partial Ludmeister mod archives: ", mod_dark ? "the mod's DARK.CC without "
                       "XEEN.CC" : "the mod's XEEN.CC without DARK.CC", " (the mod needs both of its archives)", "");
    }
    if (!mod_xeen || !mod_dark) {
        return refused(why, why_size, mod_dark ? "mixed archives: DARK.CC is the Ludmeister mod's, XEEN.CC belongs to " :
                                                 "mixed archives: XEEN.CC is the Ludmeister mod's, DARK.CC belongs to ",
                       mod_dark ? release_name(XEEN_CC_XEEN, xeen_cc, xeen_size) :
                                  release_name(XEEN_CC_DARK, dark_cc, dark_size),
                       " (the mod needs both of its archives)", "");
    }
    if (intro_cc && xeen_edition_classify(XEEN_CC_INTRO, intro_cc, intro_size) != XEEN_ARCHIVE_FLOPPY) {
        return refused(why, why_size, "mixed archives: INTRO.CC belongs to ",
                       release_name(XEEN_CC_INTRO, intro_cc, intro_size),
                       "; the Ludmeister mod installs over a floppy World of Xeen and uses its INTRO.CC", "");
    }
    return XEEN_MOD_ARCHIVES_MOD;
}
