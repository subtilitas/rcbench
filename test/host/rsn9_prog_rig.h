/*
 * The bench the rsn9_prog suites run on: board 4 as
 * firmware/iomcu/src/iomcu_rsn9.c runs it, through the same decisions
 * (shared/rsn9/rsn9_glue.c): the POWER page, the rail controller over the
 * board model of rsn9_fake.h, the session's rail (rsn9_prog.c over
 * prog_rail.c) and the SUPPLY page.  What the firmware reads from the
 * pages and sessions (rsn9_glue_in_t) a case sets here: the heartbeat in
 * g_rctx.power.beat_alive, the active ports in g_rctx.active, the
 * throttle outputs in g_throttle, an ESC wire or YGE hold of the target
 * in g_esc_held, the session's port with prog_rail_port().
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
#include "rsn9_glue.h"
#include "rsn9_power.h"
#include "rsn9_prog.h"
#include "rsn9_rail.h"
#include "supply_page.h"

/** The rail's voltage the panel set, mV. */
#define RAIL_MV 5000u

static fake_t          g_f;
static rsn9_glue_t     g_n;
static prog_rail_ctx_t g_rctx;      /* the heartbeat and the active ports */
static supply_page_t   g_sp;
static uint16_t        g_trips;     /* TRIPPED bits the passes raised */
static uint16_t        g_k_ons;     /* port k's rising edges in the board */
/* A case stalls the RAIL readings: the steps count none. */
static bool            g_no_samples;
/* The throttle outputs power_throttle() names, and whether an ESC wire
 * or YGE session holds its target. */
static uint16_t        g_throttle;
static bool            g_esc_held;
/* The heartbeat from the board model (fake_hb()) and a link failsafe, as
 * safety_gate_supply_ok() reads them at each call; else
 * g_rctx.power.beat_alive. */
static bool            g_hb_model;
static bool            g_failsafe;
/* The session pages as read_in() reads them: KST or Hitec, ESC wire and
 * YGE, each its hold and its write (rsn9_glue_hold()). */
static bool            g_prog_hold, g_esc_hold, g_yge_hold;
/* The outputs of the two programming ports, as rsn9_glue_k_of() builds
 * them; rig_pass() asks the CONNECT mask over them every pass. */
static int             g_conn_k[2] = { PROG_RAIL_NO_PORT, PROG_RAIL_NO_PORT };
static bool            g_prog_wr, g_esc_wr, g_yge_wr;

/* The glue's parts, by the names the cases use. */
#define g_pw      (g_n.pg)
#define g_c       (g_n.ctl)
#define g_rail    (g_n.rail)
#define g_set_mv  (g_n.set_mv)
#define g_kept    (g_n.kept)
#define g_started (g_n.started)

/* A RAIL reading this far over the rail, mV: a case moves the reading out
 * of the session's band without blocking the gate tests. */
static uint16_t        g_rail_offset_mv;

static inline uint16_t rig_rail_mv(void *ctx)
{
    return (uint16_t)(fake_rail(ctx) + g_rail_offset_mv);
}

/* ------------------------------------------------------------- the glue */

/* What iomcu_rsn9.c's read_in() reads, with the session's hold. */
static inline rsn9_glue_in_t rig_in(bool held, bool writing)
{
    rsn9_glue_in_t in;
    memset(&in, 0, sizeof(in));
    in.sp       = &g_sp;
    in.beat_ok  = g_hb_model ? (fake_hb(&g_f) && !g_failsafe)
                             : g_rctx.power.beat_alive;
    in.throttle = g_throttle;
    in.active   = g_rctx.active;
    in.k        = (int)g_rail.port;
    in.esc_held = g_esc_held;
    in.held     = held;
    in.writing  = writing;
    return in;
}

/* What read_in() reads now, the hold and write from the session pages. */
static inline rsn9_glue_in_t rig_now(void)
{
    rsn9_glue_in_t in = rig_in(false, false);
    rsn9_glue_hold(&in, g_prog_hold, g_esc_hold, g_yge_hold, g_prog_wr,
                   g_esc_wr, g_yge_wr);
    return in;
}

static inline uint16_t rig_throttles(void)
{
    const rsn9_glue_in_t in = rig_now();
    return rsn9_glue_throttles(&in);
}

static inline void drive(void)
{
    rsn9_glue_drive(&g_n);
}

/* Board 4's side of the session, read now, for the cases that call
 * rsn9_prog.c directly. */
