/* Phase 393: owner-approved notices for quests and titles (add-on quest_award_notices), NOT original behavior.
 * The module observes the game: it never changes DS, RNG, clocks, saves, sprite handles or the game's framebuffer.
 * Each notice is drawn on a private copy of the displayed page with the game's own font, frame tiles and sprites
 * (include/xeen/addon/quest_award_notices.h has the owner's choices). */
#include "xeen/addon/quest_award_notices.h"
#include "xeen/byte_order.h"
#include "xeen/character_record.h"
#include "xeen/ds_globals.h"
#include "xeen/game.h"
#include "xeen/party.h"
#include "xeen/raster.h"
#include "xeen/resources.h"
#include "xeen/sprites.h"
#include "xeen/text_window.h"
#include <stdio.h>
#include <string.h>

/* The original-derived window rectangles the other overlays use (an open window over the notice hides it). */
#include "../../graphics/window_table.inc"

enum {
    QUEST_COUNT = 56,      /* the Current Quests' flags: entry n is bit n + 1 of XEEN_DS_QUEST_FLAGS (3E58D) */
    QUEUE_SIZE = 32,       /* notices waiting to be shown */
    PENDING_SIZE = 64,     /* titles received since the last flush */
    TEXT_BYTES = 64,       /* one notice line */
    NAME_BYTES = 16,       /* a character's name: the record's first 16 bytes */
    TABLE_WINDOWS = 42,    /* window flags 42..47 are zero-size entries (set during exploration) */
    WINDOW_RUNTIME = 28,   /* a runtime-defined window: no rectangle, so it always counts as covering */
    WINDOW_BUTTON = 39,    /* a pressed button's frame: never over the notice */
    VIEW_CENTRE = 116,     /* the 3D view (8..223)'s centre column */
    CLIP_LEFT = 8, CLIP_TOP = 8, CLIP_RIGHT = 224, CLIP_BOTTOM = 141, /* the notice shows inside the 3D view */
    SHOWN_Y = 10,          /* the notice's top row while it stays */
    QUEST_W = 208, QUEST_H = 48, TITLE_W = 202, TITLE_H = 44,
    PANEL_W = QUEST_W, PANEL_H = QUEST_H,
    ROD_X = 24, ROD_Y = 131, ROD_W = 186, ROD_H = 17, /* the bar under the 3D view in back.raw + global.icn 0 */
    CROWN_X = 87, CROWN_Y = 7,                        /* the crown inside the rod's gem (rod coordinates) */
    ICON_NEW = 28, ICON_DONE = 22,                    /* view.icn: the scroll, the green star gem */
    ICON_X = 7, ICON_Y = 12,
    FILE_BYTES = 0x8000, AWARD_BYTES = 0x1000
};
/* Animation (milliseconds): slide in, stay, slide out, then a pause before the next notice. */
#define SLIDE_NS UINT64_C(400000000)
#define HOLD_NS  UINT64_C(3000000000) /* owner after Phase 393 (Phase 394): 3 s, was 4 s */
#define GAP_NS   UINT64_C(300000000)
/* A notice a window covers after it has been displayed this long is dropped, not shown again (owner, Phase 394). */
#define RESHOW_NS UINT64_C(1000000000)
#define HEADLESS_TICK_NS UINT64_C(54925439) /* one BIOS tick: the headless developer clock's step */

typedef enum { NOTICE_QUEST_NEW, NOTICE_QUEST_DONE, NOTICE_TITLE } notice_kind;
typedef struct {
    notice_kind kind;
    char head[TEXT_BYTES], body[TEXT_BYTES];
} notice;
/* A title one member received, kept until the notices are built (all members' titles of one event together). */
typedef struct {
    uint8_t award, roster;
    char name[NAME_BYTES + 1], title[TEXT_BYTES];
} pending_title;
/* What the notices compare with: the quest flags, and per party slot its roster member and held titles. */
typedef struct {
    int valid;
    uint8_t quests[QUEST_COUNT];
    unsigned party;
    uint8_t roster[XEEN_PARTY_SLOTS];
    uint8_t held[XEEN_PARTY_SLOTS][XEEN_AWARD_COUNT];
} baseline;

