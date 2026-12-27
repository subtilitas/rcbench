/**
 * @file
 * @brief Programming on board 4's servo rail (shared/rsn9/rsn9_prog.c over
 *         prog_rail.c, power_page.c and the SUPPLY page), against the servo node(9x) rail
 *         controller (rsn9_rail.c) on the board model of rsn9_fake.h.
 *
 * The cases follow board 3's (test_prog_rail.c, test_prog_rail_off.c) with the
 * converter in the PD mini's place.
 *
 *
 * Under test: the session's view of the converter through port k's
 * switch; its OFF acting on port k only, and taken without a heartbeat or
 * a port; its ON refused in the order of the rules, the controller's
 * refusal (no port switches, a failed start-up test, a console test run)
 * last, with nothing switched and the reason kept; an ON from RAIL 0
 * starting the rail through every start-up test before port k comes on;
 * port k waiting for fresh in-band RAIL readings (2 or more over
 * PROG_RAIL_SETTLE_MS when the set point moved, one when it did not); a
 * converter that never reads the voltage refused at PROG_RAIL_WAIT_MS and
 * switched off when the session moved it; another voltage switching every
 * other port off until the session lets go, the same voltage leaving them
 * on; a voltage never raised under a powered port k, a lower one taken;
 * the set point clamped to 8400mV with REF at 063Fh; the panel's write
 * that would switch the session's port on refused; the panel's POWER OFF
 * and SUPPLY OFF held for a running write and standing after it; a lost
 * heartbeat and a trip not held; a trip while port k waits; ESC wire's
 * OPEN and CONNECT under the shared rules.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "link_pages_power.h"

#include "rsn9_prog_rig.h"

#define K     4          /* the session's port, S5 */
#define K_BIT 0x0010u

/* The session holds the port and writes when @p writing. */
static void hold(bool writing)
{
    rail_tell(true, writing);
}

/* With a load on port 1, F9b runs (rsn9_rail.h). */
static void load_port_1(void)
{
    g_f.ina[0].ma[0] = 10;
}

TEST_CASE(the_view_is_the_converter_through_the_ports_switch)
{
    supply_port_view_t v;

    rig_start(K);
    rail_view(&v);
    CHECK(v.online);
    CHECK(!v.asked_on);
    CHECK(!v.on);
    CHECK(v.off);
    CHECK(!v.latched);
    CHECK_EQ(v.set_mv, RAIL_MV);
    CHECK_EQ(v.set_ma, RSN9_CRIT_MA);   /* the port's critical limit */
    CHECK_EQ(v.vin_mv, 0u);             /* no headroom rule */
    CHECK_EQ(v.max_mv, RSN9_SET_MAX_MV);
    CHECK(panel_on(0x0003u));
    rail_view(&v);
    CHECK(!v.asked_on);                 /* S1 and S2 are not the session's */
    CHECK(!v.on);
    CHECK(v.off);
    hold(false);
    CHECK(rail_on(RAIL_MV));
    CHECK_EQ(ports_on(), 0x0003u | K_BIT);
    CHECK_EQ(ports_driven(), 0x0003u | K_BIT);
    rail_view(&v);
    CHECK(v.asked_on);
    CHECK(v.on);
    CHECK(!v.off);
    /* Without a port the session sees nothing on. */
    prog_rail_port(&g_rail, 9);
    rail_view(&v);
    CHECK(!v.asked_on);
    CHECK(!v.on);
    CHECK(v.off);
    rsn9_prog_view(NULL, NULL, NULL);   /* nothing for NULL */
}

TEST_CASE(an_off_cycles_port_k_only)
{
    supply_port_view_t v;

    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(false);
    CHECK(rail_on(RAIL_MV));
    CHECK(rail_set(false, 0u));
    CHECK(power_rail_driven(&g_pw));
    CHECK_EQ(ports_on(), 0x0003u);
    CHECK_EQ(ports_driven(), 0x0003u);  /* the enable drops at once */
    CHECK_EQ(ctl().state, RSN9_ST_RUN);
    rail_view(&v);
    CHECK(!v.asked_on);
    CHECK(v.off);
    CHECK_EQ(g_pw.want, 0x0003u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0003u | K_BIT);  /* claimed */
    /* An OFF is taken without a heartbeat and without a port. */
    CHECK(rail_on(RAIL_MV));
    g_rctx.power.beat_alive = false;
    CHECK(rail_set(false, 0u));
    CHECK_EQ(ports_driven(), 0x0003u);
    prog_rail_port(&g_rail, -1);
    CHECK(rail_set(false, 0u));
    CHECK(!rail_set(true, RAIL_MV));
    rsn9_prog_io_t o = io();
    CHECK(!rsn9_prog_set(NULL, &o, false, 0u, &g_rctx, 0u, NULL));
    CHECK(!rsn9_prog_set(&g_rail, NULL, false, 0u, &g_rctx, 0u, NULL));
    CHECK(!rsn9_prog_set(&g_rail, &o, false, 0u, NULL, 0u, NULL));
}

