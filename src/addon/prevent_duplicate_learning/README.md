# Prevent duplicate learning

Owner-authorized optional behavior (Phase343), not original XEEN.DAT behavior.
Enable `--addon prevent_duplicate_learning`, or `[addons] prevent_duplicate_learning = on`
in a window session's wox.cfg/setup. Missing/off preserves the original. Headless
configuration activation follows the existing CLI-only add-on convention.

`learning.c` owns policy, canonical known-byte detection and message selection.
`sites.inc` lists exact original-resource transaction records: world, map, event
cell, stable byte offset, opcode and operands. Sequence bytes may be rewritten
by opcode24, so they are deliberately not used as record identity. The census
covers pristine scripts and genuine save/CUR copies; altered developer scripts
that do not match these records retain their ordinary interpreter behavior.
There is no persistent learning state, borrowed session, save format or Load cache.

Core connections:

- `event_exec.c`: one optional record callback after the ordinary operation gate,
  before its handler. It refuses at the original transaction boundary after class
  eligibility and before the teaching fee/success effect, via the existing event
  mode1 scroll and script cleanup. A suspended refusal repeats its scroll request;
  no transaction has run. Original pending portrait flashes bypass this check.
- `op_take_or_give`: one optional callback before each member's transaction. Only
  mapped independent known grants are skipped, allowing other members and unrelated
  quest rewards to continue. A skipped spell retains the original casting-group
  selection in F604, including non-casters' original stale-group quirk. Neither
  low-level give/set functions nor restoration are intercepted. Callback pointers
  live in the executor and are NULL off so standalone evidence tools still link.
- `game_scroll.c`: only a pending add-on event refusal may open the existing
  event scroll over a retained NPC view, as the original Who-will refusal does.
  Its key still resumes the event; no new modal owner or framework.
- `game_guild.c`: final purchase check before party_pay, using the guild's actual
  recipient and selected class-list slot. Original lists already exclude known
  spells. Refusal uses the existing guild message scroll and return-to-list path.
- Registry/config/help/setup/build and host start/stop: ordinary default-off
  integration. Setup's shared table serves GTK and Win32. No per-save state. Resumed malformed party-size/combat fixtures bypass the policy
  so original unsupported guard ownership and side effects remain intact.

New refusal texts: `You already know this skill.` and `You already know this spell.`
They use the original font and existing message windows. No OS dialog or new modal
framework. Original Darkside map54 books teach resistances (not skills/spells);
those books and their exact original refusal text remain outside this add-on.

Specific owner decisions, recorded in the Phase343 report:

1. Jack Alltrades' 100,000 gold package buys remaining skills1..17 at full price.
   All known: refuse before payment; mixed known: skip only the known grants.
2. Carlawna's Scarab quest retains item surrender, XP, award and completion even
   when all recipients know Moon Ray; only duplicate teaching is skipped. Other
   independent party quest grants retain their original unrelated rewards.
3. The six map53 skulls' voluntary1gem feeding remains: it reveals the offer
   before a recipient is chosen. Refusal after eligibility avoids the additional
   5/10gem teaching fee, without refunding/reordering the prior feeding interaction.

Permanent add-on behavior CTests/replay families remain deferred by the owner.
Phase-local probes, provenance and coverage limits: Phase343 report/evidence.

Ludmeister mod edition (branch `Ludmeister-Monster-Spawn-Mod`, Mod Phase 018, owner decision Q14): in a mod session the
sites are not `sites.inc` but the same rule run at session open over the mod's own pristine scripts
(`src/mod/addon/addon_build.c`, `xeen_mod_learning_sites_scan`; the rule over the CD's scripts reproduces `sites.inc`
exactly, `tests/test_mod_phase018.c`). `find_site` asks `xeen_rule_addon_learning_sites` for the mode's table; the
guild's refusal is the same in both editions.

