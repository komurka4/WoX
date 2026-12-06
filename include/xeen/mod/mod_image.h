#ifndef XEEN_MOD_MOD_IMAGE_H
#define XEEN_MOD_MOD_IMAGE_H
/*
 * Mod Phase 001 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the read-only reader of the
 * Ludmeister mod's own XEEN.DAT (Ludmeister's Monster Spawn Mod v1.0). It is the only code of the project that opens a
 * file named XEEN.DAT, and only in mod mode (src/mod/mod_session.c, after the mod's archives were recognised); CD and
 * floppy sessions never reach it (tests/test_phase184_no_xeen_dat.py).
 *
 * For src/mod/ and its tests only: no other module includes this header (tests/test_mod_phase001.py checks it). The
 * image's bytes come from the user's file at run time; nothing of them is stored in the repository.
 *
 * The file is an unpacked MZ executable: 377,584 bytes, SHA-256 2e6dbb65...9d870 (exact; anything else is refused).
 * Its header is 5600h bytes (43 * 512), the load image the rest (355,568 bytes). The Borland C0 entry at CS:IP 0:0
 * begins `mov dx, DGROUP` with a relocated immediate (relocation at image offset 1): DGROUP = 46E2h paragraphs into the
 * image. The data segment's bytes are the image from DGROUP * 16 to its end (65,232 bytes; DS offsets are the mod's
 * own). The far-data segments the program addresses by paragraph lie before DGROUP (Phase 406: 35 small segments).
 * Addresses of mod code are analysis addresses: 10000h + unrelocated image offset (the Phase 15 placement; mod file
 * offset = 5600h + image offset); see tools/mod/ and docs/mod/.
 */
#include <stddef.h>
#include <stdint.h>

#define XEEN_MOD_DAT_NAME "XEEN.DAT"
#define XEEN_MOD_DAT_BYTES 377584u

typedef struct {
    const uint8_t *file;    /* the whole file */
    size_t file_size;
    uint8_t *buffer;        /* the bytes this image owns (xeen_mod_image_open), NULL when borrowed (_parse) */
    size_t header_bytes;    /* the MZ header (paragraphs * 16) */
    const uint8_t *image;   /* the unrelocated load image */
    size_t image_size;
    unsigned relocations;
    uint16_t entry_cs, entry_ip, stack_ss, stack_sp;
    uint16_t dgroup;        /* DGROUP's paragraph in the image (the C0 entry's relocated `mov dx` immediate) */
    const uint8_t *ds;      /* image + dgroup * 16 */
    size_t ds_size;         /* the data segment's bytes in the file (image_size - dgroup * 16) */
} xeen_mod_image;

/* Whether the N bytes at BYTES are exactly the mod's XEEN.DAT (size and SHA-256). */
int xeen_mod_dat_verified(const uint8_t *bytes, size_t n);
/* Parses the MZ structure of the N bytes at BYTES into *IMG without a hash check (borrowed: IMG->buffer NULL):
 * signature, header and image extents, the relocation table inside the header, entry CS:IP 0:0 with a relocated
 * `mov dx, imm16`, DGROUP inside the image and a data segment of at most 64 KiB. Returns 1, or 0 with WHY. */
int xeen_mod_image_parse(const uint8_t *bytes, size_t n, xeen_mod_image *img, char *why, size_t why_size);
/* Opens DIR/XEEN.DAT read-only, reads it whole, closes it, verifies the exact size and SHA-256 and parses it.
 * Fail closed: returns 1 with *IMG owning the bytes, or 0 with WHY and nothing held (a missing file, a read error, a
 * different or modified file, a malformed structure). */
int xeen_mod_image_open(const char *dir, xeen_mod_image *img, char *why, size_t why_size);
/* Frees an image from xeen_mod_image_open (a no-op for a borrowed one) and clears *IMG. */
void xeen_mod_image_close(xeen_mod_image *img);
/* LENGTH bytes of the mod's data segment at OFFSET, or NULL when any of them lies outside it. */
const uint8_t *xeen_mod_ds_span(const xeen_mod_image *img, uint32_t offset, size_t length);
/* LENGTH bytes of the far data at PARAGRAPH:OFFSET (unrelocated, image-relative), or NULL unless the whole span lies
 * in the image before DGROUP (the far-data segments). */
const uint8_t *xeen_mod_far_span(const xeen_mod_image *img, uint16_t paragraph, uint32_t offset, size_t length);
#endif
