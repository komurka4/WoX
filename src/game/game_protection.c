/*
 * The floppy edition's operation 47, the manual-word copy protection (Phase 363). Floppy XEEN.DAT only: its event
 * dispatcher sends operation 47 to 2E596, which calls the check 251BE and continues at the next record (2E984) when it
 * returns nonzero, else ends the script as Exit does (2E9A4). The CD has no such operation (op_protection in
 * event_exec.c returns at once there), so nothing here runs in a CD session.
 *
 * The check 251BE, in order (floppy analysis addresses; the CD counterparts of the shared routines in brackets):
 *   1. window 0Bh opened (18551 [1871B]);
 *   2. the world's answer table (DS:94 nonzero: "timer.drv", 5B0h bytes; else "cpstruct", 4B0h) loaded from the
 *      world's archive into the work buffer DS:9FA7 [the CD layout's 9C6F, XEEN_DS_SCRATCH] by 18772 -> 499B9
 *      [4A877: the loaded file's length in 8582], then XOR-decoded in place (byte i ^= i & FFh);
 *   3. one draw random(0, 4Ah) / random(0, 5Ah) (4F61C [504DA]; the caller's AX is the bound) selects a 16-byte record;
 *   4. the prompt (the floppy text DS:53B0) with the record's page, line and word formatted into DS:AF47 [AC0F]
 *      (14BA2 [14BBA]), written into window 0Bh (4D4CE [4E38C]) and the window updated (1840C);
 *   5. up to three line inputs (28876 [2894F]: 20 characters, width C8h, window 0Bh) into its own buffer (each
 *      draws its empty line, then after each edit the line alone: the prompt is not drawn again), each
 *      compared case-insensitively with the record's answer (14CC7 [14CDF]):
 *      a match closes window 0Bh (1859B [18765]), plays sound 14h (18644 [1880E]) and returns 1; an empty or wrong
 *      word plays sound 15h, writes the two "Incorrect!" texts (DS:54B0, DS:54BC) into the window, updates it, and
 *      waits 50 ticks polling the input (252FF's mark, 25304's 1881A [189E3] and 25309's elapsed, while < 32h);
 *   6. after the third failure window 0Bh is closed and the check returns 0.
 * The check writes no persistent game state (Phase 361: party, records, map cache, roster and files unchanged).
 *
 * Add-on protection_skip (owner-approved, NOT original; xeen/addon/protection_skip.h): only steps 2 and 3, then the
 * answer 1, with no window, prompt, input, sound or wait (FLOPPY_PROTECTION_SKIP.md section 6).
 */
#include "game_internal.h"
#include "xeen/addon/protection_skip.h"
#include <stdio.h>
#include <string.h>
/*
 * Where native play stops in the check; each value is the original (floppy) address of the step
 * (tools/xeen_replay/stops.json).
 */
enum {
    PROTECTION_STOP_TABLE = 0x251ec,  /* the world's answer table is missing or not its length (18772 at 251EC) */
    PROTECTION_STOP_RANDOM = 0x2522a, /* the session has no random generator for the draw (4F61C at 2522A) */
    PROTECTION_STOP_PROMPT = 0x25263, /* the prompt does not fit the text buffer (14BA2 at 25263) */
    PROTECTION_STOP_FRAME = 0x25292,  /* the line input's window could not be presented (1806:0816 at 25292) */
    PROTECTION_STOP_SOUND = 0x252c8   /* a sound effect failed (18644 at 252C8 / 252D5) */
};
enum {
    PROTECTION_SOUND_PASS = 0x14, /* 252C6 */
    PROTECTION_SOUND_FAIL = 0x15  /* 252D3 */
};
static const char *protection_string(const xeen_game *g, xeen_protection_text role)
{
    const char *t = xeen_edition_protection_text(g->edition, role);
    return t ? t : "";
}
/* Steps 2 and 3: the world's table loaded into the work buffer and decoded, and the record drawn (its DS offset in
 * protection_record). Returns 0 with *ST the stop when the table or the generator is missing. */
