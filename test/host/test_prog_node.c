/**
 * @file
 * @brief The KST and HITEC screens on a servo node port
 *         (shared/ui/servo_node/prog_node.c) and their READY card
 *         (servo_prog_ready.c): the port's name in English and German, every
 *         reason CONNECT is refused, the ask before a session at another
 *         voltage switches the node's other ports off, and the card's PORT and
 *         supply rows with the supply row's OFF reaching the SERVO NODE
 *         screen's request queue.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_screen_rig.h"

#include "esc_wire_node.h"
#include "esc_wire_panel.h"
#include "hitec_panel.h"
#include "kst_panel.h"
#include "port_ref.h"
#include "ready_judge.h"
#include "prog_node.h"
#include "rio_prog.h"
#include "servo_ready_int.h"
#include "splash_screen.h"
#include "srvn_screen.h"
#include "yge_panel.h"
#include "link_pages_esc.h"
#include "link_pages_hitec.h"
#include "link_pages_yge.h"
#include "../../shared/ui/prog_servo/kst_panel_test.h"

/** @brief The node's view as the frame task hands it on: copied by
 *         srvn_screen_set_view(), so each change is handed on again. */
static srv_view_t g_v;

/** @brief SERVO's target on node port S @p k, a fresh frame from a board
 *         4 node with ports @p on on, its rail set to @p set_mv (0 not
 *         read). */
static void node(unsigned k, uint16_t on, uint16_t set_mv)
{
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set(SET_SERVO_TARGET,
                 (float)(PORT_REF_TARGET_NODE_FIRST + (int)k - 1));
    memset(&g_v, 0, sizeof(g_v));
    g_v.fresh = true;
    g_v.f.board = 4u;
    g_v.f.port_on = on;
    g_v.pw_fresh = set_mv != 0u;
    g_v.pw.set_mv = set_mv;
    srvn_screen_set_view(&g_v, 0u);
    prog_node_set(RIO_PROG_OK, false);
}

/** @brief The READY row of kind @p k as the card draws it now. */
static rdy_row_t row(int k)
{
    rdy_row_t r;
    memset(&r, 0, sizeof(r));
    CHECK(ready_row(prog_ready_at((prog_ready_row_t)k), &r));
    return r;
}

/** @brief SERVO's function @p fn shown on a router with the band. */
static void on_fn(servo_fn_t fn)
{
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_MOTOR);
    ui_router_set_alert(NULL);
    fresh();
    go(fn);
    scr->tick(0.02f);
    scr->render(&cv, 0);
}

/* The name in both languages; "" on a local target. */
TEST_CASE(the_node_port_is_named_in_both_languages)
{
    fresh();
    char name[16];
    settings_set(SET_SERVO_TARGET, 2.0f);
    CHECK_EQ(prog_node_k(), 0u);
    CHECK_STR_EQ(prog_node_name(name, sizeof(name)), "");
    CHECK(prog_node_why() == NULL);
    CHECK(!prog_node_ask("KST", 5000u, name, sizeof(name), NULL));
    CHECK(!prog_node_port_on());
    node(3u, 0u, 0u);
    CHECK_EQ(prog_node_k(), 3u);
    CHECK_STR_EQ(prog_node_name(name, sizeof(name)), "NODE S3");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(prog_node_name(name, sizeof(name)), "MODUL S3");
    ui_text_set_language(UI_LANG_EN);
    CHECK(prog_node_name(NULL, 4u) == NULL);
    CHECK(prog_node_name(name, 0u) == name);
}

/* Each reason of the node half, then a BEC on the port; a session holding
 * the port is never refused. */
