/**
 * @file test_servo_run_family.c
 * @brief servo_run.h with the family read from the servo, on the Hitec
 *        bench (hitec_limit_panel_rig.h): a classic servo behind a label
 *        that names Hitec.
 *
 * The failures this is about: a run that ends because the first programmer
 * found no servo; the first programmer's session left open; the HITEC
 * page's series changed; a servo of another model written without an ask.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_limit_panel_rig.h"

/* The caller's rig has names of the Hitec one's. */
#define hl_fresh run_hl_fresh
#define hl_tick run_hl_tick
#include "servo_run_rig.h"
#undef hl_fresh
#undef hl_tick

#include "kst_far.h"
#include "settings.h"

/** @brief LIMIT RUN that programs, on the rig's port, the classic servo on
 *         it. */
static servo_run_cfg_t family_cfg(void)
{
    hl_fresh(true);
    servo_hs5645();
    g_drv.d_silent = true;
    servo_screen_set_armed(false);
    disarm();
    hl_ms(200u);
    scr->leave();
    hl_ms(200u);
    run_hl_fresh();
    scr = &hl_screen;
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = SERVO_RUN_LIMIT;
    c.port = 1u + CH;
    snprintf(c.servo_id, sizeof(c.servo_id), "HITEC-00001");
    c.family = SERVO_RUN_FAMILY_READ;
    c.program = true;
    return c;
}

/** @brief @p c held to its start, then to its next ask or its end. */
static void goes(const servo_run_cfg_t *c)
{
    CHECK_EQ(servo_run_configure(c), SERVO_RUN_CFG_OK);
    hl_ms(200u);
    CHECK_EQ(hl_refusals(true), 0);
    hl_press(false);
    hl_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 6000 && hl_state() != SERVO_RUN_ST_DONE
                    && hl_state() != SERVO_RUN_ST_ASKING; ++i) {
        hl_ms(100u);
    }
}

TEST_CASE(a_classic_servo_is_found_after_the_d_series_did_not_answer)
{
    const servo_run_cfg_t c = family_cfg();
    goes(&c);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_PASS);
    CHECK_EQ(r.ident.family, SERVO_LIMRUN_FAM_HITEC_C);
    CHECK_STR_EQ(r.ident.model, "HS-5645MG");
    CHECK_EQ(strlen(r.ident.unit), 7u);
    CHECK(r.ident.range);
    CHECK(r.values.ends);
    CHECK(g_drv.eeprom[0x14] < 162u || g_drv.eeprom[0x13] < 194u);
    CHECK_EQ(hitec_prog_series(model()), (uint8_t)HITEC_D);
    servo_run_release();
    hl_ms(2000u);
    CHECK(!servo_run_own());
    CHECK(!hl.armed);
}

TEST_CASE(another_model_and_another_unit_are_asked_about)
{
    servo_run_cfg_t c = family_cfg();
    c.compare = true;
    c.want.known = true;
    c.want.family = (uint8_t)SERVO_LIMRUN_FAM_HITEC_C;
    snprintf(c.want.model, sizeof(c.want.model), "HS-7955TG");
    snprintf(c.want.unit, sizeof(c.want.unit), "0000000");
    const uint8_t was[2] = { g_drv.eeprom[0x13], g_drv.eeprom[0x14] };
    goes(&c);
    servo_run_ask_t a;
    CHECK(servo_run_ask(&a));
    CHECK_EQ(a.kind, SERVO_ASK_SERVO);
    CHECK_EQ(a.diff, SERVO_DIFF_MODEL | SERVO_DIFF_ID);
    CHECK_STR_EQ(a.is.model, "HS-5645MG");
    CHECK(servo_run_answer(SERVO_ASK_SERVO, false));
    for (int i = 0; i < 100 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        hl_ms(100u);
    }
    CHECK_EQ(g_drv.eeprom[0x13], was[0]);
    CHECK_EQ(g_drv.eeprom[0x14], was[1]);
    CHECK(!hl.pd_out);
    CHECK(!hl.armed);
    CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.code, SERVO_RUN_C_DECLINED);
}

