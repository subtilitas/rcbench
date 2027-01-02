/**
 * @file
 * @brief The settings screen: a hub of tiles, and one renderer over the whole
 * schema.
 *
 * SETUP opens on a grid of tiles, the menu's kind: one per category it
 * holds (PANEL, SENSORS, SD CARD, WIRELESS), and one per screen of its own
 * that SETUP reaches (OUTPUTS, WI-FI, UPDATES, IOMCU).  A category's tile opens
 * its list across the screen's width; SENSORS' and WIRELESS' lists stand
 * right of a left list of their devices and show the selected one's rows
 * (sensors_pane.h, wireless_pane.h, settings_panes.c), each entry with its
 * own scroll.
 * The list walks the rows shared/settings declares (settings_rows.c) and
 * draws each row by its type: a stepper for a number, a toggle for a bool, a choice for an
 * enum.  A tap on a number's value, between its "-" and "+" keys, opens the
 * keypad over the list (ui_setting_keypad.h); its OK sets the value through
 * settings_set(), as a step does.  A category's strings follow its
 * settings, each a row that shows
 * its text and opens the on-screen keyboard on a tap (SD CARD's two log
 * folders, in the keyboard's folder mode).  A new setting is a schema row,
 * and a new tile is a line of k_tiles (settings_screen_int.h); nothing else
 * here changes.  settings_draw.c draws the screen.
 *
 * The home tag that leaves SETUP with settings unsaved and no save asked
 * is held: a warning lists what differs from the stored values and offers
 * SAVE, DISCARD and STAY.  A tile that opens a screen of its own is not a
 * way out, and no route the application takes is held (ui_screen_t.hold).
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_screen.h"
#include "settings_screen_test.h"

#include <stdio.h>
#include <string.h>

#include "imu_view.h"
#include "ports_view.h"
#include "sense_link.h"
#include "sensors_pane.h"
#include "sensors_rows.h"
#include "sensors_watch.h"
#include "settings.h"
#include "supply_screen.h"
#include "settings_rows_int.h"
#include "settings_sensors.h"
#include "tone_link.h"
#include "ui_board.h"
#include "ui_icons.h"
#include "ui_keypad.h"
#include "ui_pinlist.h"
#include "ui_setlist.h"
#include "ui_setting_keypad.h"
#include "ui_text.h"
#include "ui_textkey.h"
#include "ui_widgets.h"

#include "settings_screen_int.h"

/* The screen's state; settings_screen_int.h names it s. */
stg_state_t stg_s;


void settings_screen_invalidate(void)
{
    memset(s.chrome_valid, 0, sizeof(s.chrome_valid));
}

void settings_screen_live(void)
{
    ++s.live_rev;
}

void settings_apply_ui(void)
{
    /* The language with the theme: a change repaints every screen in it
     * on the next frame, through the invalidation below. */
    ui_text_set_language((ui_lang_t)settings_get_int(SET_LANGUAGE));
    ui_theme_set((ui_theme_id_t)settings_get_int(SET_THEME));
    ui_theme_set_brightness(settings_get_int(SET_BRIGHTNESS));
    ui_theme_set_contrast(settings_get_int(SET_CONTRAST));
    ui_router_invalidate();
}

void settings_apply_all(void)
{
    settings_apply_ui();
    supply_screen_limits_changed();
}

void settings_screen_set_unheld(uint16_t sense_rows, uint8_t tone_rows)
{
    if (sense_rows != s.sense_unheld || tone_rows != s.tone_unheld) {
        s.sense_unheld = sense_rows;
        s.tone_unheld  = tone_rows;
        settings_screen_invalidate();
    }
}

/** @brief settings_screen_set_bt_off(): Bluetooth off for this start. */
static bool s_bt_off;

void settings_screen_set_bt_off(bool off)
{
    if (off != s_bt_off) {
        s_bt_off = off;
        settings_screen_invalidate();
    }
}