static inline rsn9_prog_io_t io(void)
{
    rsn9_prog_io_t o;
    o.pg = &g_pw;
    o.sp = &g_sp;
    o.set_mv = &g_set_mv;
    rsn9_rail_status(&g_c, &o.st);
    o.samples = g_n.samples;
    const uint16_t dis = (g_n.dis_k >= 0) ? (uint16_t)(1u << g_n.dis_k) : 0u;
    o.settling = g_n.dis_live ? 0u : dis;
    o.live = g_n.dis_live ? dis : 0u;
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
    rsn9_glue_page_rd(&g_n, 0u, (uint8_t)i, 1u, &v);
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

/* The panel's POWER write of one register: power_page_wr(). */
static inline uint8_t pw_write(unsigned r, uint16_t v, uint32_t now)
{
    const rsn9_glue_in_t in = rig_now();
    return rsn9_glue_page_wr(&g_n, &in, (uint8_t)r, 1u, &v, now);
}

static inline void rail_view(supply_port_view_t *out)
{
    const rsn9_glue_in_t in = rig_now();
    rsn9_glue_view(&g_n, &in, out);
}

/* rsn_prog_set(): the reason of a refusal as REASON keeps it. */
static inline bool rail_set_why(bool on, uint16_t mv, rsn9_reason_t *why)
{
    const rsn9_glue_in_t in = rig_now();
    const rsn9_reason_t kept = g_n.kept;
    g_n.kept = RSN9_R_NONE;
    const bool taken = rsn9_glue_set(&g_n, &in, on, mv, g_f.now, NULL);
    const rsn9_reason_t w = taken ? RSN9_R_NONE : g_n.kept;
    if (w == RSN9_R_NONE && g_n.kept == RSN9_R_NONE) {
        g_n.kept = kept;
    }
    if (why != NULL) {
        *why = w;
    }
    return taken;
}

static inline bool rail_set(bool on, uint16_t mv)
{
    return rail_set_why(on, mv, NULL);
}

/* rsn_prog_tell() with the session pages as they stand. */
static inline void rail_tell_now(void)
{
    const rsn9_glue_in_t in = rig_now();
    rsn9_glue_tell(&g_n, &in, g_f.now);
}

/* rsn_prog_tell() with every page's hold and write set first. */
static inline void rail_tell_pages(bool prog_h, bool esc_h, bool yge_h,
                                   bool prog_w, bool esc_w, bool yge_w)
{
    g_prog_hold = prog_h;
    g_esc_hold  = esc_h;
    g_yge_hold  = yge_h;
    g_prog_wr   = prog_w;
    g_esc_wr    = esc_w;
    g_yge_wr    = yge_w;
    rail_tell_now();
}

/* A KST or Hitec session's hold and write (the PROG pages), told. */
static inline void rail_tell(bool held, bool writing)
{
    rail_tell_pages(held, false, false, writing, false, false);
}

/* rsn_off(): a lost heartbeat, the link failsafe or a STOP. */
static inline bool rig_off(void)
{
    return rsn9_glue_off(&g_n);
}

/* One millisecond: the board, rsn_pass(), then ports_tell_supply()'s
 * rsn_prog_tell() as main.c runs them. */
static inline void rig_pass(void)
{
    const bool k_was = g_rail.port >= 0
                       && ((ports_driven() >> (unsigned)g_rail.port) & 1u);
    fake_tick(&g_f);
    const rsn9_glue_in_t in = rig_now();
    g_trips |= rsn9_glue_pass(&g_n, &in, g_f.now);
    if (g_no_samples) {
        --g_n.samples;          /* that step took no RAIL reading */
    }
    rail_tell_now();
    /* main.c's ports_exclusive(): CONNECT's mask every pass. */
    (void)rsn9_glue_refused(&g_n, g_rctx.active, g_conn_k, 2u, 0u);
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

/* main.c on board 4: the safety gate's off edge (the heartbeat as the
 * firmware sees it, fake_hb(), going untrusted, or the link failsafe
 * starting) and rsn9_glue_port_gate() for port_safe and port_stop.  From
 * the first call on, the glue reads the heartbeat from the model at each
 * call (safety_gate_supply_ok()). */
static bool g_hb_was = true;
static bool g_fs_was;
static inline void rig_port_gate(bool failsafe, bool *safe, bool *stop)
{
    const bool hb = fake_hb(&g_f);
    const bool gate_off = (g_hb_was && !hb) || (failsafe && !g_fs_was);
    rsn9_glue_port_gate(&g_n, hb && !failsafe, failsafe, gate_off, false,
                        safe, stop);
    g_hb_was = hb;
    g_fs_was = failsafe;
    g_hb_model = true;
    g_failsafe = failsafe;
}

/* The bench at its start: board model and glue fresh, the page with the
 * switches, a live heartbeat, the session on port @p k with no hold yet. */
static inline void rig_start(int k)
{
    fake_init(&g_f);
    g_f.hw.rail_mv = rig_rail_mv;
    g_rail_offset_mv = 0u;
    rsn9_glue_init(&g_n, &g_f.hw, false);
    prog_rail_port(&g_rail, k);
    memset(&g_rctx, 0, sizeof(g_rctx));
    g_rctx.power.beat_alive  = true;
    g_rctx.power.limits_held = true;
    supply_page_init(&g_sp);
    g_trips = 0u;
    g_k_ons = 0u;
    g_no_samples = false;
    g_throttle = 0u;
    g_esc_held = false;
    g_hb_was = true;
    g_hb_model = false;
    g_failsafe = false;
    g_fs_was = false;
    g_prog_hold = g_esc_hold = g_yge_hold = false;
    g_prog_wr = g_esc_wr = g_yge_wr = false;
    g_conn_k[0] = k;
    g_conn_k[1] = PROG_RAIL_NO_PORT;
}
