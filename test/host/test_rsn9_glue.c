/*
 * Board 4's glue (shared/rsn9/rsn9_glue.c): the decisions the IOmcu's rsn9
 * image takes around its POWER page, rail controller and programming
 * sessions, on the board model of rsn9_fake.h with board 4's roles.
 *
 * Under test: a pin to its output; the active ports from OUTPUTS slots,
 * programming ports with a function and PASS-THROUGH; the session's
 * output from a held programming port, the ESC wire line or the pin last
 * asked for; the hold and write of every page, a YGE write among them;
 * CONNECT refused for one session at a time and for a BEC, ESC wire's
 * OPEN; the throttle mask without a held target; an OFF in F8 deferred to
 * F8's end and taken then without the heartbeat; RAIL_MV refused with
 * BUSY while a session holds its output; the console test run's
 * refusals.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_pages.h"
#include "rsn9_glue.h"
#include "rsn9_pins.h"
#include "rsn9_prog_rig.h"

static const outbind_roles_t *roles(void)
{
    return outbind_roles(OUTBIND_BOARD_RSN9);
}

static outputs_t   g_o;
static prog_port_t g_pp;

/* No slot, two programming ports without a pin. */
static void ports_fresh(void)
{
    outputs_init(&g_o, 0u);
    prog_port_init(&g_pp, 2u);
}

/* Programming port @p q on output @p k with function @p fn. */
static void prog_on(uint8_t q, unsigned k, uint16_t fn)
{
    g_pp.regs[LINK_PG_REG(q, LINK_PG_PIN)] = rsn9_out_pin(k);
    g_pp.regs[LINK_PG_FUNC(q)] = fn;
}

TEST_CASE(a_pin_is_its_output)
{
    for (unsigned k = 0u; k < LINK_PW_PORTS; ++k) {
        CHECK_EQ(rsn9_glue_out_of(roles(), rsn9_out_pin(k)), (int)k);
    }
    CHECK_EQ(rsn9_glue_out_of(roles(), 0u), PROG_RAIL_NO_PORT);
    CHECK_EQ(rsn9_glue_out_of(roles(), 63u), PROG_RAIL_NO_PORT);
}

