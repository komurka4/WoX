#ifndef XEEN_MOD_MOD_RULES_H
#define XEEN_MOD_MOD_RULES_H
/*
 * Mod Phase 003 (AGENTS.md section 1B; branch Ludmeister-Monster-Spawn-Mod only): the native mod-rules carrier.
 *
 * Shared gameplay code sees mod mode through one byte, xeen_movement.mod_mode (xeen/movement.h, in the structure's
 * former tail padding: its size and every field offset are unchanged): 0 in every CD and floppy game, so each variant
 * point takes the CD/floppy value it always had; XEEN_MOD_MODE_LUDMEISTER only on the mod's developer/test path
 * (xeen_mod_developer_movement, xeen_game_set_mod_mode; the session gate stays closed), set after
 * xeen_mod_rules_establish has checked every rule against its instruction in the user's mod image.
 *
 * The rules are native constants of the mod's own code (section 1B allows such a constant in native code), owned by
 * src/mod/mod_rules_table.c (the one definition: the lookups below and the image check read it). Data values come from
 * the mod data overlay (xeen/mod/mod_overlay.h), never from here.
 *
 * Addresses are mod analysis addresses (10000h + mod image offset), NOT CD or floppy addresses; the CD instruction each
 * reproduces is named in brackets. Evidence: tools/mod/time_census.py, docs/mod/phases/MODPHASE003_*.md.
 *
 * This header and xeen/mod/mod.h are the only mod headers shared code may include (tests/test_mod_phase001.py).
 */
#include "xeen/spells.h"
#include <stddef.h>
#include <stdint.h>

enum { XEEN_MOD_MODE_NONE = 0, XEEN_MOD_MODE_LUDMEISTER = 1 };

