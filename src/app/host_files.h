/*
 * The host's DOS file access (the native adapter of the original's INT 21h file services in its one game
 * directory): whole-file reads, the 8.3 directory listing, the host spelling of a DOS name, and the
 * save-file services the game binds (xeen_save_files: list, read, write, remove and the DOS clock).
 */
#ifndef XEEN_APP_HOST_FILES_H
#define XEEN_APP_HOST_FILES_H
#include "xeen/main_menu.h"
#include <stddef.h>
#include <stdint.h>
#include "host_paths.h" /* Phase 398: host_read_file, host_directory_names, host_dos_path */

/* The original's DOS file access in the game directory: the game data
 * directory (--data-dir, wox.cfg [files] data_dir; Phase 270), read-only, overlaid copy-on-write by an optional writable
 * --save-dir (its files shadow the resources' ones; new files are created
 * there, never in the resources). Names upper case, ascending. The DOS
 * clock: headless runs use --dos-date and the --rng-time clock. */
typedef struct {
    const char *dir, *save_dir;
    int deterministic;
    xeen_dos_clock clock;
    int trace;
    /* Phase 287: XEEN.CFG's directory ([files] xeen_cfg_dir): the game's reads and writes of XEEN.CFG through
     * these services go there only; NULL: XEEN.CFG is a file of the overlay like the slots (a headless developer run). */
    const char *cfg_dir;
    /* Mod Phase 013 (owner decision Q5): a mod session's save files (the slot and CUR names, xeen_mod_slot_name) live
     * only in SAVE_DIR, the mod-only save folder: never listed, read or shadowed from the data directory (which may
     * still hold the floppy installation's saves). 0 in every CD and floppy run: the overlay as before. */
    int mod_saves;
} save_directory;

/* The save-file read service (U a save_directory): NAME from the save directory when it has it, else
 * from the resource directory. */
uint8_t *host_save_read(void *u, const char *name, size_t *size);
/* The DOS clock service (U a save_directory): its fixed clock when deterministic, else the host's
 * local date and time; returns 0 when the local time is unavailable. */
int host_save_clock(void *u, xeen_dos_clock *c);
/* The save-file services of directory D (borrowed while the game holds them). */
xeen_save_files host_save_services(save_directory *d);
#endif
