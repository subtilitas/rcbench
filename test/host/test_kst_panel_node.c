/*
 * CONNECT of the KST programmer on a servo node port (kst_panel_edit.c,
 * kst_panel_warn.c): refused with the port's reason and nothing sent; the
 * ask page before a session at another voltage switches the node's other
 * ports off, whose hold connects and whose CANCEL sends nothing; and a
 * CONNECT with no other port on that goes at once.  The session's link is
 * kst_rig.h's: the overlay does not see which IOmcu answers.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_panel_rig.h"

#include "port_ref.h"
#include "prog5v_box.h"
#include "prog_node.h"
#include "prog_registry.h"
#include "rio_prog.h"
#include "srvn_screen.h"
#include "ui_board.h"

/** @brief The node's view, handed in whole by node_view(). */
static srv_view_t g_v;

/** @brief The target on node port S3, a fresh frame from a board 4 node
 *         with ports @p on on and its rail at @p set_mv; the node half
 *         judging @p why. */
static void on_node(uint16_t on, uint16_t set_mv, uint8_t why)
{
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set(SET_SERVO_TARGET, (float)(PORT_REF_TARGET_NODE_FIRST + 2));
    memset(&g_v, 0, sizeof(g_v));
    g_v.fresh = true;
    g_v.f.board = 4u;
    g_v.f.port_on = on;
    g_v.pw_fresh = true;
    g_v.pw.set_mv = set_mv;
    srvn_screen_set_view(&g_v, 0u);
    prog_node_set(why, false);
}

/** @brief Any line of the open page contains @p s. */
static bool page_has(const char *s)
{
    for (int i = 0; kst_panel_warning_line(i) != NULL; ++i) {
        if (strstr(kst_panel_warning_line(i), s) != NULL) {
            return true;
        }
    }
    return false;
}

/* A reason refuses CONNECT: no ENTER, the port stays in PWM. */
TEST_CASE(connect_on_a_refused_node_port_sends_nothing)
{
    fresh();
    on_node(0u, 5000u, RIO_PROG_NODE_ARMED);
    link_up();
    CHECK(strstr(kst_panel_head_line(0), "NODE S3") != NULL);
    hold_connect();
    rig_frames(300u);
    CHECK_EQ(g_rig.starts, 0u);
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
}

/* Other node ports on at another set point: the page asks, CANCEL sends
 * nothing, the hold connects. */
TEST_CASE(the_ask_page_holds_connect_back_until_its_hold)
{
    fresh();
    on_node(0x0003u, 6000u, RIO_PROG_OK);
    link_up();
    hold_connect();
    rig_frames(100u);
    CHECK_EQ(g_rig.starts, 0u);
    CHECK(kst_panel_warning_line(0) != NULL);
    char line[96];
    CHECK(prog_node_ask("KST", kst_prog_supply_mv(M), line, sizeof(line),
                        NULL));
    CHECK(page_has(line));
    CHECK(page_has("6.00V"));
    /* The hold. */
    hold(2.5f);
    rig_frames(50u);
    CHECK_EQ(g_rig.starts, 1u);
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
}

/* The set point not read: the page says so; a reason that comes up while
 * it is open refuses at its hold. */
TEST_CASE(the_ask_page_without_a_set_point_and_a_late_reason)
{
    fresh();
    on_node(0x0100u, 0u, RIO_PROG_OK);
    g_v.pw_fresh = false;
    srvn_screen_set_view(&g_v, 0u);
    link_up();
    hold_connect();
    CHECK(page_has(TR(PNP_ASK_UNSET)));
    prog_node_set(RIO_PROG_STOPPED, false);
    hold(2.5f);
    rig_frames(100u);
    CHECK_EQ(g_rig.starts, 0u);
}

/* No other port on: CONNECT goes at once, no page. */
TEST_CASE(connect_with_no_other_port_on_goes_at_once)
{
    fresh();
    on_node(0x0004u, 6000u, RIO_PROG_OK);
    link_up();
    hold_connect();
    CHECK(kst_panel_warning_line(0) == NULL);
    rig_frames(50u);
    CHECK_EQ(g_rig.starts, 1u);
}

/* The rbmod carrier's input low refuses a local target's CONNECT only:
 * a node port runs from the node's rail, and its CONNECT goes. */
