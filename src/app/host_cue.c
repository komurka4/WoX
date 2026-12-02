/* Phase 398: CUE/BIN disc images (src/app/host_cue.h). */
#if !defined(_WIN32)
#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE /* struct dirent's d_type (glibc) */
#endif
#include "host_cue.h"
#include "host_iso.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <io.h>
#define cue_seek_end(f) _fseeki64((f), 0, SEEK_END)
#define cue_tell(f)     ((int64_t)_ftelli64(f))
#else
#include <dirent.h>
#include <sys/types.h>
#define cue_seek_end(f) fseeko((f), 0, SEEK_END)
#define cue_tell(f)     ((int64_t)ftello(f))
#endif

#define MSF_SECONDS 60u
#define MSF_FRAMES  75u /* CD frames (sectors) per second */
#define COOKED_SECTOR 2048u
/* The game's two discs (xeen_cd_side 0, 1): their volume labels and track counts (xeen_cd_last_track). */
static const char *const disc_labels[2] = {"NEW_WORLD_1_WORLD_OF_XEEN", "NEW_WORLD_2_WORLD_OF_XEEN"};
static const unsigned disc_tracks[2] = {31u, 30u};
static const char *const game_archives[3] = {"XEEN.CC", "DARK.CC", "INTRO.CC"};

/* ---------------------------------------------------------------- names and files */
/** Whether A and B are equal ignoring ASCII case. */
static int same_name(const char *a, const char *b)
{
    for (; *a && *b; ++a, ++b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
    }
    return !*a && !*b;
}
/** The UTF-8 sequence length at P (2..4), or 0 when P starts no valid multi-byte sequence. */
static size_t utf8_length(const unsigned char *p)
{
    size_t len = p[0] >= 0xf0u && p[0] <= 0xf4u ? 4u : p[0] >= 0xe0u ? 3u : p[0] >= 0xc2u && p[0] < 0xe0u ? 2u : 0u;
    for (size_t k = 1; k < len; ++k) {
        if ((p[k] & 0xc0u) != 0x80u) {
            return 0;
        }
    }
    return len;
}
/** Makes a reason safe for a log line or a window's label: control bytes and invalid UTF-8 (a CUE's own text is
 * untrusted) become '?'. */
static void clean_text(char *s)
{
    unsigned char *p = (unsigned char *)s;
    while (*p) {
        size_t len = *p >= 0x80u ? utf8_length(p) : 1u;
        if (!len || *p < 0x20u || *p == 0x7fu) {
            *p++ = '?';
        } else {
            p += len;
        }
    }
}

/** Whether NAME ends in ".cue" (any case) and has a stem. */
static int is_cue_name(const char *name)
{
    size_t len = strlen(name);
    return len > 4u && same_name(name + len - 4u, ".cue");
}
/** Whether NAME is a bare file name (no directory part). */
static int bare_name(const char *name)
{
    return *name && !strchr(name, '/') && !strchr(name, '\\') && strcmp(name, ".") && strcmp(name, "..");
}
/** Calls VISIT(NAME, CONTEXT) for each regular file (or link) of DIR; 0 when DIR cannot be read. */
static int each_file(const char *dir, void (*visit)(const char *, void *), void *context)
{
#if defined(_WIN32)
    char pattern[HOST_CUE_DIR_MAX + 4];
    struct _finddata_t f;
    intptr_t h;
    int len = snprintf(pattern, sizeof pattern, "%s/*", dir);
    if (len < 0 || (size_t)len >= sizeof pattern || (h = _findfirst(pattern, &f)) == -1) {
        return 0;
    }
    do {
        if (!(f.attrib & _A_SUBDIR)) {
            visit(f.name, context);
        }
    } while (!_findnext(h, &f));
    _findclose(h);
#else
    DIR *d = opendir(dir);
    struct dirent *e;
    if (!d) {
        return 0;
    }
    while ((e = readdir(d)) != NULL) {
        if (e->d_type == DT_REG || e->d_type == DT_LNK || e->d_type == DT_UNKNOWN) {
            visit(e->d_name, context);
        }
    }
    closedir(d);
#endif
    return 1;
}

