/* Phase 341: owner-approved portrait indicators, not original behavior.
 * This module observes equipment; it never changes DS, RNG, clocks, saves,
 * sprite handles or the game's framebuffer. */
#include "xeen/addon/broken_gear_icons.h"
#include "xeen/character_record.h"
#include "xeen/ds_globals.h"
#include "xeen/game.h"
#include "xeen/party.h"
#include "xeen/raster.h"
#include <string.h>

/* The same original-derived window rectangles used by the existing overlays. */
#include "../../graphics/window_table.inc"
#include "icons.inc"

enum { ICON_SIZE = 9, PORTRAIT_SIZE = 32, PORTRAIT_BOTTOM = 182, GEAR_CATEGORIES = 3,
       WINDOW_FLAGS = 42 };

int xeen_broken_gear_icons_on;
static const xeen_game *bound_game;
static uint8_t overlay_page[XEEN_PRESENT_PIXELS];

/** Enables the optional overlay with no bound game. */
void xeen_broken_gear_icons_start(void)
{
    bound_game = NULL;
    xeen_broken_gear_icons_on = 1;
}

/** Disables the overlay and releases the borrowed session. */
void xeen_broken_gear_icons_stop(void)
{
    xeen_broken_gear_icons_on = 0;
    bound_game = NULL;
}

/** Follows the host's current session, including Load and movie hand-offs. */
void xeen_broken_gear_icons_bind(const xeen_game *game)
{
    bound_game = game;
}

/** Returns one bit per nonempty broken gear category, including carried items. */
static unsigned broken_categories(const uint8_t *character)
{
    unsigned mask = 0;
    for (unsigned category = XEEN_ITEMS_WEAPONS; category <= XEEN_ITEMS_ACCESSORIES; ++category) {
        for (unsigned row = 0; row < XEEN_ITEM_ROWS; ++row) {
            const uint8_t *item = character + XEEN_CHARACTER_ITEM(category, row);
            /* Original 366AA can set Broken on empty rows and unequip real gear. */
            if (item[XEEN_ITEM_ROW_ID] && (item[XEEN_ITEM_ROW_STATE] & XEEN_ITEM_BROKEN)) {
                mask |= 1u << category;
                break;
            }
        }
    }
    return mask;
}

/** An open window covering any of the icon hides it; the party bar itself does not. DETAILS is the character view's
 *  stat popup (window 28) while it waits at its poll, NULL otherwise. */
static int icon_covered(const uint8_t *ds, unsigned x, const xeen_game_details_view *details)
{
    for (unsigned window = 0; window < WINDOW_FLAGS; ++window) {
        if (!ds[XEEN_DS_WINDOW_FLAG(window)] || window == XEEN_WINDOW_PARTY_BAR) {
            continue;
        }
        const uint16_t *rect = window_rects[window];
        /* Runtime-sized popups have no rectangle in the static table. The stat popup's own rectangle is known while it
         * waits at its poll (Phase 396, owner report: the icons vanished under any stat popup, which never reaches the
         * portraits); otherwise hide conservatively while either is open rather than draw over one. */
        if (window == 28u && details) {
            rect = details->rect;
        } else if (window == 28u || window == 39u) {
            return 1;
        }
        if (x < rect[0] + rect[2] && x + ICON_SIZE > rect[0] &&
            PORTRAIT_BOTTOM - ICON_SIZE < rect[1] + rect[3] && PORTRAIT_BOTTOM > rect[1]) {
            return 1;
        }
    }
    return 0;
}

/** Composes proposal C over the portrait bottoms, ending immediately above the HP gems. */
const uint8_t *xeen_broken_gear_icons_page(const uint8_t *page)
{
    static const struct { const uint8_t *bytes; size_t size; } icons[GEAR_CATEGORIES] = {
        {weapon_icon, sizeof weapon_icon}, {armor_icon, sizeof armor_icon},
        {accessory_icon, sizeof accessory_icon}};
    int copied = 0;
    if (!xeen_broken_gear_icons_on || !bound_game || !page) {
        return page;
    }
    xeen_game_view view = xeen_game_inspect(bound_game);
    if (!view.world_entry_complete || view.menu_stage || view.game_over_stage || view.cut_kind ||
        xeen_game_handoff(bound_game)) {
        return page;
    }
    const uint8_t *ds = xeen_game_ds(bound_game);
    xeen_game_details_view details;
    const xeen_game_details_view *popup = xeen_game_details(bound_game, &details) ? &details : NULL;
    unsigned count = xeen_active_party_count(ds);
    if (count > XEEN_PARTY_SLOTS) {
        return page;
    }
    for (unsigned slot = 0; slot < count; ++slot) {
        unsigned member = xeen_active_party_slot(ds, slot);
        unsigned portrait_x = ds[XEEN_DS_PORTRAIT_X + slot];
        if (member >= XEEN_PARTY_SLOTS || portrait_x + PORTRAIT_SIZE > XEEN_PRESENT_WIDTH) {
            continue;
        }
        unsigned mask = broken_categories(ds + XEEN_PARTY_RECORDS + member * XEEN_CHARACTER_BYTES);
        unsigned icon_count = 0;
        for (unsigned category = 0; category < GEAR_CATEGORIES; ++category) {
            icon_count += (mask >> category) & 1u;
        }
        unsigned x = portrait_x + PORTRAIT_SIZE - ICON_SIZE * icon_count;
        for (unsigned category = 0; category < GEAR_CATEGORIES; ++category) {
            if (!(mask & (1u << category))) {
                continue;
            }
            if (!icon_covered(ds, x, popup)) {
                if (!copied) {
                    memcpy(overlay_page, page, sizeof overlay_page);
                    copied = 1;
                }
                if (xeen_raster_frame(icons[category].bytes, icons[category].size, 0, overlay_page,
                                      sizeof overlay_page, (int16_t)x, PORTRAIT_BOTTOM - ICON_SIZE,
                                      0, 0) != XEEN_OK) {
                    return page;
                }
            }
            x += ICON_SIZE;
        }
    }
    return copied ? overlay_page : page;
}
