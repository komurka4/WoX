/*
 * The window text layer (Phase 248, from game_menu.c): a window's 4F6F8 frame and 4F1BE border, its text
 * through the 4E38C layout (with the carried write position of the 28876 input line), the input line's cursor
 * and the confirm text. Every session unit draws its window texts through it.
 */
#include "game_internal.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* After a window's layout is initialised, carries the session's text state (WAS: the write state, and the cursor's
 * when CURSOR) into it (xeen_text_layout_carry). Original: 4E38C's one write state for every text call. */
void layout_carry(xeen_game *g, const xeen_text_layout *was, int cursor)
{
    xeen_text_layout_carry(&g->layout, was, cursor);
}
/* WAS's colour and background carried into L (justification and font left as L's: the frame's reset). */
static void layout_carry_modes(xeen_text_layout *l, const xeen_text_layout *was)
{
    l->colour = was->colour;
    l->background = was->background;
}
/* A window opened anew (its open flag was clear) resets the text state's justification and reduced font; the colour
 * is kept. Original: 4F2A1's tail (4F562/4F567) for 1871B with 986C[w] clear. */
void text_frame_reset(xeen_game *g)
{
    if (g->layout_ready) {
        g->layout.justify = 0;
        g->layout.reduced = 0;
    }
}
#define WINDOW_FLAGS 41u /* 986C's open flags: windows 0..40 (XEEN_DS_WINDOW_OPEN) */
/* Evidence only (XEEN_TRACE_TEXT_STATE, stderr; Phase 380): the state L a text in WINDOW starts from, with its write
 * position and the text's first bytes (at most 1,000, the text buffer's size, up to its NUL within SIZE) as "textentry W justify= reduced=
 * colour= background= x= y= hex=". Every session text writer prints it before its 4E38C run. Original: the 4E38C
 * entry's C0C, C0D, BEA, BE8 and BE4/BE6. */
void text_entry_trace(unsigned window, const xeen_text_layout *l, const uint8_t *text, size_t size)
{
    char hex[2001];
    size_t k;
    if (!xeen_presentation_tracing_text_state() || !l || !text) {
        return;
    }
    for (k = 0; k < 1000u && k < size && text[k]; ++k) {
        (void)snprintf(hex + 2u * k, 3, "%02x", (unsigned)text[k]);
    }
    hex[2u * k] = 0;
    fprintf(stderr, "textentry %u justify=%u reduced=%u colour=%u background=%u x=%d y=%d hex=%s\n", window,
            (unsigned)l->justify, (unsigned)l->reduced, (unsigned)l->colour, (unsigned)l->background, l->x, l->y, hex);
}
/* The carried text state a writer with a window of its own starts from: the session's layout, or before any text a
 * fresh one over RECT (border 8). */
static xeen_text_layout carried_state(const xeen_game *g, const uint16_t rect[4])
{
    xeen_text_layout s;
    if (g->layout_ready) {
        return g->layout;
    }
    xeen_text_layout_init(&s, rect, 8);
    return s;
}
static const uint16_t window38[4] = {225, 140, 94, 59}; /* window 38's rectangle (text_window.c's window38_rect) */
/* Evidence only (Phase 380): text_entry_trace for window 38's text, from the state xeen_text_window_show_layout
 * starts it from (xeen_text_window_entry: the carried state, with the frame's reset and home for a closed window). */
void window38_entry_trace(const xeen_game *g, const uint8_t *text, size_t size)
{
    xeen_text_layout c = carried_state(g, window38), s;
    xeen_text_window_entry(&g->text_window, &c, &s);
    text_entry_trace(38, &s, text, size);
}
/* Writes TEXT (SIZE bytes, CR-headed) in window 38 from the carried text state and leaves the text's end state as
 * the session's (owner decision Q-D after Phase 381: the next text starts from it, as 4E38C(26h)'s own state).
 * Returns xeen_text_window_show_layout's status; the state is kept only when the text was written.
 * Original: 315F4's / 337F0's 1871B(26h) and 4E38C(26h). */
xeen_status window38_text(xeen_game *g, const uint8_t *text, size_t size)
{
    xeen_text_layout s = carried_state(g, window38);
    xeen_status st = xeen_text_window_show_layout(&g->text_window, g->presentation, text, size, &s);
    if (st == XEEN_OK) {
        g->layout = s;
        g->layout_ready = 1;
    }
    return st;
}
/* The Who-will prompt's state in WINDOW36 (its frame drawn for its closed window): the window's bounds and home, the
 * frame's reset (justification and font 0), the carried colour and background. Original: 2FA61 1871B(24h)'s 4F2A1
 * (BEA and BE8 kept), then 2FA6F's 4E38C(24h). */