TEST_CASE(an_on_is_refused_in_the_order_of_the_rules)
{
    rsn9_reason_t why = RSN9_R_COUNT;
    rig_start(K);
    rsn9_prog_io_t o = io();
    prog_rail_port(&g_rail, -1);
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, &why), PROG_RAIL_PORT);
    CHECK_EQ(why, RSN9_R_NONE);
    prog_rail_port(&g_rail, K);
    g_rail.sticky = true;
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_OFF_STANDS);
    g_rail.sticky = false;
    g_sp.sticky = true;                 /* the SUPPLY page's held OFF */
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_OFF_STANDS);
    g_sp.sticky = false;
    g_pw.tripped = LINK_PW_TRIP_RAIL;
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_TRIPPED);
    g_pw.tripped = 0u;
    g_rctx.power.beat_alive = false;
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_UNSAFE);
    g_rctx.power.beat_alive = true;
    g_pw.chip_ok = false;
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_UNSAFE);
    g_pw.chip_ok = true;
    g_rctx.power.limits_held = false;
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_LIMITS);
    g_rctx.power.limits_held = true;
    g_rctx.power.throttle = K_BIT;
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_THROTTLE);
    g_rctx.power.throttle = 0x0001u;    /* another port's: not this rule */
    g_pw.bec = 0x0100u;
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_BEC);
    g_pw.bec = 0u;
    /* Last, the controller: no port switches on the board. */
    g_f.sw_fitted = false;
    o = io();
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, &why), PROG_RAIL_CONTROLLER);
    CHECK_EQ(why, RSN9_R_NO_SWITCHES);
    /* A refusal switches nothing and gives the reason. */
    CHECK(!rail_set_why(true, RAIL_MV, &why));
    CHECK_EQ(why, RSN9_R_NO_SWITCHES);
    CHECK(!power_rail_driven(&g_pw));
    CHECK_EQ(g_set_mv, RAIL_MV);
    rig_run(50u);
    CHECK_EQ(ctl().state, RSN9_ST_OFF);
    supply_port_view_t v;
    rail_view(&v);
    CHECK(v.latched);                   /* said before an ON is asked */
    g_f.sw_fitted = true;
    o = io();
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, &why), PROG_RAIL_OK);
    CHECK_EQ(why, RSN9_R_NONE);
    rail_view(&v);
    CHECK(!v.latched);
    /* A console test run under way. */
    CHECK(rsn9_rail_test(&g_c, RSN9_TEST_F7));
    o = io();
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, &why), PROG_RAIL_CONTROLLER);
    CHECK_EQ(why, RSN9_R_TEST_RUNNING);
    CHECK(!rail_set(true, RAIL_MV));
    CHECK_EQ(g_kept, RSN9_R_TEST_RUNNING);
    CHECK_EQ(rsn9_prog_judge(NULL, &o, &g_rctx, NULL), PROG_RAIL_PORT);
    CHECK_EQ(rsn9_prog_judge(&g_rail, NULL, &g_rctx, NULL), PROG_RAIL_PORT);
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, NULL, NULL), PROG_RAIL_PORT);
    o.sp = NULL;
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_PORT);
}

TEST_CASE(a_failed_start_up_test_refuses_every_later_on)
{
    rsn9_reason_t why = RSN9_R_NONE;
    rig_start(K);
    hold(false);
    g_f.q402_gd = true;                 /* the gate does not block: F7 fails */
    CHECK(rail_set(true, RAIL_MV));
    rig_run(1000u);
    CHECK_EQ(ctl().state, RSN9_ST_FAULT);
    CHECK(ctl().latched);
    CHECK_EQ(ports_driven(), 0u);
    CHECK_EQ(g_k_ons, 0u);
    CHECK(g_trips & LINK_PW_TRIP_RAIL); /* the page tripped: SAFE */
    CHECK(!g_rail.pending);
    CHECK(g_rail.sticky);               /* prog_rail_off() */
    /* The session lets go and comes back: the failure still refuses. */
    rail_tell(false, false);
    hold(false);
    /* The panel's RAIL 1 is refused as well (rsn9_power_refusal()), so
     * TRIPPED stands; with it cleared the controller's reason refuses. */
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, g_f.now), (uint8_t)LINK_NACK_BAD_VALUE);
    g_pw.tripped = 0u;
    CHECK(!rail_set_why(true, RAIL_MV, &why));
    CHECK_EQ(why, ctl().reason);
    CHECK(why != RSN9_R_NONE);
}

TEST_CASE(an_on_from_rail_0_starts_the_rail_with_every_start_up_test)
{
    rig_start(K);
    load_port_1();
    hold(false);
    CHECK(rail_set(true, 6000u));
    /* RAIL 1 with no port: the controller starts, port k waits. */
    CHECK(power_rail(&g_pw));
    CHECK_EQ(g_pw.want, 0u);
    CHECK(g_rail.pending);
    CHECK(g_rail.moved);
    CHECK_EQ(g_set_mv, 6000u);
    supply_port_view_t v;
    rail_view(&v);
    CHECK(v.asked_on);
    CHECK(!v.on);
    CHECK(!v.off);
    uint32_t run_at = 0u;
    uint32_t k_at = 0u;
    uint8_t seen = 0u;
    for (unsigned i = 0; i < PROG_RAIL_WAIT_MS && k_at == 0u; ++i) {
        rig_pass();
        const rsn9_status_t st = ctl();
        if (st.state == RSN9_ST_F7) {
            seen |= RSN9_TEST_F7;
        } else if (st.state == RSN9_ST_F8) {
            seen |= RSN9_TEST_F8;
        } else if (st.state == RSN9_ST_F9A) {
            seen |= RSN9_TEST_F9A;
        } else if (st.state == RSN9_ST_F9B) {
            seen |= RSN9_TEST_F9B;
        } else if (st.state == RSN9_ST_PORTS) {
            seen |= RSN9_TEST_PORTS;
        }
        if (st.state == RSN9_ST_RUN && run_at == 0u) {
            run_at = g_f.now;
        }
        if ((st.ports & K_BIT) != 0u) {
            k_at = g_f.now;
        }
        /* No port before the tests are through. */
        CHECK(st.ports == 0u || st.state == RSN9_ST_RUN);
    }
    CHECK_EQ(seen, RSN9_TEST_ALL);
    CHECK_EQ(ctl().tests_run, RSN9_TEST_ALL);
    CHECK(ctl().tested);
    CHECK(run_at != 0u);
    CHECK(k_at != 0u);
    /* Port k comes PROG_RAIL_SETTLE_MS or more after RUN at 6000mV. */
    CHECK(k_at - run_at >= PROG_RAIL_SETTLE_MS);
    CHECK_EQ(ctl().run_mv, 6000u);
    CHECK_EQ(ports_driven(), K_BIT);
    CHECK_EQ(g_kept, RSN9_R_NONE);
    rig_pass();
    rail_view(&v);
    CHECK(v.on);
}

