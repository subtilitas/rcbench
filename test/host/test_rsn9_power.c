/**
 * @file
 * @brief Board 4's POWER registers beside the servo node(9x) rail controller
 *         (shared/rsn9/rsn9_power.c): registers 6 to 12, FITTED, the refusal of
 *         RAIL 1, the trip and the F8 heartbeat pause request.
 *
 * The failures this is about: a controller failure that does not trip the
 * page (the bench would stay armed with its rail gone), a trip from a
 * console test run or from a request off, RAIL 1 taken on a board without
 * port switches, a pause request over 500ms, a sequence that does not
 * change between two requests, and a flash window inside a gate test.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "link_msg.h"
#include "link_pages_power.h"
#include "rsn9_power.h"

/** @brief Register @p reg of the page in the out array of rsn9_power_regs(). */
#define AT(reg) ((unsigned)(reg) - (unsigned)LINK_PW_COUNT)

/** A report of a running rail with every switch found. */
static rsn9_status_t running(void)
{
    rsn9_status_t s;
    memset(&s, 0, sizeof s);
    s.state = RSN9_ST_RUN;
    s.vin_mv = 16800u;
    s.rail_mv = 6010u;
    s.sw_fitted = true;
    s.ports_checked = true;
    s.ports_found = 0x1FFu;
    s.tested = true;
    s.crit_port = 0xFFu;
    return s;
}

TEST_CASE(registers_six_to_twelve_carry_the_report)
{
    rsn9_status_t s = running();
    s.ports_found = 0x1F7u;
    s.sw_mismatch = true;
    uint16_t r[RSN9_POWER_EXTRA];
    rsn9_power_regs(&s, 6000u, RSN9_R_NONE, 0x212Cu, r);
    CHECK_EQ(r[AT(LINK_PW_RAIL_MV)], 6000u);
    CHECK_EQ(r[AT(LINK_PW_STATE)], (unsigned)RSN9_ST_RUN);
    CHECK_EQ(r[AT(LINK_PW_REASON)], 0u);
    CHECK_EQ(r[AT(LINK_PW_VIN_MV)], 16800u);
    CHECK_EQ(r[AT(LINK_PW_RAIL_V_MV)], 6010u);
    CHECK_EQ(r[AT(LINK_PW_HB_PAUSE)], 0x212Cu);
    CHECK_EQ(r[AT(LINK_PW_CHECK)], 0x1F7u | LINK_PW_CK_CHECKED
                                       | LINK_PW_CK_MISMATCH | LINK_PW_CK_TESTED);
}

TEST_CASE(reason_is_the_controller_s_else_the_one_kept)
{
    rsn9_status_t s = running();
    uint16_t r[RSN9_POWER_EXTRA];
    rsn9_power_regs(&s, 5000u, RSN9_R_CRIT, 0u, r);
    CHECK_EQ(r[AT(LINK_PW_REASON)], (unsigned)RSN9_R_CRIT);
    s.reason = RSN9_R_VIN_LOW;
    rsn9_power_regs(&s, 5000u, RSN9_R_CRIT, 0u, r);
    CHECK_EQ(r[AT(LINK_PW_REASON)], (unsigned)RSN9_R_VIN_LOW);
}

TEST_CASE(check_is_zero_before_the_port_check)
{
    rsn9_status_t s = running();
    s.ports_checked = false;
    s.tested = false;
    uint16_t r[RSN9_POWER_EXTRA];
    rsn9_power_regs(&s, 5000u, RSN9_R_NONE, 0u, r);
    CHECK_EQ(r[AT(LINK_PW_CHECK)], 0u);
}

TEST_CASE(fitted_is_the_check_s_once_it_has_run)
{
    rsn9_status_t s = running();
    s.ports_found = 0x0F0u;
    CHECK_EQ(rsn9_power_fitted(&s), 0x0F0u);
    s.ports_checked = false;
    CHECK_EQ(rsn9_power_fitted(&s), LINK_PW_PORT_ALL);
    s.sw_fitted = false;
    CHECK_EQ(rsn9_power_fitted(&s), 0u);
}

TEST_CASE(rail_1_is_refused_without_switches_and_while_latched)
{
    rsn9_status_t s = running();
    CHECK_EQ(rsn9_power_refusal(&s), RSN9_R_NONE);
    s.sw_fitted = false;
    CHECK_EQ(rsn9_power_refusal(&s), RSN9_R_NO_SWITCHES);
    s = running();
    s.ports_found = 0u;
    CHECK_EQ(rsn9_power_refusal(&s), RSN9_R_NO_SWITCHES);
    s = running();
    s.state = RSN9_ST_FAULT;
    s.reason = RSN9_R_F7_GATE;
    s.latched = true;
    CHECK_EQ(rsn9_power_refusal(&s), RSN9_R_F7_GATE);
    /* A failure that is not latched needs RAIL 0 first, then RAIL 1 is
     * taken: refused while the controller still reads FAULT. */
    s.latched = false;
    CHECK_EQ(rsn9_power_refusal(&s), RSN9_R_F7_GATE);
    s.state = RSN9_ST_OFF;
    s.reason = RSN9_R_NONE;
    CHECK_EQ(rsn9_power_refusal(&s), RSN9_R_NONE);
}

