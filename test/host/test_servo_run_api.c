/**
 * @file test_servo_run_api.c
 * @brief servo_run.h with RUDDER AUTO and LIMIT RUN on the bench's own
 *        port, called without a SERVO screen (servo_rauto_kst_rig.h,
 *        servo_run_rig.h).
 *
 * The failures this is about: a start without a completed hold on what is
 * in force; a configuration taken in part; a run that goes on after a STOP,
 * SAFE, an error, a lost link or a lost angle in any of its phases, or that
 * leaves an output on; two runs at once; a person's settings changed by a
 * run with values of its own.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_kst_rig.h"
#include "servo_run_rig.h"

#include "servo_active.h"
#include "servo_node_target.h"

/** @brief The person's values before the configuration. */
static run_probe_t person;

/** @brief The bench SAFE, the caller in front of it, the person's values
 *         marked and photographed. */
static void caller_up(void)
{
    ra_setup(true, true);
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_SERVO_TARGET, 0.0f);
    settings_set(SET_INA_W(0), (float)SENS_W_PORT_1);
    go(SERVO_FN_HUB);
    run_probe_mark();
    CHECK(servo_active_set("OWN_ONE-00001", SERVO_ACTIVE_PICK, false));
    ra.armed = false;
    servo_screen_set_armed(false);
    ra_ms(200u);
    scr->leave();
    ra_ms(200u);
    hl_fresh();
    scr = &hl_screen;
    ra.disarms = ra.arms = ra.offs = 0u;
    run_probe(&person);
}

/** @brief LIMIT RUN is to program (SEARCH+PROG). */
static bool to_program;

/** @brief A configuration of @p kind for the rig's port. */
static servo_run_cfg_t cfg_of(servo_run_kind_t kind)
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = kind;
    c.port = 1u + RIG_PORT;
    snprintf(c.servo_id, sizeof(c.servo_id), "KST_X10-0000A");
    c.supply_mv = 5000u;
    if (kind == SERVO_RUN_RAUTO) {
        c.goal_deg[0] = 18.3f;
        c.goal_deg[1] = 21.7f;
        c.reserve_pct = 10u;
        c.tol_deg = 0.5f;
        c.length_mm = 40.0f;
    }
    c.angle = (servo_run_angle_t){ true, (uint8_t)SERVO_ANGLE_AS5600, 0u,
                                   false };
    /* LIMIT RUN searches inside PULSE MIN and MAX, which have to hold the
     * servo's own pulses. */
    c.profile = (servo_run_profile_t){ true, 0u, 1000u, 1500u, 2000u, 50u };
    if (kind == SERVO_RUN_LIMIT) {
        c.program = to_program;
        c.profile.min_us = 800u;
        c.profile.max_us = 2200u;
    }
    return c;
}

/** @brief @p kind in force and ready: the zero taken. */
static void in_force(servo_run_kind_t kind)
{
    caller_up();
    const servo_run_cfg_t c = cfg_of(kind);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    CHECK(servo_run_own());
    ra_ms(200u);
    if (kind == SERVO_RUN_RAUTO) {
        CHECK(hl_lists(TR(RA_NO_ZERO)));
        CHECK(servo_run_zero());
        ra_ms(100u);
    }
    CHECK_EQ(hl_refusals(true), 0);
}

/** @brief The caller's 2s hold, then the steps to the run; whether it
 *         goes. */
static bool started(servo_run_kind_t kind)
{
    in_force(kind);
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 400 && hl_state() == SERVO_RUN_ST_STEPS; ++i) {
        ra_ms(20u);
    }
    return hl_state() == SERVO_RUN_ST_RUNNING;
}

