/**
 * @file
 * @brief The servo node's screen switching the servo rail: the policy's
 *        gate for an ON and the OFF owed (firmware/node/main/
 *        node_srv_policy.c), and the rail as the screen shows it, its
 *        reasons and the refused ON's words (node_srv_rail.c).
 *
 * The failures this is about: an ON sent without a panel, with a STOP
 * latched or the IOmcu lost; an ON on its way that survives a STOP; a read
 * that holds an OFF back; a REASON shown with the wrong name or a port the
 * page does not name; a refusal shown with the wrong words.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_msg.h"
#include "link_pages_identity.h"
#include "link_pages_power.h"
#include "link_pages_supply.h"
#include "link_pw_names.h"
#include "node_srv.h"
#include "node_srv_policy.h"
#include "node_srv_rail.h"
#include "rcnode.h"

/**
 * @brief A policy with a panel linked and accepted at @p t0, the IOmcu of board 3 taken
 *        and the all-off writes answered.
 * @param p Receives it.  @param t0 The clock.
 */
static void linked(node_srv_pol_t *p, uint32_t t0)
{
    node_srv_pol_init(p, t0);
    node_srv_pol_ble(p, t0, true);
    node_srv_pol_accept(p);
    node_srv_pol_keepalive(p, t0, false);
    node_srv_pol_answer(p, t0);
    CHECK(node_srv_pol_identity(p, 4u, 41u, 3u));
    node_srv_pol_off_done(p, p->off_gen);
}

/* -------------------------------------------------------- the policy */

TEST_CASE(an_on_needs_a_linked_panel_and_the_iomcu)
{
    node_srv_pol_t p;
    node_srv_out_t out;
    linked(&p, 1000u);
    CHECK_EQ(node_srv_pol_power_on(&p, 1000u), NODE_SRV_PW_OK);
    /* STANDALONE: no panel since the start. */
    node_srv_pol_t q;
    node_srv_pol_init(&q, 0u);
    node_srv_pol_answer(&q, 0u);
    (void)node_srv_pol_identity(&q, 4u, 41u, 3u);
    node_srv_pol_off_done(&q, q.off_gen);
    CHECK_EQ(node_srv_pol_power_on(&q, 0u), NODE_SRV_PW_NO_PANEL);
    /* The KEEPALIVE's age: 299ms taken, 300ms refused. */
    node_srv_pol_answer(&p, 1299u);
    CHECK_EQ(node_srv_pol_power_on(&p, 1299u), NODE_SRV_PW_OK);
    CHECK_EQ(node_srv_pol_power_on(&p, 1300u), NODE_SRV_PW_NO_PANEL);
    /* PANEL LOST latched by the step. */
    node_srv_pol_step(&p, 1300u, &out);
    CHECK_EQ(p.panel, NODE_SRV_PANEL_LOST);
    node_srv_pol_keepalive(&p, 1310u, false);
    CHECK_EQ(node_srv_pol_power_on(&p, 1310u), NODE_SRV_PW_NO_PANEL);
    /* A Bluetooth LE disconnect. */
    linked(&p, 0u);
    node_srv_pol_ble(&p, 10u, false);
    CHECK_EQ(node_srv_pol_power_on(&p, 10u), NODE_SRV_PW_NO_PANEL);
    /* A link not accepted: its KEEPALIVEs switch nothing on. */
    linked(&p, 0u);
    p.accepted = false;
    CHECK_EQ(node_srv_pol_power_on(&p, 10u), NODE_SRV_PW_NO_PANEL);
}