TEST_CASE(a_fault_entered_while_requested_trips)
{
    rsn9_status_t s = running();
    s.state = RSN9_ST_FAULT;
    s.reason = RSN9_R_VIN_LOW;
    CHECK_EQ(rsn9_power_trip(RSN9_ST_RUN, &s, true), LINK_PW_TRIP_RAIL);
    s.reason = RSN9_R_CRIT;
    s.crit_port = 4u;
    CHECK_EQ(rsn9_power_trip(RSN9_ST_RAMP, &s, true),
             LINK_PW_TRIP_RAIL | LINK_PW_TRIP_CRIT_N | LINK_PW_TRIP_CF(4));
    s.crit_port = 0xFFu;
    CHECK_EQ(rsn9_power_trip(RSN9_ST_RUN, &s, true),
             LINK_PW_TRIP_RAIL | LINK_PW_TRIP_CRIT_N);
}

TEST_CASE(no_trip_without_a_new_fault_or_a_request)
{
    rsn9_status_t s = running();
    CHECK_EQ(rsn9_power_trip(RSN9_ST_RAMP, &s, true), 0u);
    s.state = RSN9_ST_HOLD;
    CHECK_EQ(rsn9_power_trip(RSN9_ST_RUN, &s, true), 0u);
    s.state = RSN9_ST_FAULT;
    s.reason = RSN9_R_F7_GATE;
    CHECK_EQ(rsn9_power_trip(RSN9_ST_FAULT, &s, true), 0u);
    CHECK_EQ(rsn9_power_trip(RSN9_ST_F7, &s, false), 0u);
    s.test_only = true;
    CHECK_EQ(rsn9_power_trip(RSN9_ST_F7, &s, true), 0u);
}

TEST_CASE(the_pause_request_counts_and_is_capped)
{
    CHECK_EQ(rsn9_power_pause_reg(1u, 300u), 0x112Cu);
    CHECK_EQ(LINK_PW_PAUSE_SEQ(rsn9_power_pause_reg(2u, 300u)), 2u);
    CHECK_EQ(LINK_PW_PAUSE_MS(rsn9_power_pause_reg(2u, 300u)), 300u);
    CHECK_EQ(LINK_PW_PAUSE_MS(rsn9_power_pause_reg(3u, 4000u)), 500u);
    CHECK_EQ(LINK_PW_PAUSE_SEQ(rsn9_power_pause_reg(17u, 300u)), 1u);
}

TEST_CASE(rail_mv_takes_0v80_to_8v40)
{
    CHECK(!rsn9_power_mv_ok(799u));
    CHECK(rsn9_power_mv_ok(800u));
    CHECK(rsn9_power_mv_ok(5000u));
    CHECK(rsn9_power_mv_ok(8400u));
    CHECK(!rsn9_power_mv_ok(8401u));
    CHECK(!rsn9_power_mv_ok(0u));
}

TEST_CASE(no_flash_window_inside_a_start_or_hold)
{
    static const rsn9_state_t k_busy[] = {
        RSN9_ST_ACK, RSN9_ST_RAMP, RSN9_ST_F7, RSN9_ST_F8, RSN9_ST_F9A,
        RSN9_ST_F9B, RSN9_ST_PORTS, RSN9_ST_HOLD,
    };
    for (unsigned i = 0; i < sizeof k_busy / sizeof k_busy[0]; ++i)
        CHECK(rsn9_power_busy(k_busy[i]));
    CHECK(!rsn9_power_busy(RSN9_ST_OFF));
    CHECK(!rsn9_power_busy(RSN9_ST_RUN));
    CHECK(!rsn9_power_busy(RSN9_ST_FAULT));
}

TEST_CASE(only_f8_pauses_the_heartbeat_itself)
{
    CHECK(rsn9_power_own_pause(RSN9_ST_F8));
    CHECK(!rsn9_power_own_pause(RSN9_ST_F7));
    CHECK(!rsn9_power_own_pause(RSN9_ST_RUN));
}

/* -------------------------------------- a write's plan (Codex, 9de5920) */

TEST_CASE(rail_0_first_holds_when_a_read_only_register_refuses)
{
    const rsn9_status_t s = running();
    const uint16_t in[8] = { 0u, 0u, 0u, 0u, 0u, 0u, 5000u, 0u };
    rsn9_power_plan_t p;
    rsn9_power_plan(0u, 8u, in, &s, true, &p);
    CHECK(p.off_first);
    CHECK_EQ(p.nack, LINK_NACK_READ_ONLY);
    CHECK(!p.set_mv);
}