typedef struct xeen_mod_rules {
    /* Batch 003: Time. */
    uint16_t outdoor_step_minutes; /* 27F37 mov ax, 3 (CD 28186 mov ax, 0Ah): clock_begin's charge outdoors */
    uint16_t visit_minutes;        /* 27E89 add word [F87E], 3Ch (CD 280CE add [F628], 5A0h): a location exit's own
                                      charge, added to the visit's charge before 30CF3 (the temple's 1440 unchanged) */
    uint16_t training_minutes;     /* 2536F push 168h (CD 2558C push 5A0h): a member's first training of a visit */
    uint16_t days_per_year;        /* 304B8 cmp ax, 0F0h (CD 30D11 cmp ax, 64h): the clock's day wrap */
    /* 304BD C6 2E 56 F2 00 (CD 30D16 sub word [EFF0], 64h): the mod's wrap is the undefined encoding C6 /5. Owner
     * decision Q8 (2026-12-03, after Mod Phase 003; AGENTS.md section 1A): it is reproduced as DOSBox executes it,
     * mov byte [day], 0 (the day's low byte cleared: day 240 -> 0), then 304C2 inc word [F258] (the year); a 286+
     * CPU and Unicorn would raise invalid opcode. The image check keeps the bytes (they establish the site; the
     * approval establishes the semantics). Implemented in Mod Phase 004 (gameplay_tick.c day_wrap). */
    uint8_t year_wrap_clears_day_low_byte;
    /* Batch 004 (Mod Phase 004; tools/mod/batch004_census.py): the training grounds' top levels, 271AE's cases in
     * their order: Clouds map 28, map 30, any other town (mod 26FB2 / 26FB9 / 26FC0 mov byte [F8A2], 0Fh / 32h / 50h;
     * CD 271F8 / 271FF / 27206: 10, 15, 20); Darkside map 29, 31, 37, any other (map 29 unchanged, 30; mod 26F8C /
     * 26F93 / 26F9A: 64h / 0FAh / 0A0h; CD 271D2 / 271D9 / 271E0: 50, 200, 100). */
    uint8_t training_top_clouds[3];
    uint8_t training_top_darkside[4];
    /* The unlock's experience: mod 16FB1 mov ax, dx; 16FB3 imul ax, ax, 19h: 25 x the door's lock, the member's level
     * (still read by 16FA3's call) dropped (CD 171A5 imul dx; 171A7 imul ax, ax, 0Ah: level x lock x 10). */
    uint16_t unlock_experience_per_lock;
    /* Batch 005 (Mod Phase 005; tools/mod/batch005_census.py). The equip routine (mod 41BCE, CD 424C3) and the ware
     * icons (mod 43CEE, CD 445E5) give an item its slot by its id with the same limits:
     * - a weapon up to this id takes one hand: mod 41C02 / 43D2D cmp dx|bx, 12h (CD 424F7 / 44624: 11h); 30..33 a
     *   missile weapon and the rest both hands as the CD's (unchanged instructions);
     * - armour by the last id of each slot, body, shield, helm, boots, cloak (above: gauntlets): mod 41D62 / 43D88
     *   cmp 5; jg, 41DB5 / 43DA0 cmp 7; jg, 41E2A / 43DB8 cmp 9; jg, 41E5F / 43DD0 cmp 0Bh; jg, 41E91 / 43DE8
     *   cmp 0Ch; jg. The CD's 42655 cmp 7; jg, 426A8 cmp 8; jne, 4271D cmp 9; jne, 42752 cmp 0Ah; jne, 42784 cmp
     *   0Ch; jg (44680.. the same): each equality test follows a greater-than test of the id one below, so the CD's
     *   limits are 7, 8, 9, 10, 12 in the same reading. The class is tested for the body and shield ids. */
    uint8_t one_handed_weapon_last;
    uint8_t armor_slot_last[5];
    /* The rings: a ring is refused while more than this many are worn (the row itself counted when worn): mod 41F31
     * cmp cx, 3 (CD 42824 cmp cx, 1: two rings; the mod's four). The medals' 4289A cmp cx, 1 is unchanged. */
    uint8_t rings_worn_limit;
    /* The amulet's conflict test looks for a row worn in this slot: mod 41FD7 cmp byte [bx+0F1h], 0Fh (CD 428C9:
     * 0Bh, the amulet's own slot); the slot written stays 0Bh (mod 41FF6), so in the mod no amulet ever conflicts
     * with another ("any number of amulets") unless a row already holds slot 0Fh. */
    uint8_t amulet_conflict_slot;
    /* The armour breaks when the member's HP after the damage is at or below this: mod 29DCA cmp word [bx+156h],
     * -50h (CD 2A161 cmp ..., -0Ah); the death break is unchanged. */
    int16_t armor_break_hp;
    /* Batch 006 (Mod Phase 006; tools/mod/batch006_census.py, each spell's handler paired through the two programs'
     * own dispatch tables, CS:281B in the CD's Cast dialog 3D8C1, mod 3D304). The attack spells' volleys and Use's
     * two item volleys (xeen_mod_volley rows below); the heals; Moon Ray's party heal; Protection from Elements;
     * Heroism; Day of Protection. Every other handler and every cost, gem, readiness and list reader is unchanged code
     * (the overlay's DS tables are their mod data). */
    const struct xeen_mod_volley *volleys;
    uint8_t volley_count;
    /* The heals' HP through 3977A: First Aid mod 3947D push 0Ah (CD 39D90: 6), Cure Wounds mod 3956D push 24h (CD
     * 39E80: 0Fh), Nature's Cure mod 39C29 push 7Dh (CD 3A539: 19h). */
    uint16_t first_aid_hp, cure_wounds_hp, natures_cure_hp;
    /* Power Cure's random(lo, hi) x the caster's level: mod 39B9B push 0Ah / push 6 (CD 3A4AB: 0Ch / 2). */
    uint8_t power_cure_roll[2];
    /* Moon Ray's party heal, member by member: the sound mod 3AAD3 push 64h (CD 3B3E1: 1Eh) and random(1, hi) mod
     * 3AADB push 64h / push 1 (CD 3B3E9: 1Eh). Effect 100 is a cue inside the effect drivers' 181-entry cue tables. */
    uint8_t moon_ray_sound, moon_ray_heal_max;
    /* Protection from Elements: the caster's level x 2 + this (at most 200): mod 396EC add ax, 0 (CD 39FFF: 5). */
    uint16_t protection_bonus;
    /* Heroism: the effect byte EDA6 set to this constant after the sound, the caster's level no longer read: mod
     * 39C85 mov byte [F00C], 0Ah (CD 3A595..3A5A5: 2C909 of 9800, mov [EDA6], al). 0 would keep the CD rule. */
    uint8_t heroism_value;
    /* Day of Protection (mod 3AE52..3AE87, CD 3B764..3B799): Walk on Water, Holy Bonus and Bless = the caster's level
     * (AL); the four protection WORDS written as bytes (mod 3AE6B..3AE74 mov byte [F268|F266|F264|F262], al: the high
     * bytes kept; CD 3B782.. mov word .., ax with AH 0); Heroism the constant below (mod 3AE77 mov byte [F00C], 5; CD
     * the level); the light word = AX, the level's whole 16-bit sum (mod 3AE7C mov word [F25E], ax, no mov ah, 0).
     * 0 would keep the CD rule. */
    uint8_t day_of_protection_heroism;
    /* Batch 007 (Mod Phase 007; tools/mod/batch007_census.py, both handlers paired through the dispatch tables): the
     * CD's Suppress Disease (#67, CD 3A178) and Suppress Poison (#68, CD 39F6F) lower the condition's level
     * (game_cast_party.c suppress_condition); the mod's handlers (renamed in its spells.xen) instead clear condition
     * bytes, unconditionally, after "On Who?" and before the CD's unchanged tail (1880E(14h), 3977A(member, 0),
     * 2ABB8(1)): #67 mod 39899..398AB mov byte es:[bx+144h|148h|14Ch|14Dh], 0 (heart broken, insane, depressed,
     * confused), 398B1 jmp 398C0; #68 mod 39690 mov byte es:[bx+143h], 0 (cursed), 39696 jmp 396B7. The CD's
     * suppression bytes remain behind the jumps, unreachable (no transfer, table entry or pointer reaches them: the
     * census's reachability walk and cross-reference scan). No Use power reaches either handler (CD, mod, floppy). */
    struct xeen_mod_condition_spell {
        uint8_t spell;         /* XEEN_SPELL_SUPPRESS_DISEASE or _POISON (the CD's names) */
        uint16_t clears;       /* bit c: condition byte c (xeen_condition) set to 0 */
        uint32_t entry;        /* the handler the mod's dispatch table gives the spell */
        uint32_t at_clears;    /* the first clear; the others follow in ascending condition order */
        uint32_t at_tail;      /* the jump's target: the CD's tail (push 14h; lcall 1880E; ...) */
    } condition_spells[2];
    /* Batch 009 (Mod Phase 007; tools/mod/batch009_census.py). The day change (mod 304CE..304E8, CD 30D27..30D41) is
     * the CD's (a branch relaxation); its blacksmith wares (mod 4142A, CD 41D20) and the item generator (mod 2FD8C, CD
     * 305E8) changed. The wares (xeen_mod_wares) and the generator's item ranges (xeen_mod_item_ranges) below. */
    const struct xeen_mod_wares *wares;
    const struct xeen_mod_item_ranges *items;
    /* The item cost (mod 466C8, CD 46FBD), in each of its three equipment copies (weapon, armour, accessory): the
     * first metal (37) costs the base / this (mod 4678D / 46911 / 46A8B push 5; CD 47082.. push 0Ah: a tenth) and the
     * fourth (40) the base + base / 2 (mod 467C3 / 46947 / 46AC1 mov cl, 1 and 467CA.. add/adc; CD 470B8.. mov cl, 2
     * and sub/sbb: the base - base / 4). 0 would keep the CD's. The Fix divisor is data (far 46E1, the data view). */
    uint8_t first_metal_price_divisor;
    uint8_t fourth_metal_adds_half;
    /* Mod Phase 008 (W2; found by the first connected mod fight, whose saving-throw draws' bounds differed): the saving
     * throw (mod 370E4, CD 37A02; combat.c xeen_combat_save_threshold, shared by combat and the clock's conditions)
     * draws 1..threshold + this bound: the general save's (mod 37120 add ax, 32h; CD 37A3E add ax, 14h: 20) and an
     * attack type's (mod 37224 add ax, 32h; CD 37B42 add ax, 28h: 40); the thresholds' code is the CD's. 0 would keep
     * the CD's. Appended last: no earlier field moved. */
    uint8_t save_general_bound;
    uint8_t save_type_bound;
    /* Mod Phase 008 (batch 010; tools/mod/batch010_census.py, the Phase 406 changed groups no batch had covered):
     * - the hit effects' draw scale (CD 3667D, combat.c's XEEN_HIT_SCALE: 5 below 10, 0 below 100, else 8000h of the
     *   32-bit amount the callers push): the mod's routine 35D52 ignores the pushed amount and reads the registers its
     *   unchanged callers leave (xeen_mod_hit_scale); nonzero: the mod's form;
     * - the guardians' destination for map 19's key (CD 3453A/3453F mov [bp-0Eh], 79h; mov [bp-10h], 12h: map 121, x
     *   18; mod 33C02/33C07: map 122, x 20; y 0 and the facing unchanged, the map-side byte still set first in Clouds);
     *   0 would keep the CD's. Appended last: no earlier field moved. */
    uint8_t hit_scale_octaves;
    uint8_t guard_key19_map;
    uint8_t guard_key19_x;
} xeen_mod_rules;

