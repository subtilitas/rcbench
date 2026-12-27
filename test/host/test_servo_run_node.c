/**
 * @file test_servo_run_node.c
 * @brief servo_run.h with RUDDER AUTO and LIMIT RUN on a servo node port,
 *        called without a SERVO screen, judged by the node's IOmcu
 *        (servo_run_node_rig.h).
 *
 * The failures this is about: a run that ARMs the node without the caller's
 * hold or the hold on the node's card; a pulse left on the pin by a STOP,
 * SAFE, an error, a lost link or a lost angle in any phase; a port the node
 * does not give; the person's settings changed.  An end at any moment of a
 * run: test_servo_run_node_end.c and test_servo_run_node_stop.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "link_pages_kst.h"
#include "servo_run_node_rig.h"

/* Both runs to their end on a node port, one card each; the servo's folder
 * is the configuration's. */
TEST_CASE(a_caller_without_a_screen_runs_both_on_a_node_port)
{
    for (int i = 0; i < 2; ++i) {
        CHECK(started((servo_run_kind_t)i, 4u));
        for (int n = 0; n < 6000 && hl_state() == SERVO_RUN_ST_RUNNING; ++n) {
            run_for(100u);
        }
        run_for(3000u);
        CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, i == 0 ? SERVO_RUN_V_PASS : SERVO_RUN_V_FOUND);
        CHECK_STR_EQ(r.why, "");
        CHECK(has(report, "KST_X10-0000A"));
        CHECK_EQ(ble_cards(), 1u);
        CHECK_EQ(run.offs, 0u);
        quiet(4u);
        given_back();
        quiet(4u);
    }
}

/* A port whose pin is no PROG PORT, and a node without a link: on the list,
 * and the hold opens no card. */
TEST_CASE(a_node_that_cannot_run_is_on_the_list_and_gets_no_card)
{
    for (int i = 0; i < 2; ++i) {
        caller_up(3u, i == 1);
        if (i == 1) {
            run_link(false);
            run_for(2000u);
        }
        const servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT, 3u);
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        run_for(300u);
        CHECK(hl_refusals(false) >= 1);
        hl_press(false);
        run_for(2300u);
        hl_lift();
        CHECK_EQ(hl_got, SERVO_RUN_REFUSED);
        run_for(3000u);
        CHECK_EQ(ble_cards(), 0u);
        CHECK_EQ(nio_pulse_us(3u), 0u);
        CHECK(!outputs_driving(&nio.bank));
        given_back();
        run_stop(false);
    }
}

/* No ARM of the node by the configuration alone, nor by a start without
 * the caller's hold. */
TEST_CASE(no_node_is_armed_without_the_callers_hold)
{
    caller_up(5u, true);
    const servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT, 5u);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(3000u);
    hl_press(false);
    run_for(1500u);
    CHECK_EQ(servo_run_start(&hl_hold), SERVO_RUN_NO_HOLD);
    hl_lift();
    run_for(3000u);
    CHECK_EQ(ble_cards(), 0u);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_IDLE);
    quiet(5u);
    given_back();
}

/** @brief What goes wrong. */
typedef enum { F_STOP, F_SAFE, F_ERROR, F_LINK, F_ANGLE, F_TAP, F_RELEASE,
               F_ASLEEP, F_COUNT } fault_t;
/** @brief The faults' names. */
static const char *const k_fault[F_COUNT] = {
    "STOP", "SAFE", "error", "link", "angle", "stop()", "release()",
    "no tick" };

/** @brief Fault @p f now. */
static void strike(fault_t f)
{
    switch (f) {
    case F_STOP:    run_stop(true); break;
    case F_SAFE:    ble_safe(); break;
    case F_ERROR:   nio_refuse = LINK_NACK_BAD_VALUE; break;
    case F_LINK:    run_link(false); break;
    case F_ANGLE:   run.blind = true; break;
    case F_TAP:     CHECK(servo_run_stop()); break;
    case F_RELEASE: servo_run_release(); break;
    default:        hl_asleep = true; break;
    }
}

