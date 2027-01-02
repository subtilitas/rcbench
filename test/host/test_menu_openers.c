/**
 * @file
 * @brief The menu's openers through the router: SERVO's caps button to SUPPLY's
 * LIMITS, DUT's AS5600 button to SENSORS, UPDATES' and LOGS' buttons to WI-FI
 * and the TARGET row from a programmer asking for a port, RUDDER AUTO's READY
 * rows ANGLE and METER, LIMIT RUN's METER and TEST's METER on the PD mini
 * to SENSORS on the part that watches the target, the ANGLE SOURCE list's AS5600 entry from RUDDER,
 * RUDDER AUTO, TEST and LIMIT RUN to SENSORS, PORT's `OUTPUTS: NO PIN`
 * entry and RECEIVER's OPEN OUTPUTS to OUTPUTS on SERVO PWM, and the READY row SERVO's refusal on an
 * ARMED bench.  Each one's way back by the home tag, its refusal while the
 * target refuses, a busy target, what a later entry by a tile finds, LOGS' and
 * FILES' SETTINGS to SD CARD, MOTOR & ESC > BALANCE's BALANCE NODE to
 * WIRELESS, and the rule that no text names a path.
 *
 * Drives the openers through the router: SERVO's caps and AS5600 buttons,
 * UPDATES' and LOGS' buttons and SETUP's tile to WI-FI and TARGET in a
 * programmer asking for a port; each one's way back to the task and page it
 * was tapped on, the refusal while ARMED, a press armed or slid off, a keypad,
 * an unsaved edit, WI-FI's levels and a staged image on the target, a later
 * tile finding no opener, the way back from a failed upload, and the table of
 * the texts that keep a path.
 *
 * SPDX-License-Identifier: MIT
 */

#include "analyser_map_int.h"
#include "band_status.h"
#include "balance_screen.h"
#include "instruments_spots.h"
#include "logview_spots.h"
#include "motor_balance.h"
#include "motor_spots.h"
#include "node_balance.h"
#include "nav_rig.h"
#include "sensors_pane.h"
#include "servo_angle_pick.h"
#include "servo_ready_int.h"
#include "settings_sensors.h"
#include "supply_spots.h"
#include "ui_setlist.h"
#include "upd_screen.h"
#include "wifi_screen.h"
#include "wifi_spots.h"
#include "wireless_pane.h"
#include "../../shared/ui/frame/overview_screen_test.h"
#include "../../shared/ui/motor/motor_balance_test.h"
#include "../../shared/ui/outputs/outputs_screen_test.h"
#include "../../shared/ui/servo/servo_screen_test.h"
#include "../../shared/ui/supply/supply_screen_test.h"

/* Panel coordinates of the controls, from the suites' spots. */
#define CAPS_TEST  SV_CAPS_X, (UI_BAND_H + SV_CAPS_TEST_Y)
/** @brief UPDATES' button that opens WI-FI: on the last card, in the
 *         place of a step's control, 500 x 64px from x 500 at y 292. */
#define UPD_NET    750, (UI_BAND_H + 324)
/** @brief LOGS' WI-FI button. */
#define LOGS_WIFI  LV_WIFI_CX, (UI_BAND_H + LV_BR_FOOT_CY)
/** @brief The footer's SETTINGS (ui_footer.h), as LOGS and FILES draw it. */
#define FOOT_SET   850, (UI_BAND_H + 468)
/** @brief SETUP's WI-FI tile, the 5th. */
#define WIFI_TILE  4
/** @brief The leave warning's buttons (test_settings_leave.c). */
#define WARN_Y      (UI_PANEL_H - UI_ALERT_H - 4 - 24)
#define WARN_STAY_X 136
#define WARN_DROP_X ((10 + (UI_PANEL_W - 40) / 3 + 10) + 128)

/** @brief What the mem store holds. */
static float s_kept[SETTING_COUNT];
/** @brief s_kept holds a save. */
static bool s_have_kept;

/** @brief The store's load.  @param v takes the values  @param n their count
 *  @return whether a save is held */
static bool kept_load(float *v, int n)
{
    if (s_have_kept) {
        memcpy(v, s_kept, (size_t)n * sizeof(float));
    }
    return s_have_kept;
}

/** @brief The store's save.  @param v the values  @param n their count
 *  @return true */
static bool kept_save(const float *v, int n)
{
    memcpy(s_kept, v, (size_t)n * sizeof(float));
    s_have_kept = true;
    return true;
}

/** @brief A store that keeps the values in RAM, so an edit counts as unsaved. */
static const settings_store_t s_openers_store = { kept_load, kept_save, NULL,
                                                  NULL };

/** @brief The home tag, tapped. */
static void tap_home(void)
{
    const gfx_rect_t home =
        ui_home_tag_rect(ui_router_title(ui_router_current()));
    tap(home.x + home.w / 2, home.y + home.h / 2);
}

/** @brief The bench ARMED or SAFE, on the router's status and on the servo
 *         screen.
 *  @param armed ARMED */
static void set_armed_servo(bool armed)
{
    set_armed_keeping(armed);
    servo_screen_set_armed(armed);
}

/** @brief The menu, nothing unsaved, nothing waiting. */
static void start(void)
{
    settings_set_store(&s_openers_store);
    settings_init();
    fresh();
    to_overview();
    drain_servo();
}

