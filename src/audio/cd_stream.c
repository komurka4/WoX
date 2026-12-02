#if !defined(_WIN32)
#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200809L
#endif
#include "audio/cd_stream.h"
#include "app/host_cue.h"
#include "xeen/audio.h"
#define STB_VORBIS_HEADER_ONLY
#include "audio/stb_vorbis.c"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* The CD voice segments (cd_stream.h). */

struct CdStream {
    char dir[1024];
    unsigned disc, track, rate;
    stb_vorbis *v;
    uint64_t remaining; /* samples per channel still to play */
    char error[512];    /* a crossing's failure, reported by the next read */
    /* Phase 398, an image stream (v NULL): the disc's sheet, its open BIN (file index bin, NULL none) and the next
     * disc frame (sample) to play */
    const host_cue_sheet *sheet;
    FILE *bin;
    unsigned bin_file;
    uint64_t at;
};

/** Formats an error message (format F with A, B and C) into ERR when one is given. */
static void format_error(char *err, size_t n, const char *f, unsigned a, unsigned b, const char *c)
{
    if (err && n) {
        snprintf(err, n, f, a, b, c);
    }
}
/**
 * Opens the Ogg Vorbis file of CD TRACK in the stream's track directory; returns NULL with an error
 * message when it is missing or unreadable.
 */
static stb_vorbis *open_track(CdStream *s, unsigned track, char *err, size_t n)
{
    char name[16], path[1100];
    int e = 0;
    stb_vorbis *v;
    stb_vorbis_info info;
    if (!xeen_cd_track_file(s->disc, track, name, sizeof name)) {
        format_error(err, n, "CD%u has no audio track %u%s", s->disc + 1u, track, "");
        return NULL;
    }
    if (snprintf(path, sizeof path, "%s/%s", s->dir, name) >= (int)sizeof path) {
        format_error(err, n, "CD%u track %u: path too long%s", s->disc + 1u, track, "");
        return NULL;
    }
    if (!(v = stb_vorbis_open_filename(path, &e, NULL))) {
        FILE *f = fopen(path, "rb");
        if (f) {
            fclose(f);
            format_error(err, n, "CD%u track %u: not a readable Ogg Vorbis file: %s", s->disc + 1u,
                         track, path);
        } else {
            format_error(err, n, "CD%u track %u: missing %s", s->disc + 1u, track, path);
        }
        return NULL;
    }
    info = stb_vorbis_get_info(v);
    if (info.channels < 1 || info.channels > 2 || info.sample_rate < 8000u ||
        info.sample_rate > 96000u || (s->rate && info.sample_rate != s->rate)) {
        format_error(err, n, "CD%u track %u: unsupported layout (channels or sample rate) in %s",
                     s->disc + 1u, track, path);
        stb_vorbis_close(v);
        return NULL;
    }
    s->rate = info.sample_rate;
    return v;
}
/** Returns the length of an open Vorbis stream in samples. */
static uint64_t length_of(stb_vorbis *v)
{
    return stb_vorbis_stream_length_in_samples(v);
}
/* Moves S to TRACK: its file opened (open_track), then the current one closed; returns 0 (S unchanged, the reason
 * in ERR) when TRACK's file cannot be opened. */
