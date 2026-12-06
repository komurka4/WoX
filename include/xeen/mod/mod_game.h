#ifndef XEEN_MOD_MOD_GAME_H
#define XEEN_MOD_MOD_GAME_H
/*
 * Mod Phase 004 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the DEVELOPER GAME (src/mod/mod_game.c,
 * library xeen_mod_developer). DEVELOPER/TEST PATH ONLY: tests and developer probes link it; wox does not and no wox switch
 * reaches it (Mod Phase 013: a thin wrapper over xeen/mod/mod_session.h, which wox's mod session uses). For src/mod/ and tests only (tests/test_mod_phase001.py's census).
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/game.h"
#include "xeen/mod/mod_overlay.h"
#include "xeen/mod/mod_session.h"

/* The developer game's files (borrowed: they must outlive the game): the mod's own slot files (the cloud and dark
 * .SAV, e.g. Mod Phase 003's new-game files in local evidence) and the mod's archives. */
typedef struct {
    const uint8_t *cloud_save, *dark_save, *xeen_cc, *dark_cc;
    size_t cloud_save_size, dark_save_size, xeen_cc_size, dark_cc_size;
} xeen_mod_game_files;

/* Mod Phase 013: xeen_mod_overlay_apply_spans moved to xeen/mod/mod_session.h (the session's construction). */
/* A native game in mod mode from DIR/XEEN.DAT (the verified mod image) and F: the archives must be the mod's, the
 * rules and the profile hold in the image, the game is created as the floppy edition from the slot files, the
 * overlay is installed on its live DS before any command (xeen_game_install_mod_data), then the data view and the
 * mode. DEV holds the profile, the overlay and the view (xeen_mod_developer_free AFTER xeen_game_destroy). The game,
 * or NULL with WHY (DEV then holds nothing to free). */
xeen_game *xeen_mod_developer_game(const char *dir, const xeen_mod_game_files *f, xeen_mod_developer *dev, char *why,
                                   size_t why_size);
#endif