/** @brief To the end of the run and of its files; 600s at most. */
static void to_done(void)
{
    for (int i = 0; i < 6000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        ra_ms(100u);
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
}

/** @brief Every output off, the bench SAFE and the port let go. */
static void all_off(void)
{
    CHECK(!ra.armed);
    CHECK(!g_rig.sup_on);
    CHECK_EQ(ra.cmd, 1500u);
    CHECK(!servo_screen_rauto_running());
    CHECK(!servo_screen_limit_running());
    CHECK(!svs_seq_busy());
}

/**
 * @brief The configuration released and the person's values back.
 * @param on the supply stays on: the person switched it on, and no run did
 *           anything with it
 */
static void given_back_from(bool on)
{
    servo_run_release();
    for (int i = 0; i < 200 && servo_run_own(); ++i) {
        ra_ms(50u);
    }
    CHECK(!servo_run_own());
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
    if (on) {
        CHECK(g_rig.sup_on);
        CHECK(!ra.armed);
        return;
    }
    all_off();
}

/** @brief given_back_from() after a run: every output off. */
static void given_back(void)
{
    given_back_from(false);
}

/* Both runs from the configuration to the files, no SERVO screen in front:
 * the goals, the servo's folder and the names of the files are the
 * configuration's, the person's values stand after it. */
TEST_CASE(a_caller_without_a_screen_runs_both_to_their_files)
{
    static const servo_run_kind_t k_kind[2] = { SERVO_RUN_RAUTO,
                                                SERVO_RUN_LIMIT };
    for (int i = 0; i < 2; ++i) {
        CHECK(started(k_kind[i]));
        servo_run_result_t r;
        CHECK(!servo_run_result(&r));
        CHECK_EQ(r.verdict, SERVO_RUN_V_NONE);
        servo_run_status_t st;
        servo_run_status(&st);
        CHECK_EQ(st.kind, k_kind[i]);
        CHECK(st.own);
        CHECK(st.phase[0] != '\0');
        to_done();
        CHECK(servo_run_result(&r));
        if (r.verdict != SERVO_RUN_V_PASS && r.verdict != SERVO_RUN_V_FREE
            && r.verdict != SERVO_RUN_V_FOUND) {
            T_FAIL("run %d: verdict %d, %s", i, (int)r.verdict, r.why);
        }
        CHECK_STR_EQ(r.why, "");
        CHECK_EQ(r.files, SERVO_RUN_F_WRITTEN);
        CHECK(strstr(r.csv, "007.CSV") != NULL);
        CHECK(strstr(r.txt, "007.TXT") != NULL);
        CHECK_EQ(ra.opens_csv, 1u);
        CHECK_EQ(ra.ends, 1u);
        CHECK(strstr(ra.report, "KST_X10-0000A") != NULL);
        CHECK(strstr(ra.report, "OWN_ONE") == NULL);
        if (i == 0) {
            CHECK(strstr(ra.report, "18.3") != NULL);
            CHECK(strstr(ra.report, "21.7") != NULL);
        }
        given_back();
    }
}

/** @brief A new hold of the caller's on @p h, its 2s complete. */
static void held(ui_hold_t *h)
{
    memset(h, 0, sizeof(*h));
    servo_run_press(h, TX_HOLD_HINT_TEST, false);
    for (int i = 0; i < 200 && !ui_hold_tick(h, 0.02f); ++i) {
    }
    CHECK(h->fired);
}

/* A start needs the hold servo_run_press() began, on this configuration,
 * its 2s complete and the finger still on it, once.  Nothing else arms:
 * not the configuration, not a frame, not a foreign, short, spent, lifted
 * or older hold. */
TEST_CASE(no_start_without_a_completed_hold)
{
    in_force(SERVO_RUN_RAUTO);
    ra_ms(5000u);
    CHECK_EQ(ra.arms, 0u);
    CHECK_EQ(servo_run_start(NULL), SERVO_RUN_NO_HOLD);
    CHECK_EQ(servo_run_start(&hl_hold), SERVO_RUN_NO_HOLD);
    /* A hold filled in by hand, and one begun past servo_run_press(). */
    ui_hold_t own;
    memset(&own, 0, sizeof(own));
    own.down = own.fired = true;
    own.held_s = UI_HOLD_S;
    own.nav = ui_router_navigations();
    CHECK_EQ(servo_run_start(&own), SERVO_RUN_NO_HOLD);
    memset(&own, 0, sizeof(own));
    ui_hold_begin(&own, TX_HOLD_HINT_TEST);
    for (int i = 0; i < 200; ++i) {
        (void)ui_hold_tick(&own, 0.02f);
    }
    CHECK(own.fired);
    CHECK_EQ(servo_run_start(&own), SERVO_RUN_NO_HOLD);
    /* A new press on a hold whose last firing was never let go. */
    servo_run_press(&own, TX_HOLD_HINT_TEST, false);
    CHECK(own.fired);
    CHECK_EQ(servo_run_start(&own), SERVO_RUN_NO_HOLD);
    /* 1.9s. */
    hl_press(false);
    ra_ms(1900u);
    CHECK_EQ(hl_got, -1);
    CHECK_EQ(servo_run_start(&hl_hold), SERVO_RUN_NO_HOLD);
    hl_lift();
    /* Noted, then the finger off before the start is asked. */
    held(&own);
    ui_hold_reset(&own);
    CHECK_EQ(servo_run_start(&own), SERVO_RUN_NO_HOLD);
    /* A STOP between the hold and the start. */
    held(&own);
    servo_screen_cancel_arm();
    CHECK_EQ(servo_run_start(&own), SERVO_RUN_NO_HOLD);
    /* Lost touch events between them. */
    held(&own);
    servo_run_cancel();
    CHECK_EQ(servo_run_start(&own), SERVO_RUN_NO_HOLD);
    ra_ms(200u);
    CHECK_EQ(ra.arms, 0u);
    /* The whole hold starts, and once. */
    hl_press(false);
    ra_ms(2100u);
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    CHECK_EQ(servo_run_start(&hl_hold), SERVO_RUN_NO_HOLD);
    given_back();
    /* A hold on a configuration released under it starts nothing on the
     * next one. */
    const servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    held(&own);
    servo_run_release();
    for (int i = 0; i < 100 && servo_run_own(); ++i) {
        ra_ms(20u);
    }
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    CHECK_EQ(servo_run_start(&own), SERVO_RUN_NO_HOLD);
    given_back();
}

/** @brief One change to a sound configuration, and its refusal. */
static void refused(servo_run_cfg_t c, servo_run_cfg_err_t want, int line)
{
    const servo_run_cfg_err_t got = servo_run_configure(&c);
    if (got != want) {
        T_FAIL("line %d: refused with %d, not %d", line, (int)got, (int)want);
        servo_run_release();
        ra_ms(500u);
    }
    CHECK(!servo_run_own());
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
}

/** @brief refused() of @p kind's configuration after @p change on `c`. */
#define REFUSED(kind, change, want) do {                                     \
        servo_run_cfg_t c = cfg_of(kind);                                    \
        change;                                                              \
        refused(c, want, __LINE__);                                          \
    } while (0)

