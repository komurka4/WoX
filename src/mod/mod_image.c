/*
 * Mod Phase 001 (AGENTS.md section 1B): the read-only reader of the Ludmeister mod's XEEN.DAT (xeen/mod/mod_image.h).
 * Evidence: Phase 406 W1 (the MZ header: xeen_dat_evidence/phase406/w1_mz_headers.jsonl) and Mod Phase 001 W1
 * (tools/mod/contract.py: the load, DGROUP and the title boundary by original-byte execution of this image).
 */
#include "xeen/mod/mod_image.h"
#include "player/sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SHA-256 of the mod's XEEN.DAT (AGENTS.md section 1B): 2e6dbb65a05ed572ec8cebab0490b3b239b248943af99e0b9e39250563b9d870 */
static const uint8_t MOD_DAT_SHA256[32] = {0x2e, 0x6d, 0xbb, 0x65, 0xa0, 0x5e, 0xd5, 0x72, 0xec, 0x8c, 0xeb,
                                           0xab, 0x04, 0x90, 0xb3, 0xb2, 0x39, 0xb2, 0x48, 0x94, 0x3a, 0xf9,
                                           0x9e, 0x0b, 0x9e, 0x39, 0x25, 0x05, 0x63, 0xb9, 0xd8, 0x70};
/* The Borland C0 entry's first instruction: mov dx, imm16 (its immediate is DGROUP, relocated at image offset 1). */
#define MOV_DX_IMM16 0xbau

static int refuse(char *why, size_t n, const char *text)
{
    if (why && n) {
        (void)snprintf(why, n, "%s", text);
    }
    return 0;
}
static uint16_t le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}
int xeen_mod_dat_verified(const uint8_t *bytes, size_t n)
{
    uint8_t digest[32];
    if (!bytes || n != XEEN_MOD_DAT_BYTES) {
        return 0;
    }
    xeen_sha256(bytes, n, digest);
    return memcmp(digest, MOD_DAT_SHA256, sizeof digest) == 0;
}
/* Whether the relocation table (COUNT entries offset:segment at TABLE) names image offset AT. */
static int relocated(const uint8_t *table, unsigned count, size_t at)
{
    for (unsigned i = 0; i < count; ++i) {
        const uint8_t *e = table + 4u * i;
        if ((size_t)le16(e + 2) * 16u + le16(e) == at) {
            return 1;
        }
    }
    return 0;
}
int xeen_mod_image_parse(const uint8_t *bytes, size_t n, xeen_mod_image *img, char *why, size_t why_size)
{
    size_t pages, last, total, header, table;
    if (!img) {
        return refuse(why, why_size, "no image");
    }
    memset(img, 0, sizeof *img);
    if (!bytes || n < 28u || bytes[0] != 'M' || bytes[1] != 'Z') {
        return refuse(why, why_size, "not an MZ executable");
    }
    last = le16(bytes + 2);
    pages = le16(bytes + 4);
    header = (size_t)le16(bytes + 8) * 16u;
    table = le16(bytes + 0x18);
    total = pages ? (pages - 1u) * 512u + (last ? last : 512u) : 0u;
    img->relocations = le16(bytes + 6);
    if (!pages || last >= 512u || total > n || header < 28u || header >= total) {
        return refuse(why, why_size, "the MZ header's extents do not fit the file");
    }
    if (table < 28u || table + 4u * (size_t)img->relocations > header) {
        return refuse(why, why_size, "the MZ relocation table lies outside the header");
    }
    img->header_bytes = header;
    img->image = bytes + header;
    img->image_size = total - header;
    img->stack_ss = le16(bytes + 0x0e);
    img->stack_sp = le16(bytes + 0x10);
    img->entry_ip = le16(bytes + 0x14);
    img->entry_cs = le16(bytes + 0x16);
    if (img->entry_cs || img->entry_ip || img->image_size < 3u || img->image[0] != MOV_DX_IMM16 ||
        !relocated(bytes + table, img->relocations, 1u)) {
        memset(img, 0, sizeof *img);
        return refuse(why, why_size, "the entry is not the C0 start (CS:IP 0:0, a relocated mov dx, DGROUP)");
    }
    img->dgroup = le16(img->image + 1);
    if ((size_t)img->dgroup * 16u >= img->image_size || img->image_size - (size_t)img->dgroup * 16u > 0x10000u) {
        memset(img, 0, sizeof *img);
        return refuse(why, why_size, "DGROUP does not lie in the image with a data segment of at most 64 KiB");
    }
    img->ds = img->image + (size_t)img->dgroup * 16u;
    img->ds_size = img->image_size - (size_t)img->dgroup * 16u;
    img->file = bytes;
    img->file_size = n;
    return 1;
}
/* Reads the whole file at PATH (opened read-only) into a new buffer; NULL on any failure. */
static uint8_t *read_only(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    uint8_t *b = NULL;
    long len;
    if (!f) {
        return NULL;
    }
    if (!fseek(f, 0, SEEK_END) && (len = ftell(f)) > 0 && (unsigned long)len <= 2u * XEEN_MOD_DAT_BYTES &&
        !fseek(f, 0, SEEK_SET) && (b = malloc((size_t)len)) != NULL) {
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
int xeen_mod_image_open(const char *dir, xeen_mod_image *img, char *why, size_t why_size)
{
    char path[1100];
    uint8_t *bytes;
    size_t n = 0;
    char reason[160];
    if (!img) {
        return refuse(why, why_size, "no image");
    }
    memset(img, 0, sizeof *img);
    if (!dir || snprintf(path, sizeof path, "%s/%s", dir, XEEN_MOD_DAT_NAME) >= (int)sizeof path) {
        return refuse(why, why_size, "the data folder's path is too long");
    }
    if ((bytes = read_only(path, &n)) == NULL) {
        return refuse(why, why_size, "the mod's " XEEN_MOD_DAT_NAME " is missing or unreadable in the data folder "
                                     "(Ludmeister mod mode requires it)");
    }
    if (!xeen_mod_dat_verified(bytes, n)) {
        free(bytes);
        return refuse(why, why_size, "this " XEEN_MOD_DAT_NAME " is not the mod's (Ludmeister's Monster Spawn Mod v1.0, "
                                     "SHA-256 2e6dbb65...9d870): a different or modified file is refused");
    }
    if (!xeen_mod_image_parse(bytes, n, img, reason, sizeof reason)) {
        free(bytes);
        if (why && why_size) {
            (void)snprintf(why, why_size, "the mod's " XEEN_MOD_DAT_NAME ": %s", reason);
        }
        return 0;
    }
    img->buffer = bytes;
    return 1;
}
void xeen_mod_image_close(xeen_mod_image *img)
{
    if (img) {
        free(img->buffer);
        memset(img, 0, sizeof *img);
    }
}
const uint8_t *xeen_mod_ds_span(const xeen_mod_image *img, uint32_t offset, size_t length)
{
    if (!img || !img->ds || offset > img->ds_size || length > img->ds_size - offset) {
        return NULL;
    }
    return img->ds + offset;
}
const uint8_t *xeen_mod_far_span(const xeen_mod_image *img, uint16_t paragraph, uint32_t offset, size_t length)
{
    size_t at = (size_t)paragraph * 16u + offset, end = img ? (size_t)img->dgroup * 16u : 0u;
    if (!img || !img->image || paragraph >= img->dgroup || at > end || length > end - at) {
        return NULL;
    }
    return img->image + at;
}
