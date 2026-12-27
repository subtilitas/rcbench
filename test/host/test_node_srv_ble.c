/**
 * @file
 * @brief The servo role's part of the node's Bluetooth LE
 *         (firmware/node/main/servo_ble/node_srv_ble.c) with the bond's rules
 *         (node_srv_bond.c) as the firmware has them; the link's security and
 *         the posts to `srv` are this suite's.
 *
 * Under test: the page tunnel from a bond only, its errors told apart;
 * STOP, SAFE and the OFFs from any central; ARM, ON and a source from a
 * bond only, with nothing posted when refused; the address and the bond an
 * ARM and an ACCEPT carry, and the writes that carry none; a write that is
 * not `srv`'s goes on; the security manager's hooks.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "node.h"
#include "node_srv.h"
#include "node_srv_bond.h"
#include "node_srv_bsec.h"

#define CONN 7u /**< the writing link */

static bool         g_link;      /**< the link stands */
static bool         g_bond;      /**< it is a bond */
static bool         g_app;       /**< APP MODE */
static bool         g_mine;      /**< the write is `srv`'s */
static rcnode_err_t g_tun_ans;   /**< the tunnel's answer */
static int          g_tuns;      /**< tunnel writes posted */
static size_t       g_tun_n;     /**< the last one's length */
static int          g_ctls;      /**< control writes posted */
static uint8_t      g_op;        /**< the last one's op */
static bool         g_has_addr;  /**< it carried an address */
static uint8_t      g_addr[6];   /**< the address */
static bool         g_bonded;    /**< it carried the bond */

/** @brief The central's identity address. */
static const uint8_t k_peer[6] = { 1u, 2u, 3u, 4u, 5u, 6u };

bool node_srv_bsec_bonded(uint16_t conn)
{
    CHECK_EQ(conn, CONN);
    return g_bond;
}

bool node_srv_bsec_allows(uint16_t conn, uint8_t op, uint8_t arg)
{
    CHECK_EQ(conn, CONN);
    return nbd_allows(op, arg, g_bond, g_app);
}

bool node_srv_bsec_peer(uint16_t conn, uint8_t addr[6])
{
    CHECK_EQ(conn, CONN);
    if (!g_link) {
        return false;
    }
    memcpy(addr, k_peer, sizeof k_peer);
    return true;
}

bool node_srv_ble_control(const rcnode_ctl_t *c, const uint8_t addr[6],
                          bool bonded)
{
    ++g_ctls;
    g_op = c->op;
    g_has_addr = addr != NULL;
    if (addr != NULL) {
        memcpy(g_addr, addr, sizeof g_addr);
    }
    g_bonded = bonded;
    return g_mine;
}

rcnode_err_t node_srv_ble_tunnel(const uint8_t *b, size_t n)
{
    CHECK_EQ(b[0], RCNODE_OP_SRV_TUN);
    ++g_tuns;
    g_tun_n = n;
    return g_tun_ans;
}

void node_srv_bsec_start(void)
{
}

void node_srv_bsec_connected(uint16_t conn)
{
    (void)conn;
}

void node_srv_bsec_link_end(void)
{
}

int node_srv_bsec_gap(struct ble_gap_event *ev)
{
    (void)ev;
    return 0;
}

/** @brief A link of a central; @p bond and @p app its bond and APP MODE. */
static void fresh(bool bond, bool app)
{
    g_link = true;
    g_bond = bond;
    g_app = app;
    g_mine = true;
    g_tun_ans = RCNODE_OK;
    g_tuns = 0;
    g_tun_n = 0u;
    g_ctls = 0;
    g_op = 0u;
    g_has_addr = false;
    memset(g_addr, 0, sizeof g_addr);
    g_bonded = false;
}

/** @brief The answer to a write of @p op with every argument 0. */
static node_ctl_ans_t ctl(uint8_t op)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = op;
    return node_srv_ble.control(CONN, &c);
}

TEST_CASE(the_tunnel_is_a_bonds_and_tells_its_errors_apart)
{
    const uint8_t b[12] = { RCNODE_OP_SRV_TUN };

    fresh(false, true);                       /* APP MODE opens it not */
    CHECK_EQ(node_srv_ble.write(CONN, b, sizeof b), NODE_CTL_BOND);
    CHECK_EQ(g_tuns, 0);
    fresh(true, false);
    CHECK_EQ(node_srv_ble.write(CONN, b, sizeof b), NODE_CTL_TAKEN);
    CHECK_EQ(g_tuns, 1);
    CHECK_EQ(g_tun_n, sizeof b);
    g_tun_ans = RCNODE_ERR_LEN;
    CHECK_EQ(node_srv_ble.write(CONN, b, sizeof b), NODE_CTL_LEN);
    g_tun_ans = RCNODE_ERR_RANGE;
    CHECK_EQ(node_srv_ble.write(CONN, b, sizeof b), NODE_CTL_VALUE);
}