/* Every field out of its range or not the kind's: the whole refused with
 * its reason, and nothing of it in force. */
TEST_CASE(a_configuration_is_refused_as_a_whole)
{
    caller_up();
    CHECK_EQ(servo_run_configure(NULL), SERVO_RUN_CFG_ARG);
    const servo_run_kind_t A = SERVO_RUN_RAUTO, L = SERVO_RUN_LIMIT,
                           T = SERVO_RUN_TEST;
    REFUSED(A, c.kind = SERVO_RUN_KINDS, SERVO_RUN_CFG_ARG);
    REFUSED(A, c.port = 0u, SERVO_RUN_CFG_PORT);
    REFUSED(A, c.port = 5u, SERVO_RUN_CFG_PORT);
    REFUSED(A, (c.node = true, c.port = 10u), SERVO_RUN_CFG_PORT);
    REFUSED(L, (c.node = true, c.port = 0u), SERVO_RUN_CFG_PORT);
    REFUSED(A, c.servo_id[3] = '/', SERVO_RUN_CFG_ID);
    REFUSED(L, memset(c.servo_id, 'A', sizeof(c.servo_id)), SERVO_RUN_CFG_ID);
    REFUSED(A, c.family = 3u, SERVO_RUN_CFG_FAMILY);
    REFUSED(L, (c.port = 0u, c.family = 1u), SERVO_RUN_CFG_FAMILY);
    REFUSED(A, c.goal_deg[0] = 0.4f, SERVO_RUN_CFG_GOALS);
    REFUSED(A, c.goal_deg[1] = 90.1f, SERVO_RUN_CFG_GOALS);
    REFUSED(A, c.goal_deg[1] = NAN, SERVO_RUN_CFG_GOALS);
    REFUSED(A, (c.goal_deg[0] = 1.0f, c.tol_deg = 0.5f), SERVO_RUN_CFG_GOALS);
    REFUSED(L, c.goal_deg[0] = 10.0f, SERVO_RUN_CFG_GOALS);
    REFUSED(A, c.reserve_pct = 51u, SERVO_RUN_CFG_RESERVE);
    REFUSED(A, c.family = 1u, SERVO_RUN_CFG_RESERVE);
    REFUSED(L, c.reserve_pct = 1u, SERVO_RUN_CFG_RESERVE);
    REFUSED(A, c.tol_deg = 0.0f, SERVO_RUN_CFG_TOL);
    REFUSED(A, c.tol_deg = 5.1f, SERVO_RUN_CFG_TOL);
    REFUSED(A, c.tol_deg = 0.55f, SERVO_RUN_CFG_TOL);
    REFUSED(L, c.tol_deg = 0.5f, SERVO_RUN_CFG_TOL);
    REFUSED(A, c.length_mm = 9.0f, SERVO_RUN_CFG_LENGTH);
    REFUSED(A, c.length_mm = 501.0f, SERVO_RUN_CFG_LENGTH);
    REFUSED(L, c.length_mm = 40.0f, SERVO_RUN_CFG_LENGTH);
    REFUSED(A, c.program = true, SERVO_RUN_CFG_MODE);
    REFUSED(L, (c.port = 0u, c.program = true), SERVO_RUN_CFG_MODE);
    REFUSED(L, (c.family = 1u, c.set_pulses = true), SERVO_RUN_CFG_MODE);
    REFUSED(A, c.supply_mv = 6000u, SERVO_RUN_CFG_SUPPLY);
    REFUSED(L, c.supply_mv = 8400u, SERVO_RUN_CFG_SUPPLY);
    REFUSED(A, c.hv = true, SERVO_RUN_CFG_HV);
    REFUSED(A, c.angle.src = 9u, SERVO_RUN_CFG_ANGLE);
    REFUSED(A, c.angle.axis = 1u, SERVO_RUN_CFG_ANGLE);
    REFUSED(A, (c.angle.src = (uint8_t)SERVO_ANGLE_NODE, c.angle.axis = 9u),
            SERVO_RUN_CFG_ANGLE);
    REFUSED(A, (c.angle.own = false, c.angle.neg = true),
            SERVO_RUN_CFG_ANGLE);
    REFUSED(A, c.profile.type = 99u, SERVO_RUN_CFG_PROFILE);
    REFUSED(A, c.profile.min_us = 1500u, SERVO_RUN_CFG_PROFILE);
    REFUSED(A, c.profile.max_us = 2600u, SERVO_RUN_CFG_PROFILE);
    REFUSED(A, c.profile.frame_hz = 49u, SERVO_RUN_CFG_PROFILE);
    REFUSED(A, c.profile.frame_hz = 500u, SERVO_RUN_CFG_PROFILE);
    REFUSED(A, c.profile.own = false, SERVO_RUN_CFG_PROFILE);
    REFUSED(T, c.supply_mv = 5000u, SERVO_RUN_CFG_SUPPLY);
    REFUSED(T, c.supply_mv = 7400u, SERVO_RUN_CFG_HV);
    REFUSED(T, (c.supply_mv = 6000u, c.hv = true), SERVO_RUN_CFG_HV);
    REFUSED(T, (c.supply_mv = 6000u, c.family = 1u), SERVO_RUN_CFG_FAMILY);
    REFUSED(T, (c.node = true, c.supply_mv = 6000u), SERVO_RUN_CFG_ID);
    REFUSED(T, (c.node = true, c.supply_mv = 6000u, c.servo_id[0] = '\0'),
            SERVO_RUN_CFG_ANGLE);
    /* The bench's side: ARMED, and a setting another part holds. */
    ra.armed = true;
    servo_screen_set_armed(true);
    REFUSED(A, (void)0, SERVO_RUN_CFG_ARMED);
    ra.armed = false;
    servo_screen_set_armed(false);
    CHECK(settings_lend(SET_RUDDER_TOL, 0.3f));
    run_probe(&person);
    REFUSED(A, (void)0, SERVO_RUN_CFG_HELD);
    settings_lend_end();
    CHECK_EQ(ra.arms, 0u);
}

