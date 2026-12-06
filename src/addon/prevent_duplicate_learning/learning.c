/* Optional duplicate learning policy. Original transactions and exception approvals:
 * README.md, Phase343 acquisition census. Hooks never run during restoration. */
#include "xeen/addon/prevent_duplicate_learning.h"
#include "xeen/character_record.h"
#include "xeen/ds_globals.h"
#include "xeen/party.h"
#include "xeen/byte_order.h"
#include "xeen/mod/mod_rules.h"
#include "xeen/mod/addon/learning_sites.h" /* Mod Phase 018: the mod's sites (owner decision Q14) */
#include <string.h>

/* The row and its policies are xeen/mod/addon/learning_sites.h's (one definition; the mod's sites share it). */
enum lesson_policy { LESSON = XEEN_LEARNING_LESSON, PRICE = XEEN_LEARNING_PRICE, REWARD = XEEN_LEARNING_REWARD,
                     BUNDLE = XEEN_LEARNING_BUNDLE, BUNDLE_PRICE = XEEN_LEARNING_BUNDLE_PRICE };
typedef xeen_learning_site learning_site;
static const learning_site sites[] = {
#include "sites.inc"
};
static int enabled;
static int refusal_pending;

/* Match the original record location and operands, including mutated-save sequence
 * aliases. No pattern search through arbitrary event effects or inferred rollback. */
static const learning_site *find_site(const uint8_t *records, size_t size, const uint8_t *ds,
                                      const xeen_event_execution *execution)
{
    const xeen_event_state *s = &execution->state;
    size_t i, count;
    /* Mod Phase 018 (owner decision Q14, replacing QA3's off-switch): the sites of the game's mode (the mod's own,
     * scanned from its scripts at session open; xeen/mod/addon/learning_sites.h) */
    const learning_site *table = xeen_rule_addon_learning_sites(s->mod_mode, sites, sizeof sites / sizeof sites[0], &count);
    for (i = 0; i < count; ++i) {
        const learning_site *site = &table[i];
        size_t off = site->offset;
        if (site->world != ds[XEEN_DS_WORLD] || site->map != ds[XEEN_DS_PARTY_MAP] ||
            site->x != s->x || site->y != s->y || off != s->offset ||
            off + 6u + site->bytes > size) {
            continue;
        }
        if (records[off] == 5u + site->bytes && records[off + 5u] == site->opcode &&
            records[off + 1u] == site->x && records[off + 2u] == site->y &&
            records[off + 3u] == site->direction &&
            !memcmp(records + off + 6u, site->operands, site->bytes)) {
            return site;
        }
    }
    return NULL;
}

/* 2D14B/2C069 class selection: non-casters retain F604. Preserve this original
 * stale-group quirk, including the class-list order during party rewards. */
static unsigned spell_group(const uint8_t *ds, uint16_t record)
{
    switch (ds[(uint16_t)(record + XEEN_CHARACTER_CLASS)]) {
        case XEEN_CLASS_CLERIC:
        case XEEN_CLASS_PALADIN: return 0;
        case XEEN_CLASS_SORCERER:
        case XEEN_CLASS_ARCHER: return 1;
        case XEEN_CLASS_DRUID:
        case XEEN_CLASS_RANGER: return 2;
        default: return xeen_get_le16(ds + 0xf604); /* original retained casting group */
    }
}

/* Read the canonical byte; spell ids use the first matching class-list slot,
 * exactly as the original event reader. No persistent parallel known state. */
static int knows(const uint8_t *ds, uint16_t record, unsigned mode, unsigned value)
{
    unsigned i, group;
    if (mode == 13u) {
        return value < XEEN_SKILL_COUNT && ds[(uint16_t)(record + XEEN_CHARACTER_SKILLS + value)] != 0;
    }
    group = spell_group(ds, record);
    for (i = 0; i < XEEN_CLASS_SPELL_LIST - 1u; ++i) {
        if (ds[(uint16_t)(XEEN_DS_CLASS_SPELL_LISTS + XEEN_CLASS_SPELL_LIST * group + i)] == value) {
            return ds[(uint16_t)(record + XEEN_CHARACTER_SPELLS + i)] != 0;
        }
    }
    return 0; /* not in the original recipient's list: leave original handling alone */
}

/* Jack's unchanged single fee buys the remaining skills1..17. Only the all-known
 * bundle is refused before payment (explicit owner decision1). */