TEST_CASE(every_other_write_is_decoded_first)
{
    const uint8_t b[1] = { RCNODE_OP_SRV_STOP };
    const uint8_t t[1] = { RCNODE_OP_SRV_TUN };

    fresh(false, false);
    CHECK_EQ(node_srv_ble.write(CONN, b, sizeof b), NODE_CTL_PASS);
    CHECK_EQ(node_srv_ble.write(CONN, t, 0u), NODE_CTL_PASS);
    CHECK_EQ(g_tuns, 0);
}

TEST_CASE(stop_and_the_offs_are_taken_from_any_central)
{
    fresh(false, false);
    CHECK_EQ(ctl(RCNODE_OP_SRV_STOP), NODE_CTL_TAKEN);
    CHECK_EQ(g_op, RCNODE_OP_SRV_STOP);
    CHECK_EQ(ctl(RCNODE_OP_SRV_SAFE), NODE_CTL_TAKEN);
    CHECK_EQ(ctl(RCNODE_OP_SRV_POWER), NODE_CTL_TAKEN);    /* pw_on 0 */
    CHECK_EQ(ctl(RCNODE_OP_SRV_SOURCE), NODE_CTL_TAKEN);   /* OFF */
    CHECK_EQ(g_ctls, 4);
}

TEST_CASE(a_panels_write_without_a_bond_is_posted_nowhere)
{
    rcnode_ctl_t c;

    fresh(false, false);
    CHECK_EQ(ctl(RCNODE_OP_SRV_ARM), NODE_CTL_BOND);
    CHECK_EQ(ctl(RCNODE_OP_SRV_ACCEPT), NODE_CTL_BOND);
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_POWER;
    c.pw_on = 1u;
    CHECK_EQ(node_srv_ble.control(CONN, &c), NODE_CTL_BOND);
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_SOURCE;
    c.src = RCNODE_SSRC_BENCH;
    CHECK_EQ(node_srv_ble.control(CONN, &c), NODE_CTL_BOND);
    CHECK_EQ(g_ctls, 0);
}

TEST_CASE(a_limits_write_is_judged_by_its_port)
{
    rcnode_ctl_t c;

    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_TRIP;
    c.trip_ch = RCNODE_TRIP_REPORT;
    fresh(false, false);
    CHECK_EQ(node_srv_ble.control(CONN, &c), NODE_CTL_TAKEN);
    c.trip_ch = 0u;                           /* a limit of port 0 */
    CHECK_EQ(node_srv_ble.control(CONN, &c), NODE_CTL_BOND);
    CHECK_EQ(g_ctls, 1);
}

TEST_CASE(an_arm_and_an_accept_carry_the_central_and_its_bond)
{
    static const uint8_t ops[] = { RCNODE_OP_SRV_ARM, RCNODE_OP_SRV_ACCEPT };

    for (size_t k = 0; k < sizeof ops; ++k) {
        fresh(true, false);
        CHECK_EQ(ctl(ops[k]), NODE_CTL_TAKEN);
        CHECK(g_has_addr);
        CHECK_EQ(memcmp(g_addr, k_peer, sizeof k_peer), 0);
        CHECK(g_bonded);
        /* The link went meanwhile: no address. */
        g_link = false;
        CHECK_EQ(ctl(ops[k]), NODE_CTL_TAKEN);
        CHECK(!g_has_addr);
    }
    /* An ARM in APP MODE from a central without a bond: none goes with it;
     * an ACCEPT stays a bond's. */
    fresh(false, true);
    CHECK_EQ(ctl(RCNODE_OP_SRV_ARM), NODE_CTL_TAKEN);
    CHECK(g_has_addr);
    CHECK(!g_bonded);
    CHECK_EQ(ctl(RCNODE_OP_SRV_ACCEPT), NODE_CTL_BOND);
    CHECK_EQ(g_ctls, 1);
    fresh(true, false);
    CHECK_EQ(ctl(RCNODE_OP_SRV_STOP), NODE_CTL_TAKEN);
    CHECK(!g_has_addr);
    CHECK(!g_bonded);
}

TEST_CASE(a_write_srv_does_not_take_goes_on)
{
    fresh(true, false);
    g_mine = false;
    CHECK_EQ(ctl(RCNODE_OP_LANG), NODE_CTL_PASS);
    CHECK_EQ(g_ctls, 1);
}

TEST_CASE(the_security_managers_hooks_are_the_bonds)
{
    CHECK(node_srv_ble.start == node_srv_bsec_start);
    CHECK(node_srv_ble.connected == node_srv_bsec_connected);
    CHECK(node_srv_ble.link_end == node_srv_bsec_link_end);
    CHECK(node_srv_ble.security == node_srv_bsec_gap);
    CHECK(node_srv_ble.tell_second);
}

int main(void)
{
    RUN(the_tunnel_is_a_bonds_and_tells_its_errors_apart);
    RUN(every_other_write_is_decoded_first);
    RUN(stop_and_the_offs_are_taken_from_any_central);
    RUN(a_panels_write_without_a_bond_is_posted_nowhere);
    RUN(a_limits_write_is_judged_by_its_port);
    RUN(an_arm_and_an_accept_carry_the_central_and_its_bond);
    RUN(a_write_srv_does_not_take_goes_on);
    RUN(the_security_managers_hooks_are_the_bonds);
    return test_summary("node_srv_ble");
}
