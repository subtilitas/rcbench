/**
 * @file
 * @brief SETUP > UPDATES > SINGLE UPDATES' C6 RADIO row (upd_c6.c), the page
 *         opened from OPTIONS first: the hold at 1,999ms and at 2,000ms, once;
 *         a short press's hint on the band; a tap on the grey hold naming why
 *         on the band, for every state and reason, the restart wait's own; the
 *         refusal under an update naming the update; a state change under the
 *         finger ending the hold unfired; sliding off; one press at a time with
 *         the page's IOmcu hold and BACK; the versions' line and the button's
 *         label in both languages inside the row, at every state.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "fw_c6.h"
#include "prog5v_box.h"
#include "settings.h"
#include "supply_refusal.h"
#include "supply_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "upd_c6.h"
#include "upd_screen.h"

#include "upd_spots.h"
#include "../../shared/ui/supply/prog5v_box_test.h"
#include "../../shared/ui/update/upd_c6_test.h"

static const fw_version_t k_carried = { 2u, 13u, 0u, 0u };

static const ui_screen_t *upd(void) { return upd_screen(); }

/* ------------------------------------------------- a store, in memory */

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

/* ------------------------------------------------------------- helpers */

static void ev(touch_event_type_t type, uint8_t id, int x, int y)
{
    touch_event_t e = { .type = type,
                        .point = { .id = id, .x = (int16_t)x,
                                   .y = (int16_t)y, .strength = 40 } };
    upd()->event(&e);
}

static upd_c6_view_t view_of(fw_c6_row_t row, fw_c6_why_t why)
{
    upd_c6_view_t v;
    memset(&v, 0, sizeof(v));
    v.row = row;
    v.why = why;
    v.have_image = true;
    v.carried = k_carried;
    return v;
}

/* SINGLE UPDATES open, the row READY for a C6 that named no version. */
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
    /* The row READY first: OPTIONS is grey while an update runs. */
    const upd_c6_view_t v = view_of(FW_C6_ROW_READY, FW_C6_WHY_NONE);
    upd_c6_set(&v);
    upd_open_single(upd());
    ui_router_set_alert(NULL);
    (void)upd_c6_take();
}

/* The row's hold for @p seconds in steps of UI_HOLD_MAX_CREDIT_S and less,
 * not let go. */