/* Batch 009: the blacksmith wares (mod 4142A; CD 41D20). Each town slot 0..3 of a world gets, for each count row, that
 * row's count of generated items (the counts far 5815:4 / 5815:14 are the CD's in the mod: unchanged data), at most
 * CATEGORY_LIMIT a category (mod 41503 / 4174B cmp word ss:[bx], 9; CD 41DF9 / 42041: 8; the table's 9 rows). The item
 * level: Clouds slot + CLOUDS_SLOT_BIAS for every row (mod 414EA mov ax, di; add ax, 2; CD 41DE0 the row + 1);
 * Darkside the row + DARK_BASE[slot] over DARK_ROWS rows (mod 41727..41735: 1, 3, 4, 5; 41933 cmp [bp-4], 7; CD
 * 4201D..42028: 1, 1, 3, 3 over 4 rows). The mod's Darkside rows 4..6 read count bytes 5815:24..2F, zero in the image
 * (checked): they generate nothing; no row reaches an item level above 7. */
typedef struct xeen_mod_wares {
    uint8_t category_limit;
    uint8_t clouds_slot_bias;  /* 0: the CD's row + 1 */
    uint8_t dark_rows;
    uint8_t dark_base[4];
    uint32_t at_limit[2], at_clouds_level, at_dark_level, at_dark_rows;
} xeen_mod_wares;
/* Batch 009: a row of the generator's sub-kind tables (items.c's own row type): a sub-kind roll at most SUB_LIMIT
 * gives CATEGORY and an id drawn from LOW..HIGH, or LOW == HIGH that id, not drawn. */
