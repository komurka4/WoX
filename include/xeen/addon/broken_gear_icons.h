#ifndef XEEN_ADDON_BROKEN_GEAR_ICONS_H
#define XEEN_ADDON_BROKEN_GEAR_ICONS_H
#include <stdint.h>

/* Owner-approved Phase 341 add-on, NOT original XEEN.DAT behavior. Off unless
 * --addon broken_gear_icons or wox.cfg [addons] broken_gear_icons = on.
 * Proposal C: broken sword, breastplate and pendant, each 9x9 game pixels.
 * One icon per category with any broken item, carried or equipped. Empty
 * rows, miscellaneous items and Cursed alone do not count. All state and
 * drawing live in src/addon/broken_gear_icons/; the game and saves are read
 * only, and icons are drawn on a private copy of the displayed page. An
 * open window over an icon hides it; the character view's stat popup
 * (window 28) hides only what its own rectangle covers (Phase 396, owner
 * report: it never reaches the portraits), other runtime-sized windows
 * hide every icon while open. */
struct xeen_game;
extern int xeen_broken_gear_icons_on;
void xeen_broken_gear_icons_start(void);
void xeen_broken_gear_icons_stop(void);
/* Borrowed until the next bind; NULL before the session is destroyed. */
void xeen_broken_gear_icons_bind(const struct xeen_game *);
/* Returns PAGE unchanged when no visible icon is needed, otherwise a copy. */
const uint8_t *xeen_broken_gear_icons_page(const uint8_t *page);
#endif
