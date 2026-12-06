/*
 * Mod Phase 018 (AGENTS.md section 1B; owner decision Q14): spell_short_description's mod-aware texts
 * (xeen/mod/addon/spell_texts.h). Game library: the overlay's variant point calls it. The facts are the native rules'
 * (xeen/mod/mod_rules.h) and the DS's; the CD facts below are the CD handlers' own (game_cast_attack.c's volley
 * arguments and rolls, 3977A's heals, Power Cure's roll, Moon Ray's, Heroism's level), from which the templates give
 * the CD's texts.inc exactly. The wording is ours (Phase 203's texts with each fact a slot); no mod value or text is
 * stored here.
 */
#include "xeen/mod/addon/spell_texts.h"
#include "xeen/byte_order.h"
#include "xeen/ds_globals.h"
#include "xeen/monster_record.h"
#include "xeen/spells.h"
#include <stdio.h>
#include <string.h>

enum { COMPUTED = XEEN_MOD_VOLLEY_COMPUTED, POISON_VOLLEY_TYPE = 17 };
typedef enum {
    K_VOLLEY,        /* "<scope>: <damage> <type> damage[ each| per caster level]." */
    K_STORM,         /* Elemental Storm: a random element */
    K_PRISM,         /* Prismatic Light: a random type */
    K_MOON,          /* Moon Ray: the volley and each member's heal */
    K_POISON_VOLLEY, /* Poison Volley: one arrow each */
    K_HEAL,          /* First Aid, Cure Wounds, Nature's Cure (3977A's HP) */
    K_POWER_CURE,    /* Power Cure (random(lo, hi) x the level) */
    K_HEROISM,       /* Heroism (the level, or the mod's constant) */
    K_CLEARS         /* #67/#68 in the mod: the condition bytes cleared */
} kind;
/* The CD facts of each templated spell: damage (or COMPUTED: the roll x the caster's level), attack type (or
 * COMPUTED), target mode (XEEN_VOLLEY_ONE 0, _CELL 1 a group, _COLUMN 2 every monster in front), the roll, and the
 * CD text's own scope phrase (Phase 203 worded mode 2 three ways). A heal's damage is its HP. */