/* The start is refused with the whole list: no zero, the angle silent, the
 * meter gone; the hold on it switches nothing on. */
TEST_CASE(what_blocks_is_a_list_and_a_refused_hold_switches_nothing)
{
    caller_up();
    const servo_run_cfg_t c = cfg_of(SERVO_RUN_RAUTO);
    CHECK_EQ(servo_run_blocked(NULL, 0u), 0u);      /* no run chosen */
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(100u);
    CHECK_EQ(hl_refusals(false), 1);
    CHECK(hl_lists(TR(RA_NO_ZERO)));
    ra.enc = false;
    const servo_test_enc_t none = { .valid = false, .taken_ms = g_rig.ms };
    servo_screen_encoder(&none);
    CHECK(!servo_run_zero());
    ra_ms(100u);
    CHECK(hl_lists(TR(RA_NO_ANGLE)));
    CHECK(hl_refusals(false) >= 1);
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_REFUSED);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_IDLE);
    CHECK_EQ(ra.arms, 0u);
    CHECK_EQ(ra.pd_ons, 0u);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_NOT_STARTED);
    CHECK_EQ(r.files, SERVO_RUN_F_NONE);
    {
        /* The gate's first reason that the steps do not see to. */
        servo_run_why_t w[SERVO_RUN_WHY_MAX];
        const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
        size_t k = 0u;
        while (k < n && w[k].by_start) {
            ++k;
        }
        CHECK(k < n);
        CHECK_STR_EQ(r.why, k < n ? w[k].why : "");
    }
    /* The PD mini the person left on is as it was. */
    CHECK(g_rig.sup_on);
    given_back_from(true);
}

/* LIMIT RUN on a servo whose pulses lie past PULSE MIN and MAX fails
 * before a search, with its reason, and the card has a report alone. */
TEST_CASE(a_failed_run_gives_its_reason_and_its_report_alone)
{
    caller_up();
    servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
    c.profile.min_us = 1000u;
    c.profile.max_us = 2000u;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    to_done();
    log_test_files_t f;
    memset(&f, 0, sizeof(f));
    f.state = 1;
    snprintf(f.name, sizeof(f.name), "LIMIT009.TXT");
    snprintf(f.dir, sizeof(f.dir), "Servos/KST_X10-0000A");
    servo_screen_test_files_at(&f, true);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_FAIL);
    CHECK(r.why[0] != '\0');
    CHECK_EQ(r.files, SERVO_RUN_F_WRITTEN);
    CHECK_STR_EQ(r.dir, "Servos/KST_X10-0000A");
    CHECK_STR_EQ(r.csv, "");
    CHECK_STR_EQ(r.txt, "LIMIT009.TXT");
    given_back();
}

/** @brief What goes wrong. */
typedef enum { F_STOP, F_SAFE, F_ERROR, F_LINK, F_ANGLE, F_TAP, F_CANCEL,
               F_RELEASE, F_ASLEEP, F_COUNT } fault_t;
/** @brief The faults' names. */
static const char *const k_fault[F_COUNT] = {
    "STOP", "SAFE", "error", "link", "angle", "stop()", "cancel()",
    "release()", "no tick" };

/** @brief Fault @p f now. */
static void strike(fault_t f)
{
    switch (f) {
    case F_STOP:
        rig_stop(true);
        servo_screen_cancel_arm();
        break;
    case F_SAFE:
        ra.armed = false;
        servo_screen_set_armed(false);
        break;
    case F_ERROR:                   /* the rail's meter is silent */
        ra.win_end = g_rig.ms + 10000000u;
        break;
    case F_LINK:
        servo_screen_set_link(false);
        rig_link_lost();            /* the programmer's page with it */
        break;
    case F_ANGLE: {
        ra.enc = false;
        const servo_test_enc_t none = { .valid = false,
                                        .taken_ms = g_rig.ms };
        servo_screen_encoder(&none);
        break;
    }
    case F_TAP:
        CHECK(servo_run_stop());
        CHECK(!servo_screen_rauto_running());
        CHECK(!servo_screen_limit_running());
        break;
    case F_CANCEL:
        servo_run_cancel();
        break;
    case F_RELEASE:
        servo_run_release();
        break;
    default:
        hl_asleep = true;
        break;
    }
}

/** @brief The phases a run of @p kind goes through, each once, by name.
 *  @return how many */