/** @brief SERVO's function @p fn, from the menu's tile and the hub's. */
static void servo_on(servo_fn_t fn)
{
    ui_router_goto(SCREEN_SERVO);
    tap(SV_HUB_TILE_X(fn - 1), UI_BAND_H + SV_HUB_TILE_Y(fn - 1));
    CHECK_EQ(ui_router_current(), servo_fn_screen_id(fn));
}

/** @brief RUDDER's SETTINGS list, from the hub. */
static void servo_on_rudder_list(void)
{
    servo_on(SERVO_FN_RUDDER);
    tap(SV_FOOT_SET_X, UI_BAND_H + SV_FOOT_Y);
    CHECK(servo_screen_list()->open);
}

/** @brief A tap on the ANGLE SOURCE list's entry @p i.  @param i the entry */
static void tap_angle_entry(int i)
{
    const gfx_rect_t r = angle_pick_rect(i);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
}

/** @brief A tap on ANGLE SOURCE, RUDDER's list's third row: its list opens
 *         with the AS5600 refused, OFF in SETUP; a tap on that entry. */
static void tap_angle_source(void)
{
    const gfx_rect_t r = ui_setlist_row_rect(servo_screen_list(), 2);
    tap(r.x + 60, UI_BAND_H + r.y + r.h / 2);
    CHECK(!servo_screen_list()->open);
    bool refused = false;
    CHECK_STR_EQ(angle_pick_label(0, &refused), TR(SV_ANG_AS5600_OFF));
    CHECK(refused);
    tap_angle_entry(0);
}

/** @brief UPDATES with no network saved and nothing running. */
static void updates_no_net(void)
{
    static upd_view_t v;
    memset(&v, 0, sizeof(v));
    snprintf(v.running, sizeof(v.running), "%s", "0.23.3");
    upd_screen_set(&v);
    ui_router_goto(SCREEN_UPDATES);
}

/* ------------------------------------------------------- caps, SERVO > TEST */

/* The caps button opens SUPPLY's SETTINGS list at the limits, wherever it was
 * left; the home tag closes the list, and the next comes back to TEST. */
TEST_CASE(the_caps_button_opens_limits_and_the_tag_returns_to_test)
{
    start();
    ui_router_goto(SCREEN_SUPPLY);
    supply_screen_open_pdmini();                /* the tab left on PD MINI */
    CHECK_EQ(supply_screen_settings_tab(), 1);
    ui_router_goto(SCREEN_OVERVIEW);

    servo_on(SERVO_FN_TEST);
    CHECK_EQ(servo_screen_task(), (int)UI_WB_TEST);
    tap(CAPS_TEST);
    CHECK_EQ(ui_router_current(), SCREEN_SUPPLY);
    CHECK_EQ(supply_screen_task(), (int)UI_WB_SETTINGS);
    CHECK_EQ(supply_screen_settings_tab(), 0);
    CHECK_EQ(ui_router_parent(SCREEN_SUPPLY), SCREEN_SERVO_TEST);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SUPPLY);
    CHECK_EQ(supply_screen_task(), (int)UI_WB_LIVE);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_TEST);
    CHECK_EQ(servo_screen_task(), (int)UI_WB_TEST);
}

/* ARMED: no press, the bench stays ARMED and no DISARM is sent.  A bench that
 * arms under the finger keeps it: the release opens nothing.  So does a
 * finger that slid off and a release it did not make. */
TEST_CASE(the_caps_button_refuses_while_armed_and_a_slid_off_release)
{
    start();
    servo_on(SERVO_FN_TEST);
    set_armed_servo(true);
    drain_servo();
    const uint32_t nav = ui_router_navigations();
    tap(CAPS_TEST);
    CHECK_EQ(ui_router_navigations(), nav);
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_TEST);
    CHECK_EQ(servo_took().kind, SERVO_CMD_NONE);

    set_armed_servo(false);
    touch(CAPS_TEST, TOUCH_EVENT_DOWN, 1);
    set_armed_servo(true);
    touch(CAPS_TEST, TOUCH_EVENT_UP, 1);
    CHECK_EQ(ui_router_navigations(), nav);

    /* A press made while ARMED opens nothing either, SAFE by its release. */
    touch(CAPS_TEST, TOUCH_EVENT_DOWN, 2);
    set_armed_servo(false);
    touch(CAPS_TEST, TOUCH_EVENT_UP, 2);
    CHECK_EQ(ui_router_navigations(), nav);

    touch(CAPS_TEST, TOUCH_EVENT_DOWN, 1);
    touch(SV_CAPS_X, UI_BAND_H + SV_CAPS_TEST_Y - 60, TOUCH_EVENT_UP, 1);
    CHECK_EQ(ui_router_navigations(), nav);
    touch_event_t up = { .type = TOUCH_EVENT_UP, .flags = TOUCH_FLAG_NO_TAP,
                         .point = { .id = 1, .x = SV_CAPS_X,
                                    .y = UI_BAND_H + SV_CAPS_TEST_Y } };
    touch(CAPS_TEST, TOUCH_EVENT_DOWN, 1);
    ui_router_event(&up);
    CHECK_EQ(ui_router_navigations(), nav);
}

/* A keypad open on the target closes first, as on any way out; then the tag
 * returns. */
