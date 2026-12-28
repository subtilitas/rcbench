/**
 * @file
 * @brief SETUP > UPDATES > SINGLE UPDATES' wireless devices (upd_dev.c), SINGLE
 *         UPDATES opened from OPTIONS first: the WIRELESS DEVICES entry opening
 *         the page, BACK and the home tag closing it, the page covering SINGLE
 *         UPDATES; on the page, for DIAL FIRMWARE, POWER NODE FIRMWARE and
 *         BALANCE NODE FIRMWARE each: the hold at 1,999ms and at 2,000ms, once,
 *         for an update and for a reinstall; a short press's hint on the band;
 *         a tap on the grey hold naming why on the band, for every grey state;
 *         a state change under the finger ending the hold unfired; one press at
 *         a time across the rows, and on SINGLE UPDATES with BACK and the C6
 *         row; the label of every phase of a running update, the node rows
 *         asking for the BOOT hold; the entry's summary and label; CANCEL
 *         UPDATE as a plain tap in every phase before END, grey with its reason
 *         from END on, absent with no update; the line and the labels inside
 *         their fields in both languages; the power node's row and UPDATES'
 *         step naming the display node while its image is the display node's,
 *         and a board no image is for reading NO FIRMWARE with its reason; a
 *         node's rc in its line, in the entry's count and beside the tag of
 *         UPDATES' step.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "bleota.h"
#include "devupd.h"
#include "rcnode.h"
#include "settings.h"
#include "ui_footer.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "upd_c6.h"
#include "upd_dev.h"
#include "upd_screen.h"
#include "upd_wiz_view.h"
#include "upd_wizard.h"

#include "upd_spots.h"
#include "../../shared/ui/update/upd_dev_test.h"

/** @brief The entry's middle on SINGLE UPDATES, body coordinates. @{ */
#define ENTRY_X (UPD_DEV_X + UPD_DEV_W / 2)
#define ENTRY_Y (UPD_DEV_BTN_Y + UPD_DEV_BTN_H / 2)
/** @} */

static const fw_version_t k_carried = { 0u, 25u, 0u, 0u };

static const ui_screen_t *upd(void) { return upd_screen(); }

static float g_kept[SETTING_COUNT];
static bool  g_have_kept;

static bool mem_load(float *values, int count)
{
    if (!g_have_kept) {
        return false;
    }
    memcpy(values, g_kept, (size_t)count * sizeof(float));
    return true;
}

static bool mem_save(const float *values, int count)
{
    memcpy(g_kept, values, (size_t)count * sizeof(float));
    g_have_kept = true;
    return true;
}

static const settings_store_t k_store = { mem_load, mem_save, NULL, NULL };

static void ev(touch_event_type_t type, uint8_t id, int x, int y)
{
    touch_event_t e = { .type = type,
                        .point = { .id = id, .x = (int16_t)x,
                                   .y = (int16_t)y, .strength = 40 } };
    upd()->event(&e);
}

/** @brief Row @p id's hold's middle on the page. @{ */
static int row_x(upd_dev_id_t id)
{
    const gfx_rect_t r = upd_dev_rect(id);
    return r.x + r.w / 2;
}

static int row_y(upd_dev_id_t id)
{
    const gfx_rect_t r = upd_dev_rect(id);
    return r.y + r.h / 2;
}
/** @} */

static upd_dev_view_t view_of(devupd_row_t row)
{
    upd_dev_view_t v;
    memset(&v, 0, sizeof(v));
    v.row = row;
    v.have_image = true;
    v.carried = k_carried;
    v.known = true;
    v.running = (fw_version_t){ 0u, 24u, 0u, 0u };
    return v;
}

static void tap(int x, int y)
{
    ev(TOUCH_EVENT_DOWN, 7, x, y);
    ev(TOUCH_EVENT_UP, 7, x, y);
}

/* SINGLE UPDATES open, every device row READY, the C6 row grey; the
 * devices' page closed. */
static void on_updates(void)
{
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    g_have_kept = false;
    settings_set_store(&k_store);
    settings_init();
    ui_router_init();
    upd()->reset();
    ui_router_goto(SCREEN_UPDATES);
    /* The rows first: OPTIONS is grey while an update runs. */
    const upd_c6_view_t c6 = { .row = FW_C6_ROW_NO_IMAGE };
    upd_c6_set(&c6);
    for (int i = 0; i < UPD_DEV_COUNT; ++i) {
        const upd_dev_view_t v = view_of(DEVUPD_ROW_READY);
        upd_dev_set((upd_dev_id_t)i, &v);
        (void)upd_dev_take((upd_dev_id_t)i);
    }
    upd_open_single(upd());
    ui_router_set_alert(NULL);
}

/* on_updates(), and the page opened by a tap on the entry. */
static void on_page(void)
{
    on_updates();
    tap(ENTRY_X, ENTRY_Y);
}

static void hold_for(upd_dev_id_t id, float seconds)
{
    ev(TOUCH_EVENT_DOWN, 1, row_x(id), row_y(id));
    float left = seconds;
    while (left > 0.0f) {
        const float dt = (left > UI_HOLD_MAX_CREDIT_S) ? UI_HOLD_MAX_CREDIT_S
                                                       : left;
        upd()->tick(dt);
        left -= dt;
    }
}

static bool band_says(const char *text)
{
    const char *a = ui_router_alert();
    return a != NULL && text != NULL && strcmp(a, text) == 0;
}

