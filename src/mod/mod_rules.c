/*
 * Mod Phase 003 (AGENTS.md section 1B): the image check of the mod's native rules (xeen/mod/mod_rules.h,
 * mod_rules_table.c) and the developer/test entry that builds a mod-mode movement state (xeen/mod/mod_overlay.h).
 * xeen_mod_rules_establish checks every rule of xeen_mod_ludmeister_rules against its instruction in the user's mod
 * image: a short identifying byte pattern at its mod analysis address (as the profile's code facts), with the rule's
 * own value written into the pattern from the table, so the table and the image must agree. Evidence:
 * tools/mod/time_census.py (every clock site of the mod classified against the CD), docs/mod/phases/MODPHASE003_*.md.
 */
#include "xeen/mod/mod_overlay.h"
#include "xeen/mod/mod_rules.h"
#include "xeen/movement.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOD_ANALYSIS_BASE 0x10000u
#define NO_VALUE 0xffu

/* A rule's instruction: PATTERN (LENGTH bytes) at ADDRESS, with the rule's 16-bit value (little-endian) at byte AT
 * (NO_VALUE: the pattern alone establishes the rule). Each pattern holds enough context (the call that consumes the
 * value; far-call words as the unrelocated image holds them) to fix the instruction's role. */
typedef struct {
    const char *id;
    uint32_t address;
    uint8_t length;
    uint8_t at;
    uint8_t pattern[16];
    uint8_t width; /* Mod Phase 004: the value's bytes at AT (0: the 16-bit word of Mod Phase 003's sites) */
} rule_site;
enum {
    STEP, VISIT, TRAINING, YEAR, WRAP, TOP_C28, TOP_C30, TOP_C, TOP_D29, TOP_D31, TOP_D37, TOP_D, UNLOCK,
    /* Mod Phase 005 (batch 005): the equip routine's and the ware icons' limits, the rings, the amulet, the break */
    HAND_EQ, HAND_WARE, BODY_EQ, SHIELD_EQ, HELM_EQ, BOOTS_EQ, CLOAK_EQ, BODY_WARE, SHIELD_WARE, HELM_WARE, BOOTS_WARE,
    CLOAK_WARE, RINGS, AMULET_TEST, AMULET_WORN, BREAK
};
static const rule_site MOD_RULE_SITES[] = {
    /* mov ax, <step> / jmp / mov ax, 1 / push ax / lcall 1B5E:40F3 (the step charge, mod 2F6D3) */
    [STEP] = {"outdoor_step_minutes", 0x27f37u, 14u, 1u,
              {0xb8, 0, 0, 0xeb, 0x03, 0xb8, 0x01, 0x00, 0x50, 0x9a, 0xf3, 0x40, 0x5e, 0x1b}},
    /* add word [F87E], <visit> / push word [F87E] / lcall 1B5E:4EBA (clock_add, mod 3049A) */
    [VISIT] = {"visit_minutes", 0x27e89u, 15u, 4u,
               {0x81, 0x06, 0x7e, 0xf8, 0, 0, 0xff, 0x36, 0x7e, 0xf8, 0x9a, 0xba, 0x4e, 0x5e, 0x1b}},
    /* push <training> / lcall 1B5E:4EBA (clock_add) */
    [TRAINING] = {"training_minutes", 0x2536fu, 8u, 1u, {0x68, 0, 0, 0x9a, 0xba, 0x4e, 0x5e, 0x1b}},
    /* cmp ax, <days> / jl (the wrap skipped below the year's length) */
    [YEAR] = {"days_per_year", 0x304b8u, 5u, 1u, {0x3d, 0, 0, 0x7c, 0x09}},
    /* the wrap: C6 2E 56 F2 00 (C6 /5, undefined; DOSBox: mov byte [day], 0 (owner Q8); the CD's sub word [day],
     * 64h) / inc word [F258] (the year) */
    [WRAP] = {"year_wrap_clears_day_low_byte", 0x304bdu, 9u, NO_VALUE, {0xc6, 0x2e, 0x56, 0xf2, 0x00, 0xff, 0x06, 0x58, 0xf2}},
    /* Mod Phase 004 (batch 004): the training grounds' top levels, mov byte [F8A2], <level> (271AE's cases; CD F64C) */
    [TOP_C28] = {"training_top_clouds[0]", 0x26fb2u, 5u, 4u, {0xc6, 0x06, 0xa2, 0xf8, 0}, 1u},
    [TOP_C30] = {"training_top_clouds[1]", 0x26fb9u, 5u, 4u, {0xc6, 0x06, 0xa2, 0xf8, 0}, 1u},
    [TOP_C] = {"training_top_clouds[2]", 0x26fc0u, 5u, 4u, {0xc6, 0x06, 0xa2, 0xf8, 0}, 1u},
    [TOP_D29] = {"training_top_darkside[0]", 0x26f85u, 5u, 4u, {0xc6, 0x06, 0xa2, 0xf8, 0}, 1u},
    [TOP_D31] = {"training_top_darkside[1]", 0x26f8cu, 5u, 4u, {0xc6, 0x06, 0xa2, 0xf8, 0}, 1u},
    [TOP_D37] = {"training_top_darkside[2]", 0x26f93u, 5u, 4u, {0xc6, 0x06, 0xa2, 0xf8, 0}, 1u},
    [TOP_D] = {"training_top_darkside[3]", 0x26f9au, 5u, 4u, {0xc6, 0x06, 0xa2, 0xf8, 0}, 1u},
    /* the unlock: mov ax, dx (the level's imul dx dropped) / imul ax, ax, <per lock> */
    [UNLOCK] = {"unlock_experience_per_lock", 0x16fb1u, 5u, 4u, {0x8b, 0xc2, 0x6b, 0xc0, 0}, 1u},
    /* Mod Phase 005 (batch 005): the equip routine's id limits, cmp dx, <last>; jg (each a greater-than test: the
     * CD's 75h jne tests for 8, 9 and 10 became 7Fh jg) with the jump's displacement */
    [HAND_EQ] = {"one_handed_weapon_last (equip)", 0x41c02u, 5u, 2u, {0x83, 0xfa, 0, 0x7f, 0x69}, 1u},
    [HAND_WARE] = {"one_handed_weapon_last (ware icons)", 0x43d2du, 5u, 2u, {0x83, 0xfb, 0, 0x7f, 0x13}, 1u},
    [BODY_EQ] = {"armor_slot_last[0] (equip)", 0x41d62u, 5u, 2u, {0x83, 0xfa, 0, 0x7f, 0x4e}, 1u},
    [SHIELD_EQ] = {"armor_slot_last[1] (equip)", 0x41db5u, 5u, 2u, {0x83, 0xfa, 0, 0x7f, 0x70}, 1u},
    [HELM_EQ] = {"armor_slot_last[2] (equip)", 0x41e2au, 5u, 2u, {0x83, 0xfa, 0, 0x7f, 0x30}, 1u},
    [BOOTS_EQ] = {"armor_slot_last[3] (equip)", 0x41e5fu, 5u, 2u, {0x83, 0xfa, 0, 0x7f, 0x2d}, 1u},
    [CLOAK_EQ] = {"armor_slot_last[4] (equip)", 0x41e91u, 5u, 2u, {0x83, 0xfa, 0, 0x7f, 0x2d}, 1u},
    /* the ware icons' (cmp bx, <last>; jg) */
    [BODY_WARE] = {"armor_slot_last[0] (ware icons)", 0x43d88u, 5u, 2u, {0x83, 0xfb, 0, 0x7f, 0x13}, 1u},
    [SHIELD_WARE] = {"armor_slot_last[1] (ware icons)", 0x43da0u, 5u, 2u, {0x83, 0xfb, 0, 0x7f, 0x13}, 1u},
    [HELM_WARE] = {"armor_slot_last[2] (ware icons)", 0x43db8u, 5u, 2u, {0x83, 0xfb, 0, 0x7f, 0x13}, 1u},
    [BOOTS_WARE] = {"armor_slot_last[3] (ware icons)", 0x43dd0u, 5u, 2u, {0x83, 0xfb, 0, 0x7f, 0x13}, 1u},
    [CLOAK_WARE] = {"armor_slot_last[4] (ware icons)", 0x43de8u, 5u, 2u, {0x83, 0xfb, 0, 0x7f, 0x13}, 1u},
    /* the rings: cmp cx, <limit>; jle (equip when no more are worn) */
    [RINGS] = {"rings_worn_limit", 0x41f31u, 5u, 2u, {0x83, 0xf9, 0, 0x7e, 0x09}, 1u},
    /* the amulet: cmp byte es:[bx + 0F1h], <slot>; jne (the conflict test), and the slot it is given: mov byte
     * es:[bx + 0F1h], 0Bh (the pattern alone: the amulet's slot unchanged) */
    [AMULET_TEST] = {"amulet_conflict_slot", 0x41fd7u, 8u, 5u, {0x26, 0x80, 0xbf, 0xf1, 0x00, 0, 0x75, 0x07}, 1u},
    [AMULET_WORN] = {"amulet_conflict_slot (the slot written)", 0x41ff6u, 6u, NO_VALUE,
                     {0x26, 0xc6, 0x87, 0xf1, 0x00, 0x0b}},
    /* the break: cmp word es:[bx + 156h], <hp> (a signed byte); jg (no break) */
    [BREAK] = {"armor_break_hp", 0x29dcau, 8u, 5u, {0x26, 0x83, 0xbf, 0x56, 0x01, 0, 0x7f, 0x05}, 1u},
};

