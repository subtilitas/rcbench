/**
 * @file
 * @brief The bench the prog_rail suites run on: the POWER page
 *         (shared/outputs/power_page.c), the session's rail (prog_rail.c) and
 *         the real SUPPLY page over a PD mini that reads back what it is asked
 *         in the same pass, wired as firmware/iomcu/src/iomcu_rsn.c wires them:
 *         the session's supply view and request go through prog_rail_view() and
 *         prog_rail_set(), the panel's POWER writes through prog_rail_write().
 *
 * The throttle outputs power_throttle() names are g_throttle, whether an
 * ESC wire or YGE session holds its target g_esc_held, and that target as
 * the firmware reads it from the session itself g_yge_pin (the pin of the
 * port YGE_PROG holds) and g_esc_pins (esc_port_target_pins()): rig_ctx()
 * puts them into g_rctx as iomcu_rsn.c's rail_ctx() does
 * (prog_rail_target(), prog_rail_throttle()).
 *
 * For test_prog_rail.c, test_prog_rail_kst.c, test_prog_rail_hitec.c,
 * test_prog_rail_esc.c and test_prog_rail_yge.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "link_msg.h"
#include "link_pages_power.h"
#include "link_pages_supply.h"
#include "out_bind.h"
#include "outputs.h"
#include "pdmini.h"
#include "power_page.h"
#include "prog_port.h"
#include "prog_rail.h"
#include "rsn_pins.h"
#include "supply_page.h"

/** The rail's voltage the panel set, mV, and its current limit, mA. */
#define RAIL_MV 5000u
#define RAIL_MA 2000u

static power_page_t    g_pw;
static prog_rail_t     g_rail;
static prog_rail_ctx_t g_rctx;
static supply_page_t   g_sp;
static pdmini_t        g_pd;
static outputs_t       g_sout;
static uint32_t        g_rnow;      /* the rail's clock, ms */
/* The PD mini's output follows its set point in the pass, unless a case
 * moves it by hand (g_pd_by_hand, g_pd.st.v_mv). */
static bool            g_pd_by_hand;
/* The module's output reading taken every pass, unless a case stalls it. */
static bool            g_pd_no_samples;
/* The throttle outputs power_throttle() names, and whether an ESC wire or
 * YGE session holds the session's output. */
static uint16_t        g_throttle;
static bool            g_esc_held;
static uint8_t         g_yge_pin = PROG_PORT_NO_PIN;
static uint64_t        g_esc_pins;
/* The output of the pin a programming page last asked for (s_asked_k):
 * every kst_hw_pin() call sets it, a refused CONNECT's too. */
static int             g_asked_k = PROG_RAIL_NO_PORT;

/* ------------------------------------------------------------- the pages */

/* iomcu_rsn.c's throttles(): the throttle outputs the session's rules, the
 * page's writes and the per-pass hold judge, without the ESC wire or YGE
 * session's own target. */
static inline uint16_t rig_throttles(void)
{
    const int k = prog_rail_target(outbind_roles((uint16_t)OUTBIND_BOARD_RSN),
                                   g_yge_pin, g_esc_pins);
    return prog_rail_throttle(g_throttle, k, g_esc_held);
}

/* iomcu_rsn.c's session_port() for an ESC wire or YGE session: its own
 * target while it holds one, else the pin last asked for. */
static inline int rig_session_port(void)
{
    const int t = prog_rail_target(outbind_roles((uint16_t)OUTBIND_BOARD_RSN),
                                   g_yge_pin, g_esc_pins);
    return (t != PROG_RAIL_NO_PORT) ? t : g_asked_k;
}

/* iomcu_rsn.c's rail_ctx(): the throttles into the context. */
static inline void rig_ctx(void)
{
    g_rctx.power.throttle = rig_throttles();
}

static inline uint16_t pw_reg(unsigned i)
{
    uint16_t v = 0xFFFFu;
    power_read(&g_pw, (uint8_t)i, 1u, &v);
    return v;
}

/* PORT_ON as driven. */
static inline uint16_t ports_on(void)
{
    return power_port_on(&g_pw);
}

/* The panel's POWER write of one register, through the session's rules. */
static inline uint8_t pw_write(unsigned r, uint16_t v, uint32_t now)
{
    return prog_rail_write(&g_rail, &g_pw, (uint8_t)r, 1u, &v, &g_rctx, now);
}

/* The PD mini's set point and output, as the SUPPLY page asks them. */
static inline bool pd_wants_on(void)
{
    return g_pd.want_output;
}

