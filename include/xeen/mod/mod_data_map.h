#ifndef XEEN_MOD_MOD_DATA_MAP_H
#define XEEN_MOD_MOD_DATA_MAP_H
/*
 * Mod Phase 001 W3 (AGENTS.md section 1B): the typed map from a native table's identity to its place in the Ludmeister
 * mod's XEEN.DAT. The repository holds only locations, element types, counts, strides and the mod reader addresses
 * that establish them (the section 7A evidence standard, reader-based); every value is read from the user's mod
 * XEEN.DAT at run time through xeen/mod/mod_image.h. The map is not applied to gameplay yet (Mod Phase 002).
 *
 * For src/mod/ and its tests only.
 *
 * Every reader is checked against the image (xeen_mod_table_readers_hold): at image offset ADDRESS - 10000h the
 * instruction's first opcode byte (after any segment prefix) is OPCODE; its 16-bit operand at byte OPERAND is the
 * table's location plus BIAS (a DS table: its DS offset in a ds:[disp16] or an address immediate; a far table: its
 * segment's unrelocated paragraph, a relocated immediate); the access width the opcode implies equals WIDTH and fits
 * the element type (0: an address only, e.g. push imm16 or mov reg, imm16); and BIAS lies inside the table or names an
 * index base before it (at most 256 elements: the metal tables are read as [bx + base] with the material number
 * 37..58 as the index, bias -37 elements; attribute_material_bonus from material 59) up to COUNT * STRIDE. The mod's readers index these tables by record fields (class,
 * race, material, ...) without a count immediate, so COUNT and STRIDE come from the CD readers that src/data names,
 * the aligned mod readers' access widths and their neighbourhoods' equal index immediates (Mod Phase 001 W3 evidence).
 *
 * Mod Phase 002: the far-data segments are typed by their readers. A segment holding several tables is split into
 * entries of the same paragraph (each with its own offset, type, count and stride), and its bytes without an
 * established reader stay RAW entries; together they tile the segment. A sub-table's readers are the segment load
 * (operand = PARAGRAPH + BIAS) and the in-segment accesses that use it (in_segment: operand = OFFSET + BIAS).
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/mod/mod_image.h"

typedef enum {
    XEEN_MOD_U8,
    XEEN_MOD_I8,
    XEEN_MOD_U16,
    XEEN_MOD_I16,
    XEEN_MOD_FAR_POINTER, /* offset word, then segment word (relocated) */
    XEEN_MOD_TEXT,        /* COUNT NUL-terminated strings, packed (STRIDE 0) */
    XEEN_MOD_RAW          /* untyped bytes: the layout is not established yet (section 7A: left raw) */
} xeen_mod_element;

typedef enum {
    XEEN_MOD_IN_DS, /* DS offset OFFSET */
    XEEN_MOD_IN_FAR /* PARAGRAPH:OFFSET, a far-data segment before DGROUP */
} xeen_mod_place;

typedef struct {
    uint32_t address;   /* the mod instruction's analysis address (10000h + unrelocated image offset) */
    uint8_t opcode;     /* its first opcode byte (after a segment prefix) */
    uint8_t operand;    /* the 16-bit location operand's byte offset in the instruction */
    uint8_t width;      /* the access width in bytes (0: an address only) */
    int16_t bias;       /* operand = location + bias */
    uint8_t in_segment; /* Mod Phase 002: 1 when the operand names the table's OFFSET inside its far segment (a
                         * huge-pointer `mov ax, imm16` before 0:0823, or an es:[reg + disp16] access) rather than
                         * the segment's paragraph; such a reader must follow a paragraph reader of the same entry
                         * within XEEN_MOD_SEGMENT_REACH bytes (it uses that segment) */
} xeen_mod_reader;

/* Mod Phase 002: the most bytes an in-segment reader may follow the entry's paragraph reader (the segment load and
 * the access it serves are adjacent instructions in every mapped reader: at most 9 bytes apart). */
#define XEEN_MOD_SEGMENT_REACH 16u

#define XEEN_MOD_READERS 3u

typedef struct {
    const char *id;         /* the map entry: the src/data id it replaces, or a mod-only role */
    const char *cd_id;      /* the native identity it replaces: a src/data id, a DS macro or a far table's consumer */
    uint16_t cd_offset;     /* the CD DS offset (a far table: the CD segment's paragraph) of that identity */
    xeen_mod_place place;
    uint16_t paragraph;     /* XEEN_MOD_IN_FAR: the far segment's unrelocated paragraph */
    uint16_t offset;        /* the DS offset, or the offset in the far segment */
    xeen_mod_element type;
    uint16_t count;         /* elements (TEXT: strings) */
    uint16_t stride;        /* bytes from one element to the next (TEXT: 0) */
    xeen_mod_reader readers[XEEN_MOD_READERS]; /* the establishing readers (address 0: unused) */
    const char *evidence;   /* where the readers are documented (docs/mod, evidence) */
} xeen_mod_table;

/* The map's entries and their number. */
const xeen_mod_table *xeen_mod_tables(size_t *count);
/* The bytes the entry spans (count * stride, or the COUNT strings of a TEXT entry) in IMG, or NULL when any lies outside
 * its place (the DS, or the far data before DGROUP), or a TEXT string is not terminated inside it. *SIZE gets the
 * span. */
const uint8_t *xeen_mod_table_bytes(const xeen_mod_image *img, const xeen_mod_table *t, size_t *size);
/* 1 when every reader of T holds its operand or bound in IMG's code (see above), else 0 with WHY. */
int xeen_mod_table_readers_hold(const xeen_mod_image *img, const xeen_mod_table *t, char *why, size_t why_size);
/* The size in bytes of one element of TYPE (TEXT and RAW: 1; FAR_POINTER: 4). */
size_t xeen_mod_element_size(xeen_mod_element type);
#endif
