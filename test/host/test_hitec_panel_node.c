/**
 * @file
 * @brief CONNECT of the HITEC programmer on a servo node port
 *         (hitec_panel_edit.c, hitec_panel_page.c, hitec_panel_text.c): the
 *         PORT row names the node port or the reason CONNECT is refused there,
 *         a refused CONNECT opens nothing, and the ask page before a session at
 *         another voltage switches the node's other ports off holds the OPEN
 *         back until its hold.
 *
 * The session's link is hitec_prog_rig.h's: the overlay does not see which
 * IOmcu answers.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_panel_rig.h"

#include "link_pages_board.h"
#include "link_pages_hitec.h"
#include "link_pages_status.h"
#include "port_ref.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "prog_node.h"
#include "prog_registry.h"
#include "rio_prog.h"
#include "srvn_screen.h"
#include "ui_board.h"

#include "rbmod_told.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

/** @brief The node's view, handed in whole. */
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
    g_v.pw_fresh = set_mv != 0u;
    g_v.pw.set_mv = set_mv;
    srvn_screen_set_view(&g_v, 0u);
    prog_node_set(why, false);
}

/** @brief Any line of the open page contains @p s. */
static bool page_has(const char *s)
{
    for (int i = 0; hitec_panel_page_line(i) != NULL; ++i) {
        if (strstr(hitec_panel_page_line(i), s) != NULL) {
            return true;
        }
    }
    return false;
}

/* An UNSAFE of the node's IOmcu names ARM on the node, in both languages and
 * whatever the band shows of this bench's own IOmcu. */
TEST_CASE(an_unsafe_refusal_names_the_nodes_way_out)
{
    static const uint16_t k_faults[] = {
        0u, LINK_FAULT_LINK_SILENT, LINK_FAULT_HEARTBEAT,
        LINK_FAULT_HEARTBEAT };

    open_en();
    on_node(0u, 5000u, RIO_PROG_OK);
    ui_bench_status_t b = *ui_router_status();
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (size_t i = 0; i < sizeof(k_faults) / sizeof(k_faults[0]); ++i) {
            bool node = false, other = false;

            b.faults = k_faults[i];
            ui_router_set_status(&b);
            /* HWSTOP is this bench's button: the line stays the node's. */
            settings_set(SET_HW_STOP, i == 3u ? 1.0f : 0.0f);
            hitec_panel_model()->msg.id = (uint8_t)HITEC_PROG_MSG_UNSAFE;
            for (int n = 0; hitec_panel_note(n) != NULL; ++n) {
                const char *t = hitec_panel_note(n);
                node |= strcmp(t, TR(HP_UNSAFE_2_NODE)) == 0;
                other |= strcmp(t, TR(HP_UNSAFE_2)) == 0
                         || strcmp(t, TR(KP_R_NO_BEAT)) == 0
                         || strcmp(t, TR(KP_R_HWSTOP)) == 0;
            }
            CHECK(node && !other);
        }
    }
    settings_set(SET_HW_STOP, 0.0f);
    ui_text_set_language(UI_LANG_EN);
    b.faults = 0u;
    ui_router_set_status(&b);
}

/* The PORT row's label names the node port; a reason replaces it and
 * refuses CONNECT. */
TEST_CASE(the_port_row_names_the_node_port_and_refuses)
{
    open_en();
    on_node(0u, 5000u, RIO_PROG_OK);
    show();
    CHECK(strstr(hitec_panel_port_line(0), "NODE S3")
          != NULL);
    prog_node_set(RIO_PROG_NO_TUNNEL, false);
    show();
    CHECK(strstr(hitec_panel_port_line(0),
                 TR(PNP_WHY_TUNNEL) + 4) != NULL);
    press_port();
    prun(500u);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
    CHECK_EQ(g_hw.takes, 0u);
}

/* Other node ports on at another set point: the page asks, its hold
 * opens the port. */