TEST_CASE(a_keypad_open_on_supply_closes_before_the_tag_returns)
{
    start();
    servo_on(SERVO_FN_TEST);
    tap(CAPS_TEST);
    CHECK_EQ(ui_router_current(), SCREEN_SUPPLY);
    const gfx_rect_t v = ui_setlist_row_part(
        supply_settings_list(), supply_settings_row(SET_SUPPLY_V_MAX),
        UI_SL_PART_VALUE);
    tap(v.x + v.w / 2, UI_BAND_H + v.y + v.h / 2);
    CHECK(supply_settings_keypad()->open);
    tap_home();
    CHECK(!supply_settings_keypad()->open);
    CHECK_EQ(ui_router_current(), SCREEN_SUPPLY);
    tap_home();                                 /* the list */
    CHECK_EQ(ui_router_current(), SCREEN_SUPPLY);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_TEST);
    CHECK_EQ(servo_screen_task(), (int)UI_WB_TEST);
}

/* The opener holds for its one entry: SUPPLY's tile later goes home, and
 * opens LIVE; SERVO's tile opens the hub. */
TEST_CASE(a_later_tile_finds_no_opener)
{
    start();
    servo_on(SERVO_FN_TEST);
    tap(CAPS_TEST);
    tap_home();                                 /* the list */
    tap_home();                                 /* TEST */
    tap_home();                                 /* the hub */
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);

    ui_router_goto(SCREEN_SUPPLY);
    CHECK_EQ(supply_screen_task(), (int)UI_WB_LIVE);
    CHECK_EQ(ui_router_parent(SCREEN_SUPPLY), SCREEN_OVERVIEW);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_SERVO);
    CHECK_EQ(servo_screen_fn(), SERVO_FN_HUB);
}

/* ---------------------------------------------- AS5600, RUDDER's list */

/* ANGLE SOURCE on RUDDER's list opens its list; the AS5600 OFF in SETUP
 * opens SENSORS on the AS5600 entry with no tiles above it; the tag comes
 * back to RUDDER, the lists closed.  SETUP's tile later shows the tiles and
 * climbs. */
TEST_CASE(the_angle_source_row_opens_its_entry_and_the_tag_returns_to_rudder)
{
    start();
    servo_on_rudder_list();
    tap_angle_source();
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_SENSORS);
    CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_AS5600);
    CHECK_EQ(ui_router_parent(SCREEN_SETUP), SCREEN_SERVO_RUDDER);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_RUDDER);
    CHECK_EQ(servo_screen_task(), (int)UI_WB_RUDDER);
    CHECK(!servo_screen_list()->open);
    CHECK_EQ(angle_pick_count(), -1);

    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SERVO);
    tap_home();
    ui_router_goto(SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), -1);
    CHECK_EQ(ui_router_parent(SCREEN_SETUP), SCREEN_OVERVIEW);
    int x = 0, y = 0;
    hub_point(settings_hub_cat_tile(SET_CAT_SENSORS), &x, &y);
    tap(x, y);
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_SENSORS);
    tap_home();                                  /* the list: the tiles */
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), -1);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
}

/* An unsaved edit: the tag asks, STAY keeps the list, DISCARD goes back to
 * RUDDER, as the leave warning does from a tile. */
TEST_CASE(an_unsaved_edit_asks_before_the_tag_returns_to_rudder)
{
    start();
    servo_on_rudder_list();
    tap_angle_source();
    settings_set(SET_ENC_CENTER, settings_get(SET_ENC_CENTER) + 1.0f);
    CHECK(settings_dirty());
    tap_home();
    CHECK(settings_screen_warning());
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    tap(WARN_STAY_X, WARN_Y);
    CHECK(!settings_screen_warning());
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_SENSORS);
    tap_home();
    CHECK(settings_screen_warning());
    tap(WARN_DROP_X, WARN_Y);
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_RUDDER);
    CHECK(!settings_dirty());
}

/* ARMED: RUDDER's SETTINGS opens no list, sends no DISARM and names why;
 * a bench that arms under an open list closes it. */
TEST_CASE(rudders_list_refuses_while_armed)
{
    start();
    servo_on(SERVO_FN_RUDDER);
    set_armed_servo(true);
    drain_servo();
    const uint32_t nav = ui_router_navigations();
    ui_router_set_alert(NULL);
    tap(SV_FOOT_SET_X, UI_BAND_H + SV_FOOT_Y);
    CHECK(!servo_screen_list()->open);
    CHECK(ui_router_alert() != NULL);
    CHECK_EQ(ui_router_navigations(), nav);
    CHECK_EQ(servo_took().kind, SERVO_CMD_NONE);
    set_armed_servo(false);
    tap(SV_FOOT_SET_X, UI_BAND_H + SV_FOOT_Y);
    CHECK(servo_screen_list()->open);
    set_armed_servo(true);
    ui_router_tick(0.02f);
    CHECK(!servo_screen_list()->open);
    set_armed_servo(false);
}

/* ------------------------------------------- RUDDER AUTO's READY rows */

/** @brief RUDDER AUTO shown through the router, SAFE, on its READY card. */
static void servo_on_auto(void)
{
    ui_router_goto(servo_fn_screen_id(SERVO_FN_RAUTO));
    CHECK_EQ(ui_router_current(), servo_fn_screen_id(SERVO_FN_RAUTO));
    CHECK(ready_shown());
}

/** @brief A tap on READY's row @p i. @param i the row */
static void tap_ready_row(rauto_row_t i)
{
    tap(SV_RDY_X, UI_BAND_H + SV_RDY_ROW_Y((int)i));
}

/* A red ANGLE row opens the ANGLE SOURCE list, whose AS5600 OFF in SETUP
 * opens SENSORS on the AS5600 entry, and a red METER row SENSORS on the
 * INA3221's first entry; the home tag returns to RUDDER AUTO each time. */