static int rules_fail(char *why, size_t n, const char *id, const char *what)
{
    if (why && n) {
        (void)snprintf(why, n, "mod rule %s: %s", id, what);
    }
    return 0;
}

/*
 * Mod Phase 006 (batch 006): the spells' instructions. The mod's sound (1880E, mod 185D4 = 07E0:07D4), volley (281A7,
 * mod 27F58 = 17EF:0068) and random (504DA, mod 3F1B8 = 3728:7F38) far calls as the unrelocated image holds them;
 * the volley words at mod DS 99C8 (CD 9730, damage), 99C6 (972E, type), 99C4 (972C, mode). Each instruction is
 * matched with the table's value written in; a row is tied to its spell through the mod's own dispatch table (the
 * Cast dialog's jmp cs:[bx + 2828h] in segment 2B04h, mod 3D304; Use's jmp cs:[bx + 047Dh] in segment 33CEh, mod
 * 43EA5), whose entry is a stub `lcall handler`.
 */
static const uint8_t CALL_SOUND[5] = {0x9a, 0xd4, 0x07, 0xe0, 0x07};
static const uint8_t CALL_VOLLEY[5] = {0x9a, 0x68, 0x00, 0xef, 0x17};
static const uint8_t CALL_RANDOM[5] = {0x9a, 0x38, 0x7f, 0x28, 0x37};