static const struct {
    uint8_t spell, kind;
    uint16_t damage, type;
    uint8_t mode, lo, hi;
    const char *scope;
} cd_facts[] = {
    {XEEN_SPELL_ACID_SPRAY, K_VOLLEY, 15, XEEN_ATTACK_POISON, 2, 0, 0, "All in front"},          /* 3AB7C */
    {XEEN_SPELL_COLD_RAY, K_VOLLEY, COMPUTED, XEEN_ATTACK_COLD, 2, 2, 4, "All visible"},          /* 3AB9F */
    {XEEN_SPELL_CURE_WOUNDS, K_HEAL, 15, 0, 0, 0, 0, NULL},                                       /* 39E25 */
    {XEEN_SPELL_DANCING_SWORD, K_VOLLEY, COMPUTED, XEEN_ATTACK_PHYSICAL, 1, 6, 14, "Group"},      /* 3B350 */
    {XEEN_SPELL_DEADLY_SWARM, K_VOLLEY, 40, XEEN_ATTACK_PHYSICAL, 1, 0, 0, "Group"},             /* 3AC65 */
    {XEEN_SPELL_ELEMENTAL_STORM, K_STORM, 150, COMPUTED, 2, 2, 5, "All in front"},               /* 3B4BB */
    {XEEN_SPELL_ENERGY_BLAST, K_VOLLEY, COMPUTED, XEEN_ATTACK_ENERGY, 0, 2, 6, "One monster"},    /* 39EC4 */
    {XEEN_SPELL_FANTASTIC_FREEZE, K_VOLLEY, 40, XEEN_ATTACK_COLD, 1, 0, 0, "Group"},             /* 3B21A */
    {XEEN_SPELL_FIERY_FLAIL, K_VOLLEY, 100, XEEN_ATTACK_FIRE, 0, 0, 0, "One monster"},           /* 3AF5F */
    {XEEN_SPELL_FIRE_BALL, K_VOLLEY, COMPUTED, XEEN_ATTACK_FIRE, 1, 3, 7, "Group"},               /* 3A97F */
    {XEEN_SPELL_FIRST_AID, K_HEAL, 6, 0, 0, 0, 0, NULL},                                          /* 39D35 */
    {XEEN_SPELL_FLYING_FIST, K_VOLLEY, 6, XEEN_ATTACK_PHYSICAL, 0, 0, 0, "One monster"},          /* 39DA2 */
    {XEEN_SPELL_FROST_BITE, K_VOLLEY, 35, XEEN_ATTACK_COLD, 0, 0, 0, "One monster"},              /* 3B7EC */
    {XEEN_SPELL_HEROISM, K_HEROISM, 0, 0, 0, 0, 0, NULL},                                         /* 3A58D */
    {XEEN_SPELL_INCINERATE, K_VOLLEY, 250, XEEN_ATTACK_FIRE, 0, 0, 0, "One monster"},             /* 3B84D */
    {XEEN_SPELL_INFERNO, K_VOLLEY, 250, XEEN_ATTACK_FIRE, 1, 0, 0, "Group"},                      /* 3B603 */
    {XEEN_SPELL_LIGHTNING_BOLT, K_VOLLEY, COMPUTED, XEEN_ATTACK_ELECTRICITY, 1, 4, 6, "Group"},   /* 3A54B */
    {XEEN_SPELL_MEGA_VOLTS, K_VOLLEY, 150, XEEN_ATTACK_ELECTRICITY, 1, 0, 0, "Group"},           /* 3B5E0 */
    {XEEN_SPELL_MOON_RAY, K_MOON, 30, XEEN_ATTACK_ENERGY, 2, 0, 0, "All in sight"},              /* 3B3BE */
    {XEEN_SPELL_NATURES_CURE, K_HEAL, 25, 0, 0, 0, 0, NULL},                                      /* 3A4DE */
    {XEEN_SPELL_PAIN, K_VOLLEY, 8, XEEN_ATTACK_PHYSICAL, 1, 0, 0, "Group"},                       /* 39F29 */
    {XEEN_SPELL_POISON_VOLLEY, K_POISON_VOLLEY, 10, POISON_VOLLEY_TYPE, 2, 0, 0, "Each member"}, /* 3B903 */
    {XEEN_SPELL_POWER_CURE, K_POWER_CURE, 0, 0, 0, 2, 12, NULL},                                  /* 3A450 */
    {XEEN_SPELL_PRISMATIC_LIGHT, K_PRISM, 80, COMPUTED, 2, 0, 6, "All in front"},                /* 3B392 */
    {XEEN_SPELL_STAR_BURST, K_VOLLEY, 500, XEEN_ATTACK_FIRE, 2, 0, 0, "All in front"},           /* 3B66C */
    {XEEN_SPELL_SUN_RAY, K_VOLLEY, 200, XEEN_ATTACK_ENERGY, 2, 0, 0, "All in front"},            /* 3B626 */
    {XEEN_SPELL_SUPPRESS_DISEASE, K_CLEARS, 0, 0, 0, 0, 0, NULL},                                 /* #67 */
    {XEEN_SPELL_SUPPRESS_POISON, K_CLEARS, 0, 0, 0, 0, 0, NULL},                                  /* #68 */
    {XEEN_SPELL_TOXIC_CLOUD, K_VOLLEY, 10, XEEN_ATTACK_POISON, 1, 0, 0, "Group"},                 /* 39F4C */
};
#define CD_FACTS (sizeof cd_facts / sizeof *cd_facts)

/* The scope of a target mode whose mod value differs from the CD's (the CD texts' phrases by mode). */
static const char *const generic_scope[3] = {"One monster", "Group", "All in front"};

/* An attack type's word (the CD texts' words: Physical .. Energy, Poison Volley's Poison). */
static const char *type_word(unsigned type)
{
    static const char *const words[7] = {"Physical", "Magic", "Fire", "Electric", "Cold", "Poison", "Energy"};
    return type < 7u ? words[type] : type == POISON_VOLLEY_TYPE ? "Poison" : NULL;
}

static int find(unsigned spell)
{
    for (unsigned i = 0; i < CD_FACTS; ++i) {
        if (cd_facts[i].spell == spell) {
            return (int)i;
        }
    }
    return -1;
}

int xeen_mod_spell_text_templated(unsigned spell)
{
    return find(spell) >= 0;
}

/* A glyph's width in the reduced font (texts.inc's generator: a space 3, else the width table at 1000h + (c|80h)). */
static unsigned glyph_width(const uint8_t *font, unsigned char c)
{
    return c == ' ' ? 3u : font[0x1000u + (unsigned)(c | 0x80u)];
}
static unsigned text_width(const uint8_t *font, const char *s, size_t n)
{
    unsigned w = 0;
    for (size_t k = 0; k < n; ++k) {
        w += glyph_width(font, (unsigned char)s[k]);
    }
    return w;
}
/* SENTENCE's words broken into lines as texts.inc's generator does (greedy, a line at most WIDTH pixels, at most
 * LINES lines; a word wider than a line fails) into OUT. 1, or 0 when it does not fit. */
