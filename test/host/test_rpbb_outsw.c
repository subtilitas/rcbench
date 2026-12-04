/**
 * @file test_rpbb_outsw.c
 * @brief Output disconnect and leg enable sequence, heartbeat line
 *        (firmware/rpbb/core/rpbb_outsw.c).
 *
 * Under test: DCON high and legs off for 18ms after a connect, legs on at
 * 18,000us and not at 17,999us, also across the 2^32us wrap; a fault, a
 * lost heartbeat and a dropped connect each open the output and stop the
 * legs in the same tick from every state; a fault that clears needs a new
 * connect wait; a stop that is not a fault keeps the output connected and
 * restarts without a wait; run without connect never switches; clamp
 * current (CLAMPk) opens the output and stops the legs in the same tick
 * from every state and holds them until CLAMPk is low and VOUT is below
 * the trip level, then a new 18ms wait.  Heartbeat
 * line: a rising edge at least every 10ms (every 4ms) over 1s of 1ms
 * calls with jitter, none once the loop is found stopped, and not again
 * when it comes back.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_outsw.h"

/** @brief Inputs: connect and run asked, no fault, heartbeat good, no
 *         clamp current, output at 5V under a 6V trip level. */
static rpbb_outsw_in_t asked(void)
{
    rpbb_outsw_in_t in;
    memset(&in, 0, sizeof in);
    in.connect = true;
    in.run = true;
    in.hb_ok = true;
    in.vout_mv = 5000;
    in.vtrip_mv = 6000;
    return in;
}

/** @brief Run the sequence from OPEN to CLOSED, starting at @p t0. */
static void close_at(rpbb_outsw_t *s, uint32_t t0)
{
    rpbb_outsw_init(s);
    const rpbb_outsw_in_t in = asked();
    (void)rpbb_outsw_step(s, &in, t0);
    (void)rpbb_outsw_step(s, &in, t0 + RPBB_DCON_CLOSE_US);
}

TEST_CASE(legs_wait_18ms_after_dcon)
{
    static const uint32_t starts[] = {0u, 1000u, 0xFFFFFFFFu - 5000u};
    for (size_t i = 0; i < sizeof starts / sizeof starts[0]; ++i) {
        const uint32_t t0 = starts[i];
        rpbb_outsw_t s;
        rpbb_outsw_init(&s);
        const rpbb_outsw_in_t in = asked();
        rpbb_outsw_out_t o = rpbb_outsw_step(&s, &in, t0);
        CHECK(o.dcon);
        CHECK(!o.legs_on);
        CHECK_EQ(s.st, RPBB_SW_CLOSING);
        o = rpbb_outsw_step(&s, &in, t0 + 17999u);
        CHECK(o.dcon);
        CHECK(!o.legs_on);
        o = rpbb_outsw_step(&s, &in, t0 + 18000u);
        CHECK(o.dcon);
        CHECK(o.legs_on);
        CHECK_EQ(s.st, RPBB_SW_CLOSED);
    }
}

TEST_CASE(fault_heartbeat_and_disconnect_open_from_every_state)
{
    for (unsigned cause = 0; cause < 3; ++cause) {
        for (unsigned state = 0; state < 3; ++state) {
            rpbb_outsw_t s;
            rpbb_outsw_init(&s);
            rpbb_outsw_in_t in = asked();
            if (state >= 1) {
                (void)rpbb_outsw_step(&s, &in, 0);
            }
            if (state == 2) {
                (void)rpbb_outsw_step(&s, &in, RPBB_DCON_CLOSE_US);
            }
            CHECK_EQ(s.st, (rpbb_sw_state_t)state);
            if (cause == 0) {
                in.fault = true;
            } else if (cause == 1) {
                in.hb_ok = false;
            } else {
                in.connect = false;
            }
            const rpbb_outsw_out_t o =
                rpbb_outsw_step(&s, &in, RPBB_DCON_CLOSE_US + 10u);
            CHECK(!o.dcon);
            CHECK(!o.legs_on);
            CHECK_EQ(s.st, RPBB_SW_OPEN);
        }
    }
}

TEST_CASE(a_cleared_fault_needs_a_new_wait)
{
    rpbb_outsw_t s;
    close_at(&s, 0);
    rpbb_outsw_in_t in = asked();
    in.fault = true;
    rpbb_outsw_out_t o = rpbb_outsw_step(&s, &in, 20000);
    CHECK(!o.dcon);
    /* the latch stays: still open 1s later */
    o = rpbb_outsw_step(&s, &in, 1020000);
    CHECK(!o.dcon);
    CHECK(!o.legs_on);
    in.fault = false;
    o = rpbb_outsw_step(&s, &in, 1030000);
    CHECK(o.dcon);
    CHECK(!o.legs_on);
    o = rpbb_outsw_step(&s, &in, 1030000 + 17999);
    CHECK(!o.legs_on);
    o = rpbb_outsw_step(&s, &in, 1030000 + 18000);
    CHECK(o.legs_on);
}

TEST_CASE(a_stop_keeps_the_output_connected)
{
    rpbb_outsw_t s;
    close_at(&s, 0);
    rpbb_outsw_in_t in = asked();
    in.run = false;
    rpbb_outsw_out_t o = rpbb_outsw_step(&s, &in, 30000);
    CHECK(o.dcon);
    CHECK(!o.legs_on);
    in.run = true;
    o = rpbb_outsw_step(&s, &in, 30010);
    CHECK(o.dcon);
    CHECK(o.legs_on);
}

