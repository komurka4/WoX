#ifndef XEEN_BUGFIX_SPELL_DESCRIPTION_H
#define XEEN_BUGFIX_SPELL_DESCRIPTION_H
#include <stddef.h>
#include <stdint.h>
/* Bug fix spell_description (Phase202; owner-approved, NOT original
 * behavior, off by default): corrected texts for the spldesc.bin
 * descriptions that contradict or omit what the spell's code does. The
 * guild's 3F46D copies the description into DS:A43F for Spell Info (735C)
 * and for Buy Spells (7382); the hook below then replaces that copy for a
 * corrected spell. Permanent downsides are red (\f32), Moon Ray's healing
 * green (\f16); \fd restores the window's colour. Evidence and the full
 * list: docs/phases/PHASE202_SPELL_DESCRIPTION_BUGFIX.md.
 * The Ludmeister mod edition (owner decision Q14, 2026-12-06; Mod Phase
 * 018, superseding QA4's off-switch): the mod has its own spldesc.bin, so
 * in mod mode a correction applies only where it holds for the mod: the
 * spell's handler in the mod image is the CD's (its bytes' SHA-256 checked
 * at session open) and the mod's loaded text is the CD's wrong text (its
 * SHA-256, in both archives). The guild asks xeen_rule_addon_spell_fix
 * (xeen/mod/addon/addon_facts.h; src/mod/addon/addon_build.c builds it);
 * every other mod text stays the mod's own. No mod text is stored here. */
extern int xeen_bugfix_spell_description_on;
/* Replace the NUL-terminated description in buf (cap bytes) for spell when
 * a correction exists; otherwise buf is left as it is. */
void xeen_bugfix_spell_description_apply(uint8_t *buf,size_t cap,unsigned spell);
#define XEEN_BUGFIX_SPELL_DESCRIPTION(buf,cap,spell) \
    do{ if(xeen_bugfix_spell_description_on)xeen_bugfix_spell_description_apply((buf),(cap),(spell)); }while(0)
#endif
