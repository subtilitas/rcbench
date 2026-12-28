/**
 * @file
 * @brief SETUP > WIRELESS > ANGLE NODE (wireless_ang.h): the entry's rows, its
 *         settings, its state words, SCAN FOR NODE, BOUND NODE, the live angles
 *         with their hinge quality, NODE BATTERY, CALIBRATION, ZERO and CLEAR
 *         ZERO.
 *
 * The failures this is about: a scan asked while ARMED, a stale angle shown
 * as a reading, an angle the node flags as too steep shown as a number, an
 * uncalibrated node shown as calibrated, a ZERO taken without an angle, a
 * state word wider than its 25 cells in either language, and a RESET that
 * drops the bind.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>

#include "settings_rig.h"

#include "wl_search.h"

#include "wireless_ang.h"
#include "../../shared/ui/wireless/wl_search_test.h"

/** @brief The band's status with the bench ARMED or SAFE. */
static void set_armed(bool armed)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof st);
    st.armed = armed;
    ui_router_set_status(&st);
}

/** @brief A view of a linked node sending angles, one found and bound. */
static ang_view_t linked(void)
{
    ang_view_t v;
    memset(&v, 0, sizeof v);
    v.link = ANG_LINK_UP;
    v.scan_done = true;
    v.found_n = 1u;
    snprintf(v.found[0].addr, sizeof v.found[0].addr, "A0:B1:C2:7F:3A:10 R");
    snprintf(v.found[0].name, sizeof v.found[0].name, "rcbench-ang-3A10");
    v.found[0].rssi = -52;
    snprintf(v.bound_addr, sizeof v.bound_addr, "%s", v.found[0].addr);
    snprintf(v.bound_name, sizeof v.bound_name, "%s", v.found[0].name);
    v.info_role = RCNODE_ROLE_ANGLE;
    v.info_proto = RCNODE_PROTO;
    v.info_board = RCNODE_BOARD_WS185;
    v.fresh = true;
    v.ang_x = 1234;
    v.ang_y = -50;
    v.qx = 9812u;
    v.qy = 10000u;
    v.flags = RCNODE_ANF_NO_YAW;
    return v;
}

static void value(const ui_setlist_custom_t *r, char *out, size_t n)
{
    out[0] = '\0';
    r->value_text(out, n);
}