typedef struct xeen_mod_item_row {
    uint16_t sub_limit;
    uint8_t category, low, high;
} xeen_mod_item_row;
/* Batch 009: the generator's item ranges (mod 2FE29..2FF22; CD 30685..3077D): the weapons by sub-kind roll at level 1
 * and at levels 2..7 (the mod's thresholds 20/50/75 at levels 2..7: mod 2FE6C / 2FE73 / 2FE7A cmp dx; level 1 keeps
 * 30/60/85: 2FE36 / 2FE40 / 2FE4C; ids 1..6, 7..18, 19..29, 30..33: mod 2FE3B, 2FE45/47, 2FE7F/81, 2FE86/88), the
 * armour drawn at level 1 and below kind 61 (1..ARMOR_HIGH: mod 2FE9A push 0Dh; CD 306F6 push 7), the fixed armour
 * above sub-kind 70 (mod 2FE9F 7; CD 306FB 8) and the other rows above kind 60 (mod 2FEA7..2FF20: fixed armour 6 and
 * 12, drawn 8..11; CD 9, 10, 11..12). */
typedef struct xeen_mod_item_ranges {
    const xeen_mod_item_row *weapons_level1, *weapons, *others;
    uint8_t armor_high, armor_fixed;
} xeen_mod_item_ranges;

/* Batch 006: an attack volley's arguments (game_cast_attack.c cast_volley's: 9730 damage, 972E type, 972C mode, the
 * 1880E effect, the 281A7 icon) and the handler's random(lo, hi) before 2C909, as the mod's handler sets them; with
 * each instruction's mod analysis address for the image check (0: the handler has no such instruction). KEY is the
 * spell (XEEN_SPELL_*), or XEEN_MOD_VOLLEY_USE + the power for Use's own item volleys (powers 33 and 64, which call
 * mod 39CA7 / 3AB86, CD 3A5B7 / 3B498, with no dispatch entry). */
enum {
    XEEN_MOD_VOLLEY_USE = 0x100,
    XEEN_MOD_VOLLEY_COMPUTED = 0xffff, /* damage: the roll x the caster's level (the CD's formula); type: the roll */
    XEEN_MOD_VOLLEY_NO_FX = -1,        /* no 1880E call (Frost Bite) */
    XEEN_MOD_VOLLEY_TABLE_FX = -2      /* the effect and icon from the far tables (Elemental Storm), unchanged */
};
typedef struct xeen_mod_volley {
    uint16_t key;
    uint16_t damage;                /* or XEEN_MOD_VOLLEY_COMPUTED */
    uint16_t type;                  /* or XEEN_MOD_VOLLEY_COMPUTED */
    uint8_t mode;
    int16_t fx;                     /* or XEEN_MOD_VOLLEY_NO_FX / _TABLE_FX */
    uint8_t icon;                   /* ignored with XEEN_MOD_VOLLEY_TABLE_FX */
    uint8_t roll_lo, roll_hi;       /* 0, 0: no roll */
    uint32_t entry;                 /* the handler the mod's dispatch table (or Use's) gives KEY */
    uint32_t at_damage, at_type, at_mode, at_fx, at_icon, at_roll;
} xeen_mod_volley;