static void hold_for(float seconds)
{
    ev(TOUCH_EVENT_DOWN, 1, UP_C6_X, UP_C6_Y);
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

/* ------------------------------------------------------------- the hold */

TEST_CASE(the_hold_fires_at_2s_and_not_at_1999ms)
{
    on_updates();
    hold_for(UI_HOLD_S - 0.001f);
    CHECK(!upd_c6_take());
    upd()->tick(0.001f);
    CHECK(upd_c6_take());
    /* Once: the finger still down asks nothing more. */
    upd()->tick(1.0f);
    CHECK(!upd_c6_take());
    ev(TOUCH_EVENT_UP, 1, UP_C6_X, UP_C6_Y);
    CHECK(!upd_c6_take());
    CHECK(!upd_c6_pressed());
}

TEST_CASE(a_short_press_shows_the_hint_and_asks_nothing)
{
    on_updates();
    hold_for(0.5f);
    ev(TOUCH_EVENT_UP, 1, UP_C6_X, UP_C6_Y);
    CHECK(!upd_c6_take());
    CHECK(band_says(TR(HOLD_HINT_C6_UPDATE)));
}

/* A C6 that reports the carried version: the hold is live, says it
 * reinstalls, and fires at 2s. */
TEST_CASE(the_reinstall_hold_fires_at_2s_and_names_the_reinstall)
{
    on_updates();
    upd_c6_view_t v = view_of(FW_C6_ROW_REINSTALL, FW_C6_WHY_NONE);
    v.known = true;
    v.running = k_carried;
    upd_c6_set(&v);
    CHECK(upd_c6_reason(&v) == NULL);
    hold_for(0.5f);
    ev(TOUCH_EVENT_UP, 1, UP_C6_X, UP_C6_Y);
    CHECK(!upd_c6_take());
    CHECK(band_says(TR(HOLD_HINT_C6_REINSTALL)));
    hold_for(UI_HOLD_S - 0.001f);
    CHECK(!upd_c6_take());
    upd()->tick(0.001f);
    CHECK(upd_c6_take());
    ev(TOUCH_EVENT_UP, 1, UP_C6_X, UP_C6_Y);
}

TEST_CASE(a_tap_on_the_grey_hold_says_why_on_the_band)
{
    static const struct {
        fw_c6_row_t row;
        fw_c6_why_t why;
        ui_text_id_t text;
    } k[] = {
        { FW_C6_ROW_NO_IMAGE,    FW_C6_WHY_NONE,    TX_C6_WHY_NO_IMAGE },
        { FW_C6_ROW_BAD_IMAGE,   FW_C6_WHY_NONE,    TX_C6_WHY_BAD_IMAGE },
        { FW_C6_ROW_UPDATING,    FW_C6_WHY_NONE,    TX_C6_WHY_UPDATING },
        { FW_C6_ROW_LINK_FAILED, FW_C6_WHY_NONE,    TX_C6_WHY_LINK },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_ARMED,   TX_C6_WHY_ARMED },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_RUN,     TX_C6_WHY_RUN },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_DRAWING, TX_C6_WHY_DRAWING },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_IOMCU,   TX_C6_WHY_IOMCU },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_INSTALL, TX_C6_WHY_INSTALL },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_RADIO,   TX_C6_WHY_RADIO },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_BLE,     TX_C6_WHY_BLE },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_DEVICE,  TX_C6_WHY_DEVICE },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_PROG,    TX_C6_WHY_PROG },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_ENDING,  TX_C6_WHY_ENDING },
        { FW_C6_ROW_BLOCKED,     FW_C6_WHY_RESTART, TX_C6_WHY_RESTART },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        on_updates();
        const upd_c6_view_t v = view_of(k[i].row, k[i].why);
        upd_c6_set(&v);
        CHECK(upd_c6_reason(&v) == ui_tr(k[i].text));
        /* Held well past 2s: a grey hold fires nothing. */
        hold_for(3.0f);
        CHECK(!upd_c6_take());
        ev(TOUCH_EVENT_UP, 1, UP_C6_X, UP_C6_Y);
        CHECK(!upd_c6_take());
        CHECK(band_says(ui_tr(k[i].text)));
    }
    const upd_c6_view_t ready = view_of(FW_C6_ROW_READY, FW_C6_WHY_NONE);
    CHECK(upd_c6_reason(&ready) == NULL);
    CHECK(upd_c6_reason(NULL) == NULL);
}

/** @brief The gate's three lines, in both languages. @param en @param de
 *         What each names as on. */