/* A case-insensitive lookup of one name: its matches' count and the first's spelling. */
typedef struct {
    const char *want;
    unsigned found;
    char name[HOST_CUE_NAME_MAX];
} name_lookup;
static void match_name(const char *name, void *u)
{
    name_lookup *l = u;
    if (same_name(name, l->want) && strlen(name) < sizeof l->name) {
        if (!l->found++) {
            snprintf(l->name, sizeof l->name, "%s", name);
        }
    }
}
/** The length of file PATH in bytes, or -1. */
static int64_t file_size(const char *path)
{
    FILE *f = fopen(path, "rb");
    int64_t size = -1;
    if (f) {
        if (!cue_seek_end(f)) {
            size = cue_tell(f);
        }
        fclose(f);
    }
    return size;
}
/** Finds WANT beside the CUE in DIR (as spelt, else ignoring case) into OUT. 1, or 0 with the reason. */
static int resolve_file(const char *dir, const char *want, char *out, size_t out_size, char *why, size_t n)
{
    char path[HOST_CUE_DIR_MAX + HOST_CUE_NAME_MAX + 1];
    name_lookup l = {want, 0, ""};
    if (!bare_name(want)) {
        snprintf(why, n, "FILE \"%s\" is not a file beside the CUE (directories are not supported)", want);
        return 0;
    }
    if (snprintf(path, sizeof path, "%s/%s", dir, want) < (int)sizeof path && file_size(path) >= 0) {
        snprintf(out, out_size, "%s", want);
        return 1;
    }
    each_file(dir, match_name, &l);
    if (l.found > 1u) {
        snprintf(why, n, "FILE \"%s\" matches %u files that differ only in case", want, l.found);
        return 0;
    }
    if (!l.found) {
        snprintf(why, n, "the BIN \"%s\" is missing", want);
        return 0;
    }
    snprintf(out, out_size, "%s", l.name);
    return 1;
}

int host_cue_file_path(const host_cue_sheet *s, unsigned file, char *out, size_t n)
{
    int k;
    if (file >= s->files) {
        return 0;
    }
    k = snprintf(out, n, "%s/%s", s->dir, s->file[file].name);
    return k > 0 && (size_t)k < n;
}

/* ---------------------------------------------------------------- the parser */
/* A track as declared, before the disc layout. */
typedef struct {
    unsigned file, sector;
    int audio, has0, has1;
    uint32_t index0, index1, pregap, postgap;
} cue_entry;
typedef struct {
    host_cue_sheet *s;
    cue_entry entry[HOST_CUE_MAX_TRACKS];
    unsigned line;
    char *why;
    size_t n;
} cue_parse;

/** Records the reason "line L: " and the message (FMT ...); returns 0. */
static int line_fail(cue_parse *p, const char *fmt, ...)
#if defined(__GNUC__)
        __attribute__((format(printf, 2, 3)))
#endif
        ;