TEST_CASE(the_entry_shows_its_rows_under_on)
{
    fresh_hub();
    wireless_pane_set_ang(NULL);
    wl_row_t rows[WL_ENTRY_ROWS_MAX];
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_ANG, rows, WL_ENTRY_ROWS_MAX), 1);
    CHECK_EQ(rows[0].id, SET_ANODE_EN);
    CHECK(rows[0].custom == NULL);
    CHECK(!settings_get_bool(SET_ANODE_EN));
    settings_set(SET_ANODE_EN, 1.0f);
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_ANG, rows, WL_ENTRY_ROWS_MAX), 18);
    CHECK(rows[1].custom == &wireless_ang_scan_row);
    CHECK(rows[2].custom == &wireless_ang_bind_row);
    CHECK(rows[3].custom == &wireless_ang_name_row);
    CHECK(rows[4].custom == &wireless_ang_role_row);
    CHECK(rows[5].custom == &wireless_ang_x_row);
    CHECK(rows[6].custom == &wireless_ang_y_row);
    CHECK(rows[7].custom == &wireless_ang_bat_row);
    CHECK(rows[8].custom == &wireless_ang_cal_row);
    CHECK(rows[9].custom == &wireless_ang_warm_row);
    CHECK(rows[10].custom == &wireless_ang_zero_row);
    CHECK(rows[11].custom == &wireless_ang_unzero_row);
    /* ANGLE SOURCE NODE's settings under the live rows. */
    CHECK(rows[12].custom == NULL && rows[12].id == SET_NOD_AXIS);
    CHECK(rows[13].custom == NULL && rows[13].id == SET_NOD_SIGN);
    CHECK(rows[14].custom == &settings_head_advanced);
    CHECK(rows[15].custom == NULL && rows[15].id == SET_NOD_FILTER);
    CHECK(rows[16].custom == NULL && rows[16].id == SET_NOD_SETTLE);
    CHECK(rows[17].custom == NULL && rows[17].id == SET_NOD_PREC);
    CHECK(wireless_ang_x_row.live && wireless_ang_y_row.live);
    CHECK(wireless_ang_warm_row.live);
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_ANG, NULL, 0), 18);
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_ANG, rows, 2), 18);
    CHECK_EQ(wireless_pane_entry_of(SET_ANODE_EN), WL_ENTRY_ANG);
    char name[32];
    CHECK_STR_EQ(wireless_pane_name(WL_ENTRY_ANG, name, sizeof name),
                 TR(ANODE_ENTRY));
    /* The settings: the keys of the switch and of the bind. */
    CHECK_STR_EQ(settings_def(SET_ANODE_EN)->key, "nod_en");
    CHECK_EQ(settings_def(SET_ANODE_EN)->cat, SET_CAT_WIRELESS);
    CHECK_STR_EQ(settings_text_key(SET_TEXT_ANODE_ADDR), "nod_ble");
    CHECK_STR_EQ(settings_text_key(SET_TEXT_ANODE_NAME), "nod_name");
    CHECK_STR_EQ(settings_text(SET_TEXT_ANODE_ADDR), "");
    CHECK_STR_EQ(settings_text(SET_TEXT_ANODE_NAME), "");
    /* Opened from its tile, on its entry. */
    open_wireless(SET_ANODE_EN);
    CHECK_EQ(settings_screen_category(), SET_CAT_WIRELESS);
    CHECK_EQ(wireless_pane_selected(), WL_ENTRY_ANG);
    CHECK_EQ(settings_screen_rows(SET_CAT_WIRELESS), 18);
}

TEST_CASE(a_scan_while_armed_is_refused_with_a_band_text)
{
    fresh_hub();
    settings_set(SET_ANODE_EN, 1.0f);
    ang_cmd_t c;
    while (wireless_pane_take_ang(&c)) { }
    set_armed(true);
    wireless_ang_scan_row.tap();
    CHECK_EQ(ui_router_current(), SCREEN_WL_SEARCH);
    CHECK(!wireless_pane_take_ang(&c));
    CHECK_STR_EQ(ui_router_alert(), TR(BNODE_SCAN_ARMED));
    set_armed(false);
    ui_router_goto(SCREEN_SETUP);
    wireless_ang_scan_row.tap();
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, ANG_CMD_SCAN);
    CHECK(!wireless_pane_take_ang(&c));
    /* SEARCH binds by its row and unbinds. */
    const ang_view_t v = linked();
    wireless_pane_set_ang(&v);
    CHECK_EQ(wl_search_device()->kind, TX_ANODE_ENTRY);
    wls_view_t s;
    wl_search_view(&s);
    CHECK_EQ(s.found_n, 1u);
    CHECK_STR_EQ(s.word, TR(ANODE_ST_UP));
    wl_search_device()->bind(0u);
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, ANG_CMD_BIND);
    CHECK_EQ(c.arg, 0u);
    wl_search_device()->unbind();
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, ANG_CMD_UNBIND);
    wireless_pane_set_ang(NULL);
}