TEST_CASE(the_active_ports_are_slots_programming_ports_and_pass_through)
{
    ports_fresh();
    CHECK_EQ(rsn9_glue_active(&g_o, &g_pp, roles(), 0u), 0u);
    g_o.slot[0].driver = OUT_DRIVER_PWM;
    g_o.slot[0].pin = rsn9_out_pin(2u);
    CHECK_EQ(rsn9_glue_active(&g_o, &g_pp, roles(), 0u), 0x0004u);
    prog_on(1u, 6u, (uint16_t)LINK_PG_FN_NONE);     /* no function */
    CHECK_EQ(rsn9_glue_active(&g_o, &g_pp, roles(), 0u), 0x0004u);
    prog_on(1u, 6u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    CHECK_EQ(rsn9_glue_active(&g_o, &g_pp, roles(), 0x0100u), 0x0144u);
}

TEST_CASE(the_sessions_output_is_the_held_port_the_line_or_the_last_asked)
{
    ports_fresh();
    prog_on(0u, 3u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    prog_on(1u, 7u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    CHECK_EQ(rsn9_glue_session_port(&g_pp, 2u, 0x02u, 0u, 1, roles()), 7);
    CHECK_EQ(rsn9_glue_session_port(&g_pp, 2u, 0x01u, 0u, 1, roles()), 3);
    const uint64_t line = (uint64_t)1u << rsn9_out_pin(5u);
    CHECK_EQ(rsn9_glue_session_port(&g_pp, 2u, 0u, line, 1, roles()), 5);
    CHECK_EQ(rsn9_glue_session_port(&g_pp, 2u, 0u, 0u, 1, roles()), 1);
    g_pp.regs[LINK_PG_REG(0u, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
    CHECK_EQ(rsn9_glue_session_port(&g_pp, 2u, 0x01u, line, 1, roles()),
             PROG_RAIL_NO_PORT);
}

TEST_CASE(every_pages_hold_and_write_count_a_yge_write_too)
{
    rsn9_glue_in_t in;
    memset(&in, 0, sizeof(in));
    rsn9_glue_hold(&in, false, false, false, false, false, false);
    CHECK(!in.held);
    CHECK(!in.writing);
    rsn9_glue_hold(&in, false, false, true, false, false, true);
    CHECK(in.held);
    CHECK(in.writing);                  /* yge_port_writing() */
    rsn9_glue_hold(&in, true, false, false, false, true, false);
    CHECK(in.held);
    CHECK(in.writing);
}

TEST_CASE(connect_and_open_follow_the_shared_rules)
{
    rig_start(4);
    const int k_of[2] = { 4, PROG_RAIL_NO_PORT };
    CHECK_EQ(rsn9_glue_refused(&g_n, 0u, k_of, 2u, 0u), 0u);
    CHECK_EQ(rsn9_glue_refused(&g_n, 0u, k_of, 2u, 0x02u), 0x03u);
    CHECK(rsn9_glue_esc_open_ok(&g_n, 0x01FFu, 4, 0u));
    CHECK(!rsn9_glue_esc_open_ok(&g_n, 0u, 4, 0x01u));
    g_f.port_force[6] = 5000.0;         /* a BEC on S7 */
    rig_run(RSN9_BEC_MS + 1u);
    CHECK_EQ(g_pw.bec, 0x0040u);
    CHECK_EQ(rsn9_glue_refused(&g_n, 0u, k_of, 2u, 0u), 0x01u);
    CHECK(!rsn9_glue_esc_open_ok(&g_n, 0u, 4, 0u));
}

TEST_CASE(a_held_target_is_no_throttle_every_other_is)
{
    rsn9_glue_in_t in;
    memset(&in, 0, sizeof(in));
    in.throttle = 0x0011u;
    in.k = 4;
    CHECK_EQ(rsn9_glue_throttles(&in), 0x0011u);
    in.esc_held = true;
    CHECK_EQ(rsn9_glue_throttles(&in), 0x0001u);
    in.k = PROG_RAIL_NO_PORT;
    CHECK_EQ(rsn9_glue_throttles(&in), 0x0011u);
}

TEST_CASE(an_off_in_f8_waits_for_its_end)
{
    rig_start(4);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, g_f.now), 0u);
    for (unsigned i = 0u; i < 2000u && g_c.state != RSN9_ST_F8; ++i) {
        rig_pass();
    }
    CHECK_EQ(g_c.state, RSN9_ST_F8);
    CHECK(!rig_off());                  /* F8's own pause: deferred */
    CHECK(g_n.off_owed);
    CHECK(power_rail(&g_pw));
    /* F8 ends with the heartbeat lost: the page and the session off. */
    g_rctx.power.beat_alive = false;
    for (unsigned i = 0u; i < 2000u && g_c.state == RSN9_ST_F8; ++i) {
        rig_pass();
    }
    CHECK(!g_n.off_owed);
    CHECK(!power_rail(&g_pw));
    rig_pass();
    CHECK_EQ(g_c.state, RSN9_ST_OFF);
    /* Outside F8 an OFF is at once. */
    g_rctx.power.beat_alive = true;
    CHECK(rig_off());
}

TEST_CASE(rail_mv_is_refused_while_a_session_holds_its_output)
{
    rig_start(4);
    CHECK_EQ(pw_write(LINK_PW_RAIL_MV, 6000u, g_f.now), 0u);
    CHECK_EQ(g_set_mv, 6000u);
    rail_tell(true, false);
    CHECK_EQ(pw_write(LINK_PW_RAIL_MV, 7000u, g_f.now),
             (uint8_t)LINK_NACK_BUSY);
    CHECK_EQ(g_set_mv, 6000u);
    CHECK_EQ(pw_write(LINK_PW_RAIL_MV, 6000u, g_f.now), 0u);  /* the same */
    rail_tell(false, false);
    CHECK_EQ(pw_write(LINK_PW_RAIL_MV, 7000u, g_f.now), 0u);
    CHECK_EQ(g_set_mv, 7000u);
}

TEST_CASE(the_console_test_run_is_refused_as_rail_1)
{
    rig_start(4);
    CHECK_EQ(rsn9_glue_test(&g_n, false, false, RSN9_TEST_F7),
             (uint8_t)LINK_NACK_NOT_ARMED);
    CHECK_EQ(rsn9_glue_test(&g_n, true, true, RSN9_TEST_F7),
             (uint8_t)LINK_NACK_BUSY);
    g_f.sw_fitted = false;
    CHECK_EQ(rsn9_glue_test(&g_n, true, false, RSN9_TEST_F7),
             (uint8_t)LINK_NACK_BAD_VALUE);
    g_f.sw_fitted = true;
    CHECK_EQ(rsn9_glue_test(&g_n, true, false, RSN9_TEST_F7), 0u);
    /* A second run while one runs: TEST RUNNING refuses it. */
    CHECK_EQ(rsn9_glue_test(&g_n, true, false, RSN9_TEST_F7),
             (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, g_f.now),
             (uint8_t)LINK_NACK_BAD_VALUE);         /* nor RAIL 1 */
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, g_f.now), 0u);  /* ends the run */
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, g_f.now), 0u);
    CHECK_EQ(rsn9_glue_test(&g_n, true, false, RSN9_TEST_F7),
             (uint8_t)LINK_NACK_BUSY);
    rsn9_glue_init(&g_n, &g_f.hw, true);
    CHECK_EQ(rsn9_glue_test(&g_n, true, false, RSN9_TEST_F7),
             (uint8_t)LINK_NACK_NOT_ARMED);
    CHECK(!power_rail_driven(&g_pw) || g_n.chip_refused);
}