TEST_CASE(port_k_waits_for_fresh_in_band_samples)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    hold(false);
    /* Moved to 7000mV: two or more readings in the band over 100ms. */
    CHECK(rail_set(true, 7000u));
    CHECK(g_rail.moved);
    unsigned in_band_ms = 0u;
    for (unsigned i = 0; i < 1000u && (ports_driven() & K_BIT) == 0u; ++i) {
        rig_pass();
        const rsn9_status_t st = ctl();
        if (st.state == RSN9_ST_RUN && st.run_mv == 7000u
            && st.rail_mv + PROG_RAIL_UNDER_MV >= 7000u
            && st.rail_mv <= 7000u + PROG_RAIL_OVER_MV) {
            ++in_band_ms;
        }
    }
    CHECK((ports_driven() & K_BIT) != 0u);
    CHECK(in_band_ms >= PROG_RAIL_SETTLE_MS);
    CHECK_EQ(ports_driven(), K_BIT);    /* S1 dropped for the voltage */
    /* Not moved: one fresh sample, and only a fresh one. */
    CHECK(rail_set(false, 0u));
    rig_run(5u);
    g_no_samples = true;
    CHECK(rail_set(true, 7000u));
    CHECK(!g_rail.moved);
    rig_run(PROG_RAIL_WAIT_MS - 10u);
    CHECK_EQ(ports_driven() & K_BIT, 0u);
    CHECK(g_rail.pending);
    g_no_samples = false;
    rig_pass();
    CHECK(!g_rail.pending);
    rig_pass();
    CHECK((ports_driven() & K_BIT) != 0u);
}

TEST_CASE(port_k_waits_for_run_when_the_panel_starts_the_rail)
{
    supply_port_view_t v;

    rig_start(K);
    rig_run(100u);              /* the BEC check reads every port once */
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, g_f.now), 0u);
    hold(false);
    /* The rail asked at the voltage already: one fresh sample, but only
     * one of the controller in RUN; its start tests run at 5.0V too. */
    CHECK(rail_set(true, RAIL_MV));
    CHECK(!g_rail.moved);
    bool seen_k = false;
    for (unsigned i = 0; i < 2000u && !seen_k; ++i) {
        rig_pass();
        if ((ports_on() & K_BIT) != 0u) {
            seen_k = true;
            CHECK_EQ(ctl().state, RSN9_ST_RUN);
            /* The page has it; the controller drives it once the BEC
             * check has read it in RUN, 20ms to 70ms after the start. */
            CHECK_EQ(ports_driven() & K_BIT, 0u);
            rail_view(&v);
            CHECK(v.asked_on);
            CHECK(!v.on);
            CHECK(!v.off);
        }
    }
    CHECK(seen_k);
    unsigned waited = 0u;
    while (waited < 100u && (ports_driven() & K_BIT) == 0u) {
        rig_pass();
        ++waited;
    }
    CHECK((ports_driven() & K_BIT) != 0u);
    CHECK(waited <= RSN9_BEC_SETTLE_MS + RSN9_BEC_MS);
    rail_view(&v);
    CHECK(v.on);
}

/* The ms from now until the page switches port k on, @p max at most. */
static unsigned until_k_in_page(unsigned max)
{
    for (unsigned i = 1u; i <= max; ++i) {
        rig_pass();
        if ((ports_on() & K_BIT) != 0u) {
            return i;
        }
    }
    return max + 1u;
}

TEST_CASE(a_moved_set_point_counts_from_its_second_sample)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    hold(false);
    rig_run(200u);
    /* 5100mV: the rail at 5000mV reads in the band at once, but the
     * first reading may be from before the move. */
    CHECK(rail_set(true, 5100u));
    CHECK(g_rail.moved);
    CHECK_EQ(until_k_in_page(500u), 2u + PROG_RAIL_SETTLE_MS);
}

TEST_CASE(a_gap_in_the_readings_starts_the_window_anew)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    hold(false);
    rig_run(200u);
    CHECK(rail_set(true, 5100u));
    rig_run(50u);
    CHECK(g_rail.in_band);
    g_no_samples = true;
    rig_run(PROG_RAIL_SAMPLE_GAP_MS - 1u);
    CHECK(g_rail.in_band);              /* under the gap: kept */
    rig_pass();
    CHECK(!g_rail.in_band);
    g_no_samples = false;
    CHECK_EQ(ports_on() & K_BIT, 0u);
    CHECK_EQ(until_k_in_page(500u), 1u + PROG_RAIL_SETTLE_MS);
}

TEST_CASE(a_converter_that_never_reads_the_voltage_is_refused_and_switched_off)
{
    rig_start(K);
    hold(false);
    g_rail_offset_mv = 400u;            /* RAIL reads 250mV over the band */
    CHECK(rail_set(true, 5000u));
    unsigned t = 0u;
    while (g_rail.pending && t < PROG_RAIL_WAIT_MS + 10u) {
        rig_pass();
        ++t;
    }
    CHECK(t >= PROG_RAIL_WAIT_MS - 1u);
    CHECK(t <= PROG_RAIL_WAIT_MS + 1u);
    CHECK_EQ(g_k_ons, 0u);
    CHECK(g_rail.sticky);
    CHECK(!power_rail_driven(&g_pw));   /* the session moved it: off */
    rig_pass();
    CHECK_EQ(ctl().state, RSN9_ST_OFF);
    CHECK(!rail_set(true, 5000u));      /* until the session lets go */
    rail_tell(false, false);
    hold(false);
    g_rail_offset_mv = 0u;
    CHECK(rail_on(5000u));
}

TEST_CASE(an_unmoved_rail_out_of_the_band_leaves_it_on)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    hold(false);
    g_rail_offset_mv = 400u;
    rig_run(10u);
    CHECK(rail_set(true, RAIL_MV));
    CHECK(!g_rail.moved);
    rig_run(PROG_RAIL_WAIT_MS + 5u);
    CHECK(!g_rail.pending);
    CHECK(g_rail.sticky);
    CHECK(power_rail_driven(&g_pw));    /* the panel's rail stays */
    CHECK_EQ(ports_driven(), 0x0001u);
}

TEST_CASE(an_off_ends_a_waiting_on)
{
    rig_start(K);
    hold(false);
    CHECK(rail_set(true, RAIL_MV));
    rig_run(20u);
    CHECK(rail_set(false, 0u));
    CHECK(!g_rail.pending);
    rig_run(2500u);
    CHECK_EQ(g_k_ons, 0u);
    CHECK(!g_rail.sticky);
    CHECK(rail_on(RAIL_MV));            /* the next ON is taken */
}

