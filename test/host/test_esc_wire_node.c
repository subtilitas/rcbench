/**
 * @file
 * @brief MOTOR & ESC > PROGRAM's ESC wire page on a servo node port
 *         (shared/ui/prog_esc/esc_wire_node.c and its hooks in esc_wire_panel.c
 *         and esc_wire_edit.c): the node port's name in English and German,
 *         every reason CONNECT is refused, the refusal of a SWITCHED supply
 *         that would switch the node's other ports off, the PORT row's node
 *         entries after the local targets, and a CONNECT that sends nothing
 *         while a reason holds and an OPEN of the node port when none does.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_wire_int.h"
#include "esc_wire_rig.h"

#include "esc_wire_node.h"
#include "link_pages_esc.h"
#include "port_picks.h"
#include "link_pages_power.h"
#include "port_ref.h"
#include "rio_esc.h"
#include "srvn_screen.h"
#include "../../shared/ui/prog_esc/esc_wire_node_test.h"

/** @brief The node's view as the frame task hands it on. */
static srv_view_t g_v;

/** @brief A fresh frame from a board 4 node with ports @p on on, its rail
 *         set to @p set_mv (0 not read). */
static void view(uint16_t on, uint16_t set_mv)
{
    memset(&g_v, 0, sizeof(g_v));
    g_v.fresh = true;
    g_v.f.board = 4u;
    g_v.f.port_on = on;
    g_v.pw_fresh = set_mv != 0u;
    g_v.pw.set_mv = set_mv;
    srvn_screen_set_view(&g_v, 0u);
}

/** @brief The node half's judgment: ESC wire's @p why with node ports
 *         @p pins, YGE's the same. */
static void judge(uint8_t why, bool held, uint16_t pins)
{
    const esc_wire_node_judge_t j = { why, held, pins };
    esc_wire_node_set(&j, &j, 4u);
}

/** @brief Nothing picked, nothing judged. */
static void node_clear(void)
{
    esc_wire_node_pick(false, 0u);
    esc_wire_node_pick(true, 0u);
    judge(RIO_ESC_NO_NODE, false, 0u);
    view(0u, 0u);
}

TEST_CASE(the_node_port_is_named_and_picked)
{
    char name[16] = "";

    node_clear();
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(esc_wire_node_name(3u, name, sizeof(name)), "NODE S3");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(esc_wire_node_name(3u, name, sizeof(name)), "MODUL S3");
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(esc_wire_node_name(0u, name, sizeof(name)), "");
    CHECK_STR_EQ(esc_wire_node_name(10u, name, sizeof(name)), "");
    CHECK(esc_wire_node_name(3u, NULL, 4u) == NULL);
    CHECK(esc_wire_node_name(3u, name, 0u) == name);
    esc_wire_node_pick(false, 9u);
    CHECK_EQ(esc_wire_node_k(false), 9u);
    CHECK_EQ(esc_wire_node_k(true), 0u);
    esc_wire_node_pick(false, 10u);
    CHECK_EQ(esc_wire_node_k(false), 0u);
    judge(RIO_ESC_OK, true, 0x0104u);
    CHECK_EQ(esc_wire_node_offered(false), 0x0104u);
    CHECK(esc_wire_node_held(true));
    esc_wire_node_set(NULL, NULL, 0u);
    CHECK_EQ(esc_wire_node_offered(true), 0x0104u);
    bool warn = true;
    CHECK(!esc_wire_node_target_text(false, name, sizeof(name), &warn));
    CHECK(!warn);
}

