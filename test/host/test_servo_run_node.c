/**
 * @file test_servo_run_node.c
 * @brief servo_run.h with RUDDER AUTO and LIMIT RUN on a servo node port,
 *        called without a SERVO screen, judged by the node's IOmcu
 *        (node_run_rig.h, servo_run_rig.h).
 *
 * The failures this is about: a run that ARMs the node without the caller's
 * hold or the hold on the node's card; a pulse left on the pin by a STOP,
 * SAFE, an error, a lost link or a lost angle in any phase; a port the node
 * does not give; the person's settings changed.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_run_rig.h"
#include "servo_run_rig.h"

#include "servo_active.h"
#include "servo_rudder_auto.h"

/** @brief The person's values before the configuration. */
static run_probe_t person;

/** @brief S@p k with a servo, the person on another target, the caller in
 *         front.  @param bound the port's pin is a PROG PORT */
static void caller_up(unsigned k, bool bound)
{
    run_fresh(k);
    if (bound) {
        CHECK_EQ(run_bind_port(k), OUTPUTS_OK);
    }
    run_up(SERVO_FN_RAUTO);
    servo_screen_set_node_axis((uint8_t)settings_get_int(SET_NOD_AXIS),
                               settings_get_int(SET_NOD_SIGN) == 1);
    settings_set(SET_SERVO_TARGET, 0.0f);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
    go(SERVO_FN_HUB);
    run_probe_mark();
    CHECK(servo_active_set("OWN_ONE-00001", SERVO_ACTIVE_PICK, false));
    scr->leave();
    run_for(1000u);
    hl_fresh();
    scr = &hl_screen;
    run_for(200u);
    run_probe(&person);
}

/** @brief A configuration of @p kind for S@p k with the angle node. */
static servo_run_cfg_t cfg_of(servo_run_kind_t kind, unsigned k)
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = kind;
    c.node = true;
    c.port = (uint8_t)k;
    snprintf(c.servo_id, sizeof(c.servo_id), "KST_X10-0000A");
    if (kind == SERVO_RUN_RAUTO) {
        c.goal_deg[0] = c.goal_deg[1] = 20.0f;
        c.reserve_pct = 10u;
        c.tol_deg = 0.5f;
    }
    c.angle = (servo_run_angle_t){ true, (uint8_t)SERVO_ANGLE_NODE, 1u,
                                   true };
    c.profile = (servo_run_profile_t){ true, 0u, 1000u, 1500u, 2000u, 50u };
    return c;
}

/** @brief started() asks after the first move. */
static bool asks_move;

/** @brief @p kind started on S@p k by the caller's hold and the node's
 *         card; whether it goes. */
static bool started(servo_run_kind_t kind, unsigned k)
{
    caller_up(k, true);
    servo_run_cfg_t c = cfg_of(kind, k);
    c.ask_move = asks_move;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(300u);
    if (kind == SERVO_RUN_RAUTO) {
        CHECK(hl_lists(TR(RA_NO_ZERO)));
        CHECK(servo_run_zero());
    }
    CHECK_EQ(hl_refusals(true), 0);
    hl_press(false);
    run_for(2300u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 100 && hl_state() == SERVO_RUN_ST_STEPS; ++i) {
        run_for(100u);
    }
    return hl_state() == SERVO_RUN_ST_RUNNING;
}

/** @brief The bench after a run: SAFE and the pin quiet, no pulse beside a
 *         frame and none on another port. */
static void quiet(unsigned k)
{
    CHECK_EQ(nio_pulse_us(k), 0u);
    CHECK(!outputs_driving(&nio.bank));
    CHECK_EQ(ble_session()->st, SNL_IDLE);
    CHECK_EQ(run.clash, 0u);
    CHECK_EQ(run.other, 0u);
}

/** @brief The configuration released and the person's values back. */
static void given_back(void)
{
    servo_run_release();
    for (int i = 0; i < 200 && servo_run_own(); ++i) {
        run_for(100u);
    }
    CHECK(!servo_run_own());
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
}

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

/* STOP RUN on a 100ms grid over the read session: 10s later the pin is
 * quiet, the node's port back in PWM, and the next configuration is
 * taken. */
TEST_CASE(a_stop_anywhere_in_the_session_gives_the_node_port_back)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (uint32_t at = 0u; at <= 3500u; at += 100u) {
            CHECK(started((servo_run_kind_t)kind, 6u));
            run_for(at + 10u);
            CHECK(servo_run_stop());
            run_for(10000u);
            if (kst_port_state(&run.page) != LINK_KST_PWM
                || (v.f.flags & RCNODE_SF_RAIL) != 0u
                || hl_state() != SERVO_RUN_ST_DONE) {
                T_FAIL("kind %d stopped at %ums: port %d, rail %d, state %d",
                       kind, (unsigned)at, (int)kst_port_state(&run.page),
                       (v.f.flags & RCNODE_SF_RAIL) != 0u, (int)hl_state());
            }
            quiet(6u);
            given_back();
            const servo_run_cfg_t c = cfg_of((servo_run_kind_t)kind, 6u);
            CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
            given_back();
        }
    }
}

