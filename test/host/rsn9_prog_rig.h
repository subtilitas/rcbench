/*
 * The bench the rsn9_prog suites run on: board 4's POWER page
 * (power_page.c), the session's rail (prog_rail.c and rsn9_prog.c), the
 * SUPPLY page, and the rsn9 rail controller (rsn9_rail.c) over the board
 * model of rsn9_fake.h, wired as firmware/iomcu/src/iomcu_rsn9.c wires
 * them: the page drives the controller (RAIL at RAIL_MV, each port of
 * PORT_ON, only changes passed on), the controller steps once a
 * millisecond with one RAIL reading a step, a FAULT while the page asks
 * for the rail trips the page, and the session's view, request and hold
 * go through rsn9_prog_view(), rsn9_prog_set() and rsn9_prog_tell().
 *
 * For test_rsn9_prog.c, test_rsn9_prog_esc.c and test_rsn9_prog_yge.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "link_msg.h"
#include "link_pages.h"
#include "outputs.h"
#include "power_page.h"
#include "prog_rail.h"
#include "rsn9_fake.h"
#include "rsn9_power.h"
#include "rsn9_prog.h"
#include "rsn9_rail.h"
#include "supply_page.h"

/** The rail's voltage the panel set, mV. */
#define RAIL_MV 5000u

static fake_t          g_f;
static rsn9_rail_t     g_c;
static power_page_t    g_pw;
static prog_rail_t     g_rail;
static prog_rail_ctx_t g_rctx;
static supply_page_t   g_sp;
static uint16_t        g_set_mv;    /* RAIL_MV */
static uint16_t        g_samples;   /* the controller's steps */
static bool            g_req_on;    /* drive(): the rail as last asked */
static uint16_t        g_req_mv;
static uint16_t        g_req_ports;
static rsn9_reason_t   g_kept;      /* REASON kept */
static uint16_t        g_trips;     /* TRIPPED bits the passes raised */
static uint16_t        g_k_ons;     /* port k's rising edges in the board */
/* A case stalls the RAIL readings: the steps count none. */
static bool            g_no_samples;
/* The throttle outputs power_throttle() names, and whether an ESC wire
 * or YGE session holds its target: iomcu_rsn9.c's throttles(). */
static uint16_t        g_throttle;
static bool            g_esc_held;
/* The session's ON started the rail, and that start runs: s_started. */
static bool            g_started;

/* A RAIL reading this far over the rail, mV: a case moves the reading out
 * of the session's band without blocking the gate tests. */
static uint16_t        g_rail_offset_mv;

static inline uint16_t rig_rail_mv(void *ctx)
{
    return (uint16_t)(fake_rail(ctx) + g_rail_offset_mv);
}

/* ------------------------------------------------------------- the glue */

/* What the page decides, to the controller: iomcu_rsn9.c's drive(). */
static inline void drive(void)
{
    const bool on = power_rail_driven(&g_pw);
    if (on != g_req_on || (on && g_set_mv != g_req_mv)) {
        if (on && !g_req_on) {
            g_kept = RSN9_R_NONE;
        }
        rsn9_rail_request(&g_c, on, g_set_mv);
        g_req_on = on;
        g_req_mv = g_set_mv;
    }
    const uint16_t ports = on ? power_port_on(&g_pw) : 0u;
    for (uint8_t k = 0u; k < LINK_PW_PORTS; ++k) {
        const uint16_t bit = (uint16_t)(1u << k);
        if (((ports ^ g_req_ports) & bit) != 0u) {
            rsn9_rail_port_enable(&g_c, k, (ports & bit) != 0u);
        }
    }
    g_req_ports = ports;
}

/* Board 4's side, read now: iomcu_rsn9.c's prog_io(). */
static inline rsn9_prog_io_t io(void)
{
    rsn9_prog_io_t o;
    o.pg = &g_pw;
    o.sp = &g_sp;
    o.set_mv = &g_set_mv;
    rsn9_rail_status(&g_c, &o.st);
    o.samples = g_samples;
    return o;
}

static inline rsn9_status_t ctl(void)
{
    rsn9_status_t st;
    rsn9_rail_status(&g_c, &st);
    return st;
}