static int swap_track(CdStream *s, unsigned track, char *err, size_t n)
{
    stb_vorbis *v = open_track(s, track, err, n);
    if (!v) {
        return 0;
    }
    stb_vorbis_close(s->v);
    s->v = v;
    s->track = track;
    return 1;
}
CdStream *cd_stream_open(const char *dir, unsigned disc, unsigned track, int32_t from, int32_t to,
                         char *err, size_t n)
{
    CdStream *s;
    int64_t at, frame;
    if (err && n) {
        err[0] = 0;
    }
    if (!dir || !*dir) {
        if (err && n) {
            snprintf(err, n, "CD tracks unavailable (no directory; [files] cd_tracks_dir)");
        }
        return NULL;
    }
    if (!xeen_cd_track_file(disc, track, (char[16]){0}, 16)) {
        format_error(err, n, "CD%u has no audio track %u%s", disc + 1u, track, "");
        return NULL;
    }
    if (to <= from) {
        format_error(err, n, "CD%u track %u: empty segment%s", disc + 1u, track, "");
        return NULL;
    }
    if (!(s = calloc(1, sizeof *s))) {
        format_error(err, n, "CD%u track %u: allocation failed%s", disc + 1u, track, "");
        return NULL;
    }
    snprintf(s->dir, sizeof s->dir, "%s", dir);
    s->disc = disc;
    s->track = track;
    if (!(s->v = open_track(s, track, err, n))) {
        free(s);
        return NULL;
    }
    frame = s->rate / 75u; /* samples per CD frame (75 a second; a rate not divisible by 75 truncates) */
    at = (int64_t)from * frame;
    s->remaining = (uint64_t)((int64_t)to - from) * (uint64_t)frame;
    /* Before the track: the previous files' tails, or the disc's first sample. */
    while (at < 0) {
        if (s->track <= XEEN_CD_FIRST_TRACK) {
            s->remaining = s->remaining > (uint64_t)-at ? s->remaining - (uint64_t)-at : 0u;
            at = 0;
            break;
        }
        if (!swap_track(s, s->track - 1u, err, n)) {
            cd_stream_close(s);
            return NULL;
        }
        at += (int64_t)length_of(s->v);
    }
    /* Past the track's end: the next files. */
    while ((uint64_t)at >= length_of(s->v)) {
        at -= (int64_t)length_of(s->v);
        if (s->track >= xeen_cd_last_track(disc)) {
            format_error(err, n, "CD%u track %u: segment starts past the disc's end%s", disc + 1u,
                         track, "");
            cd_stream_close(s);
            return NULL;
        }
        if (!swap_track(s, s->track + 1u, err, n)) {
            cd_stream_close(s);
            return NULL;
        }
    }
    if (at && !stb_vorbis_seek(s->v, (unsigned)at)) {
        format_error(err, n, "CD%u track %u: seek failed%s", disc + 1u, s->track, "");
        cd_stream_close(s);
        return NULL;
    }
    return s;
}
#define CD_READ_CHUNK 4096u /* frames decoded per stb_vorbis call */
static size_t image_read(CdStream *s, int16_t *out, size_t frames, char *err, size_t n);
size_t cd_stream_read(CdStream *s, int16_t *out, size_t frames, char *err, size_t n)
{
    size_t done = 0;
    if (err && n) {
        err[0] = 0;
    }
    if (!s || !out) {
        return 0;
    }
    if (s->sheet) {
        return image_read(s, out, frames, err, n);
    }
    if (!s->remaining && *s->error) {
        if (err && n) {
            snprintf(err, n, "%s", s->error);
        }
        return 0;
    }
    while (done < frames && s->remaining) {
        size_t want = frames - done;
        int got;
        if (want > s->remaining) {
            want = (size_t)s->remaining;
        }
        if (want > CD_READ_CHUNK) {
            want = CD_READ_CHUNK;
        }
        got = stb_vorbis_get_samples_short_interleaved(s->v, 2, out + 2u * done, (int)(want * 2u));
        if (got > 0) {
            done += (size_t)got;
            s->remaining -= (uint64_t)got;
            continue;
        }
        /* The file's end: the disc continues in the next track, or ends. */
        if (s->track >= xeen_cd_last_track(s->disc)) {
            s->remaining = 0;
            break;
        }
        if (!swap_track(s, s->track + 1u, s->error, sizeof s->error)) {
            s->remaining = 0;
            if (!done && err && n) {
                snprintf(err, n, "%s", s->error);
            }
            break;
        }
    }
    return done;
}
unsigned cd_stream_rate(const CdStream *s)
{
    return s ? s->rate : 0u;
}
size_t cd_stream_memory(const CdStream *s)
{
    stb_vorbis_info i;
    if (s && s->sheet) {
        return sizeof *s + (s->bin ? (size_t)BUFSIZ : 0u);
    }
    if (!s || !s->v) {
        return 0;
    }
    i = stb_vorbis_get_info(s->v);
    return (size_t)i.setup_memory_required + (size_t)i.temp_memory_required + sizeof *s;
}
void cd_stream_close(CdStream *s)
{
    if (!s) {
        return;
    }
    if (s->v) {
        stb_vorbis_close(s->v);
    }
    if (s->bin) {
        fclose(s->bin);
    }
    free(s);
}

