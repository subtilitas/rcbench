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
#include "supply_screen.h"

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
    supply_screen_claim(SUPPLY_BY_SUPPLY);  /* an output on that nobody owns
                                             * would go off with SERVO */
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

/** @brief The KST programmer beside the Hitec one, its line silent. */
static void with_kst(void)
{
    kst_far_fresh();
    hlp.each_ms = kst_far_ms;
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
    CHECK(!hlp.armed);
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
    CHECK(!hlp.pd_out);
    CHECK(!hlp.armed);
    CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.code, SERVO_RUN_C_DECLINED);
}

/** @brief The warning of the list before the start.
 *  @param out receives its text, "" for none
 *  @return the refusals beside it */
static unsigned warning(char out[176])
{
    servo_run_why_t w[SERVO_RUN_WHY_MAX];
    const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
    unsigned hard = 0u;
    out[0] = '\0';
    for (size_t i = 0; i < n; ++i) {
        if (w[i].warn) {
            CHECK_EQ(i, n - 1u);
            CHECK(!w[i].by_start);
            CHECK_STR_EQ(w[i].part, "RANGE");
            snprintf(out, 176u, "%s", w[i].why);
        } else {
            hard += w[i].by_start ? 0u : 1u;
        }
    }
    return hard;
}

/* The family is not known before the read: that a Hitec servo would be
 * refused after it stands in the list as a warning, and refuses nothing. */
TEST_CASE(a_range_a_later_family_does_not_fit_is_a_warning)
{
    static const struct {
        const char *id;
        uint16_t    lo, hi;
        uint8_t     family;
        unsigned    hard;           /* refusals                      */
        unsigned    need[2];        /* the warning's pulses, 0 none  */
    } t[] = {
        { "OWN-00001", 1000u, 2000u, SERVO_RUN_FAMILY_READ, 0u,
          { 850u, 2150u } },
        { "OWN-00001", 900u, 2100u, SERVO_RUN_FAMILY_READ, 0u,
          { 850u, 2150u } },
        { "OWN-00001", 850u, 2150u, SERVO_RUN_FAMILY_READ, 0u, { 0u, 0u } },
        { "HITEC-00001", 1000u, 2000u, SERVO_RUN_FAMILY_READ, 1u,
          { 900u, 2100u } },
        { "OWN-00001", 1000u, 2000u, SERVO_LIMRUN_FAM_KST, 0u, { 0u, 0u } },
    };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        servo_run_cfg_t c = family_cfg();
        with_kst();
        snprintf(c.servo_id, sizeof(c.servo_id), "%s", t[i].id);
        c.family = t[i].family;
        c.profile = (servo_run_profile_t){ true, 0u, t[i].lo, 1500u, t[i].hi,
                                           50u };
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        hl_ms(200u);
        char is[176], want[176] = "";
        CHECK_EQ(warning(is), t[i].hard);
        if (t[i].need[0] != 0u) {
            snprintf(want, sizeof(want), TR(SV_RUN_WARN_FAMILY), t[i].need[0],
                     t[i].need[1]);
        }
        CHECK_STR_EQ(is, want);
        servo_run_release();
        hl_ms(2000u);
    }
}

/* The label as a person types it, in lower case: its maker first. */
TEST_CASE(a_lower_case_label_names_its_maker)
{
    servo_run_cfg_t c = family_cfg();
    with_kst();
    snprintf(c.servo_id, sizeof(c.servo_id), "hitec-00001");
    goes(&c);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_PASS);
    CHECK_EQ(kst_far_starts(), 0u);
    servo_run_release();
    hl_ms(2000u);
    CHECK(!servo_run_own());
}

/* Without a supply the bench switches a KST and a classic Hitec servo
 * cannot enter programming: the D series alone is tried after the first. */
