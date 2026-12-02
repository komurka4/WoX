# Broken gear icons (Phase 341)

Owner-approved optional presentation, not original XEEN.DAT behavior. Enable with
`--addon broken_gear_icons` or `wox.cfg` `[addons] broken_gear_icons = on` (off by default).
The setup tool lists the same setting.

`overlay.c` reads the current party records and draws on its own 320x200 page;
`icons.inc` contains the exact native ICN sprite bytes of owner-selected proposal C:
a red snapped sword, cracked breastplate and pendant, each 9x9 including its black
outline. Palette indices match between the two worlds. No external PNG or scratch
file is loaded at runtime. The public header only declares the host interface.

Any nonempty Broken item in the weapon, armor or accessory category triggers that
category's icon, including carried items. Empty rows, miscellaneous items and
Cursed alone are ignored. Break-all can mark empty rows and unequip items in the
original, so neither a state-bit-only scan nor an equipped-only scan suffices.

Icons appear in weapon/armor/accessory order, packed against each visible
portrait's right edge at y=173..181. HP gems start at y=182. Combat uses the active
party mapping. The mask is recomputed each pass, so repairs, transfers, discards,
party changes and Load require no persistent add-on state. The host unbinds the
borrowed game before destroying it.

Open windows covering an icon hide it; runtime-sized popups hide all icons
conservatively. Startup, menus, game-over, cutscenes and movie hand-offs are
suppressed. The existing world-map overlay and damage numbers compose above it.
Normal healing/damage portrait effects can retain these indicators while the
party bar is visible. This module owns no input, clocks, gameplay mutations or
resource-cache entries.

No tests for this add-on are registered in the standard portfolio, by the owner's
Phase 341 instruction. Phase-local offscreen checks and their limits are documented
in `docs/phases/PHASE341_BROKEN_GEAR_ICONS.md`.