/* ---------------------------------------------------------------- Phase 398: the CUE/BIN image */
#if defined(_WIN32)
#define bin_seek(f, o) _fseeki64((f), (__int64)(o), SEEK_SET)
#else
#define bin_seek(f, o) fseeko((f), (off_t)(o), SEEK_SET)
#endif
/** Formats an image stream's error message (FMT ...) into ERR when one is given (a checked format, unlike
 * format_error's fixed three arguments). */
static void image_error(char *err, size_t n, const char *fmt, ...)
#if defined(__GNUC__)
        __attribute__((format(printf, 3, 4)))
#endif
        ;
static void image_error(char *err, size_t n, const char *fmt, ...)
{
    va_list ap;
    if (err && n) {
        va_start(ap, fmt);
        if (vsnprintf(err, n, fmt, ap) < 0) {
            err[0] = 0;
        }
        va_end(ap);
    }
}
/** The disc frame (sample) where TRACK's INDEX 01 lies, and where its audio ends (the next track's INDEX 01). */
static uint64_t track_frame(const host_cue_sheet *sheet, unsigned track)
{
    return (uint64_t)sheet->track[track - 1u].start * HOST_CUE_SECTOR_FRAMES;
}
static uint64_t track_end_frame(const host_cue_sheet *sheet, unsigned track)
{
    const host_cue_track *t = &sheet->track[track - 1u];
    return ((uint64_t)t->start + t->length) * HOST_CUE_SECTOR_FRAMES;
}
CdStream *cd_stream_open_image(const host_cue_sheet *sheet, unsigned disc, unsigned track, int32_t from, int32_t to,
                               char *err, size_t n)
{
    CdStream *s;
    unsigned last = xeen_cd_last_track(disc);
    int64_t at;
    uint64_t first, end;
    if (err && n) {
        err[0] = 0;
    }
    if (!sheet) {
        image_error(err, n, "CD%u track %u: no disc image", disc + 1u, track);
        return NULL;
    }
    if (!xeen_cd_track_file(disc, track, (char[16]){0}, 16) || sheet->tracks != last) {
        image_error(err, n, "CD%u has no audio track %u", disc + 1u, track);
        return NULL;
    }
    if (to <= from) {
        image_error(err, n, "CD%u track %u: empty segment", disc + 1u, track);
        return NULL;
    }
    if (!(s = calloc(1, sizeof *s))) {
        image_error(err, n, "CD%u track %u: allocation failed", disc + 1u, track);
        return NULL;
    }
    s->sheet = sheet;
    s->disc = disc;
    s->track = track;
    s->rate = HOST_CUE_SECTOR_FRAMES * 75u; /* 44,100 Hz */
    first = track_frame(sheet, XEEN_CD_FIRST_TRACK);
    end = track_end_frame(sheet, last);
    at = (int64_t)track_frame(sheet, track) + (int64_t)from * HOST_CUE_SECTOR_FRAMES;
    s->remaining = (uint64_t)((int64_t)to - from) * HOST_CUE_SECTOR_FRAMES;
    /* Before the first audio track: from its first sample (the rest of the segment). */
    if (at < (int64_t)first) {
        uint64_t skip = (uint64_t)((int64_t)first - at);
        s->remaining = s->remaining > skip ? s->remaining - skip : 0u;
        at = (int64_t)first;
    }
    if ((uint64_t)at >= end) {
        image_error(err, n, "CD%u track %u: segment starts past the disc's end", disc + 1u, track);
        cd_stream_close(s);
        return NULL;
    }
    s->at = (uint64_t)at;
    if (s->remaining > end - s->at) {
        s->remaining = end - s->at; /* the disc's last audio track ends it */
    }
    return s;
}
/** The track holding disc frame AT (for messages). */
static unsigned track_at(const host_cue_sheet *sheet, uint64_t at)
{
    unsigned t = 1;
    while (t < sheet->tracks && track_frame(sheet, t + 1u) <= at) {
        ++t;
    }
    return t;
}
/** Up to FRAMES stereo frames from the BIN at the stream's position: zeros in a gap, else one read of the stored run
 * (its 16-bit little-endian samples converted in place). 0 with ERR set on a failure. */