/* The Ludmeister mod's rules (src/mod/mod_rules_table.c). */
extern const xeen_mod_rules xeen_mod_ludmeister_rules;

/* The rules of mod mode MODE (a movement's mod_mode), or NULL for XEEN_MOD_MODE_NONE (every CD and floppy game). */
static inline const xeen_mod_rules *xeen_mod_rules_of(unsigned mode)
{
    return mode == XEEN_MOD_MODE_LUDMEISTER ? &xeen_mod_ludmeister_rules : NULL;
}

/* The variant points' lookups: the value of MODE's rules or, for XEEN_MOD_MODE_NONE, the CD/floppy value at the CD
 * instruction named. Shared code reads the rules only through these. */
static inline uint16_t xeen_rule_outdoor_step_minutes(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->outdoor_step_minutes : 10u; /* CD 28186 mov ax, 0Ah */
}
static inline uint16_t xeen_rule_visit_minutes(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->visit_minutes : 0x5a0u; /* CD 280CE add [F628], 5A0h */
}
static inline uint16_t xeen_rule_training_minutes(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->training_minutes : 1440u; /* CD 2558C push 5A0h */
}
static inline uint16_t xeen_rule_days_per_year(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->days_per_year : 100u; /* CD 30D11 cmp ax, 64h */
}
/* The day after the year's wrap of DAY (at or past the year's length): mod mode's DOSBox reading of 304BD (Q8), the
 * low byte cleared; the CD's 30D16 sub word [EFF0], 64h otherwise. */
static inline uint16_t xeen_rule_year_wrap_day(unsigned mode, uint16_t day)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r && r->year_wrap_clears_day_low_byte ? (uint16_t)(day & 0xff00u) : (uint16_t)(day - 100u);
}
/* Batch 009: the wares' rules of MODE, or NULL (mode 0: the CD's, items.c's constants). */
static inline const xeen_mod_wares *xeen_rule_wares(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->wares : NULL;
}
/* Batch 009: the generator's item ranges of MODE, or NULL (mode 0: items.c's CD tables). */
static inline const xeen_mod_item_ranges *xeen_rule_item_ranges(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->items : NULL;
}
/* Batch 009: the price of an equipment BASE with the first (FOURTH 0) or the fourth metal (FOURTH 1): the CD's base /
 * 10 and base - base / 4 (an arithmetic shift of the non-negative 32-bit base: CD 47082, 470B2) in mode 0. */
static inline int32_t xeen_rule_metal_price(unsigned mode, int32_t base, int fourth)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    if (!fourth) {
        return base / (r && r->first_metal_price_divisor ? r->first_metal_price_divisor : 10);
    }
    return r && r->fourth_metal_adds_half ? base + (base >> 1) : base - (base >> 2);
}

/* Batch 004: the training grounds' top levels of MODE (xeen_mod_rules' case order), the CD's in mode 0. */
static inline const uint8_t *xeen_rule_training_top_clouds(unsigned mode)
{
    static const uint8_t cd[3] = {10u, 15u, 20u}; /* CD 271F8, 271FF, 27206 */
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->training_top_clouds : cd;
}
static inline const uint8_t *xeen_rule_training_top_darkside(unsigned mode)
{
    static const uint8_t cd[4] = {30u, 50u, 200u, 100u}; /* map 29 (the mod's too); CD 271D2, 271D9, 271E0 */
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->training_top_darkside : cd;
}
/* Batch 004: the unlock's experience for a member of LEVEL at a door of LOCK, as the 16-bit word the program adds:
 * mode 0 level x lock x 10 (CD 171A5..171A7), mod mode lock x 25 (mod 16FB1..16FB3). */
static inline uint16_t xeen_rule_unlock_experience(unsigned mode, uint16_t level, uint16_t lock)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? (uint16_t)(lock * r->unlock_experience_per_lock) : (uint16_t)((uint16_t)(level * lock) * 10u);
}