/* The panel's STOP, latched for 3s and lifted, on a grid over the run: the
 * node's port is given back and the pin stays quiet. */
TEST_CASE(the_panels_stop_anywhere_in_a_run_gives_the_node_port_back)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (uint32_t at = 0u; at < 40000u; at += at < 3600u ? 200u : 900u) {
            CHECK(started((servo_run_kind_t)kind, 6u));
            run_for(at + 10u);
            if (hl_state() != SERVO_RUN_ST_RUNNING) {
                break;
            }
            run_stop(true);
            run_for(3000u);
            run_stop(false);
            run_for(10000u);
            if (kst_port_state(&run.page) != LINK_KST_PWM) {
                T_FAIL("kind %d stopped at %ums: port %d, model %d", kind,
                       (unsigned)at, (int)kst_port_state(&run.page),
                       (int)kst_prog_state(kst_panel_model()));
            }
            quiet(6u);
            given_back();
        }
    }
}

/* A SERVO screen entered in the caller's place, on a 100ms grid over the
 * read session and in the run after it: 10s later the node's rail off, the port in
 * PWM and the person's values back. */
TEST_CASE(a_servo_screen_entered_in_a_run_gives_the_node_port_back)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (uint32_t at = 0u; at <= 9000u; at += at < 4000u ? 100u : 500u) {
            CHECK(started((servo_run_kind_t)kind, 6u));
            run_for(at + 10u);
            scr = servo_fn_screen(SERVO_FN_LIVE);
            scr->enter();
            run_for(10000u);
            if ((v.f.flags & RCNODE_SF_RAIL) != 0u
                || kst_port_state(&run.page) != LINK_KST_PWM
                || servo_run_own()) {
                T_FAIL("kind %d entered at %ums: supply %d, port %d, own %d",
                       kind, (unsigned)at, (v.f.flags & RCNODE_SF_RAIL) != 0u,
                       (int)kst_prog_state(kst_panel_model()), servo_run_own());
            }
            run_probe_t is;
            run_probe(&is);
            is.fn = person.fn;
            CHECK(run_probe_same(&person, &is));
            quiet(6u);
        }
    }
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

/** @brief The phases of @p kind's run by name, each once.
 *  @return how many */
static int phases_of(servo_run_kind_t kind, char (*ph)[48], int max)
{
    int n = 0;
    CHECK(started(kind, 2u));
    while (hl_state() == SERVO_RUN_ST_RUNNING) {
        char b[48];
        hl_phase(b, sizeof(b));
        int i = 0;
        while (i < n && strcmp(ph[i], b) != 0) {
            ++i;
        }
        if (i == n && n < max) {
            memcpy(ph[n++], b, sizeof(b));
        }
        run_for(50u);
    }
    run_for(3000u);
    given_back();
    return n;
}

/** @brief Fault @p f in phase @p ph of @p kind's run: it ends with the pin
 *         quiet, the node SAFE and the person's values back. */
static void struck_in(servo_run_kind_t kind, const char *ph, fault_t f)
{
    CHECK(started(kind, 2u));
    bool there = false;
    while (!there && hl_state() == SERVO_RUN_ST_RUNNING) {
        char b[48];
        hl_phase(b, sizeof(b));
        there = strcmp(b, ph) == 0;
        if (!there) {
            run_for(50u);
        }
    }
    CHECK(there);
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

/** @brief Every fault in every phase of @p kind. */
static void every_fault(servo_run_kind_t kind)
{
    static char ph[20][48];
    const int n = phases_of(kind, ph, 20);
    CHECK(n >= 4);
    for (int i = 0; i < n; ++i) {
        for (int f = 0; f < (int)F_COUNT; ++f) {
            struck_in(kind, ph[i], (fault_t)f);
        }
    }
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
            CHECK(a.move.axes);
            CHECK(fabsf(a.move.raw_deg[0]) > 1.0f);
            CHECK_NEAR(a.move.raw_deg[1], -0.25f * a.move.raw_deg[0], 0.05f);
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

int main(void)
{
    RUN(a_caller_without_a_screen_runs_both_on_a_node_port);
    RUN(a_node_that_cannot_run_is_on_the_list_and_gets_no_card);
    RUN(no_node_is_armed_without_the_callers_hold);
    RUN(a_stop_anywhere_in_the_session_gives_the_node_port_back);
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_node_port_back);
    RUN(a_servo_screen_entered_in_a_run_gives_the_node_port_back);
    RUN(rudder_auto_on_a_node_port_ends_quiet_from_every_phase);
    RUN(limit_run_on_a_node_port_ends_quiet_from_every_phase);
    RUN(a_node_port_asks_after_the_first_move_as_a_local_one);
    RUN(a_node_port_waits_with_the_comparison_and_every_error_ends_it);
    RUN(center_on_a_node_port_ends_with_every_output_off);
    return test_summary("servo_run_node");
}
