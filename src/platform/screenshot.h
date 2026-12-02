#ifndef XEEN_HOST_SCREENSHOT_H
#define XEEN_HOST_SCREENSHOT_H
/* Phase 342: explicitly owner-approved host feature, not original gameplay.
 * File encoding and notices are kept outside the platform/input implementation. */
#include "xeen/text_window.h"
#include <time.h>

enum { SHOT_TITLE_BYTES = 29, SHOT_MESSAGE_BYTES = 256 };
#define SHOT_NOTICE_NS UINT64_C(4000000000)

typedef struct {
    uint8_t pixels[64000], palette[768];
    char title[SHOT_TITLE_BYTES + 1];
    struct timespec timestamp;
} xeen_screenshot_job;

typedef struct {
    xeen_text_window font;
    char title[SHOT_TITLE_BYTES + 1], message[SHOT_MESSAGE_BYTES];
    uint64_t notice_until;
    int changed; /* request a repaint even when the game page is unchanged */
    xeen_screenshot_job *pending; /* detached and saved by the game thread */
} xeen_screenshot;

/* Bounded custom Save/Load title; spaces and unsafe filename bytes become '-'; literal '_' is also replaced. */
void xeen_screenshot_title(char out[SHOT_TITLE_BYTES + 1], const char *title, size_t n);
int xeen_screenshot_timestamp(xeen_screenshot_job *);
/* PNG at native resolution; exclusive creation, collision suffixes, partial-file cleanup.
 * Returns success and always formats a human-readable result in MESSAGE. */
int xeen_screenshot_save(const xeen_screenshot_job *, char *message, size_t size);
/* Palette-aware original-font notice on a caller-owned display copy only. */
void xeen_screenshot_notice(xeen_screenshot *, const char *message, uint64_t now);
void xeen_screenshot_draw(const xeen_screenshot *, uint8_t pixels[64000],
                           const uint8_t palette[768], uint64_t now);
#endif