TEST_CASE(the_angle_rows_read_the_angle_and_q_or_steep)
{
    fresh_hub();
    char val[48];
    ang_view_t v = linked();
    wireless_pane_set_ang(&v);
    value(&wireless_ang_x_row, val, sizeof val);
    CHECK_STR_EQ(val, "+12.34° q 0.98g");
    value(&wireless_ang_y_row, val, sizeof val);
    CHECK_STR_EQ(val, "-0.50° q 1.00g");
    v.ang_x = -17999;
    v.qx = 5000u;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_x_row, val, sizeof val);
    CHECK_STR_EQ(val, "-179.99° q 0.50g");
    /* The node's steep flag: no angle, the q that says why. */
    v.qx = 4210u;
    v.flags |= RCNODE_ANF_STEEP_X;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_x_row, val, sizeof val);
    CHECK_STR_EQ(val, "q 0.42g STEEP");
    value(&wireless_ang_y_row, val, sizeof val);
    CHECK_STR_EQ(val, "-0.50° q 1.00g");
    /* No frame of the last 300ms: no reading. */
    v.fresh = false;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_x_row, val, sizeof val);
    CHECK_STR_EQ(val, "--");
    value(&wireless_ang_cal_row, val, sizeof val);
    CHECK_STR_EQ(val, "--");
    CHECK(wireless_ang_x_row.tap == NULL);
    /* Every value fits its 18 cells in both languages. */
    v = linked();
    v.ang_x = -17999;
    v.qx = 4210u;
    v.flags |= RCNODE_ANF_STEEP_X | RCNODE_ANF_UNCAL;
    wireless_pane_set_ang(&v);
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        const ui_setlist_custom_t *rows[] = {
            &wireless_ang_x_row, &wireless_ang_y_row, &wireless_ang_cal_row,
            &wireless_ang_bat_row,
        };
        for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
            value(rows[i], val, sizeof val);
            CHECK(gfx_text_cells(val) <= 18);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    wireless_pane_set_ang(NULL);
}

TEST_CASE(calibration_and_battery_read_the_node)
{
    fresh_hub();
    char val[48];
    ang_view_t v = linked();
    wireless_pane_set_ang(&v);
    value(&wireless_ang_cal_row, val, sizeof val);
    CHECK_STR_EQ(val, TR(ANODE_CAL_YES));
    v.flags |= RCNODE_ANF_UNCAL;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_cal_row, val, sizeof val);
    CHECK_STR_EQ(val, TR(ANODE_CAL_NO));
    value(&wireless_ang_bat_row, val, sizeof val);
    CHECK_STR_EQ(val, "--");
    v.bat_known = true;
    v.bat_mv = 3912u;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_bat_row, val, sizeof val);
    CHECK_STR_EQ(val, "3.91V");
    v.bat_mv = 3405u;
    v.bat_flags = RCNODE_ST_BAT_LOW;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_bat_row, val, sizeof val);
    CHECK_STR_EQ(val, "3.40V LOW");
    v.bat_flags = RCNODE_ST_BAT_NONE;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_bat_row, val, sizeof val);
    CHECK_STR_EQ(val, TR(BNODE_BAT_NONE));
    CHECK(wireless_ang_bat_row.tap == NULL);
    wireless_pane_set_ang(NULL);
}

TEST_CASE(zero_wants_an_angle_and_clear_zero_a_zero)
{
    fresh_hub();
    ang_cmd_t c;
    while (wireless_pane_take_ang(&c)) { }
    ang_view_t v = linked();
    v.fresh = false;
    wireless_pane_set_ang(&v);
    CHECK_STR_EQ(wireless_ang_zero_row.locked(), TR(ANODE_LOCK_NO_ANGLE));
    CHECK_STR_EQ(wireless_ang_unzero_row.locked(), TR(IMU_LOCK_NO_ZERO));
    v.fresh = true;
    wireless_pane_set_ang(&v);
    CHECK(wireless_ang_zero_row.locked() == NULL);
    wireless_ang_zero_row.tap();
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, ANG_CMD_ZERO);
    v.zeroed = true;
    wireless_pane_set_ang(&v);
    CHECK(wireless_ang_unzero_row.locked() == NULL);
    wireless_ang_unzero_row.tap();
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, ANG_CMD_UNZERO);
    CHECK(!wireless_pane_take_ang(&c));
    wireless_pane_set_ang(NULL);
}