TEST_CASE(a_red_angle_or_meter_row_opens_its_entry_and_the_tag_returns)
{
    start();
    servo_on_auto();
    rdy_row_t r;
    CHECK(rauto_ready_row(RAR_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    tap_ready_row(RAR_ANGLE);
    CHECK_EQ(ui_router_current(), servo_fn_screen_id(SERVO_FN_RAUTO));
    CHECK(angle_pick_count() >= 2);
    tap_angle_entry(0);
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_SENSORS);
    CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_AS5600);
    CHECK_EQ(ui_router_parent(SCREEN_SETUP),
             servo_fn_screen_id(SERVO_FN_RAUTO));
    tap_home();
    CHECK_EQ(ui_router_current(), servo_fn_screen_id(SERVO_FN_RAUTO));

    CHECK(rauto_ready_row(RAR_METER, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    tap_ready_row(RAR_METER);
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_SENSORS);
    CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_INA3221_0);
    tap_home();
    CHECK_EQ(ui_router_current(), servo_fn_screen_id(SERVO_FN_RAUTO));
}

/** @brief LIMIT RUN shown through the router, SAFE, on its READY card, one
 *         output bound as SERVO PWM so no row waits on PORT. */
static void servo_on_limrun(void)
{
    ui_router_goto(servo_fn_screen_id(SERVO_FN_LIMRUN));
    CHECK_EQ(ui_router_current(), servo_fn_screen_id(SERVO_FN_LIMRUN));
    servo_screen_set_pins((uint64_t)1u << 2, true);
    CHECK(ready_shown());
}

/* LIMIT RUN's red METER row opens SENSORS on the INA3221 entry, and the
 * home tag returns to LIMIT RUN. */
TEST_CASE(limit_runs_red_meter_row_opens_sensors_and_the_tag_returns)
{
    start();
    servo_on_limrun();
    rdy_row_t r;
    CHECK(lim_ready_row(LRR_METER, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK(r.fix);
    tap(SV_RDY_X, UI_BAND_H + SV_RDY_ROW_Y((int)LRR_METER));
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_SENSORS);
    CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_INA3221_0);
    CHECK_EQ(ui_router_parent(SCREEN_SETUP),
             servo_fn_screen_id(SERVO_FN_LIMRUN));
    tap_home();
    CHECK_EQ(ui_router_current(), servo_fn_screen_id(SERVO_FN_LIMRUN));
}

/* TEST's METER row never refuses: on the PD mini, the meter a run reads
 * without the INA3221, a tap opens SENSORS on the INA3221 part whose
 * channel watches the target (0x41's CH1 on OUT 1 here) and the home tag
 * returns to TEST; on the panel's model it opens nothing. */
TEST_CASE(tests_meter_row_on_the_pd_mini_opens_sensors_and_the_tag_returns)
{
    start();
    settings_set(SET_INA_FIT(0), 1.0f);
    settings_set(SET_INA_FIT(1), 1.0f);
    settings_set(SET_INA_W(0), (float)SENS_W_NONE);
    settings_set(SET_INA_W(3), (float)SENS_W_OUT_1);
    (void)settings_save();
    supply_screen_set_model(true);
    servo_on(SERVO_FN_TEST);
    rdy_row_t r;
    CHECK(test_ready_row(TRR_METER, &r));
    CHECK_STR_EQ(r.value, TR(SV_METER_MODEL));
    CHECK(!r.fix);
    tap(SV_RDY_X, UI_BAND_H + SV_RDY_ROW_Y((int)TRR_METER));
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_TEST);

    supply_screen_set_model(false);
    CHECK(test_ready_row(TRR_METER, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_OK);
    CHECK_STR_EQ(r.value, "PD MINI");
    CHECK(r.fix);
    tap(SV_RDY_X, UI_BAND_H + SV_RDY_ROW_Y((int)TRR_METER));
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_SENSORS);
    CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_INA3221_0 + 1);
    CHECK_EQ(ui_router_parent(SCREEN_SETUP), SCREEN_SERVO_TEST);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_TEST);
}

/* The METER row opens the part whose channel watches the target: 0x41 when
 * its CH1 watches OUT 1; with no channel watching, the first part fitted.
 * LIMIT RUN and RUDDER AUTO alike. */
TEST_CASE(the_meter_row_opens_the_part_that_watches_the_target)
{
    static const struct {
        servo_fn_t fn;
        int row;
    } k_run[] = {
        { SERVO_FN_LIMRUN, LRR_METER },
        { SERVO_FN_RAUTO, RAR_METER },
    };
    for (size_t f = 0; f < sizeof(k_run) / sizeof(k_run[0]); ++f) {
        for (int watch = 0; watch < 2; ++watch) {
            start();
            settings_set(SET_INA_FIT(0), 1.0f);
            settings_set(SET_INA_FIT(1), 1.0f);
            settings_set(SET_INA_W(0), (float)SENS_W_NONE);
            settings_set(SET_INA_W(3),
                         (float)(watch ? SENS_W_OUT_1 : SENS_W_NONE));
            (void)settings_save();
            if (k_run[f].fn == SERVO_FN_LIMRUN) {
                servo_on_limrun();
            } else {
                servo_on_auto();
            }
            tap(SV_RDY_X, UI_BAND_H + SV_RDY_ROW_Y(k_run[f].row));
            CHECK_EQ(ui_router_current(), SCREEN_SETUP);
            CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_INA3221_0 + watch);
            tap_home();
            CHECK_EQ(ui_router_current(), servo_fn_screen_id(k_run[f].fn));
        }
    }
}