int xeen_quest_award_notices_on;
static const xeen_game *bound_game;
static struct {
    int loaded;
    xeen_text_window font;
    uint8_t view_icn[FILE_BYTES];
    size_t view_icn_size;
    uint8_t award_bin[AWARD_BYTES];
    size_t award_bin_size;
    int16_t rod[ROD_H][ROD_W]; /* -1: transparent */
} res;
static baseline base;
static notice queue[QUEUE_SIZE];
static unsigned queue_head, queue_count;
static pending_title pending[PENDING_SIZE];
static unsigned pending_count;
static struct {
    int active, x, w, h;
    uint64_t start;
    int16_t pixels[PANEL_H][PANEL_W]; /* -1: transparent */
} shown;
static uint64_t next_start, headless_clock;
static uint8_t scratch[2][XEEN_PRESENT_PIXELS];
static uint8_t overlay_page[XEEN_PRESENT_PIXELS];

#include "short_names.inc"

/* The crown in the rod's gem (owner's choice 2 of five): gold 52, ruby 184, sapphire 36, dark gold 59. */
static const char *const crown_rows[] = {"y...y...y", "yy.yyy.yy", "yyyyyyyyy", "yrybyryby", "yyyyyyyyy",
                                         ".ddddddd."};

/* ------------------------------------------------------------------ resources */

/** Extracts archive member NAME from the first of ARCHIVES' two archives holding it (FIRST tried first) into OUT
 * (at most CAPACITY bytes); returns its size, 0 when neither archive has it or it does not fit. */
static size_t load_member(const xeen_sprite_archives *archives, unsigned first, const char *name, uint8_t *out,
                          size_t capacity)
{
    for (unsigned k = 0; k < 2u; ++k) {
        const xeen_archive *a = archives->cc[(first + k) & 1u];
        xeen_resource_info info;
        size_t n = 0;
        if (!a || xeen_archive_find_named(a, name, strlen(name), &info) != XR_OK || info.size > capacity) {
            continue;
        }
        if (xeen_archive_extract(a, XR_BANK_ASSETS_XOR35, &info, out, capacity, &n) == XR_OK && n) {
            return n;
        }
    }
    return 0;
}

/** Builds the rod as the game draws it (back.raw, then global.icn frame 0 at (8, 8)), keeping only the rod: the
 * empty 3D view (index 0) and the stone's greys (2..31) behind it become transparent. 0 when a file is missing. */
static int build_rod(const xeen_sprite_archives *archives)
{
    uint8_t *page = scratch[0], *global = scratch[1];
    size_t global_size;
    if (load_member(archives, 0, "back.raw", page, XEEN_PRESENT_PIXELS) != XEEN_PRESENT_PIXELS ||
        !(global_size = load_member(archives, 0, "global.icn", global, XEEN_PRESENT_PIXELS)) ||
        xeen_raster_frame(global, global_size, 0, page, XEEN_PRESENT_PIXELS, 8, 8, 0, 0) != XEEN_OK) {
        return 0;
    }
    for (unsigned y = 0; y < ROD_H; ++y) {
        for (unsigned x = 0; x < ROD_W; ++x) {
            uint8_t v = page[(ROD_Y + y) * XEEN_PRESENT_WIDTH + ROD_X + x];
            res.rod[y][x] = (v == 0 || (v >= 2 && v <= 31)) ? -1 : v;
        }
    }
    for (unsigned y = 0; y < sizeof crown_rows / sizeof *crown_rows; ++y) {
        for (unsigned x = 0; crown_rows[y][x]; ++x) {
            static const char keys[] = "yrbd";
            static const uint8_t colours[] = {52, 184, 36, 59};
            const char *at = strchr(keys, crown_rows[y][x]);
            if (crown_rows[y][x] != '.' && at) {
                res.rod[CROWN_Y + y][CROWN_X + x] = colours[at - keys];
            }
        }
    }
    return 1;
}

int xeen_quest_award_notices_start(const void *archives)
{
    const xeen_sprite_archives *a = archives;
    if (res.loaded) {
        xeen_quest_award_notices_on = 1;
        return 1;
    }
    if (!a) {
        return 0;
    }
    for (unsigned i = 0; i < 2u && !res.font.loaded; ++i) {
        if (a->cc[i]) {
            (void)xeen_text_window_load(&res.font, a->cc[i]);
        }
    }
    /* award.bin as the awards view reads it: the Darkside archive's (the full 88 titles) first */
    res.view_icn_size = load_member(a, 0, "view.icn", res.view_icn, sizeof res.view_icn);
    res.award_bin_size = load_member(a, 1, "award.bin", res.award_bin, sizeof res.award_bin - 1u);
    if (!res.font.loaded || !res.view_icn_size || !res.award_bin_size || !build_rod(a)) {
        memset(&res, 0, sizeof res);
        return 0;
    }
    res.award_bin[res.award_bin_size] = 0;
    res.loaded = 1;
    xeen_quest_award_notices_on = 1;
    return 1;
}