TEST_CASE(every_reason_names_the_port)
{
    fresh();
    node(9u, 0u, 0u);
    CHECK(prog_node_why() == NULL);
    static const struct { uint8_t why; ui_text_id_t text; } k_why[] = {
        { RIO_PROG_NO_TUNNEL, TX_PNP_WHY_TUNNEL },
        { RIO_PROG_NO_SNAP, TX_PNP_WHY_SNAP },
        { RIO_PROG_NO_PORT_PIN, TX_PNP_WHY_NO_PORT },
        { RIO_PROG_PORT_DSHOT, TX_PNP_WHY_DSHOT },
        { RIO_PROG_LOCAL_ARMED, TX_PNP_WHY_ARMED },
        { RIO_PROG_NODE_ARMED, TX_PNP_WHY_NODE_ARMED },
        { RIO_PROG_STOPPED, TX_PNP_WHY_STOPPED },
        { RIO_PROG_OTHER_HELD, TX_PNP_WHY_OTHER },
        { RIO_PROG_OFF_LATE, TX_PNP_WHY_OFF_LATE },
    };
    char want[96];
    for (size_t i = 0u; i < sizeof(k_why) / sizeof(k_why[0]); ++i) {
        prog_node_set(k_why[i].why, false);
        snprintf(want, sizeof(want), ui_tr(k_why[i].text), "NODE S9");
        CHECK_STR_EQ(prog_node_why(), want);
    }
    prog_node_set(RIO_PROG_NOT_BOARD, false);
    snprintf(want, sizeof(want), TR(PREF_NOT_BOARD), "NODE S9", 4u);
    CHECK_STR_EQ(prog_node_why(), want);
    /* Held: never refused. */
    prog_node_set(RIO_PROG_STOPPED, true);
    CHECK(prog_node_why() == NULL);
    /* A BEC on S9 (bit 8), and on S8 only. */
    prog_node_set(RIO_PROG_OK, false);
    g_v.pw_fresh = true;
    g_v.pw.bec = 0x0100u;
    srvn_screen_set_view(&g_v, 0u);
    snprintf(want, sizeof(want), TR(PNP_WHY_BEC), "NODE S9");
    CHECK_STR_EQ(prog_node_why(), want);
    g_v.pw.bec = 0x0080u;
    srvn_screen_set_view(&g_v, 0u);
    CHECK(prog_node_why() == NULL);
    /* NO TARGET from the node half reads as taken here. */
    prog_node_set(RIO_PROG_NO_TARGET, false);
    CHECK(prog_node_why() == NULL);
}

/* The ask: other ports on and a voltage that is not the set point, or a
 * set point not read.  The port's own bit never counts. */
TEST_CASE(the_ask_lists_the_other_ports_that_go_off)
{
    fresh();
    char line[96];
    uint16_t set = 1u;
    node(3u, 0x0004u, 6000u);           /* S3 alone on */
    CHECK(!prog_node_ask("KST", 5000u, line, sizeof(line), &set));
    CHECK_EQ(set, 6000u);
    CHECK(prog_node_port_on());
    node(3u, 0x000Bu, 6000u);           /* S1, S2, S4 on */
    CHECK(!prog_node_port_on());
    CHECK(!prog_node_ask("KST", 6000u, line, sizeof(line), &set));
    CHECK(prog_node_ask("KST", 5000u, line, sizeof(line), &set));
    CHECK_STR_EQ(line, "KST AT 5.00V SWITCHES S1, S2, S4 OFF");
    ui_text_set_language(UI_LANG_DE);
    CHECK(prog_node_ask("HITEC", 7400u, line, sizeof(line), NULL));
    CHECK_STR_EQ(line, "HITEC MIT 7.40V SCHALTET S1, S2, S4 AUS");
    ui_text_set_language(UI_LANG_EN);
    /* The set point not read: asked whatever the voltage. */
    node(3u, 0x0100u, 0u);
    CHECK(prog_node_ask("KST", 6000u, line, sizeof(line), &set));
    CHECK_EQ(set, 0u);
    CHECK_STR_EQ(line, "KST AT 6.00V SWITCHES S9 OFF");
    CHECK(prog_node_ask(NULL, 6000u, NULL, 0u, NULL));
    /* Every port but S5 on: the list fits. */
    node(5u, 0x01FFu, 5000u);
    CHECK(prog_node_ask("KST", 6000u, line, sizeof(line), NULL));
    CHECK_STR_EQ(line,
                 "KST AT 6.00V SWITCHES S1, S2, S3, S4, S6, S7, S8, S9 OFF");
    /* No frame: nothing known, nothing asked. */
    g_v.fresh = false;
    srvn_screen_set_view(&g_v, 0u);
    CHECK(!prog_node_ask("KST", 6000u, line, sizeof(line), NULL));
    CHECK(!prog_node_port_on());
}