TEST_CASE(an_on_is_refused_with_a_stop_or_the_iomcu_lost)
{
    node_srv_pol_t p;
    node_srv_out_t out;
    linked(&p, 0u);
    node_srv_pol_keepalive(&p, 20u, true);
    CHECK_EQ(node_srv_pol_power_on(&p, 20u), NODE_SRV_PW_STOP);
    linked(&p, 0u);
    node_srv_pol_stop(&p, 5u);
    CHECK_EQ(node_srv_pol_power_on(&p, 5u), NODE_SRV_PW_STOP);
    /* The STOP owes the all-off writes: once answered, the latch still
     * refuses. */
    node_srv_pol_off_done(&p, p.off_gen);
    CHECK_EQ(node_srv_pol_power_on(&p, 6u), NODE_SRV_PW_STOP);
    /* The IOmcu silent: 999ms taken, 1000ms refused. */
    linked(&p, 0u);
    node_srv_pol_keepalive(&p, 900u, false);
    CHECK_EQ(node_srv_pol_power_on(&p, 999u), NODE_SRV_PW_OK);
    CHECK_EQ(node_srv_pol_power_on(&p, 1000u), NODE_SRV_PW_NO_IOMCU);
    node_srv_pol_step(&p, 1000u, &out);
    CHECK(p.iomcu_lost);
    CHECK_EQ(node_srv_pol_power_on(&p, 1000u), NODE_SRV_PW_NO_IOMCU);
    /* Another board's IDENTITY. */
    linked(&p, 0u);
    (void)node_srv_pol_identity(&p, 4u, 41u, 1u);
    CHECK_EQ(node_srv_pol_power_on(&p, 0u), NODE_SRV_PW_NO_IOMCU);
    /* The all-off writes owed. */
    linked(&p, 0u);
    p.off_owed = true;
    CHECK_EQ(node_srv_pol_power_on(&p, 0u), NODE_SRV_PW_OFF_OWED);
}

TEST_CASE(the_gate_holds_across_the_clock_wrap)
{
    node_srv_pol_t p;
    linked(&p, 0xFFFFFF00u);
    CHECK_EQ(node_srv_pol_power_on(&p, 0xFFFFFF00u + 299u), NODE_SRV_PW_OK);
    CHECK_EQ(node_srv_pol_power_on(&p, 0xFFFFFF00u + 300u), NODE_SRV_PW_NO_PANEL);
}

TEST_CASE(an_on_on_its_way_ends_with_a_stop_or_a_loss)
{
    node_srv_pol_t p;
    node_srv_out_t out;
    linked(&p, 0u);
    node_srv_pol_step(&p, 0u, &out);
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_POWER, 0u, 0u));
    node_srv_pol_stop(&p, 1u);
    node_srv_pol_step(&p, 1u, &out);
    CHECK(!node_srv_pol_keep(&p, &out, NODE_SRV_X_POWER, 0u, 0u));
    /* The all-off writes go on whatever. */
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_OFF, 0u, 0u));
    linked(&p, 0u);
    node_srv_pol_step(&p, 0u, &out);
    node_srv_pol_ble(&p, 2u, false);
    node_srv_pol_step(&p, 2u, &out);
    CHECK(!node_srv_pol_keep(&p, &out, NODE_SRV_X_POWER, 0u, 0u));
    linked(&p, 0u);
    node_srv_pol_step(&p, 1000u, &out);       /* IOMCU LOST */
    CHECK(!node_srv_pol_keep(&p, &out, NODE_SRV_X_POWER, 0u, 0u));
}

TEST_CASE(an_off_pressed_ends_an_on_on_its_way)
{
    node_srv_pol_t p;
    node_srv_out_t out;
    linked(&p, 0u);
    node_srv_pol_step(&p, 0u, &out);
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_POWER, 0u, 0u));
    node_srv_pol_pw_off(&p);
    CHECK(!node_srv_pol_keep(&p, &out, NODE_SRV_X_POWER, 0u, 0u));
    node_srv_pol_pw_off_done(&p);
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_POWER, 0u, 0u));
}

TEST_CASE(the_screens_off_gives_way_to_the_all_off_writes_and_control)
{
    node_srv_pol_t p;
    node_srv_out_t out;
    linked(&p, 0u);
    node_srv_pol_step(&p, 0u, &out);
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_PW_OFF, 0u, 0u));
    node_srv_pol_stop(&p, 1u);                 /* the all-off writes owed */
    node_srv_pol_step(&p, 1u, &out);
    CHECK(!node_srv_pol_keep(&p, &out, NODE_SRV_X_PW_OFF, 0u, 0u));
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_OFF, 0u, 0u));
    linked(&p, 0u);
    node_srv_pol_step(&p, 0u, &out);
    out.ctl_now = true;                        /* CONTROL owed now */
    CHECK(!node_srv_pol_keep(&p, &out, NODE_SRV_X_PW_OFF, 0u, 0u));
}

