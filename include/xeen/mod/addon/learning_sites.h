#ifndef XEEN_MOD_ADDON_LEARNING_SITES_H
#define XEEN_MOD_ADDON_LEARNING_SITES_H
/*
 * Mod Phase 018 (AGENTS.md section 1B; owner decision Q14, 2026-12-06): prevent_duplicate_learning's sites in the
 * Ludmeister mod's mode. The CD version's sites.inc is Phase 343's rule applied to the CD's pristine scripts
 * (census.py: a record that gives or sets mode 13, a skill, or 19, a spell; make_sites.py: BUNDLE on Clouds map 49
 * (Jack Alltrades), REWARD after an op 15 00 earlier in the cell, the adjacent op-12 payment of 34/35 ending 0 0 as its
 * PRICE / BUNDLE_PRICE, Direction Sense's op 6 on Clouds 37 (8,5)). The mod moved 82 of those records and added a
 * teaching site, so its sites are the same rule run at session open over the mod's own pristine scripts
 * (src/mod/addon/addon_build.c, xeen_mod_learning_sites_scan; the rule run over the CD's scripts gives sites.inc
 * exactly: tests/test_mod_phase018.c). The live match is the CD version's (find_site: the record's offset, cell,
 * opcode and operands). No mod site is stored in the repository. This header may be included by shared code.
 */
#include <stddef.h>
#include <stdint.h>
#include "xeen/mod/addon/addon_facts.h"

/* A site's policy (learning.c's lesson_policy, in its order). */
enum { XEEN_LEARNING_LESSON, XEEN_LEARNING_PRICE, XEEN_LEARNING_REWARD, XEEN_LEARNING_BUNDLE,
       XEEN_LEARNING_BUNDLE_PRICE };
/* One site: learning.c's row (its sites.inc fields, in their order). */
typedef struct xeen_learning_site {
    uint8_t world, map, x, y, direction;
    uint16_t offset;
    uint8_t opcode, bytes, operands[7], mode, value, policy;
} xeen_learning_site;

/* prevent_duplicate_learning's variant point (learning.c's find_site): the site table of MODE: CD (COUNT_CD rows, the
 * CD version's sites.inc) in mode 0; the session view's sites in the mod's mode (none without a view). *COUNT gets
 * the rows. */
const xeen_learning_site *xeen_rule_addon_learning_sites(unsigned mode, const xeen_learning_site *cd, size_t count_cd,
                                                         size_t *count);
#endif