TEST_CASE(every_reason_names_the_port)
{
    static const struct {
        uint8_t why;
        ui_text_id_t esc;
        ui_text_id_t yge;
    } k_why[] = {
        { RIO_ESC_NO_TUNNEL, TX_PNP_WHY_TUNNEL, TX_PNP_WHY_TUNNEL },
        { RIO_ESC_NO_SNAP, TX_PNP_WHY_SNAP, TX_PNP_WHY_SNAP },
        { RIO_ESC_NO_PIN, TX_EWN_WHY_NO_ESC, TX_PNP_WHY_NO_PORT },
        { RIO_ESC_BEC, TX_PNP_WHY_BEC, TX_PNP_WHY_BEC },
        { RIO_ESC_STOPPED, TX_PNP_WHY_STOPPED, TX_PNP_WHY_STOPPED },
        { RIO_ESC_LOCAL_ARMED, TX_PNP_WHY_ARMED, TX_PNP_WHY_ARMED },
        { RIO_ESC_NODE_ARMED, TX_PNP_WHY_NODE_ARMED, TX_PNP_WHY_NODE_ARMED },
        { RIO_ESC_OTHER_HELD, TX_EWN_WHY_OTHER, TX_EWN_WHY_OTHER },
        { RIO_ESC_OFF_LATE, TX_PNP_WHY_OFF_LATE, TX_PNP_WHY_OFF_LATE },
    };
    char want[96];
    char name[16] = "";
    bool warn = false;

    node_clear();
    /* A local target: never a node reason. */
    judge(RIO_ESC_STOPPED, false, 0u);
    CHECK(esc_wire_node_why(false) == NULL);
    esc_wire_node_pick(false, 3u);
    esc_wire_node_pick(true, 3u);
    for (size_t i = 0u; i < sizeof(k_why) / sizeof(k_why[0]); ++i) {
        judge(k_why[i].why, false, 0u);
        snprintf(want, sizeof(want), ui_tr(k_why[i].esc), "NODE S3");
        CHECK_STR_EQ(esc_wire_node_why(false), want);
        snprintf(want, sizeof(want), ui_tr(k_why[i].yge), "NODE S3");
        CHECK_STR_EQ(esc_wire_node_why(true), want);
        CHECK(esc_wire_node_target_text(false, name, sizeof(name), &warn));
        CHECK_STR_EQ(name, "NODE S3");
        CHECK(warn);
    }
    judge(RIO_ESC_NOT_BOARD, false, 0u);
    esc_wire_node_set(NULL, NULL, 3u);
    snprintf(want, sizeof(want), TR(PREF_NOT_BOARD), "NODE S3", 3u);
    CHECK_STR_EQ(esc_wire_node_why(false), want);
    /* Held: never refused; OK and NO_NODE: taken. */
    judge(RIO_ESC_STOPPED, true, 0u);
    CHECK(esc_wire_node_why(false) == NULL);
    CHECK(esc_wire_node_refusal(false, true, 7400u) == NULL);
    judge(RIO_ESC_OK, false, 0u);
    CHECK(esc_wire_node_why(false) == NULL);
    CHECK(esc_wire_node_target_text(false, name, sizeof(name), &warn));
    CHECK(!warn);
    CHECK(esc_wire_node_target_text(false, name, sizeof(name), NULL));
    judge(RIO_ESC_NO_NODE, false, 0u);
    CHECK(esc_wire_node_why(false) == NULL);
}

TEST_CASE(a_switched_supply_that_switches_other_ports_off_is_refused)
{
    char want[96];

    node_clear();
    esc_wire_node_pick(false, 3u);
    esc_wire_node_pick(true, 3u);
    judge(RIO_ESC_OK, false, 0u);
    /* No other port on: taken at any voltage. */
    view((uint16_t)(1u << 2), 6000u);
    CHECK(esc_wire_node_refusal(false, true, 7400u) == NULL);
    /* S1 and S9 on, the rail at 6.00V. */
    view((uint16_t)((1u << 0) | (1u << 2) | (1u << 8)), 6000u);
    snprintf(want, sizeof(want), TR(EWN_ASK_REFUSED),
             "ESC AT 7.40V SWITCHES S1, S9 OFF");
    CHECK_STR_EQ(esc_wire_node_refusal(false, true, 7400u), want);
    snprintf(want, sizeof(want), TR(EWN_ASK_REFUSED),
             "YGE AT 7.40V SWITCHES S1, S9 OFF");
    CHECK_STR_EQ(esc_wire_node_refusal(true, true, 7400u), want);
    /* At the set point, or BY HAND: taken. */
    CHECK(esc_wire_node_refusal(false, true, 6000u) == NULL);
    CHECK(esc_wire_node_refusal(false, false, 7400u) == NULL);
    /* The set point not read: refused at any voltage. */
    view((uint16_t)(1u << 0), 0u);
    CHECK(esc_wire_node_refusal(false, true, 6000u) != NULL);
    /* A reason of the node half comes first. */
    judge(RIO_ESC_STOPPED, false, 0u);
    snprintf(want, sizeof(want), TR(PNP_WHY_STOPPED), "NODE S3");
    CHECK_STR_EQ(esc_wire_node_refusal(false, true, 7400u), want);
    /* A local target: nothing here. */
    esc_wire_node_pick(false, 0u);
    CHECK(esc_wire_node_refusal(false, true, 7400u) == NULL);
}