TEST_CASE(the_k_of_build_and_the_open_sessions)
{
    ports_fresh();
    prog_on(1u, 6u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    int k_of[2] = { 99, 99 };
    rsn9_glue_k_of(&g_pp, 2u, roles(), k_of);
    CHECK_EQ(k_of[0], PROG_RAIL_NO_PORT);
    CHECK_EQ(k_of[1], 6);
    CHECK_EQ(rsn9_glue_open(0x01u, 0x02u, 0x04u, false), 0x07u);
    CHECK_EQ(rsn9_glue_open(0u, 0u, 0u, true), 0xFFu);
    CHECK_EQ(rsn9_glue_open(0u, 0u, 0u, false), 0u);
}

TEST_CASE(the_port_gate_masks_only_the_sessions_own_f8)
{
    bool safe = false;
    bool stop = true;
    rig_start(4);
    /* Outside F8: the heartbeat and its edge as they are. */
    rsn9_glue_port_gate(&g_n, false, false, true, false, &safe, &stop);
    CHECK(!safe);
    CHECK(stop);
    rsn9_glue_port_gate(&g_n, true, false, false, true, &safe, &stop);
    CHECK(safe);
    CHECK(stop);                        /* a disarm stops */
    /* F8 of a start the holding session's ON began. */
    rail_tell(true, false);
    CHECK(rail_set(true, RAIL_MV));
    for (unsigned i = 0u; i < 2000u && g_c.state != RSN9_ST_F8; ++i) {
        rig_pass();
    }
    CHECK_EQ(g_c.state, RSN9_ST_F8);
    rsn9_glue_port_gate(&g_n, false, false, true, false, &safe, &stop);
    CHECK(safe);
    CHECK(!stop);
    /* The failsafe, its edge or its level, is never masked. */
    rsn9_glue_port_gate(&g_n, false, true, true, false, &safe, &stop);
    CHECK(!safe);
    CHECK(stop);
    rsn9_glue_port_gate(&g_n, false, true, false, false, &safe, &stop);
    CHECK(!safe);
    /* A disarm in F8 still stops. */
    rsn9_glue_port_gate(&g_n, false, false, false, true, &safe, &stop);
    CHECK(stop);
    /* F8 of a start the panel's RAIL 1 began: not the session's. */
    rig_start(4);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, g_f.now), 0u);
    rail_tell(true, false);
    for (unsigned i = 0u; i < 2000u && g_c.state != RSN9_ST_F8; ++i) {
        rig_pass();
    }
    CHECK_EQ(g_c.state, RSN9_ST_F8);
    rsn9_glue_port_gate(&g_n, false, false, true, false, &safe, &stop);
    CHECK(!safe);
    CHECK(stop);
}

int main(void)
{
    RUN(a_pin_is_its_output);
    RUN(the_active_ports_are_slots_programming_ports_and_pass_through);
    RUN(the_sessions_output_is_the_held_port_the_line_or_the_last_asked);
    RUN(every_pages_hold_and_write_count_a_yge_write_too);
    RUN(connect_and_open_follow_the_shared_rules);
    RUN(a_held_target_is_no_throttle_every_other_is);
    RUN(an_off_in_f8_waits_for_its_end);
    RUN(rail_mv_is_refused_while_a_session_holds_its_output);
    RUN(the_console_test_run_is_refused_as_rail_1);
    RUN(the_k_of_build_and_the_open_sessions);
    RUN(the_port_gate_masks_only_the_sessions_own_f8);
    return test_summary("rsn9_glue");
}