TEST_CASE(a_low_carrier_input_does_not_refuse_a_node_port)
{
    fresh();
    prog5v_box_reset();
    prog5v_box_publish(2u, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_publish_input(5100u);
    CHECK(prog5v_box_input_why() != NULL);
    settings_set(SET_SERVO_TARGET, 1.0f);
    CHECK(prog_node_input_why() != NULL);
    on_node(0x0004u, 6000u, RIO_PROG_OK);
    CHECK(prog_node_input_why() == NULL);
    link_up();
    hold_connect();
    rig_frames(50u);
    CHECK_EQ(g_rig.starts, 1u);
    prog5v_box_reset();
}

/* A node port takes the node rail's limits, not the panel's SUPPLY
 * screen's: a SUPPLY cap of 4.9V 0.8A under the programmer's 5.0V 1.0A
 * refuses no CONNECT on S3, and the ENTER goes. */
TEST_CASE(a_node_port_is_not_held_to_the_panels_supply_limits)
{
    fresh_screen();
    settings_set(SET_SUPPLY_V_MAX, 4.9f);
    settings_set(SET_SUPPLY_I_MAX, 0.8f);
    supply_screen_settings_loaded();
    g_rig.rail = true;
    link_up();
    program_open();
    on_node(0x0004u, 5000u, RIO_PROG_OK);
    press_port();
    settle();
    CHECK(msg() != KST_PROG_MSG_SUPPLY_CAPS);
    CHECK(g_rig.starts >= 1u);
    CHECK(kst_prog_state(M) != KST_PROG_PWM);
    settings_set(SET_SUPPLY_V_MAX, 21.0f);
    settings_set(SET_SUPPLY_I_MAX, 5.0f);
    supply_screen_settings_loaded();
}

/* A session on a node port leaves the panel's SUPPLY screen alone: no
 * programming port reads held there while the model holds S3. */
TEST_CASE(a_node_session_does_not_hold_the_panels_supply)
{
    fresh_screen();
    g_rig.rail = true;
    link_up();
    program_open();
    on_node(0x0004u, 5000u, RIO_PROG_OK);
    press_port();
    settle();
    CHECK(kst_prog_holds_port(M));
    CHECK(!supply_screen_port_held());
}

/* On the rbmod carrier, whose own ports run from a fixed PROG 5V, a node
 * port's session takes the voltage set: the session names it for the
 * READY card's NODE RAIL row, and the local target names the fixed 5V. */
TEST_CASE(a_node_port_on_a_fixed_5v_panel_takes_the_voltage_set)
{
    fresh_screen();
    g_rig.rail = true;
    link_up();
    program_open();
    ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
    CHECK(ui_board_prog_5v_pin() >= 0);
    on_node(0u, 5000u, RIO_PROG_OK);
    CHECK_EQ(prog_node_fixed_5v(), -1);
    prog_session_t ses;
    kst_panel_session(&ses);
    CHECK(ses.supply != (uint8_t)PROG_SES_5V);
    CHECK(ses.mv != 0u);
    CHECK_EQ(ses.mv, (unsigned)kst_prog_supply_mv(M));
    settings_set(SET_SERVO_TARGET, 1.0f);
    kst_panel_session(&ses);
    CHECK_EQ(ses.supply, (uint8_t)PROG_SES_5V);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

/* SERVO left while a CONNECT is on its way, in its entry or in the read
 * after it: aborted and the port let go, on a node port and on a local one
 * without a switched supply; the return names a local one, whose supply is
 * the panel's to switch off.  A session open for longer stays. */
TEST_CASE(servo_left_lets_a_connects_port_go_and_names_a_local_one)
{
    for (int k = 0; k < 6; ++k) {
        const bool node = (k & 1) != 0;
        static const kst_prog_state_t k_st[] = {
            KST_PROG_ENTERING, KST_PROG_WORKING, KST_PROG_PROGRAMMING,
        };
        const kst_prog_state_t st = k_st[k / 2];
        fresh();
        settings_set(SET_SERVO_TARGET, 1.0f);
        if (node) {
            on_node(0u, 5000u, RIO_PROG_OK);
        }
        link_up();
        CHECK(!kst_panel_servo_left());
        hold_connect();
        for (unsigned n = 0; n < 20000u && kst_prog_state(M) != st; ++n) {
            rig_frame();
        }
        CHECK_EQ(kst_prog_state(M), st);
        const bool open = st == KST_PROG_PROGRAMMING;
        CHECK_EQ(kst_panel_servo_left(), !node && !open);
        rig_frames(5000u);
        CHECK_EQ(kst_prog_state(M), open ? KST_PROG_PROGRAMMING
                                         : KST_PROG_PWM);
        CHECK_EQ(kst_port_state(&g_rig.port), open ? LINK_KST_PROGRAMMING
                                                   : LINK_KST_PWM);
        CHECK(!kst_panel_servo_left());
        if (open) {
            /* READ ALL in the open session is no CONNECT. */
            CHECK_EQ(kst_prog_read(M), KST_PROG_MSG_NONE);
            CHECK(!kst_panel_servo_left());
        }
    }
}

/* A stopped supply cycle names the supply that was cycled. */
TEST_CASE(a_stopped_cycle_names_its_supply)
{
    char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
    const kst_prog_msg_t m = { .id = KST_PROG_MSG_CYCLE_CUT };

    fresh();
    settings_set(SET_SERVO_TARGET, 1.0f);
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK_STR_EQ(t[0], TR(KP_M_CYCLE_CUT));
    ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK_STR_EQ(t[0], TR(KP_M_CYCLE_CUT_5V));
    on_node(0u, 5000u, RIO_PROG_OK);
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK_STR_EQ(t[0], TR(KP_M_CYCLE_CUT_NODE));
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

int main(void)
{
    RUN(connect_on_a_refused_node_port_sends_nothing);
    RUN(the_ask_page_holds_connect_back_until_its_hold);
    RUN(the_ask_page_without_a_set_point_and_a_late_reason);
    RUN(connect_with_no_other_port_on_goes_at_once);
    RUN(a_low_carrier_input_does_not_refuse_a_node_port);
    RUN(a_node_port_is_not_held_to_the_panels_supply_limits);
    RUN(a_node_session_does_not_hold_the_panels_supply);
    RUN(a_node_port_on_a_fixed_5v_panel_takes_the_voltage_set);
    RUN(servo_left_lets_a_connects_port_go_and_names_a_local_one);
    RUN(a_stopped_cycle_names_its_supply);
    return test_summary("kst_panel_node");
}
