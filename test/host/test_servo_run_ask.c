/**
 * @file test_servo_run_ask.c
 * @brief servo_run.h's asks before a write (servo_ask.h), the family read
 *        from the servo, and what a result holds, on the bench's own port
 *        (servo_run_bench_rig.h).
 *
 * The failures this is about: a value written before the answer, or without
 * one; an ask that a STOP or 30s do not end with every output off; a servo
 * that is not the expected one written without a word; a result whose servo,
 * ends or throws are not the ones on the bench.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_run_bench_rig.h"

/** @brief @p c in force and ready.  @param c the configuration */
static void ready(const servo_run_cfg_t *c)
{
    CHECK_EQ(servo_run_configure(c), SERVO_RUN_CFG_OK);
    servo_screen_set_enc_held(true);     /* the IOmcu holds the AS5600 on */
    ra_ms(200u);
    if (c->kind == SERVO_RUN_RAUTO) {
        CHECK(servo_run_zero());
        ra_ms(100u);
    }
    CHECK_EQ(hl_refusals(true), 0);
}

/** @brief The hold on @p c and the frames to its first state past the
 *         steps. */
static servo_run_state_t go_on(const servo_run_cfg_t *c)
{
    ready(c);
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 400 && hl_state() == SERVO_RUN_ST_STEPS; ++i) {
        ra_ms(20u);
    }
    return hl_state();
}

/** @brief To the next ask, or the end.  @param a receives it
 *  @return whether one waits */
static bool to_ask(servo_run_ask_t *a)
{
    for (int i = 0; i < 6000 && hl_state() == SERVO_RUN_ST_RUNNING; ++i) {
        ra_ms(50u);
    }
    return servo_run_ask(a);
}

/** @brief RUDDER AUTO's word for a write.  @return it */
static const char *ra_write(void)
{
    return ui_servo_str(servo_rauto_phase_str(SERVO_RAUTO_PH_WRITE));
}

/** @brief LIMIT RUN's.  @return it */
static const char *lim_write(void)
{
    return ui_servo_str(SERVO_STR_L_PH_WRITE);
}

TEST_CASE(the_first_move_waits_for_the_answer_and_the_run_goes_on)
{
    static const servo_run_kind_t k_kind[2] = { SERVO_RUN_RAUTO,
                                                SERVO_RUN_LIMIT };
    for (int i = 0; i < 2; ++i) {
        caller_up();
        servo_run_cfg_t c = cfg_of(k_kind[i]);
        c.ask_move = true;
        servo_run_ask_t a;
        CHECK(!servo_run_ask(&a));
        CHECK_EQ(go_on(&c), SERVO_RUN_ST_RUNNING);
        CHECK(to_ask(&a));
        CHECK_EQ(hl_state(), SERVO_RUN_ST_ASKING);
        CHECK_EQ(a.kind, SERVO_ASK_MOVE);
        CHECK(a.left_ms > 29000u && a.left_ms <= SERVO_ASK_MS);
        CHECK_EQ(a.move.from_us, 1500u);
        CHECK_EQ(a.move.to_us, 1600u);
        CHECK_EQ(ra.cmd, 1600u);
        CHECK(fabsf(a.move.deg) > 3.0f && fabsf(a.move.deg) < 9.0f);
        CHECK_EQ(a.move.grav[1].state, SERVO_GRAV_NONE);    /* the AS5600 */
        ra_ms(5000u);
        CHECK_EQ(hl_state(), SERVO_RUN_ST_ASKING);
        CHECK(ra.armed);
        CHECK_EQ(ra.disarms, 0u);           /* no session yet: no write */
        CHECK(!servo_run_answer(SERVO_ASK_SERVO, true));
        CHECK(servo_run_answer(SERVO_ASK_MOVE, true));
        CHECK(!servo_run_answer(SERVO_ASK_MOVE, true));
        CHECK_EQ(hl_state(), SERVO_RUN_ST_RUNNING);
        to_done();
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK(r.verdict == SERVO_RUN_V_PASS || r.verdict == SERVO_RUN_V_FREE
              || r.verdict == SERVO_RUN_V_FOUND);
        CHECK_EQ(r.code, SERVO_RUN_C_NONE);
        given_back();
    }
}