TEST_CASE(an_off_from_the_screen_goes_before_every_read)
{
    node_srv_pol_t p;
    node_srv_out_t out;
    linked(&p, 0u);
    node_srv_pol_step(&p, 0u, &out);
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_READ, 0u, 0u));
    node_srv_pol_pw_off(&p);
    CHECK(p.pw_off);
    CHECK(!node_srv_pol_keep(&p, &out, NODE_SRV_X_READ, 0u, 0u));
    /* The OFF itself is an all-off kind: never given up. */
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_OFF, 0u, 0u));
    /* It does not stop the bench: CONTROL and the ON gate stay as they are. */
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_CONTROL, 0u, 0u));
    CHECK_EQ(node_srv_pol_power_on(&p, 0u), NODE_SRV_PW_OK);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    node_srv_pol_pw_off_done(&p);
    CHECK(node_srv_pol_keep(&p, &out, NODE_SRV_X_READ, 0u, 0u));
}

/* ------------------------------------------------------------ the rail */

/**
 * @brief A view of board 4 at protocol 4.44 with a rail controller.
 * @param v Receives it.
 */
static void board4(node_srv_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = 4u;
    v->identity[LINK_ID_HARDWARE] = 4u;
    v->identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
}

TEST_CASE(board_4_states_follow_the_controller)
{
    node_srv_view_t v;
    board4(&v);
    CHECK(nsr_rsn9(&v));
    v.power[LINK_PW_STATE] = LINK_PW_STATE_OFF;
    CHECK_EQ(nsr_state(&v), NSR_OFF);
    v.power[LINK_PW_STATE] = LINK_PW_STATE_RUN;
    CHECK_EQ(nsr_state(&v), NSR_ON);
    v.power[LINK_PW_STATE] = LINK_PW_STATE_FAULT;
    CHECK_EQ(nsr_state(&v), NSR_FAULT);
    for (uint16_t st = 1u; st < LINK_PW_STATE_RUN; ++st) {
        v.power[LINK_PW_STATE] = st;
        CHECK_EQ(nsr_state(&v), NSR_STARTING);
    }
    v.power[LINK_PW_STATE] = 9u;               /* HOLD: retrying */
    CHECK_EQ(nsr_state(&v), NSR_STARTING);
    /* Before 4.44 board 4 has no STATE: read as board 3. */
    v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL - 1u;
    CHECK(!nsr_rsn9(&v));
    v.power[LINK_PW_RAIL] = 1u;
    CHECK_EQ(nsr_state(&v), NSR_ON);
}

TEST_CASE(board_3_states_and_trip_words)
{
    node_srv_view_t v;
    char b[40];
    memset(&v, 0, sizeof v);
    v.board = 3u;
    v.identity[LINK_ID_PROTOCOL_MINOR] = 41u;
    CHECK_EQ(nsr_state(&v), NSR_OFF);
    CHECK_EQ(nsr_why(&v, b, sizeof b), 0u);
    v.power[LINK_PW_RAIL] = 1u;
    CHECK_EQ(nsr_state(&v), NSR_ON);
    v.power[LINK_PW_RAIL] = 0u;
    v.power[LINK_PW_TRIPPED] = (uint16_t)(LINK_PW_TRIP_CF(2) | LINK_PW_TRIP_CRIT_N);
    CHECK_EQ(nsr_state(&v), NSR_FAULT);
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "OVERCURRENT S3, CRIT ALERT");
    v.power[LINK_PW_TRIPPED] = LINK_PW_TRIP_THERMAL;
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "SWITCH THERMAL");
    v.power[LINK_PW_TRIPPED] = LINK_PW_TRIP_LIMIT;
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "SENSE LIMIT");
    CHECK_EQ(nsr_reason_port(&v), -1);
    CHECK_EQ(nsr_why(&v, b, 8u), 0u);
}