TEST_CASE(another_voltage_switches_the_other_ports_off)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(false);
    CHECK(rail_on(6000u));
    CHECK_EQ(ports_on(), K_BIT);
    CHECK_EQ(ports_driven(), K_BIT);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), K_BIT);
    CHECK_EQ(g_rail.dropped, 0x0003u);
    CHECK(g_rail.alone);
    CHECK_EQ(g_set_mv, 6000u);
    CHECK_EQ(ctl().run_mv, 6000u);
    /* For the session's duration a new bit is refused, RAIL 0 taken. */
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, K_BIT | 0x0001u, g_f.now),
             (uint8_t)LINK_NACK_BUSY);
    CHECK_EQ(ports_driven(), K_BIT);
    const uint16_t four[4] = { 0u, 0u, 0u, K_BIT | 0x0001u };
    CHECK_EQ(prog_rail_write(&g_rail, &g_pw, 0u, 4u, four, &g_rctx, g_f.now),
             (uint8_t)LINK_NACK_BUSY);
    drive();
    CHECK_EQ(ports_driven(), 0u);
    CHECK(!power_rail_driven(&g_pw));
    rig_pass();
    CHECK_EQ(ctl().state, RSN9_ST_OFF);
    /* The session lets go: the panel's write brings them back. */
    CHECK(rail_set(false, 0u));
    rail_tell(false, false);
    CHECK(!g_rail.alone);
    CHECK_EQ(g_rail.dropped, 0u);
    CHECK(panel_on(0x0003u));
}

TEST_CASE(the_same_voltage_leaves_the_other_ports_on)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(false);
    const unsigned t = rail_on_within(RAIL_MV, 100u);
    CHECK(t >= 1u && t <= 3u);          /* one fresh sample */
    CHECK_EQ(ports_driven(), 0x0003u | K_BIT);
    CHECK(!g_rail.alone);
    CHECK_EQ(g_rail.dropped, 0u);
    /* A cycle of port k only, the others on throughout. */
    CHECK(rail_set(false, 0u));
    CHECK_EQ(ports_driven(), 0x0003u);
    CHECK(rail_on(RAIL_MV));
    CHECK_EQ(ports_driven(), 0x0003u | K_BIT);
}

TEST_CASE(a_voltage_is_never_raised_under_port_k)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    hold(false);
    CHECK(rail_on(6000u));
    CHECK(!rail_set(true, 7000u));
    CHECK_EQ(g_set_mv, 6000u);
    rig_run(20u);
    CHECK_EQ(ctl().run_mv, 6000u);
    /* A lower one is taken with port k on. */
    CHECK(rail_set(true, 5000u));
    CHECK_EQ(g_set_mv, 5000u);
    CHECK((ports_driven() & K_BIT) != 0u);
    rig_run(50u);
    CHECK_EQ(ctl().run_mv, 5000u);
    CHECK((ports_driven() & K_BIT) != 0u);
    CHECK(rail_set(true, 5000u));       /* the same: nothing moves */
    CHECK_EQ(g_set_mv, 5000u);
    /* Lowered under port k with the panel's ports on: they go off first. */
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(false);
    CHECK(rail_on(RAIL_MV));
    CHECK_EQ(ports_driven(), 0x0003u | K_BIT);
    CHECK(!g_rail.alone);
    CHECK(rail_set(true, 4800u));
    CHECK_EQ(ports_driven(), K_BIT);
    CHECK_EQ(g_rail.dropped, 0x0003u);
    CHECK(g_rail.alone);
    CHECK_EQ(g_set_mv, 4800u);
}

TEST_CASE(the_set_point_is_clamped_with_ref_at_063f)
{
    CHECK_EQ(rsn9_prog_mv(0u), RSN9_SET_MIN_MV);
    CHECK_EQ(rsn9_prog_mv(799u), RSN9_SET_MIN_MV);
    CHECK_EQ(rsn9_prog_mv(800u), 800u);
    CHECK_EQ(rsn9_prog_mv(8400u), 8400u);
    CHECK_EQ(rsn9_prog_mv(8401u), RSN9_SET_MAX_MV);
    rig_start(K);
    hold(false);
    CHECK(rail_on(9000u));
    CHECK_EQ(g_set_mv, RSN9_SET_MAX_MV);
    CHECK_EQ(ctl().run_mv, RSN9_SET_MAX_MV);
    CHECK(ctl().rail_mv <= RSN9_SET_MAX_MV + PROG_RAIL_OVER_MV);
    const uint16_t ref = (uint16_t)(g_c.img[0] | (g_c.img[1] << 8));
    CHECK_EQ(ref, 0x063Fu);
}

TEST_CASE(an_on_from_rail_0_leaves_the_other_ports_off)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, g_f.now), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0003u);  /* RAIL 0 keeps them */
    rig_pass();
    CHECK(rail_on(RAIL_MV));
    CHECK_EQ(ports_driven(), K_BIT);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), K_BIT);
    CHECK_EQ(g_rail.dropped, 0x0003u);
}

TEST_CASE(the_panel_cannot_switch_the_sessions_port_on)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(false);
    /* Bit k of a panel write is the session's: kept, never switched on. */
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0003u | K_BIT, g_f.now), 0u);
    rig_pass();
    CHECK_EQ(ports_driven(), 0x0003u);
    CHECK_EQ(prog_rail_claim(&g_rail), K_BIT);
    CHECK(rail_on(RAIL_MV));
    CHECK(rail_set(false, 0u));         /* the cycle's off time */
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0003u | K_BIT, g_f.now), 0u);
    rig_pass();
    CHECK_EQ(ports_driven(), 0x0003u);
    CHECK(!g_rail.sticky);
}

/* The panel's OFF of port k while the session writes: held for the write,
 * then off, and the session's ON refused until it lets go. */
