/* Phase 373 (owner-approved after Phase 372, Q1): the temple's uncurse column per edition. The CD's 2768C calls the
 * 999 twin 2692E, the floppy's 275BB the 9999 twin 26817; both: a nonzero high word or a low word above the threshold
 * prints value / 1000 (its low word) with "%uk", else the low word with "%u". Identify Monster's HP column (the 999
 * twin in both editions) is a separate formatter and is not covered here.
 * XEEN_P373_BASE_FORMATTER builds the negative control against a Phase 372 library (one formatter, no edition). */
#include <stdio.h>
#include <string.h>
#include "xeen/edition.h"
#include "xeen/town.h"
#ifdef XEEN_P373_BASE_FORMATTER
#define AMOUNT(out, size, value, edition) ((void)(edition), xeen_temple_amount(out, size, value))
#else
#define AMOUNT xeen_temple_amount
#endif
static int failures;
static void row(xeen_edition e, uint32_t value, const char *want)
{
    char text[16];
    AMOUNT(text, sizeof text, value, e);
    if (strcmp(text, want)) {
        printf("FAIL %s %lu: \"%s\", expected \"%s\"\n", xeen_edition_name(e), (unsigned long)value, text, want);
        ++failures;
    }
}
int main(void)
{
    /* CD: 2692E (cmp [bp+6], 3E7h; jbe) */
    row(XEEN_EDITION_CD, 0, "0");
    row(XEEN_EDITION_CD, 999, "999");
    row(XEEN_EDITION_CD, 1000, "1k");
    row(XEEN_EDITION_CD, 1500, "1k");
    row(XEEN_EDITION_CD, 9999, "9k");
    row(XEEN_EDITION_CD, 10000, "10k");
    row(XEEN_EDITION_CD, 65535, "65k");
    row(XEEN_EDITION_CD, 65536, "65k");          /* high word 1, low word 0: the high-word test */
    row(XEEN_EDITION_CD, 65536999u, "0k");       /* 65536 thousands: the low word */
    /* floppy: 26817 (cmp [bp+6], 270Fh; jbe) */
    row(XEEN_EDITION_FLOPPY, 0, "0");
    row(XEEN_EDITION_FLOPPY, 999, "999");
    row(XEEN_EDITION_FLOPPY, 1000, "1000");
    row(XEEN_EDITION_FLOPPY, 1500, "1500");
    row(XEEN_EDITION_FLOPPY, 9999, "9999");
    row(XEEN_EDITION_FLOPPY, 10000, "10k");
    row(XEEN_EDITION_FLOPPY, 65535, "65k");
    row(XEEN_EDITION_FLOPPY, 65536, "65k");      /* high word 1, low word 0 (below 9999): still "%uk" */
    row(XEEN_EDITION_FLOPPY, 70000, "70k");      /* high word 1, low word 4464 */
    row(XEEN_EDITION_FLOPPY, 65536999u, "0k");
    if (failures) {
        return 1;
    }
    puts("phase373 temple amount: CD 999 / floppy 9999 thresholds, the high-word test, the low word");
    return 0;
}
