/*
 * Mod Phase 004 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the DEVELOPER GAME, a native game
 * session in mod mode for tests and developer tools only (header xeen/mod/mod_game.h). It lives in its own library
 * (xeen_mod_developer) that only tests and developer probes link: wox never contains it and no wox switch reaches it.
 *
 * The game: the mod's archives (checked by their initial-state templates, xeen_mod_detect_archives), the mod's own
 * slot files (the caller's: Mod Phase 003's new-game files, local evidence), the floppy edition profile
 * (xeen_game_create_saved_edition with XEEN_EDITION_FLOPPY: the mod profile, Mod Phase 002), then, before the
 * session's first command, the mod data overlay on the live DS by a span-level preimage check, the data view and the
 * mode. Mod Phase 013: a thin wrapper over the mod session's construction (xeen/mod/mod_session.h: open, adopt), which
 * wox's mod session uses too; no second session builder.
 */
#include "xeen/mod/mod_game.h"
#include "xeen/mod/mod.h"
#include "xeen/mod/mod_session.h"
#include <stdio.h>
#include <string.h>

static int game_fail(char *why, size_t n, const char *what)
{
    if (why && n) {
        (void)snprintf(why, n, "mod developer game: %s", what);
    }
    return 0;
}

xeen_game *xeen_mod_developer_game(const char *dir, const xeen_mod_game_files *f, xeen_mod_developer *dev, char *why,
                                   size_t why_size)
{
    xeen_game *g;
    if (!dir || !f || !dev) {
        game_fail(why, why_size, "bad arguments");
        return NULL;
    }
    memset(dev, 0, sizeof *dev);
    if (xeen_mod_detect_archives(f->xeen_cc, f->xeen_cc_size, f->dark_cc, f->dark_cc_size, NULL, 0, why, why_size) !=
        XEEN_MOD_ARCHIVES_MOD) {
        game_fail(why, why_size, "the archives are not the mod's XEEN.CC and DARK.CC");
        return NULL;
    }
    if (!xeen_mod_session_open(dir, dev, why, why_size)) {
        return NULL;
    }
    g = xeen_game_create_saved_edition(f->cloud_save, f->cloud_save_size, f->dark_save, f->dark_save_size, f->xeen_cc,
                                       f->xeen_cc_size, f->dark_cc, f->dark_cc_size, dev->profile.edition, why,
                                       why_size);
    if (!g) {
        xeen_mod_session_close(dev);
        return NULL;
    }
    if (!xeen_mod_session_adopt(g, dev, why, why_size)) {
        xeen_game_destroy(g);
        xeen_mod_session_close(dev);
        return NULL;
    }
    return g;
}