static int bytes_at(const xeen_mod_image *img, uint32_t address, const uint8_t *want, size_t n)
{
    uint32_t at = address - MOD_ANALYSIS_BASE;
    return address >= MOD_ANALYSIS_BASE && (size_t)at + n <= (size_t)img->dgroup * 16u &&
           memcmp(img->image + at, want, n) == 0;
}
/* mov word [DS], VALUE (C7 06 ds value) or, for XEEN_MOD_VOLLEY_COMPUTED, mov [DS], ax (A3 ds). */
static int word_store_at(const xeen_mod_image *img, uint32_t address, uint16_t ds, uint16_t value)
{
    const uint8_t imm[6] = {0xc7, 0x06, (uint8_t)ds, (uint8_t)(ds >> 8), (uint8_t)value, (uint8_t)(value >> 8)},
                  ax[3] = {0xa3, (uint8_t)ds, (uint8_t)(ds >> 8)};
    return value == XEEN_MOD_VOLLEY_COMPUTED ? bytes_at(img, address, ax, sizeof ax)
                                             : bytes_at(img, address, imm, sizeof imm);
}
/* push VALUE (6A, a positive signed byte) followed by the far call CALL. */
static int push_call_at(const xeen_mod_image *img, uint32_t address, unsigned value, const uint8_t *call)
{
    uint8_t want[7] = {0x6a, (uint8_t)value};
    memcpy(want + 2, call, 5);
    return value < 0x80u && bytes_at(img, address, want, sizeof want);
}
/* push HI, push LO, lcall random (random(LO, HI)). */
static int roll_at(const xeen_mod_image *img, uint32_t address, unsigned lo, unsigned hi)
{
    uint8_t want[9] = {0x6a, (uint8_t)hi, 0x6a, (uint8_t)lo};
    memcpy(want + 4, CALL_RANDOM, 5);
    return lo < 0x80u && hi < 0x80u && bytes_at(img, address, want, sizeof want);
}
/* The handler a dispatch table (jmp cs:[bx + TABLE] in code segment SEGMENT) gives entry INDEX: its stub's lcall. */
static uint32_t dispatched(const xeen_mod_image *img, uint16_t segment, uint16_t table, unsigned index)
{
    uint32_t t = segment * 16u + table + 2u * index, stub;
    const uint8_t *p;
    if ((size_t)t + 2u > (size_t)img->dgroup * 16u) {
        return 0;
    }
    stub = segment * 16u + (uint32_t)(img->image[t] | img->image[t + 1u] << 8);
    if ((size_t)stub + 5u > (size_t)img->dgroup * 16u || img->image[stub] != 0x9au) {
        return 0;
    }
    p = img->image + stub;
    return MOD_ANALYSIS_BASE + ((uint32_t)(p[3] | p[4] << 8) * 16u + (uint32_t)(p[1] | p[2] << 8));
}
static int volleys_establish(const xeen_mod_image *img, const xeen_mod_rules *r, char *why, size_t why_size)
{
    /* the dispatch jumps themselves (cmp bx, last; ...; jmp cs:[bx + table]) */
    static const uint8_t SPELL_JUMP[] = {0x83, 0xfb, 0x4b, 0x76, 0x03}, SPELL_TABLE[] = {0x2e, 0xff, 0xa7, 0x28, 0x28},
                         USE_TABLE[] = {0x2e, 0xff, 0xa7, 0x7d, 0x04};
    if (!bytes_at(img, 0x3d2fau, SPELL_JUMP, sizeof SPELL_JUMP) ||
        !bytes_at(img, 0x3d304u, SPELL_TABLE, sizeof SPELL_TABLE) ||
        !bytes_at(img, 0x43ea5u, USE_TABLE, sizeof USE_TABLE)) {
        return rules_fail(why, why_size, "volley dispatch tables", "the dispatch tables are not at their mod addresses");
    }
    for (unsigned i = 0; i < r->volley_count; ++i) {
        const xeen_mod_volley *v = &r->volleys[i];
        uint32_t entry = v->key >= XEEN_MOD_VOLLEY_USE ? dispatched(img, 0x33ceu, 0x047du, v->key - XEEN_MOD_VOLLEY_USE - 1u)
                                                       : dispatched(img, 0x2b04u, 0x2828u, v->key);
        int fx_ok = v->fx == XEEN_MOD_VOLLEY_TABLE_FX ? v->at_fx == 0u && v->at_icon == 0u
                    : v->fx == XEEN_MOD_VOLLEY_NO_FX  ? v->at_fx == 0u && v->at_icon == v->at_mode + 6u
                                                      : push_call_at(img, v->at_fx, (unsigned)v->fx, CALL_SOUND);
        if (entry != v->entry || !word_store_at(img, v->at_damage, 0x99c8u, v->damage) ||
            !word_store_at(img, v->at_type, 0x99c6u, v->type) || !word_store_at(img, v->at_mode, 0x99c4u, v->mode) ||
            !fx_ok || (v->fx != XEEN_MOD_VOLLEY_TABLE_FX && !push_call_at(img, v->at_icon, v->icon, CALL_VOLLEY)) ||
            (v->roll_hi ? !roll_at(img, v->at_roll, v->roll_lo, v->roll_hi) : v->at_roll != 0u)) {
            char id[32];
            (void)snprintf(id, sizeof id, "volley %u", (unsigned)v->key);
            return rules_fail(why, why_size, id, "an instruction is not at its mod address");
        }
    }
    return 1;
}
/* The other batch-006 rules: each instruction with the table's value written in. */
static int spells_establish(const xeen_mod_image *img, const xeen_mod_rules *r, char *why, size_t why_size)
{
    /* push hp; push [bp-2]; push [bp-4]; push cs; call (3977A, the heal) */
    static const uint32_t heal_at[3] = {0x3947du, 0x3956du, 0x39c29u};
    const uint16_t heal_hp[3] = {r->first_aid_hp, r->cure_wounds_hp, r->natures_cure_hp};
    for (unsigned i = 0; i < 3u; ++i) {
        const uint8_t want[10] = {0x6a, (uint8_t)heal_hp[i], 0xff, 0x76, 0xfe, 0xff, 0x76, 0xfc, 0x0e, 0xe8};
        if (heal_hp[i] >= 0x80u || !bytes_at(img, heal_at[i], want, sizeof want)) {
            return rules_fail(why, why_size, i == 0 ? "first_aid_hp" : i == 1 ? "cure_wounds_hp" : "natures_cure_hp",
                              "the instruction is not at its mod address");
        }
    }
    if (!roll_at(img, 0x39b9bu, r->power_cure_roll[0], r->power_cure_roll[1])) {
        return rules_fail(why, why_size, "power_cure_roll", "the instruction is not at its mod address");
    }
    /* Moon Ray's member loop: push sound; lcall 1880E; pop cx; then random(1, max) */
    if (!push_call_at(img, 0x3aad3u, r->moon_ray_sound, CALL_SOUND) ||
        !bytes_at(img, 0x3aadau, (const uint8_t[]){0x59}, 1u) || !roll_at(img, 0x3aadbu, 1u, r->moon_ray_heal_max)) {
        return rules_fail(why, why_size, "moon_ray_sound/heal_max", "the instruction is not at its mod address");
    }
    { /* shl ax, 1; add ax, bonus; mov si, ax */
        const uint8_t want[7] = {0xd1, 0xe0, 0x05, (uint8_t)r->protection_bonus, (uint8_t)(r->protection_bonus >> 8),
                                 0x8b, 0xf0};
        if (!bytes_at(img, 0x396eau, want, sizeof want)) {
            return rules_fail(why, why_size, "protection_bonus", "the instruction is not at its mod address");
        }
    }
    { /* Heroism: push 1Eh; lcall 1880E; pop cx; mov byte [F00C], value; retf (no level read) */
        const uint8_t want[14] = {0x6a, 0x1e, 0x9a, 0xd4, 0x07, 0xe0, 0x07, 0x59, 0xc6, 0x06, 0x0c, 0xf0,
                                  r->heroism_value, 0xcb};
        if (!r->heroism_value || !bytes_at(img, 0x39c7du, want, sizeof want)) {
            return rules_fail(why, why_size, "heroism_value", "the instruction is not at its mod address");
        }
    }
    { /* Day of Protection: mov [F008|F00B|F009], al; mov byte [F268|F266|F264|F262], al; mov byte [F00C], value;
       * mov word [F25E], ax */
        const uint8_t want[29] = {0xa2, 0x08, 0xf0, 0xa2, 0x0b, 0xf0, 0xa2, 0x09, 0xf0, 0xa2, 0x68, 0xf2,
                                  0xa2, 0x66, 0xf2, 0xa2, 0x64, 0xf2, 0xa2, 0x62, 0xf2, 0xc6, 0x06, 0x0c,
                                  0xf0, r->day_of_protection_heroism, 0xa3, 0x5e, 0xf2};
        if (!r->day_of_protection_heroism || !bytes_at(img, 0x3ae62u, want, sizeof want)) {
            return rules_fail(why, why_size, "day_of_protection_heroism", "the instruction is not at its mod address");
        }
    }
    return 1;
}

