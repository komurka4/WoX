/*
 * Mod Phase 018 (AGENTS.md section 1B; owner decision Q14): the mod-aware add-ons' facts built from the user's verified
 * mod files (xeen/mod/addon/addon_build.h). Library xeen_mod (with the reader): the session's construction calls it.
 */
#include "xeen/mod/addon/addon_build.h"
#include "xeen/mod/addon/learning_sites.h"
#include "xeen/bugfix/spell_description.h"
#include "xeen/ds_texts.h"
#include "xeen/program_data.h"
#include "xeen/resources.h"
#include "player/sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { IMAGE_BASE = 0x10000 }; /* analysis address = 10000h + image offset (xeen/mod/mod_image.h) */

static const xeen_mod_spell_row spell_rows[XEEN_MOD_ADDON_SPELLS] = {
#include "spell_facts.inc"
};

const xeen_mod_spell_row *xeen_mod_spell_rows(void)
{
    return spell_rows;
}

static int fail(char *why, size_t n, const char *what, unsigned id)
{
    if (why && n) {
        (void)snprintf(why, n, "mod add-on facts: %s (%u)", what, id);
    }
    return 0;
}

int xeen_mod_spell_handlers_check(const xeen_mod_image *img, uint8_t handler_equal[XEEN_MOD_ADDON_SPELLS],
                                  char *why, size_t why_size)
{
    unsigned s;
    for (s = 0; s < XEEN_MOD_ADDON_SPELLS; ++s) {
        const xeen_mod_spell_row *r = &spell_rows[s];
        uint8_t digest[32];
        size_t at = (size_t)r->entry - IMAGE_BASE;
        handler_equal[s] = 0;
        if (!img || !img->image || r->entry < IMAGE_BASE || at > img->image_size || r->bytes > img->image_size - at) {
            return fail(why, why_size, "a spell handler lies outside the image", s);
        }
        xeen_sha256(img->image + at, r->bytes, digest);
        if (memcmp(digest, r->mod_sha256, sizeof digest) != 0) {
            return fail(why, why_size, "a spell handler's bytes are not the census's", s);
        }
        handler_equal[s] = r->equal;
    }
    return 1;
}

unsigned xeen_mod_spell_descriptions_match(const uint8_t *desc, size_t n, uint8_t match[XEEN_MOD_ADDON_SPELLS])
{
    size_t start = 0, k;
    unsigned entry = 0;
    memset(match, 0, XEEN_MOD_ADDON_SPELLS);
    for (k = 0; desc && k <= n; ++k) {
        if (k == n || !desc[k]) {
            if (entry < XEEN_MOD_ADDON_SPELLS) {
                uint8_t digest[32];
                xeen_sha256(desc + start, k - start, digest);
                match[entry] = memcmp(digest, spell_rows[entry].cd_desc_sha256, sizeof digest) == 0;
            }
            ++entry;
            start = k + 1u;
        }
    }
    return entry;
}

int xeen_mod_spell_fix_exists(unsigned spell)
{
    /* The bug fix replaces a description only for a spell it corrects: a probe buffer it leaves alone has none. */
    uint8_t probe[8] = {1, 1, 1, 1, 1, 1, 1, 0};
    xeen_bugfix_spell_description_apply(probe, sizeof probe, spell);
    return probe[0] != 1u || probe[6] != 1u;
}

/* The spldesc.bin member of the archive CC (N bytes) into a new buffer (*OUT, *OUT_SIZE). */
static int spell_descriptions(const uint8_t *cc, size_t n, uint8_t **out, size_t *out_size)
{
    xeen_archive a;
    xeen_resource_info i;
    *out = NULL;
    /* the file's name as the guild's own load reads it (27BA8: DS 562F, the compiled program DS) */
    const char *name = (const char *)xeen_program_ds_image + XEEN_TEXT_SPELL_DESCRIPTIONS_FILE;
    if (xeen_archive_open(&a, cc, n) != XR_OK || xeen_archive_find_name(&a, name, &i) != XR_OK ||
        !(*out = malloc((size_t)i.size + 1u)) ||
        xeen_archive_extract(&a, XR_BANK_ASSETS_XOR35, &i, *out, (size_t)i.size + 1u, out_size) != XR_OK) {
        free(*out);
        *out = NULL;
        return 0;
    }
    return 1;
}

