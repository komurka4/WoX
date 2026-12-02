/* Phase 373 (owner-approved after Phase 372, Q2): XEEN.CFG's music word per edition. The CD's switch (15EC2 cmp bx, 8)
 * has nine cases, 9 tapmus; the floppy's (15EBD cmp bx, 7) eight: its 9 is the default nullmus (no music, nothing
 * reported as missing). Words 1..8 and the CD are unchanged; an explicit music_override (a host setting) is kept.
 * XEEN_P373_BASE_RESOLVE builds the negative control against a Phase 372 library (no edition parameter). */
#include <stdio.h>
#include <string.h>
#include "xeen/edition.h"
#include "xeen/wox_config.h"
#ifdef XEEN_P373_BASE_RESOLVE
#define RESOLVE(c, e, cfg, n, r, why, size) ((void)(e), xeen_music_resolve(c, cfg, n, r, why, size))
#else
#define RESOLVE xeen_music_resolve
#endif
static int failures;
#define CHECK(x)                                                                                                   \
    do {                                                                                                           \
        if (!(x)) {                                                                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x);                                                     \
            ++failures;                                                                                            \
        }                                                                                                          \
    } while (0)
static xeen_music_resolution resolve(xeen_edition e, unsigned word, char *why, size_t size)
{
    xeen_wox_config c;
    uint8_t cfg[28] = {0};
    xeen_music_resolution r;
    xeen_wox_config_defaults(&c, ".");
    c.music_auto = 1;
    cfg[4] = (uint8_t)word;
    cfg[5] = (uint8_t)(word >> 8);
    RESOLVE(&c, e, cfg, sizeof cfg, &r, why, size);
    return r;
}
int main(void)
{
    static const char *const drivers[9] = {"admus",  "blastmus", "promus",  "rolmus", "canmus",
                                           "specmus", "ibmmus",  "wavemus", "tapmus"};
    char why[300], cd_why[300];
    xeen_music_resolution r, cd;
    unsigned w;
    /* words 1..8: the same driver, system and report in both editions */
    for (w = 1; w <= 8; ++w) {
        r = resolve(XEEN_EDITION_FLOPPY, w, why, sizeof why);
        cd = resolve(XEEN_EDITION_CD, w, cd_why, sizeof cd_why);
        CHECK(!strcmp(r.driver, drivers[w - 1]) && !strcmp(cd.driver, drivers[w - 1]));
        CHECK(r.system == cd.system && r.unsupported == cd.unsupported && r.from_xeen_cfg && !strcmp(why, cd_why));
    }
    /* 9: CD tapmus (TAP-10); floppy the default nullmus: no music, not unsupported (no warning) */
    cd = resolve(XEEN_EDITION_CD, 9, cd_why, sizeof cd_why);
    CHECK(!strcmp(cd.driver, "tapmus") && cd.system == XEEN_MUSIC_TAP10 && !cd.unsupported);
    r = resolve(XEEN_EDITION_FLOPPY, 9, why, sizeof why);
    CHECK(!strcmp(r.driver, "nullmus") && r.system == XEEN_MUSIC_OFF && !r.unsupported && r.from_xeen_cfg &&
          r.word == 9u);
    CHECK(!strcmp(why, "music_override = auto: XEEN.CFG music 9 selects nullmus: no music"));
    /* the defaults beyond the cases: the same in both */
    for (w = 0; w <= 11; w += 10) {
        r = resolve(XEEN_EDITION_FLOPPY, w, why, sizeof why);
        cd = resolve(XEEN_EDITION_CD, w, cd_why, sizeof cd_why);
        CHECK(!strcmp(r.driver, "nullmus") && r.system == XEEN_MUSIC_OFF && !strcmp(why, cd_why));
    }
    r = resolve(XEEN_EDITION_FLOPPY, 0x109u, why, sizeof why); /* the whole word: 109h is not 9 */
    CHECK(!strcmp(r.driver, "nullmus"));
    /* an explicit music_override = tap10 is a host setting: kept in both (the floppy INTRO.CC's open refuses it) */
    {
        xeen_wox_config c;
        uint8_t cfg[28] = {0};
        xeen_wox_config_defaults(&c, ".");
        c.music_auto = 0;
        c.system = XEEN_MUSIC_TAP10;
        cfg[4] = 9;
        RESOLVE(&c, XEEN_EDITION_FLOPPY, cfg, sizeof cfg, &r, why, sizeof why);
        CHECK(r.system == XEEN_MUSIC_TAP10 && !r.from_xeen_cfg);
    }
    if (failures) {
        return 1;
    }
    puts("phase373 music 9: CD tapmus, floppy nullmus (no music, no warning); 1..8, defaults and overrides unchanged");
    return 0;
}
