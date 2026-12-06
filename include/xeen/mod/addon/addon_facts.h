#ifndef XEEN_MOD_ADDON_ADDON_FACTS_H
#define XEEN_MOD_ADDON_ADDON_FACTS_H
/*
 * Mod Phase 018 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only; owner decision Q14, 2026-12-06): the
 * mod-aware add-ons' facts. The seven owner-approved add-ons that were off in mod mode (Q-A, QA2-QA6) now read the
 * Ludmeister mod's own facts there. The facts are built once per mod session from the user's verified mod files
 * (src/mod/addon/addon_build.c, in the session's construction: the image, XEEN.CC and DARK.CC) and the native mod rules,
 * and published as one process-wide READ-ONLY view next to the data view (xeen/mod/mod_rules.h); nothing of the mod's
 * data is stored in the repository (only hashes, offsets, sizes, roles, ids and the native rules).
 *
 * Shared add-on code reads the view only through the xeen_rule_addon_* lookups below (each a named variant point, as
 * xeen/mod/mod_rules.h's): in mode 0 (every CD and floppy game) a lookup answers what the CD version always did, so
 * the CD and floppy editions are unchanged; in the mod's mode it asks the view. This header may be included by shared
 * code (it names no reader header).
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/mod/mod_rules.h"

enum { XEEN_MOD_ADDON_SPELLS = 76, XEEN_MOD_ADDON_SITES = 256 };

typedef struct xeen_mod_addon_facts {
    /* Spell facts (src/mod/addon/spell_facts.c; shared by spell_short_description, spell_list_sort and the bug fix
     * spell_description). handler_equal[s]: spell s's handler in the user's image has the bytes the census hashed
     * (spell_facts.inc) and the census found them equal to the CD handler's. */
    uint8_t handler_equal[XEEN_MOD_ADDON_SPELLS];
    /* The bug fix spell_description (owner decision Q14 point 3): its correction of spell s holds for the mod: the
     * spell has a correction, its handler is handler_equal, and the mod's spldesc.bin entry has the SHA-256 of the
     * CD's (wrong) text in both archives. */
    uint8_t fix_applies[XEEN_MOD_ADDON_SPELLS];
    unsigned spells_checked;        /* handlers checked against the census (76 when built) */
    /* character_details' cures (xeen/mod/addon/character_facts.h): the spells that clear conditions in the mod
     * (xeen_rule_condition_clears: #67, #68), their cleared conditions and their names from the mod's spells.xen
     * (DARK.CC, as the game's own spell_name reads it). */
    uint8_t cure_spell[2];
    uint16_t cure_clears[2];
    char cure_name[2][24];
    /* prevent_duplicate_learning's sites (xeen/mod/addon/learning_sites.h): Phase 343's rule over the mod's pristine
     * scripts (xeen_mod_learning_sites_scan), session open; at most XEEN_MOD_ADDON_SITES rows. */
    struct xeen_learning_site *sites;
    size_t site_count;
} xeen_mod_addon_facts;

/* The installed facts of the Ludmeister mod, or NULL (src/mod/addon/addon_view.c). */
const xeen_mod_addon_facts *xeen_mod_addon_view(void);
/* Installs FACTS as the view (the session's construction does, before any game of the session runs) and releases it
 * (only if it is the installed one). The view borrows FACTS: it must outlive every mod-mode game. */
void xeen_mod_addon_install(const xeen_mod_addon_facts *facts);
void xeen_mod_addon_release(const xeen_mod_addon_facts *facts);

/* The view of MODE: the mod's facts in the Ludmeister mode, NULL in mode 0. */
static inline const xeen_mod_addon_facts *xeen_mod_addon_facts_of(unsigned mode)
{
    return mode == XEEN_MOD_MODE_LUDMEISTER ? xeen_mod_addon_view() : NULL;
}

/* The bug fix spell_description's variant point (game_guild.c): 1 when its correction of SPELL may replace the loaded
 * description in MODE: always in mode 0 (the CD version: its own list decides), in the mod's mode only where the
 * correction holds for the mod (fix_applies; no view: none). */
static inline int xeen_rule_addon_spell_fix(unsigned mode, unsigned spell)
{
    const xeen_mod_addon_facts *f = xeen_mod_addon_facts_of(mode);
    if (mode == XEEN_MOD_MODE_NONE) {
        return 1;
    }
    return f && spell < XEEN_MOD_ADDON_SPELLS && f->fix_applies[spell];
}
#endif