TEST_CASE(the_port_row_lists_node_ports_after_the_local_targets)
{
    char text[32];

    session_up(up_am_rig);
    node_clear();
    judge(RIO_ESC_OK, false, (uint16_t)((1u << 2) | (1u << 8)));
    ewp_connect_row(0);
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_TARGET);
    CHECK_EQ(ewp_s.t.ch_count, 4);
    CHECK_STR_EQ(ewp_s.t.ch_labels[2], "NODE S3");
    CHECK_STR_EQ(ewp_s.t.ch_labels[3], "NODE S9");
    CHECK_EQ(ewp_s.t.ch_values[2], ESC_WIRE_NODE_CHOICE + 3);
    /* The node port picked: the PORT row names it, and the session's GPIO
     * is not one of this bench's. */
    ewp_choice_done(2);
    CHECK_EQ(esc_wire_node_k(false), 3u);
    CHECK(!esc_wire_panel_target_text(text, sizeof(text)));
    CHECK_STR_EQ(text, "NODE S3");
    CHECK_EQ(esc_wire_pages.pin(), (uint8_t)PROG_REG_NO_PIN);
    esc_prog_connect_t c;
    ewp_connect_values(&c);
    CHECK_EQ(c.target, (uint16_t)(ESC_PROG_TARGET_NODE | 3u));
    /* A local target picked again clears it. */
    ewp_connect_row(0);
    ewp_choice_done(1);
    CHECK_EQ(esc_wire_node_k(false), 0u);
    CHECK_EQ(ewp_s.target_at, 1u);
    ewp_connect_values(&c);
    CHECK_EQ(c.target, LINK_EW_TARGET_PORT);
    node_clear();
}

/* On the carrier the list runs J2-1 to J2-4, then J1-1 to J1-4, whatever the
 * order the IOmcu's binding has, and CONNECT takes that plug's target. */
TEST_CASE(a_row_of_the_port_list_is_its_plug)
{
    static const uint8_t k_j2[4] = { 1u, 2u, 4u, 5u };
    static const uint8_t k_slot[4] = { 5u, 4u, 2u, 1u };  /* slots 1 to 4 */
    session_up(up_am_rig);
    node_clear();
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        esc_wire_target_t t[8];
        pick_carrier(rev);
        for (unsigned i = 0u; i < 4u; ++i) {
            t[i] = (esc_wire_target_t){ (uint16_t)i, k_slot[i] };
            t[4u + i] = (esc_wire_target_t){
                (uint16_t)(LINK_EW_TARGET_PORT | i), pick_gpio(i + 1u) };
        }
        esc_wire_panel_set_targets(t, 8u, true);
        for (int row = 0; row < 8; ++row) {
            char want[24];
            esc_prog_connect_t c;
            ewp_connect_row(0);
            CHECK_EQ(ewp_s.t.ch_count, 8);
            if (row < 4) {
                (void)snprintf(want, sizeof(want), "J2-%d", row + 1);
            } else {
                (void)snprintf(want, sizeof(want), "J1-%d PROG PORT", row - 3);
            }
            CHECK_STR_EQ(ewp_s.t.ch_labels[row], want);
            ewp_choice_done(row);
            ewp_connect_values(&c);
            const bool port = (c.target & LINK_EW_TARGET_PORT) != 0u;
            const unsigned at = c.target & 3u;
            CHECK_EQ(port, row >= 4);
            CHECK_EQ(port ? pick_gpio(at + 1u) : k_slot[at],
                     row < 4 ? k_j2[row] : k_pick_j1[rev - 1u][row - 4]);
        }
    }
    pick_done();
}

/** @brief @p s of a hold of CONNECT, the feed kept as it is. */
static void hold_hand(float s)
{
    const gfx_rect_t r = esc_wire_panel_hold_rect();
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(r.y + r.h / 2), .strength = 40 } };

    CHECK(r.w > 0);
    esc_wire_pages.event(&e);
    for (float t = 0.0f; t < s; t += 0.005f) {
        esc_wire_panel_feed(&g_f);
        esc_wire_pages.tick(0.005f);
    }
    e.type = TOUCH_EVENT_UP;
    esc_wire_pages.event(&e);
    esc_wire_pages.tick(0.005f);
}

