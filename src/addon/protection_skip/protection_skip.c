/* protection_skip (Phase 363 add-on, NOT original behavior): the floppy op 47's manual-word check passes without
 * the player typing the word (include/xeen/addon/protection_skip.h). The policy flag only; the hook is
 * src/game/game_protection.c's protection_begin. */
#include "xeen/addon/protection_skip.h"

int xeen_protection_skip_on;