static void gate_names(const char *en, const char *de)
{
    static const ui_text_id_t k[SUPPLY_GATE_COUNT] = {
        TX_WF_NEEDS_1, TX_UPD_CU_UNSAFE, TX_C6_WHY_SUPPLY };
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (int i = 0; i < (int)SUPPLY_GATE_COUNT; ++i) {
            char want[128];
            snprintf(want, sizeof(want), ui_tr(k[i]), l == 0 ? en : de);
            CHECK_STR_EQ(supply_refusal_gate((supply_gate_t)i), want);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* A gate that a supply shuts names the one that is on: with PROG 5V on and
 * OUTPUT off a line that asks for the output off helps nobody.  With
 * neither on, as while ARMED, it names what the board has. */
TEST_CASE(the_gate_names_the_supply_that_is_on)
{
    enum { P5_OFF_ = 2, P5_ON_ = 3 };
    prog5v_box_reset();
    supply_screen()->reset();
    supply_screen_set_output(false);
    gate_names("the supply output", "Netzteilausgang");
    supply_screen_set_output(true);
    gate_names("the supply output", "Netzteilausgang");
    supply_screen_set_output(false);
    prog5v_box_publish(P5_OFF_, 21u, (uint8_t)PROG5V_HELD_NONE);
    gate_names("the supply output and PROG 5V",
               "Netzteilausgang und PROG 5V");
    prog5v_box_publish(P5_ON_, 21u, (uint8_t)PROG5V_HELD_NONE);
    gate_names("PROG 5V", "PROG 5V");
    const upd_c6_view_t v = view_of(FW_C6_ROW_BLOCKED, FW_C6_WHY_SUPPLY);
    CHECK_STR_EQ(upd_c6_reason(&v), "The C6 update requires PROG 5V off.");
    supply_screen_set_output(true);
    gate_names("the supply output and PROG 5V",
               "Netzteilausgang und PROG 5V");
    CHECK_STR_EQ(supply_refusal_gate(SUPPLY_GATE_COUNT), "");
    supply_screen_set_output(false);
    prog5v_box_reset();
}

/* CLEANUP item 6: the restart wait after a success holds the gate as the
 * update does, and its tap names that wait: the panel restarts once SAFE
 * with all outputs off. */
TEST_CASE(the_restart_wait_holds_the_gate_and_names_the_wait)
{
    const upd_c6_view_t rst = view_of(FW_C6_ROW_BLOCKED, FW_C6_WHY_RESTART);
    const upd_c6_view_t end = view_of(FW_C6_ROW_BLOCKED, FW_C6_WHY_ENDING);
    const upd_c6_view_t arm = view_of(FW_C6_ROW_BLOCKED, FW_C6_WHY_ARMED);
    CHECK(upd_c6_holds(&rst));
    CHECK(upd_c6_holds(&end));
    CHECK(!upd_c6_holds(&arm));
    CHECK_STR_EQ(upd_c6_reason(&rst),
                 "C6 radio updated. The panel restarts once SAFE with all "
                 "outputs off.");
    CHECK(strcmp(upd_c6_reason(&rst), upd_c6_reason(&end)) != 0);
}

/* CLEANUP item 1: the refusal under an update names it, in both languages;
 * under the C6's update the words are the C6 gate's. */
TEST_CASE(a_refusal_names_the_update_that_runs)
{
    char line[128];
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_C6,
                           FW_C6_ASK_SUPPLY_ON));
    CHECK_STR_EQ(line, "Supply stays off: the C6 radio update is running. "
                       "Wait for its end.");
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_DIAL,
                           FW_C6_ASK_SUPPLY_ON));
    CHECK_STR_EQ(line, "Supply stays off: the Dial update is running. Wait "
                       "for its end.");
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_IOMCU,
                           FW_C6_ASK_PROG5V_ON));
    CHECK_STR_EQ(line, "PROG 5V stays off: the IOmcu update is running. "
                       "Wait for its end.");
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_PNODE,
                           FW_C6_ASK_SESSION));
    CHECK_STR_EQ(line, "Programmer not started: the node update is "
                       "running. Wait for its end.");
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_BAL,
                           FW_C6_ASK_SESSION));
    CHECK_STR_EQ(line, "Programmer not started: the balance node update is "
                       "running. Wait for its end.");
    ui_text_set_language(UI_LANG_DE);
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_C6,
                           FW_C6_ASK_PROG5V_ON));
    CHECK_STR_EQ(line, "PROG 5V bleibt aus: Das C6-Funk-Update läuft. "
                       "Warte, bis es fertig ist.");
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_PNODE,
                           FW_C6_ASK_SUPPLY_ON));
    CHECK_STR_EQ(line, "Netzteil bleibt aus: Das Modul-Update läuft. "
                       "Warte, bis es fertig ist.");
    ui_text_set_language(UI_LANG_EN);
    /* Every update, every ask it refuses: a line that names the update. */
    static const struct {
        fw_upd_t     run;
        ui_text_id_t name;
    } k[] = {
        { FW_UPD_C6, TX_UPD_RUNS_C6 },       { FW_UPD_IOMCU, TX_UPD_RUNS_IOMCU },
        { FW_UPD_DIAL, TX_UPD_RUNS_DIAL },   { FW_UPD_PNODE, TX_UPD_RUNS_PNODE },
        { FW_UPD_BAL, TX_UPD_RUNS_BAL },
    };
    static const fw_c6_ask_t asks[] = { FW_C6_ASK_SUPPLY_ON,
                                        FW_C6_ASK_PROG5V_ON,
                                        FW_C6_ASK_SESSION };
    for (size_t r = 0; r < sizeof(k) / sizeof(k[0]); ++r) {
        for (size_t a = 0; a < sizeof(asks) / sizeof(asks[0]); ++a) {
            CHECK(upd_refusal_line(line, sizeof(line), k[r].run, asks[a]));
            CHECK(strstr(line, ui_tr(k[r].name)) != NULL);
        }
    }
    /* ARM's line. */
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_IOMCU, FW_C6_ASK_ARM));
    CHECK_STR_EQ(line, "Cannot switch to ARMED: the IOmcu update is "
                       "running. Wait for its end.");
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_C6, FW_C6_ASK_ARM));
    CHECK_STR_EQ(line, ui_tr(TX_ALERT_ARM_C6));
    for (int d = (int)FW_UPD_DIAL; d <= (int)FW_UPD_BAL; ++d) {
        CHECK(upd_refusal_line(line, sizeof(line), (fw_upd_t)d,
                               FW_C6_ASK_ARM));
        CHECK_STR_EQ(line, ui_tr(TX_ALERT_ARM_DEVUPD));
    }
    ui_text_set_language(UI_LANG_DE);
    CHECK(upd_refusal_line(line, sizeof(line), FW_UPD_IOMCU, FW_C6_ASK_ARM));
    CHECK_STR_EQ(line, "Einschalten gesperrt: Das IOmcu-Update läuft. Warte, bis es fertig ist.");
    ui_text_set_language(UI_LANG_EN);
    /* Nothing runs, an OFF: no line. */
    CHECK(!upd_refusal_line(line, sizeof(line), FW_UPD_NONE,
                            FW_C6_ASK_SUPPLY_ON));
    CHECK_STR_EQ(line, "");
    CHECK(!upd_refusal_line(line, sizeof(line), FW_UPD_DIAL,
                            FW_C6_ASK_OFF));
    CHECK(!upd_refusal_line(line, sizeof(line), FW_UPD_NONE,
                            FW_C6_ASK_ARM));
    CHECK(!upd_refusal_line(NULL, 8u, FW_UPD_DIAL, FW_C6_ASK_SESSION));
    CHECK(!upd_refusal_line(line, 0u, FW_UPD_DIAL, FW_C6_ASK_SESSION));
}