/* Off the carrier with no output bound as SERVO PWM, PORT's OUTPUTS entry
 * opens OUTPUTS on the SERVO PWM protocol from every function screen with
 * the PORT button; the home tag returns to that screen. */
TEST_CASE(port_outputs_with_no_pin_opens_outputs_and_the_tag_returns)
{
    static const servo_fn_t k_fn[] = {
        SERVO_FN_LIVE,   SERVO_FN_SWEEP,  SERVO_FN_TEST,
        SERVO_FN_LIMRUN, SERVO_FN_RUDDER, SERVO_FN_RAUTO,
    };
    const outbind_proto_t *p = outbind_protos();
    uint8_t pwm = 0u;
    while (pwm < OUTBIND_PROTOS && strcmp(p[pwm].name, "SERVO PWM") != 0) {
        ++pwm;
    }
    CHECK(pwm < OUTBIND_PROTOS);
    for (size_t f = 0; f < sizeof(k_fn) / sizeof(k_fn[0]); ++f) {
        start();
        servo_on(k_fn[f]);
        servo_screen_set_pins(0u, true);
        tap(SV_PORT_X, UI_BAND_H + SV_PORT_Y);
        CHECK_STR_EQ(servo_screen_port_choice(0, NULL), TR(SVH_PORT_NO_PIN));
        const gfx_rect_t c = servo_screen_port_choice_rect(0);
        tap(c.x + c.w / 2, UI_BAND_H + c.y + c.h / 2);
        CHECK_EQ(ui_router_current(), SCREEN_OUTPUTS);
        CHECK_EQ(picker_screen_binding()->proto, pwm);
        CHECK_EQ(ui_router_parent(SCREEN_OUTPUTS), servo_fn_screen_id(k_fn[f]));
        tap_home();
        CHECK_EQ(ui_router_current(), servo_fn_screen_id(k_fn[f]));
    }
}

/* RECEIVER's MAPPING tab with no output bound as SERVO PWM: OPEN OUTPUTS
 * opens OUTPUTS on that protocol, a lift off the button does not, and the
 * home tag returns to RECEIVER. */
TEST_CASE(receivers_mapping_with_no_output_opens_outputs_and_the_tag_returns)
{
    const outbind_proto_t *p = outbind_protos();
    outbind_t b;

    start();
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outputs_screen_set_binding(&b);
    ui_router_goto(SCREEN_ANALYSER);
    tap(AN_TAB_X(2), UI_BAND_H + IN_TAB_Y);
    const gfx_rect_t r = analyser_map_open_rect();
    CHECK(r.w >= UI_TAP_MIN && r.h >= UI_TAP_MIN);
    CHECK_EQ(analyser_map_count(), 0u);
    tap(r.x + r.w + 20, UI_BAND_H + r.y + 10);
    CHECK_EQ(ui_router_current(), SCREEN_ANALYSER);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
    CHECK_EQ(ui_router_current(), SCREEN_OUTPUTS);
    CHECK_STR_EQ(p[picker_screen_binding()->proto].name, "SERVO PWM");
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_ANALYSER);
}

/* LIMIT RUN's and TEST's ANGLE rows open the ANGLE SOURCE list; its AS5600
 * OFF in SETUP opens SENSORS on the AS5600 entry, and the home tag returns
 * to the card's screen. */
TEST_CASE(a_run_cards_angle_row_reaches_setup_and_the_tag_returns)
{
    static const servo_fn_t k_fn[] = { SERVO_FN_LIMRUN, SERVO_FN_TEST };
    static const int k_row[] = { (int)LRR_ANGLE, (int)TRR_ANGLE };
    for (size_t i = 0u; i < 2u; ++i) {
        start();
        servo_on(k_fn[i]);
        tap(SV_RDY_X, UI_BAND_H + SV_RDY_ROW_Y(k_row[i]));
        CHECK(angle_pick_count() >= 2);
        tap_angle_entry(0);
        CHECK_EQ(ui_router_current(), SCREEN_SETUP);
        CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_AS5600);
        CHECK_EQ(ui_router_parent(SCREEN_SETUP), servo_fn_screen_id(k_fn[i]));
        tap_home();
        CHECK_EQ(ui_router_current(), servo_fn_screen_id(k_fn[i]));
    }
}

/* ARMED: the SERVO row opens no list and names why in the band as a notice;
 * on a SAFE bench with a PROG PORT it opens the three families. */
TEST_CASE(the_servo_row_refuses_while_armed_and_names_why)
{
    start();
    servo_on_auto();
    settings_set(SET_SERVO_TARGET, 1.0f);
    servo_screen_set_drive(1u, 13u, true);
    set_armed_servo(true);
    drain_servo();
    ui_router_set_alert(NULL);
    tap_ready_row(RAR_SERVO);
    CHECK(!servo_screen_list()->open);
    CHECK_EQ(servo_screen_family_choices(), -1);
    CHECK(ui_router_alert() != NULL);
    CHECK_STR_EQ(ui_router_alert(), TR(FOOT_SETTINGS_SAFE));
    CHECK(ui_router_alert_is_notice());
    CHECK_EQ(servo_took().kind, SERVO_CMD_NONE);
    set_armed_servo(false);
    tap_ready_row(RAR_SERVO);
    CHECK(!servo_screen_list()->open);
    CHECK_EQ(servo_screen_family_choices(), 3);  /* the three families */
}

/* ------------------------------------------------------------ WI-FI, UPDATES */

