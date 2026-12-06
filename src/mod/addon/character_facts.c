/*
 * Mod Phase 018 (AGENTS.md section 1B; owner decision Q14): character_details' mod-aware facts
 * (xeen/mod/addon/character_facts.h). Game library. No mod value or text is stored here: the class names come from the
 * DS and the carrier, the divisors from the CD code the mod keeps (371E2's switch) and the data view, the cures from
 * the native rules and the session's view.
 */
#include "xeen/mod/addon/character_facts.h"
#include "xeen/byte_order.h"
#include "xeen/ds_globals.h"
#include <stdio.h>
#include <string.h>

const char *xeen_rule_addon_class_word(unsigned mode, const xeen_movement *m, unsigned cls, int plural,
                                       const char *cd_word, char *buf, size_t n)
{
    uint16_t at;
    const char *name, *mod;
    size_t k = 0;
    if (mode == XEEN_MOD_MODE_NONE || !m || cls > 9u || !buf || n < 2u) {
        return cd_word;
    }
    at = xeen_get_le16(m->ds + (uint16_t)(XEEN_DS_CLASS_NAMES + 4u * cls));
    mod = xeen_rule_text(m->mod_mode, at);
    name = mod ? mod : (const char *)m->ds + at;
    while (k + 2u < n && (unsigned char)name[k] >= 0x20u) {
        buf[k] = name[k];
        ++k;
    }
    while (k && buf[k - 1u] == ' ') { /* the mod's slot padding (a name shorter than its slot) */
        --k;
    }
    if (plural) {
        buf[k++] = 's';
    }
    buf[k] = 0;
    return buf;
}

unsigned xeen_rule_addon_attack_divisor(unsigned mode, unsigned cls, unsigned ds_divisor)
{
    /* 371E2's per-class switch (CS:129F, DI 4..8; mod 368BB, the same instructions: Mod Phase 018 W1), the combat's
     * own divisors (combat.c party_attack); the CD's DS 2E01 holds the same values */
    static const uint8_t combat[10] = {5, 6, 6, 7, 8, 6, 5, 4, 7, 6};
    return mode == XEEN_MOD_MODE_NONE || cls > 9u ? ds_divisor : combat[cls];
}

unsigned xeen_rule_addon_sell_divisor(unsigned mode)
{
    static const uint8_t cd[4] = {1, 2, 100, 10}; /* items.c price_divisor's 581C (Buy, Sell, Identify, Fix) */
    return xeen_rule_far_table(mode, XEEN_MOD_FAR_PRICE_DIVISORS, cd, sizeof cd)[1];
}

const char *xeen_rule_addon_condition_cure(unsigned mode, unsigned condition, char *out, size_t n)
{
    const xeen_mod_addon_facts *f = xeen_mod_addon_facts_of(mode);
    size_t at = 0;
    if (!out || !n) {
        return "";
    }
    out[0] = 0;
    for (unsigned i = 0; f && condition < 16u && i < 2u; ++i) {
        if (f->cure_name[i][0] && (f->cure_clears[i] >> condition & 1u) && at < n) {
            int w = snprintf(out + at, n - at, " %s removes it.", f->cure_name[i]);
            at = w < 0 ? n : at + (size_t)w;
        }
    }
    return out;
}
