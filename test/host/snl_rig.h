/**
 * @file
 * @brief The scripted servo node (srv_rig.h) with one node session
 *        (servo_node_link.h) on it, for test_servo_node_link.c and
 *        test_servo_node_run.c: the session's clock, its commands and what
 *        the node took.
 *
 * Only static inline helpers and the state they share.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_rig.h"

#include "bench_pair.h"
#include "outputs.h"
#include "servo_node_link.h"
#include "srv_pair.h"
#include "../../shared/ui/node_link/servo_node_link_test.h"

/** @brief The rig, the session and the arm state the node's frames show. */
static rig_t   g;
static snl_t   l;
static uint8_t s_arm;
static uint16_t s_ports; /**< the node's powered ports, bit k-1 port k */

/** @brief A node with the stream at 50ms, SAFE, and a session with the
 *         range 1000 to 2000us; the clock starts at @p t0. */
static inline void up_at(uint32_t t0)
{
    memset(&g, 0, sizeof g);
    g.now = t0;
    g.proto = RCNODE_PROTO;
    g.role = RCNODE_ROLE_SERVO;
    g.board = RCNODE_BOARD_ES3C28P;
    g.alive = true;
    g.old_node = false;
    g.stream_ms = 50u;
    srv_node_init(&g.c);
    config(&g, true, AR_ADDR);
    srv_node_radio(&g.c, IMU_RADIO_READY, g.now);
    srv_node_win_rate(&g.c, 1u);
    s_arm = RCNODE_SRV_SAFE;
    s_ports = 0u;
    snl_init(&l);
    const snl_range_t r = { true, 1000u, 2000u, 0u };
    snl_set_range(&l, &r);
    for (unsigned t = 0; t < 300u; ++t) {
        if (g.now % 100u == 0u) {
            frame(&g, s_arm, 0u, s_ports);
        }
        run(&g, 1u);
    }
}

/** @brief up_at() at 1000ms. */
static inline void up(void) { up_at(1000u); }

/** @brief @p ms of the rig with a frame every 100ms and the session's
 *         step after each ms. */
static inline void tick(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; ++t) {
        if (g.now % 100u == 0u) {
            frame(&g, s_arm, 0u, s_ports);
        }
        run(&g, 1u);
        snl_step(&l, &g.c, g.now);
    }
}

/** @brief A command of @p kind for port @p port. */
static inline void post(servo_cmd_kind_t kind, uint16_t us, unsigned port)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = kind;
    c.value_us = us;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.ask = 77u;
    snl_post(&l, &c, port, &g.c, g.now);
}

/** @brief ARM on port 3, the node's card confirmed: the session ARMED. */
static inline void armed_on_s3(void)
{
    post(SERVO_CMD_ARM, 0u, 3u);
    tick(150u);
    s_arm = RCNODE_SRV_ARM_ASK;
    tick(200u);
    s_arm = RCNODE_SRV_ARMED;
    tick(150u);
}

/** @brief The values S3's SRV_CMDs took from write @p from on, counted
 *         once each: 1 for a held output however often it is refreshed. */
static inline unsigned distinct_cmds(unsigned from)
{
    uint16_t seen[64];
    unsigned n = 0u;
    for (unsigned i = from; i < g.nw; ++i) {
        if (g.w[i].op != RCNODE_OP_SRV_CMD) {
            continue;
        }
        bool have = false;
        for (unsigned k = 0; k < n; ++k) {
            have = have || seen[k] == g.w[i].cmd[2];
        }
        if (!have && n < 64u) {
            seen[n++] = g.w[i].cmd[2];
        }
    }
    return n;
}

/** @brief The last SRV_CMD the node took, at index found; NULL none. */
static inline const rcnode_ctl_t *last_cmd(void)
{
    for (unsigned i = g.nw; i > 0u; --i) {
        if (g.w[i - 1u].op == RCNODE_OP_SRV_CMD) {
            return &g.w[i - 1u];
        }
    }
    return NULL;
}

/** @brief A sine of @p mhz, 400 units, on S3, start sequence @p seq. */
static inline servo_cmd_t sine_cmd(uint16_t mhz, uint16_t seq)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = SERVO_CMD_SWEEP;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.sweep_kind = SWEEP_SINE;
    c.sweep_mhz = mhz;
    c.sweep_span = 400u;
    c.start_seq = seq;
    return c;
}
