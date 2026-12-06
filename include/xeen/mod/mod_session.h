#ifndef XEEN_MOD_MOD_SESSION_H
#define XEEN_MOD_MOD_SESSION_H
/*
 * Mod Phase 013 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the mod SESSION's construction
 * (src/mod/mod_game_session.c, library xeen_mod_session: wox and the developer game link it). One process holds at
 * most one open mod session: its profile, overlay and data view (xeen_mod_developer's fields), built from the user's
 * verified mod XEEN.DAT. Every game the host creates in mod mode is adopted before its first command: the overlay on
 * its live DS (span by span, preimage-checked) and the mode set. A game loaded from a taken session carries the mode
 * from its creation (xeen_game_session.mod_mode). The host's own entry stays xeen_mod_session_check (xeen/mod/mod.h).
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/game.h"
#include "xeen/mod/mod_overlay.h"

/* Installs OV onto a session's live DS (DS_SIZE >= 65536) span by span: every non-far, kept-in-slot span must still
 * hold the floppy-installed compiled bytes of CD_DS (CD_SIZE) or already the mod's; checked for every span before any
 * is written (transactional). 1, or 0 with WHY and DS untouched. (xeen_mod_overlay_apply keeps its whole-DS check for
 * a fresh DS.) Mod Phase 004 (the developer game); moved here in Mod Phase 013. */
int xeen_mod_overlay_apply_spans(const xeen_mod_overlay *ov, uint8_t *ds, size_t ds_size, const uint8_t *cd_ds,
                                 size_t cd_size, char *why, size_t why_size);

/* Opens the mod session's data for DIR (DIR/XEEN.DAT, the verified mod image, read-only): the rules and the profile
 * checked against the image, the overlay and the data view built, the view installed (process-wide). MOD gets them
 * (xeen_mod_session_close releases them, after the last game is destroyed). 1, or 0 with WHY (MOD then holds
 * nothing). */
int xeen_mod_session_open(const char *dir, xeen_mod_developer *mod, char *why, size_t why_size);

/* Adopts the game G into the open mod session MOD before its first command: the overlay installed on its live DS
 * (xeen_game_install_mod_data with xeen_mod_overlay_apply_spans: a game created from the program data gets the mod's
 * spans; a loaded game's carried DS already holds them, which the check accepts), then mod_mode set. 1, or 0 with
 * WHY (the game must then be destroyed). */
int xeen_mod_session_adopt(xeen_game *g, const xeen_mod_developer *mod, char *why, size_t why_size);

/* Releases MOD (the data view uninstalled, the overlay freed). */
void xeen_mod_session_close(xeen_mod_developer *mod);
#endif