static int phases_of(servo_run_kind_t kind, char (*ph)[48], int max)
{
    int n = 0;
    CHECK(started(kind));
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
        ra_ms(20u);
    }
    to_done();
    given_back();
    return n;
}

/** @brief Fault @p f in phase @p ph of @p kind's run: it ends, every output
 *         off, SAFE, no ARM after it, the person's values back. */
static void struck_in(servo_run_kind_t kind, const char *ph, fault_t f)
{
    CHECK(started(kind));
    bool there = false;
    while (!there && hl_state() == SERVO_RUN_ST_RUNNING) {
        char b[48];
        hl_phase(b, sizeof(b));
        there = strcmp(b, ph) == 0;
        if (!there) {
            ra_ms(20u);
        }
    }
    CHECK(there);
    if (f == F_SAFE && !ra.armed) {
        given_back();               /* SAFE for the programmer already */
        return;
    }
    strike(f);
    const unsigned arms = ra.arms;
    /* What a phase does not need ends it where the run needs it next. */
    for (int i = 0; i < 6000 && servo_run_own()
                    && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        ra_ms(100u);
    }
    if (f != F_ERROR && f != F_ANGLE) {
        /* A caller that falls silent is noticed SERVO_RUN_IDLE_FRAMES later:
         * an ARM asked before it may still be answered, once. */
        if (ra.arms > arms + (f == F_ASLEEP ? 1u : 0u)) {
            T_FAIL("%s in %s: an ARM after it", k_fault[f], ph);
        }
    }
    if (f == F_ANGLE && kind == SERVO_RUN_LIMIT) {
        /* It reads no angle: it goes on to its end, and the servo's supply
         * stays on until the release. */
        CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
        given_back();
        return;
    }
    if (servo_screen_rauto_running() || servo_screen_limit_running()
        || ra.armed || g_rig.sup_on) {
        T_FAIL("%s in %s: running %d %d, armed %d, supply %d", k_fault[f],
               ph, servo_screen_rauto_running(),
               servo_screen_limit_running(), ra.armed, g_rig.sup_on);
    }
    all_off();
    servo_run_result_t r;
    if (f < F_RELEASE) {
        CHECK(servo_run_result(&r));
        /* LIMIT RUN reads no angle, and the way back keeps a verdict that
         * stood before it. */
        if (strcmp(ph, ui_servo_str(servo_rauto_phase_str(
                              SERVO_RAUTO_PH_RETURN))) != 0) {
            if (r.verdict != SERVO_RUN_V_ABORTED
                && r.verdict != SERVO_RUN_V_FAIL) {
                T_FAIL("%s in %s: verdict %d", k_fault[f], ph,
                       (int)r.verdict);
            }
            CHECK(r.why[0] != '\0');
        }
    }
    hl_asleep = false;
    rig_stop(false);
    servo_screen_set_link(true);
    if (f == F_LINK) {
        CHECK(rig_link_up(LINK_PROTOCOL_MINOR));
    }
    ra_ms(500u);
    CHECK(!ra.armed);
    given_back();
}

/* The same faults while the start's steps wait for ARMED: no run follows,
 * no ARM after it, and the result names no run. */
TEST_CASE(a_fault_in_the_starts_steps_leaves_no_run)
{
    for (int f = 0; f < (int)F_COUNT; ++f) {
        if (f == F_SAFE || f == F_ERROR || f == F_ANGLE) {
            continue;               /* SAFE already; no reading is due yet */
        }
        for (int kind = 0; kind < 2; ++kind) {
            in_force((servo_run_kind_t)kind);
            ra.no_arm = true;
            hl_press(false);
            ra_ms(2060u);
            hl_lift();
            CHECK_EQ(hl_got, SERVO_RUN_GO);
            CHECK_EQ(hl_state(), SERVO_RUN_ST_STEPS);
            servo_run_status_t st;
            servo_run_status(&st);
            CHECK(st.phase[0] != '\0');
            CHECK(st.step >= 1u && st.step <= st.steps);
            strike((fault_t)f);
            ra_ms(300u);
            ra.no_arm = false;      /* a late ARM would be taken now */
            ra_ms(3000u);
            all_off();
            CHECK_EQ(ra.arms, 0u);
            servo_run_result_t r;
            if (f != F_RELEASE && f != F_ASLEEP) {
                CHECK(servo_run_result(&r));
                CHECK_EQ(r.verdict, SERVO_RUN_V_NOT_STARTED);
            }
            hl_asleep = false;
            rig_stop(false);
            servo_screen_set_link(true);
            if (f == F_LINK) {
                CHECK(rig_link_up(LINK_PROTOCOL_MINOR));
            }
            ra_ms(500u);
            given_back();
        }
    }
}

/* An ARM the bench does not take: NOT_STARTED with the step that failed. */
TEST_CASE(a_step_that_fails_is_the_result)
{
    in_force(SERVO_RUN_LIMIT);
    ra.no_arm = true;
    hl_press(false);
    ra_ms(4000u);
    hl_lift();
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_NOT_STARTED);
    CHECK(r.why[0] != '\0');
    CHECK_EQ(r.files, SERVO_RUN_F_NONE);
    given_back();
}

/* LIMIT RUN with SEARCH+PROG: the servo is written, and the person's mode,
 * which is another one, stands after it. */