/* A far call (9A off seg, the unrelocated image's words) at ADDRESS whose target is TARGET (analysis address). */
static int far_call_to(const xeen_mod_image *img, uint32_t address, uint32_t target)
{
    uint32_t at = address - MOD_ANALYSIS_BASE;
    const uint8_t *p = img->image + at;
    return address >= MOD_ANALYSIS_BASE && (size_t)at + 5u <= (size_t)img->dgroup * 16u && p[0] == 0x9au &&
           MOD_ANALYSIS_BASE + (uint32_t)(p[3] | p[4] << 8) * 16u + (uint32_t)(p[1] | p[2] << 8) == target;
}
/* Batch 009's sites: cmp dx, imm8 (83 FA ib), push imm8 (6A ib), mov word [bp-2], imm16 (C7 46 FE iw), mov di, imm16
 * (BF iw): each with the rule table's value written in. */
static int cmp_dx_at(const xeen_mod_image *img, uint32_t a, unsigned v)
{
    return v < 0x80u && bytes_at(img, a, (const uint8_t[]){0x83, 0xfa, (uint8_t)v}, 3u);
}
static int push_at(const xeen_mod_image *img, uint32_t a, unsigned v)
{
    return v < 0x80u && bytes_at(img, a, (const uint8_t[]){0x6a, (uint8_t)v}, 2u);
}
static int fixed_at(const xeen_mod_image *img, uint32_t a, unsigned v)
{
    return bytes_at(img, a, (const uint8_t[]){0xc7, 0x46, 0xfe, (uint8_t)v, (uint8_t)(v >> 8)}, 5u);
}
static int di_at(const xeen_mod_image *img, uint32_t a, unsigned v)
{
    return bytes_at(img, a, (const uint8_t[]){0xbf, (uint8_t)v, (uint8_t)(v >> 8)}, 3u);
}
/* Batch 009: the generator's item ranges (mod 2FE29..2FF22): each threshold, range and fixed id at its instruction;
 * a drawn range pushes its high, then its low (or jumps to the shared push 1 at 2FF22), a fixed id is a mov word
 * [bp-2]; the other rows' category in DI (1 armour, 2 accessory, 3 misc). */
