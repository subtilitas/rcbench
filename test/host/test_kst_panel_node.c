/**
 * @file
 * @brief CONNECT of the KST programmer on a servo node port (kst_panel_edit.c,
 *         kst_panel_warn.c): refused with the port's reason and nothing sent;
 *         the ask page before a session at another voltage switches the node's
 *         other ports off, whose hold connects and whose CANCEL sends nothing;
 *         and a CONNECT with no other port on that goes at once.
 *
 * The session's link is kst_rig.h's: the overlay does not see which IOmcu
 * answers.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "button_look.h"
#include "kst_panel_rig.h"

#include "link_pages_board.h"
#include "link_pages_kst.h"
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

/* An UNSAFE of the node's IOmcu names ARM on the node, in both languages and
 * whatever the band shows of this bench's own IOmcu: STOP's reset does not
 * reach the node. */
TEST_CASE(an_unsafe_refusal_names_the_nodes_way_out)
{
    static const uint16_t k_faults[] = {
        0u, LINK_FAULT_LINK_SILENT, LINK_FAULT_HEARTBEAT };
    const kst_prog_msg_t m = {
        .id = (uint8_t)(KST_PROG_MSG_REF + LINK_KST_REF_UNSAFE) };
    char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];

    fresh();
    on_node(0u, 5000u, RIO_PROG_OK);
    ui_bench_status_t b = *ui_router_status();
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (size_t i = 0; i < sizeof(k_faults) / sizeof(k_faults[0]); ++i) {
            b.faults = k_faults[i];
            ui_router_set_status(&b);
            /* HWSTOP is this bench's button: the line stays the node's. */
            settings_set(SET_HW_STOP, (float)(i % 2u));
            CHECK(kst_panel_message_lines(&m, t) >= 1);
            CHECK_STR_EQ(t[0], TR(KP_R_UNSAFE_NODE));
            settings_set(SET_HW_STOP, (float)((i + 1u) % 2u));
            CHECK(kst_panel_message_lines(&m, t) >= 1);
            CHECK_STR_EQ(t[0], TR(KP_R_UNSAFE_NODE));
            CHECK(strstr(t[0], l == 0 ? "hold ARM on LIVE"
                                      : "Schalte auf LIVE ein") != NULL);
            CHECK(strstr(t[0], "STOP") == NULL);
        }
    }
    settings_set(SET_HW_STOP, 0.0f);
    ui_text_set_language(UI_LANG_EN);
    b.faults = 0u;
    ui_router_set_status(&b);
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
    /* It connects: an output action's green, and no is CANCEL. */
    show();
    CHECK(button_looks(fb, kst_panel_apply_rect(), kst_panel_apply_label(),
                       UI_ACTION_AVAILABLE, &gfx_font_10x20));
    CHECK_STR_EQ(kst_panel_cancel_label(), "CANCEL");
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
    /* ARM is refused while the port is held: an UNSAFE leaves it first. */
    const kst_prog_msg_t m = {
        .id = (uint8_t)(KST_PROG_MSG_REF + LINK_KST_REF_UNSAFE) };
    char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
    CHECK(kst_panel_holds_port());
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        CHECK(kst_panel_message_lines(&m, t) >= 1);
        CHECK_STR_EQ(t[0], TR(KP_R_UNSAFE_NODE_HELD));
    }
    ui_text_set_language(UI_LANG_EN);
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

/** @brief The session's state line contains @p s. */
static bool stands(const char *s)
{
    const char *l = kst_panel_status_line(0);
    return l != NULL && strstr(l, s) != NULL;
}

/* On the rbmod carrier the page before CONNECT, the session and its record
 * name the node's port, never a connector of the bench; the bench's own
 * session names J1-4. */