static size_t image_chunk(CdStream *s, int16_t *out, size_t frames, char *err, size_t n)
{
    unsigned file;
    uint32_t file_sector, run;
    uint32_t sector = (uint32_t)(s->at / HOST_CUE_SECTOR_FRAMES);
    unsigned offset = (unsigned)(s->at % HOST_CUE_SECTOR_FRAMES);
    uint8_t *bytes = (uint8_t *)out;
    uint64_t room;
    size_t got;
    int stored = host_cue_locate(s->sheet, sector, &file, &file_sector, &run);
    room = (uint64_t)run * HOST_CUE_SECTOR_FRAMES - offset;
    if (!run) {
        return 0; /* past the disc's end (the segment's length was clamped to it) */
    }
    if (frames > room) {
        frames = (size_t)room;
    }
    if (!stored) {
        memset(out, 0, frames * 4u);
        return frames;
    }
    if (!s->bin || s->bin_file != file) {
        char path[HOST_CUE_DIR_MAX + HOST_CUE_NAME_MAX + 1];
        if (s->bin) {
            fclose(s->bin);
        }
        s->bin = host_cue_file_path(s->sheet, file, path, sizeof path) ? fopen(path, "rb") : NULL;
        s->bin_file = file;
        if (!s->bin) {
            image_error(err, n, "CD%u track %u: cannot open the disc image %s", s->disc + 1u,
                         track_at(s->sheet, s->at), s->sheet->file[file].name);
            return 0;
        }
    }
    if (bin_seek(s->bin, (uint64_t)file_sector * HOST_CUE_SECTOR_RAW + (uint64_t)offset * HOST_CUE_FRAME_BYTES) != 0 ||
        (got = fread(bytes, HOST_CUE_FRAME_BYTES, frames, s->bin)) != frames) {
        image_error(err, n, "CD%u track %u: short read in the disc image %s", s->disc + 1u,
                     track_at(s->sheet, s->at), s->sheet->file[file].name);
        return 0;
    }
    for (size_t i = 0; i < 2u * frames; ++i) {
        out[i] = (int16_t)(uint16_t)(bytes[2u * i] | (unsigned)bytes[2u * i + 1u] << 8);
    }
    return frames;
}
static size_t image_read(CdStream *s, int16_t *out, size_t frames, char *err, size_t n)
{
    size_t done = 0;
    if (!s->remaining && *s->error) {
        if (err && n) {
            snprintf(err, n, "%s", s->error);
        }
        return 0;
    }
    while (done < frames && s->remaining) {
        size_t want = frames - done, got;
        if (want > s->remaining) {
            want = (size_t)s->remaining;
        }
        if (want > CD_READ_CHUNK) {
            want = CD_READ_CHUNK;
        }
        got = image_chunk(s, out + 2u * done, want, s->error, sizeof s->error);
        if (!got) {
            s->remaining = 0;
            if (!done && err && n) {
                snprintf(err, n, "%s", s->error);
            }
            break;
        }
        done += got;
        s->at += got;
        s->remaining -= got;
    }
    return done;
}