static int protection_table_and_draw(xeen_game *g, xeen_status *st)
{
    xeen_movement *m = &g->movement;
    uint8_t *ds = m->ds;
    unsigned world = ds[XEEN_DS_WORLD];
    size_t length = xeen_edition_protection_table_bytes(world), n = 0;
    uint16_t bound = xeen_edition_protection_bound(world), index = 0;
    uint8_t *table = menu_extract(g, protection_string(g, world ? XEEN_PROTECTION_TABLE_DARKSIDE
                                                               : XEEN_PROTECTION_TABLE_CLOUDS), &n);
    if (!table || n != length) {
        free(table);
        /* the archive lacks the world's answer table, or it is not 4B0h / 5B0h bytes */
        *st = game_stop(g, PROTECTION_STOP_TABLE);
        return 0;
    }
    /* 18772 -> 499B9: the file into DS:9FA7, its length into the loaded-file size word (no CD hooks: floppy) */
    memcpy(ds + XEEN_DS_SCRATCH, table, n);
    free(table);
    xeen_write16(m, XEEN_DS_LOADED_FILE_SIZE, (uint16_t)n);
    xeen_edition_protection_decode(ds + XEEN_DS_SCRATCH, length); /* 251FA..25216 */
    /* 25227: push bound, push 0, 4F61C; the generator receives the caller's AX (the bound). */
    if (!g->event_random || !xeen_entity_rng_range(g->event_random(g->event_random_user, bound), 0, bound, &index)) {
        /* a session without the scripts' random generator */
        *st = game_stop(g, PROTECTION_STOP_RANDOM);
        return 0;
    }
    g->protection_record = (uint16_t)(XEEN_DS_SCRATCH + XEEN_PROTECTION_RECORD_BYTES * index);
    xeen_presentation_trace_extra("protdraw %u %u", (unsigned)bound, (unsigned)index); /* Evidence: 2522F */
    return 1;
}
/* The check's answer AX to the interpreter (op_protection's second pass) and the script resumed. */
static xeen_status protection_answer(xeen_game *g, uint16_t ax)
{
    xeen_presentation_trace_extra("protend %u", (unsigned)ax); /* Evidence: 25328 RETF */
    g->name_owner = NAME_GAME;
    g->panel_stage = 0;
    g->execution.choice_ax = ax;
    g->dispatcher.execution.choice_ax = ax;
    g->phase = XG_STOPPED;
    drive(g);
    return XEEN_SERVICE_REQUIRED;
}
/* A line input of the check (28876 [2894F](BP-28h, 14h, C8h, 0Bh)): the entry flag, an empty word, the keys routed to
 * the entry and its line shown under the prompt; then the entry's poll loop. */