TEST_CASE(an_ask_that_is_not_answered_with_yes_ends_the_run)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (int e = 0; e < 5; ++e) {
            caller_up();
            servo_run_cfg_t c = cfg_of((servo_run_kind_t)kind);
            c.ask_move = true;
            CHECK_EQ(go_on(&c), SERVO_RUN_ST_RUNNING);
            servo_run_ask_t a;
            CHECK(to_ask(&a));
            servo_run_code_t code = SERVO_RUN_C_DECLINED;
            servo_run_verdict_t v = SERVO_RUN_V_STOPPED;
            switch (e) {
            case 0:
                CHECK(servo_run_answer(SERVO_ASK_MOVE, false));
                break;
            case 1:
                code = SERVO_RUN_C_NO_ANSWER;
                ra_ms(a.left_ms - 100u);
                CHECK_EQ(hl_state(), SERVO_RUN_ST_ASKING);
                ra_ms(200u);
                break;
            case 2:
                code = SERVO_RUN_C_STOP;
                CHECK(servo_run_stop());
                break;
            case 3:                         /* the panel's own STOP */
                code = SERVO_RUN_C_STOP;
                rig_stop(true);
                servo_screen_stop_pressed(true);
                servo_screen_cancel_arm();
                break;
            default:                        /* a stop nobody pressed */
                code = SERVO_RUN_C_BENCH_STOP;
                v = SERVO_RUN_V_ABORTED;
                rig_stop(true);
                servo_screen_cancel_arm();
                break;
            }
            CHECK(!servo_screen_rauto_running());
            CHECK(!servo_screen_limit_running());
            CHECK(!servo_run_ask(NULL));
            CHECK(!servo_run_answer(SERVO_ASK_MOVE, true));
            to_done();
            all_off();
            servo_run_result_t r;
            CHECK(servo_run_result(&r));
            CHECK_EQ(r.verdict, v);
            CHECK_EQ(r.code, code);
            CHECK(r.why[0] != '\0');
            CHECK(!r.ident.known);          /* never read, never written */
            rig_stop(false);
            ra_ms(200u);
            given_back();
        }
    }
}

