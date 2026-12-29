/*
 * Mod Phase 002 W2 (AGENTS.md section 1B): the mod data overlay (xeen/mod/mod_overlay.h). Every value comes from the
 * user's verified mod XEEN.DAT at run time through the reader (xeen/mod/mod_image.h) and the map
 * (xeen/mod/mod_data_map.h); this file holds no mod value. The installer follows xeen_edition_apply_data
 * (src/core/edition.c): check every span, then the whole preimage, then write.
 */
#include "xeen/mod/mod_overlay.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOD_DS_BYTES 65536u
#define CD_DGROUP 0x481Du /* the compiled DS's unrelocated far-pointer segment word (include/xeen/program_data.h) */

static int fails(char *why, size_t n, const char *id, const char *what)
{
    if (why && n) {
        (void)snprintf(why, n, "mod overlay %s: %s", id, what);
    }
    return 0;
}
static uint16_t le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}
/* The length of the text at OFFSET in the LIMIT bytes of BASE, terminator excluded, or -1 when it is not terminated. */
static long text_length(const uint8_t *base, size_t limit, size_t offset)
{
    const uint8_t *end;
    if (offset >= limit || !(end = memchr(base + offset, 0, limit - offset))) {
        return -1;
    }
    return (long)(end - (base + offset));
}
/* Appends a span holding a copy of the SIZE bytes at BYTES. */
static int add_span(xeen_mod_overlay *ov, const char *table, uint16_t cd_offset, const uint8_t *bytes, size_t size,
                    uint8_t external, uint8_t far)
{
    xeen_mod_overlay_span *spans = realloc(ov->spans, (ov->count + 1u) * sizeof *spans);
    uint8_t *copy;
    if (!spans) {
        return 0;
    }
    ov->spans = spans;
    if (!(copy = realloc(ov->bytes, ov->bytes_size + size))) {
        return 0;
    }
    ov->bytes = copy;
    memcpy(ov->bytes + ov->bytes_size, bytes, size);
    spans[ov->count].table = table;
    spans[ov->count].cd_offset = cd_offset;
    spans[ov->count].size = (uint16_t)size;
    spans[ov->count].mod_at = (uint32_t)ov->bytes_size;
    spans[ov->count].external = external;
    spans[ov->count].far = far;
    ov->bytes_size += size;
    ov->count++;
    return 1;
}
/* Whether a far pointer of the compiled DS outside the table T names the text at CD_TEXT: the CD's compiler stored
 * equal texts once, the mod's program has a text of its own for each (Phase 408: the rating word "Good" is also the
 * condition's and the alignments', mod 2E9A[16], 2E82[0]). */
static int text_shared(const uint8_t *cd_ds, size_t cd_size, const xeen_mod_table *t, uint16_t cd_text)
{
    size_t table_end = (size_t)t->cd_offset + (size_t)t->count * t->stride;
    for (size_t at = 0; at + 4u <= cd_size; ++at) {
        if ((at < t->cd_offset || at >= table_end) && le16(cd_ds + at) == cd_text && le16(cd_ds + at + 2u) == CD_DGROUP) {
            return 1;
        }
    }
    return 0;
}
/* The mod text MOD (MOD_LENGTH characters) for the CD text at CD_TEXT: written into the CD text's own bytes when it
 * fits them, else kept out of the slot. A slot named twice must get the same text. */
static int add_text(xeen_mod_overlay *ov, const char *table, const uint8_t *cd_ds, size_t cd_size, uint16_t cd_text,
                    const uint8_t *mod, long mod_length, char *why, size_t why_size)
{
    long cd_length = text_length(cd_ds, cd_size, cd_text);
    size_t size = (size_t)mod_length + 1u;
    if (cd_length < 0 || mod_length < 0 || size > 0xffffu) {
        return fails(why, why_size, table, "a text is not terminated inside its data segment");
    }
    for (size_t i = 0; i < ov->count; ++i) {
        const xeen_mod_overlay_span *s = &ov->spans[i];
        if (!s->far && s->cd_offset == cd_text) {
            if (s->size == size && !memcmp(ov->bytes + s->mod_at, mod, size)) {
                return 1; /* the same slot named again with the same text */
            }
            return fails(why, why_size, table, "two mod texts for one CD text slot");
        }
    }
    return add_span(ov, table, cd_text, mod, size, size > (size_t)cd_length + 1u, 0) ||
           fails(why, why_size, table, "out of memory");
}
/* The text entry I of the far-pointer table T names (P: the table in the image). A changed text whose CD slot another
 * table shares is this entry's alone, keyed by the entry's own offset (xeen_mod_overlay_span): the slot stays the
 * CD's. Any other text goes to its CD slot (add_text). */
