/*
 * Phase 398 (owner-approved host adaptation, 2026-12-01): the original CDs' CUE/BIN images as a source of the game's
 * archives and of the CD voice audio. The CUE parser, the disc model (an absolute disc sector to its file and offset),
 * one disc's checks and the set of the two discs in a data directory. Shared by wox and setup; no game code.
 *
 * A CUE: FILE "name" BINARY (quoted or not; a file beside the CUE, matched case-insensitively), TRACK nn
 * MODE1/2352 | MODE1/2048 | AUDIO, INDEX 00 | 01 (02..99 accepted and ignored) mm:ss:ff, PREGAP, POSTGAP; REM, CATALOG,
 * PERFORMER, TITLE, SONGWRITER, FLAGS and ISRC are ignored. Everything else is refused with its reason. One BIN for the
 * whole disc and one BIN per track (Redump) give every track the same disc position: a file's INDEX times count from
 * its own start, the files follow each other, and PREGAP / POSTGAP insert sectors that are not in any file (silence).
 *
 * A disc is the game's (xeen_cd_side's 0 or 1) by its data track's ISO 9660 volume label, as the original identifies
 * it (47C1F/47F7F: F61A = the label's digit minus '1'): NEW_WORLD_1_WORLD_OF_XEEN with exactly 31 tracks,
 * NEW_WORLD_2_WORLD_OF_XEEN with exactly 30; track 1 the MODE1 data track, holding /GAME/XEEN.CC, DARK.CC and INTRO.CC;
 * every other track AUDIO with at least one stored sector. No track length or hash is fixed.
 */
#ifndef XEEN_APP_HOST_CUE_H
#define XEEN_APP_HOST_CUE_H
#include <stddef.h>
#include <stdint.h>

#define HOST_CUE_MAX_TRACKS   99u
#define HOST_CUE_MAX_FILES    99u
#define HOST_CUE_NAME_MAX     256u                 /* a CUE's or BIN's file name, with its terminator */
#define HOST_CUE_DIR_MAX      1024u                /* the directory, with its terminator */
#define HOST_CUE_LINE_MAX     1024u                /* a CUE line */
#define HOST_CUE_MAX_BYTES    (64u * 1024u)        /* a larger CUE is refused */
#define HOST_CUE_MAX_EXTENTS  (HOST_CUE_MAX_FILES + HOST_CUE_MAX_TRACKS)
#define HOST_CUE_MAX_CANDIDATES 16u                /* CUE files examined in one directory */
#define HOST_CUE_SECTOR_RAW   2352u                /* an audio or raw mode-1 sector */
#define HOST_CUE_FRAME_BYTES  4u                   /* one stereo 16-bit sample frame */
#define HOST_CUE_SECTOR_FRAMES (HOST_CUE_SECTOR_RAW / HOST_CUE_FRAME_BYTES) /* 588 */

typedef struct {
    char name[HOST_CUE_NAME_MAX]; /* the BIN as found beside the CUE (its own spelling) */
    unsigned sector;              /* bytes per sector: 2352 or 2048 (its tracks' mode) */
    uint32_t sectors;             /* whole sectors in the file */
} host_cue_file;

typedef struct {
    unsigned number;      /* 1.. */
    int audio;            /* 1 AUDIO, 0 MODE1 */
    unsigned file;        /* index into the sheet's files */
    uint32_t file_sector; /* INDEX 01 within its file */
    uint32_t start;       /* the disc sector of INDEX 01 */
    uint32_t length;      /* disc sectors from INDEX 01 to the next track's INDEX 01 (the last: the disc's end) */
    uint32_t stored;      /* sectors in its file from INDEX 01 to the next track's first index there, or the end */
} host_cue_track;

/* A run of stored sectors: disc sectors [disc, disc + count) are file FILE's sectors from FILE_SECTOR. */
typedef struct {
    uint32_t disc, count, file_sector;
    unsigned file;
} host_cue_extent;

typedef struct host_cue_sheet {
    char dir[HOST_CUE_DIR_MAX];   /* the CUE's directory */
    char cue[HOST_CUE_NAME_MAX];  /* the CUE's file name */
    unsigned files, tracks, extents;
    host_cue_file file[HOST_CUE_MAX_FILES];
    host_cue_track track[HOST_CUE_MAX_TRACKS];
    host_cue_extent extent[HOST_CUE_MAX_EXTENTS];
    uint32_t disc_sectors; /* the whole disc, gaps included */
} host_cue_sheet;

/* Parses DIR/CUE_NAME into SHEET (each BIN found and sized). 1, or 0 with the reason in WHY. */
int host_cue_parse(const char *dir, const char *cue_name, host_cue_sheet *sheet, char *why, size_t n);
/* Disc sector SECTOR: 1 with its FILE and FILE_SECTOR and *RUN the stored sectors from it in that run; 0 when it lies
 * in a gap (*RUN the gap's sectors left, 0 past the disc's end). */
int host_cue_locate(const host_cue_sheet *, uint32_t sector, unsigned *file, uint32_t *file_sector, uint32_t *run);
/* The path of the sheet's file FILE into OUT. 1, or 0 when it does not fit. */
int host_cue_file_path(const host_cue_sheet *, unsigned file, char *out, size_t n);

typedef struct {
    host_cue_sheet sheet;
    unsigned side;  /* 0 CD1, 1 CD2: the volume label's digit minus '1' */
    char label[33]; /* the data track's volume label */
} host_cue_disc;
/* Parses DIR/CUE_NAME and checks it as one of the game's two discs. 1 with DISC set, or 0 with the reason. */
int host_cue_disc_check(const char *dir, const char *cue_name, host_cue_disc *disc, char *why, size_t n);

/* The data directory's CUE/BIN set. Owner decision Q2 (2026-12-01): used only when exactly one valid CD1 and one valid
 * CD2 are found among the directory's CUE files; Phase 398's decision on extra CUE files: an invalid one beside a valid
 * pair is ignored, its reason kept as a note; any further valid disc (a second CD1 or CD2) rejects the set. */
#define HOST_CUE_REASON_MAX 1600u
typedef struct host_cue_set {
    int valid;
    unsigned cues;                    /* CUE files found (0: no CUE/BIN set at all) */
    host_cue_disc disc[2];            /* CD1, CD2 when valid */
    char reason[HOST_CUE_REASON_MAX]; /* not valid: each CUE and its failure; valid: the ignored CUEs' reasons ("") */
} host_cue_set;
/* Examines every *.cue (any case) directly in DIR. 1 when SET is a valid pair, else 0 (SET->cues 0: none). */
int host_cue_set_detect(const char *dir, host_cue_set *set);
#endif