TEST_CASE(a_servo_that_is_not_the_expected_one_waits_before_the_write)
{
    /* The first run gives the servo as it stands. */
    caller_up();
    servo_run_cfg_t c = cfg_of(SERVO_RUN_RAUTO);
    CHECK_EQ(go_on(&c), SERVO_RUN_ST_RUNNING);
    to_done();
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_PASS);
    CHECK(r.ident.known && r.ident.range);
    CHECK_EQ(r.ident.family, SERVO_LIMRUN_FAM_KST);
    CHECK(r.values.throws && r.values.ends);
    CHECK_NEAR(r.values.throw_deg[0], 18.3f, 0.6f);
    CHECK_NEAR(r.values.throw_deg[1], 21.7f, 0.6f);
    CHECK(r.values.end_us[0] < 1500u && r.values.end_us[1] > 1500u);
    CHECK(r.values.free_ma[0] > 0u);
    CHECK(!r.values.draw);
    given_back();
    /* The same servo: no ask.  Then one value off, and the label of another
     * maker: the ask names it. */
    static const struct {
        int         add;            /* on the first value  */
        uint8_t     drive;          /* 0 as read           */
        const char *id;             /* the label           */
        uint8_t     diff;           /* what the ask names  */
    } t[] = {
        { 0, 0u, "KST_X10-0000A", 0u },
        { 1, 0u, "KST_X10-0000A", SERVO_DIFF_RANGE },
        { 0, 1u, "KST_X10-0000A", SERVO_DIFF_MODEL },
        { 0, 0u, "HITEC_D485HW-00001", SERVO_DIFF_MODEL },
        { 0, 0u, "hitec_d485hw-00001", SERVO_DIFF_MODEL },
    };
    const servo_ident_t is = r.ident;
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        uint8_t keep[KST_REG_COUNT];        /* the servo as it is left */
        memcpy(keep, g_rig.sim.reg, sizeof(keep));
        caller_up();
        memcpy(g_rig.sim.reg, keep, sizeof(keep));
        memcpy(g_rig.sim.acting, keep, sizeof(keep));
        c = cfg_of(SERVO_RUN_RAUTO);
        c.compare = true;
        c.want = is;
        c.want.value[0] = (uint16_t)(c.want.value[0] + t[i].add);
        if (t[i].drive != 0u) {
            CHECK_EQ(is.drive, 2u);         /* the rig's servo has it ON */
            c.want.drive = t[i].drive;
        }
        snprintf(c.servo_id, sizeof(c.servo_id), "%s", t[i].id);
        CHECK_EQ(go_on(&c), SERVO_RUN_ST_RUNNING);
        servo_run_ask_t a;
        const bool asks = to_ask(&a);
        CHECK_EQ(asks, t[i].diff != 0u);
        CHECK_EQ(a.diff, t[i].diff);
        if (asks) {
            CHECK_EQ(a.kind, SERVO_ASK_SERVO);
            CHECK(a.is.known);
            CHECK(!ra.armed);
            memcpy(keep, g_rig.sim.reg, sizeof(keep));
            CHECK(servo_run_answer(SERVO_ASK_SERVO, false));
            to_done();
            all_off();
            CHECK(memcmp(keep, g_rig.sim.reg, sizeof(keep)) == 0);
            CHECK(servo_run_result(&r));
            CHECK_EQ(r.code, SERVO_RUN_C_DECLINED);
        } else {
            CHECK(servo_run_result(&r));
            CHECK_EQ(r.verdict, SERVO_RUN_V_PASS);
        }
        given_back();
    }
}

/* An error while the comparison waits: every output goes off at once and
 * not after the 30s, and nothing is written. */
TEST_CASE(an_error_while_the_comparison_waits_ends_the_run_at_once)
{
    static const servo_run_code_t k_code[5] = {
        SERVO_RUN_C_SUPPLY_OFF, SERVO_RUN_C_SUPPLY_LOST,
        SERVO_RUN_C_SUPPLY_TRIP, SERVO_RUN_C_SUPPLY_OFF, SERVO_RUN_C_PROG,
    };
    for (int i = 0; i < 10; ++i) {
        const int e = i % 5;
        caller_up();
        servo_run_cfg_t c = cfg_of(i < 5 ? SERVO_RUN_RAUTO : SERVO_RUN_LIMIT);
        c.compare = true;
        c.program = i >= 5;
        snprintf(c.servo_id, sizeof(c.servo_id), "HITEC_D485HW-00001");
        CHECK_EQ(go_on(&c), SERVO_RUN_ST_RUNNING);
        servo_run_ask_t a;
        CHECK(to_ask(&a));
        CHECK_EQ(a.kind, SERVO_ASK_SERVO);
        CHECK_EQ(a.diff, SERVO_DIFF_MODEL);
        ra_pd_reading(true);
        ra_ms(500u);
        CHECK_EQ(hl_state(), SERVO_RUN_ST_ASKING);
        uint8_t reg[KST_REG_COUNT];
        memcpy(reg, g_rig.sim.reg, sizeof(reg));
        supply_state_t st;
        memset(&st, 0, sizeof(st));
        st.online = e == 2;
        st.trip = e == 2 ? 1u : 0u;
        st.samples = 1u;
        st.taken_ms = g_rig.ms;
        st.stamped = true;
        switch (e) {
        case 0: ra_pd_reading(false); break;
        case 1:
        case 2: servo_screen_supply(&st); break;
        case 3: ra.rail_dead = true; break;     /* the meter alone */
        default: rig_port_fresh(); break;       /* the IOmcu starts */
        }
        ra_ms(300u);
        CHECK(!servo_run_ask(NULL));
        CHECK(!servo_screen_rauto_running());
        CHECK(!servo_screen_limit_running());
        to_done();
        all_off();
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, SERVO_RUN_V_ABORTED);
        if (r.code != k_code[e]) {
            T_FAIL("run %d: code %d", i, (int)r.code);
        }
        CHECK(memcmp(reg, g_rig.sim.reg, sizeof(reg)) == 0);
        given_back();
    }
}