TEST_CASE(a_warming_node_shows_its_rate_and_locks_zero)
{
    fresh_hub();
    ang_cmd_t c;
    while (wireless_pane_take_ang(&c)) { }
    char val[48];
    ang_view_t v = linked();
    v.fresh = false;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_warm_row, val, sizeof val);
    CHECK_STR_EQ(val, "--");
    CHECK(!wireless_ang_warming());
    v.fresh = true;
    v.flags |= RCNODE_ANF_WARMING;
    wireless_pane_set_ang(&v);
    CHECK(wireless_ang_warming());
    value(&wireless_ang_warm_row, val, sizeof val);
    CHECK_STR_EQ(val, TR(ANODE_WARM_WAIT));
    v.warm = 4;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_warm_row, val, sizeof val);
    CHECK_STR_EQ(val, "WAIT +0.4°C/min");
    v.warm = -12;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_warm_row, val, sizeof val);
    CHECK_STR_EQ(val, "WAIT -1.2°C/min");
    CHECK_STR_EQ(wireless_ang_zero_row.locked(), TR(ANODE_LOCK_WARMING));
    CHECK(!wireless_ang_zero());
    CHECK(!wireless_pane_take_ang(&c));
    v.flags &= (uint16_t)~RCNODE_ANF_WARMING;
    v.warm = 1;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_warm_row, val, sizeof val);
    CHECK_STR_EQ(val, TR(ANODE_WARM_DONE));
    CHECK(wireless_ang_zero_row.locked() == NULL);
    CHECK(wireless_ang_zero());
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, ANG_CMD_ZERO);
    wireless_pane_set_ang(NULL);
}

TEST_CASE(every_state_word_fits_25_cells_in_its_colour)
{
    fresh_hub();
    static const struct {
        uint8_t link;
        int ink;
    } k[] = {
        { ANG_LINK_OFF, UI_C_TEXT_DIM },      { ANG_LINK_STARTING, UI_C_TEXT_DIM },
        { ANG_LINK_NO_BT, UI_C_WARN },        { ANG_LINK_C6_FAILED, UI_C_WARN },
        { ANG_LINK_NONE, UI_C_TEXT_DIM },     { ANG_LINK_SCANNING, UI_C_TEXT_DIM },
        { ANG_LINK_CONNECTING, UI_C_TEXT_DIM },
        { ANG_LINK_NOT_NODE, UI_C_WARN },     { ANG_LINK_WAITING, UI_C_TEXT_DIM },
        { ANG_LINK_WRONG, UI_C_WARN },        { ANG_LINK_BOARD, UI_C_WARN },
        { ANG_LINK_QUIET, UI_C_WARN },        { ANG_LINK_UP, UI_C_OK },
    };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
            ang_view_t v;
            memset(&v, 0, sizeof v);
            v.link = k[i].link;
            v.info_role = 255u;
            v.info_proto = 255u;
            v.info_board = 255u;
            char buf[64];
            gfx_color_t ink = 0;
            const char *w = wireless_pane_ang_word(&v, buf, sizeof buf, &ink);
            CHECK(w[0] != '\0');
            if (gfx_text_cells(w) > 25) {
                T_FAIL("link %u in language %d: \"%s\" is %d cells",
                       (unsigned)k[i].link, lang, w, gfx_text_cells(w));
            }
            CHECK_EQ(ink, ui_theme_color(k[i].ink));
        }
    }
    ui_text_set_language(UI_LANG_EN);
    ang_view_t v = linked();
    wireless_pane_set_ang(&v);
    char buf[32];
    gfx_color_t ink = 0;
    CHECK_STR_EQ(wireless_pane_state(WL_ENTRY_ANG, buf, sizeof buf, &ink),
                 TR(OFF));
    settings_set(SET_ANODE_EN, 1.0f);
    CHECK_STR_EQ(wireless_pane_state(WL_ENTRY_ANG, buf, sizeof buf, &ink),
                 TR(ANODE_ST_UP));
    CHECK_EQ(ink, UI_OK);
    v.link = ANG_LINK_BOARD;
    v.info_board = RCNODE_BOARD_C6_ZERO;
    wireless_pane_set_ang(&v);
    CHECK_STR_EQ(wireless_pane_state(WL_ENTRY_ANG, buf, sizeof buf, &ink),
                 "BOARD 1: NO ANGLE NODE");
    CHECK_STR_EQ(wireless_pane_ang_word(&v, NULL, 0, NULL), "");
    CHECK_STR_EQ(wireless_ang_state(buf, sizeof buf, NULL), "");
    wireless_pane_set_ang(NULL);
}