/** Forgets the observed state, the waiting notices and the one showing (a new session or the add-on stopped). */
static void reset_session(void)
{
    base.valid = 0;
    queue_head = queue_count = pending_count = 0;
    shown.active = 0;
    next_start = 0;
}

void xeen_quest_award_notices_stop(void)
{
    xeen_quest_award_notices_on = 0;
    bound_game = NULL;
    reset_session();
    memset(&res, 0, sizeof res);
}

void xeen_quest_award_notices_bind(const xeen_game *game)
{
    if (game != bound_game) {
        bound_game = game;
        reset_session();
    }
}

/* ------------------------------------------------------------------ texts */

/** Copies the printable characters (32..126) of SRC, at most LIMIT of them, into DST (SIZE bytes, terminated). */
static void copy_printable(char *dst, size_t size, const char *src, size_t limit)
{
    size_t n = 0;
    for (size_t i = 0; src && i < limit && src[i] && n + 1u < size; ++i) {
        if (src[i] >= 32 && src[i] <= 126) {
            dst[n++] = src[i];
        }
    }
    dst[n] = 0;
}

/** award.bin's text of AWARD (after the file's AWARD-th NUL), NULL past the file. */
static const char *award_text(unsigned award)
{
    size_t at = 0;
    for (unsigned k = 0; k < award; ++k) {
        const char *end = memchr(res.award_bin + at, 0, res.award_bin_size - at);
        if (!end) {
            return NULL;
        }
        at = (size_t)((const uint8_t *)end - res.award_bin) + 1u;
        if (at >= res.award_bin_size) {
            return NULL;
        }
    }
    return (const char *)res.award_bin + at;
}

/** The race name of member record CH (DS:2E94's text), "" when it is not a DS text. */
static const char *race_name(const uint8_t *ds, const uint8_t *ch)
{
    uint8_t race = ch[XEEN_CHARACTER_RACE];
    uint16_t at = xeen_get_le16(ds + (uint16_t)(XEEN_DS_RACE_NAMES + 4u * race));
    return race < 5u && at ? (const char *)ds + at : "";
}

/** Member CH's title AWARD as the awards view writes it (the Warzone count and the race name filled in) into OUT;
 * 0 when award.bin has no such text. */
static int format_title(const uint8_t *ds, const uint8_t *ch, unsigned award, char *out, size_t size)
{
    const char *form = award_text(award);
    char fill[24] = "", text[TEXT_BYTES];
    const char *mark;
    if (!form) {
        return 0;
    }
    copy_printable(text, sizeof text, form, TEXT_BYTES - 1u);
    if ((mark = strchr(text, '%')) && (mark[1] == 'u' || mark[1] == 's')) {
        if (mark[1] == 'u') {
            snprintf(fill, sizeof fill, "%u", (unsigned)ch[XEEN_CHARACTER_AWARDS + award]);
        } else {
            copy_printable(fill, sizeof fill, race_name(ds, ch), sizeof fill - 1u);
        }
        snprintf(out, size, "%.*s%s%s", (int)(mark - text), text, fill, mark + 2);
    } else {
        snprintf(out, size, "%s", text);
    }
    return 1;
}

/* ------------------------------------------------------------------ observing */

/** Whether member record CH holds title AWARD: the awards view's rule (has_award, 46384), except the Warzone count,
 * which counts from its first win (owner: a notice at the first win only). */
static int holds(const uint8_t *ch, unsigned award)
{
    uint8_t b;
    if (award == XEEN_AWARD_WARZONE_WINS) {
        return ch[XEEN_CHARACTER_AWARDS + award] != 0;
    }
    b = ch[XEEN_CHARACTER_AWARDS + xeen_award_slot((uint16_t)award)];
    return xeen_award_high_nibble((uint16_t)award) ? (b & 0xf0) != 0 : (b & 0x0f) != 0;
}

/** The order queued notices are shown in (owner, Phase 394): quest completions, then titles, then new quests;
 * within a kind, the order they were queued. */
static int notice_rank(notice_kind kind)
{
    return kind == NOTICE_QUEST_DONE ? 0 : kind == NOTICE_TITLE ? 1 : 2;
}