const char *settings_screen_c6_failed(void)
{
    return s_bt_off ? TR(IMU_ST_BT_OFF_C6) : TR(IMU_ST_C6_FAILED);
}

const char *settings_screen_help(setting_id_t id)
{
    if (settings_fixed(id) && !settings_screen_unheld(id)) {
        return TR(SET_PIN_SOLDERED);
    }
    if (id == SET_INA228_UOHM || id == SET_INA228_MAX_A) {
        /* What works with the other row, in place of the general help and of
         * the general mark's line when this pair is why it is refused. */
        if (!settings_screen_unheld(id) || sensors_rows_i228_over()) {
            return sensors_rows_i228_line(id);
        }
        return TR(SET_UNHELD);
    }
    if (!settings_screen_unheld(id)) {
        return ui_setting_help(id);
    }
    if (settings_sensors_row(id)) {
        return sensors_rows_why(id);
    }
    if ((id == SET_INA228_FACTOR || id == SET_INA228_DIR)
        && (s.sense_unheld & SENSE_LINK_ROW_FRONT_OLD) != 0u) {
        return TR(I228_FRONT_OLD);
    }
    return TR(SET_UNHELD);
}

bool settings_screen_unheld(setting_id_t id)
{
    if (settings_sensors_row(id)) {
        return sensors_rows_unheld(id);
    }
    uint16_t sense = 0u;
    uint8_t  tone  = 0u;
    switch (id) {
    case SET_INA228_EN:    sense = SENSE_LINK_ROW_I228;        break;
    case SET_INA228_ADDR:  sense = SENSE_LINK_ROW_I228_ADDR;   break;
    case SET_INA228_UOHM:  sense = SENSE_LINK_ROW_I228_SHUNT;  break;
    case SET_INA228_MAX_A: sense = SENSE_LINK_ROW_I228_MAX;    break;
    case SET_INA228_FACTOR: sense = SENSE_LINK_ROW_I228_FACTOR; break;
    case SET_INA228_DIR:   sense = SENSE_LINK_ROW_I228_DIR;    break;
    case SET_SENSE_SDA:
    case SET_SENSE_SCL:    sense = SENSE_LINK_ROW_PINS;        break;
    case SET_ENC_EN:       sense = SENSE_LINK_ROW_ENC;         break;
    case SET_TONE_EN:
    case SET_TONE_PIN:
    case SET_TONE_F_MIN:
    case SET_TONE_F_MAX:   tone = TONE_LINK_ROWS_TAP;          break;
    case SET_TONE_SPLIT:
    case SET_TONE_GAP:
    case SET_TONE_PERIODS: tone = TONE_LINK_ROWS_BEEP;         break;
    default:
        break;
    }
    return (s.sense_unheld & sense) != 0u || (s.tone_unheld & tone) != 0u;
}

static const ui_setlist_host_t k_host;

/* ---------------------------------------------------------------- geometry */

bool settings_hub_slot(int index, gfx_rect_t *out)
{
    if (index < 0 || index >= SETTINGS_HUB_SLOTS) {
        return false;
    }
    if (out != NULL) {
        const int col = index % HUB_COLS;
        const int row = index / HUB_COLS;
        *out = gfx_rect_make(HUB_M + col * (HUB_TW + HUB_M),
                             HUB_M + row * (HUB_TH + HUB_M), HUB_TW, HUB_TH);
    }
    return true;
}

int settings_hub_tiles(void)
{
    return stg_tile_count();
}

/** @brief LAYOUT's tile, last on a board whose pins are soldered. */
static const hub_tile_t k_layout_tile =
    HUB_SCREEN(SCREEN_LAYOUT, TX_SET_HUB_LAYOUT, ui_icon_board);

int settings_screen_category(void)
{
    return s.sl.open ? (int)s.cat : -1;
}