TEST_CASE(a_limit_run_that_programs_writes_the_servo)
{
    caller_up();
    servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
    c.program = true;
    ra.sv.cfg.stop_lo_us = 1150u;
    ra.sv.cfg.stop_hi_us = 1850u;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    CHECK_EQ(hl_refusals(true), 0);
    const unsigned saves = g_rig.fc.saves;
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    to_done();
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    if (r.verdict != SERVO_RUN_V_PASS) {
        T_FAIL("verdict %d: %s", (int)r.verdict, r.why);
    }
    CHECK(g_rig.fc.saves > saves);  /* the backup before the write */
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

TEST_CASE(rudder_auto_ends_safe_from_every_phase)
{
    every_fault(SERVO_RUN_RAUTO);
}

TEST_CASE(limit_run_ends_safe_from_every_phase)
{
    every_fault(SERVO_RUN_LIMIT);
}

/* STOP RUN on a 100ms grid over the read session, whose CONNECT cycles the
 * PD mini's output: 10s later it is off, and the next configuration is
 * taken. */
TEST_CASE(a_stop_anywhere_in_the_session_switches_the_pd_mini_off_for_good)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (uint32_t at = 0u; at <= 3500u; at += 100u) {
            CHECK(started((servo_run_kind_t)kind));
            ra_ms(at + 1u);
            CHECK(servo_run_stop());
            ra_ms(1000u);
            const unsigned ons = ra.pd_ons;
            ra_ms(9000u);
            if (g_rig.sup_on || ra.pd_ons != ons || ra.armed
                || kst_prog_state(M) != KST_PROG_PWM) {
                T_FAIL("kind %d stopped at %ums: supply %d, armed %d, "
                       "programmer %d", kind, (unsigned)at, g_rig.sup_on,
                       ra.armed, (int)kst_prog_state(M));
            }
            CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
            given_back();
            const servo_run_cfg_t c = cfg_of((servo_run_kind_t)kind);
            CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
            given_back();
        }
    }
}

/* The panel's STOP, latched for 3s or 15s and lifted, on a grid over a run
 * that writes: the PD mini off, the port given back once it is lifted, the
 * next configuration taken. */
TEST_CASE(the_panels_stop_anywhere_in_a_run_gives_the_port_back)
{
    to_program = true;
    for (int kind = 0; kind < 2; ++kind) {
        for (uint32_t at = 0u; at < 60000u; at += at < 3600u ? 100u : 700u) {
            CHECK(started((servo_run_kind_t)kind));
            ra_ms(at + 1u);
            if (hl_state() != SERVO_RUN_ST_RUNNING) {
                break;                      /* past the run's end */
            }
            rig_stop(true);
            servo_screen_cancel_arm();
            ra_ms((at / 100u) % 2u == 0u ? 3000u : 15000u);
            CHECK(!g_rig.sup_on);
            CHECK(!ra.armed);
            rig_stop(false);
            ra_ms(8000u);
            if (kst_prog_state(M) != KST_PROG_PWM || g_rig.sup_on) {
                T_FAIL("kind %d stopped at %ums: programmer %d, supply %d",
                       kind, (unsigned)at, (int)kst_prog_state(M),
                       g_rig.sup_on);
            }
            CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
            given_back();
        }
    }
    to_program = false;
}

/* One owner of the outputs: under the hold's steps and the run neither a
 * second start nor a second configuration is taken, and the first run goes
 * on. */
TEST_CASE(a_second_start_while_one_runs_is_refused)
{
    CHECK(started(SERVO_RUN_RAUTO));
    const unsigned arms = ra.arms;
    const servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_BUSY);
    servo_run_why_t w;
    CHECK_EQ(servo_run_blocked(&w, 1u), 1u);
    CHECK_STR_EQ(w.why, ui_servo_str(SERVO_STR_START_AUTO_RUNS));
    CHECK(!w.by_start);
    CHECK(!servo_run_zero());
    hl_press(false);
    ra_ms(2100u);
    CHECK_EQ(hl_got, SERVO_RUN_BUSY);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_RUNNING);
    CHECK_EQ(servo_run_kind(), SERVO_RUN_RAUTO);
    CHECK(ra.arms <= arms + 1u);
    given_back();
    /* A run of the screen's: the caller's configuration waits for it. */
    ra_setup(true, true);
    ra_hold_start();
    CHECK(servo_screen_rauto_running());
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_BUSY);
    CHECK(!servo_run_own());
    CHECK(servo_screen_rauto_running());
    CHECK(servo_run_stop());        /* STOP RUN is the interface's */
    CHECK(!servo_screen_rauto_running());
    ra_ms(3000u);
    CHECK(!ra.armed);
}

/* The person's settings cannot be written over while the run's are lent,
 * and the zero the run takes is not theirs; a SERVO screen entered takes
 * the outputs back before it shows, and no ARM is taken until the values
 * are the person's again. */
TEST_CASE(a_servo_screen_entered_ends_the_callers_run)
{
    CHECK(started(SERVO_RUN_RAUTO));
    ra_ms(3000u);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1 + (int)RIG_PORT);
    CHECK(settings_held(SET_RUDDER_DEFL_LO));
    CHECK(fabsf(settings_get(SET_RUDDER_DEFL_LO) - 18.3f) < 0.001f);
    scr = servo_fn_screen(SERVO_FN_LIVE);
    scr->enter();
    CHECK(!servo_screen_rauto_running());
    bool gated = false;
    for (int i = 0; i < 200 && servo_run_own(); ++i) {
        gated = gated || servo_arm_refusal() != NULL;
        ra_ms(20u);
        CHECK(!ra.armed);
    }
    CHECK(gated);
    CHECK(!servo_run_own());
    run_probe_t is;
    run_probe(&is);
    CHECK_EQ(is.fn, SERVO_FN_LIVE);
    is.fn = person.fn;
    CHECK(run_probe_same(&person, &is));
    all_off();
}