TEST_CASE(the_ask_page_holds_the_open_back)
{
    open_en();
    on_node(0x0011u, 0u, RIO_PROG_OK);
    hold_connect();
    prun(200u);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
    CHECK(page_has("S1, S5"));
    CHECK(page_has(TR(PNP_ASK_UNSET)));
    hold(2.5f);
    for (unsigned n = 0; n < 3000u && pstate() == HITEC_PROG_PWM; ++n) {
        pms();
    }
    CHECK(pstate() != HITEC_PROG_PWM);
}

/* A reason that comes while the page is open refuses at its hold; with
 * the set point read the page says it. */
TEST_CASE(a_late_reason_refuses_at_the_hold)
{
    open_en();
    on_node(0x0001u, 7400u, RIO_PROG_OK);
    hold_connect();
    CHECK(page_has("7.40V"));
    prog_node_set(RIO_PROG_NODE_ARMED, false);
    hold(2.5f);
    prun(500u);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
}

/* The rbmod carrier's input low refuses no CONNECT on a node port. */
TEST_CASE(a_low_carrier_input_does_not_refuse_a_node_port)
{
    open_en();
    prog5v_box_reset();
    prog5v_box_publish(2u, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_publish_input(5100u);
    on_node(0x0004u, 5000u, RIO_PROG_OK);
    press_port();
    for (unsigned n = 0; n < 3000u && pstate() == HITEC_PROG_PWM; ++n) {
        pms();
    }
    CHECK(pstate() != HITEC_PROG_PWM);
    prog5v_box_reset();
}

/* A node port takes the node rail's limits, not the panel's SUPPLY
 * screen's: a cap of 3.3V or 0.5A refuses no OPEN on S3. */
TEST_CASE(a_node_port_is_not_held_to_the_panels_supply_limits)
{
    for (int which = 0; which < 2; ++which) {
        open_en();
        settings_set(SET_SUPPLY_V_MAX, which == 0 ? 3.3f : 21.0f);
        settings_set(SET_SUPPLY_I_MAX, which == 0 ? 5.0f : 0.5f);
        supply_screen_settings_loaded();
        on_node(0x0004u, 5000u, RIO_PROG_OK);
        press_port();
        for (unsigned n = 0; n < 3000u && pstate() == HITEC_PROG_PWM; ++n) {
            pms();
        }
        CHECK(msg() != HITEC_PROG_MSG_SUPPLY_CAPS);
        CHECK(pstate() != HITEC_PROG_PWM);
    }
    settings_set(SET_SUPPLY_V_MAX, 21.0f);
    settings_set(SET_SUPPLY_I_MAX, 5.0f);
    supply_screen_settings_loaded();
}

/* The classic series on a node port of an IOmcu below 4.47: refused by
 * name on the PORT line, no OPEN, the port in PWM; the D series on the
 * same port takes the OPEN. */
TEST_CASE(classic_is_refused_on_a_node_port_below_4_47)
{
    open_en();
    hitec_link_came_up(&g_l, LINK_MINOR_HITEC_ENTRY - 1u);
    until(HITEC_PROG_PWM);
    prun(20u);
    CHECK(!hitec_prog_joint_entry(hitec_panel_model()));
    on_node(0u, 5000u, RIO_PROG_OK);
    CHECK(hitec_prog_series_set(hitec_panel_model(),
                                (uint8_t)HITEC_CLASSIC));
    show();
    CHECK(strstr(hitec_panel_port_line(0), "NODE S3: NO CLASSIC HITEC") != NULL);
    press_port();
    prun(500u);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
    CHECK_EQ(g_hw.takes, 0u);
    /* A local target: no classic refusal. */
    settings_set(SET_SERVO_TARGET, 1.0f);
    CHECK(prog_node_classic_why() == NULL);
    on_node(0u, 5000u, RIO_PROG_OK);
    CHECK(hitec_prog_series_set(hitec_panel_model(), (uint8_t)HITEC_D));
    press_port();
    for (unsigned n = 0; n < 3000u && pstate() == HITEC_PROG_PWM; ++n) {
        pms();
    }
    CHECK(pstate() != HITEC_PROG_PWM);
}

/* The classic series on a node port of a 4.47 IOmcu: no refusal, the
 * CONNECT hold runs the entry as one POWER that takes both `+`, then the
 * read; the servo is held. */
TEST_CASE(classic_connects_on_a_node_port_of_4_47)
{
    open_en();
    servo_hs5645();
    CHECK(hitec_prog_joint_entry(hitec_panel_model()));
    on_node(0u, 5000u, RIO_PROG_OK);
    CHECK(hitec_prog_series_set(hitec_panel_model(),
                                (uint8_t)HITEC_CLASSIC));
    show();
    CHECK(strstr(hitec_panel_port_line(0), "CLASSIC HITEC") == NULL);
    CHECK(strstr(hitec_panel_port_line(0), "NODE S3") != NULL);
    press_port();
    for (unsigned n = 0; n < 5000u && g_drv.starts == 0u; ++n) {
        pms();
    }
    CHECK_EQ(g_drv.starts, 1u);
    CHECK_EQ(g_drv.x.kind, HITEC_XFER_LISTEN);
    CHECK_EQ(g_drv.x.max_rx, 2u);
    CHECK_EQ(g_drv.x.answer, 1u);
    CHECK_EQ(g_drv.x.window_us, HITEC_SES_C_JOINT_WINDOW_US);
    CHECK_EQ(g_port.dec, LINK_HITEC_DEC_ENTRY);
    settled();
    CHECK(hitec_prog_in_mode(hitec_panel_model()));
    CHECK_EQ(g_drv.next_pending, false);
}

/* A session on a node port leaves the panel's SUPPLY screen alone. */
TEST_CASE(a_node_session_does_not_hold_the_panels_supply)
{
    open_en();
    on_node(0x0004u, 5000u, RIO_PROG_OK);
    press_port();
    for (unsigned n = 0; n < 3000u && !hitec_prog_holds_port(model()); ++n) {
        pms();
    }
    CHECK(hitec_prog_holds_port(model()));
    show();
    CHECK(!supply_screen_port_held());
}

/* On the rbmod carrier, whose own ports run from a fixed PROG 5V, a node
 * port's session takes the voltage set: the session names it for the
 * READY card's NODE RAIL row, and the local target names the fixed 5V. */
TEST_CASE(a_node_port_on_a_fixed_5v_panel_takes_the_voltage_set)
{
    open_en();
    ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
    CHECK(ui_board_prog_5v_pin() >= 0);
    on_node(0u, 5000u, RIO_PROG_OK);
    CHECK_EQ(prog_node_fixed_5v(), -1);
    prog_session_t ses;
    hitec_panel_session(&ses);
    CHECK(ses.supply != (uint8_t)PROG_SES_5V);
    CHECK(ses.mv != 0u);
    CHECK_EQ(ses.mv, (unsigned)hitec_prog_mv(model()));
    settings_set(SET_SERVO_TARGET, 1.0f);
    hitec_panel_session(&ses);
    CHECK_EQ(ses.supply, (uint8_t)PROG_SES_5V);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

/* SERVO left while a CONNECT is on its way, in its OPEN, its entry or its
 * first read: the port is closed, on a node port after a LEAVE that takes
 * the servo out of programming mode; the return names a local one, whose
 * supply is the panel's to switch off.  An open session stays, and a second
 * read of it. */
TEST_CASE(servo_left_closes_a_connects_port_and_names_a_local_one)
{
    static const hitec_prog_state_t k_st[] = {
        HITEC_PROG_OPENING, HITEC_PROG_ENTERING, HITEC_PROG_READING,
        HITEC_PROG_HELD,
    };
    for (int k = 0; k < 16; ++k) {
        const bool node = (k & 1) != 0;
        const bool old = (k & 2) != 0;
        const hitec_prog_state_t st = k_st[k / 4];
        open_en();
        if (old) {
            servo_hs5645();
        }
        settings_set(SET_SERVO_TARGET, 1.0f);
        if (node) {
            on_node(0u, 5000u, RIO_PROG_OK);
        }
        CHECK(hitec_prog_series_set(hitec_panel_model(),
                                    (uint8_t)(old ? HITEC_CLASSIC
                                                      : HITEC_D)));
        CHECK(!hitec_panel_servo_left());
        hold_connect();
        for (unsigned n = 0; n < 9000u && pstate() != st; ++n) {
            pms();
        }
        CHECK_EQ(pstate(), st);
        /* The OPEN handed out to the link's task. */
        while (st == HITEC_PROG_OPENING && hitec_panel_model()->cmd_ready) {
            pms();
        }
        CHECK_EQ(pstate(), st);
        const unsigned starts = g_drv.starts;
        const unsigned sets = g_hw.sets;
        const bool open = st == HITEC_PROG_HELD;
        CHECK_EQ(hitec_panel_servo_left(), !node && !open);
        prun(6000u);
        CHECK_EQ(pstate(), open ? HITEC_PROG_HELD : HITEC_PROG_PWM);
        CHECK_EQ(hitec_port_state(&g_port) == LINK_HITEC_FREE, !open);
        if (st == HITEC_PROG_OPENING) {
            CHECK_EQ(g_drv.starts, starts);     /* no entry step */
            CHECK_EQ(g_hw.sets, sets);
        }
        /* The reboot takes a D series servo out of programming mode where
         * its supply stays on. */
        CHECK_EQ(g_drv.d_reboots,
                 node && !old && st == HITEC_PROG_READING ? 1u : 0u);
        CHECK(!hitec_panel_servo_left());
        if (open) {
            CHECK_EQ(hitec_prog_read(hitec_panel_model()),
                     HITEC_PROG_MSG_NONE);
            CHECK_EQ(pstate(), HITEC_PROG_READING);
            CHECK(!hitec_panel_servo_left());
        }
    }
}

/* A local port on a servo with a supply of its own: nothing to switch off,
 * so the abort is followed by the reboot. */
TEST_CASE(servo_left_reboots_a_servo_on_its_own_supply)
{
    open_en();
    rig_at(SUPPLY_NONE, true);
    settings_set(SET_SERVO_TARGET, 1.0f);
    press_port();
    for (unsigned n = 0; n < 9000u && pstate() != HITEC_PROG_READING; ++n) {
        pms();
    }
    CHECK_EQ(pstate(), HITEC_PROG_READING);
    CHECK(!hitec_prog_rail(hitec_panel_model()));
    CHECK(hitec_panel_servo_left());
    prun(6000u);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
    CHECK_EQ(g_drv.d_reboots, 1u);
}

/** @brief The state line, the SERVO tab's first note, contains @p s. */
static bool stands(const char *s)
{
    const char *n = hitec_panel_note(0);
    return n != NULL && strstr(n, s) != NULL;
}

/* On the rbmod carrier the page before CONNECT, the session, RELEASE PORT and
 * the line after it name the node's port, never a connector of the bench; the
 * line after it keeps that name when another port is chosen. */
TEST_CASE(a_node_session_on_the_carrier_names_the_node)
{
    static const struct {
        ui_lang_t   lang;
        const char *node;
    } k[] = { { UI_LANG_EN, "NODE S3" }, { UI_LANG_DE, "MODUL S3" } };

    for (int l = 0; l < 2; ++l) {
        open_en();
        servo_d485();
        ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
        prog_choice_set_far_minor(LINK_MINOR_BOARD_REV);
        rbmod_told();
        ui_text_set_language(k[l].lang);
        settings_set(SET_SERVO_TARGET, 1.0f);
        show();
        CHECK(stands("J1-4"));
        CHECK(strstr(hitec_panel_port_line(0), "J1-4") != NULL);
        on_node(0u, 5000u, RIO_PROG_OK);
        show();
        CHECK(stands(k[l].node));
        CHECK_EQ(hitec_panel_pin(), PROG_REG_NO_PIN);
        press_port();
        settled();
        CHECK_EQ(pstate(), HITEC_PROG_HELD);
        CHECK(stands(k[l].node));
        CHECK(!stands("J1-"));
        CHECK(!page_has("J1-"));
        /* The line after the release, with the bench's port chosen. */
        hitec_panel_model()->msg.id = (uint8_t)HITEC_PROG_MSG_RELEASED;
        hitec_panel_model()->msg.arg = 0u;
        settings_set(SET_SERVO_TARGET, 1.0f);
        hitec_prog_msg_t m = *hitec_prog_message(model());
        char t[HITEC_PANEL_MSG_LINES][HITEC_PANEL_LINE];
        CHECK_EQ(hitec_panel_message_lines(&m, t), 2);
        CHECK(strstr(t[0], k[l].node) != NULL);
        /* A record does not say whose port it was: the GPIO. */
        m.id = (uint8_t)HITEC_PROG_MSG_RECORD;
        m.arg = 0u;
        m.reg = 0u;
        CHECK_EQ(hitec_panel_message_lines(&m, t), 2);
        CHECK(strstr(t[1], "GPIO 0") != NULL);
        m.arg = HITEC_PROG_NO_PIN;
        CHECK_EQ(hitec_panel_message_lines(&m, t), 2);
        CHECK(strstr(t[1], "PORT 1") != NULL);
    }
    ui_text_set_language(UI_LANG_EN);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

/** @brief The node's S3 chosen, or the bench's port 1. */
static void choose_board(bool node)
{
    if (node) {
        on_node(0u, 5000u, RIO_PROG_OK);
    } else {
        settings_set(SET_SERVO_TARGET, 1.0f);
    }
}

/* RELEASE PORT of another's session, by the page's hold: the line after it
 * names the board that session was on, whatever the session before was on and
 * whatever is chosen afterwards. */
TEST_CASE(a_release_of_anothers_session_names_its_board)
{
    for (int node = 0; node < 2; ++node) {
        open_en();
        servo_d485();
        ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
        prog_choice_set_far_minor(LINK_MINOR_BOARD_REV);
        rbmod_told();
        /* The panel's own last session was on the other board. */
        choose_board(node == 0);
        press_port();
        settled();
        CHECK_EQ(pstate(), HITEC_PROG_HELD);
        CHECK_EQ(hitec_prog_leave(hitec_panel_model()), HITEC_PROG_MSG_NONE);
        until(HITEC_PROG_PWM);
        choose_board(node != 0);
        show();
        (void)open_as(CH, HITEC_D, HITEC_DRIVE_OPEN_DRAIN);
        until(HITEC_PROG_OTHER);
        show();
        CHECK_EQ(hitec_prog_release(hitec_panel_model()), HITEC_PROG_MSG_NONE);
        until(HITEC_PROG_PWM);
        /* The other board's port is chosen afterwards. */
        choose_board(node == 0);
        show();
        CHECK_EQ(msg(), HITEC_PROG_MSG_RELEASED);
        char t[HITEC_PANEL_MSG_LINES][HITEC_PANEL_LINE];
        CHECK_EQ(hitec_panel_message_lines(hitec_prog_message(model()), t), 2);
        CHECK(strstr(t[0], node != 0 ? "NODE S3" : "J1-4") != NULL);
    }
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

int main(void)
{
    RUN(an_unsafe_refusal_names_the_nodes_way_out);
    RUN(the_port_row_names_the_node_port_and_refuses);
    RUN(the_ask_page_holds_the_open_back);
    RUN(a_late_reason_refuses_at_the_hold);
    RUN(a_low_carrier_input_does_not_refuse_a_node_port);
    RUN(a_node_port_is_not_held_to_the_panels_supply_limits);
    RUN(classic_is_refused_on_a_node_port_below_4_47);
    RUN(classic_connects_on_a_node_port_of_4_47);
    RUN(a_node_session_does_not_hold_the_panels_supply);
    RUN(a_node_port_on_a_fixed_5v_panel_takes_the_voltage_set);
    RUN(servo_left_closes_a_connects_port_and_names_a_local_one);
    RUN(servo_left_reboots_a_servo_on_its_own_supply);
    RUN(a_node_session_on_the_carrier_names_the_node);
    RUN(a_release_of_anothers_session_names_its_board);
    return test_summary("hitec_panel_node");
}
