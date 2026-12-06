/*
 * Mod Phase 013 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the mod saves' rules, owner
 * decisions Q5 and Q6 (after Mod Phase 001): a mod save keeps the mod's own file names (XEENnn.SAV, DARKnn.SAV, the
 * CUR files) in a mod-only save folder; cross-edition saves are refused in both directions with a clear message.
 *
 * What tells the editions' saves apart (Mod Phase 013 W3.1, xeen_dat_evidence/mod/phase013/save_census.json): a slot
 * or CUR file is its world's initial-state archive with members rewritten IN PLACE at their own size (the native's
 * save.c replace_member; the original's files keep the template's size), so its directory (the count word and the
 * 8-byte entries: ids, offsets, sizes) is the template's for its whole life. The mod's templates' directories differ
 * from the floppy's and the CD's (Clouds: 301 entries in all three, other sizes; Darkside: 438 entries, the floppy 444).
 * All 446 save and CUR files of the floppy campaign, the mod evidence and the CD installation classify uniquely by it.
 * The rule below compares the SHA-256 of a file's directory with the mod templates' (hashes only: no mod content).
 */
#define _POSIX_C_SOURCE 200809L /* mkdir, S_ISDIR */
#include "xeen/mod/mod.h"
#include "player/sha256.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

/* The SHA-256 of the directory bytes (2 + 8 x count) of the mod's initial-state templates (XEEN.CC's Clouds, 301
 * entries; DARK.CC's Darkside, 438 entries), from the archives Mod Phase 001's detection accepts. */
static const struct {
    unsigned entries;
    uint8_t sha[32];
} MOD_DIRECTORY[2] = {
        {301u, {0xd7, 0x07, 0x0f, 0x1a, 0xc9, 0x8e, 0x2e, 0x80, 0x2c, 0xd4, 0xc0, 0xc0, 0x6f, 0xc9, 0x8e, 0x04,
                0xda, 0xa2, 0x4a, 0x4c, 0x42, 0x91, 0x81, 0xee, 0xb2, 0xdd, 0xfa, 0x15, 0x40, 0x23, 0xbe, 0xa5}},
        {438u, {0xff, 0x9b, 0x69, 0x8d, 0xda, 0x9a, 0xb1, 0x87, 0x73, 0x41, 0xf3, 0x38, 0x9f, 0x7c, 0x94, 0x4c,
                0x4d, 0x59, 0x67, 0xe8, 0xed, 0xc7, 0x70, 0xa2, 0xcf, 0x1b, 0xfd, 0xa6, 0x2e, 0x4c, 0x0a, 0xf9}},
};
enum { MOD_SAVE_DIRECTORY_MAX = 2u + 8u * 0x2000u };

xeen_mod_save_kind xeen_mod_save_kind_of(const uint8_t *bytes, size_t n)
{
    unsigned w, count;
    uint8_t digest[32];
    if (!bytes || n < 2u) {
        return XEEN_MOD_SAVE_OTHER;
    }
    count = (unsigned)bytes[0] | (unsigned)bytes[1] << 8;
    for (w = 0; w < 2u; ++w) {
        if (count == MOD_DIRECTORY[w].entries && n >= 2u + 8u * (size_t)count) {
            xeen_sha256(bytes, 2u + 8u * (size_t)count, digest);
            if (!memcmp(digest, MOD_DIRECTORY[w].sha, sizeof digest)) {
                return w ? XEEN_MOD_SAVE_DARKSIDE : XEEN_MOD_SAVE_CLOUDS;
            }
        }
    }
    return XEEN_MOD_SAVE_OTHER;
}

xeen_mod_save_kind xeen_mod_save_file_kind(const char *path)
{
    static uint8_t head[MOD_SAVE_DIRECTORY_MAX];
    FILE *f = path ? fopen(path, "rb") : NULL;
    size_t n;
    if (!f) {
        return XEEN_MOD_SAVE_OTHER;
    }
    n = fread(head, 1, sizeof head, f);
    fclose(f);
    return xeen_mod_save_kind_of(head, n);
}

/* Whether NAME (a DOS name, any case) is PREFIX followed by REST exactly, where '#' in REST is one digit. */
static int name_is(const char *name, const char *prefix, const char *rest)
{
    size_t k = 0;
    for (; *prefix; ++prefix, ++k) {
        if (toupper((unsigned char)name[k]) != *prefix) {
            return 0;
        }
    }
    for (; *rest; ++rest, ++k) {
        if (*rest == '#' ? !isdigit((unsigned char)name[k]) : toupper((unsigned char)name[k]) != *rest) {
            return 0;
        }
    }
    return name[k] == 0;
}

xeen_mod_save_kind xeen_mod_slot_name(const char *name)
{
    static const char *const rests[] = {"##.SAV", "##.WOX", ".CUR"};
    unsigned w, r;
    for (w = 0; name && w < 2u; ++w) {
        for (r = 0; r < sizeof rests / sizeof *rests; ++r) {
            if (name_is(name, w ? "DARK" : "XEEN", rests[r])) {
                return w ? XEEN_MOD_SAVE_DARKSIDE : XEEN_MOD_SAVE_CLOUDS;
            }
        }
    }
    return XEEN_MOD_SAVE_OTHER;
}

const char *xeen_mod_save_folder_name(void)
{
    return XEEN_MOD_SAVE_FOLDER;
}

int xeen_mod_save_folder(const char *save_dir, char *out, size_t n, char *why, size_t why_size)
{
    struct stat st;
    int made;
    if (why && why_size) {
        why[0] = 0;
    }
    if (!save_dir || !out || snprintf(out, n, "%s/%s", save_dir, xeen_mod_save_folder_name()) >= (int)n) {
        if (why && why_size) {
            (void)snprintf(why, why_size, "the mod save folder's path is too long");
        }
        return 0;
    }
#ifdef _WIN32
    made = _mkdir(out) == 0;
#else
    made = mkdir(out, 0777) == 0;
#endif
    if (!made && errno != EEXIST) {
        if (why && why_size) {
            (void)snprintf(why, why_size, "cannot create %s: %s", out, strerror(errno));
        }
        return 0;
    }
#ifdef _WIN32
    if (stat(out, &st) != 0 || !(st.st_mode & _S_IFDIR)) {
#else
    if (stat(out, &st) != 0 || !S_ISDIR(st.st_mode)) {
#endif
        if (why && why_size) {
            (void)snprintf(why, why_size, "%s exists but is not a folder", out);
        }
        return 0;
    }
    return 1 + made; /* 2: created now */
}