/** @brief Fault @p f in the run of @p kind that stands in phase @p ph: it
 *         ends with the pin quiet, the node SAFE and the person's values
 *         back. */
static void struck_in(servo_run_kind_t kind, const char *ph, fault_t f)
{
    char now_in[48];
    hl_phase(now_in, sizeof(now_in));
    CHECK_STR_EQ(now_in, ph);
    const unsigned cards = ble_cards();
    strike(f);
    run_for(1000u);
    if (f != F_ANGLE && f != F_ERROR && f != F_SAFE) {
        if (nio_pulse_us(2u) != 0u || outputs_driving(&nio.bank)) {
            T_FAIL("%s in %s: the pin drives after 1000ms", k_fault[f], ph);
        }
    }
    hl_asleep = false;
    for (int i = 0; i < 3000 && hl_state() == SERVO_RUN_ST_RUNNING; ++i) {
        run_for(100u);
    }
    nio_refuse = 0u;
    if (f == F_STOP || f == F_LINK || f == F_TAP || f == F_RELEASE
        || f == F_ASLEEP) {
        CHECK_EQ(ble_cards(), cards);   /* no second ARM */
    }
    servo_run_result_t r;
    if (f != F_RELEASE && f != F_ASLEEP) {
        CHECK(servo_run_result(&r));
        if ((f == F_STOP || f == F_LINK || f == F_TAP
             || (f == F_ANGLE && kind == SERVO_RUN_RAUTO))
            && strcmp(ph, ui_servo_str(servo_rauto_phase_str(
                              SERVO_RAUTO_PH_RETURN))) != 0
            && r.verdict != (f == F_TAP ? SERVO_RUN_V_STOPPED
                                        : SERVO_RUN_V_ABORTED)
            && r.verdict != SERVO_RUN_V_FAIL) {
            T_FAIL("%s in %s: verdict %d", k_fault[f], ph, (int)r.verdict);
        }
    }
    if (f == F_LINK) {
        run_link(true);
    }
    run.blind = false;
    run_stop(false);
    run_for(3000u);
    if (nio_pulse_us(2u) != 0u || ble_session()->st != SNL_IDLE) {
        T_FAIL("%s in %s: pulse %u, session %d", k_fault[f], ph,
               (unsigned)nio_pulse_us(2u), (int)ble_session()->st);
    }
    quiet(2u);
    given_back();
}

/** @brief Every fault as each phase of @p kind's run begins, the run after
 *         it started again; and the run nothing struck to its end. */
static void every_fault(servo_run_kind_t kind)
{
    static char ph[20][48];
    int n = 0;
    CHECK(started(kind, 2u));
    while (hl_state() == SERVO_RUN_ST_RUNNING) {
        char b[48];
        hl_phase(b, sizeof(b));
        int i = 0;
        while (i < n && strcmp(ph[i], b) != 0) {
            ++i;
        }
        if (i == n && n < 20) {
            memcpy(ph[n++], b, sizeof(b));
            for (int f = 0; f < (int)F_COUNT; ++f) {
                if (branch()) {
                    struck_in(kind, b, (fault_t)f);
                    CHECK(started(kind, 2u));
                    branch_end();
                }
            }
        }
        run_for(50u);
    }
    run_for(3000u);
    given_back();
    CHECK(n >= 4);
}

TEST_CASE(rudder_auto_on_a_node_port_ends_quiet_from_every_phase)
{
    every_fault(SERVO_RUN_RAUTO);
}

TEST_CASE(limit_run_on_a_node_port_ends_quiet_from_every_phase)
{
    every_fault(SERVO_RUN_LIMIT);
}

/* The first move on a node port: both axes of the angle node, nothing
 * written while it waits, and every end of the ask with the outputs off. */