static void off_waits_for_the_write(bool supply_off)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(true);
    CHECK(rail_on(RAIL_MV));
    if (supply_off) {
        g_sp.sticky = true;             /* the panel's SUPPLY OFF, held */
        rail_tell(true, true);
    } else {
        CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0003u, g_f.now), 0u);
    }
    CHECK(g_rail.sticky);
    rig_run(5u);
    CHECK_EQ(ports_driven(), 0x0003u | K_BIT);    /* held for the write */
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0003u);
    CHECK(!rail_set(true, RAIL_MV));
    g_prog_wr = false;                  /* the write ends */
    rig_pass();
    CHECK_EQ(ports_driven(), 0x0003u);
    CHECK(!rail_set(true, RAIL_MV));
    g_sp.sticky = false;
    rail_tell(false, false);            /* the session lets go */
    hold(false);
    CHECK(rail_on(RAIL_MV));
}

TEST_CASE(the_panels_power_off_waits_for_a_write)
{
    off_waits_for_the_write(false);
}

TEST_CASE(the_panels_supply_off_waits_for_a_write)
{
    off_waits_for_the_write(true);
}

TEST_CASE(a_panels_rail_0_during_a_write_keeps_the_converter_until_it_ends)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(true);
    CHECK(rail_on(RAIL_MV));
    /* The panel's RAIL 0 as power_page_wr() applies it, ctl_off() included. */
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, g_f.now), 0u);
    CHECK_EQ(pw_reg(LINK_PW_RAIL), 0u);
    CHECK(g_rail.sticky);
    rig_run(50u);
    CHECK_EQ(ctl().state, RSN9_ST_RUN);         /* the write keeps it */
    CHECK_EQ(ports_driven(), K_BIT);            /* the others off at once */
    CHECK(ctl().rail_mv + PROG_RAIL_UNDER_MV >= RAIL_MV);
    g_prog_wr = false;                          /* the write ends */
    rig_pass();
    CHECK_EQ(ports_driven(), 0u);
    CHECK(!power_rail_driven(&g_pw));
    rig_pass();
    CHECK_EQ(ctl().state, RSN9_ST_OFF);
    CHECK(!rail_set(true, RAIL_MV));
}

TEST_CASE(a_panels_rail_0_during_a_write_ends_at_10000ms)
{
    rig_start(K);
    hold(true);
    CHECK(rail_on(RAIL_MV));
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, g_f.now), 0u);
    rig_run(SUPPLY_PAGE_WRITE_WAIT_MS - 2u);
    CHECK_EQ(ctl().state, RSN9_ST_RUN);
    CHECK_EQ(ports_driven(), K_BIT);
    rig_run(3u);
    CHECK_EQ(ports_driven(), 0u);
    rig_pass();
    CHECK_EQ(ctl().state, RSN9_ST_OFF);
}

TEST_CASE(a_held_off_ends_at_10000ms)
{
    rig_start(K);
    hold(true);
    CHECK(rail_on(RAIL_MV));
    g_sp.sticky = true;
    rail_tell(true, true);
    rig_run(SUPPLY_PAGE_WRITE_WAIT_MS - 2u);
    CHECK((ports_driven() & K_BIT) != 0u);
    rig_run(3u);
    CHECK_EQ(ports_driven() & K_BIT, 0u);
}

TEST_CASE(an_off_without_a_write_is_at_once)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(false);
    CHECK(rail_on(RAIL_MV));
    g_sp.sticky = true;
    rail_tell(true, false);
    CHECK_EQ(ports_driven(), 0x0003u);
    CHECK(!rail_set(true, RAIL_MV));
    /* RAIL 0 likewise, for every port. */
    g_sp.sticky = false;
    rail_tell(false, false);
    hold(false);
    CHECK(rail_on(RAIL_MV));
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, g_f.now), 0u);
    CHECK_EQ(ports_driven(), 0u);
    CHECK(g_rail.sticky);
    CHECK(!rail_set(true, RAIL_MV));
}

TEST_CASE(a_lost_heartbeat_is_not_held)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(true);
    CHECK(rail_on(RAIL_MV));
    CHECK(rig_off());                   /* rsn_off() */
    CHECK_EQ(ports_driven(), 0u);
    rig_pass();
    CHECK_EQ(ctl().state, RSN9_ST_OFF);
    CHECK(!rail_set(true, RAIL_MV));
    rail_tell(false, false);
    hold(false);
    CHECK(rail_on(RAIL_MV));
}

TEST_CASE(a_trip_latches_until_the_panels_rail_1)
{
    rig_start(K);
    hold(false);
    CHECK(rail_on(RAIL_MV));
    g_f.crit_line_low = true;           /* an INA3221 critical alert */
    rig_run(3u);
    CHECK(g_trips & LINK_PW_TRIP_CRIT_N);
    CHECK_EQ(ports_driven(), 0u);
    CHECK(g_rail.sticky);
    g_f.crit_line_low = false;
    rail_tell(false, false);
    hold(false);
    rsn9_prog_io_t o = io();
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_TRIPPED);
    supply_port_view_t v;
    rail_view(&v);
    CHECK(v.latched);
    CHECK(!rail_set(true, RAIL_MV));
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, g_f.now), 0u);
    CHECK(rail_on(RAIL_MV));
}

TEST_CASE(a_trip_while_port_k_waits_ends_the_wait)
{
    rig_start(K);
    hold(false);
    CHECK(rail_set(true, RAIL_MV));
    rig_run(5u);
    CHECK(g_rail.pending);
    g_f.crit_line_low = true;
    rig_run(PROG_RAIL_WAIT_MS);
    CHECK(!g_rail.pending);
    CHECK_EQ(g_k_ons, 0u);
    CHECK_EQ(ports_driven(), 0u);
}

TEST_CASE(a_lost_heartbeat_ends_the_wait)
{
    rig_start(K);
    hold(false);
    CHECK(rail_set(true, RAIL_MV));
    rig_run(5u);
    g_rctx.power.beat_alive = false;    /* judged alone, no rsn_off() yet */
    rig_pass();
    CHECK(!g_rail.pending);
    g_rctx.power.beat_alive = true;
    rig_run(PROG_RAIL_WAIT_MS);
    CHECK_EQ(g_k_ons, 0u);
}