TEST_CASE(a_release_off_the_grey_hold_says_nothing)
{
    on_updates();
    const upd_c6_view_t v = view_of(FW_C6_ROW_LINK_FAILED, FW_C6_WHY_NONE);
    upd_c6_set(&v);
    ev(TOUCH_EVENT_DOWN, 1, UP_C6_X, UP_C6_Y);
    ev(TOUCH_EVENT_MOVE, 1, UP_C6_X, UP_C6_T - 40);
    ev(TOUCH_EVENT_UP, 1, UP_C6_X, UP_C6_T - 40);
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(a_state_change_under_the_finger_ends_the_hold_unfired)
{
    on_updates();
    hold_for(1.5f);
    const upd_c6_view_t v = view_of(FW_C6_ROW_BLOCKED, FW_C6_WHY_ARMED);
    upd_c6_set(&v);
    CHECK(!upd_c6_pressed());
    upd()->tick(1.0f);
    CHECK(!upd_c6_take());
    /* READY again under the same finger: no new hold from it. */
    const upd_c6_view_t r = view_of(FW_C6_ROW_READY, FW_C6_WHY_NONE);
    upd_c6_set(&r);
    upd()->tick(1.0f);
    upd()->tick(1.0f);
    CHECK(!upd_c6_take());
}

TEST_CASE(sliding_off_and_leaving_abandon_the_hold)
{
    on_updates();
    hold_for(1.5f);
    ev(TOUCH_EVENT_MOVE, 1, UP_C6_X, UP_C6_T - 1);
    CHECK(!upd_c6_pressed());
    upd()->tick(1.0f);
    CHECK(!upd_c6_take());
    ev(TOUCH_EVENT_UP, 1, UP_C6_X, UP_C6_T - 1);
    CHECK(ui_router_alert() == NULL);
    /* The screen's cancel and leave end it as well. */
    hold_for(1.5f);
    upd()->cancel();
    upd()->tick(1.0f);
    CHECK(!upd_c6_take());
    hold_for(1.5f);
    upd()->leave();
    upd()->tick(1.0f);
    CHECK(!upd_c6_take());
}

TEST_CASE(one_press_at_a_time_with_the_iomcu_hold)
{
    on_updates();
    /* A finger on BACK first: the row takes no second one. */
    ev(TOUCH_EVENT_DOWN, 1, UP_BACK_X, UP_BACK_Y);
    ev(TOUCH_EVENT_DOWN, 2, UP_C6_X, UP_C6_Y);
    CHECK(!upd_c6_pressed());
    upd()->tick(3.0f);
    CHECK(!upd_c6_take());
    ev(TOUCH_EVENT_UP, 1, UP_BACK_X, UP_BACK_Y);
    CHECK(!upd()->covered());              /* that tap closed the page */
    /* A finger on the IOmcu's hold first: the same, and that hold fires. */
    on_updates();
    const upd_cu_view_t cu = {
        .sec = CU_SEC_READY, .known = true, .have_image = true,
        .running = { 0, 17, 0 }, .carried = { 0, 18, 0 },
    };
    upd_screen_set_coproc(&cu);
    ev(TOUCH_EVENT_DOWN, 1, UP_BTN_X, UP_CU_Y);
    ev(TOUCH_EVENT_DOWN, 2, UP_C6_X, UP_C6_Y);
    CHECK(!upd_c6_pressed());
    for (int i = 0; i < 10; ++i) {
        upd()->tick(UI_HOLD_MAX_CREDIT_S);   /* 2.5s */
    }
    CHECK(!upd_c6_take());
    CHECK(upd_screen_take_coproc());
    ev(TOUCH_EVENT_UP, 2, UP_C6_X, UP_C6_Y);
    ev(TOUCH_EVENT_UP, 1, UP_BTN_X, UP_CU_Y);
    /* And the row's press holds the page's other buttons off. */
    on_updates();
    upd_screen_set_coproc(&cu);
    ev(TOUCH_EVENT_DOWN, 1, UP_C6_X, UP_C6_Y);
    ev(TOUCH_EVENT_DOWN, 2, UP_BACK_X, UP_BACK_Y);
    ev(TOUCH_EVENT_UP, 2, UP_BACK_X, UP_BACK_Y);
    CHECK(upd()->covered());
    CHECK(upd_c6_pressed());
    ev(TOUCH_EVENT_DOWN, 2, UP_BTN_X, UP_CU_Y);
    for (int i = 0; i < 10; ++i) {
        upd()->tick(UI_HOLD_MAX_CREDIT_S);   /* 2.5s */
    }
    CHECK(!upd_screen_take_coproc());
    CHECK(upd_c6_take());
}

/* --------------------------------------------------------- the texts */

static void fits(const upd_c6_view_t *v)
{
    char line[96];
    upd_c6_line(v, line, sizeof(line));
    CHECK(gfx_text_width(&gfx_font_10x20, line, 1) <= UPD_C6_W);
    upd_c6_label(v, line, sizeof(line));
    /* The button's label inside its 16px of padding each side. */
    CHECK(gfx_text_width(&gfx_font_10x20, line, 1) <= UPD_C6_W - 32);
}

TEST_CASE(the_line_and_the_label_fit_in_both_languages)
{
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        for (int row = FW_C6_ROW_READY; row <= FW_C6_ROW_BLOCKED; ++row) {
            upd_c6_view_t v = view_of((fw_c6_row_t)row, FW_C6_WHY_RADIO);
            fits(&v);
            v.known = true;
            v.running = (fw_version_t){ 255u, 255u, 255u, 0u };
            v.percent = 100u;
            fits(&v);
            v.have_image = false;
            fits(&v);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_line_names_both_versions_or_says_not_reported)
{
    ui_text_set_language(UI_LANG_EN);
    upd_c6_view_t v = view_of(FW_C6_ROW_READY, FW_C6_WHY_NONE);
    char line[96];
    upd_c6_line(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 radio: not reported. Release: 2.13.0b1.");
    v.known = true;
    v.running = (fw_version_t){ 0u, 0u, 0u, 0u };
    v.have_image = false;
    upd_c6_line(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 radio: 0.0.0. Release: none.");
    v.row = FW_C6_ROW_UPDATING;
    v.percent = 37u;
    upd_c6_label(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 UPDATE 37%");
    v.percent = 140u;
    upd_c6_label(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 UPDATE 100%");
    v.row = FW_C6_ROW_READY;
    upd_c6_label(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "HOLD 2s TO UPDATE THE C6 RADIO");
    v.row = FW_C6_ROW_REINSTALL;
    upd_c6_label(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "HOLD 2s TO REINSTALL THE C6 RADIO");
    ui_text_set_language(UI_LANG_DE);
    v.known = false;
    v.have_image = true;
    upd_c6_line(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6-Funk: nicht gemeldet. Release: 2.13.0b1.");
    ui_text_set_language(UI_LANG_EN);
}

/* The build after each version: the C6's when it reports one, the
 * release's always; esp_hosted's own build reports none. */
TEST_CASE(the_line_tells_the_builds_of_one_version_apart)
{
    ui_text_set_language(UI_LANG_EN);
    upd_c6_view_t v = view_of(FW_C6_ROW_READY, FW_C6_WHY_NONE);
    char line[96];
    v.known = true;
    v.running = (fw_version_t){ 2u, 13u, 0u, 0u };
    v.build = -1;
    upd_c6_line(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 radio: 2.13.0. Release: 2.13.0b1.");
    v.build = 0;
    upd_c6_line(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 radio: 2.13.0. Release: 2.13.0b1.");
    v.build = FW_C6_BUILD;
    upd_c6_line(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 radio: 2.13.0b1. Release: 2.13.0b1.");
    v.build = 2147483647;
    upd_c6_line(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 radio: 2.13.0b2147483647. Release: 2.13.0b1.");
}

/* The link's start failed for want of internal RAM: the row, its grey
 * hold's reason and the Wi-Fi lines name it instead of NO ANSWER. */
TEST_CASE(not_enough_internal_ram_reads_on_the_row_and_fits)
{
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        upd_c6_view_t v = view_of(FW_C6_ROW_LINK_FAILED, FW_C6_WHY_NONE);
        v.no_ram = true;
        char line[96];
        upd_c6_line(&v, line, sizeof(line));
        CHECK(strstr(line, TR(UPD_C6_NO_RAM)) != NULL);
        CHECK(gfx_text_width(&gfx_font_8x16, line, 1) <= UPD_C6_W);
        CHECK_STR_EQ(upd_c6_reason(&v), TR(C6_WHY_NO_RAM));
        upd_c6_set(&v);
        CHECK(upd_c6_no_ram());
        v.no_ram = false;
        CHECK_STR_EQ(upd_c6_reason(&v), TR(C6_WHY_LINK));
        upd_c6_set(&v);
        CHECK(!upd_c6_no_ram());
    }
    ui_text_set_language(UI_LANG_EN);
    upd_c6_view_t v = view_of(FW_C6_ROW_LINK_FAILED, FW_C6_WHY_NONE);
    v.no_ram = true;
    char line[96];
    upd_c6_line(&v, line, sizeof(line));
    CHECK_STR_EQ(line, "C6 radio: NOT ENOUGH INTERNAL RAM. Release: 2.13.0b1.");
    CHECK_STR_EQ(TR(WF_OFF_NO_RAM),
                 "Wi-Fi could not start, too little memory is free. Restart the panel.");
}

/* Bluetooth off in the restart a failed link owed: the versions and the
 * reason, two lines of 8 x 16 over the hold, in both languages. */
TEST_CASE(bluetooth_off_reads_under_the_versions_and_fits)
{
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        upd_c6_view_t v = view_of(FW_C6_ROW_READY, FW_C6_WHY_NONE);
        v.bt_off = true;
        v.known = true;
        v.running = (fw_version_t){ 255u, 255u, 255u, 0u };
        v.build = 2147483647;
        char line[96];
        upd_c6_line(&v, line, sizeof(line));
        CHECK(gfx_text_width(&gfx_font_8x16, line, 1) <= UPD_C6_W);
        CHECK(gfx_text_width(&gfx_font_8x16, TR(UPD_C6_BT_OFF), 1)
              <= UPD_C6_W);
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(TR(UPD_C6_BT_OFF),
                 "Bluetooth is off, the C6 did not start: restart the panel.");
}

TEST_CASE(the_rect_is_a_finger_tall_and_under_the_card)
{
    const gfx_rect_t r = upd_c6_rect();
    CHECK(r.h >= UI_TAP_MIN);
    CHECK_EQ(r.y, UP_C6_T);
    CHECK(UP_CARD_B + 12 <= UPD_C6_LINE_Y);
    CHECK(gfx_rect_contains(r, UP_C6_X, UP_C6_Y));
    CHECK(!gfx_rect_contains(r, UP_BTN_X, UP_CU_Y));
}

/** @brief Whether the next frame draws the body: a corner pixel painted over
 *         after the last one is drawn again.
 *  @param sc the screen  @param c the canvas
 *  @return true then */
static bool draws_again(const ui_screen_t *sc, gfx_canvas_t *c)
{
    const gfx_color_t mark = (gfx_color_t)~ui_theme_color(UI_C_BG);

    c->pixels[0] = mark;
    sc->tick(0.02f);
    sc->render(c, 0);
    return c->pixels[0] != mark;
}

/* The gate's line names what is on.  Both supplies on, the output goes off:
 * no view changes, and the line is drawn again all the same; a frame
 * without a change draws nothing. */
TEST_CASE(the_gate_line_follows_a_supply_that_changes)
{
    enum { P5_OFF_ = 2, P5_ON_ = 3 };
    gfx_color_t *px = calloc((size_t)UI_PANEL_W * UI_PANEL_H, sizeof(*px));
    gfx_canvas_t c;

    REQUIRE_ALLOC(px);
    gfx_canvas_init(&c, px, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    on_updates();
    prog5v_box_reset();
    prog5v_box_publish(P5_ON_, 21u, (uint8_t)PROG5V_HELD_NONE);
    supply_screen_set_output(true);
    const upd_c6_view_t v = view_of(FW_C6_ROW_BLOCKED, FW_C6_WHY_SUPPLY);
    upd_c6_set(&v);
    (void)draws_again(upd(), &c);
    CHECK(!draws_again(upd(), &c));
    supply_screen_set_output(false);
    CHECK(draws_again(upd(), &c));
    CHECK(!draws_again(upd(), &c));
    prog5v_box_publish(P5_OFF_, 21u, (uint8_t)PROG5V_HELD_NONE);
    CHECK(draws_again(upd(), &c));
    prog5v_box_reset();
    free(px);
}

/* The start-up reminder shows the same line from a picture of its own: both
 * supplies on, one goes off, and it is drawn again. */
TEST_CASE(the_reminders_gate_line_follows_a_supply_that_changes)
{
    enum { P5_ON_ = 3 };
    gfx_color_t *px = calloc((size_t)UI_PANEL_W * UI_PANEL_H, sizeof(*px));
    const ui_screen_t *rem = upd_remind_screen();
    gfx_canvas_t c;
    upd_view_t v;

    REQUIRE_ALLOC(px);
    gfx_canvas_init(&c, px, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    on_updates();
    prog5v_box_reset();
    prog5v_box_publish(P5_ON_, 21u, (uint8_t)PROG5V_HELD_NONE);
    supply_screen_set_output(true);
    memset(&v, 0, sizeof(v));
    v.have_net = true;
    v.job = UPD_JOB_CHECK;
    v.phase = UPD_PH_ENDED;
    v.got = UPD_GOT_NEWER;
    snprintf(v.found, sizeof(v.found), "0.25.0");
    v.dl_block = UPD_WHY_SUPPLY;
    upd_screen_set(&v);
    rem->reset();
    rem->enter();
    (void)draws_again(rem, &c);
    CHECK(!draws_again(rem, &c));
    supply_screen_set_output(false);
    CHECK(draws_again(rem, &c));
    CHECK(!draws_again(rem, &c));
    prog5v_box_reset();
    free(px);
}

int main(void)
{
    RUN(the_hold_fires_at_2s_and_not_at_1999ms);
    RUN(a_short_press_shows_the_hint_and_asks_nothing);
    RUN(the_reinstall_hold_fires_at_2s_and_names_the_reinstall);
    RUN(a_tap_on_the_grey_hold_says_why_on_the_band);
    RUN(the_gate_names_the_supply_that_is_on);
    RUN(the_restart_wait_holds_the_gate_and_names_the_wait);
    RUN(a_refusal_names_the_update_that_runs);
    RUN(a_release_off_the_grey_hold_says_nothing);
    RUN(a_state_change_under_the_finger_ends_the_hold_unfired);
    RUN(sliding_off_and_leaving_abandon_the_hold);
    RUN(one_press_at_a_time_with_the_iomcu_hold);
    RUN(the_line_and_the_label_fit_in_both_languages);
    RUN(the_line_names_both_versions_or_says_not_reported);
    RUN(the_line_tells_the_builds_of_one_version_apart);
    RUN(bluetooth_off_reads_under_the_versions_and_fits);
    RUN(not_enough_internal_ram_reads_on_the_row_and_fits);
    RUN(the_rect_is_a_finger_tall_and_under_the_card);
    RUN(the_gate_line_follows_a_supply_that_changes);
    RUN(the_reminders_gate_line_follows_a_supply_that_changes);
    return test_summary("upd_c6");
}
