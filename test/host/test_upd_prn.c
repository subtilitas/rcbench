/**
 * @file
 * @brief The PRINTER FILES row on UPDATES' devices' page (upd_prn.c): the
 *        hold at 1,999ms and at 2,000ms, once; its hint after a short
 *        press; grey while a fetch runs or another update is on its way,
 *        a tap naming why on the band; a state change under the finger
 *        ending the hold unfired; one press at a time with the device
 *        rows; the line and the label of each phase inside their fields in
 *        both languages; the row under the device rows and over the note.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "settings.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "upd_c6.h"
#include "upd_dev.h"
#include "upd_prn.h"
#include "upd_screen.h"

#include "upd_spots.h"
#include "../../shared/ui/update/upd_prn_test.h"

#define ENTRY_X (UPD_DEV_X + UPD_DEV_W / 2)
#define ENTRY_Y (UPD_DEV_BTN_Y + UPD_DEV_BTN_H / 2)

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

static int prn_x(void) { return upd_prn_rect().x + upd_prn_rect().w / 2; }
static int prn_y(void) { return upd_prn_rect().y + upd_prn_rect().h / 2; }

static upd_prn_view_t view_of(upd_prn_phase_t ph)
{
    upd_prn_view_t v;
    memset(&v, 0, sizeof(v));
    v.phase = (uint8_t)ph;
    v.rel = (fw_version_t){ 0u, 23u, 16u, 0u };
    return v;
}

static void tap(int x, int y)
{
    ev(TOUCH_EVENT_DOWN, 7, x, y);
    ev(TOUCH_EVENT_UP, 7, x, y);
}

/* The devices' page open on SINGLE UPDATES, every device row READY, the
 * PRINTER FILES row IDLE. */
static void on_page(void)
{
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    g_have_kept = false;
    settings_set_store(&k_store);
    settings_init();
    ui_router_init();
    upd()->reset();
    ui_router_goto(SCREEN_UPDATES);
    const upd_c6_view_t c6 = { .row = FW_C6_ROW_NO_IMAGE };
    upd_c6_set(&c6);
    for (int i = 0; i < UPD_DEV_COUNT; ++i) {
        upd_dev_view_t v;
        memset(&v, 0, sizeof(v));
        v.row = DEVUPD_ROW_READY;
        v.have_image = true;
        upd_dev_set((upd_dev_id_t)i, &v);
        (void)upd_dev_take((upd_dev_id_t)i);
    }
    const upd_prn_view_t idle = view_of(UPD_PRN_IDLE);
    upd_prn_set(&idle);
    (void)upd_prn_take();
    upd_open_single(upd());
    tap(ENTRY_X, ENTRY_Y);
    ui_router_set_alert(NULL);
}