/** Moves the queued notice that is shown next (notice_rank's first, the earliest of its kind) to the queue's head. */
static void queue_select(void)
{
    unsigned best = 0;
    notice chosen;
    for (unsigned i = 1; i < queue_count; ++i) {
        if (notice_rank(queue[(queue_head + i) % QUEUE_SIZE].kind) <
            notice_rank(queue[(queue_head + best) % QUEUE_SIZE].kind)) {
            best = i;
        }
    }
    chosen = queue[(queue_head + best) % QUEUE_SIZE];
    for (unsigned i = best; i > 0; --i) {
        queue[(queue_head + i) % QUEUE_SIZE] = queue[(queue_head + i - 1u) % QUEUE_SIZE];
    }
    queue[queue_head] = chosen;
}

/** Removes the queue's head notice (shown, or dropped after its display was cut short). */
static void queue_pop(void)
{
    queue_head = (queue_head + 1u) % QUEUE_SIZE;
    --queue_count;
}

/** Appends a notice of KIND with HEAD and BODY to the queue (dropped when the queue is full). */
static void enqueue(notice_kind kind, const char *head, const char *body)
{
    notice *n;
    if (queue_count >= QUEUE_SIZE) {
        return;
    }
    n = &queue[(queue_head + queue_count++) % QUEUE_SIZE];
    n->kind = kind;
    snprintf(n->head, sizeof n->head, "%s", head);
    snprintf(n->body, sizeof n->body, "%s", body);
}

/** Notes that party slot SLOT (member record CH) newly holds AWARD. */
static void note_title(const uint8_t *ds, const uint8_t *ch, unsigned slot, unsigned award)
{
    pending_title *p;
    if (pending_count >= PENDING_SIZE) {
        return;
    }
    p = &pending[pending_count];
    if (!format_title(ds, ch, award, p->title, sizeof p->title)) {
        return;
    }
    p->award = (uint8_t)award;
    p->roster = ds[XEEN_DS_PARTY_MEMBERS + slot];
    copy_printable(p->name, sizeof p->name, (const char *)ch, NAME_BYTES);
    ++pending_count;
}

/** Records party slot SLOT's member and titles in the baseline without notices (a new baseline, a member who
 * joined or moved). */
static void take_slot(const uint8_t *ds, unsigned slot)
{
    const uint8_t *ch = ds + XEEN_PARTY_RECORD(slot);
    base.roster[slot] = ds[XEEN_DS_PARTY_MEMBERS + slot];
    for (unsigned award = 0; award < XEEN_AWARD_COUNT; ++award) {
        base.held[slot][award] = (uint8_t)holds(ch, award);
    }
}

/** Compares DS with the baseline: a changed quest flag queues its notice at once, a newly held title waits in the
 * pending list until the notices are built; the baseline follows. The first call only takes the baseline. */
static void observe(const uint8_t *ds)
{
    unsigned count = ds[XEEN_DS_PARTY_COUNT];
    if (count > XEEN_PARTY_SLOTS) {
        return;
    }
    for (unsigned n = 0; n < QUEST_COUNT; ++n) {
        uint8_t now = (uint8_t)xeen_ds_get_bit(ds, XEEN_DS_QUEST_FLAGS, n + 1u);
        if (base.valid && now != base.quests[n] && quest_short_names[n]) {
            enqueue(now ? NOTICE_QUEST_NEW : NOTICE_QUEST_DONE, now ? "New Quest" : "Quest Complete",
                    quest_short_names[n]);
        }
        base.quests[n] = now;
    }
    for (unsigned slot = 0; slot < count; ++slot) {
        const uint8_t *ch = ds + XEEN_PARTY_RECORD(slot);
        if (!base.valid || slot >= base.party || base.roster[slot] != ds[XEEN_DS_PARTY_MEMBERS + slot]) {
            take_slot(ds, slot);
            continue;
        }
        for (unsigned award = 0; award < XEEN_AWARD_COUNT; ++award) {
            int now = holds(ch, award);
            if (now && !base.held[slot][award]) {
                note_title(ds, ch, slot, award);
            }
            base.held[slot][award] = (uint8_t)now;
        }
    }
    base.party = count;
    base.valid = 1;
}

/** Turns the pending titles into notices, in the order they were first received: one party notice when every
 * member of the party (PARTY members) got the same title, otherwise one per member. The race title names each
 * member's own race, so it is always per member. */