/* A SERVO screen entered in the caller's place, on a 100ms grid over the
 * read session and in the run after it: 10s later the PD mini off, the port in
 * PWM and the person's values back. */
TEST_CASE(a_servo_screen_entered_in_a_run_leaves_the_pd_mini_off)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (uint32_t at = 0u; at <= 9000u; at += at < 4000u ? 100u : 500u) {
            CHECK(started((servo_run_kind_t)kind));
            ra_ms(at + 1u);
            scr = servo_fn_screen(SERVO_FN_LIVE);
            scr->enter();
            ra_ms(10000u);
            if (g_rig.sup_on || kst_prog_state(M) != KST_PROG_PWM
                || servo_run_own()) {
                T_FAIL("kind %d entered at %ums: supply %d, port %d, own %d",
                       kind, (unsigned)at, g_rig.sup_on,
                       (int)kst_prog_state(M), servo_run_own());
            }
            run_probe_t is;
            run_probe(&is);
            is.fn = person.fn;
            CHECK(run_probe_same(&person, &is));
        }
    }
}

/* What the person sets while the values go back: the profile's list opens
 * only once it is theirs, and an axis the run did not lend is the one the
 * screen reads after it. */
TEST_CASE(an_edit_while_the_values_go_back_is_not_lost)
{
    CHECK(started(SERVO_RUN_RAUTO));
    ra_ms(500u);                    /* in the read session */
    scr = servo_fn_screen(SERVO_FN_LIVE);
    scr->enter();
    CHECK(servo_run_own());
    CHECK(!run_probe_list_opens());
    settings_set(SET_IMU_AXIS, 2.0f);
    servo_screen_set_imu_axis(2u, false);
    settings_set(SET_NOD_AXIS, 1.0f);
    servo_screen_set_node_axis(1u, false);
    /* RUDDER's ZERO, the surface off its neutral. */
    ui_router_goto(SCREEN_SERVO_RUDDER);        /* a notice needs the band */
    go(SERVO_FN_RUDDER);
    ra.sv.position_us = 1700.0f;
    ra_encoder();
    ui_router_set_alert(NULL);
    screen_tap(ZERO_X, SV_RUD_ZERO_Y);
    CHECK(servo_run_own());
    CHECK(ui_router_alert() != NULL
          && strcmp(ui_router_alert(),
                    ui_servo_str(SERVO_STR_START_BUSY)) == 0);
    ra_ms(10000u);
    CHECK(!servo_run_own());
    CHECK(run_probe_list_opens());
    run_probe_t is;
    run_probe(&is);
    CHECK(is.zero == person.zero);
    CHECK_EQ((is.flags >> 8) & 0xF, 2);
    CHECK_EQ((is.flags >> 12) & 0xF, 1);
}

/* An axis and a sign of the run's own are the screen's only until the
 * release. */
TEST_CASE(a_sources_axis_goes_back_with_the_settings)
{
    static const uint8_t k_src[2] = { SERVO_ANGLE_IMU, SERVO_ANGLE_NODE };
    for (int i = 0; i < 2; ++i) {
        caller_up();
        servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
        c.angle = (servo_run_angle_t){ true, k_src[i], 1u, true };
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        run_probe_t is;
        run_probe(&is);
        CHECK(is.flags != person.flags);
        given_back_from(true);
    }
}

/* Released, the values stay the run's until the bench is SAFE, the port in
 * PWM and the logger done; the active servo cannot change before. */
TEST_CASE(the_values_go_back_only_once_nothing_needs_them)
{
    CHECK(!servo_run_own());
    in_force(SERVO_RUN_LIMIT);
    CHECK(servo_screen_run_active());
    /* The logger. */
    servo_screen_test_logger_busy(true);
    servo_run_release();
    ra_ms(1000u);
    CHECK(servo_run_own());
    CHECK(servo_arm_refusal() != NULL);
    servo_screen_test_logger_busy(false);
    ra_ms(40u);
    CHECK(!servo_run_own());
    CHECK(servo_arm_refusal() == NULL);
    /* A bench that stays ARMED. */
    in_force(SERVO_RUN_LIMIT);
    ra.armed = true;
    ra_ms(40u);
    servo_run_release();
    servo_cmd_t cmd;
    while (servo_screen_take(&cmd)) {
    }
    for (int i = 0; i < 20; ++i) {
        servo_screen_set_armed(true);   /* the DISARM is not answered */
        servo_screen_service();
        CHECK(servo_run_own());
    }
    ra.armed = false;
    ra_ms(60u);
    CHECK(!servo_run_own());
    /* The programmer's session. */
    CHECK(started(SERVO_RUN_RAUTO));
    ra_ms(1500u);
    servo_run_release();
    bool held_seen = false;
    for (int i = 0; i < 1000 && servo_run_own(); ++i) {
        ra_ms(10u);
        const bool busy = kst_panel_holds_port();
        held_seen = held_seen || busy;
        CHECK(!busy || servo_run_own());
    }
    CHECK(held_seen);
    CHECK(!servo_run_own());
}