TEST_CASE(a_node_port_asks_after_the_first_move_as_a_local_one)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (int e = 0; e < 4; ++e) {
            asks_move = true;
            CHECK(started((servo_run_kind_t)kind, 4u));
            asks_move = false;
            servo_run_ask_t a;
            for (int i = 0; i < 600 && !servo_run_ask(NULL); ++i) {
                run_for(50u);
            }
            CHECK(servo_run_ask(&a));
            CHECK_EQ(hl_state(), SERVO_RUN_ST_ASKING);
            CHECK_EQ(a.kind, SERVO_ASK_MOVE);
            CHECK_EQ(a.move.grav[0].state, SERVO_GRAV_OK);
            CHECK_EQ(a.move.grav[1].state, SERVO_GRAV_OK);
            CHECK(fabsf(a.move.grav[1].g[0] - a.move.grav[0].g[0]) > 0.02f);
            CHECK_EQ(nio_pulse_us(4u), 1600u);
            servo_run_code_t code = SERVO_RUN_C_NONE;
            if (e == 0) {
                CHECK(servo_run_answer(SERVO_ASK_MOVE, true));
            } else if (e == 1) {
                code = SERVO_RUN_C_DECLINED;
                CHECK(servo_run_answer(SERVO_ASK_MOVE, false));
            } else if (e == 2) {
                code = SERVO_RUN_C_NO_ANSWER;
                run_for(SERVO_ASK_MS + 200u);
            } else {
                code = SERVO_RUN_C_STOP;
                CHECK(servo_run_stop());
            }
            for (int n = 0; n < 6000 && (hl_state() == SERVO_RUN_ST_RUNNING
                                         || servo_run_ask(NULL)); ++n) {
                run_for(100u);
            }
            run_for(3000u);
            servo_run_result_t r;
            CHECK(servo_run_result(&r));
            CHECK_EQ(r.code, code);
            CHECK(e == 0 ? r.verdict == SERVO_RUN_V_PASS
                               || r.verdict == SERVO_RUN_V_FOUND
                         : r.verdict == SERVO_RUN_V_STOPPED);
            CHECK_EQ(r.ident.known, e == 0);
            CHECK_EQ(ble_cards(), 1u);
            quiet(4u);
            given_back();
        }
    }
}

/** @brief @p kind on S@p k waits with the comparison's ask: a KST servo
 *         behind a label that names Hitec. */
static void to_compare(servo_run_kind_t kind, unsigned k)
{
    caller_up(k, true);
    servo_run_cfg_t c = cfg_of(kind, k);
    snprintf(c.servo_id, sizeof(c.servo_id), "HITEC_D485HW-00001");
    c.compare = true;
    c.program = kind == SERVO_RUN_LIMIT;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(300u);
    if (kind == SERVO_RUN_RAUTO) {
        CHECK(servo_run_zero());
    }
    CHECK_EQ(hl_refusals(true), 0);
    hl_press(false);
    run_for(2300u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 1200 && !servo_run_ask(NULL); ++i) {
        run_for(50u);
    }
    servo_run_ask_t a;
    CHECK(servo_run_ask(&a));
    CHECK_EQ(a.kind, SERVO_ASK_SERVO);
    CHECK_EQ(a.diff, SERVO_DIFF_MODEL);
    CHECK_EQ(v.f.arm, RCNODE_SRV_SAFE);
    CHECK((v.f.flags & RCNODE_SF_RAIL) != 0u);
}

/** @brief What ends the comparison's ask on a node port. */
typedef enum { Q_YES, Q_NO, Q_30S, Q_TAP, Q_STOP, Q_SAFE, Q_NODE_ERR,
               Q_IOMCU, Q_RAIL, Q_TRIP, Q_LINK, Q_SESSION, Q_COUNT } quit_t;