TEST_CASE(a_node_session_on_the_carrier_names_the_node)
{
    static const struct {
        ui_lang_t   lang;
        const char *node;
    } k[] = { { UI_LANG_EN, "NODE S3" }, { UI_LANG_DE, "MODUL S3" } };
    char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
    kst_prog_msg_t m = { .id = KST_PROG_MSG_JOURNAL };

    for (int l = 0; l < 2; ++l) {
        for (int node = 1; node >= 0; --node) {
            fresh_screen();
            g_rig.rail = true;
            link_up();
            program_open();
            ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
            prog_choice_set_far_minor(LINK_MINOR_BOARD_REV);
            rbmod_told();
            ui_text_set_language(k[l].lang);
            const char *want = node ? k[l].node : "J1-4";
            if (node) {
                on_node(0u, 5000u, RIO_PROG_OK);
            } else {
                settings_set(SET_SERVO_TARGET, 1.0f);
            }
            CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
            CHECK(stands(want));
            CHECK(strstr(kst_panel_head_line(0), want) != NULL);
            CHECK((kst_panel_pin() == PROG_REG_NO_PIN) == (node != 0));
            if (node) {
                press_port();
                settle();
                CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
                CHECK(stands(want));
                CHECK(!stands("J1-"));
            }
            /* The record of a write there, by its own node. */
            kst_prog_t *p = kst_panel_model();
            p->journal_port = 0u;
            p->journal_pin = 0u;    /* GPIO 0: J1-4 of the bench */
            p->journal_node = node ? 3u : 0u;
            m.arg = (uint16_t)kst_prog_journal_arg(p);
            CHECK_EQ(kst_panel_message_lines(&m, t), 2);
            CHECK(strstr(t[1], want) != NULL);
            /* A record that does not say whose port it is: the GPIO. */
            p->journal_node = KST_PROG_NODE_OPEN;
            m.arg = (uint16_t)kst_prog_journal_arg(p);
            CHECK_EQ(kst_panel_message_lines(&m, t), 2);
            CHECK(strstr(t[1], "GPIO 0") != NULL);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

/* A bench for a CONNECT on node port S3 or on a local port, with the rail
 * switched by the IOmcu's port or with a supply it does not switch, and
 * the servo a KST one or a Chaservo, which enters programming mode on the
 * first sync after a power-up only. */
static void connect_bench(bool node, bool rail, bool chaservo)
{
    fresh();
    settings_set(SET_SERVO_TARGET, 1.0f);
    if (node) {
        on_node(0u, 5000u, RIO_PROG_OK);
    }
    g_rig.rail = rail;
    g_rig.on_rail = rail;
    g_rig.sup_on = node && rail;    /* a node rail is on: CONNECT cycles it */
    link_up();
    g_rig.sim.needs_power_up = chaservo && rail;
    hold_connect();
}

/* What a leave ends with: the port in PWM, or the session open. */
static void ends(bool open)
{
    rig_frames(12000u);
    CHECK_EQ(kst_prog_state(M), open ? KST_PROG_PROGRAMMING : KST_PROG_PWM);
    CHECK_EQ(kst_port_state(&g_rig.port), open ? LINK_KST_PROGRAMMING
                                               : LINK_KST_PWM);
}

/* SERVO left at every 20ms of a CONNECT on a node port, its read included,
 * with the rail the port's to switch and without: the port is let go each
 * time, and only a local port's supply is the panel's to switch off.  A
 * session that is open stays, and a supply off at the leave stays off. */
TEST_CASE(servo_left_lets_a_node_connects_port_go)
{
    for (int k = 0; k < 4; ++k) {
        unsigned reads = 0u;
        for (unsigned t = 0u;; t += 20u) {
            connect_bench(true, (k & 1) != 0, (k & 2) != 0);
            rig_frames(t);
            const kst_prog_state_t st = kst_prog_state(M);
            const bool open = st == KST_PROG_PROGRAMMING;
            const bool on = g_rig.sup_on;
            reads += st == KST_PROG_WORKING;
            CHECK(!kst_panel_servo_left());
            for (unsigned n = 0; n < 1000u; ++n) {
                rig_frame();
                CHECK(on || !g_rig.sup_on);     /* nothing on any more */
            }
            ends(open);
            if (open) {
                break;
            }
        }
        CHECK(reads >= 5u);
    }
}

/* The return names a local CONNECT, in its entry and in its read. */
TEST_CASE(servo_left_names_a_local_connect)
{
    static const kst_prog_state_t k_st[] = { KST_PROG_ENTERING,
                                             KST_PROG_WORKING };
    for (int k = 0; k < 2; ++k) {
        connect_bench(false, false, false);
        for (unsigned n = 0; n < 20000u && kst_prog_state(M) != k_st[k];
             ++n) {
            rig_frame();
        }
        CHECK_EQ(kst_prog_state(M), k_st[k]);
        CHECK(kst_panel_servo_left());
        ends(false);
        CHECK(!kst_panel_servo_left());
    }
}

/* Run on until the model is in state @p st, 20s at most. */
static void until_state(kst_prog_state_t st)
{
    for (unsigned n = 0; n < 20000u && kst_prog_state(M) != st; ++n) {
        rig_frame();
    }
    CHECK_EQ(kst_prog_state(M), st);
}

/* A read the IOmcu saw cut, by an ABORT on the wire at the leave, owes one
 * more: the LEAVE comes after it.  A servo that is gone by then answers no
 * read: its supply goes off, for good.  A supply the port does not switch
 * needs no read.  With nothing that helps the tries end. */
TEST_CASE(a_read_owed_goes_before_the_leave)
{
    for (int k = 0; k < 4; ++k) {
        connect_bench(true, k != 3, false);
        until_state(KST_PROG_WORKING);
        rig_frames(100u);
        kst_link_abort(&g_rig.link);
        CHECK(!kst_panel_servo_left());
        const unsigned starts = g_rig.starts;
        if (k == 1 || k == 2) {
            g_rig.sim.in_mode = false;
        }
        if (k == 2) {
            rig_frames(40u);
            g_rig.rail_deaf = true;
        }
        rig_frames(12000u);
        CHECK(g_rig.starts - starts <= KST_PROG_LET_GO_TRIES);
        CHECK_EQ(kst_port_state(&g_rig.port) == LINK_KST_PWM, k != 2);
        CHECK_EQ(g_rig.sup_on, (k & 1) == 0);     /* the cycle ends off */
        const unsigned now = g_rig.starts;
        rig_frames(12000u);
        CHECK_EQ(g_rig.starts, now);
        g_rig.rail_deaf = false;
    }
}

/* SERVO shown again while the CONNECT it was left in still reads: the
 * CONNECT goes on and its session stays, also after an operation of the
 * operator's.  A second leave gives it up again. */
TEST_CASE(servo_shown_again_takes_a_running_connect_up)
{
    for (int k = 0; k < 2; ++k) {
        connect_bench(true, true, false);
        until_state(KST_PROG_WORKING);
        CHECK(!kst_panel_servo_left());
        rig_frames(20u);
        kst_panel_servo_entered();
        if (k != 0) {
            CHECK(!kst_panel_servo_left());
        }
        ends(k == 0);
    }
    /* A local one was aborted: its port goes all the same. */
    connect_bench(false, true, false);
    until_state(KST_PROG_WORKING);
    rig_frames(100u);
    CHECK(kst_panel_servo_left());
    kst_panel_servo_entered();
    ends(false);
    /* An operation asked for ends a give-up, a write the card fails too. */
    for (int k = 0; k < 2; ++k) {
        connect_bench(true, true, false);
        until_state(KST_PROG_PROGRAMMING);
        rig_frames(500u);
        g_rig.card_silent = k != 0;
        edits();
        kst_prog_give_up(M, false);
        CHECK_EQ(kst_prog_enable(M, k != 0), KST_PROG_MSG_NONE);
        CHECK_EQ(k != 0 ? kst_prog_write(M) : kst_prog_read(M),
                 KST_PROG_MSG_NONE);
        ends(true);
        g_rig.card_silent = false;
    }
}

/* A file on its way to the card holds the letting go back: the port goes
 * once the card answered, with one operation. */
TEST_CASE(a_file_being_saved_ends_before_the_port_goes)
{
    connect_bench(true, true, false);
    until_state(KST_PROG_PROGRAMMING);
    rig_frames(500u);
    CHECK_EQ(kst_prog_save(M, "a.kst"), KST_PROG_MSG_NONE);
    kst_prog_give_up(M, false);
    rig_frame();
    CHECK_EQ(M->let_tries, 0u);
    ends(false);
    CHECK_EQ(M->let_tries, 1u);
}

/* A STOP while a port is let go: nothing is asked for under it.  Reset
 * within KST_PROG_LET_GO_MS the port goes, later it stays as it is. */
TEST_CASE(a_stop_holds_the_letting_go_back)
{
    for (int k = 0; k < 2; ++k) {
        connect_bench(true, true, false);
        until_state(KST_PROG_WORKING);
        CHECK(!kst_panel_servo_left());
        g_rig.stopped = true;
        kst_link_abort(&g_rig.link);
        rig_frames(500u);
        const unsigned starts = g_rig.starts;
        rig_frames(k == 0 ? 3000u : KST_PROG_LET_GO_MS);
        CHECK_EQ(g_rig.starts, starts);
        CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PROGRAMMING);
        g_rig.stopped = false;
        ends(k != 0);
    }
}

/* The first WRITE of a session waits for the backup and the journal on the
 * card.  SERVO left there leaves the write alone: it goes out, and the
 * session stays.  With a card that does not answer it ends as on SERVO. */
TEST_CASE(servo_left_during_a_writes_card_work_keeps_the_write)
{
    for (int node = 0; node < 2; ++node) {
        for (int k = 0; k < 3; ++k) {
            connect_bench(node != 0, true, false);
            until_state(KST_PROG_PROGRAMMING);
            rig_frames(500u);
            g_rig.card_silent = true;
            edits();
            hold_write();
            for (unsigned n = 0; n < 500u && kst_prog_state(M)
                                                 != KST_PROG_WORKING; ++n) {
                rig_frame();
            }
            CHECK_EQ(kst_prog_state(M), KST_PROG_WORKING);
            const unsigned saves = g_rig.starts;
            if (k == 1) {
                /* The backup done, the journal waited for. */
                kst_prog_card_done_t d;
                memset(&d, 0, sizeof(d));
                d.id = M->card_id;
                d.result = KST_PROG_CARD_OK;
                kst_panel_card_done(&d);
                rig_frame();
            }
            CHECK_EQ(g_rig.starts, saves);
            CHECK(!kst_panel_servo_left());
            CHECK_EQ(kst_prog_state(M), KST_PROG_WORKING);
            if (k != 2) {
                g_rig.card_silent = false;
                kst_prog_card_done_t d;
                memset(&d, 0, sizeof(d));
                d.id = M->card_id;
                d.result = KST_PROG_CARD_OK;
                kst_panel_card_done(&d);
                rig_frame();
                kst_panel_file_done(true);
            }
            rig_frames(15000u);
            CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PROGRAMMING);
            CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
            CHECK_EQ(msg() == KST_PROG_MSG_WRITTEN, k != 2);
            g_rig.card_silent = false;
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
    RUN(an_unsafe_refusal_names_the_nodes_way_out);
    RUN(connect_on_a_refused_node_port_sends_nothing);
    RUN(the_ask_page_holds_connect_back_until_its_hold);
    RUN(the_ask_page_without_a_set_point_and_a_late_reason);
    RUN(connect_with_no_other_port_on_goes_at_once);
    RUN(a_low_carrier_input_does_not_refuse_a_node_port);
    RUN(a_node_port_is_not_held_to_the_panels_supply_limits);
    RUN(a_node_session_does_not_hold_the_panels_supply);
    RUN(a_node_port_on_a_fixed_5v_panel_takes_the_voltage_set);
    RUN(a_node_session_on_the_carrier_names_the_node);
    RUN(servo_left_lets_a_node_connects_port_go);
    RUN(servo_left_names_a_local_connect);
    RUN(a_read_owed_goes_before_the_leave);
    RUN(servo_shown_again_takes_a_running_connect_up);
    RUN(a_file_being_saved_ends_before_the_port_goes);
    RUN(a_stop_holds_the_letting_go_back);
    RUN(servo_left_during_a_writes_card_work_keeps_the_write);
    RUN(a_stopped_cycle_names_its_supply);
    return test_summary("kst_panel_node");
}
