/**
 * @file
 * @brief The servo node's controller on the panel without and with a bonded
 *         link (srv_node_bonded(), srv_node.c), over the scripted node of
 *         srv_rig.h.
 *
 * The failures this is about: a servo command, a source, a set point, an
 * ON, an ACCEPT or an ARM written on a link without a bond; STOP, SAFE,
 * an OFF or the KEEPALIVE held back for want of one; a bond lost while
 * writes are owed, and those writes sent later on the unbonded link; a
 * run's end owed on a link without a bond, refused at each poll and
 * holding the OFFs and the KEEPALIVE behind it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"
#include "../../shared/ui/node_link/srv_node_test.h"

/* A node with the stream, linked, INFO read, a frame of SAFE; bonded as
 * @p bonded says. */
static void up(rig_t *g, bool bonded)
{
    rig_init(g);
    g->old_node = false;
    g->stream_ms = 50u;
    g->unbonded = !bonded;
    run(g, 300u);
    frame(g, RCNODE_SRV_SAFE, 0u, 0u);
}

/* The writes since the start whose RCNODE_BOND_* class is not
 * RCNODE_BOND_ALWAYS. */
static unsigned bonded_writes(const rig_t *g)
{
    unsigned n = 0u;
    for (unsigned i = 0; i < g->nw; ++i) {
        const rcnode_ctl_t *w = &g->w[i];
        const uint8_t arg = w->op == RCNODE_OP_SRV_POWER ? w->pw_on
                            : w->op == RCNODE_OP_SRV_SOURCE ? w->src : 0u;
        n += rcnode_srv_bond_class(w->op, arg) != RCNODE_BOND_ALWAYS ? 1u : 0u;
    }
    return n;
}

TEST_CASE(without_a_bond_only_the_writes_of_every_central_go)
{
    static rig_t g;
    up(&g, false);
    CHECK(!g.c.bonded);
    static const uint16_t k_cmd[RCNODE_SRV_CH] = { 500u };
    CHECK(!srv_node_cmd(&g.c, k_cmd, g.now));
    CHECK(!srv_node_source(&g.c, 0x0001u, RCNODE_SSRC_BENCH));
    CHECK(!srv_node_setmv(&g.c, 6000u, false));
    CHECK(!srv_node_rail(&g.c, true));
    CHECK(!srv_node_port(&g.c, 1u, true));
    CHECK(!srv_node_peaks(&g.c, RCNODE_SPK_PEAKS));
    CHECK(!srv_node_stall(&g.c, 0x0001u, 500u, 3u));
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_UNBONDED);
    CHECK_EQ(srv_node_accept(&g.c, g.now), SRV_ARM_UNBONDED);
    CHECK_EQ(g.c.arm_why, SRV_ARM_UNBONDED);
    /* STOP, SAFE and the OFFs go. */
    CHECK(srv_node_source(&g.c, 0x0002u, RCNODE_SSRC_OFF));
    CHECK(srv_node_rail(&g.c, false));
    CHECK(srv_node_port(&g.c, 2u, false));
    CHECK(srv_node_safe(&g.c));
    g.stopped = true;
    ++g.stop_seq;
    run(&g, 300u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_STOP, 0u) >= 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, 0u), 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 2u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SOURCE, 0u), 1u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u) >= 10u);
    CHECK_EQ(bonded_writes(&g), 0u);
}

TEST_CASE(a_bond_lets_them_go)
{
    static rig_t g;
    up(&g, false);
    g.unbonded = false;   /* the encryption with the key ended well */
    run(&g, 10u);
    CHECK(g.c.bonded);
    static const uint16_t k_cmd[RCNODE_SRV_CH] = { 500u };
    CHECK(srv_node_cmd(&g.c, k_cmd, g.now));
    CHECK(srv_node_setmv(&g.c, 6000u, false));
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SETMV, 0u), 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
}

TEST_CASE(a_bond_lost_drops_what_is_owed_in_the_same_step)
{
    static rig_t g;
    up(&g, true);
    g.wr_delay = 40u;     /* one write in flight holds the rest back */
    static const uint16_t k_cmd[RCNODE_SRV_CH] = { 500u };
    run(&g, 1u);
    CHECK(srv_node_cmd(&g.c, k_cmd, g.now));
    CHECK(srv_node_source(&g.c, 0x0001u, RCNODE_SSRC_BENCH));
    CHECK(srv_node_rail(&g.c, true));
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK(srv_node_port(&g.c, 3u, false));
    const unsigned from = g.nw;
    g.unbonded = true;    /* the node refused the key */
    run(&g, 1u);
    CHECK(!g.c.bonded);
    CHECK(!g.c.cmd_due);
    CHECK(!g.c.arm_due);
    CHECK(!g.c.rail_on_due);
    CHECK_EQ(g.c.src_due[RCNODE_SSRC_BENCH], 0u);
    g.wr_delay = 0u;
    run(&g, 300u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, from), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SOURCE, from), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, from), 0u);
    /* S4's OFF owed stays owed and goes. */
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, from), 1u);
}