static void flush_titles(unsigned party)
{
    for (unsigned i = 0; i < pending_count; ++i) {
        unsigned members = 0;
        char head[TEXT_BYTES];
        if (pending[i].award == 0xff) {
            continue; /* already part of an earlier party notice */
        }
        for (unsigned j = i; j < pending_count; ++j) {
            members += pending[j].award == pending[i].award;
        }
        if (members == party && party > 1u && pending[i].award != XEEN_AWARD_RACE) {
            enqueue(NOTICE_TITLE, "The party received a title:", pending[i].title);
            for (unsigned j = i + 1u; j < pending_count; ++j) {
                if (pending[j].award == pending[i].award) {
                    pending[j].award = 0xff;
                }
            }
            continue;
        }
        snprintf(head, sizeof head, "%s received a title:", pending[i].name);
        enqueue(NOTICE_TITLE, head, pending[i].title);
    }
    pending_count = 0;
}

/* ------------------------------------------------------------------ showing */

/** Whether an open window lies over the notice's place (the runtime-defined window always counts; a pressed
 * button's frame never does). */
static int notice_covered(const uint8_t *ds)
{
    for (unsigned window = 0; window < TABLE_WINDOWS; ++window) {
        const uint16_t *r = window_rects[window];
        if (!ds[XEEN_DS_WINDOW_FLAG(window)] || window == WINDOW_BUTTON) {
            continue;
        }
        if (window == WINDOW_RUNTIME) {
            return 1;
        }
        if (r[0] < VIEW_CENTRE + PANEL_W / 2 && r[0] + r[2] > VIEW_CENTRE - PANEL_W / 2 &&
            r[1] < SHOWN_Y + PANEL_H && r[1] + r[3] > CLIP_TOP) {
            return 1;
        }
    }
    return 0;
}

/** Draws notice N at the place it stays into two scratch pages (backgrounds 0 and 1) and keeps the pixels both agree
 * on (the transparent ones differ) as the panel. */
static void build_panel(const notice *n)
{
    char text[3 * TEXT_BYTES];
    int title = n->kind == NOTICE_TITLE;
    shown.w = title ? TITLE_W : QUEST_W;
    shown.h = title ? TITLE_H : QUEST_H;
    shown.x = VIEW_CENTRE - shown.w / 2;
    for (unsigned k = 0; k < 2u; ++k) {
        uint8_t *p = scratch[k];
        memset(p, (int)k, XEEN_PRESENT_PIXELS);
        if (title) {
            uint16_t plaque[4] = {(uint16_t)shown.x, SHOWN_Y + 12, TITLE_W, 32};
            uint16_t bounds[4] = {(uint16_t)(shown.x + 8), SHOWN_Y + 19, TITLE_W - 16, 20};
            (void)xeen_text_frame(p, XEEN_PRESENT_PIXELS, plaque);
            /* reduced font, centred, default colour; then the normal font in colour 32 */
            snprintf(text, sizeof text, "\002\003c\014d%s\n\001\01432%s", n->head, n->body);
            (void)xeen_text_write(&res.font, p, XEEN_PRESENT_PIXELS, bounds, text, NULL);
        } else {
            uint16_t box[4] = {(uint16_t)shown.x, SHOWN_Y, QUEST_W, QUEST_H};
            uint16_t bounds[4] = {(uint16_t)(shown.x + 42), SHOWN_Y + 8, QUEST_W - 50, QUEST_H - 14};
            (void)xeen_text_frame(p, XEEN_PRESENT_PIXELS, box);
            (void)xeen_raster_frame(res.view_icn, res.view_icn_size,
                                    n->kind == NOTICE_QUEST_NEW ? ICON_NEW : ICON_DONE, p, XEEN_PRESENT_PIXELS,
                                    (int16_t)(shown.x + ICON_X), SHOWN_Y + ICON_Y, 0, 0);
            /* normal font, left, the heading in colour 33 (new) or 39 (complete); then the reduced font, default */
            snprintf(text, sizeof text, "\001\003l\014%s%s\n\002\014d%s",
                     n->kind == NOTICE_QUEST_NEW ? "33" : "39", n->head, n->body);
            (void)xeen_text_write(&res.font, p, XEEN_PRESENT_PIXELS, bounds, text, NULL);
        }
    }
    for (int y = 0; y < shown.h; ++y) {
        for (int x = 0; x < shown.w; ++x) {
            size_t at = (size_t)(SHOWN_Y + y) * XEEN_PRESENT_WIDTH + (size_t)(shown.x + x);
            shown.pixels[y][x] = scratch[0][at] == scratch[1][at] ? scratch[0][at] : -1;
        }
    }
    if (title) {
        for (int y = 0; y < ROD_H; ++y) {
            for (int x = 0; x < ROD_W; ++x) {
                if (res.rod[y][x] >= 0) {
                    shown.pixels[y][(TITLE_W - ROD_W) / 2 + x] = res.rod[y][x];
                }
            }
        }
    }
}