void who_will_entry(const xeen_game *g, const uint16_t window36[4], xeen_text_layout *l)
{
    xeen_text_layout_init(l, window36, 8);
    if (g->layout_ready) {
        layout_carry_modes(l, &g->layout);
    }
}
/* Opens window N on M's window stack (xeen_window_open); a window that was closed there first gets the text state's
 * reset of the frame that opens it (text_frame_reset), at the open, as the original resets it before any later text.
 * M is the session's DS but for a map load's wait box (reload_wait_open: the transition's next state). Every session
 * open whose text follows it goes through here (window_open); open_scroll opens its window after its text and keeps
 * its own reset. Original: 1871B: with 986C[w] clear, 986C[w] set, the stack push and 4F2A1(w), whose tail
 * 4F562/4F567 sets C0C = C0D = 0 (BEA and BE8 kept); an open window: nothing. */
void window_open_in(xeen_game *g, xeen_movement *m, unsigned n)
{
    if (n < WINDOW_FLAGS && !m->ds[XEEN_DS_WINDOW_OPEN + n]) {
        text_frame_reset(g);
    }
    xeen_window_open(m, n);
}
/* window_open_in for the session's own DS. */
void window_open(xeen_game *g, unsigned n)
{
    window_open_in(g, &g->movement, n);
}
/* Draws WINDOW's frame at R (4F6F8), a window not yet open first getting 1871B's font and justification reset
 * (text_frame_reset). Original: 4F2A1's frame (986C[w] clear: 4F562/4F567). */
static void frame_at(xeen_game *g, uint16_t window, const uint16_t r[4])
{
    /* A frame drawn for a window not yet open is 1871B's 4F2A1
     * (986C[w] clear), which ends with C0C = C0D = 0 (4F562/4F567). */
    if (window < WINDOW_FLAGS && !g->movement.ds[XEEN_DS_WINDOW_OPEN + window]) {
        text_frame_reset(g);
    }
    (void)xeen_text_frame(g->presentation->framebuffer, g->presentation->framebuffer_size, r);
}
/* Draws WINDOW's frame alone, as a framed text does before its text (frame_at); nothing for a window the
 * presentation does not define. The yes/no draws its buttons between the two. Original: 2937A's 1871B frame, before
 * its 4AC92 buttons and its 4E38C text. */
void window_frame(xeen_game *g, uint16_t window)
{
    uint16_t r[4];
    if (xeen_presentation_window(g->presentation, window, r)) {
        frame_at(g, window, r);
    }
}
/* Evidence: a location's (Quests', the Cast list's, the map's) 4E38C text bytes as "lwtext WINDOW HEX" (at most
 * 1,000 bytes). */
static void trace_window_text(uint16_t window, const char *text)
{
    char hex[2001];
    size_t k;
    for (k = 0; k < 1000u && text[k]; ++k) {
        (void)snprintf(hex + 2u * k, 3, "%02x", (unsigned)(uint8_t)text[k]);
    }
    hex[2u * k] = 0;
    xeen_presentation_trace_extra("lwtext %u %s", (unsigned)window, hex);
}
/**
 * Writes TEXT into WINDOW through the 4E38C text layout (4F6F8's frame first when FRAMED; presentation only). The
 * text starts inside the window's border (xeen_window_border, 4F1BE; 0 for some windows: window 0's texts, the
 * creation screen, start at its corner). A frame for a window not yet open resets the justification and the font
 * (text_frame_reset). The layout state (justification C0C, font C0D, colour BEA) carries over from the previous
 * text, as 4E38C's code-segment state does. The write position does not: the original keeps one (CS:0BE4/0BE6, set
 * only by CR, 09nnn and 0Bnnn, left by 4F6F8 at its last tile) across all its calls, but the native's other text
 * paths (layouts, dialogues, overlays) keep their own, so each call starts at the window's origin, or with CARRY at
 * the previous call's end (the 28876 input line, menu_window_text_on). A shown 28876 cursor is erased first (4E38C's
 * entry: 4E8DA), and the line entry's cursor follows the text's end (text_cursor_carry).
 */
