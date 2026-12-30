/**
 * @file
 * @brief MOTOR & ESC > PROGRAM's YGE page on a servo node port (the hooks of
 *         shared/ui/prog_esc/esc_wire_node.c in yge_panel.c and
 *         yge_panel_edit.c): the PORT row's node entries after the local ports,
 *         the pick, the OPEN's node port the model takes, and a CONNECT that
 *         sends nothing while a reason holds.
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_panel_rig.h"

#include "esc_wire_node.h"
#include "link_pages_yge.h"
#include "rio_esc.h"
#include "supply_screen.h"
#include "ui_board.h"

#include "port_picks.h"

/** @brief The node half's judgment of both pages. */
static void judge(uint8_t why, uint16_t pins)
{
    const esc_wire_node_judge_t j = { why, false, pins };
    esc_wire_node_set(&j, &j, 4u);
}

TEST_CASE(the_port_row_lists_node_ports_after_the_local_ports)
{
    char text[32];
    yge_prog_connect_t c;

    session_up();
    judge(RIO_ESC_OK, (uint16_t)(1u << 4));
    ygp_connect_row(YGP_C_PORT);
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_TARGET);
    CHECK_EQ(ygp_s.t.ch_count, 5);
    CHECK_STR_EQ(ygp_s.t.ch_labels[4], "NODE S5");
    ygp_choice_done(4);
    CHECK_EQ(esc_wire_node_k(true), 5u);
    CHECK(!yge_panel_target_text(text, sizeof(text)));
    CHECK_STR_EQ(text, "NODE S5");
    CHECK_EQ(yge_pages.pin(), (uint8_t)PROG_REG_NO_PIN);
    ygp_connect_values(&c);
    CHECK_EQ(c.port, (uint8_t)(YGE_PROG_PORT_NODE + 5u));
    CHECK(YGE_PROG_IS_NODE(c.port));
    CHECK(!YGE_PROG_IS_NODE(YGE_PROG_PORT_NODE));
    CHECK(!YGE_PROG_IS_NODE(YGE_PROG_PORT_NODE + 10u));
    /* The model takes a node port's OPEN, and no other port above 3. */
    static yge_prog_t m;
    yge_prog_init(&m);
    m.f.rd.phase = PAGE_REQ_READY;
    c.port = (uint8_t)(YGE_PROG_PORT_NODE + 10u);
    CHECK_EQ(yge_prog_connect(&m, &c), PROG_MSG_RANGE);
    c.port = (uint8_t)(YGE_PROG_PORT_NODE + 5u);
    CHECK_EQ(yge_prog_connect(&m, &c), PROG_MSG_NONE);
    /* The line of the session names the node's port, not its GPIO, whatever
     * the bench has on that number. */
    ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
    rbmod_told();
    ygp_s.prog.f.rd.known = true;
    ygp_s.prog.f.rd.gpio = 13u;
    ygp_s.prog.f.rd.line = LINK_YGE_LINE_LISTEN;
    ygp_line_text(text, sizeof(text));
    CHECK_STR_EQ(text, "NODE S5 LISTENING");
    esc_wire_node_pick(true, 0u);
    ygp_line_text(text, sizeof(text));
    CHECK_STR_EQ(text, "J1-3 LISTENING");
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
    ygp_line_text(text, sizeof(text));
    CHECK_STR_EQ(text, "GPIO 13 LISTENING");
    esc_wire_node_pick(true, 5u);
    /* A local port picked again clears it. */
    ygp_connect_row(YGP_C_PORT);
    ygp_choice_done(2);
    CHECK_EQ(esc_wire_node_k(true), 0u);
    CHECK_EQ(ygp_s.port, 2u);
    esc_wire_node_pick(true, 0u);
}

/* Row n of the PORT list is J1-n, and OPEN takes that plug's port. */
TEST_CASE(a_row_of_the_port_list_is_its_plug)
{
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        session_up();
        pick_carrier(rev);
        for (int row = 0; row < 4; ++row) {
            char want[24];
            yge_prog_connect_t c;
            ygp_connect_row(YGP_C_PORT);
            (void)snprintf(want, sizeof(want), "J1-%d PROG PORT", row + 1);
            CHECK_STR_EQ(ygp_s.t.ch_labels[row], want);
            ygp_choice_done(row);
            ygp_connect_values(&c);
            CHECK_EQ(pick_gpio(c.port + 1u), k_pick_j1[rev - 1u][row]);
        }
    }
    pick_done();
}

/* The PORT list closes when what names a port moves. */
TEST_CASE(the_port_list_closes_when_a_name_moves)
{
    session_up();
    ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
    rbmod_told();
    ygp_connect_row(YGP_C_PORT);
    CHECK_STR_EQ(ygp_s.t.ch_labels[0], "J1-1 PROG PORT");
    ygp_tick(0.025f);
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_TARGET);
    rbmod_untold(BOARD_REV_NONE);
    ygp_tick(0.025f);
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_NONE);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

TEST_CASE(connect_on_a_refused_node_port_sends_nothing)
{
    char want[96];

    session_up();
    judge(RIO_ESC_NO_TUNNEL, (uint16_t)(1u << 4));
    esc_wire_node_pick(true, 5u);
    bool warn = false;
    char text[32];
    warn = yge_panel_target_text(text, sizeof(text));
    CHECK(warn);
    CHECK(ygp_hold_why() != NULL);              /* the button is grey */
    yg_tap(yge_panel_hold_rect());              /* the press names it */
    snprintf(want, sizeof(want), TR(PNP_WHY_TUNNEL), "NODE S5");
    CHECK_STR_EQ(yge_panel_message(), want);
    yg_hold_ms(2100u);
    CHECK_STR_EQ(yge_panel_message(), want);
    CHECK(!yge_panel_holds_port());
    esc_wire_node_pick(true, 0u);
    judge(RIO_ESC_NO_NODE, 0u);
}

/* A node port's session keeps its own values as SUPPLY moves. */
TEST_CASE(a_node_port_session_does_not_follow_supply)
{
    session_up();
    ygp_s.t.supply_typed = false;
    supply_screen_adopt(6.0f, 1.0f);
    yge_panel_feed(&g_f);
    CHECK_EQ(ygp_s.t.mv, 6000u);
    esc_wire_node_pick(true, 5u);
    supply_screen_adopt(7.0f, 1.5f);
    yge_panel_feed(&g_f);
    CHECK_EQ(ygp_s.t.mv, 6000u);
    CHECK_EQ(ygp_s.t.ma, 1000u);
    esc_wire_node_pick(true, 0u);
    yge_panel_feed(&g_f);
    CHECK_EQ(ygp_s.t.mv, 7000u);
    CHECK_EQ(ygp_s.t.ma, 1500u);
}

int main(void)
{
    RUN(the_port_row_lists_node_ports_after_the_local_ports);
    RUN(a_row_of_the_port_list_is_its_plug);
    RUN(the_port_list_closes_when_a_name_moves);
    RUN(connect_on_a_refused_node_port_sends_nothing);
    RUN(a_node_port_session_does_not_follow_supply);
    return test_summary("yge_panel_node");
}