TEST_CASE(board_4_names_every_reason_and_the_port_where_the_page_has_it)
{
    node_srv_view_t v;
    char b[40];
    board4(&v);
    v.power[LINK_PW_STATE] = LINK_PW_STATE_FAULT;
    for (unsigned r = 1u; r < LINK_PW_REASON_COUNT; ++r) {
        v.power[LINK_PW_REASON] = (uint16_t)r;
        (void)nsr_why(&v, b, sizeof b);
        if (r != LINK_PW_REASON_CRIT && r != LINK_PW_REASON_PORT_MISSING) {
            CHECK_STR_EQ(b, link_pw_reason_name(r));
            CHECK_EQ(nsr_reason_port(&v), -1);
        }
    }
    v.power[LINK_PW_REASON] = LINK_PW_REASON_NONE;
    CHECK_EQ(nsr_why(&v, b, sizeof b), 0u);
    v.power[LINK_PW_REASON] = 27u;             /* past the table */
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "?");
    /* 25 names no port on the page: the session's port is not on it. */
    v.power[LINK_PW_REASON] = LINK_PW_REASON_PORT_LIVE;
    v.power[LINK_PW_PORT_WANT] = 0x0004u;
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "PORT STILL LIVE");
    v.power[LINK_PW_REASON] = LINK_PW_REASON_INA_LOST;
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "INA LOST");
    /* 24: the port wanted that the port check did not find. */
    v.power[LINK_PW_REASON] = LINK_PW_REASON_PORT_MISSING;
    v.power[LINK_PW_CHECK] = (uint16_t)(LINK_PW_CK_CHECKED | 0x00FFu);
    v.power[LINK_PW_PORT_WANT] = 0x0101u;
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "PORT NOT FOUND S9");
    CHECK_EQ(nsr_reason_port(&v), 8);
    v.power[LINK_PW_CHECK] = 0x00FFu;          /* the check has not run */
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "PORT NOT FOUND");
    /* CRIT: the channel whose alert flag tripped. */
    v.power[LINK_PW_REASON] = LINK_PW_REASON_CRIT;
    v.power[LINK_PW_TRIPPED] = (uint16_t)(LINK_PW_TRIP_RAIL | LINK_PW_TRIP_CRIT_N
                                          | LINK_PW_TRIP_CF(2));
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "CRIT S3");
    v.power[LINK_PW_TRIPPED] = LINK_PW_TRIP_RAIL;
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "CRIT");
    /* An OFF rail keeps the last reason. */
    v.power[LINK_PW_STATE] = LINK_PW_STATE_OFF;
    v.power[LINK_PW_REASON] = LINK_PW_REASON_PORT_LIVE;
    CHECK_EQ(nsr_state(&v), NSR_OFF);
    (void)nsr_why(&v, b, sizeof b);
    CHECK_STR_EQ(b, "PORT STILL LIVE");
}