static int line_fail(cue_parse *p, const char *fmt, ...)
{
    char text[300];
    va_list ap;
    va_start(ap, fmt);
    if (vsnprintf(text, sizeof text, fmt, ap) < 0) {
        text[0] = 0;
    }
    va_end(ap);
    snprintf(p->why, p->n, "line %u: %s", p->line, text);
    return 0;
}
/** The next whitespace-separated token of *AT into OUT (CAP bytes); 0 when none or too long. */
static int next_token(char **at, char *out, size_t cap)
{
    char *s = *at;
    size_t k = 0;
    while (*s == ' ' || *s == '\t') {
        ++s;
    }
    while (*s && *s != ' ' && *s != '\t') {
        if (k + 1u >= cap) {
            return 0;
        }
        out[k++] = *s++;
    }
    out[k] = 0;
    *at = s;
    return k != 0;
}
/** Whether only blanks remain at AT. */
static int line_done(const char *at)
{
    while (*at == ' ' || *at == '\t') {
        ++at;
    }
    return !*at;
}
/** Parses "mm:ss:ff" (seconds below 60, frames below 75) into *SECTORS. */
static int parse_msf(const char *t, uint32_t *sectors)
{
    unsigned v[3] = {0, 0, 0};
    for (unsigned part = 0; part < 3u; ++part) {
        unsigned digits = 0;
        while (isdigit((unsigned char)*t)) {
            if (++digits > 3u) {
                return 0;
            }
            v[part] = v[part] * 10u + (unsigned)(*t++ - '0');
        }
        if (!digits || (part < 2u ? *t++ != ':' : *t != 0)) {
            return 0;
        }
    }
    if (v[1] >= MSF_SECONDS || v[2] >= MSF_FRAMES) {
        return 0;
    }
    *sectors = (v[0] * MSF_SECONDS + v[1]) * MSF_FRAMES + v[2];
    return 1;
}
/** FILE "name" BINARY (or an unquoted name). */
static int parse_file(cue_parse *p, char *at)
{
    host_cue_sheet *s = p->s;
    char name[HOST_CUE_NAME_MAX], type[32];
    size_t k = 0;
    while (*at == ' ' || *at == '\t') {
        ++at;
    }
    if (*at == '"') {
        for (++at; *at && *at != '"'; ++at) {
            if (k + 1u >= sizeof name) {
                return line_fail(p, "FILE name too long");
            }
            name[k++] = *at;
        }
        if (*at++ != '"') {
            return line_fail(p, "FILE name without its closing quote");
        }
        name[k] = 0;
    } else if (!next_token(&at, name, sizeof name)) {
        return line_fail(p, "malformed FILE line");
    }
    if (!*name || !next_token(&at, type, sizeof type) || !line_done(at)) {
        return line_fail(p, "malformed FILE line");
    }
    if (!same_name(type, "BINARY")) {
        return line_fail(p, "FILE type %s (only BINARY is supported)", type);
    }
    if (s->files >= HOST_CUE_MAX_FILES) {
        return line_fail(p, "more than 99 FILE lines");
    }
    if (s->files && (!s->tracks || p->entry[s->tracks - 1u].file != s->files - 1u)) {
        return line_fail(p, "the previous FILE has no TRACK");
    }
    snprintf(s->file[s->files].name, sizeof s->file[0].name, "%s", name);
    s->file[s->files].sector = 0;
    ++s->files;
    return 1;
}
/** TRACK nn MODE1/2352 | MODE1/2048 | AUDIO. */
static int parse_track(cue_parse *p, char *at)
{
    host_cue_sheet *s = p->s;
    char number[8], mode[32];
    cue_entry *e;
    unsigned sector, nn = 0;
    int audio;
    if (!next_token(&at, number, sizeof number) || !next_token(&at, mode, sizeof mode) || !line_done(at)) {
        return line_fail(p, "malformed TRACK line");
    }
    for (const char *c = number; *c; ++c) {
        if (!isdigit((unsigned char)*c) || nn > 99u) {
            return line_fail(p, "malformed track number %s", number);
        }
        nn = nn * 10u + (unsigned)(*c - '0');
    }
    if (!s->files) {
        return line_fail(p, "TRACK before any FILE");
    }
    if (nn != s->tracks + 1u || nn > HOST_CUE_MAX_TRACKS) {
        return line_fail(p, "track numbers out of order (TRACK %s)", number);
    }
    if (same_name(mode, "AUDIO")) {
        audio = 1, sector = HOST_CUE_SECTOR_RAW;
    } else if (same_name(mode, "MODE1/2352")) {
        audio = 0, sector = HOST_CUE_SECTOR_RAW;
    } else if (same_name(mode, "MODE1/2048")) {
        audio = 0, sector = COOKED_SECTOR;
    } else {
        return line_fail(p, "track mode %s (only MODE1/2352, MODE1/2048 and AUDIO are supported)", mode);
    }
    if (s->file[s->files - 1u].sector && s->file[s->files - 1u].sector != sector) {
        return line_fail(p, "tracks of different sector sizes in one FILE");
    }
    s->file[s->files - 1u].sector = sector;
    e = &p->entry[s->tracks];
    memset(e, 0, sizeof *e);
    e->file = s->files - 1u;
    e->sector = sector;
    e->audio = audio;
    ++s->tracks;
    return 1;
}
/** INDEX nn mm:ss:ff, PREGAP mm:ss:ff and POSTGAP mm:ss:ff of the current track. */
static int parse_time(cue_parse *p, const char *keyword, char *at)
{
    cue_entry *e = p->s->tracks ? &p->entry[p->s->tracks - 1u] : NULL;
    char number[8], time[16];
    uint32_t sectors;
    int index = !strcmp(keyword, "INDEX");
    if ((index && !next_token(&at, number, sizeof number)) || !next_token(&at, time, sizeof time) || !line_done(at)) {
        return line_fail(p, "malformed %s line", keyword);
    }
    if (!parse_msf(time, &sectors)) {
        return line_fail(p, "malformed time %s", time);
    }
    if (!e || (e->file != p->s->files - 1u)) {
        return line_fail(p, "%s outside a TRACK of the current FILE", keyword);
    }
    if (!index) {
        if (!strcmp(keyword, "PREGAP")) {
            if (e->has0 || e->has1) {
                return line_fail(p, "PREGAP after an INDEX");
            }
            e->pregap = sectors;
        } else {
            if (!e->has1) {
                return line_fail(p, "POSTGAP before INDEX 01");
            }
            e->postgap = sectors;
        }
        return 1;
    }
    if (strlen(number) > 2u || !isdigit((unsigned char)number[0]) ||
        (number[1] && !isdigit((unsigned char)number[1]))) {
        return line_fail(p, "malformed index number %s", number);
    }
    switch (atoi(number)) {
        case 0:
            if (e->has0 || e->has1) {
                return line_fail(p, "INDEX 00 repeated or after INDEX 01");
            }
            e->has0 = 1, e->index0 = sectors;
            return 1;
        case 1:
            if (e->has1 || (e->has0 && sectors < e->index0)) {
                return line_fail(p, "INDEX 01 repeated or before INDEX 00");
            }
            e->has1 = 1, e->index1 = sectors;
            return 1;
        default: /* INDEX 02..99: subdivisions of the track; positions are unaffected */
            if (!e->has1 || sectors < e->index1) {
                return line_fail(p, "INDEX %s before INDEX 01", number);
            }
            return 1;
    }
}
/** One CUE line (blank lines skipped). */
static int parse_line(cue_parse *p, char *line)
{
    static const char *const ignored[] = {"REM", "CATALOG", "PERFORMER", "TITLE", "SONGWRITER", "FLAGS", "ISRC"};
    char keyword[16], *at = line;
    if (line_done(line)) {
        return 1;
    }
    if (!next_token(&at, keyword, sizeof keyword)) {
        return line_fail(p, "unknown keyword");
    }
    for (char *c = keyword; *c; ++c) {
        *c = (char)toupper((unsigned char)*c);
    }
    for (size_t i = 0; i < sizeof ignored / sizeof ignored[0]; ++i) {
        if (!strcmp(keyword, ignored[i])) {
            return 1;
        }
    }
    if (!strcmp(keyword, "FILE")) {
        return parse_file(p, at);
    }
    if (!strcmp(keyword, "TRACK")) {
        return parse_track(p, at);
    }
    if (!strcmp(keyword, "INDEX") || !strcmp(keyword, "PREGAP") || !strcmp(keyword, "POSTGAP")) {
        return parse_time(p, keyword, at);
    }
    return line_fail(p, "unknown keyword %s", keyword);
}
/** Reads the CUE at PATH (at most HOST_CUE_MAX_BYTES) and parses each line. */
static int parse_text(cue_parse *p, const char *path)
{
    FILE *f = fopen(path, "rb");
    char *text, *at;
    size_t size;
    int ok = 1;
    if (!f) {
        snprintf(p->why, p->n, "cannot open it");
        return 0;
    }
    text = malloc(HOST_CUE_MAX_BYTES + 1u);
    size = text ? fread(text, 1, HOST_CUE_MAX_BYTES + 1u, f) : 0;
    fclose(f);
    if (!text || size > HOST_CUE_MAX_BYTES) {
        snprintf(p->why, p->n, text ? "larger than %u bytes" : "out of memory", HOST_CUE_MAX_BYTES);
        free(text);
        return 0;
    }
    text[size] = 0;
    at = text;
    if (size >= 3u && (unsigned char)at[0] == 0xefu && (unsigned char)at[1] == 0xbbu && (unsigned char)at[2] == 0xbfu) {
        at += 3; /* a UTF-8 byte order mark */
    }
    while (ok && *at) {
        char *end = at + strcspn(at, "\r\n");
        char keep = *end;
        ++p->line;
        if ((size_t)(end - at) >= HOST_CUE_LINE_MAX) {
            ok = line_fail(p, "longer than 1023 characters");
            break;
        }
        if (memchr(at, 0, (size_t)(end - at))) {
            ok = line_fail(p, "a NUL byte");
            break;
        }
        *end = 0;
        ok = parse_line(p, at);
        *end = keep;
        at = end + (keep == '\r' && end[1] == '\n' ? 2 : keep ? 1 : 0);
    }
    free(text);
    return ok;
}