int stg_list_x(void)
{
    return (s.sl.open && stg_pane(s.cat) >= 0) ? PANE_X : HUB_M;
}

gfx_rect_t settings_screen_entry_rect(int entry)
{
    const int pane = stg_pane(s.cat);
    const int up = (pane >= 0) ? s.left_scroll[pane] : 0;
    return gfx_rect_make(HUB_M, LIST_Y + entry * ENTRY_PITCH - up, ENTRY_W,
                         ENTRY_H);
}

int stg_left_max(int pane)
{
    const int over = (stg_pane_count(pane) - STG_PANE_SHOWN) * ENTRY_PITCH;
    return over > 0 ? over : 0;
}

/**
 * @brief Scrolls a pane's left list, kept within its ends.
 * @param pane The pane.
 * @param to   The scroll, px.
 */
static void left_scroll_to(int pane, int to)
{
    const int max = stg_left_max(pane);
    to = to < 0 ? 0 : to > max ? max : to;
    if (to != s.left_scroll[pane]) {
        s.left_scroll[pane] = to;
        settings_screen_invalidate();
    }
}

/**
 * @brief Scrolls a pane's left list until its selected entry shows whole.
 * @param pane The pane; -1 for none does nothing.
 */
static void left_show_selected(int pane)
{
    if (pane < 0) {
        return;
    }
    const int top = stg_pane_selected(pane) * ENTRY_PITCH;
    if (top < s.left_scroll[pane]) {
        left_scroll_to(pane, top);
    } else if (top + ENTRY_PITCH > s.left_scroll[pane] + ENTRIES_H) {
        left_scroll_to(pane, top + ENTRY_PITCH - ENTRIES_H);
    }
}

gfx_rect_t stg_tile_rect(int i)
{
    gfx_rect_t r = gfx_rect_make(0, 0, 0, 0);
    (void)settings_hub_slot(i, &r);
    return r;
}

int stg_tile_count(void)
{
    return TILE_COUNT + ((ui_board_roles() != NULL) ? 1 : 0);
}

const hub_tile_t *stg_hub_tile(int i)
{
    return (i >= TILE_COUNT) ? &k_layout_tile : &k_tiles[i];
}

ui_screen_id_t settings_hub_tile_screen(int i)
{
    if (i < 0 || i >= stg_tile_count()) {
        return SCREEN_COUNT;
    }
    const hub_tile_t *t = stg_hub_tile(i);
    return (t->cat < 0) ? t->screen : SCREEN_SETUP;
}