TEST_CASE(a_new_link_starts_without_the_bond)
{
    static rig_t g;
    up(&g, true);
    CHECK(g.c.bonded);
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    feed(&g, &e);
    CHECK(!g.c.bonded);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_NO_NODE);
}

/* A run's end owed while the link has no bond is dropped, not left owed:
 * the rail OFF queued with it goes in the same poll, the KEEPALIVE keeps
 * its 50ms, and no SRV_RUN goes.  The scope's end on a link without a bond
 * owes none. */
TEST_CASE(a_run_end_without_a_bond_holds_nothing_back)
{
    static rig_t g;
    up(&g, true);
    srv_node_run_scope(&g.c, true);
    g.unbonded = true;    /* the bond is gone; the link stands */
    run(&g, 1u);
    CHECK(!g.c.bonded);
    srv_node_run_scope(&g.c, false);
    CHECK(!g.c.run_end_due);
    /* The end owed by a path that set it anyway: dropped at the poll. */
    g.c.run_end_due = true;
    CHECK(srv_node_rail(&g.c, false));
    const unsigned from = g.nw;
    run(&g, 1u);
    CHECK(!g.c.run_end_due);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, from), 1u);
    CHECK(!g.c.rail_off_due);
    run(&g, 1000u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, from) >= 1000u / SRV_KA_MS - 2u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, from), 0u);
    CHECK_EQ(g.c.run_ends, 0u);
}

/* On a bonded link the scope's end sends SRV_RUN end once. */
TEST_CASE(a_run_end_on_a_bonded_link_goes_once)
{
    static rig_t g;
    up(&g, true);
    srv_node_run_scope(&g.c, true);
    run(&g, 10u);
    const unsigned from = g.nw;
    srv_node_run_scope(&g.c, false);
    CHECK(g.c.run_end_due);
    CHECK(srv_node_rail(&g.c, false));
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, from), 1u);
    CHECK_EQ(g.c.run_ends, 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, from), 1u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, from) >= 500u / SRV_KA_MS - 2u);
}

/* The bond may not go while the node is other than SAFE. */
TEST_CASE(the_bond_is_held_until_the_node_is_safe)
{
    static rig_t g;
    up(&g, true);
    CHECK(!srv_node_bond_held(&g.c));
    static const uint8_t k_arm[] = { RCNODE_SRV_ARM_ASK, RCNODE_SRV_ARM_WAIT,
                                     RCNODE_SRV_ARM_WRITE, RCNODE_SRV_ARMED };
    for (size_t i = 0; i < sizeof k_arm; ++i) {
        frame(&g, k_arm[i], 0u, 0u);
        CHECK(srv_node_bond_held(&g.c));
    }
    /* SAFE with the rail starting or on, or a port on, holds it too; a node
     * that has started reads neither and pairs. */
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL_BUSY, 0u);
    CHECK(srv_node_bond_held(&g.c));
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0u);
    CHECK(srv_node_bond_held(&g.c));
    frame(&g, RCNODE_SRV_SAFE, 0u, 0x0004u);
    CHECK(srv_node_bond_held(&g.c));
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    CHECK(!srv_node_bond_held(&g.c));
    frame(&g, RCNODE_SRV_ARMED, 0u, 0u);
    /* No frame for 5000ms with the link up: the view says so as well. */
    run(&g, 5000u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK(g.c.linked);
    CHECK(!v.fresh);
    CHECK(srv_node_bond_held(&g.c));
    CHECK(v.bond_held);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    CHECK(!srv_node_bond_held(&g.c));
    srv_node_view(&g.c, g.now, &v);
    CHECK(!v.bond_held);
    frame(&g, RCNODE_SRV_ARMED, 0u, 0u);
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    feed(&g, &e);
    CHECK(!srv_node_bond_held(&g.c));       /* no link: nothing to keep */
    CHECK(!srv_node_bond_held(NULL));
}

int main(void)
{
    RUN(without_a_bond_only_the_writes_of_every_central_go);
    RUN(a_bond_lets_them_go);
    RUN(a_bond_lost_drops_what_is_owed_in_the_same_step);
    RUN(a_new_link_starts_without_the_bond);
    RUN(a_run_end_without_a_bond_holds_nothing_back);
    RUN(a_run_end_on_a_bonded_link_goes_once);
    RUN(the_bond_is_held_until_the_node_is_safe);
    return test_summary("srv_node_bond");
}