static inline uint16_t pw_reg(unsigned i)
{
    uint16_t v = 0xFFFFu;
    power_read(&g_pw, (uint8_t)i, 1u, &v);
    return v;
}

/* PORT_ON as the page drives it. */
static inline uint16_t ports_on(void)
{
    return power_port_on(&g_pw);
}

/* The ports the controller drives high. */
static inline uint16_t ports_driven(void)
{
    return ctl().ports;
}

/* The throttles the session's rules judge: iomcu_rsn9.c's throttles(). */
static inline uint16_t rig_throttles(void)
{
    return rsn9_prog_throttle(g_throttle, g_rail.port, g_esc_held);
}

/* The panel's POWER write of one register, as iomcu_rsn9.c's
 * power_page_wr() applies it: a RAIL 0 first through the session's rules,
 * the controller's OFF unless a write holds the rail (ctl_off()), then the
 * page's registers through the session's rules, then drive(). */
static inline uint8_t pw_write(unsigned r, uint16_t v, uint32_t now)
{
    if (g_throttle != 0u) {
        g_rctx.power.throttle = rig_throttles();
    }
    rsn9_status_t st;
    rsn9_rail_status(&g_c, &st);
    rsn9_power_plan_t plan;
    rsn9_power_plan((uint8_t)r, 1u, &v, &st, power_rail(&g_pw), &plan);
    if (plan.off_first) {
        static const uint16_t k_off = 0u;
        (void)prog_rail_write(&g_rail, &g_pw, LINK_PW_RAIL, 1u, &k_off,
                              &g_rctx, now);
        if (rsn9_prog_off_now(&g_pw)) {
            rsn9_rail_request(&g_c, false, g_set_mv);
        }
    }
    uint8_t nack = plan.nack;
    if (nack == 0u && plan.page_n != 0u
        && rsn9_prog_bec_refuses(&g_pw, (uint8_t)r, plan.page_n, &v)) {
        nack = (uint8_t)LINK_NACK_BAD_VALUE;
    }
    if (nack == 0u && plan.page_n != 0u) {
        nack = prog_rail_write(&g_rail, &g_pw, (uint8_t)r, plan.page_n, &v,
                               &g_rctx, now);
    }
    drive();
    return nack;
}

static inline void rail_view(supply_port_view_t *out)
{
    rsn9_prog_io_t o = io();
    rsn9_prog_view(&g_rail, &o, out);
}

static inline bool rail_set_why(bool on, uint16_t mv, rsn9_reason_t *why)
{
    if (g_throttle != 0u) {
        g_rctx.power.throttle = rig_throttles();
    }
    rsn9_prog_io_t o = io();
    const bool driven = power_rail_driven(&g_pw);
    const bool taken = rsn9_prog_set(&g_rail, &o, on, mv, &g_rctx, g_f.now,
                                     why);
    if (rsn9_prog_started(driven, taken, on, &g_pw)) {
        g_started = true;
    }
    drive();
    return taken;
}

static inline bool rail_set(bool on, uint16_t mv)
{
    rsn9_reason_t why;
    const bool taken = rail_set_why(on, mv, &why);
    if (why != RSN9_R_NONE) {
        g_kept = why;
    }
    return taken;
}

/* The rail told of the session's hold and write: ports_tell_supply(). */
static inline void rail_tell(bool held, bool writing)
{
    rsn9_prog_io_t o = io();
    rsn9_prog_tell(&g_rail, &o, held, writing, &g_rctx, g_f.now);
    drive();
    g_started = rsn9_prog_start_runs(g_started, held,
                                     power_rail_driven(&g_pw), g_c.state);
}

/* main.c's port_safe and port_stop on board 4 for a heartbeat as the
 * firmware sees it (fake_hb(), the monitor's 150ms window) and the link
 * failsafe: the F8 pause of a start the holding session's ON began is no
 * loss to that session; a fall of the heartbeat outside it is a stop. */
static bool g_hb_was = true;
static inline void rig_port_gate(bool failsafe, bool *safe, bool *stop)
{
    const bool hb = fake_hb(&g_f);
    const bool own = rsn9_prog_own_pause(g_started, g_rail.held, g_c.state)
                     && !failsafe;
    const bool off_edge = (g_hb_was && !hb) || failsafe;
    *safe = own || (hb && !failsafe);
    *stop = off_edge && !own;
    g_hb_was = hb;
}