/* KST's READY card: PORT names the node port, red with the reason, a red
 * dot while held; the supply row is the node's rail, and its OFF goes to
 * the SERVO NODE screen's queue. */
/* No link yet and a node that takes no session: the node is the one cause,
 * PORT's, and SERVO waits; without the node's reason the link is SERVO's. */
TEST_CASE(a_node_that_refuses_is_one_red_row)
{
    static const servo_fn_t k_fn[] = { SERVO_FN_KST, SERVO_FN_HITEC };
    for (int i = 0; i < 2; ++i) {
        on_fn(k_fn[i]);
        node(3u, 0u, 6000u);
        CHECK_EQ(row(PRR_SERVO).st, (uint8_t)RDY_BAD);
        CHECK_EQ(ready_reds(), 1u);
        prog_node_set(RIO_PROG_NO_PORT_PIN, false);
        CHECK_EQ(row(PRR_PORT).st, (uint8_t)RDY_BAD);
        CHECK_EQ(row(PRR_SERVO).st, (uint8_t)RDY_IDLE);
        CHECK_EQ(ready_reds(), 1u);
        ready_judge();
        prog_node_set(RIO_PROG_OK, false);
    }
}

TEST_CASE(the_ready_card_on_a_node_port)
{
    on_fn(SERVO_FN_KST);
    node(3u, 0u, 6000u);
    rdy_row_t r = row(PRR_PORT);
    CHECK_EQ(r.st, (uint8_t)RDY_OK);
    CHECK_STR_EQ(r.value, "NODE S3");
    r = row(PRR_SUPPLY);
    CHECK_STR_EQ(r.label, TR(PNP_RAIL));
    CHECK_EQ(r.st, (uint8_t)RDY_SEQ);
    CHECK_STR_EQ(r.value, TR(PRR_AT_CONNECT));
    CHECK(r.why != NULL && strstr(r.why, TR(PNP_RAIL)) != NULL);
    prog_node_set(RIO_PROG_NO_PORT_PIN, false);
    r = row(PRR_PORT);
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK(r.why != NULL && strstr(r.why, "NODE S3") != NULL);
    CHECK(ready_start_why() != NULL
          && strcmp(ready_start_why(), r.why) == 0);
    ready_judge();
    /* The port on: a bolt, and a tap is its OFF. */
    prog_node_set(RIO_PROG_OK, false);
    g_v.f.port_on = 0x0004u;
    srvn_screen_set_view(&g_v, 0u);
    r = row(PRR_SUPPLY);
    CHECK_EQ(r.st, (uint8_t)RDY_LIVE);
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
    }
    const int i = prog_ready_at(PRR_SUPPLY);
    CHECK(prog_ready_stops_at(ready_row_rect(i).x + 4,
                              ready_row_rect(i).y + 4));
    prog_ready_tap(i);
    CHECK(srvn_screen_take(&q));
    CHECK_EQ(q.kind, (uint8_t)SRVN_REQ_PORT);
    CHECK_EQ(q.on, 0u);
    CHECK_EQ(q.a, 0x0004u);
    /* The head of the session names the port and the rail. */
    CHECK_STR_EQ(kst_panel_head_line(0), "NODE S3");
    CHECK(strstr(kst_panel_head_line(1), TR(PNP_RAIL)) != NULL);
    prog_node_set(RIO_PROG_STOPPED, false);
    CHECK(strstr(kst_panel_head_line(0), TR(PNP_WHY_STOPPED) + 4) != NULL);
    srvn_screen_port_off(0u);
    srvn_screen_port_off(10u);
    CHECK(!srvn_screen_take(&q));
}