/* With no network the button opens WI-FI, whose home tag comes back; leaving
 * asks the radio off and drops a staged image as any way off WI-FI does. */
TEST_CASE(the_network_button_opens_wifi_and_the_tag_returns_to_updates)
{
    start();
    updates_no_net();
    tap(UPD_NET);
    CHECK_EQ(ui_router_current(), SCREEN_WIFI);
    CHECK_EQ(ui_router_parent(SCREEN_WIFI), SCREEN_UPDATES);
    (void)wifi_screen_take();
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    const unsigned req = wifi_screen_take();
    CHECK((req & WIFI_REQ_OFF) != 0u);
    CHECK((req & WIFI_REQ_DISCARD) != 0u);
    CHECK_EQ(ui_router_parent(SCREEN_UPDATES), SCREEN_SETUP);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
}

/* WI-FI's levels climb first: the network list, then UPDATES.  A staged image:
 * the first tag answers CANCEL, the second leaves. */
TEST_CASE(wifi_levels_and_a_staged_image_climb_before_the_tag_returns)
{
    start();
    updates_no_net();
    tap(UPD_NET);
    tap(WF_BTN_CX(2), UI_BAND_H + WF_BTN_CY(2));      /* CHOOSE */
    const uint32_t nav = ui_router_navigations();
    tap_home();
    CHECK_EQ(ui_router_navigations(), nav);
    CHECK_EQ(ui_router_current(), SCREEN_WIFI);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);

    tap(UPD_NET);
    static wifi_view_t v;
    memset(&v, 0, sizeof(v));
    v.up = WIFI_UP_STAGED;
    v.offer = WIFI_OFFER_NEWER;
    v.gate = WIFI_GATE_OPEN;
    wifi_screen_set(&v);
    (void)wifi_screen_take();
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_WIFI);
    CHECK((wifi_screen_take() & WIFI_REQ_DISCARD) != 0u);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    memset(&v, 0, sizeof(v));
    wifi_screen_set(&v);
}

/* A network saved, no Wi-Fi at this start, or a job running: no way through. */
TEST_CASE(the_network_button_shows_only_with_no_network_and_nothing_running)
{
    start();
    static upd_view_t v;
    memset(&v, 0, sizeof(v));
    v.have_net = true;
    snprintf(v.net, sizeof(v.net), "%s", "workshop");
    upd_screen_set(&v);
    ui_router_goto(SCREEN_UPDATES);
    const uint32_t nav = ui_router_navigations();
    tap(UPD_NET);
    CHECK_EQ(ui_router_navigations(), nav);

    memset(&v, 0, sizeof(v));
    v.unavailable = true;
    upd_screen_set(&v);
    tap(UPD_NET);
    CHECK_EQ(ui_router_navigations(), nav);

    memset(&v, 0, sizeof(v));
    v.phase = UPD_PH_JOINING;
    upd_screen_set(&v);
    tap(UPD_NET);
    CHECK_EQ(ui_router_navigations(), nav);

    /* The press is asked again at its release. */
    memset(&v, 0, sizeof(v));
    upd_screen_set(&v);
    touch(UPD_NET, TOUCH_EVENT_DOWN, 1);
    v.have_net = true;
    upd_screen_set(&v);
    touch(UPD_NET, TOUCH_EVENT_UP, 1);
    CHECK_EQ(ui_router_navigations(), nav);
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
}

/* ARMED, WI-FI opens as its tile opens it and its own buttons refuse; the
 * tag still returns. */
TEST_CASE(armed_the_network_button_opens_wifi_as_the_tile_does)
{
    start();
    updates_no_net();
    set_armed_servo(true);
    tap(UPD_NET);
    CHECK_EQ(ui_router_current(), SCREEN_WIFI);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    set_armed_servo(false);
}

/** @brief WI-FI on top from its SETUP tile. */
static void wifi_from_tile(void)
{
    ui_router_goto(SCREEN_SETUP);
    int x = 0;
    int y = 0;
    hub_point(WIFI_TILE, &x, &y);
    tap(x, y);
    CHECK_EQ(ui_router_current(), SCREEN_WIFI);
}

/* WI-FI's home is SETUP: the tile opens it and the tag returns to the hub, with
 * the radio down on the way. */
TEST_CASE(the_wifi_tile_opens_wifi_and_the_tag_returns_to_setup)
{
    start();
    wifi_from_tile();
    CHECK_EQ(ui_router_parent(SCREEN_WIFI), SCREEN_SETUP);
    CHECK_EQ(wifi_screen_take(), 0u);      /* opening starts no radio */
    wifi_view_t v;
    memset(&v, 0, sizeof(v));
    v.code_on = true;
    v.radio = WIFI_RADIO_AP;
    wifi_screen_set(&v);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), -1);
    const unsigned req = wifi_screen_take();
    CHECK((req & WIFI_REQ_OFF) != 0u);
    CHECK((req & WIFI_REQ_DISCARD) != 0u);
    CHECK((req & (WIFI_REQ_AP | WIFI_REQ_JOIN | WIFI_REQ_SCAN)) == 0u);
    /* The way back in brings no radio with it. */
    wifi_from_tile();
    CHECK_EQ(wifi_screen_take(), 0u);
}

/* An opener holds for one entry: the tile after UPDATES' or LOGS' button that
 * returned leads to SETUP, and each button after the tile to its own screen. */