TEST_CASE(a_flash_window_drops_port_k_and_the_rail_comes_back)
{
    supply_port_view_t v;

    rig_start(K);
    hold(false);
    CHECK(rail_on(RAIL_MV));
    g_f.cut = true;                     /* RAIL_EN held low by the firmware */
    rig_run(RSN9_CHECK_MS + 5u);
    rail_view(&v);
    CHECK(!v.on);
    CHECK_EQ(ports_driven(), 0u);
    CHECK_EQ(ctl().state, RSN9_ST_HOLD);
    g_f.cut = false;
    rig_run(400u);
    CHECK_EQ(ctl().state, RSN9_ST_RUN);
    CHECK_EQ(ports_driven(), K_BIT);
    rail_view(&v);
    CHECK(v.on);
}

TEST_CASE(connect_and_esc_wire_open_follow_the_shared_rules)
{
    rig_start(K);
    /* One session at a time. */
    const int k_of[2] = { K, 1 };
    CHECK_EQ(prog_rail_connect_mask(&g_pw, k_of, 2u, 0u, &g_rctx), 0u);
    CHECK_EQ(prog_rail_connect_mask(&g_pw, k_of, 2u, 0x01u, &g_rctx), 0x03u);
    /* A BEC found refuses CONNECT and ESC wire's OPEN. */
    g_pw.bec = 0x0002u;
    CHECK_EQ(prog_rail_connect_mask(&g_pw, k_of, 2u, 0u, &g_rctx), 0x03u);
    CHECK(!prog_rail_open_ok(&g_pw, K, 0u, &g_rctx));
    g_pw.bec = 0u;
    CHECK(prog_rail_open_ok(&g_pw, K, 0u, &g_rctx));
    CHECK(!prog_rail_open_ok(&g_pw, K, 0x01u, &g_rctx));
    CHECK(!prog_rail_open_ok(&g_pw, PROG_RAIL_NO_PORT, 0u, &g_rctx));
    /* With the switches other active channels stay. */
    g_rctx.active = 0x01FFu;
    CHECK(prog_rail_open_ok(&g_pw, K, 0u, &g_rctx));
}

TEST_CASE(tell_without_a_context_leaves_the_wait)
{
    rig_start(K);
    hold(false);
    CHECK(rail_set(true, RAIL_MV));
    rsn9_prog_io_t o = io();
    rsn9_prog_tell(&g_rail, &o, true, false, NULL, g_f.now);
    CHECK(g_rail.pending);
    rsn9_prog_tell(NULL, &o, true, false, &g_rctx, g_f.now);
    rsn9_prog_tell(&g_rail, NULL, true, false, &g_rctx, g_f.now);
    o.set_mv = NULL;
    rsn9_prog_tell(&g_rail, &o, true, false, &g_rctx, g_f.now);
    CHECK(g_rail.pending);
}

TEST_CASE(a_source_on_a_disabled_port_refuses_connect_and_on_and_never_closes)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    rig_run(RSN9_BEC_MS);
    CHECK_EQ(pw_reg(LINK_PW_BEC), 0u);
    /* An ESC's BEC on S5, its switch off: 9V on the port's side. */
    g_f.port_force[K] = 9000.0;
    g_f.port_ever[K] = false;           /* the start's port check toggled it */
    rig_run(RSN9_BEC_MS + 1u);
    CHECK_EQ(pw_reg(LINK_PW_BEC), K_BIT);
    CHECK_EQ(ctl().state, RSN9_ST_RUN);
    /* CONNECT and ESC wire's OPEN refused. */
    const int k_of[1] = { K };
    CHECK_EQ(prog_rail_connect_mask(&g_pw, k_of, 1u, 0u, &g_rctx), 0x01u);
    CHECK(!prog_rail_open_ok(&g_pw, K, 0u, &g_rctx));
    /* The session's ON refused, nothing switched. */
    hold(false);
    rsn9_prog_io_t o = io();
    CHECK_EQ(rsn9_prog_judge(&g_rail, &o, &g_rctx, NULL), PROG_RAIL_BEC);
    CHECK(!rail_set(true, RAIL_MV));
    rail_tell(false, false);
    /* The panel's own ON of the port refused. */
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0001u | K_BIT, g_f.now),
             (uint8_t)LINK_NACK_BAD_VALUE);
    /* The controller does not close it, asked directly. */
    rsn9_rail_port_enable(&g_c, (uint8_t)K, true);
    rig_run(500u);
    CHECK(!g_f.port_ever[K]);
    CHECK_EQ(ports_driven(), 0x0001u);
    CHECK(ctl().rail_mv <= RAIL_MV + PROG_RAIL_OVER_MV);
    /* The source gone: the bit clears at the next read, the port may come. */
    rsn9_rail_port_enable(&g_c, (uint8_t)K, false);
    g_f.port_force[K] = 0.0;
    rig_run(RSN9_BEC_MS + 5u);
    CHECK_EQ(pw_reg(LINK_PW_BEC), 0u);
    hold(false);
    CHECK(rail_on(RAIL_MV));
    rig_pass();
    CHECK(g_f.port_ever[K]);
}

TEST_CASE(the_bec_check_sets_at_500mv_not_490mv_and_skips_ports_on)
{
    rig_start(K);
    g_f.port_force[2] = 490.0;
    rig_run(RSN9_BEC_MS + 1u);
    CHECK_EQ(ctl().bec, 0u);
    g_f.port_force[2] = 508.0;          /* the next 8mV step over 500mV */
    rig_run(RSN9_BEC_MS + 1u);
    CHECK_EQ(ctl().bec, 0x0004u);
    /* A port on reads the rail: not read, its bit kept clear. */
    g_f.port_force[2] = 0.0;
    rig_run(RSN9_BEC_MS + 1u);
    CHECK(panel_on(0x0001u));
    rig_run(3u * RSN9_BEC_MS);
    CHECK_EQ(ctl().bec, 0u);
    /* Switched off, the port is read only after its discharge. */
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0u, g_f.now), 0u);
    g_f.port_tau_ms = 30.0;             /* a slow fall: still over 0.5V */
    rig_run(RSN9_BEC_SETTLE_MS - 2u);
    CHECK_EQ(ctl().bec, 0u);
}