/** The notice's top row at time T (nanoseconds since it started): sliding in (easing out), staying, sliding out
 * (easing in); 1 in *DONE once it has gone. */
static int notice_row(uint64_t t, int *done)
{
    int hidden = CLIP_TOP - shown.h, travel = SHOWN_Y - hidden;
    int64_t p;
    *done = 0;
    if (t < SLIDE_NS) {
        p = 1000 - (int64_t)((SLIDE_NS - t) * 1000u / SLIDE_NS); /* per mille */
        p = 1000 - (1000 - p) * (1000 - p) / 1000 * (1000 - p) / 1000;
        return hidden + (int)(travel * p / 1000);
    }
    t -= SLIDE_NS;
    if (t < HOLD_NS) {
        return SHOWN_Y;
    }
    t -= HOLD_NS;
    if (t >= SLIDE_NS) {
        *done = 1;
        return hidden;
    }
    p = (int64_t)(t * 1000u / SLIDE_NS);
    p = p * p / 1000 * p / 1000;
    return SHOWN_Y - (int)(travel * p / 1000);
}

/** PAGE with the panel at row TOP, clipped to the 3D view, in the overlay page. */
static const uint8_t *compose(const uint8_t *page, int top)
{
    memcpy(overlay_page, page, sizeof overlay_page);
    for (int y = 0; y < shown.h; ++y) {
        int row = top + y;
        if (row < CLIP_TOP || row >= CLIP_BOTTOM) {
            continue;
        }
        for (int x = 0; x < shown.w; ++x) {
            int column = shown.x + x;
            if (shown.pixels[y][x] >= 0 && column >= CLIP_LEFT && column < CLIP_RIGHT) {
                overlay_page[(size_t)row * XEEN_PRESENT_WIDTH + (size_t)column] = (uint8_t)shown.pixels[y][x];
            }
        }
    }
    return overlay_page;
}

/** Whether the session shows the world (not the menus, a game over or a movie's hand-off). */
static int session_ready(const xeen_game_view *v)
{
    return v->world_entry_complete && !v->menu_stage && !v->game_over_stage && !xeen_game_handoff(bound_game);
}

const uint8_t *xeen_quest_award_notices_page(const uint8_t *page, uint64_t now_ns)
{
    const uint8_t *ds;
    xeen_game_view v;
    int covered, idle, done, top;
    if (!xeen_quest_award_notices_on || !res.loaded || !bound_game || !page) {
        return page;
    }
    now_ns = now_ns ? now_ns : (headless_clock += HEADLESS_TICK_NS);
    v = xeen_game_inspect(bound_game);
    if (!(ds = xeen_game_ds(bound_game)) || !session_ready(&v)) {
        base.valid = 0; /* the menus may load another game: a new baseline, nothing waiting */
        queue_count = pending_count = 0;
        shown.active = 0;
        return page;
    }
    observe(ds);
    covered = v.cut_kind || ds[XEEN_DS_UI_MODE] == XEEN_UI_MODE_COMBAT || notice_covered(ds);
    idle = !covered && xeen_game_site_kind(v.lifecycle_boundary) == XEEN_SITE_INPUT_POLL;
    if (shown.active && covered) {
        /* a window over the notice: shown again from the start when the place is free if it had been displayed for at
         * most a second, else dropped (owner, Phase 394) */
        shown.active = 0;
        if (now_ns - shown.start > RESHOW_NS) {
            queue_pop();
            next_start = now_ns + GAP_NS;
        }
    }
    if (idle && pending_count) {
        flush_titles(ds[XEEN_DS_PARTY_COUNT]);
    }
    if (!shown.active && idle && queue_count && now_ns >= next_start) {
        queue_select();
        build_panel(&queue[queue_head]);
        shown.active = 1;
        shown.start = now_ns;
    }
    if (!shown.active) {
        return page;
    }
    top = notice_row(now_ns - shown.start, &done);
    if (done) {
        shown.active = 0;
        queue_pop();
        next_start = now_ns + GAP_NS;
        return page;
    }
    return compose(page, top);
}