/** @brief @p q now.  @return the longest it may take to end, ms */
static uint32_t quit(quit_t q)
{
    switch (q) {
    case Q_YES:      CHECK(servo_run_answer(SERVO_ASK_SERVO, true)); break;
    case Q_NO:       CHECK(servo_run_answer(SERVO_ASK_SERVO, false)); break;
    case Q_30S:      return SERVO_ASK_MS;
    case Q_TAP:      CHECK(servo_run_stop()); break;
    case Q_STOP:     run_stop(true); break;
    case Q_SAFE:     ble_safe(); return 100u;
    case Q_NODE_ERR: ++v.node_errs; return 100u;
    case Q_IOMCU:    v.f.flags |= RCNODE_SF_IOMCU_LOST; return 100u;
    case Q_RAIL:     v.f.flags &= (uint16_t)~RCNODE_SF_RAIL; return 100u;
    case Q_TRIP:     ++v.trips; return 100u;
    case Q_LINK:     run_link(false); return 600u;
    default:         ++nio_rio.errors; return 100u;
    }
    return 0u;
}

TEST_CASE(a_node_port_waits_with_the_comparison_and_every_error_ends_it)
{
    static const servo_run_code_t k_code[Q_COUNT] = {
        [Q_NO] = SERVO_RUN_C_DECLINED,     [Q_30S] = SERVO_RUN_C_NO_ANSWER,
        [Q_TAP] = SERVO_RUN_C_STOP,        [Q_STOP] = SERVO_RUN_C_BENCH_STOP,
        [Q_SAFE] = SERVO_RUN_C_NODE_SAFE,  [Q_NODE_ERR] = SERVO_RUN_C_NODE_ERROR,
        [Q_IOMCU] = SERVO_RUN_C_NODE_ERROR,
        [Q_RAIL] = SERVO_RUN_C_SUPPLY_OFF, [Q_TRIP] = SERVO_RUN_C_SUPPLY_TRIP,
        /* Errors of the panel's own link: it latches its stop. */
        [Q_LINK] = SERVO_RUN_C_BENCH_STOP, [Q_SESSION] = SERVO_RUN_C_BENCH_STOP,
    };
    for (int kind = 0; kind < 2; ++kind) {
        for (int q = 0; q < (int)Q_COUNT; ++q) {
            to_compare((servo_run_kind_t)kind, 4u);
            uint8_t reg[KST_REG_COUNT];
            memcpy(reg, run.kst.reg, sizeof(reg));
            run_for(2000u);                     /* it waits */
            CHECK_EQ(hl_state(), SERVO_RUN_ST_ASKING);
            const uint32_t from = nio_now;
            const uint32_t most = quit((quit_t)q);
            while (servo_run_ask(NULL) && nio_now - from < 40000u) {
                run_for(10u);
            }
            if (nio_now - from > most + 100u) {
                T_FAIL("kind %d, end %d: after %ums", kind, q,
                       (unsigned)(nio_now - from));
            }
            for (int n = 0; n < 6000 && hl_state() != SERVO_RUN_ST_DONE;
                 ++n) {
                run_for(100u);
            }
            if (q == Q_STOP) {
                run_stop(false);
            }
            if (q == Q_LINK) {
                run_link(true);
            }
            v.f.flags &= (uint16_t)~RCNODE_SF_IOMCU_LOST;
            run_for(10000u);
            servo_run_result_t r;
            CHECK(servo_run_result(&r));
            if (r.code != k_code[q]) {
                T_FAIL("kind %d, end %d: code %d", kind, q, (int)r.code);
            }
            CHECK_EQ(r.ident.family, SERVO_LIMRUN_FAM_KST);
            if (q == Q_YES) {
                CHECK(r.verdict == SERVO_RUN_V_PASS
                      || r.verdict == SERVO_RUN_V_FREE);
            } else {
                CHECK_EQ(r.verdict, (int)r.code < (int)SERVO_RUN_C_FAULTS
                                        ? SERVO_RUN_V_STOPPED
                                        : SERVO_RUN_V_ABORTED);
                CHECK(memcmp(reg, run.kst.reg, sizeof(reg)) == 0);
                CHECK(q == Q_LINK || ble_cards() == 1u);
                CHECK_EQ(v.f.flags & RCNODE_SF_RAIL, 0u);
            }
            CHECK_EQ(kst_port_state(&run.page), LINK_KST_PWM);
            quiet(4u);
            given_back();
            run_stop(false);
        }
    }
}