TEST_CASE(the_entry_opens_the_page_and_back_and_the_home_tag_close_it)
{
    on_updates();
    CHECK(!upd_dev_shown());
    /* A hold's spot on the page is nothing on SINGLE UPDATES. */
    hold_for(UPD_DEV_PNODE, UI_HOLD_S + 0.5f);
    ev(TOUCH_EVENT_UP, 1, row_x(UPD_DEV_PNODE), row_y(UPD_DEV_PNODE));
    CHECK(!upd_dev_take(UPD_DEV_PNODE));
    /* A press that slides off the entry opens nothing. */
    ev(TOUCH_EVENT_DOWN, 1, ENTRY_X, ENTRY_Y);
    CHECK(upd_dev_pressed());
    ev(TOUCH_EVENT_MOVE, 1, ENTRY_X, UPD_DEV_BTN_Y - 30);
    ev(TOUCH_EVENT_UP, 1, ENTRY_X, UPD_DEV_BTN_Y - 30);
    CHECK(!upd_dev_shown());
    tap(ENTRY_X, ENTRY_Y);
    CHECK(upd_dev_shown());
    CHECK(upd()->covered());
    /* BACK closes it. */
    const gfx_rect_t b = upd_dev_back_rect();
    tap(b.x + b.w / 2, b.y + b.h / 2);
    CHECK(!upd_dev_shown());
    /* The home tag closes it and stays on SINGLE UPDATES; a hold under way
     * ends unfired. */
    tap(ENTRY_X, ENTRY_Y);
    hold_for(UPD_DEV_BAL, 1.0f);
    CHECK(upd()->back());
    CHECK(!upd_dev_shown());
    CHECK(upd()->covered());        /* SINGLE UPDATES */
    upd()->tick(2.0f);
    CHECK(!upd_dev_take(UPD_DEV_BAL));
    CHECK(!upd_dev_pressed());
    CHECK(upd()->back());           /* SINGLE UPDATES closes */
    CHECK(!upd()->covered());
    CHECK(!upd()->back());          /* closed: the tag leaves UPDATES */
    /* Leaving UPDATES closes it. */
    upd_open_single(upd());
    tap(ENTRY_X, ENTRY_Y);
    CHECK(upd_dev_shown());
    ui_router_goto(SCREEN_SETUP);
    CHECK(!upd_dev_shown());
    CHECK(!upd()->covered());
}

TEST_CASE(each_hold_fires_at_2s_and_not_at_1999ms)
{
    for (int i = 0; i < UPD_DEV_COUNT; ++i) {
        const upd_dev_id_t id = (upd_dev_id_t)i;
        on_page();
        hold_for(id, UI_HOLD_S - 0.001f);
        CHECK(!upd_dev_take(id));
        upd()->tick(0.001f);
        CHECK(upd_dev_take(id));
        for (int k = 0; k < UPD_DEV_COUNT; ++k) {
            CHECK(!upd_dev_take((upd_dev_id_t)k));   /* only its own */
        }
        upd()->tick(1.0f);
        CHECK(!upd_dev_take(id));
        ev(TOUCH_EVENT_UP, 1, row_x(id), row_y(id));
        CHECK(!upd_dev_take(id));
        CHECK(!upd_dev_pressed());
        CHECK(upd_dev_shown());
    }
}

TEST_CASE(a_short_press_shows_each_rows_hint_and_its_reinstall_hint)
{
    static const ui_text_id_t k_hint[UPD_DEV_COUNT][2] = {
        { TX_HOLD_HINT_DIAL_UPDATE, TX_HOLD_HINT_DIAL_REINSTALL },
        { TX_HOLD_HINT_PNODE_UPDATE, TX_HOLD_HINT_PNODE_REINSTALL },
        { TX_HOLD_HINT_BAL_UPDATE, TX_HOLD_HINT_BAL_REINSTALL },
    };
    for (int i = 0; i < UPD_DEV_COUNT; ++i) {
        const upd_dev_id_t id = (upd_dev_id_t)i;
        on_page();
        hold_for(id, 0.5f);
        ev(TOUCH_EVENT_UP, 1, row_x(id), row_y(id));
        CHECK(!upd_dev_take(id));
        CHECK(band_says(ui_tr(k_hint[i][0])));
        upd_dev_view_t v = view_of(DEVUPD_ROW_REINSTALL);
        v.running = k_carried;
        upd_dev_set(id, &v);
        hold_for(id, 0.5f);
        ev(TOUCH_EVENT_UP, 1, row_x(id), row_y(id));
        CHECK(band_says(ui_tr(k_hint[i][1])));
        hold_for(id, UI_HOLD_S);
        CHECK(upd_dev_take(id));
        ev(TOUCH_EVENT_UP, 1, row_x(id), row_y(id));
    }
}

TEST_CASE(a_tap_on_a_grey_hold_says_why_on_the_band)
{
    static const struct {
        devupd_row_t row;
        ui_text_id_t why;
    } k[] = {
        { DEVUPD_ROW_NO_IMAGE,   TX_DEV_WHY_NO_IMAGE },
        { DEVUPD_ROW_BAD_IMAGE,  TX_DEV_WHY_BAD_IMAGE },
        { DEVUPD_ROW_CHECKING,   TX_DEV_WHY_CHECKING },
        { DEVUPD_ROW_NOT_LINKED, TX_DEV_WHY_NOT_LINKED },
        { DEVUPD_ROW_ARMED,      TX_DEV_WHY_ARMED },
        { DEVUPD_ROW_BUSY,       TX_DEV_WHY_BUSY },
        { DEVUPD_ROW_UPDATING,   TX_DEV_WHY_UPDATING },
    };
    for (int d = 0; d < UPD_DEV_COUNT; ++d) {
        const upd_dev_id_t id = (upd_dev_id_t)d;
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
            on_page();
            const upd_dev_view_t v = view_of(k[i].row);
            upd_dev_set(id, &v);
            ev(TOUCH_EVENT_DOWN, 1, row_x(id), row_y(id));
            upd()->tick(3.0f);
            ev(TOUCH_EVENT_UP, 1, row_x(id), row_y(id));
            CHECK(!upd_dev_take(id));
            CHECK(band_says(ui_tr(k[i].why)));
        }
    }
    const upd_dev_view_t ready = view_of(DEVUPD_ROW_READY);
    CHECK(upd_dev_reason(&ready) == NULL);
    CHECK(upd_dev_reason(NULL) == NULL);
}

