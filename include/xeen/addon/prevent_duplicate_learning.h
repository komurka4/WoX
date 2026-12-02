#ifndef XEEN_ADDON_PREVENT_DUPLICATE_LEARNING_H
#define XEEN_ADDON_PREVENT_DUPLICATE_LEARNING_H
#include "xeen/event_exec.h"
/* Owner-approved Phase343 add-on, not original behavior; off by default.
 * The event interpreter owns these optional transaction callbacks (NULL off),
 * so standalone original-byte tools need no add-on dependency. No save state. */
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