/* ---------------------------------------------------------------- the disc layout */
/** Appends the stored run of COUNT sectors of FILE from FILE_SECTOR at disc sector *DISC (advanced). */
static int add_extent(host_cue_sheet *s, unsigned file, uint32_t file_sector, uint32_t count, uint64_t *disc)
{
    if (count) {
        if (s->extents >= HOST_CUE_MAX_EXTENTS) {
            return 0;
        }
        s->extent[s->extents++] = (host_cue_extent){(uint32_t)*disc, count, file_sector, file};
        *disc += count;
    }
    return 1;
}
/** Each BIN found beside the CUE, sized and checked against its sector size. */
static int size_files(cue_parse *p)
{
    host_cue_sheet *s = p->s;
    for (unsigned i = 0; i < s->files; ++i) {
        char name[HOST_CUE_NAME_MAX], path[HOST_CUE_DIR_MAX + HOST_CUE_NAME_MAX + 1];
        int64_t size;
        if (!resolve_file(s->dir, s->file[i].name, name, sizeof name, p->why, p->n)) {
            return 0;
        }
        snprintf(s->file[i].name, sizeof s->file[i].name, "%s", name);
        if (!host_cue_file_path(s, i, path, sizeof path) || (size = file_size(path)) < 0) {
            snprintf(p->why, p->n, "the BIN \"%s\" cannot be read", name);
            return 0;
        }
        if ((uint64_t)size % s->file[i].sector || (uint64_t)size / s->file[i].sector > UINT32_MAX / 2u) {
            snprintf(p->why, p->n, "the BIN \"%s\" (%llu bytes) is not a whole number of %u-byte sectors", name,
                     (unsigned long long)size, s->file[i].sector);
            return 0;
        }
        s->file[i].sectors = (uint32_t)((uint64_t)size / s->file[i].sector);
    }
    return 1;
}
/** The tracks' disc positions and the stored runs (see host_cue.h): files in order, gaps between them unstored. */
static int lay_out(cue_parse *p)
{
    host_cue_sheet *s = p->s;
    uint64_t disc = 0;
    unsigned t = 0;
    for (unsigned k = 0; k < s->tracks; ++k) { /* each INDEX 01 present and inside its file, before any position */
        if (!p->entry[k].has1) {
            snprintf(p->why, p->n, "track %u has no INDEX 01", k + 1u);
            return 0;
        }
        if (p->entry[k].index1 >= s->file[p->entry[k].file].sectors) {
            snprintf(p->why, p->n, "track %u: INDEX 01 past the end of its file %s", k + 1u,
                     s->file[p->entry[k].file].name);
            return 0;
        }
    }
    for (unsigned f = 0; f < s->files; ++f) {
        uint32_t pos = 0, end; /* the file's sectors placed so far; this track's stored end */
        for (; t < s->tracks && p->entry[t].file == f; ++t) {
            const cue_entry *e = &p->entry[t];
            uint32_t first = e->has0 ? e->index0 : e->index1;
            if (first < pos) {
                snprintf(p->why, p->n, "track %u: its INDEX lies before the previous track's", t + 1u);
                return 0;
            }
            /* the file's sectors up to this track's first index: the previous track's */
            if (!add_extent(s, f, pos, first - pos, &disc)) {
                break;
            }
            pos = first;
            disc += (t ? p->entry[t - 1u].postgap : 0u) + e->pregap;
            s->track[t].number = t + 1u;
            s->track[t].audio = e->audio;
            s->track[t].file = f;
            s->track[t].file_sector = e->index1;
            s->track[t].start = (uint32_t)(disc + (e->index1 - first));
            /* stored up to the next track's first index in this file, else the file's end */
            end = s->file[f].sectors;
            if (t + 1u < s->tracks && p->entry[t + 1u].file == f) {
                end = p->entry[t + 1u].has0 ? p->entry[t + 1u].index0 : p->entry[t + 1u].index1;
                if (end < e->index1) {
                    snprintf(p->why, p->n, "track %u: its INDEX lies before the previous track's", t + 2u);
                    return 0;
                }
            }
            s->track[t].stored = end - e->index1;
        }
        if (!add_extent(s, f, pos, s->file[f].sectors - pos, &disc) || disc > UINT32_MAX / 2u) {
            snprintf(p->why, p->n, "too many runs or sectors");
            return 0;
        }
    }
    disc += s->tracks ? p->entry[s->tracks - 1u].postgap : 0u;
    s->disc_sectors = (uint32_t)disc;
    for (t = 0; t < s->tracks; ++t) {
        s->track[t].length = (t + 1u < s->tracks ? s->track[t + 1u].start : s->disc_sectors) - s->track[t].start;
    }
    return 1;
}