TEST_CASE(a_state_change_under_the_finger_ends_the_hold_unfired)
{
    for (int d = 0; d < UPD_DEV_COUNT; ++d) {
        const upd_dev_id_t id = (upd_dev_id_t)d;
        on_page();
        hold_for(id, 1.5f);
        const upd_dev_view_t v = view_of(DEVUPD_ROW_ARMED);
        upd_dev_set(id, &v);
        upd()->tick(1.0f);
        CHECK(!upd_dev_take(id));
        CHECK(!upd_dev_pressed());
        /* Sliding off abandons it as well. */
        on_page();
        hold_for(id, 1.0f);
        ev(TOUCH_EVENT_MOVE, 1, row_x(id), upd_dev_rect(id).y - 20);
        upd()->tick(2.0f);
        CHECK(!upd_dev_take(id));
        CHECK(!upd_dev_pressed());
    }
}

TEST_CASE(one_press_at_a_time_on_the_page_and_on_updates)
{
    /* Two rows: the second finger is nobody's. */
    on_page();
    ev(TOUCH_EVENT_DOWN, 1, row_x(UPD_DEV_DIAL), row_y(UPD_DEV_DIAL));
    ev(TOUCH_EVENT_DOWN, 2, row_x(UPD_DEV_BAL), row_y(UPD_DEV_BAL));
    for (float t = 0.0f; t < UI_HOLD_S + 0.05f; t += 0.05f) {
        upd()->tick(0.05f);
    }
    CHECK(upd_dev_take(UPD_DEV_DIAL));
    CHECK(!upd_dev_take(UPD_DEV_BAL));
    ev(TOUCH_EVENT_UP, 2, row_x(UPD_DEV_BAL), row_y(UPD_DEV_BAL));
    ev(TOUCH_EVENT_UP, 1, row_x(UPD_DEV_DIAL), row_y(UPD_DEV_DIAL));
    /* A row's press keeps BACK from closing the page. */
    const gfx_rect_t b = upd_dev_back_rect();
    ev(TOUCH_EVENT_DOWN, 1, row_x(UPD_DEV_PNODE), row_y(UPD_DEV_PNODE));
    tap(b.x + b.w / 2, b.y + b.h / 2);
    CHECK(upd_dev_shown());
    ev(TOUCH_EVENT_UP, 1, row_x(UPD_DEV_PNODE), row_y(UPD_DEV_PNODE));
    /* On SINGLE UPDATES: BACK's press keeps the entry off. */
    on_updates();
    ev(TOUCH_EVENT_DOWN, 1, UP_BACK_X, UP_BACK_Y);
    ev(TOUCH_EVENT_DOWN, 2, ENTRY_X, ENTRY_Y);
    CHECK(!upd_dev_pressed());
    ev(TOUCH_EVENT_UP, 2, ENTRY_X, ENTRY_Y);
    CHECK(!upd_dev_shown());
    ev(TOUCH_EVENT_UP, 1, UP_BACK_X, UP_BACK_Y);
    CHECK(!upd()->covered());       /* BACK closed SINGLE UPDATES */
    /* The C6 row's press holds the entry off, and the other way. */
    on_updates();
    const upd_c6_view_t c6 = { .row = FW_C6_ROW_READY, .have_image = true };
    upd_c6_set(&c6);
    ev(TOUCH_EVENT_DOWN, 1, UP_C6_X, UP_C6_Y);
    ev(TOUCH_EVENT_DOWN, 2, ENTRY_X, ENTRY_Y);
    CHECK(upd_c6_pressed());
    CHECK(!upd_dev_pressed());
    ev(TOUCH_EVENT_UP, 1, UP_C6_X, UP_C6_Y);
    ev(TOUCH_EVENT_UP, 2, ENTRY_X, ENTRY_Y);
    CHECK(!upd_dev_shown());
    ev(TOUCH_EVENT_DOWN, 1, ENTRY_X, ENTRY_Y);
    ev(TOUCH_EVENT_DOWN, 2, UP_C6_X, UP_C6_Y);
    CHECK(upd_dev_pressed());
    CHECK(!upd_c6_pressed());
    ev(TOUCH_EVENT_UP, 2, UP_C6_X, UP_C6_Y);
    ev(TOUCH_EVENT_UP, 1, ENTRY_X, ENTRY_Y);
    CHECK(upd_dev_shown());
}