/* character_details' cures: the spells the native rules make clear conditions (#67/#68: xeen_rule_condition_clears),
 * their conditions and their names, entry SPELL of the mod's spells.xen in DARK.CC (as the game's spell_name reads
 * the names: archive 1, DS 559B's file, NUL-separated in id order). 1, or 0 when a name is missing. */
static int cure_names(const uint8_t *dark_cc, size_t n, xeen_mod_addon_facts *out)
{
    const char *file = (const char *)xeen_program_ds_image + XEEN_TEXT_SPELL_NAMES_FILE;
    xeen_archive a;
    xeen_resource_info r;
    uint8_t *names;
    size_t size = 0;
    int ok = 1;
    if (xeen_archive_open(&a, dark_cc, n) != XR_OK || xeen_archive_find_name(&a, file, &r) != XR_OK ||
        !(names = malloc((size_t)r.size + 1u))) {
        return 0;
    }
    if (xeen_archive_extract(&a, XR_BANK_ASSETS_XOR35, &r, names, (size_t)r.size + 1u, &size) != XR_OK) {
        free(names);
        return 0;
    }
    for (unsigned i = 0; i < 2u; ++i) {
        const struct xeen_mod_condition_spell *c = &xeen_mod_ludmeister_rules.condition_spells[i];
        size_t at = 0, k = 0;
        unsigned entry = 0;
        while (at < size && entry < c->spell) { /* skip to entry c->spell */
            entry += names[at++] == 0;
        }
        while (at + k < size && names[at + k] >= 0x20u && k + 1u < sizeof out->cure_name[i]) {
            out->cure_name[i][k] = (char)names[at + k];
            ++k;
        }
        out->cure_name[i][k] = 0;
        out->cure_spell[i] = c->spell;
        out->cure_clears[i] = c->clears;
        ok &= k > 0u;
    }
    free(names);
    return ok;
}