TEST_CASE(wifi_returns_to_what_opened_it_this_time)
{
    start();
    updates_no_net();
    tap(UPD_NET);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    tap_home();
    wifi_from_tile();
    CHECK_EQ(ui_router_parent(SCREEN_WIFI), SCREEN_SETUP);

    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_LOGS);
    tap(LOGS_WIFI);
    CHECK_EQ(ui_router_current(), SCREEN_WIFI);
    CHECK_EQ(ui_router_parent(SCREEN_WIFI), SCREEN_LOGS);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_LOGS);
    wifi_from_tile();
    CHECK_EQ(ui_router_parent(SCREEN_WIFI), SCREEN_SETUP);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);

    updates_no_net();
    tap(UPD_NET);
    CHECK_EQ(ui_router_parent(SCREEN_WIFI), SCREEN_UPDATES);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
}

/* LOGS' and FILES' SETTINGS open SETUP's SD CARD list, and the tag returns to
 * the screen that opened it. */
TEST_CASE(logs_and_files_settings_open_sd_card_and_the_tag_returns)
{
    static const ui_screen_id_t k_from[] = { SCREEN_LOGS, SCREEN_FILES };
    start();
    for (size_t i = 0u; i < sizeof(k_from) / sizeof(k_from[0]); ++i) {
        ui_router_goto(SCREEN_OVERVIEW);
        ui_router_goto(k_from[i]);
        tap(FOOT_SET);
        CHECK_EQ(ui_router_current(), SCREEN_SETUP);
        CHECK_EQ(settings_screen_category(), (int)SET_CAT_CARD);
        CHECK_EQ(ui_router_parent(SCREEN_SETUP), k_from[i]);
        tap_home();
        CHECK_EQ(ui_router_current(), k_from[i]);
    }
}

/* WI-FI draws no strip and takes no tab: where the tabs were is nothing, on the
 * start screen and with the radio up. */
TEST_CASE(wifi_has_no_strip_and_its_rows_start_under_the_band)
{
    start();
    wifi_from_tile();
    const uint32_t nav = ui_router_navigations();
    (void)wifi_screen_take();
    for (int x = 100; x < 1000; x += 200) {
        tap(x, UI_BAND_H + 8);
    }
    CHECK_EQ(ui_router_navigations(), nav);
    CHECK_EQ(WF_BTN_Y, 16);
    /* The first button's top row takes the press the strip's foot once had. */
    tap(WF_BTN_CX(0), UI_BAND_H + WF_BTN_Y + 1);
    CHECK((wifi_screen_take() & WIFI_REQ_AP) != 0u);
}

/* What the application reads when an upload's install closes: PANEL UPDATE's
 * CLOSE leads to WI-FI's parent, read with WI-FI on top
 * (firmware/panel/main/panel_update.c).  SETUP for the tile, LOGS and UPDATES
 * for their buttons, each a screen with a way home of its own. */
TEST_CASE(the_way_back_from_a_failed_upload_is_what_opened_wifi)
{
    static const struct {
        int            from;   /* 0 tile, 1 LOGS, 2 UPDATES */
        ui_screen_id_t back;
        ui_screen_id_t then;
    } k_routes[] = {
        { 0, SCREEN_SETUP,   SCREEN_OVERVIEW },
        { 1, SCREEN_LOGS,    SCREEN_OVERVIEW },
        { 2, SCREEN_UPDATES, SCREEN_SETUP },
    };
    for (size_t i = 0u; i < sizeof(k_routes) / sizeof(k_routes[0]); ++i) {
        start();
        if (k_routes[i].from == 0) {
            wifi_from_tile();
        } else if (k_routes[i].from == 1) {
            ui_router_goto(SCREEN_LOGS);
            tap(LOGS_WIFI);
        } else {
            updates_no_net();
            tap(UPD_NET);
        }
        CHECK_EQ(ui_router_current(), SCREEN_WIFI);
        const ui_screen_id_t back = ui_router_parent(SCREEN_WIFI);
        CHECK_EQ(back, k_routes[i].back);
        ui_router_goto(SCREEN_UPDATE);
        (void)wifi_screen_take();
        ui_router_goto(back);
        CHECK_EQ(ui_router_current(), k_routes[i].back);
        tap_home();
        CHECK_EQ(ui_router_current(), k_routes[i].then);
    }
}

/* MOTOR & ESC > BALANCE without a node: BALANCE NODE opens WIRELESS on the
 * balance node's entry, the home tag returns to MOTOR & ESC; ARMED it
 * stays and the band says why. */
TEST_CASE(balance_node_opens_its_entry_and_the_tag_returns_to_motor)
{
    start();
    node_balance_reset();
    ui_router_goto(SCREEN_MOTOR);
    tap(MO_BAL_TAB_X, UI_BAND_H + MO_PANE_Y);
    const gfx_rect_t a = { MO_BAL_X, MO_BAL_Y, MO_BAL_W, MO_BAL_H };
    const gfx_rect_t k = mbal_key_rect(MBAL_KEY_BIND, a);
    CHECK(k.w > 0);
    motor_screen_set_armed(true);
    ui_router_set_alert(NULL);
    tap(k.x + k.w / 2, UI_BAND_H + k.y + k.h / 2);
    CHECK_EQ(ui_router_current(), SCREEN_MOTOR);
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), TR(MB_BIND_ARMED));
    }
    motor_screen_set_armed(false);
    ui_router_set_alert(NULL);
    tap(k.x + k.w / 2, UI_BAND_H + k.y + k.h / 2);
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_WIRELESS);
    CHECK_EQ(wireless_pane_selected(), WL_ENTRY_BAL);
    tap_home();
    CHECK_EQ(ui_router_current(), SCREEN_MOTOR);
}