TEST_CASE(the_label_follows_the_update_phase)
{
    ui_text_set_language(UI_LANG_EN);
    char out[96];
    upd_dev_view_t v = view_of(DEVUPD_ROW_UPDATING);
    v.phase = DEVUPD_LINK;
    upd_dev_label(UPD_DEV_DIAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "DIAL UPDATE: CONNECTING");
    upd_dev_label(UPD_DEV_PNODE, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "POWER NODE UPDATE: CONNECTING");
    upd_dev_label(UPD_DEV_BAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "BALANCE NODE UPDATE: CONNECTING");
    v.phase = DEVUPD_CONFIRM;
    v.secs = 27u;
    upd_dev_label(UPD_DEV_DIAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "PRESS THE DIAL TO ACCEPT: 27s");
    upd_dev_label(UPD_DEV_PNODE, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD BOOT 1s ON THE NODE: 27s");
    upd_dev_label(UPD_DEV_BAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD BOOT 1s ON THE NODE: 27s");
    v.phase = DEVUPD_SEND;
    v.percent = 142u;
    upd_dev_label(UPD_DEV_DIAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "DIAL UPDATE 100%");
    v.percent = 42u;
    upd_dev_label(UPD_DEV_PNODE, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "POWER NODE UPDATE 42%");
    upd_dev_label(UPD_DEV_BAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "BALANCE NODE UPDATE 42%");
    v.row = DEVUPD_ROW_REINSTALL;
    upd_dev_label(UPD_DEV_DIAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD 2s TO REINSTALL THE DIAL FIRMWARE");
    upd_dev_label(UPD_DEV_PNODE, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD 2s TO REINSTALL THE POWER NODE");
    v.row = DEVUPD_ROW_NOT_LINKED;
    v.known = false;
    upd_dev_label(UPD_DEV_DIAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD 2s TO UPDATE THE DIAL");
    upd_dev_label(UPD_DEV_BAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD 2s TO UPDATE THE BALANCE NODE");
    upd_dev_line(UPD_DEV_DIAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "Dial: not connected. Release: 0.25.0.");
    upd_dev_line(UPD_DEV_PNODE, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "Node: not connected. Release: 0.25.0.");
    /* The image's way takes the label over from every phase. */
    v.row = DEVUPD_ROW_READY;
    v.fetch.run = UPD_FETCH_NET;
    v.fetch.percent = 250u;
    upd_dev_label(UPD_DEV_DIAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "DOWNLOADING 100%");
    v.fetch.run = UPD_FETCH_CHECK;
    upd_dev_label(UPD_DEV_PNODE, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "CHECKING THE FILE");
    v.fetch.run = UPD_FETCH_IDLE;
    v.fetch.src = DEVIMG_SRC_CARD;
    upd_dev_label(UPD_DEV_BAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD 2s TO UPDATE FROM THE SD CARD");
    v.fetch.src = DEVIMG_SRC_RAM;
    upd_dev_label(UPD_DEV_BAL, &v, out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD 2s TO UPDATE THE BALANCE NODE");
}

TEST_CASE(the_entry_counts_the_devices_and_shows_a_running_update)
{
    on_updates();
    char out[96];
    upd_dev_summary(out, sizeof(out));
    CHECK_STR_EQ(out, "Connected: 3 of 3. Another version: 3.");
    upd_dev_entry_label(out, sizeof(out));
    CHECK_STR_EQ(out, "WIRELESS DEVICE FIRMWARE");
    upd_dev_view_t v = view_of(DEVUPD_ROW_NOT_LINKED);
    v.known = false;
    upd_dev_set(UPD_DEV_DIAL, &v);
    v = view_of(DEVUPD_ROW_REINSTALL);
    v.running = k_carried;
    upd_dev_set(UPD_DEV_BAL, &v);
    upd_dev_summary(out, sizeof(out));
    CHECK_STR_EQ(out, "Connected: 2 of 3. Another version: 1.");
    v = view_of(DEVUPD_ROW_UPDATING);
    v.phase = DEVUPD_CONFIRM;
    v.secs = 12u;
    upd_dev_set(UPD_DEV_PNODE, &v);
    upd_dev_entry_label(out, sizeof(out));
    CHECK_STR_EQ(out, "HOLD BOOT 1s ON THE NODE: 12s");
}

/* The line names both rcs, and a node on another rc counts as another
 * version. */
TEST_CASE(a_nodes_line_names_its_rc_and_the_entry_counts_it)
{
    on_updates();
    const fw_version_t rel = { 0u, 24u, 1u, 9u };
    static const uint16_t k_rc[UPD_DEV_COUNT] = { 0u, 8u, 9u };
    for (int i = 0; i < UPD_DEV_COUNT; ++i) {
        const devupd_row_in_t in = {
            .have_image = true, .image_ok = true, .linked = true,
            .known = true, .running = { 0u, 24u, 1u, k_rc[i] },
            .no_rc = i == UPD_DEV_DIAL, .carried = rel,
        };
        upd_dev_view_t v = view_of(devupd_row(&in));
        v.running = in.running;
        v.no_rc = in.no_rc;
        v.carried = rel;
        upd_dev_set((upd_dev_id_t)i, &v);
    }
    char out[96];
    upd_dev_summary(out, sizeof(out));
    CHECK_STR_EQ(out, "Connected: 3 of 3. Another version: 1.");
    upd_dev_line(UPD_DEV_DIAL, upd_dev_view(UPD_DEV_DIAL), out, sizeof(out));
    CHECK_STR_EQ(out, "Dial: 0.24.1. Release: 0.24.1-rc9.");
    upd_dev_line(UPD_DEV_PNODE, upd_dev_view(UPD_DEV_PNODE), out,
                 sizeof(out));
    CHECK_STR_EQ(out, "Node: 0.24.1-rc8. Release: 0.24.1-rc9.");
    ui_text_set_language(UI_LANG_DE);
    upd_dev_line(UPD_DEV_BAL, upd_dev_view(UPD_DEV_BAL), out, sizeof(out));
    CHECK_STR_EQ(out, "Modul: 0.24.1-rc9. Release: 0.24.1-rc9.");
    ui_text_set_language(UI_LANG_EN);
}

/** @brief One row's line and label inside their fields; the line in
 *         @p face. */
static void fits(upd_dev_id_t id, const upd_dev_view_t *v,
                 const gfx_font_t *face)
{
    char line[96];
    upd_dev_line(id, v, line, sizeof(line));
    if (gfx_text_width(face, line, 1) > UPD_DEVP_TEXT_W) {
        T_FAIL("cut: %s", line);
    }
    upd_dev_label(id, v, line, sizeof(line));
    if (gfx_text_width(&gfx_font_10x20, line, 1) > UPD_DEVP_HOLD_W - 32) {
        T_FAIL("cut: %s", line);
    }
    /* The entry shows a running row's label. */
    CHECK(gfx_text_width(&gfx_font_10x20, line, 1) <= UPD_DEV_W - 32
          || v->row != DEVUPD_ROW_UPDATING);
}

/** @brief A row's lines on every board: linked and not linked, beside the
 *         release @p rel and beside none. */
static void lines_fit(upd_dev_id_t id, upd_dev_view_t v, fw_version_t rel,
                      const gfx_font_t *face)
{
    v.running = rel;
    v.carried = rel;
    for (unsigned b = 0u; b < UPD_DEV_BOARD_COUNT; ++b) {
        v.board = (uint8_t)b;
        for (unsigned k = 0u; k < 4u; ++k) {
            v.known = (k & 1u) != 0u;
            v.have_image = (k & 2u) != 0u;
            fits(id, &v, face);
        }
    }
}

/** @brief The widest string drawn on the power node row's line. */
static int s_line_w;

/** @brief gfx_text_watch()'s function: the power node row's line. */
static void watch_line(const gfx_canvas_t *c, gfx_rect_t ink)
{
    (void)c;
    const int y = UPD_DEVP_Y0 + UPD_DEVP_PITCH + UPD_DEVP_LINE_DY;
    if (ink.x < UPD_DEVP_HOLD_X && ink.y >= y - 4 && ink.y < y + 20) {
        s_line_w = ink.w > s_line_w ? ink.w : s_line_w;
    }
}

/* The page draws the line whole: in the rows' face while it fits, in the
 * narrow one past it.  The watch tells the shown part alone, so a cut line
 * is shorter than its text. */
TEST_CASE(the_page_draws_the_widest_line_whole)
{
    static gfx_color_t px[UI_PANEL_W * UI_BODY_H];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, UI_PANEL_W, UI_BODY_H, 0);
    static const struct {
        fw_version_t v;            /**< running, and the release's */
        const gfx_font_t *face;    /**< the line's face */
    } k[] = {
        { { 0u, 24u, 1u, 10u }, &gfx_font_10x20 },
        { { 255u, 255u, 255u, 255u }, &gfx_font_8x16 },
    };
    for (int lang = 0; lang < 2; ++lang) {
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
            on_page();
            ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
            upd_dev_view_t v = view_of(DEVUPD_ROW_REINSTALL);
            v.running = k[i].v;
            v.carried = k[i].v;
            v.board = UPD_DEV_BOARD_DISPLAY;
            upd_dev_set(UPD_DEV_PNODE, &v);
            char line[96];
            upd_dev_line(UPD_DEV_PNODE, &v, line, sizeof(line));
            s_line_w = 0;
            gfx_text_watch(watch_line);
            upd_dev_render_page(&c);
            gfx_text_watch(NULL);
            CHECK_EQ(s_line_w, gfx_text_width(k[i].face, line, 1));
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_lines_and_the_labels_fit_in_both_languages)
{
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        for (int d = 0; d < UPD_DEV_COUNT; ++d) {
            for (int row = DEVUPD_ROW_NO_IMAGE; row <= DEVUPD_ROW_CHECKING;
                 ++row) {
                for (int ph = DEVUPD_LINK; ph <= DEVUPD_RESTART; ++ph) {
                    upd_dev_view_t v = view_of((devupd_row_t)row);
                    v.phase = (uint8_t)ph;
                    v.percent = 100u;
                    v.secs = 35u;
                    /* 0.24.10-rc255 and shorter keep the rows' face; the
                     * widest a STATUS can name takes the narrow one. */
                    lines_fit((upd_dev_id_t)d, v,
                              (fw_version_t){ 0u, 24u, 10u, 255u },
                              &gfx_font_10x20);
                    lines_fit((upd_dev_id_t)d, v,
                              (fw_version_t){ 255u, 255u, 255u, 255u },
                              &gfx_font_8x16);
                }
            }
        }
        char line[96];
        upd_dev_summary(line, sizeof(line));
        CHECK(gfx_text_width(&gfx_font_10x20, line, 1) <= UPD_DEV_W);
        upd_dev_entry_label(line, sizeof(line));
        CHECK(gfx_text_width(&gfx_font_10x20, line, 1) <= UPD_DEV_W - 32);
    }
    ui_text_set_language(UI_LANG_EN);
}

/* CANCEL UPDATE stands while an update runs: a plain tap asks for the
 * cancel in every phase before END; from END on it is grey and the band
 * says the install runs; with no update it is not there. */
TEST_CASE(cancel_is_a_tap_before_end_and_grey_through_the_install)
{
    const gfx_rect_t c = upd_dev_cancel_rect();
    const int cx = c.x + c.w / 2, cy = c.y + c.h / 2;
    /* No update: nothing there. */
    on_page();
    tap(cx, cy);
    CHECK(!upd_dev_take_cancel());
    CHECK(upd_dev_shown());
    static const uint8_t k_live[] = {
        DEVUPD_IDLE, DEVUPD_LINK, DEVUPD_BEGIN, DEVUPD_CONFIRM, DEVUPD_SEND,
    };
    for (size_t i = 0; i < sizeof(k_live); ++i) {
        on_page();
        upd_dev_view_t v = view_of(DEVUPD_ROW_UPDATING);
        v.phase = k_live[i];
        upd_dev_set(UPD_DEV_PNODE, &v);
        ev(TOUCH_EVENT_DOWN, 1, cx, cy);
        CHECK(!upd_dev_take_cancel());        /* the release acts */
        ev(TOUCH_EVENT_UP, 1, cx, cy);
        CHECK(upd_dev_take_cancel());
        CHECK(!upd_dev_take_cancel());        /* once */
        CHECK(upd_dev_shown());
    }
    static const uint8_t k_late[] = { DEVUPD_END, DEVUPD_RESTART };
    for (size_t i = 0; i < sizeof(k_late); ++i) {
        on_page();
        upd_dev_view_t v = view_of(DEVUPD_ROW_UPDATING);
        v.phase = k_late[i];
        upd_dev_set(UPD_DEV_DIAL, &v);
        tap(cx, cy);
        CHECK(!upd_dev_take_cancel());
        CHECK(band_says(TR(DEV_WHY_INSTALLING)));
    }
    /* A row's press keeps the cancel off; sliding off asks nothing. */
    on_page();
    upd_dev_view_t v = view_of(DEVUPD_ROW_UPDATING);
    v.phase = DEVUPD_SEND;
    upd_dev_set(UPD_DEV_BAL, &v);
    ev(TOUCH_EVENT_DOWN, 1, row_x(UPD_DEV_DIAL), row_y(UPD_DEV_DIAL));
    tap(cx, cy);
    CHECK(!upd_dev_take_cancel());
    ev(TOUCH_EVENT_UP, 1, row_x(UPD_DEV_DIAL), row_y(UPD_DEV_DIAL));
    ev(TOUCH_EVENT_DOWN, 1, cx, cy);
    ev(TOUCH_EVENT_MOVE, 1, cx, c.y - 30);
    ev(TOUCH_EVENT_UP, 1, cx, c.y - 30);
    CHECK(!upd_dev_take_cancel());
}

/* An image in memory without a valid release signature: the card's line
 * says so in the warning colour, the band names the reason; a signed one
 * reads as before. */
TEST_CASE(an_unsigned_image_in_memory_warns_on_the_card_and_the_band)
{
    ui_text_set_language(UI_LANG_EN);
    upd_fetch_t f;
    memset(&f, 0, sizeof(f));
    f.src = DEVIMG_SRC_RAM;
    snprintf(f.file, sizeof(f.file), "%s", "rcbench-dial-0.23.16.bin");
    char out[160];
    upd_fetch_line(&f, out, sizeof(out));
    CHECK_STR_EQ(out, "rcbench-dial-0.23.16.bin is downloaded and checked.");
    CHECK(!upd_fetch_warn(&f));
    f.nosig = true;
    upd_fetch_line(&f, out, sizeof(out));
    CHECK_STR_EQ(out, "rcbench-dial-0.23.16.bin: not signed by the rcbench "
                      "release key. Not your own build? Take the release.");
    CHECK(upd_fetch_warn(&f));
    f.sigbad = true;
    upd_fetch_line(&f, out, sizeof(out));
    CHECK_STR_EQ(out, "rcbench-dial-0.23.16.bin: not signed by the rcbench "
                      "release key. Bad signature: take the release's file.");
    upd_fetch_nosig_note(f.file, out, sizeof(out));
    CHECK_STR_EQ(out, "rcbench-dial-0.23.16.bin is not signed by the rcbench "
                      "release key.");
    upd_fetch_check_text(DEVIMG_E_SIG, NULL, NULL, out, sizeof(out));
    CHECK_STR_EQ(out, "The file is not signed by the rcbench release key. Load the release's file.");
    /* the card's hold stays a warning; a download is not */
    f.src = DEVIMG_SRC_CARD;
    CHECK(upd_fetch_warn(&f));
    f.src = DEVIMG_SRC_NET;
    CHECK(!upd_fetch_warn(&f));
}

/* A K518 that cannot accept: the row says so, names what helps, and its
 * hold is dead. */
TEST_CASE(a_k518_that_needs_usb_says_so_and_takes_no_hold)
{
    char line[96];
    upd_dev_view_t v = view_of(DEVUPD_ROW_USB);
    v.board = UPD_DEV_BOARD_K518;
    upd_dev_line(UPD_DEV_DIAL, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "K518: 0.24.0. Flash it over USB once.");
    CHECK_STR_EQ(upd_dev_reason(&v),
                 "This K518's firmware reads no tap to accept: flash it over "
                 "USB once.");
    v.running = (fw_version_t){ 255u, 255u, 255u, 0u };
    fits(UPD_DEV_DIAL, &v, &gfx_font_10x20);
    ui_text_set_language(UI_LANG_DE);
    fits(UPD_DEV_DIAL, &v, &gfx_font_10x20);
    ui_text_set_language(UI_LANG_EN);
}

/* The Dial's row while its Dial is the Guition K518: the line names it
 * and the accept asks for a tap, in both languages and inside their
 * fields; an M5Stack Dial's row stays as it was. */
TEST_CASE(the_k518_names_its_row_and_asks_for_a_tap)
{
    char line[96];
    upd_dev_view_t v = view_of(DEVUPD_ROW_READY);
    v.board = UPD_DEV_BOARD_K518;
    upd_dev_line(UPD_DEV_DIAL, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "K518: 0.24.0. Release: 0.25.0.");
    v = view_of(DEVUPD_ROW_UPDATING);
    v.board = UPD_DEV_BOARD_K518;
    v.phase = DEVUPD_CONFIRM;
    v.secs = 27u;
    upd_dev_label(UPD_DEV_DIAL, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "TAP THE DIAL TO ACCEPT: 27s");
    v.board = UPD_DEV_BOARD_ROW;
    upd_dev_label(UPD_DEV_DIAL, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "PRESS THE DIAL TO ACCEPT: 27s");
    v.board = UPD_DEV_BOARD_K518;
    ui_text_set_language(UI_LANG_DE);
    upd_dev_label(UPD_DEV_DIAL, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "AM DIAL TIPPEN ZUM ANNEHMEN: 27s");
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        v.running = (fw_version_t){ 255u, 255u, 255u, 0u };
        v.carried = (fw_version_t){ 255u, 255u, 255u, 0u };
        v.secs = 30u;
        fits(UPD_DEV_DIAL, &v, &gfx_font_10x20);
        v.row = DEVUPD_ROW_READY;
        fits(UPD_DEV_DIAL, &v, &gfx_font_10x20);
        v.row = DEVUPD_ROW_UPDATING;
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The power node's row while its node is the ES3C28P display node: the
 * heading, the hold and UPDATES' step name it in both languages and fit
 * their fields; the line and the other rows stay as they are.  A
 * board no image is for reads NO FIRMWARE and says why on the band. */
TEST_CASE(the_display_node_names_its_row_and_its_step)
{
    char line[96];
    upd_dev_view_t v = view_of(DEVUPD_ROW_READY);
    v.board = UPD_DEV_BOARD_DISPLAY;
    upd_dev_set(UPD_DEV_PNODE, &v);
    upd_dev_line(UPD_DEV_PNODE, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "Node: 0.24.0. Release: 0.25.0.");
    CHECK_STR_EQ(upd_dev_head(UPD_DEV_PNODE, &v), "DISPLAY NODE FIRMWARE");
    CHECK_STR_EQ(upd_wiz_name(UPD_WIZ_PNODE), "DISPLAY NODE");
    upd_dev_label(UPD_DEV_PNODE, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "HOLD 2s TO UPDATE THE DISPLAY NODE");
    /* The flag names only the power node's row. */
    CHECK_STR_EQ(upd_dev_head(UPD_DEV_BAL, &v), "BALANCE NODE FIRMWARE");
    upd_dev_line(UPD_DEV_BAL, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "Node: 0.24.0. Release: 0.25.0.");
    ui_text_set_language(UI_LANG_DE);
    upd_dev_line(UPD_DEV_PNODE, &v, line, sizeof(line));
    CHECK_STR_EQ(line, "Modul: 0.24.0. Release: 0.25.0.");
    CHECK_STR_EQ(upd_dev_head(UPD_DEV_PNODE, &v), "ANZEIGEMODUL-FIRMWARE");
    CHECK_STR_EQ(upd_wiz_name(UPD_WIZ_PNODE), "ANZEIGEMODUL");
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        v.running = (fw_version_t){ 255u, 255u, 255u, 0u };
        v.carried = (fw_version_t){ 255u, 255u, 255u, 0u };
        fits(UPD_DEV_PNODE, &v, &gfx_font_10x20);
        CHECK(gfx_text_width(&gfx_font_10x20, upd_dev_head(UPD_DEV_PNODE, &v),
                             1) <= UPD_DEVP_TEXT_W);
    }
    ui_text_set_language(UI_LANG_EN);
    /* The C6 power node again. */
    v.board = UPD_DEV_BOARD_ROW;
    upd_dev_set(UPD_DEV_PNODE, &v);
    CHECK_STR_EQ(upd_dev_head(UPD_DEV_PNODE, &v), "POWER NODE FIRMWARE");
    CHECK_STR_EQ(upd_wiz_name(UPD_WIZ_PNODE), "POWER NODE");
    CHECK_STR_EQ(upd_dev_head(UPD_DEV_PNODE, NULL), "POWER NODE FIRMWARE");
    /* A board no image is for: NO FIRMWARE, and the reason. */
    v = view_of(DEVUPD_ROW_NO_IMAGE);
    v.have_image = false;
    upd_dev_set(UPD_DEV_PNODE, &v);
    upd_dev_line(UPD_DEV_PNODE, &v, line, sizeof(line));
    CHECK(strstr(line, "Node: 0.24.0.") == line);
    CHECK_STR_EQ(upd_dev_reason(&v),
                 "This release has no firmware for this device: check for a newer one.");
}

/* The power node's row names the Waveshare board the node's INFO names, by
 * the image it sends: the heading, the hold, UPDATES' step and the
 * band's name, in both languages, each in its field. */
TEST_CASE(the_waveshare_nodes_name_their_row_and_their_step)
{
    static const struct {
        upd_dev_board_t board;
        const char *head, *line, *step, *name;
        const char *head_de, *line_de, *step_de, *name_de;
    } k[] = {
        { UPD_DEV_BOARD_WS185, "1.85 NODE FIRMWARE",
          "Node: 0.24.0. Release: 0.25.0.", "1.85 NODE", "1.85 node",
          "1.85-MODUL-FIRMWARE", "Modul: 0.24.0. Release: 0.25.0.",
          "1.85-MODUL", "1.85-Modul" },
        { UPD_DEV_BOARD_WS169, "1.69 NODE FIRMWARE",
          "Node: 0.24.0. Release: 0.25.0.", "1.69 NODE", "1.69 node",
          "1.69-MODUL-FIRMWARE", "Modul: 0.24.0. Release: 0.25.0.",
          "1.69-MODUL", "1.69-Modul" },
    };
    char line[96];
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        upd_dev_view_t v = view_of(DEVUPD_ROW_READY);
        v.board = (uint8_t)k[i].board;
        upd_dev_set(UPD_DEV_PNODE, &v);
        ui_text_set_language(UI_LANG_EN);
        upd_dev_line(UPD_DEV_PNODE, &v, line, sizeof(line));
        CHECK_STR_EQ(line, k[i].line);
        CHECK_STR_EQ(upd_dev_head(UPD_DEV_PNODE, &v), k[i].head);
        CHECK_STR_EQ(upd_wiz_name(UPD_WIZ_PNODE), k[i].step);
        CHECK_STR_EQ(upd_dev_name(UPD_DEV_PNODE, k[i].board), k[i].name);
        upd_dev_label(UPD_DEV_PNODE, &v, line, sizeof(line));
        char want[96];
        snprintf(want, sizeof(want), "HOLD 2s TO UPDATE THE %s", k[i].step);
        CHECK_STR_EQ(line, want);
        CHECK_STR_EQ(upd_dev_head(UPD_DEV_BAL, &v), "BALANCE NODE FIRMWARE");
        ui_text_set_language(UI_LANG_DE);
        upd_dev_line(UPD_DEV_PNODE, &v, line, sizeof(line));
        CHECK_STR_EQ(line, k[i].line_de);
        CHECK_STR_EQ(upd_dev_head(UPD_DEV_PNODE, &v), k[i].head_de);
        CHECK_STR_EQ(upd_wiz_name(UPD_WIZ_PNODE), k[i].step_de);
        CHECK_STR_EQ(upd_dev_name(UPD_DEV_PNODE, k[i].board), k[i].name_de);
        for (int lang = 0; lang < 2; ++lang) {
            ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
            v.running = (fw_version_t){ 255u, 255u, 255u, 0u };
            v.carried = (fw_version_t){ 255u, 255u, 255u, 0u };
            fits(UPD_DEV_PNODE, &v, &gfx_font_10x20);
            CHECK(gfx_text_width(&gfx_font_10x20,
                                 upd_dev_head(UPD_DEV_PNODE, &v), 1)
                  <= UPD_DEVP_TEXT_W);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    upd_dev_view_t v = view_of(DEVUPD_ROW_READY);
    upd_dev_set(UPD_DEV_PNODE, &v);
}

/* The image picks the name: the board's own image names its board, the
 * C6 images and any other the row's name; the band's names follow. */
TEST_CASE(the_image_picks_the_board_name)
{
    CHECK(upd_dev_board_of(DEVIMG_PNODE_S3) == UPD_DEV_BOARD_DISPLAY);
    CHECK(upd_dev_board_of(DEVIMG_NODE_WS185) == UPD_DEV_BOARD_WS185);
    CHECK(upd_dev_board_of(DEVIMG_NODE_WS169) == UPD_DEV_BOARD_WS169);
    CHECK(upd_dev_board_of(DEVIMG_PNODE) == UPD_DEV_BOARD_ROW);
    CHECK(upd_dev_board_of(DEVIMG_BAL) == UPD_DEV_BOARD_ROW);
    CHECK(upd_dev_board_of(DEVIMG_DIAL) == UPD_DEV_BOARD_ROW);
    CHECK(upd_dev_board_of(DEVIMG_DIAL_K518) == UPD_DEV_BOARD_K518);
    CHECK(upd_dev_board_of(DEVIMG_COUNT) == UPD_DEV_BOARD_ROW);
    CHECK(upd_dev_board_of(255u) == UPD_DEV_BOARD_ROW);
    /* the INFO board byte, through the image the row sends */
    CHECK(upd_dev_board_of(devimg_node_image(
              devimg_pnode_image(RCNODE_BOARD_WS185), 0u))
          == UPD_DEV_BOARD_WS185);
    CHECK(upd_dev_board_of(devimg_node_image(
              devimg_pnode_image(RCNODE_BOARD_WS169), BLEOTA_KIND_NODE_WS169))
          == UPD_DEV_BOARD_WS169);
    CHECK(upd_dev_board_of(devimg_node_image(
              devimg_pnode_image(RCNODE_BOARD_C6147), BLEOTA_KIND_NODE_C6147))
          == UPD_DEV_BOARD_ROW);
    CHECK(upd_dev_board_of(devimg_node_image(
              devimg_pnode_image(RCNODE_BOARD_C6_ZERO), 0u))
          == UPD_DEV_BOARD_ROW);
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(upd_dev_name(UPD_DEV_DIAL, UPD_DEV_BOARD_ROW), "Dial");
    CHECK_STR_EQ(upd_dev_name(UPD_DEV_PNODE, UPD_DEV_BOARD_ROW),
                 "Power node");
    CHECK_STR_EQ(upd_dev_name(UPD_DEV_PNODE, UPD_DEV_BOARD_DISPLAY),
                 "Display node");
    CHECK_STR_EQ(upd_dev_name(UPD_DEV_BAL, UPD_DEV_BOARD_ROW),
                 "Balance node");
    /* the board names only the power node's row */
    CHECK_STR_EQ(upd_dev_name(UPD_DEV_BAL, UPD_DEV_BOARD_WS185),
                 "Balance node");
    CHECK_STR_EQ(upd_dev_name(UPD_DEV_DIAL, UPD_DEV_BOARD_WS185), "Dial");
    CHECK_STR_EQ(upd_dev_name(UPD_DEV_PNODE, 99u), "Power node");
    CHECK_STR_EQ(upd_dev_name(UPD_DEV_COUNT, UPD_DEV_BOARD_ROW), "Dial");
    /* each name fits the band's line with the widest reason */
    char line[160];
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        for (unsigned b = 0; b < UPD_DEV_BOARD_COUNT; ++b) {
            const char *name = upd_dev_name(UPD_DEV_PNODE, b);
            CHECK(strlen(name) <= 36u);
            snprintf(line, sizeof(line), TR(ALERT_DEV_DONE), name,
                     "255.255.255-rc255");
            CHECK(strlen(line) <= 94u);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* A version's rc stands uncut beside its tag: a release candidate of
 * today's numbers beside every tag a step with a version shows, and the
 * widest a STATUS can name beside every tag of 12 characters or fewer. */
TEST_CASE(a_version_with_its_rc_fits_beside_the_tag)
{
    static const upd_wiz_tag_t k[] = {
        UPD_WIZ_TAG_NOT_CHECKED, UPD_WIZ_TAG_CURRENT, UPD_WIZ_TAG_NEXT,
        UPD_WIZ_TAG_UPDATING, UPD_WIZ_TAG_CHECKING, UPD_WIZ_TAG_FAILED,
        UPD_WIZ_TAG_SKIPPED, UPD_WIZ_TAG_LATER,
    };
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
            upd_wiz_step_t st;
            memset(&st, 0, sizeof(st));
            st.tag = k[i];
            const int w = upd_wiz_ver_width(&st);
            snprintf(st.ver, sizeof(st.ver), "0.24.1-rc7");
            CHECK(upd_wiz_ver_face(&st) != &gfx_font_6x12);
            CHECK(gfx_text_width(upd_wiz_ver_face(&st), st.ver, 1) <= w);
            snprintf(st.ver, sizeof(st.ver), "0.24.1-rc10");
            CHECK(upd_wiz_ver_face(&st) != &gfx_font_6x12);
            CHECK(gfx_text_width(upd_wiz_ver_face(&st), st.ver, 1) <= w);
            snprintf(st.ver, sizeof(st.ver), "255.255.255-rc255");
            const int tag = UPD_WIZ_ROW_X + UPD_WIZ_ROW_W - 16
                            - UPD_WIZ_VER_X - w;
            CHECK(gfx_text_width(upd_wiz_ver_face(&st), st.ver, 1) <= w
                  || tag > 120);
        }
        upd_wiz_step_t st;
        memset(&st, 0, sizeof(st));
        st.tag = UPD_WIZ_TAG_NEXT;
        snprintf(st.ver, sizeof(st.ver), "0.24.1");
        CHECK(upd_wiz_ver_face(&st) == &gfx_font_10x20);
        /* The widest tag leaves the least width. */
        st.tag = UPD_WIZ_TAG_NOT_CONNECTED;
        CHECK(upd_wiz_ver_width(&st) >= UPD_WIZ_VER_W);
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(a_version_with_its_rc_fits_beside_the_tag);
    RUN(the_entry_opens_the_page_and_back_and_the_home_tag_close_it);
    RUN(the_waveshare_nodes_name_their_row_and_their_step);
    RUN(the_image_picks_the_board_name);
    RUN(each_hold_fires_at_2s_and_not_at_1999ms);
    RUN(a_short_press_shows_each_rows_hint_and_its_reinstall_hint);
    RUN(a_tap_on_a_grey_hold_says_why_on_the_band);
    RUN(a_state_change_under_the_finger_ends_the_hold_unfired);
    RUN(one_press_at_a_time_on_the_page_and_on_updates);
    RUN(the_label_follows_the_update_phase);
    RUN(the_entry_counts_the_devices_and_shows_a_running_update);
    RUN(a_nodes_line_names_its_rc_and_the_entry_counts_it);
    RUN(the_page_draws_the_widest_line_whole);
    RUN(the_lines_and_the_labels_fit_in_both_languages);
    RUN(cancel_is_a_tap_before_end_and_grey_through_the_install);
    RUN(an_unsigned_image_in_memory_warns_on_the_card_and_the_band);
    RUN(the_display_node_names_its_row_and_its_step);
    RUN(the_k518_names_its_row_and_asks_for_a_tap);
    RUN(a_k518_that_needs_usb_says_so_and_takes_no_hold);
    return test_summary("upd_dev");
}