static int items_establish(const xeen_mod_image *img, const xeen_mod_item_ranges *it)
{
    static const uint32_t L1_CMP[3] = {0x2fe36u, 0x2fe40u, 0x2fe4cu}, CMP[3] = {0x2fe6cu, 0x2fe73u, 0x2fe7au};
    static const uint32_t OTHER_CMP[8] = {0x2fea7u, 0x2feb7u, 0x2fec6u, 0x2fed5u, 0x2fee4u, 0x2fef2u, 0x2ff01u,
                                          0x2ff0fu};
    static const uint32_t OTHER_DI[9] = {0x2feacu, 0x2febcu, 0x2fecbu, 0x2fedau, 0x2fee9u, 0x2fef7u, 0x2ff06u,
                                         0x2ff14u, 0x2ff1du};
    /* the value's instruction: a fixed id's mov, or a drawn range's push high (its push low follows, but for a low
     * of 1: the shared 2FF22) */
    static const uint32_t OTHER_VALUE[9] = {0x2feafu, 0x2febfu, 0x2feceu, 0x2feddu, 0x2feecu, 0x2fefau, 0x2ff09u,
                                            0x2ff17u, 0x2ff20u};
    const xeen_mod_item_row *w1 = it->weapons_level1, *w = it->weapons, *o = it->others;
    int ok = push_at(img, 0x2ff22u, 1u) && push_at(img, 0x2fe3bu, w[0].high) && w[0].low == 1u &&
             push_at(img, 0x2fe45u, w[1].high) && push_at(img, 0x2fe47u, w[1].low) &&
             push_at(img, 0x2fe7fu, w[2].high) && push_at(img, 0x2fe81u, w[2].low) &&
             push_at(img, 0x2fe86u, w[3].high) && push_at(img, 0x2fe88u, w[3].low) && w[3].sub_limit == 0xffffu &&
             push_at(img, 0x2fe9au, it->armor_high) && fixed_at(img, 0x2fe9fu, it->armor_fixed);
    for (unsigned i = 0; ok && i < 3u; ++i) {
        /* level 1 and levels 2..7 share the ranges (the level-1 branch jumps into the others' pushes) */
        ok = cmp_dx_at(img, L1_CMP[i], w1[i].sub_limit) && cmp_dx_at(img, CMP[i], w[i].sub_limit) &&
             w1[i].low == w[i].low && w1[i].high == w[i].high;
    }
    for (unsigned i = 0; ok && i < 9u; ++i) {
        ok = di_at(img, OTHER_DI[i], o[i].category) && (i == 8u ? o[i].sub_limit == 0xffffu
                                                                : cmp_dx_at(img, OTHER_CMP[i], o[i].sub_limit));
        if (ok && o[i].low == o[i].high) {
            ok = fixed_at(img, OTHER_VALUE[i], o[i].low);
        } else if (ok) {
            ok = push_at(img, OTHER_VALUE[i], o[i].high) &&
                 (o[i].low == 1u ? 1 : push_at(img, OTHER_VALUE[i] + 2u, o[i].low));
        }
    }
    return ok;
}
/* Batch 009: the wares (mod 4142A) and the day change's call of them (mod 304E2: cmp [F256], si; je; lcall 4142A;
 * the CD's 30D41), the generator's call (414F0 lcall 2FD8C), the level formulas, the limits, the Darkside rows and
 * the count bytes: rows 0..3 the CD's (unchanged data, items.c's wares_counts) and Darkside rows 4..6 zero. */
static int wares_establish(const xeen_mod_image *img, const xeen_mod_wares *w)
{
    static const uint8_t CD_COUNTS[2][16] = {{15, 5, 5, 5, 5, 10, 5, 5, 0, 5, 10, 5, 0, 0, 0, 5},
                                             {10, 5, 0, 5, 10, 5, 5, 5, 0, 5, 5, 10, 0, 5, 10, 0}};
    const uint8_t clouds[5] = {0x8b, 0xc7, 0x05, w->clouds_slot_bias, 0x00},
                  /* mov ax, di; inc al; cmp di, 0; je +2; inc al: 1 for slot 0, slot + 2 after it */
                  dark[11] = {0x8b, 0xc7, 0xfe, 0xc0, 0x83, 0xff, 0x00, 0x74, 0x02, 0xfe, 0xc0},
                  limit[4] = {0x36, 0x83, 0x3f, w->category_limit}, rows[4] = {0x83, 0x7e, 0xfc, w->dark_rows};
    const uint32_t counts = 0x46da0u; /* far 46DA:0000 (CD 4815) */
    int ok = bytes_at(img, 0x304e2u, (const uint8_t[]){0x39, 0x36, 0x56, 0xf2, 0x74, 0x0a}, 6u) &&
             far_call_to(img, 0x304e8u, 0x4142au) && far_call_to(img, 0x414f0u, 0x2fd8cu) &&
             bytes_at(img, w->at_clouds_level, clouds, sizeof clouds) &&
             bytes_at(img, w->at_dark_level, dark, sizeof dark) && bytes_at(img, w->at_limit[0], limit, 4u) &&
             bytes_at(img, w->at_limit[1], limit, 4u) && bytes_at(img, w->at_dark_rows, rows, 4u) &&
             w->dark_base[0] == 1u && (size_t)counts + 0x30u <= (size_t)img->dgroup * 16u &&
             !memcmp(img->image + counts + 4u, CD_COUNTS[0], 16u) && !memcmp(img->image + counts + 0x14u, CD_COUNTS[1], 16u);
    for (unsigned k = 1; ok && k < 4u; ++k) {
        ok = w->dark_base[k] == k + 2u;
    }
    for (unsigned b = 0x24u; ok && b < 0x14u + 4u * w->dark_rows; ++b) {
        ok = img->image[counts + b] == 0u;
    }
    return ok;
}
/* Batch 009: the item cost's metals, in each of its three equipment copies: push divisor (6A ib); mov cl, 1, the long
 * shift's far call and add/adc (B1 01; 9A ..; 01 46 FC 11 56 FE: the base + base / 2). */