static int wrap(const uint8_t *font, const char *sentence, char *out, size_t n)
{
    size_t at = 0, line = 0, line_start = 0;
    unsigned lines = 1;
    const char *w = sentence;
    if (!n) {
        return 0;
    }
    out[0] = 0;
    while (*w) {
        const char *end = strchr(w, ' ');
        size_t len = end ? (size_t)(end - w) : strlen(w);
        if (text_width(font, w, len) > XEEN_MOD_SPELL_TEXT_WIDTH) {
            return 0;
        }
        if (line && text_width(font, out + line_start, line) + 3u + text_width(font, w, len) <= XEEN_MOD_SPELL_TEXT_WIDTH) {
            if (at + 1u + len + 1u > n) {
                return 0;
            }
            out[at++] = ' ';
            line += 1u;
        } else if (line) {
            if (++lines > XEEN_MOD_SPELL_TEXT_LINES || at + 1u + len + 1u > n) {
                return 0;
            }
            out[at++] = '\n';
            line_start = at;
            line = 0;
        } else if (at + len + 1u > n) {
            return 0;
        }
        memcpy(out + at, w, len);
        at += len;
        line += len;
        out[at] = 0;
        w += len;
        while (*w == ' ') {
            ++w;
        }
    }
    return 1;
}

/* The condition name C of the DS (its far-pointer table; a text the mod's overlay kept out of its CD slot through the
 * carrier, xeen_rule_text), upper-cased as the CD texts write a condition (DISEASED, PARALYZED, ...), into OUT. */
static void condition_name(const xeen_movement *m, unsigned c, char *out, size_t n)
{
    uint16_t at = xeen_get_le16(m->ds + (uint16_t)(XEEN_DS_CONDITION_NAMES + 4u * c));
    const char *mod = xeen_rule_text(m->mod_mode, at), *s = mod ? mod : (const char *)m->ds + at;
    size_t k = 0;
    for (; k + 1u < n && (unsigned char)s[k] >= 0x20u; ++k) {
        out[k] = (char)(s[k] >= 'a' && s[k] <= 'z' ? s[k] - 'a' + 'A' : s[k]);
    }
    out[k] = 0;
}

/* "Removes A, B and C from one character." for the conditions of CLEARS (bit c: condition c), or, when the names do
 * not fit the box (the owner's pre-approved fallback: the fact omitted), "Removes N conditions from one character."
 * 1, or 0 for no condition. */
int xeen_mod_spell_clears_text(uint16_t clears, const uint8_t *font, const xeen_movement *m, char *out, size_t n)
{
    char sentence[200], name[24];
    size_t at;
    unsigned count = 0, done = 0, c;
    for (c = 0; c < 16u; ++c) {
        count += (clears >> c) & 1u;
    }
    if (!count) {
        return 0;
    }
    at = (size_t)snprintf(sentence, sizeof sentence, "Removes ");
    for (c = 0; c < 16u; ++c) {
        if ((clears >> c) & 1u) {
            condition_name(m, c, name, sizeof name);
            at += (size_t)snprintf(sentence + at, sizeof sentence - at, "%s%s",
                                   !done ? "" : done + 1u == count ? " and " : ", ", name);
            ++done;
        }
    }
    (void)snprintf(sentence + at, sizeof sentence - at, " from one character.");
    if (wrap(font, sentence, out, n)) {
        return 1;
    }
    (void)snprintf(sentence, sizeof sentence, "Removes %u conditions from one character.", count);
    return wrap(font, sentence, out, n);
}

