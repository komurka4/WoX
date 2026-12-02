#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include "screenshot.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#include <io.h>
#define shot_open(path) _open(path, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE)
#define shot_fdopen _fdopen
#define shot_close _close
#define shot_mkdir(path) _mkdir(path)
#else
#include <unistd.h>
#define shot_open(path) open(path, O_WRONLY | O_CREAT | O_EXCL, 0666)
#define shot_fdopen fdopen
#define shot_close close
#define shot_mkdir(path) mkdir(path, 0777)
#endif

/** Reads UTC wall time independently of the game's clocks, including milliseconds on Windows. */
int xeen_screenshot_timestamp(xeen_screenshot_job *job)
{
#if defined(_WIN32)
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    /* FILETIME: 100 ns ticks since 1601; Unix time starts 11644473600 seconds later. */
    uint64_t ticks = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    const uint64_t epoch = UINT64_C(116444736000000000);
    if (ticks < epoch) {
        return 0;
    }
    ticks -= epoch;
    job->timestamp.tv_sec = (time_t)(ticks / UINT64_C(10000000));
    job->timestamp.tv_nsec = (long)(ticks % UINT64_C(10000000)) * 100L;
    return 1;
#else
    return timespec_get(&job->timestamp, TIME_UTC) == TIME_UTC;
#endif
}

/** Produces a portable filename stem without interpreting the title as a path. */
void xeen_screenshot_title(char out[SHOT_TITLE_BYTES + 1], const char *title, size_t n)
{
    size_t i = 0;
    int meaningful = 0;
    if (title) {
        for (; i < SHOT_TITLE_BYTES && i < n && title[i]; ++i) {
            unsigned char c = (unsigned char)title[i];
            int safe = c > ' ' && c < 127 && !strchr("\\/:*?\"<>|", c);
            out[i] = safe && c != '_' ? (char)c : '-';
            meaningful |= safe && c != '.';
        }
    }
    out[i] = '\0';
    if (!meaningful) {
        strcpy(out, "wox");
    }
}

/** The PNG CRC-32 update (IEEE polynomial), without another runtime dependency. */
static uint32_t png_crc(uint32_t crc, const uint8_t *bytes, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ ((crc & 1u) ? UINT32_C(0xedb88320) : 0);
        }
    }
    return crc;
}

/** Writes a PNG big-endian word. */
static int png_word(FILE *file, uint32_t value)
{
    uint8_t bytes[4] = {(uint8_t)(value >> 24), (uint8_t)(value >> 16),
                         (uint8_t)(value >> 8), (uint8_t)value};
    return fwrite(bytes, 1, sizeof bytes, file) == sizeof bytes;
}

/** Writes a complete chunk, with a CRC covering its type and payload. */
static int png_chunk(FILE *file, const char type[4], const uint8_t *data, size_t n)
{
    uint32_t crc = png_crc(UINT32_MAX, (const uint8_t *)type, 4);
    crc = png_crc(crc, data, n) ^ UINT32_MAX;
    return png_word(file, (uint32_t)n) && fwrite(type, 1, 4, file) == 4 &&
           (!n || fwrite(data, 1, n, file) == n) && png_word(file, crc);
}

/** Encodes one 320x200 indexed PNG; one stored DEFLATE block holds all filtered rows. */
static int screenshot_png(FILE *file, const xeen_screenshot_job *job)
{
    enum { ROW_BYTES = 321, RAW_BYTES = ROW_BYTES * 200, ZLIB_BYTES = RAW_BYTES + 11 };
    static const uint8_t signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    static const uint8_t header[13] = {0, 0, 1, 64, 0, 0, 0, 200, 8, 3, 0, 0, 0};
    uint8_t palette[768], *z = malloc(ZLIB_BYTES);
    uint32_t a = 1, b = 0;
    int ok;
    if (!z) {
        errno = ENOMEM;
        return 0;
    }
    for (size_t i = 0; i < sizeof palette; ++i) {
        palette[i] = (uint8_t)((job->palette[i] & 63u) * 255u / 63u);
    }
    /* RFC 1950 header, then RFC 1951 BFINAL=1/BTYPE=00, LEN and one's complement. */
    z[0] = 0x78; z[1] = 0x01; z[2] = 0x01;
    z[3] = (uint8_t)RAW_BYTES; z[4] = (uint8_t)(RAW_BYTES >> 8);
    z[5] = (uint8_t)(RAW_BYTES ^ 0xffffu); z[6] = (uint8_t)((RAW_BYTES ^ 0xffffu) >> 8);
    for (unsigned y = 0; y < 200; ++y) {
        z[7 + y * ROW_BYTES] = 0; /* PNG filter None */
        memcpy(z + 8 + y * ROW_BYTES, job->pixels + y * 320u, 320);
    }
    for (unsigned i = 0; i < RAW_BYTES; ++i) {
        a = (a + z[7 + i]) % 65521u;
        b = (b + a) % 65521u;
    }
    uint32_t adler = (b << 16) | a;
    for (unsigned i = 0; i < 4; ++i) {
        z[7 + RAW_BYTES + i] = (uint8_t)(adler >> (24 - 8 * i));
    }
    ok = fwrite(signature, 1, sizeof signature, file) == sizeof signature &&
         png_chunk(file, "IHDR", header, sizeof header) &&
         png_chunk(file, "PLTE", palette, sizeof palette) &&
         png_chunk(file, "IDAT", z, ZLIB_BYTES) && png_chunk(file, "IEND", NULL, 0);
    free(z);
    return ok;
}