TEST_CASE(a_port_the_check_found_no_switch_on_is_refused_with_a_reason)
{
    rsn9_reason_t why = RSN9_R_NONE;
    rig_start(K);
    g_f.sw_present[K] = false;          /* S5's switch missing */
    CHECK(panel_on(0x0001u));
    CHECK(ctl().ports_checked);
    CHECK_EQ(ctl().ports_found, 0x01FFu & ~K_BIT);
    CHECK_EQ(pw_reg(LINK_PW_FITTED), 0x01FFu & ~K_BIT);
    CHECK_EQ(g_pw.fitted, 0x01FFu & ~K_BIT);
    /* The session's ON: refused before anything waits, REASON says why. */
    hold(false);
    CHECK(!rail_set_why(true, RAIL_MV, &why));
    CHECK_EQ(why, RSN9_R_PORT_MISSING);
    CHECK_EQ(g_kept, RSN9_R_PORT_MISSING);
    CHECK(!g_rail.pending);
    CHECK_EQ(pw_reg(LINK_PW_REASON), (unsigned)RSN9_R_PORT_MISSING);
    rail_tell(false, false);
    /* The panel's own ON of the port as well. */
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0001u | K_BIT, g_f.now),
             (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(g_pw.want, 0x0001u);
    CHECK_EQ(g_kept, RSN9_R_PORT_MISSING);
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_PORT_MISSING), "PORT NOT FOUND");
    CHECK_EQ((unsigned)RSN9_R_PORT_MISSING, 24u);   /* REASON 24 */
    /* Another port is taken. */
    prog_rail_port(&g_rail, 2);
    hold(false);
    CHECK(rail_on(RAIL_MV));
}

/* Port k on for a session at @p mv, then the session's own OFF of it,
 * its target's capacitance falling with τ @p tau_ms. */
static void own_off(uint16_t mv, double tau_ms)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    hold(false);
    CHECK(rail_on(mv));
    rig_run(20u);
    g_f.port_tau_ms = tau_ms;
    CHECK(rail_set(false, 0u));
    g_f.port_ever[K] = false;
    g_kept = RSN9_R_NONE;
}

/* The session's ON @p after ms after its OFF, and the passes to 4000ms
 * after the OFF: true when the switch closed. */
static bool on_after(unsigned after, uint16_t mv)
{
    rig_run(after);
    if (!rail_set(true, mv)) {
        return false;
    }
    rig_run(4000u - after);
    return g_f.port_ever[K];
}

TEST_CASE(a_flat_source_after_the_off_is_never_switched_onto)
{
    /* 5V from the target after a 7.4V session: no reading falls. */
    own_off(7400u, 1.0);
    g_f.port_force[K] = 5000.0;
    CHECK(!on_after(250u, 7400u));
    CHECK(!g_rail.pending);
    CHECK_EQ(g_kept, RSN9_R_PORT_LIVE);
    CHECK_EQ(pw_reg(LINK_PW_REASON), (unsigned)RSN9_R_PORT_LIVE);
    CHECK_EQ(pw_reg(LINK_PW_BEC), K_BIT);
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_PORT_LIVE), "PORT STILL LIVE");
    supply_port_view_t v;
    rail_view(&v);
    CHECK(v.latched);
    /* The next ON as well; the panel's after the session lets go too. */
    CHECK(!rail_set(true, 7400u));
    rail_tell(false, false);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, (uint16_t)(g_pw.want | K_BIT),
                      g_f.now), (unsigned)LINK_NACK_BAD_VALUE);
    rig_run(500u);
    CHECK(!g_f.port_ever[K]);
}

TEST_CASE(a_source_equal_to_the_charge_is_never_switched_onto)
{
    own_off(7400u, 1.0);
    g_f.port_force[K] = 7400.0;
    CHECK(!on_after(250u, 7400u));
    CHECK_EQ(g_kept, RSN9_R_PORT_LIVE);
}

TEST_CASE(a_source_plugged_in_during_the_off_is_never_switched_onto)
{
    own_off(7400u, 400.0);              /* the charge falls */
    rig_run(100u);
    g_f.port_force[K] = 5000.0;         /* the battery, mid-fall */
    CHECK(!on_after(150u, 7400u));
    CHECK_EQ(g_kept, RSN9_R_PORT_LIVE);
}

TEST_CASE(a_charge_falling_in_200ms_lets_the_on_through)
{
    own_off(7400u, 70.0);               /* 7.4V to 0.5V in 190ms */
    rig_run(50u);
    const unsigned t = rail_on_within(7400u, 3000u);
    CHECK(t >= 140u);                   /* not before the reading */
    CHECK(t < 400u);
    CHECK_EQ(g_kept, RSN9_R_NONE);
    CHECK_EQ(pw_reg(LINK_PW_BEC), 0u);
}

TEST_CASE(a_charge_slower_than_3000ms_refuses_the_on_with_a_reason)
{
    own_off(5000u, 60000.0);
    CHECK(rail_set(true, 5000u));       /* the ON waits */
    CHECK(g_rail.pending);
    rig_run(RSN9_GLUE_DISCHARGE_MS - 20u);
    CHECK(g_rail.pending);
    CHECK(!g_f.port_ever[K]);
    rig_run(40u);
    CHECK(!g_rail.pending);
    CHECK_EQ(g_kept, RSN9_R_PORT_LIVE);
    CHECK_EQ(g_pw.want & K_BIT, 0u);
    /* The charge falls at last: nothing switches it on for the session. */
    g_f.port_v[K] = 0.0;
    g_f.port_tau_ms = 1.0;
    rig_run(500u);
    CHECK(!g_f.port_ever[K]);
}

TEST_CASE(the_panels_on_right_after_the_release_finds_the_source)
{
    own_off(7400u, 1.0);
    g_f.port_force[K] = 5000.0;
    rail_tell(false, false);            /* the session lets go at once */
    /* The panel's ON before any reading since the OFF: taken, but the
     * switch waits for a reading, which finds the source. */
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, (uint16_t)(g_pw.want | K_BIT),
                      g_f.now), 0u);
    rig_run(500u);
    CHECK(!g_f.port_ever[K]);
    CHECK_EQ(pw_reg(LINK_PW_BEC), K_BIT);
    /* Asked anew, it is refused. */
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, (uint16_t)(g_pw.want & ~K_BIT),
                      g_f.now), 0u);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, (uint16_t)(g_pw.want | K_BIT),
                      g_f.now), (unsigned)LINK_NACK_BAD_VALUE);
    rig_run(500u);
    CHECK(!g_f.port_ever[K]);
}