TEST_CASE(without_a_switched_supply_the_d_series_alone_is_tried_next)
{
    static const struct {
        bool        pd;             /* a PD mini feeds the servo */
        const char *id;
        uint8_t     n;
        uint8_t     more[2];
    } t[] = {
        { true, "OWN-00001", 2u,
          { SERVO_LIMRUN_FAM_HITEC_D, SERVO_LIMRUN_FAM_HITEC_C } },
        { true, "HITEC-00001", 2u,
          { SERVO_LIMRUN_FAM_HITEC_C, SERVO_LIMRUN_FAM_KST } },
        { false, "OWN-00001", 1u, { SERVO_LIMRUN_FAM_HITEC_D, 0u } },
        { false, "HITEC-00001", 0u, { 0u, 0u } },
    };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        hl_fresh(t[i].pd);
        bool pd;
        uint8_t more[2];
        CHECK_EQ(run_probe_more(t[i].id, &pd, more), t[i].n);
        CHECK_EQ(pd, t[i].pd);
        CHECK(memcmp(more, t[i].more, sizeof(more)) == 0);
    }
}

/* The first programmer is ended where the run goes over to the next one,
 * and where it ends on the way there: the voltage on its page is the
 * person's again. */
TEST_CASE(the_first_programmer_is_ended_however_the_run_goes_on)
{
    for (int off = 0; off < 2; ++off) {
        servo_run_cfg_t c = family_cfg();
        settings_set(SET_SERVO_PROG_V, 6.0f);
        with_kst();
        snprintf(c.servo_id, sizeof(c.servo_id), "OWN-00001");
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        hl_ms(200u);
        CHECK_EQ(hl_refusals(true), 0);
        hl_press(false);
        hl_ms(2100u);
        hl_lift();
        for (int i = 0; i < 20000 && kst_far_page_mv() == 6000u; ++i) {
            hl_ms(1u);
        }
        CHECK_EQ(kst_far_page_mv(), 5000u);     /* the run's session */
        for (int i = 0; i < 20000 && kst_far_starts() < 2u; ++i) {
            hl_ms(1u);
        }
        /* Its LEAVE runs.  The PD mini's output goes off here, or not: the
         * next CONNECT is refused with it off. */
        if (off == 1) {
            hlp.pd_out = false;
            hlp.pd_stays_off = true;
        }
        for (int i = 0; i < 6000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
            hl_ms(100u);
        }
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, off == 1 ? SERVO_RUN_V_ABORTED
                                     : SERVO_RUN_V_PASS);
        CHECK_EQ(kst_far_page_mv(), 6000u);
        CHECK(!kst_far_busy());
        CHECK(!hlp.armed);
        servo_run_release();
        hl_ms(2000u);
        CHECK(!servo_run_own());
    }
}

/* A label without a maker: the KST programmer first, which finds no servo,
 * then the D series, then the classic one that answers.  Its pulses reach
 * past the profile's, which no start could know: the run refuses it once
 * the person let it go on, and the port the ask waited in is given back. */
TEST_CASE(a_servo_refused_after_go_on_gives_the_port_back)
{
    for (int limits = 0; limits < 2; ++limits) {
        servo_run_cfg_t c = family_cfg();
        with_kst();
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
        CHECK(!hlp.armed);
        CHECK(!hitec_panel_holds_port());
        CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
        CHECK(limits == 0 || !hlp.pd_out);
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
        if (servo_run_own() || hlp.pd_out || hlp.armed
            || hitec_prog_state(model()) != HITEC_PROG_PWM) {
            T_FAIL("%ums, ran %d: own %d, supply %d, armed %d, programmer %d",
                   (unsigned)at, ran, servo_run_own(), hlp.pd_out, hlp.armed,
                   (int)hitec_prog_state(model()));
        }
    }
}

int main(void)
{
    RUN(a_classic_servo_is_found_after_the_d_series_did_not_answer);
    RUN(another_model_and_another_unit_are_asked_about);
    RUN(a_range_a_later_family_does_not_fit_is_a_warning);
    RUN(a_lower_case_label_names_its_maker);
    RUN(without_a_switched_supply_the_d_series_alone_is_tried_next);
    RUN(the_first_programmer_is_ended_however_the_run_goes_on);
    RUN(a_servo_refused_after_go_on_gives_the_port_back);
    RUN(a_callers_stop_at_any_time_gives_the_port_back);
    return test_summary("servo_run_family");
}