/* ------------------------------------------------------------- the text rule */

/*
 * No text names a path of two levels or more: an opener or one tile's name
 * says it.  These are the ones that stay, each with its reason in the row.
 * The browser's texts (UI_WEB_TEXT) are outside this table: a browser cannot
 * open a screen of the panel.
 */
TEST_CASE(no_text_names_a_path_but_the_listed_ones)
{
    static const ui_text_id_t k_kept[] = {
        TX_TEXTKEY_NAME_CHAR, /* the characters a name refuses, no path */
        TX_SUP_ASK_OFF,       /* a tab and a row of the screen it is on */
        TX_HP_SUM_HINT,       /* a button and its row of the same session */
        TX_SNT_WHY_NO_STEPS,  /* the options of another screen */
        TX_LOG_CARD_NO_FAT,   /* the row that makes the card readable, two */
        TX_ALERT_CARD_NO_FAT_RUN,   /* levels down: a band or a list line */
        TX_ALERT_CARD_SERVO_NO_FAT, /* without room for an opener */
    };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        for (int id = 0; id < (int)TX_COUNT; ++id) {
            const char *t = ui_tr_in((ui_lang_t)lang, (ui_text_id_t)id);
            if (t == NULL || strstr(t, " > ") == NULL) {
                continue;
            }
            bool kept = false;
            for (size_t k = 0u; k < sizeof(k_kept) / sizeof(k_kept[0]); ++k) {
                kept = kept || (int)k_kept[k] == id;
            }
            CHECK(kept);
            if (!kept) {
                fprintf(stderr, "      a path in: %s\n", t);
            }
        }
    }
}

/* A tile's line names content: no count, on the hub and on the menu. */
TEST_CASE(every_tile_line_names_content_and_no_count)
{
    start();
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        static const ui_text_id_t k_hub[] = {
            TX_SET_HUB_PANEL, TX_SET_HUB_SENSORS, TX_SET_HUB_OUTPUTS,
            TX_SET_HUB_CARD, TX_SET_HUB_WIFI, TX_SET_HUB_UPDATES,
            TX_SET_HUB_LAYOUT,
        };
        for (size_t i = 0u; i < sizeof(k_hub) / sizeof(k_hub[0]); ++i) {
            const char *t = ui_tr(k_hub[i]);
            CHECK(t[0] != '\0');
            CHECK(strpbrk(t, "0123456789%") == NULL);
        }
        for (int i = 0; i < 8; ++i) {
            const char *line = overview_screen_tile_line(i);
            CHECK(line == NULL || strpbrk(line, "%") == NULL);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    /* The guide says what the two tiles hold now. */
    CHECK(strstr(TR(HG_OV_SETUP), "interfaces") == NULL);
    CHECK(strstr(TR(HG_OV_LOGS), "WI-FI") != NULL);
    CHECK(strstr(TR(HG_OV_LOGS), "tabs") == NULL);
    CHECK(strstr(TR(HG_OV_SETUP), "WI-FI") != NULL);
    CHECK(strstr(TR(OV_LOGS), "Wi-Fi") == NULL);
    CHECK(strstr(TR(OV_SETUP), "Wi-Fi") != NULL);
}

int main(void)
{
    RUN(the_caps_button_opens_limits_and_the_tag_returns_to_test);
    RUN(the_caps_button_refuses_while_armed_and_a_slid_off_release);
    RUN(a_keypad_open_on_supply_closes_before_the_tag_returns);
    RUN(a_later_tile_finds_no_opener);
    RUN(the_angle_source_row_opens_its_entry_and_the_tag_returns_to_rudder);
    RUN(an_unsaved_edit_asks_before_the_tag_returns_to_rudder);
    RUN(rudders_list_refuses_while_armed);
    RUN(a_red_angle_or_meter_row_opens_its_entry_and_the_tag_returns);
    RUN(limit_runs_red_meter_row_opens_sensors_and_the_tag_returns);
    RUN(the_meter_row_opens_the_part_that_watches_the_target);
    RUN(tests_meter_row_on_the_pd_mini_opens_sensors_and_the_tag_returns);
    RUN(port_outputs_with_no_pin_opens_outputs_and_the_tag_returns);
    RUN(receivers_mapping_with_no_output_opens_outputs_and_the_tag_returns);
    RUN(a_run_cards_angle_row_reaches_setup_and_the_tag_returns);
    RUN(the_servo_row_refuses_while_armed_and_names_why);
    RUN(the_network_button_opens_wifi_and_the_tag_returns_to_updates);
    RUN(wifi_levels_and_a_staged_image_climb_before_the_tag_returns);
    RUN(the_network_button_shows_only_with_no_network_and_nothing_running);
    RUN(armed_the_network_button_opens_wifi_as_the_tile_does);
    RUN(the_wifi_tile_opens_wifi_and_the_tag_returns_to_setup);
    RUN(wifi_returns_to_what_opened_it_this_time);
    RUN(logs_and_files_settings_open_sd_card_and_the_tag_returns);
    RUN(wifi_has_no_strip_and_its_rows_start_under_the_band);
    RUN(the_way_back_from_a_failed_upload_is_what_opened_wifi);
    RUN(balance_node_opens_its_entry_and_the_tag_returns_to_motor);
    RUN(no_text_names_a_path_but_the_listed_ones);
    RUN(every_tile_line_names_content_and_no_count);
    return test_summary("menu_openers");
}