/* One millisecond: the board, the controller's step and its trip, the
 * page driven, and the session told as it stands. */
static inline void rig_pass(void)
{
    const bool k_was = (ports_driven() >> (unsigned)(g_rail.port & 0xF)) & 1u;
    fake_tick(&g_f);
    const rsn9_state_t was = g_c.state;
    rsn9_rail_step(&g_c, g_f.now);
    if (!g_no_samples) {
        ++g_samples;
    }
    const rsn9_status_t st = ctl();
    g_pw.bec = st.bec;          /* rsn_pass(): the controller's BEC check */
    const uint16_t trip = rsn9_power_trip(was, &st, g_req_on);
    if (st.state == RSN9_ST_FAULT && was != RSN9_ST_FAULT) {
        g_kept = st.reason;
    }
    if (trip != 0u) {
        g_trips |= trip;
        power_trip(&g_pw, trip);
        prog_rail_off(&g_rail);
    }
    if (g_throttle != 0u) {
        g_rctx.power.throttle = rig_throttles();
    }
    (void)power_hold(&g_pw, rig_throttles());   /* rsn_pass() */
    drive();
    rail_tell(g_rail.held, g_rail.writing);
    if (g_rail.port >= 0) {
        const bool k_now = (ports_driven() >> (unsigned)g_rail.port) & 1u;
        if (k_now && !k_was) {
            ++g_k_ons;
        }
    }
}

static inline void rig_run(unsigned ms)
{
    for (unsigned i = 0; i < ms; ++i) {
        rig_pass();
    }
}

/* An ON and the passes until the controller drives port k, @p max ms at
 * most: the ms it took, or 0 when the ON was refused, max + 1 when port k
 * did not come. */
static inline unsigned rail_on_within(uint16_t mv, unsigned max)
{
    const uint16_t bit = (uint16_t)(1u << (unsigned)g_rail.port);
    if (!rail_set(true, mv)) {
        return 0u;
    }
    for (unsigned i = 1; i <= max; ++i) {
        rig_pass();
        if ((ports_driven() & bit) != 0u) {
            return i;
        }
    }
    return max + 1u;
}

static inline bool rail_on(uint16_t mv)
{
    const unsigned t = rail_on_within(mv, 3000u);
    return t != 0u && t <= 3000u;
}

/* The panel's RAIL 1 with ports @p want, and the passes until the
 * controller drives them, 3000ms at most. */
static inline bool panel_on(uint16_t want)
{
    if (pw_write(LINK_PW_RAIL, 1u, g_f.now) != 0u
        || pw_write(LINK_PW_PORT_WANT, want, g_f.now) != 0u) {
        return false;
    }
    for (unsigned i = 0; i < 3000u; ++i) {
        rig_pass();
        if (ctl().state == RSN9_ST_RUN && ports_driven() == want) {
            return true;
        }
    }
    return false;
}

/* The bench at its start: board model and controller fresh, the page with
 * the switches, everything a RAIL 1 wants, the session on port @p k with
 * no hold yet. */
static inline void rig_start(int k)
{
    fake_init(&g_f);
    g_f.hw.rail_mv = rig_rail_mv;
    g_rail_offset_mv = 0u;
    rsn9_rail_init(&g_c, &g_f.hw);
    power_init(&g_pw, true, true);
    prog_rail_init(&g_rail);
    prog_rail_port(&g_rail, k);
    memset(&g_rctx, 0, sizeof(g_rctx));
    g_rctx.power.beat_alive  = true;
    g_rctx.power.limits_held = true;
    supply_page_init(&g_sp);
    g_set_mv = RAIL_MV;
    g_samples = 0u;
    g_req_on = false;
    g_req_mv = 0u;
    g_req_ports = 0u;
    g_kept = RSN9_R_NONE;
    g_trips = 0u;
    g_k_ons = 0u;
    g_no_samples = false;
    g_throttle = 0u;
    g_esc_held = false;
    g_started = false;
    g_hb_was = true;
}
