/*
 * Mod Phase 003 (AGENTS.md section 1B): the Ludmeister mod's native rules (xeen/mod/mod_rules.h), the one definition the
 * variant points' lookups and the image check (mod_rules.c, xeen_mod_rules_establish) read. Linked into the game
 * library (as src/addon/ and src/bugfix/ are): shared code reaches it only through xeen_mod_rules_of(mod_mode), and only
 * a movement in mod mode (the developer/test path) does. CD values in brackets.
 */
#include "xeen/mod/mod_rules.h"
#include "xeen/character_record.h"
#include "xeen/mod/mod_overlay.h"

/* Mod Phase 006 (batch 006): the mod's attack volleys whose handler differs from the CD's (tools/mod/batch006_census.py
 * 'handlers'), by key: the arguments as the mod's handler sets them, each instruction's mod analysis address (the
 * image check, mod_rules.c), the CD's values in the comment (roll: the random(lo, hi) x the caster's level). The other
 * attack handlers are the CD's. */
static const xeen_mod_volley MOD_VOLLEYS[] = {
    {XEEN_SPELL_ACID_SPRAY, 30u, 5u, 2u, 17, 10u, 0u, 0u,
     0x3a26bu, 0x3a26bu, 0x3a271u, 0x3a277u, 0x3a27du, 0x3a285u, 0u}, /* CD 15, 5, 2, 17, 10 */
    {XEEN_SPELL_COLD_RAY, XEEN_MOD_VOLLEY_COMPUTED, 4u, 2u, 15, 8u, 3u, 7u,
     0x3a28eu, 0x3a2b0u, 0x3a2b3u, 0x3a2b9u, 0x3a2bfu, 0x3a2c7u, 0x3a28eu}, /* CD roll, 4, 2, 15, 8, random(2, 4) */
    {XEEN_SPELL_DANCING_SWORD, XEEN_MOD_VOLLEY_COMPUTED, 5u, 1u, 17, 10u, 7u, 16u,
     0x3aa3eu, 0x3aa60u, 0x3aa63u, 0x3aa69u, 0x3aa6fu, 0x3aa77u, 0x3aa3eu}, /* CD roll, 0, 1, 18, 14, random(6, 14) */
    {XEEN_SPELL_DEADLY_SWARM, 50u, 0u, 1u, 13, 15u, 0u, 0u,
     0x3a354u, 0x3a354u, 0x3a35au, 0x3a360u, 0x3a366u, 0x3a36eu, 0u}, /* CD 40, 0, 1, 13, 15 */
    {XEEN_SPELL_ELEMENTAL_STORM, 300u, XEEN_MOD_VOLLEY_COMPUTED, 2u, XEEN_MOD_VOLLEY_TABLE_FX, 0u, 2u, 5u,
     0x3aba9u, 0x3aba9u, 0x3abbbu, 0x3abbeu, 0u, 0u, 0x3abafu}, /* CD 150, roll, 2, -, -, random(2, 5) */
    {XEEN_SPELL_ENERGY_BLAST, XEEN_MOD_VOLLEY_COMPUTED, 6u, 0u, 16, 13u, 4u, 10u,
     0x395b1u, 0x395d3u, 0x395d6u, 0x395dcu, 0x395e2u, 0x395eau, 0x395b1u}, /* CD roll, 6, 0, 16, 13, random(2, 6) */
    {XEEN_SPELL_FANTASTIC_FREEZE, 125u, 4u, 1u, 15, 8u, 0u, 0u,
     0x3a908u, 0x3a908u, 0x3a90eu, 0x3a914u, 0x3a91au, 0x3a922u, 0u}, /* CD 40, 4, 1, 15, 8 */
    {XEEN_SPELL_FIERY_FLAIL, 200u, 2u, 0u, 13, 2u, 0u, 0u,
     0x3a64eu, 0x3a64eu, 0x3a654u, 0x3a65au, 0x3a660u, 0x3a668u, 0u}, /* CD 100, 2, 0, 13, 2 */
    {XEEN_SPELL_FIRE_BALL, XEEN_MOD_VOLLEY_COMPUTED, 2u, 1u, 13, 0u, 5u, 9u,
     0x3a06eu, 0x3a090u, 0x3a093u, 0x3a099u, 0x3a09fu, 0x3a0a7u, 0x3a06eu}, /* CD roll, 2, 1, 13, 0, random(3, 7) */
    {XEEN_SPELL_FLYING_FIST, 12u, 0u, 0u, 18, 14u, 0u, 0u,
     0x3948fu, 0x3948fu, 0x39495u, 0x3949bu, 0x394a1u, 0x394a9u, 0u}, /* CD 6, 0, 0, 18, 14 */
    {XEEN_SPELL_FROST_BITE, 80u, 4u, 0u, XEEN_MOD_VOLLEY_NO_FX, 8u, 0u, 0u,
     0x3aedau, 0x3aedau, 0x3aee0u, 0x3aee6u, 0u, 0x3aeecu, 0u}, /* CD 35, 4, 0, -, 8 */
    {XEEN_SPELL_INCINERATE, 400u, 2u, 0u, 22, 1u, 0u, 0u,
     0x3af3bu, 0x3af3bu, 0x3af41u, 0x3af47u, 0x3af4du, 0x3af55u, 0u}, /* CD 250, 2, 0, 22, 1 */
    {XEEN_SPELL_INFERNO, 250u, 2u, 2u, 13, 1u, 0u, 0u,
     0x3acf1u, 0x3acf1u, 0x3acf7u, 0x3acfdu, 0x3ad03u, 0x3ad0bu, 0u}, /* CD 250, 2, 1, 13, 1 */
    {XEEN_SPELL_LIGHTNING_BOLT, XEEN_MOD_VOLLEY_COMPUTED, 3u, 1u, 14, 3u, 3u, 12u,
     0x39c3bu, 0x39c5du, 0x39c60u, 0x39c66u, 0x39c6cu, 0x39c74u, 0x39c3bu}, /* CD roll, 3, 1, 14, 3, random(4, 6) */
    {XEEN_SPELL_MEGA_VOLTS, 320u, 3u, 1u, 14, 4u, 0u, 0u,
     0x3acceu, 0x3acceu, 0x3acd4u, 0x3acdau, 0x3ace0u, 0x3ace8u, 0u}, /* CD 150, 3, 1, 14, 4 */
    {XEEN_SPELL_MOON_RAY, 100u, 6u, 2u, 16, 13u, 0u, 0u,
     0x3aaacu, 0x3aaadu, 0x3aab3u, 0x3aab9u, 0x3aabfu, 0x3aac7u, 0u}, /* CD 30, 6, 2, 16, 13 */
    {XEEN_SPELL_PAIN, 20u, 1u, 1u, 18, 14u, 0u, 0u,
     0x39616u, 0x39616u, 0x3961cu, 0x39622u, 0x39628u, 0x39630u, 0u}, /* CD 8, 0, 1, 18, 14 */
    {XEEN_SPELL_POISON_VOLLEY, 32u, 17u, 2u, 49, 11u, 0u, 0u,
     0x3aff1u, 0x3aff1u, 0x3aff7u, 0x3affdu, 0x3b003u, 0x3b00bu, 0u}, /* CD 10, 17, 2, 49, 11 */
    {XEEN_SPELL_PRISMATIC_LIGHT, 160u, XEEN_MOD_VOLLEY_COMPUTED, 2u, 18, 14u, 0u, 6u,
     0x3aa80u, 0x3aa80u, 0x3aa92u, 0x3aa95u, 0x3aa9bu, 0x3aaa3u, 0x3aa86u}, /* CD 80, roll, 2, 18, 14, random(0, 6) */
    {XEEN_SPELL_STAR_BURST, 600u, 3u, 2u, 13, 15u, 0u, 0u,
     0x3ad5au, 0x3ad5au, 0x3ad60u, 0x3ad66u, 0x3ad6cu, 0x3ad74u, 0u}, /* CD 500, 2, 2, 13, 15 */
    {XEEN_SPELL_SUN_RAY, 400u, 6u, 2u, 16, 13u, 0u, 0u,
     0x3ad14u, 0x3ad14u, 0x3ad1au, 0x3ad20u, 0x3ad26u, 0x3ad2eu, 0u}, /* CD 200, 6, 2, 16, 13 */
    {XEEN_SPELL_TOXIC_CLOUD, 40u, 2u, 1u, 13, 2u, 0u, 0u,
     0x39639u, 0x39639u, 0x3963fu, 0x39645u, 0x3964bu, 0x39653u, 0u}, /* CD 10, 5, 1, 17, 10 */
    {XEEN_MOD_VOLLEY_USE + 33u, 80u, 4u, 0u, 15, 9u, 0u, 0u,
     0x39ca7u, 0x39ca7u, 0x39cadu, 0x39cb3u, 0x39cb9u, 0x39cc1u, 0u}, /* CD 35, 4, 0, 15, 9 */
    {XEEN_MOD_VOLLEY_USE + 64u, 400u, 2u, 0u, 13, 2u, 0u, 0u,
     0x3ab86u, 0x3ab86u, 0x3ab8cu, 0x3ab92u, 0x3ab98u, 0x3aba0u, 0u}, /* CD 250, 2, 0, 13, 2 */
};

