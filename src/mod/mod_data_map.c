/*
 * Mod Phase 001 W3 (AGENTS.md section 1B): the Ludmeister mod's table map (xeen/mod/mod_data_map.h). Locations,
 * types, counts, strides and reader addresses only; no mod value. Evidence: Phase 406 (w2_table_values.json,
 * w2_fardata.json, w2_texts.json) re-established through the mod's own readers in Mod Phase 001
 * (xeen_dat_evidence/mod/phase001/w1/data_map.json; docs/mod/phases/MODPHASE001_*.md section W3).
 */
#include "xeen/mod/mod_data_map.h"
#include <stdio.h>
#include <string.h>

#include "mod_data_map.inc"

const xeen_mod_table *xeen_mod_tables(size_t *count)
{
    if (count) {
        *count = sizeof MOD_TABLES / sizeof *MOD_TABLES;
    }
    return MOD_TABLES;
}
size_t xeen_mod_element_size(xeen_mod_element type)
{
    return type == XEEN_MOD_FAR_POINTER ? 4u : type == XEEN_MOD_U16 || type == XEEN_MOD_I16 ? 2u : 1u;
}
const uint8_t *xeen_mod_table_bytes(const xeen_mod_image *img, const xeen_mod_table *t, size_t *size)
{
    const uint8_t *p;
    size_t span;
    if (size) {
        *size = 0;
    }
    if (!img || !t || !t->count) {
        return NULL;
    }
    if (t->type == XEEN_MOD_TEXT) {
        /* the strings run to the end of the place at most: find the COUNT terminators inside it */
        size_t room = t->place == XEEN_MOD_IN_DS ? (t->offset < img->ds_size ? img->ds_size - t->offset : 0u) :
                      (size_t)img->dgroup * 16u > (size_t)t->paragraph * 16u + t->offset ?
                                                  (size_t)img->dgroup * 16u - ((size_t)t->paragraph * 16u + t->offset) :
                                                  0u;
        unsigned strings = 0;
        p = t->place == XEEN_MOD_IN_DS ? xeen_mod_ds_span(img, t->offset, room) :
                                         xeen_mod_far_span(img, t->paragraph, t->offset, room);
        if (!p) {
            return NULL;
        }
        for (span = 0; span < room && strings < t->count; ++span) {
            strings += p[span] == 0;
        }
        if (strings < t->count) {
            return NULL;
        }
    } else {
        if (t->stride < xeen_mod_element_size(t->type)) {
            return NULL;
        }
        span = (size_t)(t->count - 1u) * t->stride + xeen_mod_element_size(t->type);
        p = t->place == XEEN_MOD_IN_DS ? xeen_mod_ds_span(img, t->offset, span) :
                                         xeen_mod_far_span(img, t->paragraph, t->offset, span);
        if (!p) {
            return NULL;
        }
    }
    if (size) {
        *size = span;
    }
    return p;
}
static int reader_fails(char *why, size_t n, const xeen_mod_table *t, const xeen_mod_reader *r, const char *what,
                        unsigned got, unsigned want)
{
    if (why && n) {
        (void)snprintf(why, n, "%s: reader %05X: %s %04Xh, expected %04Xh", t->id, (unsigned)r->address, what, got,
                       want);
    }
    return 0;
}
/* The access width (bytes) the opcode OP implies for the reader shapes the map uses, 0 for an address immediate, -1
 * for an opcode outside them: mov/add/sub/cmp r8, r/m8 (8A 02 2A 3A) and their 16-bit forms (8B 03 2B 3B), push r/m16
 * (FF), les (C4: a far pointer), push imm16 (68) and mov r16, imm16 (B8..BF). */
static int opcode_width(uint8_t op)
{
    switch (op) {
    case 0x8au: case 0x02u: case 0x2au: case 0x3au:
        return 1;
    case 0x8bu: case 0x03u: case 0x2bu: case 0x3bu: case 0xffu:
        return 2;
    case 0xc4u:
        return 4;
    case 0x68u:
        return 0;
    default:
        return op >= 0xb8u && op <= 0xbfu ? 0 : -1;
    }
}
/* Whether a WIDTH-byte access fits elements of TYPE (an address fits any; a far pointer is read whole or by word). */
static int width_fits(xeen_mod_element type, unsigned width)
{
    if (!width || type == XEEN_MOD_RAW) {
        return 1;
    }
    if (type == XEEN_MOD_FAR_POINTER) {
        return width == 2u || width == 4u;
    }
    return width == xeen_mod_element_size(type);
}
/* Mod Phase 002: whether T (a far entry) has a paragraph reader at most XEEN_MOD_SEGMENT_REACH bytes before
 * ADDRESS: the segment load whose segment an in-segment reader at ADDRESS uses. A DS entry has none. */
static int segment_reader_before(const xeen_mod_table *t, uint32_t address)
{
    if (t->place != XEEN_MOD_IN_FAR) {
        return 0;
    }
    for (unsigned k = 0; k < XEEN_MOD_READERS; ++k) {
        const xeen_mod_reader *s = &t->readers[k];
        if (s->address && !s->in_segment && s->address < address && address - s->address <= XEEN_MOD_SEGMENT_REACH) {
            return 1;
        }
    }
    return 0;
}
int xeen_mod_table_readers_hold(const xeen_mod_image *img, const xeen_mod_table *t, char *why, size_t why_size)
{
    unsigned used = 0;
    const long span = t ? (t->type == XEEN_MOD_TEXT ? 1L : (long)t->count * (long)t->stride) : 0;
    if (!img || !t || !img->image) {
        return 0;
    }
    for (unsigned k = 0; k < XEEN_MOD_READERS; ++k) {
        const xeen_mod_reader *r = &t->readers[k];
        const unsigned location = t->place == XEEN_MOD_IN_DS || r->in_segment ? t->offset : t->paragraph;
        size_t at;
        unsigned got, want;
        if (!r->address) {
            continue;
        }
        ++used;
        if (r->in_segment && !segment_reader_before(t, r->address)) {
            return reader_fails(why, why_size, t, r, "in-segment reader without its segment load before it at",
                                0, 0);
        }
        if (r->address < 0x10000u || (at = r->address - 0x10000u) + r->operand + 2u > (size_t)img->dgroup * 16u) {
            return reader_fails(why, why_size, t, r, "outside the code at", 0, 0);
        }
        if (img->image[at] == 0x26u || img->image[at] == 0x2eu || img->image[at] == 0x36u || img->image[at] == 0x3eu) {
            ++at; /* a segment prefix */
        }
        if (img->image[at] != r->opcode || opcode_width(r->opcode) != (int)r->width) {
            return reader_fails(why, why_size, t, r, "opcode", img->image[at], r->opcode);
        }
        if (!width_fits(t->type, r->width)) {
            return reader_fails(why, why_size, t, r, "access width", r->width, (unsigned)xeen_mod_element_size(t->type));
        }
        if ((long)r->bias < -256L * (long)(t->stride ? t->stride : 1u) || (long)r->bias >= (span > 0 ? span : 1L)) {
            return reader_fails(why, why_size, t, r, "bias outside the table", (unsigned)(uint16_t)r->bias, 0);
        }
        at = r->address - 0x10000u + r->operand;
        got = (unsigned)(img->image[at] | img->image[at + 1u] << 8);
        want = (location + (unsigned)(int)r->bias) & 0xffffu;
        if (got != want) {
            return reader_fails(why, why_size, t, r, "operand", got, want);
        }
    }
    if (!used) {
        return reader_fails(why, why_size, t, &t->readers[0], "no reader", 0, 0);
    }
    return 1;
}
