#ifndef XEEN_ADDON_QUEST_AWARD_NOTICES_H
#define XEEN_ADDON_QUEST_AWARD_NOTICES_H
#include <stdint.h>
/* Owner-approved Phase 393 add-on quest_award_notices, NOT original XEEN.DAT behavior. Off unless
 * --addon quest_award_notices or wox.cfg [addons] quest_award_notices = on.
 *
 * A notice slides down from under the top edge of the 3D view, stays 4 seconds and slides back up when:
 *   - a quest is given ("New Quest") or finished ("Quest Complete"): a Current Quests flag set or cleared,
 *     shown with the quest's short name (owner-approved texts; the original has only the full sentences);
 *   - a title (an award) is received: "The party received a title:" when every member got it, otherwise
 *     "<Name> received a title:" per member; the Warzone Wins title only at the first win.
 * A notice waits until the game is back at the exploration command poll with nothing open over its place (an
 * NPC's talk, a yes/no box, combat, the menus, a movie), then the queue is shown in order. A new session (Load,
 * a movie's hand-off, a new game) and a member who joins the party take a new baseline without notices.
 *
 * All state and drawing live in src/addon/quest_award_notices/; the game is read only (DS, never written), and
 * the notice is drawn on a private copy of the displayed page with the game's own font, frame tiles, sprites
 * (view.icn, global.icn, back.raw) and award.bin texts. */
struct xeen_game;
struct xeen_sprite_archives;
extern int xeen_quest_award_notices_on;
/* Enables the add-on with its resources from ARCHIVES (the session's sprite archives: the font, view.icn,
 * back.raw, global.icn, award.bin); 0 (off) when one is missing. Called for every session; idempotent. */
int xeen_quest_award_notices_start(const void *archives);
void xeen_quest_award_notices_stop(void);
/* Borrowed until the next bind; NULL before the session is destroyed. A different game takes a new baseline. */
void xeen_quest_award_notices_bind(const struct xeen_game *);
/* Returns PAGE unchanged when no notice is showing, otherwise a copy with it. NOW_NS is the host's monotonic clock;
 * 0 (headless) advances a fixed developer clock by one BIOS tick (55 ms) per call. */
const uint8_t *xeen_quest_award_notices_page(const uint8_t *page, uint64_t now_ns);
#endif
