/* Phase 398: the host's path helpers shared by wox and setup (src/app/host_paths.h), moved unchanged from
 * host_files.c so the disc-image library links without the game's save services. */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE /* struct dirent's d_type (glibc) */
#include "host_paths.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#else
#include <dirent.h>
#endif
/**
 * Reads the whole file at PATH into a new buffer (owned by the caller) and stores its size in *N;
 * returns NULL on failure.
 */
uint8_t *host_read_file(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    long len;
    uint8_t *b = NULL;
    if (!f) {
        return NULL;
    }
    if (!fseek(f, 0, SEEK_END) && (len = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET)) {
        b = malloc((size_t)len);
        if (b && fread(b, 1, (size_t)len, f) == (size_t)len) {
            *n = (size_t)len;
        } else {
            free(b);
            b = NULL;
        }
    }
    fclose(f);
    return b;
}
/** qsort comparison of two 13-byte file names. */
static int compare_names(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}
/* Stores NAME upper-cased as the next of at most CAP names in OUT (count *N) when it can be a DOS name: shorter than
 * 13 characters and not hidden (a leading '.', which no DOS name has); returns whether it was stored. */
static int store_dos_name(char (*out)[13], unsigned *n, unsigned cap, const char *name)
{
    size_t len = strlen(name);
    if (len >= sizeof out[0] || name[0] == '.' || *n >= cap) {
        return 0;
    }
    for (size_t k = 0; k <= len; ++k) {
        out[*n][k] = (char)toupper((unsigned char)name[k]);
    }
    ++*n;
    return 1;
}
/**
 * Lists the DOS names of DIR's files into OUT: upper case, sorted, each once, at most CAP (entries past CAP are
 * dropped in the directory's enumeration order); returns how many, 0 when DIR cannot be read. A file is what the
 * original's find-first with attribute 0 answers (18E77 -> 13BFA, INT 21h AH=4Eh with CX = 0): not a directory and
 * not hidden or system (Win32 attributes; POSIX: a leading '.'). POSIX decides by the entry's own type (d_type),
 * never by a call on the file: directories, FIFOs, sockets and devices are left out; a symbolic link or an entry of
 * a file system without types stays listed (as before). No entry is opened or stat'ed: the game directory holds
 * XEEN.DAT, which the program never probes (Phase 184). On a case-sensitive file system two spellings of one name
 * are one DOS name. Phase 328: POSIX listed directories and devices, Win32 hidden and system files.
 */
unsigned host_directory_names(const char *dir, char (*out)[13], unsigned cap)
{
    unsigned n = 0, kept = 0;
#ifdef _WIN32
    char pattern[1024];
    struct _finddata_t f;
    intptr_t h;
    int len = snprintf(pattern, sizeof pattern, "%s/*", dir);
    if (len < 0 || (size_t)len >= sizeof pattern || (h = _findfirst(pattern, &f)) == -1) {
        return 0;
    }
    do {
        if (!(f.attrib & (_A_SUBDIR | _A_HIDDEN | _A_SYSTEM))) {
            store_dos_name(out, &n, cap, f.name);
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
            store_dos_name(out, &n, cap, e->d_name);
        }
    }
    closedir(d);
#endif
    qsort(out, n, sizeof out[0], compare_names);
    for (unsigned i = 0; i < n; ++i) {
        if (!kept || strcmp(out[i], out[kept - 1u])) {
            memmove(out[kept++], out[i], sizeof out[0]);
        }
    }
    return kept;
}
/* Writes into PATH (CAP bytes) the host path of DIR's file NAME, a DOS name of up to 12 characters matched against
 * the directory's DOS listing (host_directory_names: upper case, each name once): DIR/NAME upper-cased when that file
 * opens, else DIR/NAME lower-cased (a host file spelt in mixed case therefore never resolves). Returns 1 with PATH
 * written, 0 when NAME is too long or not listed, or PATH cannot be formatted. The listing is a static buffer: not
 * reentrant. */
int host_dos_path(const char *dir, const char *name, char *path, size_t cap)
{
    static char all[512][13];
    char want[13];
    unsigned n, i;
    size_t len = strlen(name);
    FILE *f;
    if (len >= sizeof want) {
        return 0;
    }
    for (i = 0; i <= len; ++i) {
        want[i] = (char)toupper((unsigned char)name[i]);
    }
    n = host_directory_names(dir, all, 512);
    for (i = 0; i < n; ++i) {
        if (!strcmp(all[i], want)) {
            if (snprintf(path, cap, "%s/%s", dir, want) < 0) {
                return 0;
            }
            if ((f = fopen(path, "rb")) != NULL) {
                fclose(f);
                return 1;
            }
            for (size_t k = 0; k <= len; ++k) {
                want[k] = (char)tolower((unsigned char)want[k]);
            }
            return snprintf(path, cap, "%s/%s", dir, want) > 0;
        }
    }
    return 0;
}
