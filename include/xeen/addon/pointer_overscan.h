#ifndef XEEN_ADDON_POINTER_OVERSCAN_H
#define XEEN_ADDON_POINTER_OVERSCAN_H
/* Owner-approved add-on pointer_overscan (Phase 403; owner decisions of 2026-12-02), NOT original XEEN.DAT behavior.
 * Off unless --addon pointer_overscan or wox.cfg [addons] pointer_overscan = on.
 *
 * The original holds the mouse in the INT 33h range (4E0EE..4E10C: x 2..318 - cursor width, y 2..198 - cursor
 * height), so its 9x11 arrow (mouse.icn frame 0, hotspot at its top-left pixel) never passes the screen's edges.
 * With this add-on the window's DRAWN cursor follows the pointer to x 0..319 and y 0..199: at the right or bottom
 * edge one column or row of the arrow stays visible, at (319, 199) the hotspot pixel alone (decision 2); at the left
 * and top edges the hotspot reaches 0 (decision 3).
 *
 * Contract (decision 1): only the drawn position moves past the original range. Every position the game reads (the
 * pointer the presentation samples, motion, click presses, the wheel's point, the queued presses) stays clamped to
 * the original range, so a click in the new zone acts exactly as a click at the clamped point; gameplay, DS, RNG,
 * polls and saves are unchanged.
 *
 * No module of its own: the switch is the platform's (xeen_platform_set_pointer_overscan, src/platform/platform.c),
 * which keeps a drawn position beside the game's. The window cursor only: with [display] authentic_cursor = on
 * (and headless) the cursor is drawn into the pages by the original-equivalent presentation code, which needs the
 * whole cursor on screen and is unchanged, so the add-on has no visible effect there. */

/* The drawn hotspot's limits with the add-on on (the last screen column and row; the left and top limits are 0). */
#define XEEN_POINTER_OVERSCAN_RIGHT  319u
#define XEEN_POINTER_OVERSCAN_BOTTOM 199u

#endif
