/* Phase 403: the owner-approved add-on pointer_overscan (NOT original; xeen/addon/pointer_overscan.h; owner decisions
 * of 2026-12-02). Headless, through the platform's own pointer entry (the X11 and Win32 backends' xeen_platform_mouse_event)
 * and its composed picture (xeen_platform_shown), at scale 3:
 *  - with the add-on on, the game's position (the pointer the presentation samples, the queued click) stays in the
 *    INT 33h range x 2..309 / y 2..187 for the 9x11 cursor, while the drawn hotspot follows the pointer to 0..319 /
 *    0..199: one arrow column at x 319, one row at y 199, the hotspot pixel alone at (319, 199), the whole arrow at
 *    (0, 0); a point outside the picture is no event (nothing moves);
 *  - a click at the window points of (319, 199) and of (309, 187) queues the same sample, add-on on or off;
 *  - with the add-on off, the drawn position is the game's and the picture at (309, 187) is today's.
 * The repaint of a move inside the new zone (cursor_stale, never true headless) is the Win32 window mock's named case
 * 16 (test_phase298_win32_window.c).
 *
 * Evidence mode (developer-only, not a CTest): ARGV = OUT_DIR BACKGROUND.bin CURSOR.bin, the background a 64000-byte
 * page and the cursor 99 pixels then 99 opacity bytes (9x11); writes the composed pictures OUT_DIR/NAME.bin. */
#include "xeen/platform.h"
#include "xeen/addon/pointer_overscan.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c)                                                       \
    do {                                                               \
        if (!(c)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); \
            ++failures;                                                \
        }                                                              \
    } while (0)

enum { W = 320, H = 200, CW = 9, CH = 11, SCALE = 3 };
static uint8_t frame[W * H], palette[768], cursor[CW * CH], opacity[CW * CH], shown[W * H], shown_pal[768];

/* The window pixel inside logical pixel (X, Y) at scale 3 (its centre column/row). */
static int wx(unsigned x) { return (int)(x * SCALE + 1u); }

static xeen_platform *open_platform(int overscan)
{
    char error[200] = "";
    xeen_platform *p = xeen_platform_open("Phase403", SCALE, 1, error, sizeof error);
    if (!p) {
        fprintf(stderr, "open failed: %s\n", error);
        return NULL;
    }
    xeen_platform_set_cursor(p, cursor, opacity, CW, CH);
    xeen_platform_set_pointer_limits(p, CW, CH); /* mouse.icn frame 0's cell (fit_pointer_cursor) */
    xeen_platform_set_pointer_overscan(p, overscan);
    (void)xeen_platform_present(p, frame, palette);
    return p;
}

/* Moves the pointer to logical (X, Y); 1 when the game's position is (GX, GY) and the drawn one (DX, DY). */
static int move_to(xeen_platform *p, unsigned x, unsigned y, unsigned gx, unsigned gy, unsigned dx, unsigned dy)
{
    uint16_t px = 0, py = 0, qx = 0, qy = 0;
    if (!xeen_platform_mouse_event(p, wx(x), wx(y), 0, 0)) {
        return 0;
    }
    return xeen_platform_pointer(p, &px, &py) && px == gx && py == gy && xeen_platform_drawn_pointer(p, &qx, &qy) &&
           qx == dx && qy == dy;
}

/* The composed picture differs from the frame exactly where the cursor's opaque pixels fall inside the screen with the
 * hotspot at (X, Y), each the cursor's own pixel: returns the number of cursor pixels on screen, or -1 on a mismatch. */
static int cursor_pixels_at(xeen_platform *p, int x, int y)
{
    int n = 0;
    xeen_platform_shown(p, shown, shown_pal);
    for (int sy = 0; sy < H; ++sy) {
        for (int sx = 0; sx < W; ++sx) {
            int cx = sx - x, cy = sy - y;
            int inside = cx >= 0 && cy >= 0 && cx < CW && cy < CH && opacity[cy * CW + cx];
            uint8_t want = inside ? cursor[cy * CW + cx] : frame[sy * W + sx];
            if (shown[sy * W + sx] != want) {
                return -1;
            }
            n += inside;
        }
    }
    return n;
}