int host_cue_parse(const char *dir, const char *cue_name, host_cue_sheet *sheet, char *why, size_t n)
{
    cue_parse *p = calloc(1, sizeof *p);
    char path[HOST_CUE_DIR_MAX + HOST_CUE_NAME_MAX + 1];
    int ok;
    memset(sheet, 0, sizeof *sheet);
    if (!p) {
        snprintf(why, n, "out of memory");
        return 0;
    }
    p->s = sheet;
    p->why = why;
    p->n = n;
    if (strlen(dir) >= sizeof sheet->dir || strlen(cue_name) >= sizeof sheet->cue) {
        snprintf(why, n, "path too long");
        free(p);
        return 0;
    }
    snprintf(sheet->dir, sizeof sheet->dir, "%s", dir);
    snprintf(sheet->cue, sizeof sheet->cue, "%s", cue_name);
    snprintf(path, sizeof path, "%s/%s", dir, cue_name);
    ok = parse_text(p, path);
    if (ok && (!sheet->tracks || p->entry[sheet->tracks - 1u].file != sheet->files - 1u)) {
        ok = 0;
        snprintf(why, n, sheet->tracks ? "the last FILE has no TRACK" : "no TRACK");
    }
    ok = ok && size_files(p) && lay_out(p);
    free(p);
    if (!ok && n) {
        clean_text(why);
    }
    return ok;
}