/* Batch 005: the item slots' limits of MODE (xeen_mod_rules); the CD's in mode 0. */
static inline unsigned xeen_rule_one_handed_weapon_last(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->one_handed_weapon_last : 17u; /* CD 424F7 / 44624 cmp 11h */
}
static inline const uint8_t *xeen_rule_armor_slot_last(unsigned mode)
{
    static const uint8_t cd[5] = {7u, 8u, 9u, 10u, 12u}; /* CD 42655, 426A8, 4271D, 42752, 42784 (44680..) */
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->armor_slot_last : cd;
}
static inline unsigned xeen_rule_rings_worn_limit(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->rings_worn_limit : 1u; /* CD 42824 cmp cx, 1 */
}
static inline uint8_t xeen_rule_amulet_conflict_slot(unsigned mode, uint8_t amulet_slot)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->amulet_conflict_slot : amulet_slot; /* CD 428C9: the slot written */
}
static inline int16_t xeen_rule_armor_break_hp(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->armor_break_hp : (int16_t)-10; /* CD 2A161 cmp ..., -0Ah */
}
/* Batch 006: the mod's volley row of KEY (a spell, or XEEN_MOD_VOLLEY_USE + a Use power), or NULL: mode 0, and every
 * attack spell the mod left unchanged (the caller's CD arguments stand). */
static inline const xeen_mod_volley *xeen_rule_volley(unsigned mode, unsigned key)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    for (unsigned i = 0; r && i < r->volley_count; ++i) {
        if (r->volleys[i].key == key) {
            return &r->volleys[i];
        }
    }
    return NULL;
}
/* The heal's HP of SPELL (First Aid, Cure Wounds, Nature's Cure): CD_HP in mode 0. */
static inline uint16_t xeen_rule_heal_hp(unsigned mode, unsigned spell, uint16_t cd_hp)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    if (!r) {
        return cd_hp;
    }
    return spell == XEEN_SPELL_FIRST_AID      ? r->first_aid_hp
           : spell == XEEN_SPELL_CURE_WOUNDS  ? r->cure_wounds_hp
           : spell == XEEN_SPELL_NATURES_CURE ? r->natures_cure_hp
                                              : cd_hp;
}
/* Power Cure's roll bounds (CD 3A4AB: random(2, 12)). */
static inline void xeen_rule_power_cure_roll(unsigned mode, uint16_t *lo, uint16_t *hi)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    *lo = r ? r->power_cure_roll[0] : 2u;
    *hi = r ? r->power_cure_roll[1] : 12u;
}
/* Moon Ray's per-member sound (CD 3B3E1 push 1Eh) and heal maximum (CD 3B3E9 push 1Eh: random(1, 30)). */
static inline uint16_t xeen_rule_moon_ray_sound(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->moon_ray_sound : 30u;
}
static inline uint16_t xeen_rule_moon_ray_heal_max(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->moon_ray_heal_max : 30u;
}
/* Protection from Elements' bonus over the caster's level x 2 (CD 39FFF add ax, 5). */
static inline int xeen_rule_protection_bonus(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? (int)r->protection_bonus : 5;
}
/* Heroism's effect value: the caster's LEVEL's low byte (CD 3A5A5 mov [EDA6], al) or the mod's constant. */
static inline uint8_t xeen_rule_heroism_value(unsigned mode, uint16_t level)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r && r->heroism_value ? r->heroism_value : (uint8_t)level;
}
/* Batch 007: the condition bytes SPELL clears in MODE (bit c: xeen_condition c), or 0: the CD's suppression of the
 * spell's own condition level (mode 0; every spell but #67/#68). */
static inline uint16_t xeen_rule_condition_clears(unsigned mode, unsigned spell)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    for (unsigned i = 0; r && i < sizeof r->condition_spells / sizeof *r->condition_spells; ++i) {
        if (r->condition_spells[i].spell == spell) {
            return r->condition_spells[i].clears;
        }
    }
    return 0u;
}
/* Day of Protection's mod form (its Heroism constant), or 0 for the CD's (3B764: every value the level, AH 0). */
static inline uint8_t xeen_rule_day_of_protection_heroism(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r ? r->day_of_protection_heroism : 0u;
}

/* The saving throw's roll bound over its threshold (combat.c xeen_combat_save_threshold): the general save's (TYPE_SAVE
 * 0) or an attack type's (nonzero); the CD's 20 and 40 (CD 37A3E, 37B42), the mod's own (mod 37120, 37224). */