TEST_CASE(a_refusal_shows_on_the_band_and_reset_keeps_the_bind)
{
    fresh_hub();
    wireless_pane_set_ang(NULL);
    ang_view_t v = linked();
    v.have_cfg = true;
    wireless_pane_set_ang(&v);
    v.cfg_req_no = 1u;
    v.cfg_req_why = NCL_REQ_UNKNOWN;
    wireless_pane_set_ang(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(BNODE_CFG_NONE));
    v.scan_armed = 1u;
    wireless_pane_set_ang(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(BNODE_SCAN_ARMED));
    wireless_pane_set_ang(NULL);
    settings_set(SET_ANODE_EN, 1.0f);
    settings_set_text(SET_TEXT_ANODE_ADDR, "A0:B1:C2:7F:3A:10 R");
    wireless_pane_reset(WL_ENTRY_ANG);
    CHECK(!settings_get_bool(SET_ANODE_EN));
    CHECK_STR_EQ(settings_text(SET_TEXT_ANODE_ADDR), "A0:B1:C2:7F:3A:10 R");
}

/* A node built before ZERO refuses it: the band says the zero is the
 * panel's alone, once for each refusal. */
TEST_CASE(a_zero_the_node_refuses_shows_on_the_band)
{
    fresh_hub();
    wireless_pane_set_ang(NULL);
    ang_view_t v = linked();
    v.zeroed = true;
    wireless_pane_set_ang(&v);
    ui_router_set_alert(NULL);
    v.zero_none = true;
    v.zero_refused = 1u;
    wireless_pane_set_ang(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(ANODE_ZERO_OLD));
    ui_router_set_alert(NULL);
    wireless_pane_set_ang(&v);          /* the same view: no new notice */
    const char *none = ui_router_alert();
    CHECK(none == NULL || none[0] == '\0');
    v.zero_refused = 2u;
    wireless_pane_set_ang(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(ANODE_ZERO_OLD));
    char val[48];
    value(&wireless_ang_zero_row, val, sizeof val);
    CHECK_STR_EQ(val, TR(ANODE_ZERO_PANEL));
    v.zero_none = false;
    wireless_pane_set_ang(&v);
    value(&wireless_ang_zero_row, val, sizeof val);
    CHECK_STR_EQ(val, "");
    wireless_pane_set_ang(NULL);
}

/* ANGLE SOURCE NODE's settings: their keys, ranges and defaults (0.5s
 * settling, as the node's accelerometer has no fusion creep), the axes X
 * and Y alone, the entry owning them, RESET taking them back; and ANGLE
 * SOURCE's third option, NODE. */
