#ifndef XEEN_MOD_ADDON_CHARACTER_FACTS_H
#define XEEN_MOD_ADDON_CHARACTER_FACTS_H
/*
 * Mod Phase 018 (AGENTS.md section 1B; owner decision Q14, 2026-12-06): character_details' facts in the Ludmeister mod's
 * mode (src/mod/addon/character_facts.c, game library). Mod Phase 018 W1's census: every rule the add-on explains is
 * the CD code the mod keeps (thievery 3CF5B, age 2BD94, to-hit 38818, spell points 46470, hit points 2AAC2, armour
 * 4660F/38419, conditions 2A2E8/2FCAB/2FF59, the party effects 3891F/37B6D/29168; the scripts' skill tests and the
 * Linguist text on the same maps) except four facts, which these lookups give at run time:
 * - the class names in the prose: the DS's (the mod renamed three classes), through the carrier;
 * - the attacks a round: 371E2's own per-class divisors (the CD's switch, unchanged in the mod), not the DS table
 *   2E01 (the mod's values there are read only by the original Level detail);
 * - the Merchant's sell divisor: the data view's price divisors (far 46E1, index 1);
 * - the cures: #67/#68 clear conditions in the mod (xeen_rule_condition_clears), named by the mod's spells.xen
 *   (read at session open: xeen/mod/addon/addon_facts.h).
 * In mode 0 each lookup answers the CD version's own value. This header may be included by shared code.
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/movement.h"
#include "xeen/mod/addon/addon_facts.h"

/* The word for class CLS (0..9) in the prose: CD_WORD in mode 0; in the mod's mode the DS's class name (the carrier's
 * text where the mod keeps it out of its CD slot) without trailing spaces, with "s" for PLURAL (every CD plural is
 * the name + "s"), into BUF (N bytes). */
const char *xeen_rule_addon_class_word(unsigned mode, const xeen_movement *m, unsigned cls, int plural,
                                       const char *cd_word, char *buf, size_t n);
/* The attacks-a-round divisor of class CLS: DS_DIVISOR (the DS table 2E01, the CD version's reading) in mode 0; the
 * combat's own per-class divisor (371E2's switch) in the mod's mode. */
unsigned xeen_rule_addon_attack_divisor(unsigned mode, unsigned cls, unsigned ds_divisor);
/* The sell price's divisor without the Merchant skill (the price divisors' index 1; the CD's 2). */
unsigned xeen_rule_addon_sell_divisor(unsigned mode);
/* The sentence a condition's "how it ends" line gains in the mod's mode for CONDITION (0..15): " NAME removes it."
 * for each spell that clears it (#67/#68), into OUT (N bytes); "" in mode 0 and for any other condition. Returns OUT. */
const char *xeen_rule_addon_condition_cure(unsigned mode, unsigned condition, char *out, size_t n);
#endif