/* HITEC's card: the same PORT row on a node port. */
TEST_CASE(the_hitec_card_on_a_node_port)
{
    on_fn(SERVO_FN_HITEC);
    node(7u, 0u, 0u);
    rdy_row_t r = row(PRR_PORT);
    CHECK_STR_EQ(r.value, "NODE S7");
    CHECK_EQ(r.st, (uint8_t)RDY_OK);
    prog_node_set(RIO_PROG_NODE_ARMED, false);
    CHECK_EQ(row(PRR_PORT).st, (uint8_t)RDY_BAD);
    CHECK_STR_EQ(row(PRR_SUPPLY).label, TR(PNP_RAIL));
    scr->render(&cv, 0);
}

/** @brief The ports whose OFF the panel asks since the last call. */
static uint16_t offs_asked(void)
{
    uint16_t ports = 0u;
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
        ports |= q.kind == SRVN_REQ_PORT && q.on == 0u ? q.a : 0u;
    }
    return ports;
}

/** @brief One more OFF pressed on the node, as its next view names it.
 *  @return the ports whose OFF the panel asks for it */
static uint16_t off_on_node(void)
{
    (void)offs_asked();
    ++g_v.node_offs;
    srvn_screen_set_view(&g_v, 0u);
    return offs_asked();
}

/* An OFF on the node under a CONNECT: the panel asks the OFF of that
 * programmer's own port, S2 for ESC WIRE and S7 for YGE, and none without a
 * CONNECT. */
TEST_CASE(an_off_on_the_node_asks_the_off_of_the_connects_port)
{
    fresh();
    node(3u, 0u, 0u);
    esc_wire_node_pick(false, 2u);
    esc_wire_node_pick(true, 7u);
    CHECK_EQ(off_on_node(), 0u);

    hitec_prog_t *h = hitec_panel_model();
    hitec_prog_feed_t f;
    memset(&f, 0, sizeof(f));
    f.now_ms = 1000u;
    f.rd.phase = HITEC_LINK_READY;
    f.rd.known = true;
    f.rd.flags = LINK_HT_F_RAIL;
    f.target = 1u;
    f.port_pin[0] = 13u;
    f.port_pin_known = 1u;
    f.rx_mark = (uint8_t)HITEC_RX_LINK_HELD;
    hitec_prog_init(h);
    hitec_prog_feed(h, &f);
    CHECK_EQ(hitec_prog_connect(h), HITEC_PROG_MSG_NONE);
    CHECK(hitec_prog_connecting(h));
    CHECK_EQ(off_on_node(), 1u << 2);
    hitec_prog_init(h);

    esc_prog_t *e = esc_wire_panel_model();
    static esc_prog_feed_t ef;
    static const esc_prog_connect_t k_esc = {
        2u, { LINK_ESC_SWITCHED, 7400u, 1000u, 3000u, 1000u } };
    ef.rd.phase = PAGE_REQ_READY;
    ef.rd.known = true;
    esc_prog_init(e);
    esc_prog_feed(e, &ef);
    CHECK_EQ(off_on_node(), 0u);
    CHECK_EQ(esc_prog_connect(e, &k_esc), PROG_MSG_NONE);
    CHECK_EQ(off_on_node(), 1u << 1);
    esc_prog_init(e);

    yge_prog_t *y = yge_panel_model();
    static yge_prog_feed_t yf;
    static const yge_prog_connect_t k_yge = {
        0u, { LINK_YGE_SWITCHED, 7400u, 1000u, 3000u } };
    yf.rd.phase = PAGE_REQ_READY;
    yf.rd.known = true;
    yge_prog_init(y);
    yge_prog_feed(y, &yf);
    CHECK_EQ(off_on_node(), 0u);
    CHECK_EQ(yge_prog_connect(y, &k_yge), PROG_MSG_NONE);
    CHECK_EQ(off_on_node(), 1u << 6);
    yge_prog_init(y);
    esc_wire_node_pick(false, 0u);
    esc_wire_node_pick(true, 0u);
}

int main(void)
{
    RUN(an_off_on_the_node_asks_the_off_of_the_connects_port);
    RUN(the_node_port_is_named_in_both_languages);
    RUN(every_reason_names_the_port);
    RUN(the_ask_lists_the_other_ports_that_go_off);
    RUN(a_node_that_refuses_is_one_red_row);
    RUN(the_ready_card_on_a_node_port);
    RUN(the_hitec_card_on_a_node_port);
    return test_summary("prog_node");
}