/* Batch 009 (Mod Phase 007): the wares (mod 4142A) and the generator's item ranges (mod 2FE29..2FF22). */
static const xeen_mod_wares MOD_WARES = {
    .category_limit = 9u,               /* mod 41503 / 4174B (8) */
    .clouds_slot_bias = 2u,             /* mod 414EA: the slot + 2 (the row + 1) */
    .dark_rows = 7u,                    /* mod 41933 (4) */
    .dark_base = {1u, 3u, 4u, 5u},      /* mod 41727..41730 (1, 1, 3, 3) */
    .at_limit = {0x41503u, 0x4174bu},
    .at_clouds_level = 0x414eau,
    .at_dark_level = 0x41727u,
    .at_dark_rows = 0x41933u};
static const xeen_mod_item_row MOD_WEAPONS_LEVEL1[4] = {{30u, XEEN_ITEMS_WEAPONS, 1u, 6u},
                                                        {60u, XEEN_ITEMS_WEAPONS, 7u, 18u},
                                                        {85u, XEEN_ITEMS_WEAPONS, 19u, 29u},
                                                        {0xffffu, XEEN_ITEMS_WEAPONS, 30u, 33u}}; /* (7..17, 18..29) */
static const xeen_mod_item_row MOD_WEAPONS[4] = {{20u, XEEN_ITEMS_WEAPONS, 1u, 6u},
                                                 {50u, XEEN_ITEMS_WEAPONS, 7u, 18u},
                                                 {75u, XEEN_ITEMS_WEAPONS, 19u, 29u},
                                                 {0xffffu, XEEN_ITEMS_WEAPONS, 30u, 33u}}; /* (30, 60, 85) */