static xeen_status protection_entry(xeen_game *g)
{
    xeen_presentation_trace_extra("protline %u", g->protection_attempt + 1u); /* Evidence: 25292 */
    g->movement.ds[XEEN_DS_TEXT_ENTRY] = 1;
    g->panel_name_length = 0;
    g->word[0] = 0;
    g->name_owner = NAME_PROTECTION;
    if (!entry_prompt_shown(g)) {
        /* the line input's window 0Bh could not be presented */
        return panel_stop(g, PROTECTION_STOP_FRAME);
    }
    return name_poll(g);
}
xeen_status protection_begin(xeen_game *g)
{
    uint8_t *ds = g->movement.ds;
    const uint8_t *record;
    xeen_status st = XEEN_OK;
    int k;
    xeen_presentation_trace_extra("protmark"); /* Evidence: 251BE */
    if (xeen_protection_skip_on) { /* add-on protection_skip: the table and the draw only, then a pass */
        if (!protection_table_and_draw(g, &st)) {
            return st;
        }
        return protection_answer(g, 1);
    }
    xeen_presentation_trace_extra("evopen 11"); /* Evidence: 251C5 18551(0Bh) */
    panel_window(g, XEEN_WINDOW_VIEW, 1);
    if (!protection_table_and_draw(g, &st)) {
        return st;
    }
    record = ds + g->protection_record;
    k = snprintf((char *)ds + XEEN_DS_TEXT_BUFFER_2, 1024, protection_string(g, XEEN_PROTECTION_PROMPT),
                 (unsigned)record[0], (unsigned)record[1], (unsigned)record[2]);
    if (k < 0 || k >= 1024) {
        /* the formatted prompt does not fit the 1024-byte text buffer */
        return game_stop(g, PROTECTION_STOP_PROMPT);
    }
    menu_window_text(g, XEEN_WINDOW_VIEW, WINDOW_FRAMED, ds_text(g, XEEN_DS_TEXT_BUFFER_2)); /* 25271 4D4CE */
    (void)xeen_presentation_update_window(g->presentation, XEEN_WINDOW_VIEW);               /* 2527B 1840C */
    g->protection_attempt = 0;
    return protection_entry(g);
}
xeen_status protection_entered(xeen_game *g)
{
    const uint8_t *answer = g->movement.ds + g->protection_record + XEEN_PROTECTION_ANSWER;
    g->name_owner = NAME_GAME;
    g->panel_stage = 0;
    /* 2529D: an empty line fails without the compare; 252B2: 14CC7(word, record + 3) == 0 is a match. The answer's
     * bytes are the DS's to its end (the compare stops at the first difference or the pair's NUL). */
    if (g->panel_name_length &&
        entry_word_matches(g->word, answer, sizeof g->movement.ds - (size_t)(g->protection_record + XEEN_PROTECTION_ANSWER))) {
        xeen_presentation_trace_extra("evclose 11"); /* Evidence: 252C0 1859B(0Bh) */
        panel_window(g, XEEN_WINDOW_VIEW, 0);
        xeen_presentation_trace_extra("protsound %u", (unsigned)PROTECTION_SOUND_PASS); /* Evidence: 252C8 */
        if (sound_effect(g, PROTECTION_SOUND_PASS) != XEEN_OK) {
            /* the success sound 14h failed */
            return game_stop(g, PROTECTION_STOP_SOUND);
        }
        return protection_answer(g, 1);
    }
    xeen_presentation_trace_extra("protsound %u", (unsigned)PROTECTION_SOUND_FAIL); /* Evidence: 252D5 */
    if (sound_effect(g, PROTECTION_SOUND_FAIL) != XEEN_OK) {
        /* the failure sound 15h failed */
        return game_stop(g, PROTECTION_STOP_SOUND);
    }
    menu_window_text_on(g, XEEN_WINDOW_VIEW, protection_string(g, XEEN_PROTECTION_INCORRECT_LINE)); /* 252E1 */
    menu_window_text_on(g, XEEN_WINDOW_VIEW, protection_string(g, XEEN_PROTECTION_INCORRECT));      /* 252EF */
    (void)xeen_presentation_update_window(g->presentation, XEEN_WINDOW_VIEW);                       /* 252F9 */
    /* The wait's stage, entered without a new poll session: its polls are the original's own, no replay key. */
    xeen_presentation_trace_extra("protwait"); /* Evidence: 252FF */
    g->protection_marked = 0;
    g->panel_stage = PANEL_PROTECTION_WAIT;
    g->phase = XG_STOPPED;
    g->lifecycle_boundary = PROTECTION_WAIT_BOUNDARY;
    g->command_status = XGC_PENDING_INPUT;
    return XEEN_SERVICE_REQUIRED;
}
/*
 * The "Incorrect!" wait, one pass per resume: the frame clock marked on the first (252FF 4DB4F [4EA0D]), the input
 * polled (25304 1881A [189E3]: a key is read and dropped, as the original's), the ticks since the mark read (25309
 * 4DB5E [4EA1C]); fewer than 50 (signed) waits on. Then the next attempt, or after the third the window closed and
 * the answer 0.
 */
xeen_status protection_wait(xeen_game *g, xeen_timer_bios bios, void *user)
{
    xeen_status status;
    if (!g->protection_marked) {
        if ((status = frame_base(g, bios, user)) != XEEN_OK) {
            return status;
        }
        g->protection_marked = 1;
    }
    (void)panel_poll(g);
    g->protection_elapsed = (xeen_timer_elapsed_state){0, XEEN_TIMER_FRAME_ELAPSED};
    if ((status = timer_ticks(g, &g->protection_elapsed, bios, user)) != XEEN_OK) {
        return status;
    }
    g->protection_elapsed = (xeen_timer_elapsed_state){0, 0};
    if ((int16_t)g->timer_registers.ax < (int16_t)XEEN_PROTECTION_WAIT_TICKS) {
        return XEEN_SERVICE_REQUIRED;
    }
    xeen_presentation_trace_extra("protwaited %u", (unsigned)g->timer_registers.ax); /* Evidence: 25313 */
    if (++g->protection_attempt < XEEN_PROTECTION_ATTEMPTS) {
        return protection_entry(g);
    }
    xeen_presentation_trace_extra("evclose 11"); /* Evidence: 2531E 1859B(0Bh) */
    panel_window(g, XEEN_WINDOW_VIEW, 0);
    return protection_answer(g, 0);
}
