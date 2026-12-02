# quest_award_notices (owner-approved add-on, NOT original behavior)

Off by default. Enabled by `wox --addon quest_award_notices`, by `[addons] quest_award_notices = on` in wox.cfg, or by
"Quest and title notices in the 3D view" in setup.

A notice slides down from under the 3D view's top edge (0.4 s), stays 3 seconds (4 until Phase 394, owner) and slides
back up when:

- a quest is given — "New Quest" (the scroll icon) — or finished — "Quest Complete" (the green star gem): a Current
  Quests flag (the Quests dialog's list, `XEEN_DS_QUEST_FLAGS` entry n = bit n + 1) is set or cleared;
- a title (an award, award.bin) is received: "The party received a title:" when every party member got it in the same
  event, otherwise one "<Name> received a title:" per member (the race title "Legendary %s" is always per member).
  The Warzone Wins title counts from the first win only.

The owner's design choices (Phase 393, from the mock-ups in the phase report): quests in style B (the game's parchment
frame with a character-view icon), titles in style A (a plaque hanging from the interface's sword rod with a crown in
its gem), plaque 202 pixels wide so every title fits one line, and 54 owner-approved **short quest names**
(`short_names.inc`; the original only has the full sentences of qnotes.bin).

## When a notice shows

Notices wait in a queue and start only at the exploration command poll (17B09) when no window lies over their place:
not during an NPC's talk (window 11 covers the 3D view), a yes/no box, combat, a dialog, the menus, a cutscene or a
movie hand-off. If something opens over a showing notice it disappears: shown again from the start later when it had
been displayed for at most one second, otherwise dropped (owner, Phase 394). With several notices waiting, quest
completions are shown first, then titles, then new quests (owner, Phase 394); within a kind, in the order they came. A new
session (Load, a movie's hand-off, a new game) or a member who joins the party takes a new baseline without notices.

## Implementation

- `quest_award_notices.c`: observing (a baseline of the quest flags and each party slot's roster member and titles,
  compared at every shown page), the queue, the party/member grouping, the drawing and the animation.
- Drawn with the engine only, on a private copy of the displayed page (`xeen_quest_award_notices_page`, called by the
  host's page chain in src/app/explore.c): `xeen_text_frame` (the original frame tiles), `xeen_text_write` (the game's
  font and colour table), `xeen_raster_frame` (view.icn frames 28 and 22). The rod is the game's own: back.raw with
  global.icn frame 0 drawn at (8, 8), as the interface is built, its stone and the empty 3D view made transparent;
  the crown is the only new picture (9 x 6 pixels in game palette colours).
- Read only: DS (never written), award.bin and the race names for the titles' texts. No RNG, clock, save or sprite
  handle of the game is touched; nothing is saved.
- Headless runs use a developer clock (one BIOS tick per shown page), so `XEEN_HOST_PAGE_CAPTURE` shows the slide.

No tests in the standard test portfolio (owner decision, Phase 393): the add-on tests come in a later phase.