TEST_CASE(a_refused_on_shows_why)
{
    node_srv_view_t v;
    char b[48];
    board4(&v);
    v.pw_result = NODE_SRV_PWR_TAKEN;
    CHECK_EQ(nsr_note(&v), -1);
    CHECK_EQ(nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b), 0u);
    CHECK_STR_EQ(b, "");
    v.pw_result = NODE_SRV_PWR_REFUSED;
    v.pw_what = NODE_SRV_PW_RAIL;
    static const struct {
        uint8_t why;
        const char *en;
        const char *de;
    } k_why[] = {
        { NODE_SRV_PW_NO_PANEL, "REFUSED: NO PANEL", "ABGELEHNT: KEIN PANEL" },
        { NODE_SRV_PW_STOP, "REFUSED: STOP LATCHED", "ABGELEHNT: STOP GESETZT" },
        { NODE_SRV_PW_NO_IOMCU, "REFUSED: NO IOMCU, CHECK CABLE", "ABGELEHNT: KEIN IOMCU, PRÜFE KABEL" },
        { NODE_SRV_PW_OFF_OWED, "REFUSED: OUTPUTS GOING OFF",
          "ABGELEHNT: AUSGÄNGE GEHEN AUS" },
    };
    for (size_t i = 0; i < sizeof k_why / sizeof k_why[0]; ++i) {
        v.pw_why = k_why[i].why;
        (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
        CHECK_STR_EQ(b, k_why[i].en);
        (void)nsr_note_text(&v, RCNODE_LANG_DE, b, sizeof b);
        CHECK_STR_EQ(b, k_why[i].de);
    }
    v.pw_result = NODE_SRV_PWR_NACK;
    v.pw_nack = LINK_NACK_NOT_ARMED;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: CHECK HEARTBEAT, STOP");
    /* Board 4's RAIL 1 refused: REASON says why. */
    v.pw_nack = LINK_NACK_BAD_VALUE;
    v.power[LINK_PW_REASON] = LINK_PW_REASON_NO_SWITCHES;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: PORT SWITCHES NOT FITTED");
    /* Without a REASON (none set, or read before the refusal): a throttle
     * or a BEC on an active port. */
    v.power[LINK_PW_REASON] = LINK_PW_REASON_NONE;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: THROTTLE OR BEC ON A PORT");
    (void)nsr_note_text(&v, RCNODE_LANG_DE, b, sizeof b);
    CHECK_STR_EQ(b, "ABGELEHNT: GAS ODER BEC AN EINEM PORT");
    v.power[LINK_PW_REASON] = LINK_PW_REASON_NO_SWITCHES;
    v.pw_nack = LINK_NACK_BUSY;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: IOMCU BUSY, TRY AGAIN");
    v.pw_nack = LINK_NACK_BAD_PAGE;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: NOT ON THIS BOARD");
    /* A port's new bit refused: a throttle or a BEC on it. */
    v.pw_what = 1u << 2;
    v.pw_nack = LINK_NACK_BAD_VALUE;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: THROTTLE OR BEC ON S3");
    (void)nsr_note_text(&v, RCNODE_LANG_DE, b, sizeof b);
    CHECK_STR_EQ(b, "ABGELEHNT: GAS ODER BEC AN S3");
    /* Board 3's RAIL 1 before the critical limits: BUSY. */
    v.board = 3u;
    v.identity[LINK_ID_PROTOCOL_MINOR] = 41u;
    v.pw_what = NODE_SRV_PW_RAIL;
    v.pw_nack = LINK_NACK_BUSY;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: SET LIMITS ON PANEL");
    v.pw_nack = LINK_NACK_BAD_VALUE;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: THROTTLE OR BEC ON A PORT");
    /* The PD mini's step. */
    v.pw_what = NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY;
    v.pw_nack = LINK_NACK_BAD_VALUE;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: CHECK PD MINI INPUT");
    v.pw_nack = LINK_NACK_BUSY;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: IOMCU BUSY, TRY AGAIN");
    v.pw_nack = LINK_NACK_NOT_ARMED;
    v.beat = true;                             /* the heartbeat runs: unsaved */
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: SAVE PD MINI ON PANEL");
    (void)nsr_note_text(&v, RCNODE_LANG_DE, b, sizeof b);
    CHECK_STR_EQ(b, "ABGELEHNT: PD MINI AM PANEL SICHERN");
    v.beat = false;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: CHECK HEARTBEAT, STOP");
    v.pw_result = NODE_SRV_PWR_REFUSED;
    v.pw_why = NODE_SRV_PW_NO_SUPPLY;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: NO PD MINI, CHECK WIRES");
    v.pw_why = NODE_SRV_PW_SUPPLY_UNSET;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: SET PD MINI ON PANEL");
    v.pw_result = NODE_SRV_PWR_TIMEOUT;
    v.supply[LINK_SP_SET_MV] = 6000u;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: PD MINI NOT AT 6.00V");
    (void)nsr_note_text(&v, RCNODE_LANG_DE, b, sizeof b);
    CHECK_STR_EQ(b, "ABGELEHNT: PD MINI NICHT BEI 6.00V");
    v.pw_result = NODE_SRV_PWR_SUPPLY_OFF;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: PD MINI WENT OFF");
    v.pw_result = NODE_SRV_PWR_NO_ANSWER;
    (void)nsr_note_text(&v, RCNODE_LANG_EN, b, sizeof b);
    CHECK_STR_EQ(b, "REFUSED: NO ANSWER, TRY AGAIN");
    CHECK_EQ(nsr_note_text(&v, RCNODE_LANG_EN, b, 16u), 0u);
}

int main(void)
{
    RUN(an_on_needs_a_linked_panel_and_the_iomcu);
    RUN(an_on_is_refused_with_a_stop_or_the_iomcu_lost);
    RUN(the_gate_holds_across_the_clock_wrap);
    RUN(an_on_on_its_way_ends_with_a_stop_or_a_loss);
    RUN(an_off_pressed_ends_an_on_on_its_way);
    RUN(the_screens_off_gives_way_to_the_all_off_writes_and_control);
    RUN(an_off_from_the_screen_goes_before_every_read);
    RUN(board_4_states_follow_the_controller);
    RUN(board_3_states_and_trip_words);
    RUN(board_4_names_every_reason_and_the_port_where_the_page_has_it);
    RUN(a_refused_on_shows_why);
    return test_summary("node_srv_power");
}