int settings_hub_cat_tile(setting_cat_t cat)
{
    for (int i = 0; i < TILE_COUNT; ++i) {
        if (k_tiles[i].cat == (int)cat) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Finds the hub tile at a point.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return the tile's place in the hub, or -1
 */
static int tile_at(int x, int y)
{
    for (int i = 0; i < stg_tile_count(); ++i) {
        if (gfx_rect_contains(stg_tile_rect(i), x, y)) {
            return i;
        }
    }
    return -1;
}

/* A column of the strip, under the hub's column @p col. */
gfx_rect_t stg_strip_rect(int col)
{
    return ui_setlist_strip_rect(col);
}

gfx_rect_t stg_reset_rect(void)
{
    return stg_strip_rect(1);
}

gfx_rect_t stg_save_rect(void)
{
    return stg_strip_rect(2);
}

/* The one condition the press, the highlight and the render all read. */
bool stg_save_offered(void)
{
    return ui_setlist_save_offered();
}

/* DISCARD changes nothing while the bench is ARMED: see the list's
 * release (ui_setlist.c). */
bool stg_bench_armed(void)
{
    return ui_router_status()->armed;
}

/* ------------------------------------------------------------ the warning */

bool settings_screen_warning(void)
{
    return s.sl.warn;
}

bool settings_screen_warn_line(int i, char *line, size_t n)
{
    return ui_setlist_warn_line(&s.sl, i, line, n);
}

_Static_assert(SETTINGS_WARN_LINES == UI_SL_WARN_LINES,
               "SETUP's warning is the list's");

/**
 * @brief The home tag leaves for @p to: held while something is unsaved and no
 * save is asked for.  A save asked for is the operator saying keep, and
 * holds nothing; a save refused (NOT SAVED) leaves the values dirty and
 * holds it.
 * @param to the screen the home tag leads to; kept for the warning's SAVE and
 *           DISCARD
 * @return true while the leave warning holds it
 */
static bool hold(ui_screen_id_t to)
{
    s.warn_to = to;
    return ui_setlist_warn(&s.sl);
}

int stg_row_count(void)
{
    return settings_screen_rows(s.cat);
}

void stg_clamp_scroll(void)
{
    ui_setlist_clamp(&s.sl);
}

/** @brief A row's box, body pixels; an empty one when scrolled away. */
gfx_rect_t stg_row_rect(int index)
{
    return ui_setlist_row_rect(&s.sl, index);
}

gfx_rect_t settings_screen_list_rect(void)
{
    return ui_setlist_pane(&s.sl);
}

gfx_rect_t settings_screen_row_rect(int row)
{
    return stg_row_rect(row);
}

gfx_rect_t settings_screen_row_part(int row, settings_row_part_t part)
{
    switch (part) {
    case SETTINGS_ROW_MINUS:
        return ui_setlist_row_part(&s.sl, row, UI_SL_PART_MINUS);
    case SETTINGS_ROW_VALUE:
        return ui_setlist_row_part(&s.sl, row, UI_SL_PART_VALUE);
    case SETTINGS_ROW_HOLD:
        return ui_setlist_row_part(&s.sl, row, UI_SL_PART_HOLD);
    case SETTINGS_ROW_PLUS:
    default:
        return ui_setlist_row_part(&s.sl, row, UI_SL_PART_PLUS);
    }
}

/* The entry of row @p index; a string's carries text >= 0. */
settings_row_t stg_row_entry(int index)
{
    return settings_rows_entry(s.cat, index);
}

/* ------------------------------------------------------- the list's host */

/**
 * @brief The rows: the open category's.
 * @return how many
 */
static int host_count(void)
{
    return stg_row_count();
}

/**
 * @brief Row @p i of the open category: a setting, a string, a custom row
 *        or a heading.
 * @param i The row.
 * @return The row.
 */
static ui_setlist_row_t host_row(int i)
{
    const settings_row_t e = stg_row_entry(i);
    if (e.custom != NULL && e.custom->heading) {
        return (ui_setlist_row_t)UI_SL_ROW_HEADING(e.custom->label, NULL);
    }
    if (e.custom != NULL) {
        return (ui_setlist_row_t)UI_SL_ROW_CUSTOM(e.custom);
    }
    if (e.text >= 0) {
        return (ui_setlist_row_t){ (uint8_t)UI_SL_TEXT, e.text,
                                   (setting_id_t)0, TX_COUNT, NULL };
    }
    if (i < 0 || i >= stg_row_count()) {
        return ui_setlist_table_row(NULL, 0, 0);
    }
    return (ui_setlist_row_t)UI_SL_ROW_SETTING(e.id);
}

/**
 * @brief The strip's name: the category's.
 * @return the name in the language in force
 */
static const char *host_name(void)
{
    return ui_setting_category(s.cat);
}

/**
 * @brief RESET names what it resets on a split pane: the selected entry
 *        alone.
 * @param out Takes the label.
 * @param n   Bytes at @p out.
 */
static void host_reset_label(char *out, size_t n)
{
    char entry[24];
    const int pane = stg_pane(s.cat);
    if (pane >= 0) {
        snprintf(out, n, TR(SET_RESET_ONE),
                 stg_pane_name(pane, stg_pane_selected(pane), entry,
                               sizeof(entry)));
    } else {
        snprintf(out, n, "%s", TR(SET_RESET));
    }
}

/** @brief RESET: the category, or a split pane's selected entry. */
static void host_reset(void)
{
    const int pane = stg_pane(s.cat);
    if (pane >= 0) {
        stg_pane_reset(pane, stg_pane_selected(pane));
    } else {
        settings_reset(s.cat);
    }
    settings_apply_all();
}

/**
 * @brief A setting changed by a step or by the keypad: the PANEL rows reach
 *        the interface at once.  After RESET and DISCARD every row may have.
 * @param id The setting that changed; SETTING_COUNT for several.
 */
static void host_changed(setting_id_t id)
{
    if ((int)id == SETTING_COUNT) {
        settings_apply_all();
        return;
    }
    const setting_def_t *d = settings_def(id);
    if (d != NULL && d->cat == SET_CAT_APP) {
        settings_apply_ui();      /* language, theme, brightness, contrast */
    }
}

/** @brief The warning's SAVE and DISCARD: the way out it held. */
static void host_way_out(void)
{
    ui_router_goto(s.warn_to);
}

/**
 * @brief A tap on a tile: a category's list, or a screen of its own.
 * @param index The tile.
 */
static void open_tile(int index);

/**
 * @brief A tap on an entry of a split pane's left list.
 * @param entry The entry.
 */
static void open_entry(int entry);

/**
 * @brief The entry of a split pane's left list under a point.
 * @param x The point's x, in the screen's coordinates.
 * @param y Its y.
 * @return The entry; -1 off every entry and on any other list.
 */
static int entry_at(int x, int y)
{
    const int pane = stg_pane(s.cat);
    if (!s.sl.open || pane < 0 || y < LIST_Y || y >= LIST_Y + ENTRIES_H) {
        return -1;
    }
    for (int e = 0; e < stg_pane_count(pane); ++e) {
        if (gfx_rect_contains(settings_screen_entry_rect(e), x, y)) {
            return e;
        }
    }
    return -1;
}

/**
 * @brief Whether a contact pressed on entry @p entry still is a tap on it:
 *        on the entry and no further than DRAG_SLOP from the press.
 * @param entry The entry.
 * @param x The contact's x, in the screen's coordinates.
 * @param y Its y.
 * @return True where its release selects the entry.
 */
static bool still_on_entry(int entry, int x, int y)
{
    int dx = x - s.sl.press_x, dy = y - s.sl.press_y;
    if (dx < 0) { dx = -dx; }
    if (dy < 0) { dy = -dy; }
    return dx <= DRAG_SLOP && dy <= DRAG_SLOP && entry_at(x, y) == entry;
}

/**
 * @brief A DOWN on SETUP's own: a tile on the hub, an entry of a split
 *        pane's left list.  An entry arms here and selects on its release, as a
 *        row's key; a DOWN the tracker made for a jump arms none.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @param jump the tracker made this DOWN for a jump of the contact
 * @param index receives the tile or the entry; not written on 0
 * @return HIT_TILE, HIT_ENTRY, or 0 for neither
 */
static int host_press(int x, int y, bool jump, int *index)
{
    if (!s.sl.open) {
        const int tile = tile_at(x, y);
        if (tile >= 0) {
            *index = tile;
            return HIT_TILE;
        }
        return 0;
    }
    const int entry = jump ? -1 : entry_at(x, y);
    if (entry >= 0) {
        *index = entry;
        s.left_drag = false;
        s.left_y = y;
        return HIT_ENTRY;
    }
    return 0;
}

/**
 * @brief A MOVE: an entry's press ends where the contact slides off it; on
 *        a left list longer than its pane a drag scrolls it instead, and the
 *        release then selects nothing.
 * @param kind what the press began on, HIT_*
 * @param index its tile or entry
 * @param x the contact's column, body pixels
 * @param y its line, body pixels
 * @return true while the press stands; a tile's always does
 */
static bool host_still(int kind, int index, int x, int y)
{
    const int pane = stg_pane(s.cat);
    if (kind != HIT_ENTRY) {
        return true;
    }
    if (pane >= 0 && stg_left_max(pane) > 0) {
        const int moved = y - s.sl.press_y;
        if (moved > DRAG_SLOP || moved < -DRAG_SLOP) {
            s.left_drag = true;
        }
        if (s.left_drag) {
            left_scroll_to(pane, s.left_scroll[pane] - (y - s.left_y));
            s.left_y = y;
            return true;
        }
    }
    return still_on_entry(index, x, y);
}

/**
 * @brief The tap UP of a tile's or an entry's press.
 * @param kind what the press began on, HIT_*
 * @param index its tile or entry
 * @param x the release's column, body pixels
 * @param y its line, body pixels
 */
static void host_release(int kind, int index, int x, int y)
{
    if (kind == HIT_TILE && !s.sl.open
        && gfx_rect_contains(stg_tile_rect(index), x, y)) {
        open_tile(index);
    } else if (kind == HIT_ENTRY && !s.left_drag
               && still_on_entry(index, x, y)) {
        open_entry(index);
    }
}

/**
 * @brief Why a row takes no change: a setting set on a SAFE bench only
 *        (settings_safe_only(): SCREEN ROTATION, INA228 SOURCE, NODE
 *        SHUNT), held
 *        while ARMED.  The list shows it in place of the help line and on
 *        the band at a press.
 * @param id The setting.
 * @return The reason, NULL while the row takes a change.
 */
static const char *host_locked(setting_id_t id)
{
    return (settings_safe_only(id) && settings_held(id)) ? TR(MO_SET_SAFE_ONLY)
                                                         : NULL;
}

/** @brief SETUP's side of its list. */
static const ui_setlist_host_t k_host = {
    .count       = host_count,
    .row         = host_row,
    .headings    = true,
    .left        = stg_list_x,
    .name        = host_name,
    .reset_label = host_reset_label,
    .reset       = host_reset,
    .help        = settings_screen_help,
    .unheld      = settings_screen_unheld,
    .locked      = host_locked,
    .changed     = host_changed,
    .value       = sensors_watch_value,
    .step        = sensors_watch_step,
    .invalidate  = settings_screen_invalidate,
    .way_out     = host_way_out,
    .press       = host_press,
    .still       = host_still,
    .release     = host_release,
    .decor       = ports_view_decor,
    .parts       = true,
};

/* ------------------------------------------------------------------- input */

/**
 * @brief The screen's state cleared: the tiles, PANEL's list kept for the
 *        first tap, no press, the keyboard and the keypad closed, the IMU's
 *        view and commands empty.
 */
static void reset(void)
{
    const uint16_t sense_unheld = s.sense_unheld;
    const uint8_t tone_unheld = s.tone_unheld;

    memset(&s, 0, sizeof(s));
    s.sense_unheld = sense_unheld;
    s.tone_unheld = tone_unheld;
    ui_setlist_init(&s.sl, &k_host);
    s.cat = SET_CAT_APP;
    sensors_pane_select(SENS_ENTRY_BUS);
    wireless_pane_select(WL_ENTRY_IMU);
    /* WIRELESS > IMU shows the IMU's view and queues its commands: both
     * start empty with the screen. */
    imu_view_reset();
    stg_clamp_scroll();
}

/**
 * @brief SETUP shown: it opens on its tiles, from the menu and from a
 *        screen a tile opened alike; after settings_screen_resume() on the
 *        list as it was left.  The list keeps its category and its scroll;
 *        the keyboard and the keypad are closed.
 */
static void enter(void)
{
    ui_setlist_drop(&s.sl);
    if (!s.resume) {
        s.sl.open = false;
        s.opened = false;
    }
    s.resume = false;
    stg_clamp_scroll();
    settings_screen_invalidate();
}

void settings_screen_resume(void)
{
    s.resume = true;
}

/**
 * @brief SETUP left: the warning, the keyboard and the keypad close, and
 *        what was typed is not taken.
 */
static void leave(void)
{
    /*
     * Nothing is written here.  The SAVE button asks, and the application
     * takes it when the bench is idle.  A request outlives this screen on
     * purpose: the operator has said what they want kept.
     *
     * The warning closes with any way out.  A route the application takes
     * while it shows drops the way out it held, and the values stay as
     * they are, unsaved.
     */
    ui_setlist_drop(&s.sl);
}

/**
 * @brief The home tag: on a list it goes back to the tiles; on the tiles, or
 *        on a list another screen opened (settings_screen_open_on()), it
 *        leaves, through hold().  Over the warning it is STAY, over the
 *        keyboard and the keypad CANCEL.
 * @return True when it closed something or climbed to the tiles; false to
 *         leave SETUP.
 */
static bool back(void)
{
    if (ui_setlist_back(&s.sl)) {
        return true;
    }
    if (!s.sl.open || s.opened) {
        return false;
    }
    s.sl.open = false;
    settings_screen_invalidate();
    return true;
}

/**
 * @brief A frame: the save button's inputs followed, a keypad whose row is
 *        held since it opened closed, a held "-" or "+" repeated, a hold
 *        row's hold moved on, and WIRELESS > IMU's live rows repainted.
 * @param dt_s The frame's time, s.
 */
static void tick(float dt_s)
{
    ui_setlist_tick(&s.sl, dt_s);
    if (stg_entries_moved()) {
        settings_screen_invalidate();    /* a sensor OFF, or another state */
    }
    if (!s.sl.open && !ui_setlist_covered(&s.sl)
        && ui_setlist_save_moved(&s.sl)) {
        settings_screen_invalidate();    /* SAVE on the tiles */
    }
    wireless_pane_imu_tick(dt_s, s.sl.open && s.cat == SET_CAT_WIRELESS);
}

/**
 * @brief A category's list shown, at the scroll a split pane's entry had or
 *        at its top.
 * @param cat The category.
 */
static void open_list(setting_cat_t cat)
{
    if (s.cat != cat) {
        const int was = stg_pane(s.cat);
        if (was >= 0) {
            s.entry_scroll[was][stg_pane_selected(was)] = s.sl.scroll;
        }
        s.cat = cat;
        const int pane = stg_pane(s.cat);
        s.sl.scroll = (pane >= 0)
                          ? s.entry_scroll[pane][stg_pane_selected(pane)] : 0;
    }
    s.sl.open = true;
    left_show_selected(stg_pane(cat));
    stg_clamp_scroll();
    settings_screen_invalidate();
}

static void open_tile(int index)
{
    const hub_tile_t *t = stg_hub_tile(index);
    if (t->cat < 0) {
        ui_router_goto(t->screen);
        return;
    }
    open_list((setting_cat_t)t->cat);
}

/*
 * A tap on an entry of a split pane's left list: its rows, at the scroll
 * the entry had.  What is unsaved stays unsaved and stays in the warning.
 */
static void open_entry(int entry)
{
    const int pane = stg_pane(s.cat);
    if (pane < 0) {
        return;
    }
    s.entry_scroll[pane][stg_pane_selected(pane)] = s.sl.scroll;
    stg_pane_select(pane, entry);
    left_show_selected(pane);
    s.sl.scroll = s.entry_scroll[pane][stg_pane_selected(pane)];
    stg_clamp_scroll();
    settings_screen_invalidate();
}

void settings_screen_open_on(setting_cat_t cat, int entry)
{
    open_list(cat);
    if (stg_pane(cat) >= 0) {
        open_entry(entry);
    }
    s.opened = true;
}

/**
 * @brief One touch event: to the list (ui_setlist.h), which hands a tile's
 *        and an entry's press back through the host's hooks.
 * @param evt The event, in the screen's coordinates.
 */
static void event(const touch_event_t *evt)
{
    ui_setlist_event(&s.sl, evt);
}

/**
 * @brief Touch events were lost between two frames, so this screen's record
 *        of what is on the glass cannot be trusted: the press drops, a key
 *        held on the keyboard or the keypad is let go (ui_setlist_cancel()).
 */
static void cancel(void)
{
    ui_setlist_cancel(&s.sl);
}

/**
 * @brief ui_screen_t's covered: a keypad, a keyboard or the leave warning.
 * @return true while one is up
 */
static bool covered(void) { return ui_setlist_covered(&s.sl); }

/** @brief The screen's table. */
static const ui_screen_t s_screen = {
    .covered = covered,
    .title = "SETUP",
    .reset = reset,
    .enter = enter,
    .leave = leave,
    .tick = tick,
    .event = event,
    .cancel = cancel,
    .render = stg_render,
    .back = back,
    .hold = hold,
    .help_count = stg_help_count,
    .help_page = stg_help_page,
    .invalidate = settings_screen_invalidate,
    .la_ok = true,
};

const ui_screen_t *settings_screen(void)
{
    return &s_screen;
}

int settings_screen_scroll(int *max)
{
    if (max != NULL) {
        *max = s.sl.scroll_max;
    }
    return s.sl.scroll;
}

const ui_textkey_t *settings_screen_textkey(void)
{
    return &s.sl.tk;
}

const ui_keypad_t *settings_screen_keypad(void)
{
    return &s.sl.kp;
}

void settings_screen_type_name(const char *title, const char *text,
                               void (*done)(const char *name))
{
    ui_setlist_type_name(&s.sl, title, text, done);
}

void settings_screen_type_number(const char *title, float value, float min,
                                 float max, int decimals,
                                 void (*done)(float v))
{
    ui_setlist_type_number(&s.sl, title, "", value, min, max, decimals, done);
}

int settings_screen_keypad_setting(void)
{
    return ui_setlist_keypad_setting(&s.sl);
}

bool settings_screen_focus(ui_focus_list_t *out)
{
    if (out == NULL) {
        return false;
    }
    const int pane = stg_pane(s.cat);
    out->list = s.sl.open ? (uint32_t)s.cat + 1u : 0u;
    if (pane >= 0 && s.sl.open) {
        out->list = out->list * 16u + (uint32_t)stg_pane_selected(pane);
    }
    if (!s.sl.open && !s.sl.warn && !s.sl.kp.open && !s.sl.tk.open) {
        /* The hub: a tile a category or a screen, then SAVE. */
        for (int i = 0; i < stg_tile_count(); ++i) {
            const hub_tile_t *t = stg_hub_tile(i);
            (void)ui_focus_add(out, stg_tile_rect(i),
                               (t->cat < 0)
                                   ? ui_router_title(t->screen)
                                   : ui_setting_category(
                                         (setting_cat_t)t->cat));
        }
        if (stg_save_offered()) {
            (void)ui_focus_add(out, stg_save_rect(), TR(SET_SAVE));
        }
        return true;
    }
    const bool plain = s.sl.open && !s.sl.warn && !s.sl.kp.open
                       && !s.sl.tk.open && s.sl.choice_row < 0;
    if (plain && pane >= 0) {
        /* A split pane: its entries first, the selected one in focus. */
        for (int e = 0; e < stg_pane_count(pane); ++e) {
            char name[24];
            (void)ui_focus_add(out, settings_screen_entry_rect(e),
                               stg_pane_name(pane, e, name, sizeof(name)));
        }
        out->start = stg_pane_selected(pane);
    }
    const int start = out->start;
    if (!ui_focus_add_setlist(out, &s.sl)) {
        return false;
    }
    if (plain && pane >= 0) {
        out->start = start;
    }
    return true;
}
