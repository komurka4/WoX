/*
 * Mod Phase 013 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the mod session's construction
 * (header xeen/mod/mod_session.h; library xeen_mod_session, linked by wox and by the developer game). It is the
 * developer game's construction of Mod Phase 004 made reusable: the mod image read once, the rules and the profile
 * checked against it, the overlay and the data view built, then every game adopted before its first command (the
 * overlay on its live DS by a SPAN-LEVEL preimage check, then the mode).
 *
 * Why a span-level check (xeen_mod_overlay_apply's whole-DS check stays as it is): a session's DS is not the
 * floppy-installed compiled DS: the program start wrote its residents and configuration, a saved game's restore wrote
 * the party, the map and its state. The overlay's spans are program-data tables and texts that neither writes; the
 * check proves it for this DS: every span still holds the floppy-installed compiled bytes (or already the mod's), and
 * the hook (xeen_game_install_mod_data) runs only while the game holds the program data and has taken no command.
 */
#include "xeen/mod/mod_session.h"
#include "xeen/mod/addon/addon_build.h"
#include "xeen/mod/mod.h"
#include "xeen/mod/mod_rules.h"
#include "xeen/edition.h"
#include "xeen/program_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOD_DS_BYTES = 65536 };

static int session_fail(char *why, size_t n, const char *what)
{
    if (why && n) {
        (void)snprintf(why, n, "mod session: %s", what);
    }
    return 0;
}

int xeen_mod_overlay_apply_spans(const xeen_mod_overlay *ov, uint8_t *ds, size_t ds_size, const uint8_t *cd_ds,
                                 size_t cd_size, char *why, size_t why_size)
{
    uint8_t *base;
    size_t i;
    int ok = 1;
    if (!ov || !ds || ds_size < MOD_DS_BYTES || !cd_ds || !cd_size || cd_size > MOD_DS_BYTES) {
        return session_fail(why, why_size, "no overlay, DS or compiled DS");
    }
    base = calloc(MOD_DS_BYTES, 1u);
    if (!base) {
        return session_fail(why, why_size, "out of memory");
    }
    memcpy(base, cd_ds, cd_size);
    if (!xeen_edition_apply_data(XEEN_EDITION_FLOPPY, base, MOD_DS_BYTES)) {
        ok = session_fail(why, why_size, "the floppy data do not install over the compiled DS");
    }
    for (i = 0; ok && i < ov->count; ++i) {
        const xeen_mod_overlay_span *s = &ov->spans[i];
        if (s->far || s->external) {
            continue;
        }
        if ((size_t)s->cd_offset + s->size > cd_size) {
            ok = session_fail(why, why_size, "a span lies outside the compiled DS");
        } else if (memcmp(ds + s->cd_offset, base + s->cd_offset, s->size) != 0 &&
                   memcmp(ds + s->cd_offset, ov->bytes + s->mod_at, s->size) != 0) {
            ok = session_fail(why, why_size, "a span no longer holds its floppy-installed bytes (written by the session)");
        }
    }
    for (i = 0; ok && i < ov->count; ++i) {
        const xeen_mod_overlay_span *s = &ov->spans[i];
        if (!s->far && !s->external) {
            memcpy(ds + s->cd_offset, ov->bytes + s->mod_at, s->size);
        }
    }
    free(base);
    if (ok && why && why_size) {
        why[0] = 0;
    }
    return ok;
}

int xeen_mod_session_open(const char *dir, xeen_mod_developer *mod, char *why, size_t why_size)
{
    xeen_mod_image img;
    int ok;
    if (!dir || !mod) {
        return session_fail(why, why_size, "bad arguments");
    }
    memset(mod, 0, sizeof *mod);
    if (!xeen_mod_image_open(dir, &img, why, why_size)) {
        return 0;
    }
    ok = xeen_mod_rules_establish(&img, why, why_size) &&
         xeen_mod_profile_establish(&img, xeen_program_ds_image, XEEN_PROGRAM_DS_SIZE, &mod->profile, why,
                                    why_size) &&
         xeen_mod_overlay_build(&img, xeen_program_ds_image, XEEN_PROGRAM_DS_SIZE, &mod->overlay, why, why_size) &&
         xeen_mod_addon_facts_build(&img, dir, &mod->addons, why, why_size); /* Mod Phase 018 (Q14) */
    xeen_mod_image_close(&img);
    if (!ok) {
        xeen_mod_overlay_free(&mod->overlay);
        xeen_mod_addon_facts_free(&mod->addons);
        memset(mod, 0, sizeof *mod);
        return 0;
    }
    if (!xeen_mod_data_build(&mod->overlay, mod->texts, sizeof mod->texts / sizeof *mod->texts, &mod->data, why,
                             why_size) ||
        !xeen_mod_data_install(&mod->data)) {
        if (why && why_size && !why[0]) {
            session_fail(why, why_size, "the mod data view could not be built");
        }
        xeen_mod_overlay_free(&mod->overlay);
        xeen_mod_addon_facts_free(&mod->addons);
        memset(mod, 0, sizeof *mod);
        return 0;
    }
    xeen_mod_addon_install(&mod->addons); /* Mod Phase 018: the add-ons' view, as the data view */
    return 1;
}

typedef struct {
    const xeen_mod_overlay *ov;
    char *why;
    size_t why_size;
} live_install;

static int install_live(void *user, uint8_t *ds, size_t size)
{
    live_install *l = user;
    return xeen_mod_overlay_apply_spans(l->ov, ds, size, xeen_program_ds_image, XEEN_PROGRAM_DS_SIZE, l->why,
                                        l->why_size);
}

int xeen_mod_session_adopt(xeen_game *g, const xeen_mod_developer *mod, char *why, size_t why_size)
{
    live_install live;
    if (why && why_size) {
        why[0] = 0;
    }
    if (!g || !mod || !mod->overlay.spans || xeen_game_edition(g) != mod->profile.edition) {
        return session_fail(why, why_size, "no game, no open mod session, or a game of another edition");
    }
    live.ov = &mod->overlay;
    live.why = why;
    live.why_size = why_size;
    if (!xeen_game_install_mod_data(g, install_live, &live)) {
        if (why && why_size && !why[0]) {
            session_fail(why, why_size, "the overlay cannot be installed (the game has acted or holds no program data)");
        }
        return 0;
    }
    if (!xeen_game_set_mod_mode(g, XEEN_MOD_MODE_LUDMEISTER)) {
        return session_fail(why, why_size, "the mode cannot be set (the mod data view is not installed)");
    }
    return 1;
}

void xeen_mod_session_close(xeen_mod_developer *mod)
{
    if (mod) {
        xeen_mod_data_release(&mod->data);
        xeen_mod_addon_release(&mod->addons);
        xeen_mod_addon_facts_free(&mod->addons);
        xeen_mod_overlay_free(&mod->overlay);
        memset(mod, 0, sizeof *mod);
    }
}