static inline uint16_t xeen_rule_save_bound(unsigned mode, int type_save)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    uint8_t bound = r ? (type_save ? r->save_type_bound : r->save_general_bound) : 0u;
    return bound ? bound : (type_save ? 40u : 20u);
}

/* Batch 010: whether the hit effects' scale is the mod's form (xeen_mod_hit_scale) rather than the CD's. */
static inline int xeen_rule_hit_scale_octaves(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r && r->hit_scale_octaves;
}
/* The mod's hit scale (mod 35D52): V = AX, or DX when AX is 0; V shifted right by 2, then the loop at 35D65 shifts it
 * right by 1 and takes 2 off the scale (from 14) until V is 0, at least once: 12 for 0..7, 10 for 8..15, 8 for 16..31,
 * 6, 4, 2, 0 for 256..511; a scale of exactly -2 (512..1023) gives 0 and anything lower (1024 and more) 8000h. The
 * callers leave AX the element extra's 16 bits and DX its sign (mod 35FD2: mov ax, [bp-2]; cdq), or AX the damage's
 * high word and DX its low word (mod 3609A): a damage of 65536 or more is scaled by its high word. */
static inline uint16_t xeen_mod_hit_scale(uint16_t ax, uint16_t dx)
{
    uint16_t v = (uint16_t)((ax ? ax : dx) >> 2);
    int16_t scale = 14;
    do {
        v = (uint16_t)(v >> 1);
        scale = (int16_t)(scale - 2);
    } while ((int16_t)v > 0);
    return scale > -2 ? (uint16_t)scale : scale < -2 ? 0x8000u : 0u;
}
/* Batch 010: the guardians' destination map and x for map 19's key (the CD's 121 and 18). */
static inline uint8_t xeen_rule_guard_key19_map(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r && r->guard_key19_map ? r->guard_key19_map : 121u;
}
static inline uint8_t xeen_rule_guard_key19_x(unsigned mode)
{
    const xeen_mod_rules *r = xeen_mod_rules_of(mode);
    return r && r->guard_key19_map ? r->guard_key19_x : 18u;
}

/* Mod Phase 018 (owner decision Q14, 2026-12-06): the policy lookups xeen_rule_spell_addons_on (Q-A, Mod Phase 007) and
 * xeen_rule_cd_data_addons_on (QA2-QA6, Mod Phases 008/009), which turned the seven add-ons whose data was the CD's
 * off in mod mode, are gone: each add-on reads the mod's facts there through its own named lookup
 * (xeen/mod/addon/: addon_facts.h, spell_texts.h, character_facts.h, learning_sites.h; training_preview through
 * xeen_training_top_level_rules; world_map's anchors hold for every mod map, Mod Phase 018 W1). */

/* Mod Phase 009 (rule batch 011; owner decision Q1, 2026-12-03, after Mod Phase 001): the map's event index. The
 * original's index builder (CD 2C6CE, mod 2C33A: the same do/while) indexes each record's header (+1..+4) and
 * advances by its sign-extended length + 1 while the offset is below the stream's size, so a final record whose
 * length runs past the stream but whose header lies inside it is indexed, and the loop then leaves (mod Darkside
 * maze0045.evt: 247 complete records and one at 2043 whose length 83 leaves 29 bytes; 248 records indexed, the loop
 * ends at 2127, no byte past 2073 read: original-byte execution, Mod Phase 009 W1). Every CD and floppy game keeps the
 * native's refusal of such a stream (XE_TRUNCATED; no shipped CD or floppy stream has one). Read by
 * event_records.c::xeen_events_decode_mode and event_exec.c's index validation. Executing such a record stops at the
 * mod's dispatcher (event_exec.c MOD_STOP_PARTIAL_RECORD); none is selectable in the mod's data (it faces 8). */
static inline int xeen_rule_event_partial_final(unsigned mode)
{
    return mode == XEEN_MOD_MODE_LUDMEISTER;
}

/*
 * Mod Phase 004: the mod DATA carrier. The overlay's data that shared readers cannot find in the native DS (the texts
 * longer than their CD slot, xeen_mod_overlay_text; the far tables, xeen_mod_overlay_far) is published as one
 * process-wide READ-ONLY view selected by the same mode byte: the data is a function of the verified mod image (its
 * exact SHA-256), so a mode names exactly one view. Only the developer/test entries (xeen_mod_developer_movement and
 * the developer game, src/mod/) install it, before they set a mode; mode 0 never reads it (every CD and floppy game).
 * Rejected alternative: a pointer on xeen_game (no 8-byte hole: a layout change of the largest structure).
 */