/* The click a left press at logical (X, Y) queues (popped through the platform's input provider). */
static int click_at(xeen_platform *p, unsigned x, unsigned y, xeen_mouse_sample *s)
{
    xeen_input_provider in = xeen_platform_input(p);
    memset(s, 0, sizeof *s);
    if (!xeen_platform_mouse_event(p, wx(x), wx(y), 1, 1) || !xeen_platform_mouse_event(p, wx(x), wx(y), 1, 0)) {
        return 0;
    }
    return in.mouse(in.user, s) && s->click;
}

static void synthetic_inputs(void)
{
    for (unsigned i = 0; i < sizeof frame; ++i) {
        frame[i] = (uint8_t)(1u + i % 97u); /* never a cursor pixel value (>= 100) */
    }
    for (unsigned i = 0; i < sizeof palette; ++i) {
        palette[i] = (uint8_t)(i % 64u);
    }
    for (unsigned i = 0; i < CW * CH; ++i) {
        cursor[i] = (uint8_t)(100u + i); /* every pixel distinct */
        opacity[i] = 1;
    }
}

static void overscan_on(void)
{
    xeen_platform *p = open_platform(1);
    CHECK(p != NULL);
    if (!p) {
        return;
    }
    /* the right edge: the game at 309 (318 - 9), one arrow column drawn at x 319 */
    CHECK(move_to(p, 319, 100, 309, 100, 319, 100));
    CHECK(cursor_pixels_at(p, 319, 100) == CH);
    /* the bottom edge: the game at 187 (198 - 11), one arrow row drawn at y 199 */
    CHECK(move_to(p, 100, 199, 100, 187, 100, 199));
    CHECK(cursor_pixels_at(p, 100, 199) == CW);
    /* the corner: the hotspot pixel alone */
    CHECK(move_to(p, 319, 199, 309, 187, XEEN_POINTER_OVERSCAN_RIGHT, XEEN_POINTER_OVERSCAN_BOTTOM));
    CHECK(cursor_pixels_at(p, 319, 199) == 1 && shown[199 * W + 319] == cursor[0]);
    /* a point past the picture (the window's last pixel is 959, 599) is no event: nothing moves */
    CHECK(!xeen_platform_mouse_event(p, W * SCALE, 300, 0, 0) && !xeen_platform_mouse_event(p, 300, H * SCALE, 0, 0));
    CHECK(cursor_pixels_at(p, 319, 199) == 1);
    /* the image's last window column maps to 319 */
    CHECK(xeen_platform_mouse_event(p, W * SCALE - 1, 300, 0, 0));
    CHECK(cursor_pixels_at(p, 319, 100) == CH);
    /* the left and top edges: the hotspot reaches 0 (the game stays at 2), the whole arrow drawn */
    CHECK(move_to(p, 0, 0, 2, 2, 0, 0));
    CHECK(cursor_pixels_at(p, 0, 0) == CW * CH);
    /* back inside the range: both positions the same */
    CHECK(move_to(p, 150, 100, 150, 100, 150, 100));
    CHECK(cursor_pixels_at(p, 150, 100) == CW * CH);
    /* a new range leaves the drawn position alone (not limited by the cursor's size) */
    CHECK(move_to(p, 319, 199, 309, 187, 319, 199));
    xeen_platform_set_pointer_limits(p, CW, CH);
    CHECK(cursor_pixels_at(p, 319, 199) == 1);
    /* the mouse off (CS:16BE 0): no cursor at all, as without the add-on */
    xeen_platform_show_cursor(p, 0);
    CHECK(cursor_pixels_at(p, 319, 199) == -1 && !memcmp(shown, frame, sizeof frame));
    xeen_platform_show_cursor(p, 1);
    xeen_platform_close(p);
}

