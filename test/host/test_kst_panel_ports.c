/**
 * @file
 * @brief The KST and Chaservo programmer on a programming port other than the
 *         first (protocol 4.26): the session runs on the port SERVO TESTER
 *         names, the IOmcu hands it that port's pin, and SERVO > PROGRAM's row
 *         names the port and its pin and goes PORT IN USE while the HITEC page
 *         holds it.
 *
 * Under test: PORT 3 of a 4-port build entered, programmed on port 2 with
 * its GP14 and left; the same port without a pin refused; the row's
 * detail and its PORT IN USE, and its own session holding the port
 * keeping it live.  On the rbmod carrier at 4.36: the PORT row's label
 * opens J1-1 to J1-4, an entry taken sets SERVO TESTER, the row
 * names the port at its fixed 5V, and the list stays shut while the bench
 * is ARMED.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_panel_rig.h"
#include "band_rig.h"

#include "prog5v_box.h"
#include "prog_choice.h"
#include "prog_registry.h"
#include "ui_board.h"
#include "rbmod_told.h"
#include "link_pages_identity.h"
#include "link_pages_prog.h"
#include "../../shared/ui/supply/prog_choice_test.h"

static const char *status(int i)
{
    const char *t = kst_panel_status_line(i);

    return t != NULL ? t : "";
}

/* A 4-port build, port 2 (PORT 3) on @p pin, 0 for none; the tester on
 * PORT 3; the link up. */
static void on_port_3(uint8_t pin)
{
    fresh();
    g_rig.ports = 4u;
    g_rig.pin_of[2] = pin;
    rig_port_fresh();
    g_rig.target = 3u;
    link_up();
    settle();
}

/* The shipped KST row's index; @p n rows. */
static size_t kst_row(const prog_reg_row_t *rows, size_t n)
{
    size_t i = 0;
    while (i < n && rows[i].page_set != &kst_panel_pages) {
        ++i;
    }
    return i;
}

TEST_CASE(a_session_runs_on_the_port_the_tester_drives)
{
    char want[KST_PANEL_LINE];

    on_port_3(14u);
    snprintf(want, sizeof(want), TR(KP_STATE_PWM_AS_IS),
             "GPIO 14 PROG PORT 3");
    CHECK_STR_EQ(status(0), want);
    press_port();
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    CHECK_EQ(kst_prog_port(M), 2u);
    CHECK_EQ(g_rig.taken_port, 2u);
    CHECK_EQ(g_rig.taken_pin, 14u);
    kst_link_readout_t rd;
    kst_link_readout(&g_rig.link, &rd);
    CHECK_EQ(rd.port_no, 2u);
    snprintf(want, sizeof(want), TR(KP_STATE_PROGRAMMING),
             "GPIO 14 PROG PORT 3");
    CHECK_STR_EQ(status(0), want);
    CHECK_EQ(prog_ps_pin(&kst_panel_pages), 14u);
}

TEST_CASE(a_port_without_a_pin_is_refused)
{
    band_live();
    on_port_3(0u);
    press_port();
    CHECK_STR_EQ(band(), TR(KP_R_NO_PIN));
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
}

TEST_CASE(the_program_row_names_the_port_and_its_use)
{
    size_t n = 0;
    char out[48];
    const uint16_t caps = LINK_CAP_SERVO_PWM;

    on_port_3(14u);
    const prog_reg_row_t *rows = prog_registry(&n);
    const size_t at = kst_row(rows, n);
    CHECK(at < n);
    ui_text_set_language(UI_LANG_EN);
    prog_registry_set_ports(2u, 0u);
    CHECK(!prog_reg_detail(rows, n, at, caps, out, sizeof(out)));
    CHECK_STR_EQ(out, "GPIO 14 PROG PORT 3");
    /* A console Hitec session on port 2. */
    prog_registry_set_ports(2u, 0x4u);
    CHECK_EQ(prog_reg_state(rows, n, at, caps), PROG_ROW_PORT_BUSY);
    /* On another port it does not matter. */
    prog_registry_set_ports(2u, 0x2u);
    CHECK_EQ(prog_reg_state(rows, n, at, caps), PROG_ROW_LIVE);
    /* The session's own hold keeps the row live. */
    press_port();
    settle();
    CHECK(kst_panel_holds_port());
    prog_registry_set_ports(2u, 0x4u);
    CHECK_EQ(prog_reg_state(rows, n, at, caps), PROG_ROW_LIVE);
    prog_registry_set_ports(PROG_REG_NO_PORT, 0u);
}

/* The PORT row's label, left of its CONNECT button. */
static void tap_port_label(void)
{
    const gfx_rect_t v = val(PG_SERVO, 0, 0);
    ev(AREA.x + 12, cy(v), TOUCH_EVENT_DOWN, 1);
    ev(AREA.x + 12, cy(v), TOUCH_EVENT_UP, 1);
    show();
}

TEST_CASE(on_the_carrier_the_port_row_chooses_the_port)
{
    on_port_3(14u);
    g_rig.target = 0u;
    ui_board_set(OUTBIND_BOARD_RBMOD);
    rbmod_told();
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    settle();
    CHECK_STR_EQ(kst_panel_label(PG_SERVO, 0, 0), TR(HP_PORT_NONE));
    /* ARMED: the list does not open. */
    servo_screen_set_bench_armed(true);
    tap_port_label();
    CHECK_EQ(kst_panel_editor(), 0);
    servo_screen_set_bench_armed(false);
    /* The list: J1-1 to J1-4, the entry taken is SERVO TESTER. */
    tap_port_label();
    CHECK_EQ(kst_panel_editor(), 2);
    tap(kst_panel_choice_rect(1));
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 3);    /* GPIO 14 */
    /* Open again: J1-2 is marked as chosen when drawn. */
    tap_port_label();
    CHECK_EQ(kst_panel_editor(), 2);
    tap(kst_panel_choice_rect(3));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);    /* J1-4, GPIO 0 */
    /* The tester on J1-3: the head names it, at its fixed 5V. */
    settings_set(SET_SERVO_TARGET, 2.0f);
    g_rig.target = 2u;
    g_rig.pin_of[1] = 14u;
    settle();
    CHECK_STR_EQ(kst_panel_label(PG_SERVO, 0, 0), "J1-3 PROG PORT");
    CHECK_STR_EQ(kst_panel_head_line(1), TR(HP_SUPPLY_5V_FIXED));
    /* The version moves under the open list: it closes, and a finger on an
     * entry chooses nothing. */
    tap_port_label();
    CHECK_EQ(kst_panel_editor(), 2);
    const gfx_rect_t e = kst_panel_choice_rect(3);
    ev(cx(e), cy(e), TOUCH_EVENT_DOWN, 1);
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V1);
    rbmod_told();
    kst_panel_tick(0.025f);
    CHECK_EQ(kst_panel_editor(), 0);
    ev(cx(e), cy(e), TOUCH_EVENT_UP, 1);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
    prog_choice_reset();
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
}

int main(void)
{
    RUN(a_session_runs_on_the_port_the_tester_drives);
    RUN(a_port_without_a_pin_is_refused);
    RUN(the_program_row_names_the_port_and_its_use);
    RUN(on_the_carrier_the_port_row_chooses_the_port);
    return test_summary("kst_panel_ports");
}
