#ifndef XEEN_MOD_ADDON_SPELL_TEXTS_H
#define XEEN_MOD_ADDON_SPELL_TEXTS_H
/*
 * Mod Phase 018 (AGENTS.md section 1B; owner decision Q14, 2026-12-06): spell_short_description's text of a spell in
 * the Ludmeister mod's mode, built at run time (src/mod/addon/spell_texts.c, game library). The CD version's text
 * (texts.inc, Phase 203) holds for a spell whose facts the mod keeps (its handler census-equal and checked at session
 * open: xeen/mod/addon/addon_facts.h; or a handler change the census found quotes no fact of the text); a spell the mod
 * changed gets our wording template, the CD text with each changed fact a slot, filled from the native mod rules
 * (xeen/mod/mod_rules.h: the volleys' damage, type, target and roll, the heals, Power Cure, Moon Ray, Heroism, #67/#68's
 * cleared conditions) and the DS's condition names; in mode 0 the same template filled with the CD's facts gives the
 * CD text exactly (tests/test_mod_phase018.c; the condition template over the CD's cures that name a condition by its
 * DS name: 7, 8, 9, 59). Lines are broken as texts.inc's generator broke them (the reduced
 * font's widths: 77 pixels, at most 4 lines). Fallback (owner decision Q14 point 3, used by spell 67 only): a fact
 * that does not fit is omitted (67's four condition names: their count is kept). This header may be included by
 * shared code.
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/movement.h"
#include "xeen/mod/addon/addon_facts.h"

/* The box's text width and line count (spell_short_description's 77-pixel inner width, 4 reduced-font lines). */
enum { XEEN_MOD_SPELL_TEXT_WIDTH = 77, XEEN_MOD_SPELL_TEXT_LINES = 4 };

/* SPELL's text built from its template with MODE's facts (mode 0: the CD's), its words broken into lines of the reduced
 * font FONT (a loaded xeen_text_window's font bytes; widths at 1000h + (c | 80h), a space 3) into OUT (N bytes, lines
 * separated by '\n'). M gives the DS (the condition names). 1 when SPELL has a template and the text fits; 0 for a
 * spell without one (its CD text stands, or none) or a text that does not fit. */
int xeen_mod_spell_text_build(unsigned mode, unsigned spell, const uint8_t *font, const xeen_movement *m, char *out,
                              size_t n);
/* "Removes A, B and C from one character." for the conditions of CLEARS (bit c: condition c; their DS names, upper-cased
 * as the CD texts write them), broken into lines as above; when the names do not fit (the fallback), "Removes N
 * conditions from one character.". 1, or 0 for no condition or no fit. */
int xeen_mod_spell_clears_text(uint16_t clears, const uint8_t *font, const xeen_movement *m, char *out, size_t n);
/* Whether SPELL has a template (the spells the mod changed; tests/test_mod_phase018.c proves each one on the CD). */
int xeen_mod_spell_text_templated(unsigned spell);

/* spell_short_description's variant point (overlay.c): the text of SPELL in MODE. Mode 0: CD_TEXT (the CD version's
 * compiled text). The mod's mode: the template's text built into OUT (N bytes) when SPELL has one, else CD_TEXT when
 * the CD text's facts hold for the mod (xeen_mod_spell_text_holds), else NULL (no box: unreachable with the census's
 * facts, every spell is covered). */
const char *xeen_rule_addon_spell_text(unsigned mode, unsigned spell, const char *cd_text, const uint8_t *font,
                                       const xeen_movement *m, char *out, size_t n);
/* spell_list_sort's variant point (glue.inc): the target dots of SPELL in MODE: CD_TARGET (order.inc's, the CD's 972C;
 * -1 for a spell outside the Attack group) in mode 0; in the mod's mode an Attack spell's target is its volley row's
 * mode (native rule batch 006, the mod handler's 972C) where the mod changed the handler, else CD_TARGET (the handler
 * census-equal); a spell outside the group keeps none. */
int xeen_rule_addon_spell_target(unsigned mode, unsigned spell, int cd_target);
/* Whether the CD text of SPELL holds in the mod's mode: its handler is census-equal (checked at session open), or its
 * handler change quotes no fact of the text (Mod Phase 018 W1: Day of Protection's form 12, Detect Monster's,
 * Lloyd's Beacon's and Town Portal's file-open call 15, 44, 71, Protection from Elements' bonus 55). */
int xeen_mod_spell_text_holds(unsigned mode, unsigned spell);
#endif