TEST_CASE(connect_on_a_refused_node_port_sends_nothing)
{
    static esc_prog_cmd_t c;
    char want[96];

    session_up(up_am_rig);
    node_clear();
    judge(RIO_ESC_NODE_ARMED, false, (uint16_t)(1u << 2));
    esc_wire_node_pick(false, 3u);
    g_hand = true;
    hold_hand(2.2f);
    snprintf(want, sizeof(want), TR(PNP_WHY_NODE_ARMED), "NODE S3");
    CHECK_STR_EQ(esc_wire_panel_message(), want);
    CHECK(!esc_wire_panel_next_cmd(&c));
    /* No reason: CONNECT opens the node port. */
    judge(RIO_ESC_OK, false, (uint16_t)(1u << 2));
    hold_hand(2.2f);
    CHECK(esc_wire_panel_next_cmd(&c));
    CHECK_EQ(c.h.kind, PROG_CMD_OPEN);
    CHECK_EQ(c.target, (uint16_t)(ESC_PROG_TARGET_NODE | 3u));
    g_hand = false;
    node_clear();
}

/* Eight local targets and all nine node ports: 17 entries in three
 * columns, every one reachable, none over another or the CANCEL. */
TEST_CASE(the_port_row_keeps_every_node_port_reachable)
{
    esc_wire_target_t t[ESC_WIRE_TARGETS] = { 0 };

    session_up(up_am_rig);
    node_clear();
    for (unsigned i = 0u; i < ESC_WIRE_TARGETS; ++i) {
        t[i].target = (uint16_t)i;
        t[i].gpio = (uint8_t)i;
    }
    esc_wire_panel_set_targets(t, ESC_WIRE_TARGETS, true);
    judge(RIO_ESC_OK, false, 0x01FFu);
    ewp_connect_row(0);
    CHECK_EQ(ewp_s.t.ch_count, 17);
    CHECK_STR_EQ(ewp_s.t.ch_labels[8], "NODE S1");
    CHECK_STR_EQ(ewp_s.t.ch_labels[16], "NODE S9");
    const gfx_rect_t cancel = ef_cancel_rect(&ewp_s.t);
    for (int i = 0; i < ewp_s.t.ch_count; ++i) {
        const gfx_rect_t a = ef_choice_rect(&ewp_s.t, i);
        CHECK(a.x >= ewp_s.t.area.x && a.x + a.w <= ewp_s.t.area.x + ewp_s.t.area.w);
        CHECK(a.y + a.h <= cancel.y);
        CHECK(a.w >= 200);
        for (int j = i + 1; j < ewp_s.t.ch_count; ++j) {
            const gfx_rect_t b = ef_choice_rect(&ewp_s.t, j);
            CHECK(a.x + a.w <= b.x || b.x + b.w <= a.x
                  || a.y + a.h <= b.y || b.y + b.h <= a.y);
        }
    }
    /* A tap on the last picks NODE S9. */
    ew_tap(ef_choice_rect(&ewp_s.t, 16));
    CHECK_EQ(esc_wire_node_k(false), 9u);
    /* At 14 entries the list keeps its two columns. */
    esc_wire_panel_set_targets(t, 5u, true);
    ewp_connect_row(0);
    CHECK_EQ(ewp_s.t.ch_count, 14);
    CHECK_EQ(ef_choice_rect(&ewp_s.t, 7).x, ef_choice_rect(&ewp_s.t, 13).x);
    CHECK(ef_choice_rect(&ewp_s.t, 7).w > 400);
    node_clear();
}

/* A node port takes the node rail's limits, not the SUPPLY screen's: with
 * SUPPLY capped at 5.00V 0.80A the node port's rows go to 8.40V and 3.00A,
 * the model takes 7.40V with no current limit; a local target keeps
 * SUPPLY's. */