enum {
    XEEN_MOD_FAR_CLASS_SKILL,  /* far 46D0:0000, 10 x U8 (CD 580B: game_creation.c create_class_skill) */
    XEEN_MOD_FAR_RACE_SKILL,   /* far 46D1:0000, 5 x U8 (CD 580C: create_race_skill) */
    XEEN_MOD_FAR_CLASS_SPELLS, /* far 46D3:000A, 40 x U8 (CD 580E:000A: create_spells) */
    /* Mod Phase 007 (batch 008): far 46BF:0000, 40 x U8 (CD 47FA:0000: combat.c hit_sound's power by weapon, read
     * by mod 360D2..36117 as the CD's 369FA..36A4F: the voice pow<n>.voc and the effect 60 + n; 9 entries differ,
     * all within 0..5) */
    XEEN_MOD_FAR_WEAPON_POWER,
    /* Mod Phase 007 (batch 009): the enchantments' (low, high) pairs by tier and level (far 4679:0014, 84 x U8; 4680:0006,
     * 140 x U8; 468A:000A, 28 x U8; CD 47B4:14, 47BB:6, 47C5:A: items.c draw_enchantment, read by mod 300E1.., 301DE..,
     * 30293.. as the CD's 3093B..) and the price divisors (far 46E1:0000, 4 x U8; CD 481C: items.c price_divisor,
     * read by mod 4686A..469EE; the mod's Fix divisor differs) */
    XEEN_MOD_FAR_ELEMENT_PAIRS,
    XEEN_MOD_FAR_ATTRIBUTE_PAIRS,
    XEEN_MOD_FAR_MATERIAL_PAIRS,
    XEEN_MOD_FAR_PRICE_DIVISORS,
    XEEN_MOD_FAR_COUNT
};
typedef struct {
    uint16_t cd_offset;        /* the CD DS offset the native reads the text at, or the far-pointer table entry's own
                                * offset (a text for that entry only: xeen_mod_overlay_span) */
    const char *text;          /* the mod's text (terminated) */
} xeen_mod_text;
typedef struct xeen_mod_data {
    const xeen_mod_text *texts;
    size_t text_count;
    const uint8_t *far[XEEN_MOD_FAR_COUNT];
    size_t far_size[XEEN_MOD_FAR_COUNT];
} xeen_mod_data;
/* The installed view of the Ludmeister mod, or NULL (src/mod/mod_rules_table.c). */
const xeen_mod_data *xeen_mod_ludmeister_data(void);
/* The mod text of MODE for the CD DS offset CD_OFFSET, or NULL (mode 0, or the DS text is live). */
const char *xeen_mod_data_text(const xeen_mod_data *data, uint16_t cd_offset);
static inline const char *xeen_rule_text(unsigned mode, uint16_t cd_offset)
{
    return mode == XEEN_MOD_MODE_LUDMEISTER ? xeen_mod_data_text(xeen_mod_ludmeister_data(), cd_offset) : NULL;
}
/* The far table ID of MODE (SIZE bytes): the mod's in mod mode, CD (the native constant) in mode 0. A mod mode is
 * only ever set with a complete view installed (xeen_mod_data_install refuses an incomplete one; the setters,
 * xeen_mod_developer_movement and xeen_game_set_mod_mode, refuse a mode without it), so the CD fallback of a missing
 * table is unreachable in mod mode (tests/test_mod_phase004.c checks the refusals). */
static inline const uint8_t *xeen_rule_far_table(unsigned mode, unsigned id, const uint8_t *cd, size_t size)
{
    const xeen_mod_data *d = mode == XEEN_MOD_MODE_LUDMEISTER ? xeen_mod_ludmeister_data() : NULL;
    return d && id < XEEN_MOD_FAR_COUNT && d->far[id] && d->far_size[id] >= size ? d->far[id] : cd;
}
/* Whether MODE can be set: mode 0 always, a mod mode only with its complete view installed. */
static inline int xeen_rule_mode_ready(unsigned mode)
{
    const xeen_mod_data *d;
    unsigned id;
    if (mode == XEEN_MOD_MODE_NONE) {
        return 1;
    }
    d = mode == XEEN_MOD_MODE_LUDMEISTER ? xeen_mod_ludmeister_data() : NULL;
    for (id = 0; d && id < XEEN_MOD_FAR_COUNT; ++id) {
        if (!d->far[id]) {
            return 0;
        }
    }
    return d != NULL;
}

#endif