int host_cue_locate(const host_cue_sheet *s, uint32_t sector, unsigned *file, uint32_t *file_sector, uint32_t *run)
{
    uint32_t next = s->disc_sectors;
    for (unsigned i = 0; i < s->extents; ++i) {
        const host_cue_extent *x = &s->extent[i];
        if (sector >= x->disc && sector - x->disc < x->count) {
            *file = x->file;
            *file_sector = x->file_sector + (sector - x->disc);
            *run = x->count - (sector - x->disc);
            return 1;
        }
        if (x->disc > sector && x->disc < next) {
            next = x->disc;
        }
    }
    *run = sector < next ? next - sector : 0u;
    return 0;
}

/* ---------------------------------------------------------------- one disc */
static int disc_check(const char *dir, const char *cue_name, host_cue_disc *d, char *why, size_t n);
/** The data track's ISO checks: its volume label names one of the two discs (DISC's side and label set) and its
 * /GAME directory holds the three archives (a name check). */
static int check_data_track(host_cue_disc *d, char *why, size_t n)
{
    const host_cue_sheet *s = &d->sheet;
    const host_cue_track *t = &s->track[0];
    char path[HOST_CUE_DIR_MAX + HOST_CUE_NAME_MAX + 1], iso_why[300];
    host_iso iso;
    host_iso_file files[3];
    int ok;
    if (!host_cue_file_path(s, t->file, path, sizeof path) ||
        !host_iso_open_track(&iso, path, (uint64_t)t->file_sector * s->file[t->file].sector, s->file[t->file].sector,
                             t->stored, iso_why, sizeof iso_why)) {
        snprintf(why, n, "the data track: %s", iso_why);
        return 0;
    }
    snprintf(d->label, sizeof d->label, "%s", iso.label);
    for (d->side = 0; d->side < 2u && strcmp(iso.label, disc_labels[d->side]); ++d->side) {
    }
    if (d->side >= 2u) {
        snprintf(why, n, "the volume label is %s, expected %s or %s", *iso.label ? iso.label : "empty", disc_labels[0],
                 disc_labels[1]);
        host_iso_close(&iso);
        return 0;
    }
    ok = host_iso_find_game(&iso, game_archives, 3u, files, iso_why, sizeof iso_why);
    host_iso_close(&iso);
    if (!ok) {
        snprintf(why, n, "%s", iso_why);
    }
    return ok;
}

int host_cue_disc_check(const char *dir, const char *cue_name, host_cue_disc *d, char *why, size_t n)
{
    int ok = disc_check(dir, cue_name, d, why, n);
    if (!ok && n) {
        clean_text(why);
    }
    return ok;
}