TEST_CASE(the_connect_mask_every_pass_keeps_a_refused_rail_1s_reason)
{
    rig_start(8);
    g_f.sw_present[8] = false;
    CHECK(panel_on(0x0001u));           /* the port check: S9 unfound */
    CHECK_EQ(g_pw.fitted, 0x00FFu);
    g_n.kept = RSN9_R_GATE_BLOCK;       /* a refused RAIL 1's reason */
    rig_run(200u);                      /* the mask over S9, each pass */
    CHECK_EQ(g_kept, RSN9_R_GATE_BLOCK);
    CHECK_EQ(pw_reg(LINK_PW_REASON), (unsigned)RSN9_R_GATE_BLOCK);
}

TEST_CASE(a_session_on_an_unfound_port_cannot_start_and_does_not_block_the_panel)
{
    rig_start(8);
    g_f.sw_present[8] = false;
    /* The panel's RAIL 1 starts the rail; a session on S9 connects before
     * the port check and asks ON at the rail's voltage; the port check
     * finds no switch on S9 and the wait ends refused. */
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, g_f.now), 0u);
    rig_run(5u);
    hold(false);
    CHECK(rail_set(true, RAIL_MV));
    CHECK(!g_rail.alone);
    rig_run(1500u);
    CHECK(!g_rail.pending);
    CHECK_EQ(g_pw.fitted, 0x00FFu);
    CHECK_EQ(g_kept, RSN9_R_PORT_MISSING);
    CHECK_EQ(prog_rail_claim(&g_rail), 0x0100u);
    /* The panel's writes as it reads PORT_WANT back, claim included. */
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0100u);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0103u, g_f.now), 0u);
    rig_run(5u);
    CHECK_EQ(ports_driven(), 0x0003u);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0101u, g_f.now), 0u);
    rig_run(2u);
    CHECK_EQ(ports_driven(), 0x0001u);
    rail_tell(false, false);
    /* From here no session reaches S9: CONNECT and OPEN refused. */
    const int k_of[2] = { 8, 1 };
    g_n.kept = RSN9_R_NONE;
    CHECK_EQ(rsn9_glue_refused(&g_n, 0u, k_of, 2u, 0u), 0x01u);
    CHECK_EQ(g_kept, RSN9_R_NONE);      /* a mask, every pass */
    CHECK(!rsn9_glue_esc_open_ok(&g_n, 0u, 8, 0u));
    CHECK_EQ(g_kept, RSN9_R_PORT_MISSING);
    CHECK(rsn9_glue_esc_open_ok(&g_n, 0u, 1, 0u));
}

int main(void)
{
    RUN(the_view_is_the_converter_through_the_ports_switch);
    RUN(an_off_cycles_port_k_only);
    RUN(an_on_is_refused_in_the_order_of_the_rules);
    RUN(a_failed_start_up_test_refuses_every_later_on);
    RUN(an_on_from_rail_0_starts_the_rail_with_every_start_up_test);
    RUN(port_k_waits_for_fresh_in_band_samples);
    RUN(port_k_waits_for_run_when_the_panel_starts_the_rail);
    RUN(a_moved_set_point_counts_from_its_second_sample);
    RUN(a_gap_in_the_readings_starts_the_window_anew);
    RUN(a_converter_that_never_reads_the_voltage_is_refused_and_switched_off);
    RUN(an_unmoved_rail_out_of_the_band_leaves_it_on);
    RUN(an_off_ends_a_waiting_on);
    RUN(another_voltage_switches_the_other_ports_off);
    RUN(the_same_voltage_leaves_the_other_ports_on);
    RUN(a_voltage_is_never_raised_under_port_k);
    RUN(the_set_point_is_clamped_with_ref_at_063f);
    RUN(an_on_from_rail_0_leaves_the_other_ports_off);
    RUN(the_panel_cannot_switch_the_sessions_port_on);
    RUN(the_panels_power_off_waits_for_a_write);
    RUN(the_panels_supply_off_waits_for_a_write);
    RUN(a_panels_rail_0_during_a_write_keeps_the_converter_until_it_ends);
    RUN(a_panels_rail_0_during_a_write_ends_at_10000ms);
    RUN(a_held_off_ends_at_10000ms);
    RUN(an_off_without_a_write_is_at_once);
    RUN(a_lost_heartbeat_is_not_held);
    RUN(a_trip_latches_until_the_panels_rail_1);
    RUN(a_trip_while_port_k_waits_ends_the_wait);
    RUN(a_lost_heartbeat_ends_the_wait);
    RUN(a_flash_window_drops_port_k_and_the_rail_comes_back);
    RUN(connect_and_esc_wire_open_follow_the_shared_rules);
    RUN(tell_without_a_context_leaves_the_wait);
    RUN(a_source_on_a_disabled_port_refuses_connect_and_on_and_never_closes);
    RUN(the_bec_check_sets_at_500mv_not_490mv_and_skips_ports_on);
    RUN(a_port_the_check_found_no_switch_on_is_refused_with_a_reason);
    RUN(a_flat_source_after_the_off_is_never_switched_onto);
    RUN(a_source_equal_to_the_charge_is_never_switched_onto);
    RUN(a_source_plugged_in_during_the_off_is_never_switched_onto);
    RUN(a_charge_falling_in_200ms_lets_the_on_through);
    RUN(a_charge_slower_than_3000ms_refuses_the_on_with_a_reason);
    RUN(the_panels_on_right_after_the_release_finds_the_source);
    RUN(the_connect_mask_every_pass_keeps_a_refused_rail_1s_reason);
    RUN(a_session_on_an_unfound_port_cannot_start_and_does_not_block_the_panel);
    return test_summary("rsn9_prog");
}