static int metals_establish(const xeen_mod_image *img, const xeen_mod_rules *r)
{
    static const uint32_t DIVISOR[3] = {0x4678du, 0x46911u, 0x46a8bu}, HALF[3] = {0x467c3u, 0x46947u, 0x46ac1u};
    /* mov cl, 1; (lcall the long shift, 5 bytes); add [bp-4], ax; adc [bp-2], dx */
    static const uint8_t SHIFT_ONE[2] = {0xb1, 0x01}, ADD[6] = {0x01, 0x46, 0xfc, 0x11, 0x56, 0xfe};
    int ok = r->first_metal_price_divisor && r->fourth_metal_adds_half;
    for (unsigned i = 0; ok && i < 3u; ++i) {
        ok = push_at(img, DIVISOR[i], r->first_metal_price_divisor) && bytes_at(img, HALF[i], SHIFT_ONE, 2u) &&
             img->image[HALF[i] + 2u - MOD_ANALYSIS_BASE] == 0x9au && bytes_at(img, HALF[i] + 7u, ADD, 6u);
    }
    return ok;
}
static int batch009_establish(const xeen_mod_image *img, const xeen_mod_rules *r, char *why, size_t why_size)
{
    if (!r->wares || !wares_establish(img, r->wares)) {
        return rules_fail(why, why_size, "wares", "an instruction is not at its mod address");
    }
    if (!r->items || !items_establish(img, r->items)) {
        return rules_fail(why, why_size, "item_ranges", "an instruction is not at its mod address");
    }
    if (!metals_establish(img, r)) {
        return rules_fail(why, why_size, "metal prices", "an instruction is not at its mod address");
    }
    return 1;
}

/* Batch 007: #67/#68 (xeen_mod_rules.condition_spells). Each row: the mod's dispatch table gives the spell the row's
 * handler; the handler's head pushes the spell for "On Who?" (enter 4, 0; push si; push spell; push cs; call); at
 * at_clears one mov byte es:[bx + 143h + c], 0 (26 C6 87 lo hi 00) per set bit c in ascending order, then a short jmp
 * to at_tail, which holds the CD's tail head (push 14h; lcall 1880E; pop cx; push 0: the sound and the heal of 0). */
static int conditions_establish(const xeen_mod_image *img, const xeen_mod_rules *r, char *why, size_t why_size)
{
    static const uint8_t TAIL[10] = {0x6a, 0x14, 0x9a, 0xd4, 0x07, 0xe0, 0x07, 0x59, 0x6a, 0x00};
    for (unsigned i = 0; i < sizeof r->condition_spells / sizeof *r->condition_spells; ++i) {
        const struct xeen_mod_condition_spell *c = &r->condition_spells[i];
        const uint8_t head[9] = {0xc8, 0x04, 0x00, 0x00, 0x56, 0x6a, c->spell, 0x0e, 0xe8};
        uint32_t at = c->at_clears, n = 0;
        int ok = c->clears && dispatched(img, 0x2b04u, 0x2828u, c->spell) == c->entry &&
                 bytes_at(img, c->entry, head, sizeof head);
        for (unsigned b = 0; ok && b < 16u; ++b) {
            const uint16_t field = (uint16_t)(0x143u + b);
            const uint8_t clear[6] = {0x26, 0xc6, 0x87, (uint8_t)field, (uint8_t)(field >> 8), 0x00};
            if (c->clears >> b & 1u) {
                ok = bytes_at(img, at, clear, sizeof clear);
                at += sizeof clear;
                ++n;
            }
        }
        {
            const uint8_t jump[2] = {0xeb, (uint8_t)(c->at_tail - (at + 2u))};
            ok = ok && n && c->at_tail > at + 2u && c->at_tail - (at + 2u) < 0x80u && bytes_at(img, at, jump, 2u) &&
                 bytes_at(img, c->at_tail, TAIL, sizeof TAIL);
        }
        if (!ok) {
            return rules_fail(why, why_size, i ? "condition_spells[1]" : "condition_spells[0]",
                              "an instruction is not at its mod address");
        }
    }
    return 1;
}

/* Mod Phase 008 (W2): the saving throw's two bounds in mod 370E4: mov si, dx; mov ax, si; add ax, BOUND, then the
 * general save's jmp 37227 (E9 01 01) or the type save's push ax; push 1 (50 6A 01), each after add dx, ax. */