TEST_CASE(the_family_is_read_from_the_servo)
{
    for (int kind = 0; kind < 2; ++kind) {
        caller_up();
        servo_run_cfg_t c = cfg_of((servo_run_kind_t)kind);
        c.family = SERVO_RUN_FAMILY_READ;
        CHECK_EQ(go_on(&c), SERVO_RUN_ST_RUNNING);
        to_done();
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.code, SERVO_RUN_C_NONE);
        CHECK_EQ(r.ident.family, SERVO_LIMRUN_FAM_KST);
        given_back();
    }
}

/* The servo of one run is none of the next one's: a run on OUTPUTS reads no
 * servo and tells none. */
TEST_CASE(a_run_that_reads_no_servo_tells_none)
{
    static const bool k_reads[3] = { true, false, true };
    for (int i = 0; i < 3; ++i) {
        caller_up();
        servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
        if (!k_reads[i]) {
            c.port = 0u;
            ra.outputs = true;
            servo_screen_set_pins(1u << 5, true);
            settings_set(SET_INA_W(0), (float)SENS_W_RAIL_A);
            run_probe(&person);
        }
        CHECK_EQ(go_on(&c), SERVO_RUN_ST_RUNNING);
        to_done();
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.code, SERVO_RUN_C_NONE);
        CHECK_EQ(r.ident.known, k_reads[i]);
        CHECK_EQ(r.ident.range, k_reads[i]);
        given_back();
    }
}

/* A write under way when the run ends may have landed in part: the values
 * are not known, the servo is. */
TEST_CASE(the_values_are_not_known_from_a_write_to_its_read_back)
{
    static const char *(*const k_phase[2])(void) = { ra_write, lim_write };
    for (int i = 0; i < 3; ++i) {
        caller_up();
        servo_run_cfg_t c = cfg_of(i < 2 ? SERVO_RUN_RAUTO : SERVO_RUN_LIMIT);
        c.program = c.set_pulses = i == 2;
        c.reserve_pct = i == 0 ? 10u : 0u;      /* with one, the pulses are
                                                   the first write */
        CHECK_EQ(go_on(&c), SERVO_RUN_ST_RUNNING);
        servo_run_status_t st;
        do {
            ra_ms(1u);
            servo_run_status(&st);
        } while (st.state == SERVO_RUN_ST_RUNNING
                 && strcmp(st.phase, k_phase[i / 2]()) != 0);
        CHECK_EQ(st.state, SERVO_RUN_ST_RUNNING);
        CHECK(servo_run_stop());
        to_done();
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.code, SERVO_RUN_C_STOP);
        CHECK(r.ident.known);
        CHECK(!r.ident.range);
        given_back();
    }
}

TEST_CASE(a_limit_run_asks_for_no_first_move_without_an_angle)
{
    caller_up();
    servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
    c.ask_move = true;
    ra.enc = false;
    const servo_test_enc_t none = { .valid = false, .taken_ms = g_rig.ms };
    servo_screen_encoder(&none);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    CHECK(hl_lists(TR(RA_NO_ANGLE)));
    CHECK_EQ(hl_refusals(false), 1);
    given_back_from(true);
}

int main(void)
{
    RUN(the_first_move_waits_for_the_answer_and_the_run_goes_on);
    RUN(an_ask_that_is_not_answered_with_yes_ends_the_run);
    RUN(a_servo_that_is_not_the_expected_one_waits_before_the_write);
    RUN(an_error_while_the_comparison_waits_ends_the_run_at_once);
    RUN(the_family_is_read_from_the_servo);
    RUN(a_run_that_reads_no_servo_tells_none);
    RUN(the_values_are_not_known_from_a_write_to_its_read_back);
    RUN(a_limit_run_asks_for_no_first_move_without_an_angle);
    return test_summary("servo_run_ask");
}