static int knows_bundle(const uint8_t *ds, uint16_t record)
{
    unsigned skill;
    for (skill = 1; skill < XEEN_SKILL_COUNT; ++skill) {
        if (!knows(ds, record, 13, skill)) {
            return 0;
        }
    }
    return 1;
}

/* Reuse the event's existing mode1 scroll handshake. The record remains pending
 * until the key closes it, so no payment or teaching can precede refusal. */
static int refuse(uint8_t *ds, xeen_event_execution *execution, unsigned mode,
                   xeen_event_request_fn dispatch, void *user)
{
    const char *text = mode == 13u ? "You already know this skill." : "You already know this spell.";
    const xeen_event_request request = {XEEN_REQUEST_SCROLL, 1, 0, XEEN_DS_TEXT_BUFFER, 0};
    uint16_t ax = 0;
    int result;
    memcpy(ds + XEEN_DS_TEXT_BUFFER, text, strlen(text) + 1u);
    execution->window_cleanup = 1;
    if (!dispatch) {
        return XEEN_LEARNING_ERROR;
    }
    refusal_pending = 1;
    result = dispatch(user, &request, ds, 65536u, &ax);
    if (result != 0) {
        refusal_pending = 0;
    }
    return result == 1 ? XEEN_LEARNING_END : result == 0 ? XEEN_LEARNING_WAIT : XEEN_LEARNING_ERROR;
}

/* Exact single-recipient boundaries: after eligibility, before the fee or the
 * free lesson's success effects. Party quest rewards keep their original flow. */
static int record_hook(const uint8_t *records, size_t size, uint8_t *ds,
                        xeen_event_execution *execution, xeen_event_request_fn dispatch, void *user)
{
    const learning_site *site;
    unsigned selected = execution->selected_character;
    uint16_t record;
    /* Malformed resumed fixtures keep the original range/combat stop ownership. */
    if (ds[XEEN_DS_PARTY_COUNT] > 8u || ds[XEEN_DS_COMBAT_MODE] == 2u ||
        execution->phase == XEEN_EXEC_PHASE_MEMBER_LOOP || selected == 0u || selected == 8u) {
        return XEEN_LEARNING_PASS; /* includes an unknown lesson's pending original flash */
    }
    site = find_site(records, size, ds, execution);
    if (!site || site->policy == REWARD || site->policy == BUNDLE) {
        return XEEN_LEARNING_PASS;
    }
    record = XEEN_PARTY_RECORD(selected - 1u);
    if (site->policy == BUNDLE_PRICE ? knows_bundle(ds, record) : knows(ds, record, site->mode, site->value)) {
        return refuse(ds, execution, site->mode, dispatch, user);
    }
    return XEEN_LEARNING_PASS;
}

/* Independent grants inside an op12 recipient loop: skip only a known grant,
 * retaining other members and all unrelated quest rewards/continuations. */
static int member_hook(const uint8_t *records, size_t size, uint8_t *ds,
                        const xeen_event_execution *execution, unsigned member)
{
    const learning_site *site = find_site(records, size, ds, execution);
    uint16_t record = XEEN_PARTY_RECORD(member);
    if (ds[XEEN_DS_COMBAT_MODE] == 2u || !site || site->opcode != 12u ||
        site->operands[0] || site->operands[1] ||
        !knows(ds, record, site->mode, site->value)) {
        return 0;
    }
    if (site->mode == 19u) {
        /* The skipped original give still selects F604 before testing its slot.
         * Later non-casters in the same party reward read that retained group. */
        xeen_put_le16(ds + 0xf604, (uint16_t)spell_group(ds, record));
    }
    return 1;
}

void xeen_prevent_duplicate_learning_start(void)
{
    enabled = 1;
    refusal_pending = 0;
    xeen_duplicate_learning_record = record_hook;
    xeen_duplicate_learning_member = member_hook;
}
void xeen_prevent_duplicate_learning_stop(void)
{
    enabled = 0;
    refusal_pending = 0;
    xeen_duplicate_learning_record = NULL;
    xeen_duplicate_learning_member = NULL;
}
const char *xeen_prevent_duplicate_learning_guild(const uint8_t *ds, uint16_t record, unsigned slot)
{
    return enabled && slot < XEEN_CLASS_SPELL_LIST - 1u && ds[(uint16_t)(record + XEEN_CHARACTER_SPELLS + slot)]
                   ? "You already know this spell." : NULL;
}

/* Only the add-on's pending event refusal may use the existing scroll over an NPC view. */
int xeen_prevent_duplicate_learning_pending(void)
{
    return enabled && refusal_pending;
}