static int saves_establish(const xeen_mod_image *img, const xeen_mod_rules *r, char *why, size_t why_size)
{
    const uint8_t general[12] = {0x03, 0xd0, 0x8b, 0xf2, 0x8b, 0xc6, 0x05, r->save_general_bound, 0x00, 0xe9, 0x01, 0x01},
                  type[12] = {0x03, 0xd0, 0x8b, 0xf2, 0x8b, 0xc6, 0x05, r->save_type_bound, 0x00, 0x50, 0x6a, 0x01};
    if (!r->save_general_bound || !r->save_type_bound || !bytes_at(img, 0x3711au, general, sizeof general) ||
        !bytes_at(img, 0x3721eu, type, sizeof type)) {
        return rules_fail(why, why_size, "save_bounds", "the instruction is not at its mod address");
    }
    return 1;
}

/* Mod Phase 008 (batch 010): the hit scale routine mod 35D52 (cmp ax, 0; je; mov dx, ax / mov ax, 0Eh / shr bx, 1
 * twice and the loop at 35D65: shr bx, 1; dec ax twice; cmp bx, 0; jg 35D65 / its exits: cmp ax, -2; jg; jl;
 * xor ax, ax; mov ax, 8000h), and the guardians' map-19 destination (mod 33BFD mov byte [997A], 1; 33C02 mov [bp-0Eh],
 * MAP; 33C07 mov [bp-10h], X; 33C0C/33C11 mov [bp-12h]/[bp-14h], 0). */
static int batch010_establish(const xeen_mod_image *img, const xeen_mod_rules *r, char *why, size_t why_size)
{
    static const uint8_t ENTRY[7] = {0x3d, 0x00, 0x00, 0x74, 0x02, 0x8b, 0xd0}, START[3] = {0xb8, 0x0e, 0x00},
                         LOOP[14] = {0xd1, 0xeb, 0xd1, 0xeb, 0xd1, 0xeb, 0x48, 0x48, 0x81, 0xfb, 0x00, 0x00, 0x7f, 0xf6},
                         EXITS[14] = {0x3d, 0xfe, 0xff, 0x7f, 0x09, 0x7c, 0x04, 0x33, 0xc0, 0xeb, 0x03, 0xb8, 0x00, 0x80};
    const uint8_t dest[25] = {0xc6, 0x06, 0x7a, 0x99, 0x01, 0xc7, 0x46, 0xf2, r->guard_key19_map, 0x00,
                              0xc7, 0x46, 0xf0, r->guard_key19_x, 0x00, 0xc7, 0x46, 0xee, 0x00, 0x00,
                              0xc7, 0x46, 0xec, 0x00, 0x00};
    if (!r->hit_scale_octaves || !bytes_at(img, 0x35d55u, ENTRY, sizeof ENTRY) ||
        !bytes_at(img, 0x35d5cu, START, sizeof START) || !bytes_at(img, 0x35d61u, LOOP, sizeof LOOP) ||
        !bytes_at(img, 0x35d6fu, EXITS, sizeof EXITS)) {
        return rules_fail(why, why_size, "hit_scale", "the instruction is not at its mod address");
    }
    if (!r->guard_key19_map || !bytes_at(img, 0x33bfdu, dest, sizeof dest)) {
        return rules_fail(why, why_size, "guard_key19", "the instruction is not at its mod address");
    }
    return 1;
}

int xeen_mod_rules_establish(const xeen_mod_image *img, char *why, size_t why_size)
{
    const xeen_mod_rules *r = &xeen_mod_ludmeister_rules;
    /* Mod Phase 005: int32_t, as a byte-wide value may be a signed byte (the break's -80) */
    const int32_t value[] = {[STEP] = r->outdoor_step_minutes, [VISIT] = r->visit_minutes,
                             [TRAINING] = r->training_minutes, [YEAR] = r->days_per_year,
                             [TOP_C28] = r->training_top_clouds[0], [TOP_C30] = r->training_top_clouds[1],
                             [TOP_C] = r->training_top_clouds[2], [TOP_D29] = r->training_top_darkside[0],
                             [TOP_D31] = r->training_top_darkside[1], [TOP_D37] = r->training_top_darkside[2],
                             [TOP_D] = r->training_top_darkside[3], [UNLOCK] = r->unlock_experience_per_lock,
                             [HAND_EQ] = r->one_handed_weapon_last, [HAND_WARE] = r->one_handed_weapon_last,
                             [BODY_EQ] = r->armor_slot_last[0], [SHIELD_EQ] = r->armor_slot_last[1],
                             [HELM_EQ] = r->armor_slot_last[2], [BOOTS_EQ] = r->armor_slot_last[3],
                             [CLOAK_EQ] = r->armor_slot_last[4], [BODY_WARE] = r->armor_slot_last[0],
                             [SHIELD_WARE] = r->armor_slot_last[1], [HELM_WARE] = r->armor_slot_last[2],
                             [BOOTS_WARE] = r->armor_slot_last[3], [CLOAK_WARE] = r->armor_slot_last[4],
                             [RINGS] = r->rings_worn_limit, [AMULET_TEST] = r->amulet_conflict_slot,
                             [BREAK] = r->armor_break_hp};
    const uint8_t flag[] = {[WRAP] = r->year_wrap_clears_day_low_byte};
    if (!img || !img->image) {
        return rules_fail(why, why_size, "-", "no image");
    }
    for (size_t i = 0; i < sizeof MOD_RULE_SITES / sizeof *MOD_RULE_SITES; ++i) {
        const rule_site *s = &MOD_RULE_SITES[i];
        uint8_t want[16];
        uint32_t at = s->address - MOD_ANALYSIS_BASE;
        memcpy(want, s->pattern, sizeof want);
        if (s->at != NO_VALUE && s->width == 1u) {
            if (value[i] < -128 || value[i] > 0xff) {
                return rules_fail(why, why_size, s->id, "the table's value does not fit the instruction's byte");
            }
            want[s->at] = (uint8_t)(value[i] & 0xff);
        } else if (s->at != NO_VALUE) {
            want[s->at] = (uint8_t)value[i];
            want[s->at + 1u] = (uint8_t)(value[i] >> 8);
        } else if (i < sizeof flag && !flag[i]) {
            return rules_fail(why, why_size, s->id, "the table does not hold the rule");
        }
        if ((size_t)at + s->length > (size_t)img->dgroup * 16u || memcmp(img->image + at, want, s->length) != 0) {
            return rules_fail(why, why_size, s->id, "the instruction is not at its mod address");
        }
    }
    if (!volleys_establish(img, r, why, why_size) || !spells_establish(img, r, why, why_size) ||
        !conditions_establish(img, r, why, why_size) || !batch009_establish(img, r, why, why_size) ||
        !saves_establish(img, r, why, why_size) || !batch010_establish(img, r, why, why_size)) {
        return 0;
    }
    if (why && why_size) {
        why[0] = 0;
    }
    return 1;
}