/* A reset of SERVO ends a configuration with nothing lent. */
TEST_CASE(a_reset_lends_nothing)
{
    in_force(SERVO_RUN_RAUTO);
    CHECK(settings_lent(SET_SERVO_TARGET));
    servo_fn_screen(SERVO_FN_LIVE)->reset();
    CHECK(!servo_run_own());
    CHECK(!settings_lent(SET_SERVO_TARGET));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
}

/* A profile past SERVO's warning: refused, unless it is the one the person
 * took through the warning. */
TEST_CASE(a_dangerous_profile_is_taken_only_when_it_is_in_force)
{
    caller_up();
    servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
    c.profile = (servo_run_profile_t){ true, 3u, 820u, 1520u, 2220u, 333u };
    refused(c, SERVO_RUN_CFG_WARNING, __LINE__);
    run_probe_profile(3, 333u);
    run_probe(&person);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    given_back_from(true);
}

/* LIMIT RUN that is to program, with nothing the bench could cycle the
 * servo's supply by: on the list, not searched instead. */
TEST_CASE(a_limit_run_that_cannot_program_is_refused)
{
    ra_setup(false, true);
    settings_set(SET_INA_W(0), (float)SENS_W_PORT_1);
    settings_set(SET_SERVO_TARGET, 0.0f);
    ra.armed = false;
    servo_screen_set_armed(false);
    scr->leave();
    ra_ms(200u);
    hl_fresh();
    scr = &hl_screen;
    servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    CHECK_EQ(hl_refusals(true), 0);
    servo_run_release();
    ra_ms(200u);
    c.program = true;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    CHECK_EQ(hl_refusals(false), 1);
    CHECK(hl_lists(TR(SV_LIM_PROG_NO_PD)));
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_REFUSED);
    servo_run_release();
    ra_ms(500u);
    CHECK(!servo_run_own());
}

/* The screen's own hold, its start refused as the hold noted is another
 * one: the press is spent. */
TEST_CASE(a_hold_whose_start_is_refused_leaves_no_press)
{
    ra_setup(true, true);
    ra.armed = false;
    servo_screen_set_armed(false);
    ra_ms(100u);
    ev(SV_RA_START_X, SV_RA_START_Y, TOUCH_EVENT_DOWN, 1);
    ra_ms(500u);
    CHECK(run_probe_pressed());
    ui_hold_t other;
    memset(&other, 0, sizeof(other));
    servo_run_press(&other, TX_HOLD_HINT_TEST, false);
    ra_ms(1700u);
    CHECK(!servo_screen_rauto_running());
    CHECK(!run_probe_pressed());
    CHECK_EQ(ra.arms, 0u);
    ev(SV_RA_START_X, SV_RA_START_Y, TOUCH_EVENT_UP, 1);
}

/* The caller gone before any start: its configuration is released after
 * SERVO_RUN_IDLE_FRAMES frames without a tick, and not before. */
TEST_CASE(a_configuration_nobody_steps_is_released)
{
    in_force(SERVO_RUN_LIMIT);
    hl_asleep = true;
    ra_ms(20u * (SERVO_RUN_IDLE_FRAMES - 1u));
    CHECK(servo_run_own());
    hl_asleep = false;
    ra_ms(20u);
    hl_asleep = true;
    ra_ms(20u * (SERVO_RUN_IDLE_FRAMES - 1u));
    CHECK(servo_run_own());
    ra_ms(200u);
    CHECK(!servo_run_own());
    hl_asleep = false;
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
    CHECK_EQ(ra.arms, 0u);
}

int main(void)
{
    RUN(a_caller_without_a_screen_runs_both_to_their_files);
    RUN(no_start_without_a_completed_hold);
    RUN(a_configuration_is_refused_as_a_whole);
    RUN(what_blocks_is_a_list_and_a_refused_hold_switches_nothing);
    RUN(a_failed_run_gives_its_reason_and_its_report_alone);
    RUN(a_fault_in_the_starts_steps_leaves_no_run);
    RUN(a_step_that_fails_is_the_result);
    RUN(a_limit_run_that_programs_writes_the_servo);
    RUN(rudder_auto_ends_safe_from_every_phase);
    RUN(limit_run_ends_safe_from_every_phase);
    RUN(a_stop_anywhere_in_the_session_switches_the_pd_mini_off_for_good);
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_port_back);
    RUN(a_second_start_while_one_runs_is_refused);
    RUN(a_servo_screen_entered_ends_the_callers_run);
    RUN(a_servo_screen_entered_in_a_run_leaves_the_pd_mini_off);
    RUN(an_edit_while_the_values_go_back_is_not_lost);
    RUN(a_sources_axis_goes_back_with_the_settings);
    RUN(the_values_go_back_only_once_nothing_needs_them);
    RUN(a_reset_lends_nothing);
    RUN(a_dangerous_profile_is_taken_only_when_it_is_in_force);
    RUN(a_limit_run_that_cannot_program_is_refused);
    RUN(a_hold_whose_start_is_refused_leaves_no_press);
    RUN(a_configuration_nobody_steps_is_released);
    return test_summary("servo_run_api");
}