static void overscan_off(void)
{
    xeen_platform *p = open_platform(0);
    CHECK(p != NULL);
    if (!p) {
        return;
    }
    /* today's behaviour: the drawn position is the game's, the whole arrow at (309, 187) */
    CHECK(move_to(p, 319, 199, 309, 187, 309, 187));
    CHECK(cursor_pixels_at(p, 309, 187) == CW * CH);
    CHECK(move_to(p, 0, 0, 2, 2, 2, 2));
    CHECK(cursor_pixels_at(p, 2, 2) == CW * CH);
    xeen_platform_close(p);
}

/* Decision 1: a click in the new zone acts exactly as a click at the clamped point, the add-on on or off. */
static void click_equivalence(void)
{
    xeen_mouse_sample s[4];
    unsigned k = 0;
    for (int on = 0; on < 2; ++on) {
        xeen_platform *p = open_platform(on);
        CHECK(p != NULL);
        if (!p) {
            return;
        }
        CHECK(click_at(p, 319, 199, &s[k++]));
        CHECK(click_at(p, 309, 187, &s[k++]));
        xeen_platform_close(p);
    }
    for (unsigned i = 0; i < 4; ++i) {
        CHECK(s[i].x == 309 && s[i].y == 187 && s[i].click == 1 && s[i].enabled == 1);
        CHECK(s[i].x == s[0].x && s[i].y == s[0].y && s[i].click == s[0].click && s[i].enabled == s[0].enabled);
    }
}

static int read_file(const char *path, uint8_t *out, size_t n)
{
    FILE *f = fopen(path, "rb");
    size_t got = f ? fread(out, 1, n, f) : 0;
    if (f) {
        fclose(f);
    }
    return got == n;
}

/* Evidence mode: the composed pictures of the owner's cases with the given page and cursor. */
static int evidence(const char *dir, const char *background, const char *cursor_file)
{
    static const struct {
        const char *name;
        int overscan;
        unsigned x, y;
    } shots[] = {{"overscan_right", 1, 319, 96}, {"overscan_bottom", 1, 150, 199}, {"overscan_corner", 1, 319, 199},
                 {"overscan_top_left", 1, 0, 0}, {"off_limit_bottom_right", 0, 319, 199}};
    uint8_t both[CW * CH * 2];
    if (!read_file(background, frame, sizeof frame) || !read_file(cursor_file, both, sizeof both)) {
        fprintf(stderr, "cannot read the evidence inputs\n");
        return 1;
    }
    memcpy(cursor, both, CW * CH);
    memcpy(opacity, both + CW * CH, CW * CH);
    for (unsigned i = 0; i < sizeof shots / sizeof *shots; ++i) {
        char path[1024];
        FILE *f;
        xeen_platform *p = open_platform(shots[i].overscan);
        if (!p) {
            return 1;
        }
        (void)xeen_platform_mouse_event(p, wx(shots[i].x), wx(shots[i].y), 0, 0);
        xeen_platform_shown(p, shown, shown_pal);
        xeen_platform_close(p);
        snprintf(path, sizeof path, "%s/%s.bin", dir, shots[i].name);
        f = fopen(path, "wb");
        if (!f || fwrite(shown, 1, sizeof shown, f) != sizeof shown) {
            fprintf(stderr, "cannot write %s\n", path);
            if (f) {
                fclose(f);
            }
            return 1;
        }
        fclose(f);
    }
    return 0;
}

int main(int argc, char **argv)
{
    synthetic_inputs();
    if (argc == 4) {
        return evidence(argv[1], argv[2], argv[3]);
    }
    overscan_on();
    overscan_off();
    click_equivalence();
    if (failures) {
        fprintf(stderr, "phase403 pointer_overscan: %d failed checks\n", failures);
        return 1;
    }
    printf("phase403 pointer_overscan: PASS\n");
    return 0;
}