static const xeen_mod_item_row MOD_OTHERS[9] = {
        {10u, XEEN_ITEMS_ARMOR, 6u, 6u},       {20u, XEEN_ITEMS_ARMOR, 13u, 13u},  /* (9) */
        {35u, XEEN_ITEMS_ACCESSORIES, 1u, 1u}, {45u, XEEN_ITEMS_ARMOR, 12u, 12u},  /* (10) */
        {55u, XEEN_ITEMS_ARMOR, 8u, 11u},      {65u, XEEN_ITEMS_ACCESSORIES, 2u, 2u}, /* (11..12) */
        {75u, XEEN_ITEMS_ACCESSORIES, 3u, 7u}, {80u, XEEN_ITEMS_ACCESSORIES, 8u, 10u},
        {0xffffu, XEEN_ITEMS_MISC, 1u, 9u}};
static const xeen_mod_item_ranges MOD_ITEMS = {MOD_WEAPONS_LEVEL1, MOD_WEAPONS, MOD_OTHERS,
                                               13u, /* mod 2FE9A (7) */
                                               7u}; /* mod 2FE9F (8) */

const xeen_mod_rules xeen_mod_ludmeister_rules = {
    .outdoor_step_minutes = 3u, /* mod 27F37 (10) */
    .visit_minutes = 60u,       /* mod 27E89 (1440) */
    .training_minutes = 360u,   /* mod 2536F (1440) */
    .days_per_year = 240u,      /* mod 304B8 (100) */
    .year_wrap_clears_day_low_byte = 1u, /* mod 304BD C6 /5 as DOSBox: mov byte [day], 0 (Q8; sub [day], 64h) */
    .training_top_clouds = {15u, 50u, 80u},          /* mod 26FB2, 26FB9, 26FC0 (10, 15, 20) */
    .training_top_darkside = {30u, 100u, 250u, 160u}, /* map 29 unchanged; mod 26F8C, 26F93, 26F9A (50, 200, 100) */
    .unlock_experience_per_lock = 25u,               /* mod 16FB1..16FB3 (level x lock x 10) */
    .one_handed_weapon_last = 18u,                   /* mod 41C02, 43D2D (17) */
    .armor_slot_last = {5u, 7u, 9u, 11u, 12u},       /* mod 41D62.., 43D88.. (7, 8, 9, 10, 12) */
    .rings_worn_limit = 3u,                          /* mod 41F31 (1) */
    .amulet_conflict_slot = 0x0fu,                   /* mod 41FD7 (0Bh, the slot written) */
    .armor_break_hp = -80,                           /* mod 29DCA (-10) */
    .volleys = MOD_VOLLEYS,
    .volley_count = (uint8_t)(sizeof MOD_VOLLEYS / sizeof *MOD_VOLLEYS),
    .first_aid_hp = 10u,                             /* mod 3947D (6) */
    .cure_wounds_hp = 36u,                           /* mod 3956D (15) */
    .natures_cure_hp = 125u,                         /* mod 39C29 (25) */
    .power_cure_roll = {6u, 10u},                    /* mod 39B9B (2, 12) */
    .moon_ray_sound = 100u,                          /* mod 3AAD3 (30) */
    .moon_ray_heal_max = 100u,                       /* mod 3AADB (30) */
    .protection_bonus = 0u,                          /* mod 396EC (5) */
    .heroism_value = 10u,                            /* mod 39C85 (the caster's level) */
    .day_of_protection_heroism = 5u,                 /* mod 3AE77 (the caster's level; and the CD's word stores) */
    /* batch 007: #67 heart broken, insane, depressed, confused (CD 3A178: diseased's level lowered); #68 cursed (CD
     * 39F6F: poisoned's level lowered) */
    .condition_spells = {{XEEN_SPELL_SUPPRESS_DISEASE,
                          1u << XEEN_CONDITION_HEART_BROKEN | 1u << XEEN_CONDITION_INSANE |
                                  1u << XEEN_CONDITION_DEPRESSED | 1u << XEEN_CONDITION_CONFUSED,
                          0x39865u, 0x39899u, 0x398c0u},
                         {XEEN_SPELL_SUPPRESS_POISON, 1u << XEEN_CONDITION_CURSED, 0x3965cu, 0x39690u, 0x396b7u}},
    /* batch 009 */
    .wares = &MOD_WARES,
    .items = &MOD_ITEMS,
    .first_metal_price_divisor = 5u,                 /* mod 4678D, 46911, 46A8B (10) */
    .fourth_metal_adds_half = 1u,                    /* mod 467C3.., 46947.., 46AC1.. (the base - base / 4) */
    /* Mod Phase 008 (W2): the saving throw's bounds */
    .save_general_bound = 50u,                       /* mod 37120 (20) */
    .save_type_bound = 50u,                          /* mod 37224 (40) */
    /* Mod Phase 008 (batch 010) */
    .hit_scale_octaves = 1u,                         /* mod 35D52 (CD 3667D's 5 / 0 / 8000h) */
    .guard_key19_map = 122u,                         /* mod 33C02 (121) */
    .guard_key19_x = 20u};                           /* mod 33C07 (18) */

/* Mod Phase 004: the installed data view (xeen/mod/mod_rules.h), set by the developer entries only. */
static const xeen_mod_data *installed;

const xeen_mod_data *xeen_mod_ludmeister_data(void)
{
    return installed;
}
const char *xeen_mod_data_text(const xeen_mod_data *data, uint16_t cd_offset)
{
    size_t i;
    for (i = 0; data && i < data->text_count; ++i) {
        if (data->texts[i].cd_offset == cd_offset) {
            return data->texts[i].text;
        }
    }
    return NULL;
}
int xeen_mod_data_install(const xeen_mod_data *data)
{
    unsigned id;
    for (id = 0; data && id < XEEN_MOD_FAR_COUNT; ++id) {
        if (!data->far[id]) {
            return 0;
        }
    }
    if (!data) {
        return 0;
    }
    installed = data;
    return 1;
}
void xeen_mod_data_release(const xeen_mod_data *data)
{
    if (installed == data) {
        installed = NULL;
    }
}