TEST_CASE(the_node_source_settings_and_their_defaults)
{
    fresh_hub();
    CHECK_STR_EQ(settings_def(SET_NOD_AXIS)->key, "nod_axis");
    CHECK_STR_EQ(settings_def(SET_NOD_SIGN)->key, "nod_sign");
    CHECK_STR_EQ(settings_def(SET_NOD_FILTER)->key, "nod_filter");
    CHECK_STR_EQ(settings_def(SET_NOD_SETTLE)->key, "nod_settle_s");
    CHECK_STR_EQ(settings_def(SET_NOD_PREC)->key, "nod_prec");
    CHECK_EQ(settings_def(SET_NOD_AXIS)->option_count, 2u);
    CHECK_EQ(settings_def(SET_NOD_SIGN)->option_count, 2u);
    CHECK_EQ(settings_def(SET_ANGLE_SOURCE)->option_count, 3u);
    CHECK_EQ(settings_get_int(SET_NOD_AXIS), 0);
    CHECK_EQ(settings_get_int(SET_NOD_SIGN), 0);
    CHECK_EQ(settings_get_int(SET_NOD_FILTER), 1);
    CHECK(fabsf(settings_get(SET_NOD_SETTLE) - 0.5f) < 1e-6f);
    CHECK(fabsf(settings_get(SET_NOD_PREC) - 0.1f) < 1e-6f);
    CHECK(fabsf(settings_def(SET_NOD_SETTLE)->max - 10.0f) < 1e-6f);
    CHECK(fabsf(settings_def(SET_NOD_PREC)->min - 0.05f) < 1e-6f);
    CHECK_EQ((int)settings_def(SET_NOD_FILTER)->max, 50);
    static const setting_id_t k_ids[] = { SET_NOD_AXIS, SET_NOD_SIGN,
                                          SET_NOD_FILTER, SET_NOD_SETTLE,
                                          SET_NOD_PREC };
    for (size_t i = 0; i < sizeof k_ids / sizeof k_ids[0]; ++i) {
        CHECK_EQ(wireless_pane_entry_of(k_ids[i]), WL_ENTRY_ANG);
        CHECK_EQ(settings_def(k_ids[i])->cat, SET_CAT_WIRELESS);
    }
    /* Off, the entry shows ON alone. */
    settings_set(SET_ANODE_EN, 0.0f);
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_ANG, NULL, 0), 1);
    settings_set(SET_NOD_AXIS, 1.0f);
    settings_set(SET_NOD_SETTLE, 2.0f);
    wireless_pane_reset(WL_ENTRY_ANG);
    CHECK_EQ(settings_get_int(SET_NOD_AXIS), 0);
    CHECK(fabsf(settings_get(SET_NOD_SETTLE) - 0.5f) < 1e-6f);
}

/* The SERVO screens' ZERO for ANGLE SOURCE NODE: asked as the entry's ZERO
 * row asks it, with a current angle only; the view the screens read is the
 * one handed in. */
TEST_CASE(the_servo_screens_zero_goes_as_the_entrys)
{
    fresh_hub();
    ang_cmd_t c;
    while (wireless_pane_take_ang(&c)) { }
    ang_view_t v = linked();
    v.fresh = false;
    wireless_pane_set_ang(&v);
    CHECK(!wireless_ang_zero());
    CHECK(!wireless_pane_take_ang(&c));
    v.fresh = true;
    v.zeroed = true;
    wireless_pane_set_ang(&v);
    CHECK(wireless_ang_view()->zeroed);
    CHECK_EQ(wireless_ang_view()->ang_x, 1234);
    CHECK(wireless_ang_zero());
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, ANG_CMD_ZERO);
    CHECK(!wireless_pane_take_ang(&c));
    wireless_pane_set_ang(NULL);
    CHECK(!wireless_ang_view()->fresh);
}

int main(void)
{
    RUN(the_entry_shows_its_rows_under_on);
    RUN(a_scan_while_armed_is_refused_with_a_band_text);
    RUN(the_angle_rows_read_the_angle_and_q_or_steep);
    RUN(calibration_and_battery_read_the_node);
    RUN(zero_wants_an_angle_and_clear_zero_a_zero);
    RUN(a_warming_node_shows_its_rate_and_locks_zero);
    RUN(every_state_word_fits_25_cells_in_its_colour);
    RUN(a_refusal_shows_on_the_band_and_reset_keeps_the_bind);
    RUN(a_zero_the_node_refuses_shows_on_the_band);
    RUN(the_node_source_settings_and_their_defaults);
    RUN(the_servo_screens_zero_goes_as_the_entrys);
    return test_summary("wireless_ang");
}