static int disc_check(const char *dir, const char *cue_name, host_cue_disc *d, char *why, size_t n)
{
    const host_cue_sheet *s = &d->sheet;
    memset(d, 0, sizeof *d);
    if (!host_cue_parse(dir, cue_name, &d->sheet, why, n)) {
        return 0;
    }
    if (s->track[0].audio) {
        snprintf(why, n, "track 1 is not a MODE1 data track");
        return 0;
    }
    if (!check_data_track(d, why, n)) {
        return 0;
    }
    if (s->tracks != disc_tracks[d->side]) {
        snprintf(why, n, "%u tracks (CD%u has %u)", s->tracks, d->side + 1u, disc_tracks[d->side]);
        return 0;
    }
    for (unsigned t = 1; t < s->tracks; ++t) {
        if (!s->track[t].audio) {
            snprintf(why, n, "track %u is not AUDIO (only track 1 holds data)", t + 1u);
            return 0;
        }
        if (!s->track[t].stored) {
            snprintf(why, n, "track %u has no sector in its file", t + 1u);
            return 0;
        }
    }
    return 1;
}

/* ---------------------------------------------------------------- the set */
typedef struct {
    char name[HOST_CUE_MAX_CANDIDATES][HOST_CUE_NAME_MAX];
    unsigned count, seen;
} cue_list;
static void collect_cue(const char *name, void *u)
{
    cue_list *l = u;
    if (is_cue_name(name) && strlen(name) < HOST_CUE_NAME_MAX) {
        if (l->count < HOST_CUE_MAX_CANDIDATES) {
            snprintf(l->name[l->count++], HOST_CUE_NAME_MAX, "%s", name);
        }
        ++l->seen;
    }
}
static int compare_cue(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}
/** Appends ITEM to the list in OUT (CAP bytes), "; " between items; cut short when full. */
static void append_item(char *out, size_t cap, const char *item)
{
    size_t len = strlen(out);
    if (len + 1u < cap) {
        snprintf(out + len, cap - len, len ? "; %s" : "%s", item);
    }
}

int host_cue_set_detect(const char *dir, host_cue_set *set)
{
    cue_list *l = calloc(1, sizeof *l);
    host_cue_disc *d = malloc(sizeof *d);
    char notes[HOST_CUE_REASON_MAX] = "";
    unsigned valid[2] = {0, 0};
    memset(set, 0, sizeof *set);
    if (!l || !d) {
        free(l);
        free(d);
        return 0;
    }
    each_file(dir, collect_cue, l);
    set->cues = l->seen;
    if (l->seen > HOST_CUE_MAX_CANDIDATES) {
        snprintf(set->reason, sizeof set->reason, "more than %u CUE files in the folder", HOST_CUE_MAX_CANDIDATES);
    }
    qsort(l->name, l->count, sizeof l->name[0], compare_cue);
    for (unsigned i = 0; i < l->count && l->seen <= HOST_CUE_MAX_CANDIDATES; ++i) {
        char why[400], line[HOST_CUE_NAME_MAX + 420];
        if (host_cue_disc_check(dir, l->name[i], d, why, sizeof why)) {
            if (!valid[d->side]++) {
                set->disc[d->side] = *d;
            }
            snprintf(line, sizeof line, "%s: CD%u", l->name[i], d->side + 1u);
            append_item(set->reason, sizeof set->reason, line);
        } else {
            snprintf(line, sizeof line, "%s: %s", l->name[i], why);
            append_item(set->reason, sizeof set->reason, line);
            append_item(notes, sizeof notes, line);
        }
    }
    free(l);
    free(d);
    if (set->cues <= HOST_CUE_MAX_CANDIDATES) {
        for (unsigned k = 0; k < 2u; ++k) {
            if (valid[k] != 1u) {
                char t[64];
                if (valid[k]) {
                    snprintf(t, sizeof t, "%u valid CD%u discs", valid[k], k + 1u);
                } else {
                    snprintf(t, sizeof t, "no valid CD%u", k + 1u);
                }
                append_item(set->reason, sizeof set->reason, t);
            }
        }
        set->valid = valid[0] == 1u && valid[1] == 1u;
    }
    if (set->valid) {
        snprintf(set->reason, sizeof set->reason, "%s", notes); /* the ignored, invalid extra CUEs */
    }
    clean_text(set->reason);
    if (!set->valid) {
        memset(set->disc, 0, sizeof set->disc);
    }
    return set->valid;
}