static void hold_for(float seconds)
{
    ev(TOUCH_EVENT_DOWN, 1, prn_x(), prn_y());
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

TEST_CASE(the_row_sits_under_the_device_rows_and_over_the_note)
{
    const gfx_rect_t last = upd_dev_rect(UPD_DEV_BAL);
    const gfx_rect_t r = upd_prn_rect();
    CHECK_EQ(r.y, last.y + UPD_DEVP_PITCH);
    CHECK_EQ(r.x, last.x);
    CHECK_EQ(r.w, last.w);
    CHECK(r.y + r.h + 16 <= UPD_DEVP_NOTE_Y);
}

TEST_CASE(the_hold_fires_at_2s_and_not_at_1999ms_once)
{
    on_page();
    CHECK(upd_dev_shown());
    hold_for(UI_HOLD_S - 0.001f);
    CHECK(!upd_prn_take());
    upd()->tick(0.001f);
    CHECK(upd_prn_take());
    for (int k = 0; k < UPD_DEV_COUNT; ++k) {
        CHECK(!upd_dev_take((upd_dev_id_t)k));
    }
    upd()->tick(1.0f);
    CHECK(!upd_prn_take());
    ev(TOUCH_EVENT_UP, 1, prn_x(), prn_y());
    CHECK(!upd_prn_take());
    CHECK(!upd_prn_pressed());
    CHECK(upd_dev_shown());
}

TEST_CASE(a_short_press_shows_the_hint)
{
    on_page();
    hold_for(0.5f);
    ev(TOUCH_EVENT_UP, 1, prn_x(), prn_y());
    CHECK(!upd_prn_take());
    CHECK(band_says(TR(HOLD_HINT_PRN_FETCH)));
}

TEST_CASE(a_tap_on_the_grey_hold_says_why)
{
    static const struct {
        upd_prn_phase_t ph;
        bool            other;
        bool            no_wifi;
        ui_text_id_t    why;
    } k[] = {
        { UPD_PRN_FETCH, false, false, TX_UPD_PRN_WHY_RUNNING },
        { UPD_PRN_CHECK, false, false, TX_UPD_PRN_WHY_RUNNING },
        { UPD_PRN_IDLE, true, false, TX_UPD_PRN_WHY_BUSY },
        { UPD_PRN_DONE, true, false, TX_UPD_PRN_WHY_BUSY },
        /* Wi-Fi did not start: grey, and before another update's word. */
        { UPD_PRN_IDLE, false, true, TX_UPD_PRN_WHY_NO_WIFI },
        { UPD_PRN_FAILED, true, true, TX_UPD_PRN_WHY_NO_WIFI },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        on_page();
        upd_prn_view_t v = view_of(k[i].ph);
        v.other = k[i].other;
        v.no_wifi = k[i].no_wifi;
        upd_prn_set(&v);
        CHECK(!upd_prn_live());
        ev(TOUCH_EVENT_DOWN, 1, prn_x(), prn_y());
        upd()->tick(3.0f);
        ev(TOUCH_EVENT_UP, 1, prn_x(), prn_y());
        CHECK(!upd_prn_take());
        CHECK(band_says(ui_tr(k[i].why)));
    }
    on_page();
    CHECK(upd_prn_reason() == NULL);
    const upd_prn_view_t f = view_of(UPD_PRN_FAILED);
    upd_prn_set(&f);
    CHECK(upd_prn_live());   /* a failed fetch is tried again */
}

TEST_CASE(a_completed_hold_that_cannot_start_names_the_first_reason)
{
    upd_prn_ask_t a = { .running = false, .wifi = true, .other = false,
                        .card = true, .name = true };
    CHECK(upd_prn_refusal(&a) == NULL);
    a.name = false;
    CHECK(upd_prn_refusal(&a) == TR(UPD_PRN_NO_NAME));
    a.card = false;
    CHECK(upd_prn_refusal(&a) == TR(UPD_PRN_NO_CARD));
    a.other = true;
    CHECK(upd_prn_refusal(&a) == TR(UPD_PRN_WHY_BUSY));
    a.wifi = false;
    CHECK(upd_prn_refusal(&a) == TR(UPD_PRN_WHY_NO_WIFI));
    a.running = true;
    CHECK(upd_prn_refusal(&a) == TR(UPD_PRN_WHY_RUNNING));
}

TEST_CASE(a_state_change_under_the_finger_ends_the_hold_unfired)
{
    on_page();
    hold_for(1.5f);
    const upd_prn_view_t v = view_of(UPD_PRN_FETCH);
    upd_prn_set(&v);
    upd()->tick(1.0f);
    CHECK(!upd_prn_take());
    CHECK(!upd_prn_pressed());
    on_page();
    hold_for(1.0f);
    ev(TOUCH_EVENT_MOVE, 1, prn_x(), upd_prn_rect().y - 20);
    upd()->tick(2.0f);
    CHECK(!upd_prn_take());
    CHECK(!upd_prn_pressed());
    /* BACK under a hold: the page closes and the hold ends unfired. */
    on_page();
    hold_for(1.0f);
    CHECK(upd()->back());
    upd()->tick(2.0f);
    CHECK(!upd_prn_take());
}

TEST_CASE(one_press_at_a_time_with_the_device_rows)
{
    on_page();
    const gfx_rect_t d = upd_dev_rect(UPD_DEV_DIAL);
    ev(TOUCH_EVENT_DOWN, 2, d.x + d.w / 2, d.y + d.h / 2);
    hold_for(UI_HOLD_S + 0.1f);
    CHECK(!upd_prn_take());
    CHECK(!upd_prn_pressed());
    CHECK(upd_dev_take(UPD_DEV_DIAL));
    ev(TOUCH_EVENT_UP, 2, d.x + d.w / 2, d.y + d.h / 2);
    on_page();
    hold_for(0.2f);
    ev(TOUCH_EVENT_DOWN, 2, d.x + d.w / 2, d.y + d.h / 2);
    for (float t = 0.0f; t < UI_HOLD_S; t += 0.05f) {
        upd()->tick(0.05f);
    }
    CHECK(upd_prn_take());
    CHECK(!upd_dev_take(UPD_DEV_DIAL));
}

TEST_CASE(the_line_and_the_label_name_each_phase)
{
    on_page();
    char line[128];
    CHECK(!upd_prn_line(line, sizeof(line)));
    CHECK_STR_EQ(line, "Release 0.23.16, to BENCH/PRINTER/CONF.");
    upd_prn_label(line, sizeof(line));
    CHECK_STR_EQ(line, "HOLD 2s TO FETCH PRINTER FILES");
    upd_prn_view_t v = view_of(UPD_PRN_FETCH);
    v.percent = 43u;
    upd_prn_set(&v);
    upd_prn_label(line, sizeof(line));
    CHECK_STR_EQ(line, "DOWNLOADING 43%");
    v.percent = 200u;
    upd_prn_set(&v);
    upd_prn_label(line, sizeof(line));
    CHECK_STR_EQ(line, "DOWNLOADING 100%");
    v = view_of(UPD_PRN_CHECK);
    upd_prn_set(&v);
    upd_prn_label(line, sizeof(line));
    CHECK_STR_EQ(line, "CHECKING THE FILES");
    v = view_of(UPD_PRN_DONE);
    v.written = 2u;
    v.kept = 1u;
    upd_prn_set(&v);
    CHECK(!upd_prn_line(line, sizeof(line)));
    CHECK_STR_EQ(line, "0.23.16: 2 written, 1 kept, 0 failed.");
    v.failed = 1u;
    upd_prn_set(&v);
    CHECK(upd_prn_line(line, sizeof(line)));   /* the warning colour */
    v = view_of(UPD_PRN_FAILED);
    snprintf(v.code, sizeof(v.code), "B13");
    snprintf(v.why, sizeof(v.why), "%s", TR(UPD_PRN_B13));
    upd_prn_set(&v);
    CHECK(upd_prn_line(line, sizeof(line)));
    CHECK_STR_EQ(line, "B13: not signed by the release key");
}

TEST_CASE(the_lines_and_labels_fit_in_both_languages)
{
    static const ui_text_id_t k_why[] = {
        TX_UPD_PRN_B01, TX_UPD_PRN_B02, TX_UPD_PRN_B03, TX_UPD_PRN_B04,
        TX_UPD_PRN_B05, TX_UPD_PRN_B06, TX_UPD_PRN_B07, TX_UPD_PRN_B08,
        TX_UPD_PRN_B09, TX_UPD_PRN_B11, TX_UPD_PRN_B12, TX_UPD_PRN_B13,
        TX_UPD_PRN_B14,
    };
    for (int lang = 0; lang < 2; ++lang) {
        on_page();
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        char line[128];
        for (int ph = UPD_PRN_IDLE; ph <= UPD_PRN_FAILED; ++ph) {
            upd_prn_view_t v = view_of((upd_prn_phase_t)ph);
            v.rel = (fw_version_t){ 255u, 255u, 255u, 0u };
            v.percent = 100u;
            v.written = 16u;
            v.kept = 16u;
            v.failed = 16u;
            snprintf(v.code, sizeof(v.code), "B14");
            for (size_t w = 0; w < sizeof(k_why) / sizeof(k_why[0]); ++w) {
                snprintf(v.why, sizeof(v.why), "%s", ui_tr(k_why[w]));
                upd_prn_set(&v);
                (void)upd_prn_line(line, sizeof(line));
                CHECK(gfx_text_width(&gfx_font_10x20, line, 1)
                      <= UPD_DEVP_TEXT_W);
            }
            /* B10 names the file and the reader's code and line. */
            snprintf(v.why, sizeof(v.why), TR(UPD_PRN_B10),
                     "abcdefghijklmnopqrstuvw", 30u, 256u);
            upd_prn_set(&v);
            (void)upd_prn_line(line, sizeof(line));
            CHECK(gfx_text_width(&gfx_font_10x20, line, 1)
                  <= UPD_DEVP_TEXT_W);
            upd_prn_label(line, sizeof(line));
            CHECK(gfx_text_width(&gfx_font_10x20, line, 1)
                  <= UPD_DEVP_HOLD_W - 32);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(the_row_sits_under_the_device_rows_and_over_the_note);
    RUN(the_hold_fires_at_2s_and_not_at_1999ms_once);
    RUN(a_short_press_shows_the_hint);
    RUN(a_tap_on_the_grey_hold_says_why);
    RUN(a_completed_hold_that_cannot_start_names_the_first_reason);
    RUN(a_state_change_under_the_finger_ends_the_hold_unfired);
    RUN(one_press_at_a_time_with_the_device_rows);
    RUN(the_line_and_the_label_name_each_phase);
    RUN(the_lines_and_labels_fit_in_both_languages);
    return test_summary("upd_prn");
}