/** Creates the requested relative directory or rejects an existing non-directory. */
static int screenshot_directory(void)
{
    struct stat st;
    if (shot_mkdir("./screenshot") == 0) {
        return 1;
    }
    if (errno != EEXIST || stat("./screenshot", &st) != 0) {
        return 0;
    }
#if defined(_WIN32)
    int directory = (st.st_mode & _S_IFMT) == _S_IFDIR;
#else
    int directory = S_ISDIR(st.st_mode);
#endif
    if (!directory) {
        errno = ENOTDIR;
        return 0;
    }
    return 1;
}

/** Reserves a new timestamped PNG with exclusive creation, adding a suffix on collisions. */
static int screenshot_open(const xeen_screenshot_job *job, char *path, size_t size)
{
    struct tm local;
    char stamp[32], title[SHOT_TITLE_BYTES + 1];
#if defined(_WIN32)
    if (localtime_s(&local, &job->timestamp.tv_sec) != 0) {
#else
    if (!localtime_r(&job->timestamp.tv_sec, &local)) {
#endif
        errno = EINVAL;
        return -1;
    }
    if (!strftime(stamp, sizeof stamp, "%Y-%m-%d-%H-%M-%S", &local)) {
        errno = EINVAL;
        return -1;
    }
    xeen_screenshot_title(title, job->title, sizeof job->title);
    unsigned millis = (unsigned)(job->timestamp.tv_nsec / 1000000L);
    for (unsigned suffix = 0; suffix < 10000; ++suffix) {
        int n;
        if (suffix) {
            n = snprintf(path, size, "./screenshot/%s-%s-%03u-%03u.png", title, stamp, millis, suffix);
        } else {
            n = snprintf(path, size, "./screenshot/%s-%s-%03u.png", title, stamp, millis);
        }
        if (n < 0 || (size_t)n >= size) {
            errno = ENAMETOOLONG;
            return -1;
        }
        int fd = shot_open(path);
        if (fd >= 0 || errno != EEXIST) {
            return fd;
        }
    }
    errno = EEXIST;
    return -1;
}

/** Reports the filesystem/encoder result without turning a screenshot error into a game error. */
int xeen_screenshot_save(const xeen_screenshot_job *job, char *message, size_t size)
{
    char path[128];
    int fd, error;
    FILE *file;
    if (!screenshot_directory()) {
        snprintf(message, size, "Screenshot failed:\nCannot create ./screenshot:\n%s", strerror(errno));
        return 0;
    }
    fd = screenshot_open(job, path, sizeof path);
    if (fd < 0) {
        snprintf(message, size, "Screenshot failed:\nCannot create PNG:\n%s", strerror(errno));
        return 0;
    }
    file = shot_fdopen(fd, "wb");
    if (!file) {
        error = errno;
        shot_close(fd);
        remove(path);
    } else {
        errno = 0;
        int ok = screenshot_png(file, job);
        error = ok ? 0 : (errno ? errno : EIO);
        if (fclose(file) != 0 && !error) {
            error = errno ? errno : EIO;
        }
        if (error) {
            remove(path);
        }
    }
    if (error) {
        snprintf(message, size, "Screenshot failed:\nCannot save PNG:\n%s", strerror(error));
        return 0;
    }
    snprintf(message, size, "Screenshot saved:\n%s", path);
    return 1;
}

/** Replaces the previous notice; the monotonic host clock controls its four-second lifetime. */
void xeen_screenshot_notice(xeen_screenshot *shot, const char *message, uint64_t now)
{
    snprintf(shot->message, sizeof shot->message, "%s", message);
    shot->notice_until = now > UINT64_MAX - SHOT_NOTICE_NS ? UINT64_MAX : now + SHOT_NOTICE_NS;
    shot->changed = 1;
}

/** Draws a readable upper-right notice with the original font and current palette extremes. */
void xeen_screenshot_draw(const xeen_screenshot *shot, uint8_t pixels[64000],
                           const uint8_t palette[768], uint64_t now)
{
    static const uint16_t bounds[4] = {104, 7, 208, 56};
    unsigned dark = 0, light = 0, min = UINT32_MAX, max = 0;
    if (!shot->font.loaded || !shot->notice_until || now >= shot->notice_until) {
        return;
    }
    for (unsigned i = 0; i < 256; ++i) {
        unsigned brightness = 3u * palette[i * 3u] + 6u * palette[i * 3u + 1] + palette[i * 3u + 2];
        if (brightness < min) { min = brightness; dark = i; }
        if (brightness > max) { max = brightness; light = i; }
    }
    for (unsigned y = 3; y < 67; ++y) {
        memset(pixels + y * 320u + 100, (int)dark, 216);
    }
    xeen_text_cursor cursor;
    xeen_text_cursor_init(&cursor, bounds);
    cursor.colours[0] = (uint8_t)dark;
    cursor.colours[1] = cursor.colours[2] = cursor.colours[3] = (uint8_t)light;
    (void)xeen_text_write(&shot->font, pixels, 64000, bounds, shot->message, &cursor);
}
