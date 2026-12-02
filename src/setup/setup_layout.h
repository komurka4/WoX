#ifndef XEEN_SETUP_LAYOUT_H
#define XEEN_SETUP_LAYOUT_H
/* Phase 404 (owner request, 2026-12-02): the Win32 settings window's geometry, in 96-dpi units (setup_win32.c scales
 * every value by the screen's DPI), compacted so that the whole window, frame and title bar included, stays within
 * 900 screen pixels at 150 % display scaling (1920x1080 laptops): its client area is at most
 * SETUP_LAYOUT_BUDGET_150 / 1.5 minus the frame. Before Phase 404 the client area was 640 x 804 (about 1250 pixels at
 * 150 %). The changes: the Enhancements frame's two buttons moved into the bottom button row, the Display frame on one
 * line, the XEEN.CFG frame's notes (XEEN.CFG's own note with Create default..., the audio note, the ROM warning with
 * Download) stacked in one shared area as they are shown, the Game files rows 28 apart. GTK sizes its window from its
 * content and takes the same structure (setup_gtk.c). Plain constants: no Win32 type, so a headless test reads them. */

#define SETUP_LAYOUT_W 640 /* the client area's width */
#define SETUP_LAYOUT_FRAME_X 14
#define SETUP_LAYOUT_FRAME_W 612

/* Game data: the Data location, then two lines of note (what will be used) */
#define SETUP_LAYOUT_DATA_Y      8
#define SETUP_LAYOUT_DATA_H      82
#define SETUP_LAYOUT_DATA_PATH   22 /* the path row, from the frame's top */
#define SETUP_LAYOUT_DATA_NOTE   48
#define SETUP_LAYOUT_DATA_NOTE_H 32

/* XEEN.CFG: the location, Speech, Music, then the notes' shared area */
#define SETUP_LAYOUT_CFG_Y      96
#define SETUP_LAYOUT_CFG_H      196
#define SETUP_LAYOUT_CFG_PATH   22
#define SETUP_LAYOUT_CFG_SPEECH 52
#define SETUP_LAYOUT_CFG_MUSIC  82
#define SETUP_LAYOUT_NOTES      112 /* the shared notes area: five lines of the message font */
#define SETUP_LAYOUT_NOTES_H    80

/* Game files: Save, MT-32 roms, SC-55 roms, CD tracks */
#define SETUP_LAYOUT_FILES_Y     298
#define SETUP_LAYOUT_FILES_H     136
#define SETUP_LAYOUT_FILES_ROW   22 /* the first row */
#define SETUP_LAYOUT_FILES_PITCH 28

/* Display: Fullscreen, Lock scale, Window scale, CRT aspect and its note on one line */
#define SETUP_LAYOUT_DISPLAY_Y   440
#define SETUP_LAYOUT_DISPLAY_H   54
#define SETUP_LAYOUT_DISPLAY_ROW 22
/* CRT aspect's note beside it (until Phase 404 "Recommended to set window scale to 5 or 10", on a second line) */
#define SETUP_ASPECT_NOTE "Best at scale 5 or 10"

/* The bottom row: Initial setup..., Addons..., Bugfixes... on the left; Save, Cancel on the right */
#define SETUP_LAYOUT_BUTTONS_Y 502
#define SETUP_LAYOUT_BUTTON_H  28

#define SETUP_LAYOUT_H 540 /* the client area's height */

/* The budget: the window's outer height at 150 % display scaling, and an allowance for its frame and title bar there
 * (a caption of 23 and fixed and modal borders of 2 x 6 at 96 dpi, scaled: 53 pixels, rounded up to 56). */
#define SETUP_LAYOUT_BUDGET_150 900
#define SETUP_LAYOUT_FRAME_150  56

/* The Addons and Bugfixes windows: one row per offered flag, in two columns from SETUP_LAYOUT_FLAG_COLUMNS_FROM offered
 * flags (setup_flag_split); a column is a check box and its wox.cfg key. */
#define SETUP_LAYOUT_FLAG_COLUMNS_FROM 11
#define SETUP_LAYOUT_FLAG_ROW          26
#define SETUP_LAYOUT_FLAG_LABEL_W      370
#define SETUP_LAYOUT_FLAG_KEY_W        165
#define SETUP_LAYOUT_FLAG_COLUMN_W     (SETUP_LAYOUT_FLAG_LABEL_W + SETUP_LAYOUT_FLAG_KEY_W + 20)

#endif