int xeen_mod_spell_text_build(unsigned mode, unsigned spell, const uint8_t *font, const xeen_movement *m, char *out,
                              size_t n)
{
    int i = find(spell);
    const xeen_mod_volley *r;
    char sentence[160];
    unsigned damage, type, vmode, lo, hi;
    const char *scope;
    if (i < 0 || !font || !out || !n) {
        return 0;
    }
    r = xeen_rule_volley(mode, spell);
    damage = r ? r->damage : cd_facts[i].damage;
    type = r ? r->type : cd_facts[i].type;
    vmode = r ? r->mode : cd_facts[i].mode;
    lo = r ? r->roll_lo : cd_facts[i].lo;
    hi = r ? r->roll_hi : cd_facts[i].hi;
    scope = vmode == cd_facts[i].mode ? cd_facts[i].scope : vmode < 3u ? generic_scope[vmode] : NULL;
    switch (cd_facts[i].kind) {
        case K_VOLLEY:
            if (!scope || !type_word(type)) {
                return 0;
            }
            if (damage == COMPUTED) {
                (void)snprintf(sentence, sizeof sentence, "%s: %u-%u %s damage per caster level.", scope, lo, hi,
                               type_word(type));
            } else {
                (void)snprintf(sentence, sizeof sentence, "%s: %u %s damage%s.", scope, damage, type_word(type),
                               vmode ? " each" : "");
            }
            break;
        case K_STORM:
        case K_PRISM:
            if (!scope || damage == COMPUTED) {
                return 0;
            }
            (void)snprintf(sentence, sizeof sentence, "%s: %u damage each, random %s.", scope, damage,
                           cd_facts[i].kind == K_STORM ? "element" : "type");
            break;
        case K_MOON:
            if (!scope || !type_word(type) || damage == COMPUTED) {
                return 0;
            }
            (void)snprintf(sentence, sizeof sentence, "%s: %u %s. Each member healed 1-%u.", scope, damage,
                           type_word(type), (unsigned)xeen_rule_moon_ray_heal_max(mode));
            break;
        case K_POISON_VOLLEY:
            if (damage == COMPUTED || !type_word(type)) {
                return 0;
            }
            (void)snprintf(sentence, sizeof sentence, "%s: 1 arrow, %u %s to the monster hit.", cd_facts[i].scope,
                           damage, type_word(type));
            break;
        case K_HEAL:
            (void)snprintf(sentence, sizeof sentence, "Heals one character %u HP.",
                           (unsigned)xeen_rule_heal_hp(mode, spell, cd_facts[i].damage));
            break;
        case K_POWER_CURE: {
            uint16_t plo, phi;
            xeen_rule_power_cure_roll(mode, &plo, &phi);
            (void)snprintf(sentence, sizeof sentence, "Heals one character %u-%u HP per caster level.", (unsigned)plo,
                           (unsigned)phi);
            break;
        }
        case K_HEROISM: {
            /* the CD's value is the caster's level; a constant (the mod's) is the same at levels 1 and 2 */
            uint8_t at1 = xeen_rule_heroism_value(mode, 1u), at2 = xeen_rule_heroism_value(mode, 2u);
            if (at1 == at2) {
                (void)snprintf(sentence, sizeof sentence, "Party weapon to-hit +%u.", (unsigned)at1);
            } else {
                (void)snprintf(sentence, sizeof sentence, "Party weapon to-hit +1 per caster level.");
            }
            break;
        }
        default: /* K_CLEARS: the mod's cleared conditions; mode 0 has none (the CD's suppression: its own text) */
            return m && xeen_mod_spell_clears_text(xeen_rule_condition_clears(mode, spell), font, m, out, n);
    }
    return wrap(font, sentence, out, n);
}

int xeen_mod_spell_text_holds(unsigned mode, unsigned spell)
{
    const xeen_mod_addon_facts *f = xeen_mod_addon_facts_of(mode);
    if (!f || spell >= XEEN_MOD_ADDON_SPELLS) {
        return 0;
    }
    return f->handler_equal[spell] || spell == XEEN_SPELL_DAY_OF_PROTECTION || spell == XEEN_SPELL_DETECT_MONSTER ||
           spell == XEEN_SPELL_LLOYDS_BEACON || spell == XEEN_SPELL_TOWN_PORTAL ||
           spell == XEEN_SPELL_PROTECTION_FROM_ELEMENTS;
}

int xeen_rule_addon_spell_target(unsigned mode, unsigned spell, int cd_target)
{
    const xeen_mod_volley *r = xeen_rule_volley(mode, spell);
    return cd_target >= 0 && r ? (int)r->mode : cd_target;
}

const char *xeen_rule_addon_spell_text(unsigned mode, unsigned spell, const char *cd_text, const uint8_t *font,
                                       const xeen_movement *m, char *out, size_t n)
{
    if (mode == XEEN_MOD_MODE_NONE) {
        return cd_text;
    }
    if (xeen_mod_spell_text_templated(spell)) {
        return xeen_mod_spell_text_build(mode, spell, font, m, out, n) ? out : NULL;
    }
    return xeen_mod_spell_text_holds(mode, spell) ? cd_text : NULL;
}