/* CENTER on a node port: one card, no programmer, the rail and the port
 * off. */
TEST_CASE(center_on_a_node_port_ends_with_every_output_off)
{
    caller_up(4u, true);
    servo_run_cfg_t c = cfg_of(SERVO_RUN_CENTER, 4u);
    c.angle = (servo_run_angle_t){ 0 };
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(300u);
    CHECK_EQ(hl_refusals(true), 0);
    hl_press(false);
    run_for(2300u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 300 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        run_for(100u);
    }
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_FOUND);
    CHECK_EQ(r.files, SERVO_RUN_F_NONE);
    CHECK_NEAR(run.sv.position_us, 1500.0f, 5.0f);
    CHECK_EQ(ble_cards(), 1u);
    CHECK_EQ(v.f.flags & RCNODE_SF_RAIL, 0u);
    CHECK_EQ(v.f.port_on & (1u << 3), 0u);
    CHECK_EQ(run.offs, 0u);                 /* no error's */
    quiet(4u);
    given_back();
}

/** @brief What the panel was told: runs begun, and the bench taken. */
static unsigned g_began, g_taken;

/** @brief servo_screen_error_from()'s. */
static void run_began(void)
{
    ++g_began;
}

/** @brief servo_screen_error_from()'s.  @return an error of the Dial's */
static log_event_t dial_lost(void)
{
    return (log_event_t){ LOG_EVT_ERROR, LOG_SITE_DIAL };
}

/** @brief servo_screen_on_held()'s.  @param held the bench is a run's */
static void bench_taken(bool held)
{
    g_taken += held ? 1u : 0u;
}

/* A run on a node's port leaves the bench to the person: its automatic log,
 * the supply's say, is not told of it.  The error that ended it is named. */
TEST_CASE(a_run_on_a_node_port_does_not_hold_the_bench)
{
    for (int kind = 0; kind < 2; ++kind) {
        g_began = g_taken = 0u;
        servo_screen_on_held(bench_taken);
        servo_screen_error_from(dial_lost, run_began);
        CHECK(started((servo_run_kind_t)kind, 6u));
        run_for(3000u);
        CHECK_EQ(g_began, 1u);
        run_stop(true);
        run_for(10000u);
        run_stop(false);
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_STR_EQ(r.why, "ERROR DIAL");
        CHECK(r.site);
        CHECK_EQ(r.code, SERVO_RUN_C_BENCH_STOP);
        CHECK_EQ(g_taken, 0u);
        servo_screen_on_held(NULL);
        servo_screen_error_from(NULL, NULL);
        given_back();
    }
}

int main(void)
{
    RUN(a_caller_without_a_screen_runs_both_on_a_node_port);
    RUN(a_node_that_cannot_run_is_on_the_list_and_gets_no_card);
    RUN(no_node_is_armed_without_the_callers_hold);
    RUN(rudder_auto_on_a_node_port_ends_quiet_from_every_phase);
    RUN(limit_run_on_a_node_port_ends_quiet_from_every_phase);
    RUN(a_node_port_asks_after_the_first_move_as_a_local_one);
    RUN(a_node_port_waits_with_the_comparison_and_every_error_ends_it);
    RUN(center_on_a_node_port_ends_with_every_output_off);
    RUN(a_run_on_a_node_port_does_not_hold_the_bench);
    return test_summary("servo_run_node");
}
