#ifndef XEEN_ADDON_PREVENT_DUPLICATE_LEARNING_H
#define XEEN_ADDON_PREVENT_DUPLICATE_LEARNING_H
#include "xeen/event_exec.h"
/* Owner-approved Phase343 add-on, not original behavior; off by default.
 * The event interpreter owns these optional transaction callbacks (NULL off),
 * so standalone original-byte tools need no add-on dependency. No save state.
 * The Ludmeister mod edition (owner decision Q14, 2026-12-06; Mod Phase 018, superseding QA3's off-switch): in
 * mod mode the sites are the mod's own, Phase 343's rule run over the mod's pristine scripts at session open
 * (xeen/mod/addon/learning_sites.h: 108 rows, the CD's 106 moved or kept and Vertigo's new teaching site); the
 * guild's refusal reads the live class lists as in the CD. No mod site is stored here. */
enum xeen_learning_action {
    XEEN_LEARNING_PASS, XEEN_LEARNING_END,
    XEEN_LEARNING_WAIT, XEEN_LEARNING_ERROR
};
extern int (*xeen_duplicate_learning_record)(const uint8_t *, size_t, uint8_t *,
                                            xeen_event_execution *, xeen_event_request_fn, void *);
extern int (*xeen_duplicate_learning_member)(const uint8_t *, size_t, uint8_t *,
                                            const xeen_event_execution *, unsigned);
void xeen_prevent_duplicate_learning_start(void);
void xeen_prevent_duplicate_learning_stop(void);
int xeen_prevent_duplicate_learning_pending(void);
/* Guild slot is the class-list index already selected by the guild, not a spell id. */
const char *xeen_prevent_duplicate_learning_guild(const uint8_t *, uint16_t record, unsigned slot);
#endif