TEST_CASE(run_without_connect_never_switches)
{
    rpbb_outsw_t s;
    rpbb_outsw_init(&s);
    rpbb_outsw_in_t in = asked();
    in.connect = false;
    for (uint32_t t = 0; t < 100000; t += 1000) {
        const rpbb_outsw_out_t o = rpbb_outsw_step(&s, &in, t);
        CHECK(!o.dcon);
        CHECK(!o.legs_on);
    }
}

TEST_CASE(heartbeat_edges_while_the_loop_runs)
{
    rpbb_hbout_t h;
    rpbb_hbout_init(&h, 0);
    bool prev = false;
    uint32_t last_rise = 0;
    uint32_t max_gap = 0;
    unsigned rises = 0;
    /* 1ms calls with up to 300us of jitter, 1s */
    for (uint32_t k = 1; k <= 1000; ++k) {
        const uint32_t now = k * 1000u + (k * 37u) % 300u;
        const bool lv = rpbb_hbout_step(&h, true, now);
        if (lv && !prev) {
            if (rises > 0 && now - last_rise > max_gap) {
                max_gap = now - last_rise;
            }
            last_rise = now;
            ++rises;
        }
        prev = lv;
    }
    CHECK(rises >= 200);
    CHECK(max_gap < RPBB_HB_MONO_US);
    CHECK(max_gap <= 5300); /* 4ms + one call period + jitter */
    /* the loop stops: low at once, and stays low */
    CHECK(!rpbb_hbout_step(&h, false, 1001000));
    for (uint32_t k = 0; k < 100; ++k) {
        CHECK(!rpbb_hbout_step(&h, true, 1002000 + k * 1000));
    }
}

TEST_CASE(clamp_current_opens_the_output_until_vout_is_below_the_trip)
{
    for (unsigned state = 0; state < 3; ++state) {
        rpbb_outsw_t s;
        rpbb_outsw_init(&s);
        rpbb_outsw_in_t in = asked();
        if (state >= 1) {
            (void)rpbb_outsw_step(&s, &in, 0);
        }
        if (state == 2) {
            (void)rpbb_outsw_step(&s, &in, RPBB_DCON_CLOSE_US);
        }
        /* CLAMPk high: DCON low and legs off in the same tick */
        in.clamp = true;
        in.vout_mv = 6500;
        rpbb_outsw_out_t o = rpbb_outsw_step(&s, &in, 20000);
        CHECK(!o.dcon);
        CHECK(!o.legs_on);
        CHECK_EQ(s.st, RPBB_SW_CLAMPED);
        CHECK(o.clamped);
        /* clamp current gone, output still at the trip level: held */
        in.clamp = false;
        in.vout_mv = 6000;
        o = rpbb_outsw_step(&s, &in, 30000);
        CHECK(!o.dcon);
        CHECK(!o.legs_on);
        CHECK_EQ(s.st, RPBB_SW_CLAMPED);
        /* below the trip but the clamp current back: held */
        in.clamp = true;
        in.vout_mv = 5999;
        o = rpbb_outsw_step(&s, &in, 40000);
        CHECK(o.clamped);
        CHECK_EQ(s.st, RPBB_SW_CLAMPED);
        /* both gone: the output closes again with a full 18ms wait */
        in.clamp = false;
        o = rpbb_outsw_step(&s, &in, 50000);
        CHECK(o.dcon);
        CHECK(!o.legs_on);
        CHECK(!o.clamped);
        CHECK_EQ(s.st, RPBB_SW_CLOSING);
        o = rpbb_outsw_step(&s, &in, 50000 + 17999);
        CHECK(!o.legs_on);
        o = rpbb_outsw_step(&s, &in, 50000 + 18000);
        CHECK(o.legs_on);
    }
}

TEST_CASE(a_clamp_stop_ends_in_open_without_a_connect_and_yields_to_a_fault)
{
    rpbb_outsw_t s;
    close_at(&s, 0);
    rpbb_outsw_in_t in = asked();
    in.clamp = true;
    (void)rpbb_outsw_step(&s, &in, 20000);
    in.clamp = false;
    in.connect = false;
    rpbb_outsw_out_t o = rpbb_outsw_step(&s, &in, 30000);
    CHECK_EQ(s.st, RPBB_SW_OPEN);
    CHECK(!o.dcon);
    /* a fault during a clamp stop: open, and the fault rules from then */
    in.connect = true;
    in.clamp = true;
    (void)rpbb_outsw_step(&s, &in, 40000);
    in.clamp = false;
    in.fault = true;
    in.vout_mv = 0;
    o = rpbb_outsw_step(&s, &in, 50000);
    CHECK(!o.dcon);
    CHECK(!o.legs_on);
}

int main(void)
{
    RUN(legs_wait_18ms_after_dcon);
    RUN(fault_heartbeat_and_disconnect_open_from_every_state);
    RUN(a_cleared_fault_needs_a_new_wait);
    RUN(a_stop_keeps_the_output_connected);
    RUN(run_without_connect_never_switches);
    RUN(heartbeat_edges_while_the_loop_runs);
    RUN(clamp_current_opens_the_output_until_vout_is_below_the_trip);
    RUN(a_clamp_stop_ends_in_open_without_a_connect_and_yields_to_a_fault);
    return test_summary("rpbb_outsw");
}