TEST_CASE(rail_0_first_holds_when_rail_mv_is_refused)
{
    const rsn9_status_t s = running();
    const uint16_t in[7] = { 0u, 0u, 0u, 0u, 0u, 0u, 9000u };
    rsn9_power_plan_t p;
    rsn9_power_plan(0u, 7u, in, &s, true, &p);
    CHECK(p.off_first);
    CHECK_EQ(p.nack, LINK_NACK_BAD_VALUE);
    CHECK(!p.set_mv);
}

TEST_CASE(the_all_off_write_is_off_first_and_taken)
{
    rsn9_status_t s = running();
    s.state = RSN9_ST_PORTS;
    s.test_only = true;     /* a console test run under way */
    const uint16_t in[1] = { 0u };
    rsn9_power_plan_t p;
    rsn9_power_plan(0u, 1u, in, &s, false, &p);
    CHECK(p.off_first);
    CHECK_EQ(p.nack, 0u);
    CHECK_EQ(p.page_n, 1u);
}

TEST_CASE(rail_1_is_refused_during_a_test_run)
{
    rsn9_status_t s = running();
    s.state = RSN9_ST_PORTS;
    s.test_only = true;
    CHECK_EQ(rsn9_power_refusal(&s), RSN9_R_TEST_RUNNING);
    const uint16_t in[1] = { 1u };
    rsn9_power_plan_t p;
    rsn9_power_plan(0u, 1u, in, &s, false, &p);
    CHECK(!p.off_first);
    CHECK_EQ(p.nack, LINK_NACK_BAD_VALUE);
}

TEST_CASE(a_good_write_reaches_the_page_and_the_set_point)
{
    const rsn9_status_t s = running();
    const uint16_t in[7] = { 1u, 0u, 0u, 0x003u, 0u, 0u, 6000u };
    rsn9_power_plan_t p;
    rsn9_power_plan(0u, 7u, in, &s, false, &p);
    CHECK(!p.off_first);
    CHECK_EQ(p.nack, 0u);
    CHECK_EQ(p.page_n, 6u);
    CHECK(p.set_mv);
    CHECK_EQ(p.mv, 6000u);
    rsn9_power_plan(6u, 1u, &in[6], &s, false, &p);
    CHECK_EQ(p.page_n, 0u);
    CHECK(p.set_mv);
    rsn9_power_plan(3u, 1u, &in[3], &s, true, &p);
    CHECK(!p.off_first);
    CHECK_EQ(p.page_n, 1u);
    rsn9_power_plan(0u, 14u, in, &s, true, &p);
    CHECK(!p.off_first);
    CHECK_EQ(p.nack, LINK_NACK_BAD_RANGE);
}

TEST_CASE(rail_1_is_refused_while_a_failure_stands)
{
    /* Codex on 60be25b: a console test failed at INA SETUP (not held);
     * RAIL 1 was acknowledged while the controller stayed in FAULT. */
    rsn9_status_t s = running();
    s.state = RSN9_ST_FAULT;
    s.reason = RSN9_R_INA_SETUP;
    s.latched = false;
    CHECK_EQ(rsn9_power_refusal(&s), RSN9_R_INA_SETUP);
    const uint16_t on[1] = { 1u };
    rsn9_power_plan_t p;
    rsn9_power_plan(0u, 1u, on, &s, false, &p);
    CHECK_EQ(p.nack, LINK_NACK_BAD_VALUE);
    /* The OFF that clears it is off first. */
    const uint16_t off[1] = { 0u };
    rsn9_power_plan(0u, 1u, off, &s, false, &p);
    CHECK(p.off_first);
    CHECK_EQ(p.nack, 0u);
}

int main(void)
{
    RUN(registers_six_to_twelve_carry_the_report);
    RUN(reason_is_the_controller_s_else_the_one_kept);
    RUN(check_is_zero_before_the_port_check);
    RUN(fitted_is_the_check_s_once_it_has_run);
    RUN(rail_1_is_refused_without_switches_and_while_latched);
    RUN(a_fault_entered_while_requested_trips);
    RUN(no_trip_without_a_new_fault_or_a_request);
    RUN(the_pause_request_counts_and_is_capped);
    RUN(rail_mv_takes_0v80_to_8v40);
    RUN(no_flash_window_inside_a_start_or_hold);
    RUN(only_f8_pauses_the_heartbeat_itself);
    RUN(rail_0_first_holds_when_a_read_only_register_refuses);
    RUN(rail_0_first_holds_when_rail_mv_is_refused);
    RUN(the_all_off_write_is_off_first_and_taken);
    RUN(rail_1_is_refused_during_a_test_run);
    RUN(a_good_write_reaches_the_page_and_the_set_point);
    RUN(rail_1_is_refused_while_a_failure_stands);
    return test_summary("rsn9_power");
}
