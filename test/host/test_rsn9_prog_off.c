/**
 * @file
 * @brief What refuses a session's ON on board 4's servo rail
 *         (shared/rsn9/rsn9_prog.c): the panel's OFF alone, which the port's
 *         view says with off_asked, or anything at fault beside it.
 *
 * Under test: PORT_WANT without the session's bit, RAIL 0 and SUPPLY's OFF
 * each alone; beside a trip, a refusing converter, a throttle on the port, a
 * lost heartbeat, a discharge that failed and an ON that timed out, before the
 * OFF and after it, the fault gone again; both words cleared as a session ends
 * and as the next begins; a fault that stands before a pass took it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "link_pages_power.h"
#include "link_pages_supply.h"

#include "rsn9_prog_rig.h"

#define K     4          /* the session's port, S5 */
#define K_BIT 0x0010u

/* The session holds the port and writes when @p writing. */
static void hold(bool writing)
{
    rail_tell(true, writing);
}

/* What else can stand beside the panel's OFF on this board. */
enum { BESIDE_TRIP, BESIDE_CONVERTER, BESIDE_THROTTLE, BESIDE_BEAT,
       BESIDE_LIVE, BESIDE_LATE, BESIDE_NONE, BESIDES };

/* 5ms of @p f, and gone again. */
static void beside(int f)
{
    const prog_rail_ctx_t was = g_rctx;

    if (f == BESIDE_TRIP) {
        power_trip(&g_pw, LINK_PW_TRIP_RAIL);   /* rsn9_glue_pass() on one */
        prog_rail_off(&g_rail);
    } else if (f == BESIDE_LATE) {
        g_rail.pending = true;                  /* an ON that times out */
        g_rail.want_mv = 1u;
        g_rail.pend_t0 = g_f.now - PROG_RAIL_WAIT_MS;
    }
    g_f.sw_fitted = f != BESIDE_CONVERTER;
    g_throttle = f == BESIDE_THROTTLE ? K_BIT : 0u;
    g_rctx.power.beat_alive = f != BESIDE_BEAT;
    if (f == BESIDE_LIVE) {
        g_n.dis_k = K;                          /* its discharge failed */
        g_n.dis_live = true;
        rail_tell(true, false);
        g_n.dis_k = PROG_RAIL_NO_PORT;
        g_n.dis_live = false;
    }
    rig_run(5u);
    g_f.sw_fitted = true;
    g_throttle = 0u;
    g_rctx = was;
    g_pw.tripped = 0u;                          /* a RAIL 1 clears it */
    rig_run(5u);
}

/* The panel's OFF, by PORT_WANT, by RAIL 0 or by SUPPLY's, is the only thing
 * that refuses an ON with nothing beside it, before it or after it, gone or
 * not; the next session starts with no word of this one. */
TEST_CASE(a_panels_off_beside_a_fault_is_no_off_alone)
{
    supply_port_view_t v;

    for (int f = 0; f < BESIDES; ++f) {
        for (int how = 0; how < 3; ++how) {
            /* An OFF ends a waiting ON: none times out after it. */
            for (int first = f == BESIDE_LATE ? 1 : 0; first < 2; ++first) {
                rig_start(K);
                rig_run(100u);
                CHECK(panel_on(0x0001u));
                hold(false);
                CHECK(rail_on(RAIL_MV));
                CHECK(rail_set(false, 0u));     /* a cycle's off time */
                rig_run(200u);
                rail_view(&v);
                CHECK(!v.off_asked && !v.fault);
                if (first != 0) {
                    beside(f);
                }
                if (how == 2) {
                    const uint16_t off = 0u;
                    outputs_t o;

                    outputs_init(&o, 0u);
                    supply_page_hold(&g_sp, true);
                    CHECK_EQ(supply_page_write(&g_sp, LINK_SP_OUTPUT, 1u,
                                               &off, &o, true), 0u);
                } else {
                    CHECK_EQ(pw_write(how == 0 ? LINK_PW_PORT_WANT
                                               : LINK_PW_RAIL,
                                      how == 0 ? 1u : 0u, g_f.now), 0u);
                }
                rig_run(5u);
                if (first == 0) {
                    beside(f);
                }
                rail_view(&v);
                CHECK_EQ(v.off_asked, f == BESIDE_NONE);
                CHECK_EQ(v.fault, f != BESIDE_NONE);
                CHECK(v.latched);
                CHECK(!rail_set(true, RAIL_MV));
                supply_page_hold(&g_sp, false);
                rail_tell(false, false);
                CHECK(!g_rail.panel_off && !g_rail.fault);
                g_rail.panel_off = true;        /* left standing */
                rail_tell(true, false);
                CHECK(!g_rail.panel_off);
            }
        }
    }
}

/* A trip and a refusing converter that stand now, before any pass took
 * them. */
TEST_CASE(a_fault_that_stands_now_reads_at_once)
{
    supply_port_view_t v;

    rig_start(K);
    hold(false);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, g_f.now), 0u);
    rail_view(&v);
    CHECK(v.off_asked && !v.fault);
    g_pw.tripped = LINK_PW_TRIP_RAIL;
    rail_view(&v);
    CHECK(!v.off_asked && v.fault);
    g_pw.tripped = 0u;
    g_f.sw_fitted = false;
    rail_view(&v);
    CHECK(!v.off_asked && v.fault);
    g_f.sw_fitted = true;
    g_n.dis_k = K;                      /* port k's discharge failed */
    g_n.dis_live = true;
    rail_view(&v);
    CHECK(!v.off_asked && v.fault);
}

int main(void)
{
    RUN(a_panels_off_beside_a_fault_is_no_off_alone);
    RUN(a_fault_that_stands_now_reads_at_once);
    return test_summary("rsn9_prog_off");
}
