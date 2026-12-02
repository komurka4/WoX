/*
 * Phase 398: the host's path helpers that do not depend on the game (moved from host_files.h unchanged): a whole-file
 * read, the 8.3 directory listing and the host spelling of a DOS name. Shared by wox and setup through the disc-image
 * library (host_iso, host_cue).
 */
#ifndef XEEN_APP_HOST_PATHS_H
#define XEEN_APP_HOST_PATHS_H
#include <stddef.h>
#include <stdint.h>

/* Reads the whole file at PATH into a new buffer (owned by the caller) and stores its size in *N;
 * returns NULL on failure. */
uint8_t *host_read_file(const char *path, size_t *n);
/* Lists the DOS names (upper case, at most 12 characters) of DIR's files (no directory, device or hidden entry; by the
 * entries' own types, no file probed) into OUT, sorted and each once, at most CAP; returns how many (0 when DIR cannot
 * be read). The original's find-first, attribute 0. */
unsigned host_directory_names(const char *dir, char (*out)[13], unsigned cap);
/* The host spelling of DOS name NAME in DIR (upper case, else lower case) into PATH; 0 when DIR has
 * no such file. */
int host_dos_path(const char *dir, const char *name, char *path, size_t cap);
#endif