int xeen_mod_addon_facts_build_from(const xeen_mod_image *img, const uint8_t *xeen_cc, size_t xeen_cc_size,
                                    const uint8_t *dark_cc, size_t dark_cc_size, xeen_mod_addon_facts *out, char *why,
                                    size_t why_size)
{
    uint8_t match[2][XEEN_MOD_ADDON_SPELLS];
    const uint8_t *cc[2] = {xeen_cc, dark_cc};
    const size_t cc_size[2] = {xeen_cc_size, dark_cc_size};
    unsigned w, s;
    if (!out) {
        return fail(why, why_size, "no output", 0);
    }
    memset(out, 0, sizeof *out);
    if (!xeen_mod_spell_handlers_check(img, out->handler_equal, why, why_size)) {
        memset(out, 0, sizeof *out);
        return 0;
    }
    out->spells_checked = XEEN_MOD_ADDON_SPELLS;
    for (w = 0; w < 2u; ++w) {
        uint8_t *desc;
        size_t n = 0;
        if (!cc[w] || !spell_descriptions(cc[w], cc_size[w], &desc, &n)) {
            memset(out, 0, sizeof *out);
            return fail(why, why_size, "an archive has no spldesc.bin", w);
        }
        if (xeen_mod_spell_descriptions_match(desc, n, match[w]) < XEEN_MOD_ADDON_SPELLS) {
            free(desc);
            memset(out, 0, sizeof *out);
            return fail(why, why_size, "spldesc.bin has fewer entries than spells", w);
        }
        free(desc);
    }
    for (s = 0; s < XEEN_MOD_ADDON_SPELLS; ++s) {
        out->fix_applies[s] = (uint8_t)(xeen_mod_spell_fix_exists(s) && out->handler_equal[s] && match[0][s] &&
                                        match[1][s]);
    }
    if (!cure_names(dark_cc, dark_cc_size, out)) {
        memset(out, 0, sizeof *out);
        return fail(why, why_size, "DARK.CC's spell names lack a curing spell", 1);
    }
    if (!(out->sites = malloc(XEEN_MOD_ADDON_SITES * sizeof *out->sites)) ||
        !xeen_mod_learning_sites_scan(cc, cc_size, out->sites, XEEN_MOD_ADDON_SITES, &out->site_count)) {
        xeen_mod_addon_facts_free(out);
        return fail(why, why_size, "the mod's scripts' learning sites cannot be scanned", 0);
    }
    if (why && why_size) {
        why[0] = 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ prevent_duplicate_learning's sites */
/* An event operand's width by its mode (the If/Take/Give tables CS:2B94, 2B78, 2B5C, 2B40: modes 16, 34 and 100 a
 * dword, 25, 35, 101 and 106 a word, every other a byte; the mod's tables equal the CD's: Mod Phase 018 W1, its
 * records decoded by tools/coverage/quests.py's pairs as the CD's). */
static unsigned operand_width(unsigned mode)
{
    return mode == 16u || mode == 34u || mode == 100u ? 4u
           : mode == 25u || mode == 35u || mode == 101u || mode == 106u ? 2u
                                                                         : 1u;
}
static uint32_t operand_value(const uint8_t *p, unsigned w)
{
    uint32_t v = 0;
    while (w--) {
        v = v << 8 | p[w];
    }
    return v;
}
/* The last state operand of record R (L parameter bytes at R + 6) that GIVES or SETS a skill (mode 13) or a spell
 * (19), as Phase 343's census reads it (tools/coverage/quests.py pairs: op 12 take/give, 28/29/38 the per-member
 * gives, 20 GiveMulti, 44 GiveEnchanted, 27 SetVar): 1 with *MODE and *VALUE of the record's last pair when any give or
 * set has mode 13 or 19; 0 otherwise or for a record too short for its operands. */
static int learning_pair(const uint8_t *r, size_t l, unsigned *mode, unsigned *value)
{
    const uint8_t *p = r + 6;
    unsigned op = r[5], hit = 0, m[3] = {0}, v[3] = {0}, roles = 0;
    size_t at = 0, w;
#define TAKE(k, give)                                                                                                 \
    do {                                                                                                              \
        if (at >= l || (w = operand_width(p[at])) + at + 1u > l) {                                                    \
            return 0;                                                                                                 \
        }                                                                                                             \
        m[k] = p[at];                                                                                                 \
        v[k] = operand_value(p + at + 1u, (unsigned)w);                                                               \
        hit |= (give) && (m[k] == 13u || m[k] == 19u);                                                                \
        at += 1u + w;                                                                                                 \
        roles = k + 1u;                                                                                               \
    } while (0)
    if (op == 12u) {
        TAKE(0, 0);
        TAKE(1, 1);
    } else if (op == 28u || op == 38u) {
        TAKE(0, 0);
        TAKE(1, 1);
    } else if (op == 29u) {
        TAKE(0, 0);
        TAKE(1, 0);
        TAKE(2, 1);
    } else if (op == 20u) {
        unsigned k = 0;
        for (unsigned i = 0; i < 3u; ++i) { /* GiveMulti: three (mode, value); a mode 0 is no give */
            if (at >= l || (w = operand_width(p[at])) + at + 1u > l) {
                return 0;
            }
            if (p[at]) {
                m[k] = p[at];
                v[k] = operand_value(p + at + 1u, (unsigned)w);
                hit |= m[k] == 13u || m[k] == 19u;
                roles = ++k;
            }
            at += 1u + w;
        }
    } else if (op == 27u) {
        TAKE(0, 1);
    } else { /* op 44 gives mode 21 (an enchanted item) only */
        return 0;
    }
#undef TAKE
    if (!hit || !roles) {
        return 0;
    }
    *mode = m[roles - 1u];
    *value = v[roles - 1u];
    return 1;
}

/* One map's records (PAYLOAD, N bytes) appended to OUT under Phase 343's policy rule. 1, or 0 when OUT is full or a
 * site's operands exceed the row. */
static int scan_map(unsigned world, unsigned map, const uint8_t *payload, size_t n, xeen_learning_site *out,
                    size_t cap, size_t *count)
{
    size_t p = 0, ends = 0, starts[1024];
    /* the records (a length byte, then x, y, direction, line, opcode, parameters; quests.py records) */
    while (p < n && ends < sizeof starts / sizeof *starts) {
        size_t len = payload[p];
        if (len < 5u || p + len + 1u > n) {
            break;
        }
        starts[ends++] = p;
        p += len + 1u;
    }
    for (size_t i = 0; i < ends; ++i) {
        const uint8_t *r = payload + starts[i];
        size_t l = (size_t)r[0] - 5u;
        unsigned mode, value, kind = XEEN_LEARNING_LESSON;
        if (!learning_pair(r, l, &mode, &value)) {
            continue;
        }
        if (world == 0u && map == 49u) {
            kind = XEEN_LEARNING_BUNDLE; /* Jack Alltrades (owner decision 1, Phase 343) */
        }
        for (size_t j = 0; j < ends; ++j) { /* an op 15 00 earlier in the cell: a quest's reward */
            const uint8_t *c = payload + starts[j];
            if (c[1] == r[1] && c[2] == r[2] && c[5] == 15u && c[0] == 6u && c[6] == 0u && c[4] < r[4]) {
                kind = XEEN_LEARNING_REWARD;
            }
        }
        if (*count >= cap || l > 7u) {
            return 0;
        }
        out[*count] = (xeen_learning_site){(uint8_t)world, (uint8_t)map, r[1], r[2], r[3], (uint16_t)starts[i], r[5],
                                           (uint8_t)l, {0}, (uint8_t)mode, (uint8_t)value, (uint8_t)kind};
        memcpy(out[*count].operands, r + 6, l);
        ++*count;
        for (size_t j = 0; j < ends; ++j) { /* the payment just before it: 34/35 .. 0 0 */
            const uint8_t *c = payload + starts[j];
            size_t cl = (size_t)c[0] - 5u;
            if (c[1] == r[1] && c[2] == r[2] && c[4] + 1u == r[4] && c[5] == 12u && cl >= 2u &&
                (c[6] == 34u || c[6] == 35u) && !c[6 + cl - 2u] && !c[6 + cl - 1u]) {
                if (*count >= cap || cl > 7u) {
                    return 0;
                }
                out[*count] = (xeen_learning_site){(uint8_t)world, (uint8_t)map, r[1], r[2], c[3], (uint16_t)starts[j],
                                                   12u, (uint8_t)cl, {0}, (uint8_t)mode, (uint8_t)value,
                                                   (uint8_t)(kind == XEEN_LEARNING_BUNDLE ? XEEN_LEARNING_BUNDLE_PRICE
                                                                                          : XEEN_LEARNING_PRICE)};
                memcpy(out[*count].operands, c + 6, cl);
                ++*count;
            }
        }
        if (world == 0u && map == 37u && r[1] == 8u && r[2] == 5u) { /* Direction Sense: its sound and text first */
            for (size_t j = 0; j < ends; ++j) {
                const uint8_t *c = payload + starts[j];
                if (c[1] == r[1] && c[2] == r[2] && c[4] == 1u) {
                    if (*count >= cap) {
                        return 0;
                    }
                    out[*count] = (xeen_learning_site){(uint8_t)world, (uint8_t)map, r[1], r[2], c[3],
                                                       (uint16_t)starts[j], 6u, 1u, {20u}, (uint8_t)mode,
                                                       (uint8_t)value, XEEN_LEARNING_LESSON};
                    ++*count;
                    break;
                }
            }
        }
    }
    return 1;
}

/* Whether site X sorts after Y: by world, map and offset (make_sites.py's sort key). */
static int site_after(const xeen_learning_site *x, const xeen_learning_site *y)
{
    return x->world != y->world ? x->world > y->world : x->map != y->map ? x->map > y->map : x->offset > y->offset;
}

int xeen_mod_learning_sites_scan(const uint8_t *const cc[2], const size_t cc_size[2], xeen_learning_site *out,
                                 size_t cap, size_t *count)
{
    *count = 0;
    for (unsigned w = 0; w < 2u; ++w) {
        xeen_archive outer, a;
        xeen_resource_info e;
        uint32_t seen[256];
        unsigned seen_count = 0;
        size_t start, total = 0;
        uint8_t *bank;
        /* the pristine scripts are in the archive's initial-state template: its first WORLD + 5 members' bytes, read
         * as one XOR 35h block after the directory, form a plain archive (tools/coverage/quests.py scripts()) */
        if (!cc[w] || xeen_archive_open(&outer, cc[w], cc_size[w]) != XR_OK) {
            return 0;
        }
        start = 2u + 8u * (size_t)outer.count;
        for (unsigned i = 0; i < w + 5u; ++i) {
            if (xeen_archive_record(&outer, i, &e) != XR_OK) {
                return 0;
            }
            total += e.size;
        }
        if (start + total > cc_size[w] || !(bank = malloc(total ? total : 1u))) {
            return 0;
        }
        for (size_t k = 0; k < total; ++k) {
            bank[k] = (uint8_t)(cc[w][start + k] ^ 0x35u);
        }
        if (xeen_archive_open(&a, bank, total) != XR_OK) {
            free(bank);
            return 0;
        }
        for (unsigned map = 0; map < 256u; ++map) {
            char name[16];
            xeen_resource_info r;
            uint8_t *payload;
            size_t n = 0;
            unsigned k;
            int ok;
            (void)snprintf(name, sizeof name, "maze%c%03u.evt", map > 99u ? 'x' : '0', map);
            if (xeen_archive_find_name(&a, name, &r) != XR_OK) {
                continue;
            }
            for (k = 0; k < seen_count && seen[k] != r.offset; ++k) {
            }
            if (k < seen_count) {
                continue; /* a member another map's name already reached (the census reads each once) */
            }
            seen[seen_count++] = r.offset;
            if (!(payload = malloc((size_t)r.size + 1u))) {
                free(bank);
                return 0;
            }
            ok = xeen_archive_extract(&a, XR_BANK_STATE, &r, payload, (size_t)r.size + 1u, &n) == XR_OK &&
                 scan_map(w, map, payload, n, out, cap, count);
            free(payload);
            if (!ok) {
                free(bank);
                return 0;
            }
        }
        free(bank);
    }
    /* make_sites.py's stable sort by world, map and offset (an insertion sort: equal keys keep their order) */
    for (size_t i = 1; i < *count; ++i) {
        xeen_learning_site t = out[i];
        size_t j = i;
        for (; j > 0 && site_after(&out[j - 1u], &t); --j) {
            out[j] = out[j - 1u];
        }
        out[j] = t;
    }
    return 1;
}

/* DIR/NAME read whole (read-only), or NULL. */
static uint8_t *read_file(const char *dir, const char *name, size_t *n)
{
    char path[1100];
    FILE *f;
    uint8_t *b = NULL;
    long len;
    *n = 0;
    if (!dir || snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path || !(f = fopen(path, "rb"))) {
        return NULL;
    }
    if (!fseek(f, 0, SEEK_END) && (len = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) && (b = malloc((size_t)len)) != NULL) {
        if (fread(b, 1, (size_t)len, f) == (size_t)len) {
            *n = (size_t)len;
        } else {
            free(b);
            b = NULL;
        }
    }
    fclose(f);
    return b;
}

/* A copy of FROM into OUT with its own sites (OUT owns them). 1, or 0 when out of memory (OUT cleared). */
static int facts_copy(const xeen_mod_addon_facts *from, xeen_mod_addon_facts *out)
{
    *out = *from;
    out->sites = NULL;
    if (from->site_count) {
        if (!(out->sites = malloc(from->site_count * sizeof *out->sites))) {
            memset(out, 0, sizeof *out);
            return 0;
        }
        memcpy(out->sites, from->sites, from->site_count * sizeof *out->sites);
    }
    return 1;
}

int xeen_mod_addon_facts_build(const xeen_mod_image *img, const char *dir, xeen_mod_addon_facts *out, char *why,
                               size_t why_size)
{
    /* The facts are a function of the verified files alone (the image's exact SHA-256, checked by its open; the
     * archives, recognised by their templates and read here), so one process builds them once for a folder and copies
     * them into every later session of it (the developer/test path opens many). */
    static xeen_mod_addon_facts built;
    static char built_dir[1100];
    static int have;
    size_t nx = 0, nd = 0;
    uint8_t *x, *d;
    int ok;
    if (have && dir && !strcmp(dir, built_dir) && out) {
        return facts_copy(&built, out) || fail(why, why_size, "out of memory", 0);
    }
    x = read_file(dir, "XEEN.CC", &nx);
    d = read_file(dir, "DARK.CC", &nd);
    ok = x && d ? xeen_mod_addon_facts_build_from(img, x, nx, d, nd, out, why, why_size)
                : fail(why, why_size, "the mod's XEEN.CC or DARK.CC cannot be read", 0);
    free(x);
    free(d);
    if (!ok && out) {
        memset(out, 0, sizeof *out);
    }
    if (ok && strlen(dir) < sizeof built_dir) {
        xeen_mod_addon_facts_free(&built);
        have = facts_copy(out, &built);
        if (have) {
            memcpy(built_dir, dir, strlen(dir) + 1u);
        }
    }
    return ok;
}

void xeen_mod_addon_facts_free(xeen_mod_addon_facts *facts)
{
    if (facts) {
        free(facts->sites);
        memset(facts, 0, sizeof *facts);
    }
}
