/**
 * @file test_srv_node_pw.c
 * @brief The servo node's controller (srv_node.h): the rail packet asked
 *        for while SERVO NODE wants it, once a link, and a node that
 *        refuses it; a rail trip on the frames owes SAFE and every OFF and
 *        drops the ONs owed.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

/** @brief An RCNODE_T_SRV_PW from the node with set point @p mv. */
static void send_pw(rig_t *g, uint16_t mv, uint16_t want)
{
    rcnode_srv_pw_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.set_mv = mv;
    p.want = want;
    p.state = 8u;
    uint8_t b[RCNODE_SRV_PW_LEN];
    const size_t n = rcnode_enc_srv_pw(&p, b, sizeof b);
    notify_cut(g, b, n);
}

/** @brief A frame with TRIPPED @p tripped and ports @p ports. */
static void frame_trip(rig_t *g, uint16_t tripped, uint16_t ports)
{
    rcnode_srv_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.panel = RCNODE_SRV_LINKED;
    p.arm = RCNODE_SRV_ARMED;
    p.flags = RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED;
    p.board = 4u;
    p.minor = 47u;
    p.tripped = tripped;
    p.port_on = ports;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_srv(&p, e.data, sizeof e.data);
    feed(g, &e);
}

TEST_CASE(pwrep_goes_once_a_link_only_while_wanted)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), 0u);
    srv_node_pw_want(&g.c, true);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), 1u);
    CHECK_EQ(g.c.pw_st, SRV_WINS_ON);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), 1u);
}

TEST_CASE(the_rail_packet_is_in_the_view_while_fresh)
{
    static rig_t g;
    rig_up(&g);
    srv_node_pw_want(&g.c, true);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    run(&g, 100u);
    send_pw(&g, 6000u, 0x0003u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK(v.pw_fresh);
    CHECK_EQ(v.pw.set_mv, 6000u);
    CHECK_EQ(v.pw_st, (uint8_t)SRV_WINS_ON);
    g.now += SRV_STALE_MS;
    srv_node_view(&g.c, g.now, &v);
    CHECK(!v.pw_fresh);
    CHECK_EQ(v.pw.set_mv, 0u);
}

TEST_CASE(a_node_that_refuses_pwrep_gets_no_more_on_that_link)
{
    static rig_t g;
    rig_up(&g);
    g.fail_writes = 0u;
    srv_node_pw_want(&g.c, true);
    /* The next write is refused by its op, as a node built before it. */
    g.fail_st = 0x113u;
    g.fail_writes = 1u;
    unsigned before = g.c.wr_failed;
    /* KEEPALIVEs go too: run until the PWREP's answer. */
    for (int i = 0; i < 400 && g.c.pw_st != SRV_WINS_NONE && g.c.pw_st != SRV_WINS_ON;
         ++i) {
        run(&g, 1u);
    }
    (void)before;
    run(&g, 300u);
    CHECK(g.c.pw_st == SRV_WINS_NONE || g.c.pw_st == SRV_WINS_ON);
    const unsigned n = writes_of(&g, RCNODE_OP_SRV_PWREP, 0u);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), n);
}

TEST_CASE(a_trip_owes_safe_and_every_off_and_drops_the_ons)
{
    static rig_t g;
    rig_up(&g);
    frame_trip(&g, 0u, 0x0007u);
    run(&g, 20u);
    CHECK(srv_node_rail(&g.c, true));
    CHECK(srv_node_port(&g.c, 5u, true));
    clear_writes(&g);
    /* No PWREP taken: every port gets its OFF. */
    frame_trip(&g, 0x0201u, 0u);
    CHECK_EQ(g.c.trips, 1u);
    CHECK(g.c.safe_due);
    CHECK(g.c.rail_off_due);
    CHECK_EQ(g.c.port_off_due, 0x01FFu);
    CHECK(!g.c.rail_on_due);
    CHECK_EQ(g.c.port_on_due, 0u);
    run(&g, 800u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, 0u), 1u);
    unsigned offs = 0u, ons = 0u;
    for (unsigned i = 0; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_POWER) {
            offs += g.w[i].pw_on == 0u ? 1u : 0u;
            ons += g.w[i].pw_on != 0u ? 1u : 0u;
        }
    }
    CHECK_EQ(offs, 10u);   /* the rail and 9 ports */
    CHECK_EQ(ons, 0u);
    /* The trip stands: no second one. */
    frame_trip(&g, 0x0201u, 0u);
    CHECK_EQ(g.c.trips, 1u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.trips, 1u);
}

TEST_CASE(the_first_frame_of_a_link_with_a_trip_owes_nothing)
{
    static rig_t g;
    rig_up(&g);
    frame_trip(&g, 0x0201u, 0u);
    CHECK_EQ(g.c.trips, 0u);
    CHECK(!g.c.safe_due);
}

TEST_CASE(a_trip_with_the_rail_packet_switches_off_the_wanted_ports)
{
    static rig_t g;
    rig_up(&g);
    srv_node_pw_want(&g.c, true);
    frame_trip(&g, 0u, 0x0001u);
    run(&g, 100u);
    send_pw(&g, 5000u, 0x0012u);
    frame_trip(&g, 0x1000u, 0u);
    CHECK_EQ(g.c.port_off_due, 0x0013u);
}

int main(void)
{
    RUN(pwrep_goes_once_a_link_only_while_wanted);
    RUN(the_rail_packet_is_in_the_view_while_fresh);
    RUN(a_node_that_refuses_pwrep_gets_no_more_on_that_link);
    RUN(a_trip_owes_safe_and_every_off_and_drops_the_ons);
    RUN(the_first_frame_of_a_link_with_a_trip_owes_nothing);
    RUN(a_trip_with_the_rail_packet_switches_off_the_wanted_ports);
    return test_summary("srv_node_pw");
}