static void window_text(xeen_game *g, uint16_t window, int framed, const char *text, int carry)
{
    uint16_t r[4], inner[4];
    xeen_presentation *p = g->presentation;
    unsigned border = xeen_window_border(window);
    xeen_presentation_trace_text(window, text); /* Evidence: each 4E38C */
    if (g->location_kind || g->quests_trace || g->list_caster_spells || g->map_active ||
        g->panel_trace) {
        trace_window_text(window, text);
    }
    if (!xeen_presentation_window(p, window, r)) {
        return;
    }
    inner[0] = (uint16_t)(r[0] + border);
    inner[1] = (uint16_t)(r[1] + border);
    inner[2] = (uint16_t)(r[2] - 2u * border);
    inner[3] = (uint16_t)(r[3] - 2u * border);
    if (g->text_cursor_shown) {
        xeen_text_cursor_erase(p->framebuffer, p->framebuffer_size, &g->text_cursor);
        g->text_cursor_shown = 0;
    }
    if (framed) {
        frame_at(g, window, r);
    }
    if (!g->text_window.loaded) {
        (void)xeen_text_window_load(&g->text_window, &g->assets);
    }
    /* The text is 4E38C's own layout (xeen_text_layout_run, the listing port) from 4E38C's carried code-segment
     * state: its entry resets none of it, so the justification C0C, the font C0D and the colour BEA are those the
     * previous 4E38C call (any window) left, until the text's own 03/01/02/0C controls (4E542..4E6C8). The native's
     * single carried copy is g->layout (the paged, NPC and interface texts use it too). E.g. the guild/Cast spell
     * list (window 25h) is drawn in the reduced font that window 19h's "Spells for ..." heading (DS:7282) leaves;
     * the creation's "Exchange ... with..." and "Enter a Name" in the creation screen's last colour (4). Evidence:
     * xeen_dat_evidence/phase154/textstate. */
    {
        xeen_text_layout l = g->layout;
        int ready = g->layout_ready;
        uint16_t rect[4] = {r[0], r[1], r[2], r[3]};
        xeen_text_layout_init(&g->layout, rect, border);
        g->layout_ready = 1;
        if (ready) {
            layout_carry(g, &l, 0);
        }
        if (carry && g->text_cursor_valid) {
            g->layout.x = g->text_cursor.x;
            g->layout.y = g->text_cursor.y;
        }
        if (xeen_presentation_tracing_text_state()) { /* evidence: the state this 4E38C starts from (Phase 379) */
            fprintf(stderr, "textstate window %u justify=%u reduced=%u colour=%u background=%u\n", (unsigned)window,
                    (unsigned)g->layout.justify, (unsigned)g->layout.reduced, (unsigned)g->layout.colour,
                    (unsigned)g->layout.background);
        }
        text_entry_trace(window, &g->layout, (const uint8_t *)text, strlen(text) + 1u);
        if (g->text_window.loaded) {
            (void)xeen_text_layout_run(&g->layout, &g->text_window, p->framebuffer,
                                       (const uint8_t *)text, strlen(text) + 1u, 0);
        }
        text_cursor_carry(g, inner);
    }
}
/* Places the line entry's cursor where the last text left the write position, in the current colours and the
 * window's INNER bounds (after a window text and the NPC window's page). Original: 28876's cursor (4E848) after a
 * 4E38C. */
void text_cursor_carry(xeen_game *g, const uint16_t inner[4])
{
    xeen_text_cursor_init(&g->text_cursor, inner);
    g->text_cursor.x = g->layout.x;
    g->text_cursor.y = g->layout.y;
    g->text_cursor.justify = g->layout.justify;
    g->text_cursor.reduced = g->layout.reduced;
    g->text_cursor.background = g->layout.background;
    xeen_text_cursor_set_colour(&g->text_cursor, g->layout.colour);
    g->text_cursor_valid = 1;
}
void menu_window_text(xeen_game *g, uint16_t window, int framed, const char *text)
{
    window_text(g, window, framed, text, 0);
}
/* Writes TEXT in WINDOW from where the last text left the write position (the line entry's line: an x but no y,
 * below the bank's "Amount" for example). Original: 28876's line (DS:5871 / 587F). */
void menu_window_text_on(xeen_game *g, uint16_t window, const char *text)
{
    window_text(g, window, 0, text, 1);
}
/* The line entry's cursor step: the typed line drawn again at the write position, the cursor's next frame drawn after
 * it (shown once it draws), and the entry's window presented; nothing without a line or a presentation.
 * Original: 28876's tick 288DC..288F6: 4E38C, 4E848, 50BF6. */
void input_cursor_step(xeen_game *g)
{
    xeen_presentation *p = g->presentation;
    if (!g->input_line[0] || !p) {
        return;
    }
    menu_window_text_on(g, g->input_window, g->input_line);
    if (g->text_window.loaded &&
        xeen_text_cursor_draw(&g->text_window, p->framebuffer, p->framebuffer_size, &g->text_cursor,
                              &g->text_cursor_frame) == XEEN_OK) {
        g->text_cursor_shown = 1;
    }
    (void)xeen_presentation_update_window(p, g->input_window);
}
/* Remembers LINE (empty for NULL) and its WINDOW as the entry line the line entry's cursor redraws. Original: the
 * line 28876 redraws (2894F's or 28ABA's 5871/587F line). */
void input_line(xeen_game *g, uint16_t window, const char *line)
{
    g->input_window = window;
    snprintf(g->input_line, sizeof g->input_line, "%s", line ? line : "");
}
