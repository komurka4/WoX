/* Phase 404 (owner request, 2026-12-02): setup's windows within 900 pixels at 150 % display scaling. Headless: the
 * Win32 settings window's geometry (src/setup/setup_layout.h) and the Addons/Bugfixes column split (setup_flag_split);
 * no window is opened (AGENTS.md §5). */
#include "setup/setup_layout.h"
#include "setup/setup_model.h"
#include <stdio.h>

static int failures;
#define CHECK(c)                                                                  \
    do {                                                                          \
        if (!(c)) {                                                               \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); \
            ++failures;                                                           \
        }                                                                         \
    } while (0)

/* The outer height at 150 % of a window whose client area is H units high. */
static int outer_150(int h) { return h * 3 / 2 + SETUP_LAYOUT_FRAME_150; }

static void main_window(void)
{
    static const int frames[][2] = {{SETUP_LAYOUT_DATA_Y, SETUP_LAYOUT_DATA_H},
                                    {SETUP_LAYOUT_CFG_Y, SETUP_LAYOUT_CFG_H},
                                    {SETUP_LAYOUT_FILES_Y, SETUP_LAYOUT_FILES_H},
                                    {SETUP_LAYOUT_DISPLAY_Y, SETUP_LAYOUT_DISPLAY_H}};
    /* the frames in order, apart, and above the button row */
    for (unsigned i = 0; i + 1u < sizeof frames / sizeof *frames; ++i) {
        CHECK(frames[i][0] + frames[i][1] < frames[i + 1u][0]);
    }
    CHECK(SETUP_LAYOUT_DISPLAY_Y + SETUP_LAYOUT_DISPLAY_H < SETUP_LAYOUT_BUTTONS_Y);
    CHECK(SETUP_LAYOUT_BUTTONS_Y + SETUP_LAYOUT_BUTTON_H <= SETUP_LAYOUT_H);
    /* each frame's rows inside it (24-unit fields) */
    CHECK(SETUP_LAYOUT_DATA_NOTE + SETUP_LAYOUT_DATA_NOTE_H <= SETUP_LAYOUT_DATA_H);
    CHECK(SETUP_LAYOUT_CFG_PATH + 24 <= SETUP_LAYOUT_CFG_SPEECH && SETUP_LAYOUT_CFG_SPEECH + 24 <= SETUP_LAYOUT_CFG_MUSIC);
    CHECK(SETUP_LAYOUT_CFG_MUSIC + 24 <= SETUP_LAYOUT_NOTES);
    CHECK(SETUP_LAYOUT_NOTES + SETUP_LAYOUT_NOTES_H <= SETUP_LAYOUT_CFG_H);
    CHECK(SETUP_LAYOUT_FILES_ROW + 3 * SETUP_LAYOUT_FILES_PITCH + 24 <= SETUP_LAYOUT_FILES_H);
    CHECK(SETUP_LAYOUT_DISPLAY_ROW + 24 <= SETUP_LAYOUT_DISPLAY_H);
    /* the budget: 900 pixels at 150 % */
    CHECK(outer_150(SETUP_LAYOUT_H) <= SETUP_LAYOUT_BUDGET_150);
    CHECK(SETUP_LAYOUT_FRAME_X + SETUP_LAYOUT_FRAME_W <= SETUP_LAYOUT_W);
}

static void flag_windows(void)
{
    unsigned split, rows[2] = {0, 0}, worst = 0;
    for (int floppy = 0; floppy < 2; ++floppy) {
        rows[0] = rows[1] = 0;
        split = setup_flag_split(setup_addons, setup_addon_count, floppy);
        CHECK(split > 0 && split < setup_addon_count); /* two columns */
        for (unsigned i = 0; i < setup_addon_count; ++i) {
            rows[i >= split] += setup_flag_offered(&setup_addons[i], floppy) != 0;
            if (setup_addons[i].parent >= 0) {
                CHECK(((unsigned)setup_addons[i].parent >= split) == (i >= split)); /* a child in its parent's column */
            }
        }
        CHECK(rows[0] >= rows[1] && rows[0] - rows[1] <= 2u);
        worst = rows[0] > worst ? rows[0] : worst;
    }
    /* the Addons window (setup_win32.c flags_window) at 150 % */
    CHECK(outer_150(70 + (int)worst * SETUP_LAYOUT_FLAG_ROW + 3 * 30 + 10 + 46) <= SETUP_LAYOUT_BUDGET_150);
    CHECK((18 + 2 * SETUP_LAYOUT_FLAG_COLUMN_W + 8) * 3 / 2 <= 1920);
    /* the Bugfixes window keeps one column */
    CHECK(setup_flag_split(setup_bugfixes, setup_bugfix_count, 0) == setup_bugfix_count);
    /* synthetic lists: below the threshold one column; a parent at the split takes its child along */
    {
        static const setup_flag few[3] = {{"a", "A", -1, 0}, {"b", "B", -1, 0}, {"c", "C", -1, 0}};
        static const setup_flag many[12] = {{"a", "A", -1, 0}, {"b", "B", -1, 0}, {"c", "C", -1, 0},
                                            {"d", "D", -1, 0}, {"e", "E", -1, 0}, {"f", "F", -1, 0},
                                            {"g", "G", 5, 0},  {"h", "H", -1, 0}, {"i", "I", -1, 0},
                                            {"j", "J", -1, 0}, {"k", "K", -1, 0}, {"l", "L", -1, 1}};
        CHECK(setup_flag_split(few, 3, 0) == 3);
        CHECK(setup_flag_split(many, 12, 1) == 7); /* 12 offered: 6 + G (F's child) */
        CHECK(setup_flag_split(many, 12, 0) == 7); /* 11 offered: 6 + G */
    }
}

int main(void)
{
    main_window();
    flag_windows();
    if (failures) {
        fprintf(stderr, "phase404 setup layout: %d failed checks\n", failures);
        return 1;
    }
    printf("phase404 setup layout: PASS\n");
    return 0;
}