TEST_CASE(a_node_port_takes_the_node_rails_limits)
{
    session_up(up_am_rig);
    node_clear();
    supply_caps_t caps = SUPPLY_CAPS_PPS_DEFAULT;
    caps.v_max = 5.0f;
    caps.i_max = 0.8f;
    supply_screen_set_caps(&caps);
    uint16_t mv = 0u, ma = 0u;
    esc_wire_node_limits(false, &mv, &ma);
    CHECK_EQ(mv, 5000u);
    CHECK_EQ(ma, 800u);
    CHECK(esc_wire_node_caps(true).v_max < 5.01f);
    esc_wire_node_pick(false, 3u);
    esc_wire_node_limits(false, &mv, &ma);
    CHECK_EQ(mv, 8400u);
    CHECK_EQ(ma, 0u);
    esc_wire_node_limits(false, NULL, NULL);
    const supply_caps_t n = esc_wire_node_caps(false);
    CHECK(n.v_max > 8.39f && n.v_max < 8.41f);
    CHECK(n.v_min > 0.79f && n.v_min < 0.81f);
    CHECK(n.i_max > 2.99f && n.i_max < 3.01f);
    CHECK(esc_wire_node_caps(true).v_max < 5.01f);
    esc_wire_node_pick(true, 3u);
    CHECK(esc_wire_node_caps(true).i_max > 2.99f);
    /* The feed hands the model the node's limits: 7.40V is in range. */
    esc_wire_panel_feed(&g_f);
    CHECK_EQ(ewp_s.prog.s.limit_mv, 8400u);
    CHECK_EQ(ewp_s.prog.s.limit_ma, 0u);
    /* The VOLTAGE row's keypad opens on the node's range. */
    ewp_connect_row(2);
    CHECK_EQ(ewp_s.t.kp_what, EF_KP_VOLT);
    caps = (supply_caps_t)SUPPLY_CAPS_PPS_DEFAULT;
    supply_screen_set_caps(&caps);
    node_clear();
}

/* SUPPLY's set point is a local session's; a node port's session keeps
 * its own values, inside the node rail's range, as SUPPLY moves. */
TEST_CASE(a_node_port_session_does_not_follow_supply)
{
    session_up(up_am_rig);
    node_clear();
    ewp_s.t.supply_typed = false;
    supply_screen_adopt(12.0f, 2.0f);
    esc_wire_panel_feed(&g_f);
    CHECK_EQ(ewp_s.t.mv, 12000u);
    CHECK_EQ(ewp_s.t.ma, 2000u);
    esc_wire_node_pick(false, 3u);
    esc_wire_panel_feed(&g_f);
    CHECK_EQ(ewp_s.t.mv, (uint16_t)LINK_PW_MV_MAX);
    CHECK_EQ(ewp_s.t.ma, 2000u);
    supply_screen_adopt(6.0f, 1.0f);
    esc_wire_panel_feed(&g_f);
    CHECK_EQ(ewp_s.t.mv, (uint16_t)LINK_PW_MV_MAX);
    CHECK_EQ(ewp_s.t.ma, 2000u);
    /* Back on a local target, SUPPLY's values again. */
    esc_wire_node_pick(false, 0u);
    esc_wire_panel_feed(&g_f);
    CHECK_EQ(ewp_s.t.mv, 6000u);
    CHECK_EQ(ewp_s.t.ma, 1000u);
    /* Below the node rail's floor reads the floor; NULL does nothing. */
    uint16_t mv = 100u, ma = 1u;
    esc_wire_node_pick(true, 3u);
    esc_wire_node_untyped(true, &mv, &ma);
    CHECK_EQ(mv, (uint16_t)LINK_PW_MV_MIN);
    CHECK_EQ(ma, (uint16_t)PROG_SUPPLY_MIN_MA);
    esc_wire_node_untyped(true, NULL, &ma);
    node_clear();
}

int main(void)
{
    RUN(the_node_port_is_named_and_picked);
    RUN(every_reason_names_the_port);
    RUN(a_switched_supply_that_switches_other_ports_off_is_refused);
    RUN(the_port_row_lists_node_ports_after_the_local_targets);
    RUN(a_row_of_the_port_list_is_its_plug);
    RUN(connect_on_a_refused_node_port_sends_nothing);
    RUN(the_port_row_keeps_every_node_port_reachable);
    RUN(a_node_port_takes_the_node_rails_limits);
    RUN(a_node_port_session_does_not_follow_supply);
    return test_summary("esc_wire_node");
}