static int add_pointer_text(xeen_mod_overlay *ov, const xeen_mod_image *img, const xeen_mod_table *t, unsigned i,
                            const uint8_t *p, const uint8_t *cd_ds, size_t cd_size, char *why, size_t why_size)
{
    size_t entry = (size_t)t->cd_offset + (size_t)i * t->stride;
    const uint8_t *mp = p + (size_t)i * t->stride, *mod;
    uint16_t cd_text;
    long mod_length;
    if (entry + 4u > cd_size || le16(cd_ds + entry + 2u) != CD_DGROUP) {
        return fails(why, why_size, t->id, "a CD entry is not a DGROUP far pointer");
    }
    if (le16(mp + 2) != img->dgroup) {
        return fails(why, why_size, t->id, "a mod entry is not a DGROUP far pointer");
    }
    cd_text = le16(cd_ds + entry);
    mod = img->ds + le16(mp);
    mod_length = text_length(img->ds, img->ds_size, le16(mp));
    if (mod_length >= 0 && mod_length < 0xffff && text_length(cd_ds, cd_size, cd_text) >= 0 &&
        strcmp((const char *)cd_ds + cd_text, (const char *)mod) != 0 && text_shared(cd_ds, cd_size, t, cd_text)) {
        return add_span(ov, t->id, (uint16_t)entry, mod, (size_t)mod_length + 1u, 1, 0) ||
               fails(why, why_size, t->id, "out of memory");
    }
    return add_text(ov, t->id, cd_ds, cd_size, cd_text, mod, mod_length, why, why_size);
}
static int add_table(xeen_mod_overlay *ov, const xeen_mod_image *img, const xeen_mod_table *t, const uint8_t *cd_ds,
                     size_t cd_size, char *why, size_t why_size)
{
    size_t span;
    const uint8_t *p = xeen_mod_table_bytes(img, t, &span);
    if (!p) {
        return fails(why, why_size, t->id, "its span lies outside its place in the image");
    }
    if (!xeen_mod_table_readers_hold(img, t, why, why_size)) {
        return 0;
    }
    if (t->place == XEEN_MOD_IN_FAR) { /* the native's far data are function constants: kept for the rule batches */
        if (t->type == XEEN_MOD_RAW) {
            return 1;
        }
        return add_span(ov, t->id, t->cd_offset, p, span, 0, 1) || fails(why, why_size, t->id, "out of memory");
    }
    switch (t->type) {
        case XEEN_MOD_U8:
        case XEEN_MOD_I8:
        case XEEN_MOD_U16:
        case XEEN_MOD_I16:
            /* The element type is src/data's for the CD table (the map's type), so the element bytes are the value in
             * the native's layout: copied element for element (int8 tables stay int8: owner Q3). */
            if ((size_t)t->cd_offset + span > cd_size) {
                return fails(why, why_size, t->id, "its CD table lies outside the compiled DS");
            }
            return add_span(ov, t->id, t->cd_offset, p, span, 0, 0) || fails(why, why_size, t->id, "out of memory");
        case XEEN_MOD_FAR_POINTER:
            for (unsigned i = 0; i < t->count; ++i) {
                if (!add_pointer_text(ov, img, t, i, p, cd_ds, cd_size, why, why_size)) {
                    return 0;
                }
            }
            return 1;
        case XEEN_MOD_TEXT:
            if (t->count != 1u) {
                return fails(why, why_size, t->id, "a text entry of more than one string");
            }
            return add_text(ov, t->id, cd_ds, cd_size, t->cd_offset, p, text_length(p, span, 0), why, why_size);
        case XEEN_MOD_RAW:
            return 1; /* a DS region whose layout is not established is not installed */
    }
    return fails(why, why_size, t->id, "an unknown element type");
}
/* Written spans must not overlap one another, nor reach into another CD text an installed text slot shares. */
static int spans_disjoint(const xeen_mod_overlay *ov, char *why, size_t why_size)
{
    for (size_t i = 0; i < ov->count; ++i) {
        const xeen_mod_overlay_span *a = &ov->spans[i];
        if (a->far) {
            continue;
        }
        for (size_t j = 0; j < ov->count; ++j) {
            const xeen_mod_overlay_span *b = &ov->spans[j];
            if (i == j || b->far) {
                continue;
            }
            /* B's start inside A's written bytes (A not external), or the two written ranges overlapping */
            if (!a->external && b->cd_offset > a->cd_offset && b->cd_offset < a->cd_offset + a->size) {
                return fails(why, why_size, b->table, "a CD slot lies inside another installed span");
            }
            if (!a->external && !b->external && a->cd_offset == b->cd_offset) {
                return fails(why, why_size, b->table, "two spans install the same CD offset");
            }
        }
    }
    return 1;
}
void xeen_mod_overlay_free(xeen_mod_overlay *ov)
{
    if (ov) {
        free(ov->bytes);
        free(ov->spans);
        memset(ov, 0, sizeof *ov);
    }
}
int xeen_mod_overlay_build_tables(const xeen_mod_image *img, const xeen_mod_table *tables, size_t count,
                                  const uint8_t *cd_ds, size_t cd_size, xeen_mod_overlay *ov, char *why,
                                  size_t why_size)
{
    xeen_mod_overlay built = {NULL, 0, NULL, 0};
    if (!ov) {
        return fails(why, why_size, "-", "no overlay");
    }
    memset(ov, 0, sizeof *ov);
    if (!img || !img->file || !xeen_mod_dat_verified(img->file, img->file_size)) {
        return fails(why, why_size, "-", "the image is not the verified mod XEEN.DAT");
    }
    if (!cd_ds || !cd_size || cd_size > MOD_DS_BYTES || !tables) {
        return fails(why, why_size, "-", "no compiled DS or map");
    }
    for (size_t i = 0; i < count; ++i) {
        if (!add_table(&built, img, &tables[i], cd_ds, cd_size, why, why_size)) {
            xeen_mod_overlay_free(&built);
            return 0;
        }
    }
    if (!spans_disjoint(&built, why, why_size)) {
        xeen_mod_overlay_free(&built);
        return 0;
    }
    *ov = built;
    if (why && why_size) {
        why[0] = 0;
    }
    return 1;
}
int xeen_mod_overlay_build(const xeen_mod_image *img, const uint8_t *cd_ds, size_t cd_size, xeen_mod_overlay *ov,
                           char *why, size_t why_size)
{
    size_t count;
    const xeen_mod_table *tables = xeen_mod_tables(&count);
    return xeen_mod_overlay_build_tables(img, tables, count, cd_ds, cd_size, ov, why, why_size);
}
int xeen_mod_overlay_apply(const xeen_mod_overlay *ov, uint8_t *ds, size_t ds_size, const uint8_t *cd_ds,
                           size_t cd_size, char *why, size_t why_size)
{
    uint8_t *base, *work;
    int ok = 1;
    if (!ov || !ds || ds_size < MOD_DS_BYTES || !cd_ds || !cd_size || cd_size > MOD_DS_BYTES) {
        return fails(why, why_size, "-", "no overlay, DS or compiled DS");
    }
    for (size_t i = 0; i < ov->count; ++i) {
        const xeen_mod_overlay_span *s = &ov->spans[i];
        if (!s->far && !s->external && (size_t)s->cd_offset + s->size > cd_size) {
            return fails(why, why_size, s->table, "a span lies outside the compiled DS");
        }
    }
    base = calloc(MOD_DS_BYTES, 1u);
    work = malloc(cd_size);
    if (!base || !work) {
        free(base);
        free(work);
        return fails(why, why_size, "-", "out of memory");
    }
    /* The expected preimage: the compiled DS with the floppy data installed (mod mode's profile). */
    memcpy(base, cd_ds, cd_size);
    if (!xeen_edition_apply_data(XEEN_EDITION_FLOPPY, base, MOD_DS_BYTES)) {
        ok = fails(why, why_size, "-", "the floppy data do not install over the compiled DS");
    }
    /* Normalize the spans already installed (idempotence), then recognize the whole preimage: a foreign DS (an
     * unrelated byte changed, a CD DS without the floppy rows) is refused before anything is written. */
    memcpy(work, ds, cd_size);
    for (size_t i = 0; ok && i < ov->count; ++i) {
        const xeen_mod_overlay_span *s = &ov->spans[i];
        if (!s->far && !s->external && !memcmp(work + s->cd_offset, ov->bytes + s->mod_at, s->size)) {
            memcpy(work + s->cd_offset, base + s->cd_offset, s->size);
        }
    }
    if (ok && memcmp(work, base, cd_size) != 0) {
        ok = fails(why, why_size, "-", "the DS is not the floppy-installed compiled DS (a foreign preimage)");
    }
    for (size_t i = 0; ok && i < ov->count; ++i) {
        const xeen_mod_overlay_span *s = &ov->spans[i];
        if (!s->far && !s->external) {
            memcpy(ds + s->cd_offset, ov->bytes + s->mod_at, s->size);
        }
    }
    free(base);
    free(work);
    if (ok && why && why_size) {
        why[0] = 0;
    }
    return ok;
}
const char *xeen_mod_overlay_text(const xeen_mod_overlay *ov, uint16_t cd_offset)
{
    for (size_t i = 0; ov && i < ov->count; ++i) {
        if (ov->spans[i].external && ov->spans[i].cd_offset == cd_offset) {
            return (const char *)ov->bytes + ov->spans[i].mod_at;
        }
    }
    return NULL;
}
const uint8_t *xeen_mod_overlay_far(const xeen_mod_overlay *ov, const char *table, size_t *size)
{
    for (size_t i = 0; ov && table && i < ov->count; ++i) {
        if (ov->spans[i].far && !strcmp(ov->spans[i].table, table)) {
            if (size) {
                *size = ov->spans[i].size;
            }
            return ov->bytes + ov->spans[i].mod_at;
        }
    }
    if (size) {
        *size = 0;
    }
    return NULL;
}
/* DEVELOPER/TEST PATH ONLY (xeen/mod/mod_overlay.h): never a session. */
int xeen_mod_developer_prepare(const char *dir, const uint8_t *cd_ds, size_t cd_size, uint8_t *ds, size_t ds_size,
                               xeen_mod_profile *profile, xeen_mod_overlay *ov, char *why, size_t why_size)
{
    xeen_mod_image img;
    int ok;
    if (!ds || ds_size < MOD_DS_BYTES || !cd_ds || cd_size > ds_size || !profile || !ov) {
        return fails(why, why_size, "-", "bad arguments");
    }
    memset(ov, 0, sizeof *ov);
    if (!xeen_mod_image_open(dir, &img, why, why_size)) {
        return 0;
    }
    ok = xeen_mod_profile_establish(&img, cd_ds, cd_size, profile, why, why_size) &&
         xeen_mod_overlay_build(&img, cd_ds, cd_size, ov, why, why_size);
    xeen_mod_image_close(&img);
    if (!ok) {
        return 0;
    }
    /* As game_resources.c: the compiled DS, the edition's (floppy) rows; then the mod overlay. */
    memset(ds, 0, ds_size);
    memcpy(ds, cd_ds, cd_size);
    if (!xeen_edition_apply_data(profile->edition, ds, ds_size)) {
        xeen_mod_overlay_free(ov);
        return fails(why, why_size, "-", "the floppy data do not install");
    }
    if (!xeen_mod_overlay_apply(ov, ds, ds_size, cd_ds, cd_size, why, why_size)) {
        xeen_mod_overlay_free(ov);
        return 0;
    }
    return 1;
}
