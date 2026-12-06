/*
 * Mod Phase 001 (AGENTS.md section 1B): the host's check of a data folder that may hold the Ludmeister mod
 * (xeen/mod/mod.h). The only caller that opens a mod XEEN.DAT, and only after the mod's own archives were recognised.
 * Mod Phase 013: behind the ONE gate predicate (xeen_mod_session_gate_open) the check answers READY and the host
 * starts the mod session (xeen/mod/mod_session.h); with the gate closed it stops "in development" as before (Phase 406
 * O-B: no playable-but-wrong mod session).
 */
#include "xeen/mod/mod.h"
#include "xeen/mod/mod_image.h"
#include <stdio.h>

/* The gate. Opened in Mod Phase 013 (the owner's approval of 2026-12-04, after Mod Phase 012), in the same tree as the
 * Q5/Q6 save rules (src/mod/mod_saves.c, the host's check_save_editions) and the archive/XEEN.DAT refusals. */
int xeen_mod_session_gate_open(void)
{
    return 1;
}

xeen_mod_session xeen_mod_session_check(const char *dir, const uint8_t *xeen_cc, size_t xeen_size,
                                        const uint8_t *dark_cc, size_t dark_size, const uint8_t *intro_cc,
                                        size_t intro_size, char *message, size_t message_size)
{
    char why[300];
    xeen_mod_image img;
    xeen_mod_archives a =
            xeen_mod_detect_archives(xeen_cc, xeen_size, dark_cc, dark_size, intro_cc, intro_size, why, sizeof why);
    if (message && message_size) {
        message[0] = 0;
    }
    if (a == XEEN_MOD_ARCHIVES_NONE) {
        return XEEN_MOD_SESSION_NOT_MOD;
    }
    if (a == XEEN_MOD_ARCHIVES_REFUSED) {
        if (message && message_size) {
            (void)snprintf(message, message_size, "game archives refused: %s", why);
        }
        return XEEN_MOD_SESSION_REFUSED;
    }
    if (!xeen_mod_image_open(dir, &img, why, sizeof why)) {
        if (message && message_size) {
            (void)snprintf(message, message_size, "%s archives found, but %s", xeen_mod_name(), why);
        }
        return XEEN_MOD_SESSION_REFUSED;
    }
    if (xeen_mod_session_gate_open()) {
        if (message && message_size) {
            (void)snprintf(message, message_size,
                           "game archives: %s (XEEN.CC, DARK.CC, %s and its verified XEEN.DAT, DGROUP %04Xh; the floppy "
                           "edition's profile with the mod's own data and rules)",
                           xeen_mod_name(), intro_cc ? "the floppy INTRO.CC" : "no INTRO.CC", (unsigned)img.dgroup);
        }
        xeen_mod_image_close(&img);
        return XEEN_MOD_SESSION_READY;
    }
    if (message && message_size) {
        (void)snprintf(message, message_size,
                       "%s recognised (XEEN.CC, DARK.CC, %s and its verified XEEN.DAT, DGROUP %04Xh): Ludmeister mod "
                       "support is in development; this build cannot start a mod game yet",
                       xeen_mod_name(), intro_cc ? "the floppy INTRO.CC" : "no INTRO.CC", (unsigned)img.dgroup);
    }
    xeen_mod_image_close(&img);
    return XEEN_MOD_SESSION_IN_DEVELOPMENT;
}
