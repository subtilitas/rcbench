/**
 * @file plane_batch_core_rig.h
 * @brief plane_batch_node_rig.h's plane on a node of its own modules
 *        (node_core_far.h): what the frames say of the node comes from there,
 *        and an error there latches the panel's STOP.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "plane_batch_node_rig.h"

#include "node_core_far.h"

/** @brief bn_see() with the node's side as its frames say it. */
static inline void halt_see(void)
{
    if (core_latched() && !run.stopped) {   /* the control task's latch */
        run.stopped = true;
        ++run.stops;
        servo_screen_cancel_arm();
    }
    bn_see();
    srv_view_t c;
    ble_view(&c);
    np.accepted = (c.f.flags & RCNODE_SF_ACCEPTED) != 0u;
    v.f.panel = c.f.panel;
    v.f.arm = c.f.arm;
    v.f.flags = (uint16_t)((v.f.flags & RCNODE_SF_RAIL)
                           | (c.f.flags & ~RCNODE_SF_RAIL));
    v.node_errs = c.node_errs;
    v.stopped = run.stopped;
    v.node_offs = c.node_offs;
}

/** @brief The plane of @p n servos on that node, its page open.
 *  @param n How many, S1 on. */
static inline void up(unsigned n)
{
    bn_up(n, 30u, RCNODE_SSRC_BENCH);
    for (unsigned k = 0u; k < 10u; ++k) {   /* free over TEST's range */
        bn.port[k].sv.cfg.limit_lo_us = 1150u;
        bn.port[k].sv.cfg.limit_hi_us = 1850u;
    }
    run.sv = bn.port[1].sv;
    core_up(7400u);
    run_see = halt_see;
    bn_ms(1000u);
    bn_open();
}

/** @brief CENTER's row of all the ports, on its hold. */
static inline void row_held(unsigned servos, plane_run_t kind)
{
    up(servos);
    bn_start(kind, false);
    CHECK(bn_ready());
    bn_hold();
}

static inline void down(void)
{
    bn_down();
    core_down();
}

/** @brief A person's 2s hold resets the panel's STOP. */
static inline void reset(void)
{
    core_release();
    run_stop(false);
}