/* One pass of the SUPPLY page and the module. */
static inline void sp_pass(bool safe)
{
    /* The module's reading of this pass, then the page's step over it. */
    if (!g_pd_by_hand) {
        g_pd.st.v_mv = g_pd.st.output ? g_pd.st.set_mv : 0u;
    }
    if (!g_pd_no_samples) {
        ++g_pd.st.samples;
    }
    supply_page_step(&g_sp, safe, &g_pd);
    g_pd.st.output = g_pd.want_output;
    g_pd.st.set_mv = g_pd.want_mv;
    g_pd.st.set_ma = g_pd.want_ma;
}

/* The panel's SUPPLY OFF, as error_act() has supply_link_cut() write it. */
static inline void sp_panel_off(void)
{
    const uint16_t off = 0u;
    (void)supply_page_write(&g_sp, LINK_SP_OUTPUT, 1u, &off, &g_sout, true);
}

/* The session's supply view and request: iomcu_rsn.c's. */
static inline void rail_view(supply_port_view_t *out)
{
    supply_port_view_t pd;
    supply_page_port_view(&g_sp, &pd);
    prog_rail_view(&g_rail, &g_pw, &pd, out);
}

static inline bool rail_set(bool on, uint16_t mv, uint16_t ma)
{
    return prog_rail_set(&g_rail, &g_pw, &g_sp, on, mv, ma, &g_rctx, g_rnow);
}

/* What the rules are judged against, as the rail asks for it: iomcu_rsn.c's
 * rail_rules(). */
static unsigned g_rules;        /* times asked */

static inline void rail_rules(prog_rail_ctx_t *c)
{
    ++g_rules;
    *c = g_rctx;
}

/* The rail told of the session's hold and write: ports_tell_supply(). */
static inline void rail_tell(bool held, bool writing)
{
    prog_rail_tell(&g_rail, &g_pw, &g_sp, held, writing, rail_rules, g_rnow);
}

/* A pass of 1ms: the SUPPLY page, the module and the rail. */
static inline void rail_pass(void)
{
    sp_pass(true);
    ++g_rnow;
    rail_tell(g_rail.held, g_rail.writing);
}

/* An ON and the passes until port k is on, 400ms at most: whether the ON
 * was taken. */
static inline bool rail_on(uint16_t mv, uint16_t ma)
{
    const uint16_t bit = (uint16_t)(1u << (unsigned)g_rail.port);
    if (!rail_set(true, mv, ma)) {
        return false;
    }
    for (unsigned i = 0; i < 400u && (power_port_on(&g_pw) & bit) == 0u;
         ++i) {
        rail_pass();
    }
    return true;
}

/* The bench at its start: the POWER page with or without the switches,
 * everything a RAIL 1 wants, the session on port @p k, the PD mini wired
 * and answering, its output on at RAIL_MV when @p pd_on. */
static inline void rig_start(bool switches, int k, bool pd_on)
{
    static const uint16_t k_wiring[4] = { 1u, 8u, 9u, 1u };
    const uint16_t on[3] = { 1u, RAIL_MV, RAIL_MA };

    g_pd_by_hand = false;
    g_pd_no_samples = false;
    g_throttle = 0u;
    g_esc_held = false;
    g_yge_pin = PROG_PORT_NO_PIN;
    g_esc_pins = 0u;
    g_asked_k = k;
    power_init(&g_pw, switches, true);
    prog_rail_init(&g_rail);
    prog_rail_port(&g_rail, k);
    memset(&g_rctx, 0, sizeof(g_rctx));
    g_rctx.power.beat_alive  = true;
    g_rctx.power.limits_held = true;
    outputs_init(&g_sout, 0u);
    outputs_reserve_pins(&g_sout, (uint64_t)1u << 3);
    supply_page_init(&g_sp);
    pdmini_init(&g_pd, NULL, 0u);
    g_pd.answered = true;
    g_pd.state_known = true;
    g_pd.st.online = true;
    (void)supply_page_write(&g_sp, LINK_SP_ENABLE, 4u, k_wiring, &g_sout,
                            true);
    if (pd_on) {
        (void)supply_page_write(&g_sp, LINK_SP_OUTPUT, 3u, on, &g_sout,
                                true);
    }
    sp_pass(true);
    sp_pass(true);
}

/* A window of the sensor schedule with every port at @p mv. */
static inline void rig_window(uint16_t number, int32_t mv)
{
    int32_t v[LINK_PW_PORTS];
    for (unsigned k = 0; k < LINK_PW_PORTS; ++k) {
        v[k] = mv;
    }
    (void)power_window(&g_pw, 0u, number, v, LINK_PW_PORT_ALL, RAIL_MV);
}