int xeen_mod_developer_movement(const char *dir, const uint8_t *cd_ds, size_t cd_size, xeen_movement *m,
                                xeen_mod_developer *dev, char *why, size_t why_size)
{
    xeen_mod_image img;
    int ok;
    if (!m || !dev) {
        return rules_fail(why, why_size, "-", "bad arguments");
    }
    memset(dev, 0, sizeof *dev);
    if (!xeen_mod_image_open(dir, &img, why, why_size)) {
        return 0;
    }
    ok = xeen_mod_rules_establish(&img, why, why_size);
    xeen_mod_image_close(&img);
    if (!ok) {
        return 0;
    }
    memset(m, 0, sizeof *m);
    if (!xeen_mod_developer_prepare(dir, cd_ds, cd_size, m->ds, sizeof m->ds, &dev->profile, &dev->overlay, why,
                                    why_size)) {
        return 0;
    }
    if (!xeen_mod_data_build(&dev->overlay, dev->texts, sizeof dev->texts / sizeof *dev->texts, &dev->data, why,
                             why_size) ||
        !xeen_mod_data_install(&dev->data)) {
        xeen_mod_overlay_free(&dev->overlay);
        return rules_fail(why, why_size, "-", "the mod data view could not be built");
    }
    m->mod_mode = XEEN_MOD_MODE_LUDMEISTER;
    return 1;
}

/* The map's far tables of the data view, by XEEN_MOD_FAR_* (tools/mod: mod_data_map.inc's ids) and their sizes. */
static const struct {
    const char *table;
    size_t size;
} FAR_TABLES[XEEN_MOD_FAR_COUNT] = {
    [XEEN_MOD_FAR_CLASS_SKILL] = {"far_46d0_class_skill", 10u},
    [XEEN_MOD_FAR_RACE_SKILL] = {"far_46d1_race_skill", 5u},
    [XEEN_MOD_FAR_CLASS_SPELLS] = {"far_46d3_class_spells", 40u},
    [XEEN_MOD_FAR_WEAPON_POWER] = {"far_46bf_weapon_power", 40u},
    [XEEN_MOD_FAR_ELEMENT_PAIRS] = {"far_4679_element_pairs", 84u},
    [XEEN_MOD_FAR_ATTRIBUTE_PAIRS] = {"far_4680_attribute_pairs", 140u},
    [XEEN_MOD_FAR_MATERIAL_PAIRS] = {"far_468a_material_pairs", 28u},
    [XEEN_MOD_FAR_PRICE_DIVISORS] = {"far_46e1_price_divisors", 4u},
};

int xeen_mod_data_build(const xeen_mod_overlay *ov, xeen_mod_text *texts, size_t count, xeen_mod_data *data,
                        char *why, size_t why_size)
{
    size_t i, n = 0;
    unsigned id;
    if (!ov || !texts || !data) {
        return rules_fail(why, why_size, "-", "bad arguments");
    }
    memset(data, 0, sizeof *data);
    for (i = 0; i < ov->count; ++i) {
        const xeen_mod_overlay_span *s = &ov->spans[i];
        if (!s->external) {
            continue;
        }
        if (n == count) {
            return rules_fail(why, why_size, s->table, "too many texts kept out of their slots");
        }
        texts[n].cd_offset = s->cd_offset;
        texts[n].text = (const char *)ov->bytes + s->mod_at;
        ++n;
    }
    for (id = 0; id < XEEN_MOD_FAR_COUNT; ++id) {
        size_t size = 0;
        const uint8_t *t = xeen_mod_overlay_far(ov, FAR_TABLES[id].table, &size);
        if (!t || size < FAR_TABLES[id].size) {
            return rules_fail(why, why_size, FAR_TABLES[id].table, "the far table is missing or short");
        }
        data->far[id] = t;
        data->far_size[id] = size;
    }
    data->texts = texts;
    data->text_count = n;
    return 1;
}

void xeen_mod_developer_free(xeen_mod_developer *dev)
{
    if (dev) {
        xeen_mod_data_release(&dev->data);
        xeen_mod_addon_release(&dev->addons); /* Mod Phase 018: the session's add-on facts (their sites on the heap) */
        free(dev->addons.sites);
        memset(&dev->addons, 0, sizeof dev->addons);
        xeen_mod_overlay_free(&dev->overlay);
    }
}