/* A label without a maker: the KST programmer first, which finds no servo,
 * then the D series, then the classic one that answers.  Its pulses reach
 * past the profile's, which no start could know: the run refuses it once
 * the person let it go on, and the port the ask waited in is given back. */
TEST_CASE(a_servo_refused_after_go_on_gives_the_port_back)
{
    for (int limits = 0; limits < 2; ++limits) {
        servo_run_cfg_t c = family_cfg();
        kst_far_fresh();
        hl.each_ms = kst_far_ms;
        snprintf(c.servo_id, sizeof(c.servo_id), "OWN_ONE-00001");
        c.compare = true;
        c.want.known = true;
        c.want.family = (uint8_t)SERVO_LIMRUN_FAM_HITEC_C;
        snprintf(c.want.model, sizeof(c.want.model), "HS-7955TG");
        if (limits == 1) {
            c.profile = (servo_run_profile_t){ true, 0u, 1000u, 1500u, 2000u,
                                               50u };
        }
        goes(&c);
        CHECK_EQ(hl_state(), SERVO_RUN_ST_ASKING);
        CHECK(kst_far_starts() > 0u);
        CHECK(!kst_far_busy());
        CHECK(hitec_prog_state(model()) != HITEC_PROG_PWM);
        CHECK(servo_run_answer(SERVO_ASK_SERVO, true));
        for (int i = 0; i < 6000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
            hl_ms(100u);
        }
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, limits == 1 ? SERVO_RUN_V_FAIL
                                        : SERVO_RUN_V_PASS);
        CHECK_EQ(r.ident.family, SERVO_LIMRUN_FAM_HITEC_C);
        CHECK(!hl.armed);
        CHECK(!hitec_panel_holds_port());
        CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
        CHECK(limits == 0 || !hl.pd_out);
        servo_run_release();
        hl_ms(2000u);
        CHECK(!servo_run_own());
    }
}

/* The caller's STOP at any time of the run, no STOP latched: the port comes
 * back, the outputs are off and the configuration ends. */
TEST_CASE(a_callers_stop_at_any_time_gives_the_port_back)
{
    for (uint32_t at = 0u; at <= 40000u; at += 1300u) {
        const servo_run_cfg_t c = family_cfg();
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        hl_ms(200u);
        hl_press(false);
        hl_ms(2100u);
        hl_lift();
        hl_ms(at);
        if (at + 1300u > 40000u) {          /* and one in the first write */
            servo_run_status_t st;
            do {
                hl_ms(10u);
                servo_run_status(&st);
            } while (st.state == SERVO_RUN_ST_RUNNING
                     && strcmp(st.phase,
                               ui_servo_str(SERVO_STR_L_PH_WRITE)) != 0);
            CHECK_EQ(st.state, SERVO_RUN_ST_RUNNING);
            hl_ms(100u);
        }
        const bool ran = servo_run_stop();
        for (int i = 0; i < 300 && hl_state() != SERVO_RUN_ST_DONE
                        && hl_state() != SERVO_RUN_ST_IDLE; ++i) {
            hl_ms(100u);
        }
        servo_run_release();
        for (int i = 0; i < 100 && servo_run_own(); ++i) {
            hl_ms(100u);
        }
        if (servo_run_own() || hl.pd_out || hl.armed
            || hitec_prog_state(model()) != HITEC_PROG_PWM) {
            T_FAIL("%ums, ran %d: own %d, supply %d, armed %d, programmer %d",
                   (unsigned)at, ran, servo_run_own(), hl.pd_out, hl.armed,
                   (int)hitec_prog_state(model()));
        }
    }
}

int main(void)
{
    RUN(a_classic_servo_is_found_after_the_d_series_did_not_answer);
    RUN(another_model_and_another_unit_are_asked_about);
    RUN(a_servo_refused_after_go_on_gives_the_port_back);
    RUN(a_callers_stop_at_any_time_gives_the_port_back);
    return test_summary("servo_run_family");
}
