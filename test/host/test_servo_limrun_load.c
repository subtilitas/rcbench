/**
 * @file
 * @brief LOAD RUN in LIMIT RUN's shell: the sweep with and without the load,
 *        what it leaves for the comparison and on the card, and every end of
 *        it in every phase.
 *
 * The failures this is about: a STOP, an error or a guard that leaves the
 * pulse or the supply on, or lets another pulse out; a sweep past the ends the
 * search found; a guard of LIMIT RUN that does not hold in the sweep; a servo
 * that is written to.
 *
 * The rig is servo_limrun_rig.h; in the sweep the meter reads the model of
 * load_model.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_rig.h"

#include "load_model.h"
#include "ui_text.h"

/** @brief The load on the servo in the sweep. */
static load_model_t g_l;
/** @brief The meter reads this in the sweep in place of the model, mA; 0
 *         for the model. */
static int g_flat;
/** @brief The pulse of the tick before, and the way it went last. */
static uint16_t g_was;
static bool g_up;

/* One millisecond: the sweep's current by the way the pulse goes, its
 * commutation as every second sample twice the mean. */
static void ltick(void)
{
    const servo_limrun_phase_t ph = g.run.phase;
    if (g.cmd != g_was) {
        g_up = g.cmd > g_was;
        g_was = g.cmd;
    }
    /* On the way back too: the rig's surface has stops, a free horn none. */
    g.fixed = servo_limrun_running(&g.run)
              && (ph == SERVO_LIMRUN_PH_SWEEP || ph == SERVO_LIMRUN_PH_RETURN);
    g.extra_ma = 0;
    if (g.fixed) {
        const float a = load_model_ma(&g_l, g_up, (float)g.cmd);
        g.extra_ma = g_flat != 0 ? g_flat
                     : (int)lroundf(a * ((g.now & 1u) != 0u ? 2.0f : 0.0f));
    }
    tick();
}

static void lrun(uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        ltick();
    }
}

/* To the run's end, at most @p ms. */
static bool lrun_out(uint32_t ms)
{
    for (uint32_t k = 0; k < ms && servo_limrun_running(&g.run); ++k) {
        ltick();
    }
    const bool over = !servo_limrun_running(&g.run);
    lrun(100u);
    return over;
}

/* To phase @p ph and in the sweep to trip @p trip. */
static bool lrun_to(servo_limrun_phase_t ph, unsigned trip)
{
    for (uint32_t k = 0; k < RUN_MS && servo_limrun_running(&g.run); ++k) {
        if (g.run.phase == ph
            && (ph != SERVO_LIMRUN_PH_SWEEP || g.run.load.trip == trip)) {
            return true;
        }
        ltick();
    }
    return false;
}

/* A LOAD RUN of @p kind on the bench's own output, 1000 to 2000us. */
static void load_rig(servo_load_kind_t kind)
{
    rig_init(0u, false);
    rig_pin();
    g.cfg.min_us = 1000u;
    g.cfg.max_us = 2000u;
    g.cfg.load = (uint8_t)kind;
    snprintf(g.cfg.info, sizeof(g.cfg.info), "%s", "dut=aileron left");
    g_l = (load_model_t){ 0.0f, 0.0f, 0.0f };
    g_flat = 0;
    g_was = g.cmd;
    g_up = true;
}

/* The same on the programming port, the servo read first. */
static void load_port(servo_load_kind_t kind)
{
    load_rig(kind);
    g.cfg.read = true;
    g.cfg.min_us = 850u;
    g.cfg.max_us = 2150u;
}

/* Every output off, asked once, and nothing out after it. */
static void all_off(void)
{
    CHECK_EQ(g.offs, 1u);
    CHECK_EQ(g.releases, 1u);
    CHECK(g.disarms >= 1u);
    CHECK(g.safe && !g.live);
    const uint16_t cmd = g.cmd;
    const unsigned arms = g.arms;
    const uint32_t op_at = g.op_at;
    lrun(3000u);
    CHECK_EQ(g.cmd, cmd);
    CHECK_EQ(g.arms, arms);
    CHECK_EQ(g.op_at, op_at);           /* the programmer asked nothing */
    CHECK_EQ(g.offs, 1u);
    CHECK(g.safe && !g.live);
    CHECK_EQ(g.write_ops, 0u);
    CHECK_EQ(g.lines, 0u);              /* no report */
}

/* Line @p i of the CSV, from 0. */
static const char *csv_line(unsigned i)
{
    static char line[1024];
    const char *at = g.csv;
    for (unsigned k = 0; k < i && at != NULL; ++k) {
        at = strchr(at, '\n');
        at = at != NULL ? at + 1 : NULL;
    }
    line[0] = '\0';
    if (at != NULL) {
        snprintf(line, sizeof(line), "%.*s", (int)strcspn(at, "\n"), at);
    }
    return line;
}

/* A text in German. */
static const char *german(servo_str_t id)
{
    ui_text_set_language(UI_LANG_DE);
    const char *const t = servo_str_in(ui_servo_table(), id);
    ui_text_set_language(UI_LANG_EN);
    return t;
}

/* ------------------------------------------------------------- the sweep */

TEST_CASE(a_free_run_sweeps_its_range_three_times)
{
    load_rig(SERVO_LOAD_FREE);
    CHECK(start());
    CHECK(servo_limrun_load(&g.run) != NULL);
    CHECK(!servo_limrun_load(&g.run)->whole);
    CHECK(lrun_to(SERVO_LIMRUN_PH_SWEEP, 1u));
    const uint32_t from = g.now;
    CHECK_EQ(g.cmd, 1010u);             /* the first pulse of a move */
    /* 125us in 1.0s after it. */
    lrun(1000u);
    CHECK(g.cmd >= 1130u && g.cmd <= 1140u);
    CHECK(lrun_to(SERVO_LIMRUN_PH_SWEEP, 2u));
    CHECK_EQ(g.cmd, 2000u);
    CHECK(g.now - from > 7700u && g.now - from < 8200u);
    CHECK(lrun_to(SERVO_LIMRUN_PH_RETURN, 0u));
    CHECK_EQ(g.cmd, 1000u);
    CHECK(g.now - from > 46500u && g.now - from < 49000u);
    const uint32_t back = g.now;
    CHECK(lrun_out(RUN_MS));
    CHECK(g.now - back < 1500u);        /* at the shell's own rate */
    CHECK_EQ(g.cmd, CENTER);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    CHECK_EQ(g.cmd_lo, 1000u);
    CHECK_EQ(g.cmd_hi, 2000u);
    CHECK((g.phases & (1u << SERVO_LIMRUN_PH_SEARCH)) == 0u);
    all_off();

    const servo_load_curve_t *c = servo_limrun_load(&g.run);
    CHECK(c->whole);
    CHECK_EQ(c->lo_us, 1000);
    CHECK_EQ(c->hi_us, 2000);
    CHECK(!c->key.read);
    CHECK_EQ(c->key.mv, 6000);
    CHECK_EQ(c->key.frame_hz, 333);

    /* One CSV and no report: a row a window. */
    CHECK_EQ(g.opens, 1u);
    CHECK_EQ(g.opens_txt, 0u);
    CHECK_EQ(g.ends, 1u);
    CHECK_EQ(g.csv_lines, 1u + g.run.load.rows_n);
    CHECK(g.run.load.rows_n > 930u && g.run.load.rows_n < 980u);
    CHECK_EQ(g.run.load.rows_past, 0);
    CHECK_STR_EQ(csv_line(0), SERVO_LIMRUN_LOAD_HEAD);
    CHECK(strstr(csv_line(1), ";FREE;1;RISING;10") != NULL);
    CHECK(strstr(csv_line(1), ";6.00;MOVES;dut=aileron left") != NULL);
    CHECK(strstr(csv_line(g.run.load.rows_n), ";FREE;6;FALLING;10") != NULL);
    CHECK(servo_limrun_drained(&g.run));
}

/* A loaded run after a free one, the load on it. */
static servo_load_result_t weighed(load_model_t l)
{
    static servo_load_curve_t bare;
    servo_load_result_t r;
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_out(RUN_MS));
    bare = *servo_limrun_load(&g.run);
    load_rig(SERVO_LOAD_LOADED);
    g_l = l;
    CHECK(start() && lrun_out(RUN_MS));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    servo_load_compare(servo_limrun_load(&g.run), &bare, &r);
    return r;
}

TEST_CASE(a_loaded_run_searches_its_ends_and_sweeps_between_them)
{
    const servo_load_result_t r = weighed((load_model_t){ 50.0f, 0.0f, 0.0f });
    CHECK_EQ(r.is, SERVO_LOAD_IS_PULL);
    CHECK_EQ(r.pull, -1);
    CHECK_NEAR(r.cost_ma[SERVO_LOAD_RISING], 21.3f, 1.5f);
    const servo_load_curve_t *c = servo_limrun_load(&g.run);
    /* The rig's stops: 1150 and 1880us. */
    CHECK(g.run.first[0].bound && g.run.first[1].bound);
    CHECK_EQ(c->lo_us, g.run.first[0].limit_us);
    CHECK_EQ(c->hi_us, g.run.first[1].limit_us);
    CHECK(c->lo_us >= 1150u && c->lo_us <= 1200u);
    CHECK(c->hi_us >= 1830u && c->hi_us <= 1880u);
    CHECK(strstr(csv_line(1), ";LOADED;1;RISING;11") != NULL);
    all_off();
    CHECK_EQ(weighed((load_model_t){ 0.0f, 30.0f, 0.0f }).is,
             SERVO_LOAD_IS_FRICTION);
    CHECK_EQ(weighed((load_model_t){ 0.0f, 0.0f, 0.0f }).is,
             SERVO_LOAD_IS_SMALL);
}

TEST_CASE(a_servo_on_the_port_is_read_and_never_written)
{
    for (int k = SERVO_LOAD_FREE; k <= (int)SERVO_LOAD_LOADED; ++k) {
        load_port((servo_load_kind_t)k);
        CHECK(start() && lrun_out(RUN_MS));
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
        CHECK_EQ(g.connects, 1u);
        CHECK_EQ(g.leaves, 1u);
        CHECK_EQ(g.values, 0u);
        const servo_load_curve_t *c = servo_limrun_load(&g.run);
        CHECK(c->whole && c->key.read);
        CHECK_EQ(c->key.end[0], 150);
        CHECK_EQ(c->key.end[1], 150);
        CHECK_EQ(c->key.pulse_dus[SERVO_LIMRUN_P_NEUTRAL], NEUTRAL_DUS);
        CHECK_EQ(c->key.pulse_dus[SERVO_LIMRUN_P_LOWER], LOWER_DUS);
        if (k == (int)SERVO_LOAD_FREE) {
            CHECK_EQ(c->lo_us, 900);    /* the servo's own pulses */
            CHECK_EQ(c->hi_us, 2100);
        }
        all_off();
    }
}

TEST_CASE(a_servo_that_does_not_answer_is_swept_over_the_benchs_range)
{
    load_port(SERVO_LOAD_FREE);
    g.fail_at = 1u;
    g.fail_no_servo = true;
    CHECK(start() && lrun_out(RUN_MS));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    CHECK(!servo_limrun_load(&g.run)->key.read);
    CHECK_EQ(servo_limrun_load(&g.run)->lo_us, 850);
    CHECK(strstr(csv_line(1), "dut=aileron left&values=not read") != NULL);
    all_off();
}

TEST_CASE(a_free_run_takes_the_part_of_the_range_it_is_told)
{
    load_rig(SERVO_LOAD_FREE);
    g.cfg.load_us[0] = 1200u;
    g.cfg.load_us[1] = 1700u;
    CHECK(start() && lrun_out(RUN_MS));
    CHECK_EQ(servo_limrun_load(&g.run)->lo_us, 1200);
    CHECK_EQ(servo_limrun_load(&g.run)->hi_us, 1700);
    CHECK_EQ(g.cmd_lo, 1200u);
    CHECK_EQ(g.cmd_hi, 1700u);
    /* Never past the range. */
    load_rig(SERVO_LOAD_FREE);
    g.cfg.load_us[0] = 900u;
    g.cfg.load_us[1] = 2100u;
    CHECK(start() && lrun_out(RUN_MS));
    CHECK_EQ(g.cmd_lo, 1000u);
    CHECK_EQ(g.cmd_hi, 2000u);
}

TEST_CASE(a_servo_that_stands_is_marked_and_ends_nothing)
{
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_out(RUN_MS));
    static servo_load_curve_t bare;
    bare = *servo_limrun_load(&g.run);
    load_rig(SERVO_LOAD_LOADED);
    CHECK(start());
    for (unsigned trip = 1u; trip <= 3u; trip += 2u) {
        CHECK(lrun_to(SERVO_LIMRUN_PH_SWEEP, trip));
        lrun(2000u);
        g_flat = 750;
        lrun(1000u);
        g_flat = 0;
    }
    CHECK(lrun_out(RUN_MS));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    CHECK(g.run.load.flats >= 36u && g.run.load.flats <= 40u);
    CHECK_EQ(g.run.load.jerks, 0);
    char want[32];
    snprintf(want, sizeof(want), "&flat=%u&jerks=0", g.run.load.flats);
    CHECK(strstr(csv_line(1), want) != NULL);
    CHECK(strstr(g.csv, ";0.750;0.750;6.00;FLAT;") != NULL);
    servo_load_result_t r;
    servo_load_compare(servo_limrun_load(&g.run), &bare, &r);
    CHECK_EQ(r.is, SERVO_LOAD_IS_STANDS);
    CHECK_EQ(r.stood[1][SERVO_LOAD_RISING], 2);
    CHECK_EQ(r.stood[1][SERVO_LOAD_FALLING], 0);
    all_off();
}

/* -------------------------------------------------------------- its ends */

/** @brief Each place of a run on the port with the load. */
static const struct {
    servo_limrun_phase_t ph;
    unsigned trip;
} k_at[] = {
    { SERVO_LIMRUN_PH_SAFE, 0u },   { SERVO_LIMRUN_PH_CONNECT, 0u },
    { SERVO_LIMRUN_PH_LEAVE, 0u },  { SERVO_LIMRUN_PH_ARM, 0u },
    { SERVO_LIMRUN_PH_SEARCH, 0u }, { SERVO_LIMRUN_PH_SWEEP, 0u },
    { SERVO_LIMRUN_PH_SWEEP, 1u },  { SERVO_LIMRUN_PH_SWEEP, 2u },
    { SERVO_LIMRUN_PH_SWEEP, 6u },
};
#define N_AT (sizeof(k_at) / sizeof(k_at[0]))

/* The run at place @p i, 300ms into it. */
static bool at_place(size_t i)
{
    load_port(SERVO_LOAD_LOADED);
    if (!start() || !lrun_to(k_at[i].ph, k_at[i].trip)) {
        return false;
    }
    for (int k = 0; k < 300 && g.run.phase == k_at[i].ph; ++k) {
        ltick();
    }
    return servo_limrun_running(&g.run);
}

/* The run ended by now as @p why, the OFF and SAFE in the same step. */
static void ended_off(servo_limrun_verdict_t v, servo_limrun_why_t why)
{
    CHECK(!servo_limrun_running(&g.run));
    CHECK_EQ(g.run.verdict, v);
    CHECK_EQ(g.run.why, why);
    CHECK_EQ(g.offs, 1u);
    CHECK_EQ(g.releases, 1u);
    const uint16_t cmd = g.cmd;
    lrun(200u);
    CHECK_EQ(g.cmd, cmd);
    all_off();
    CHECK(!servo_limrun_load(&g.run)->whole);
}

TEST_CASE(stop_and_every_error_end_every_phase_with_all_outputs_off)
{
    static const servo_test_abort_t k_why[] = {
        SERVO_TEST_AB_STOP, SERVO_TEST_AB_OPERATOR, SERVO_TEST_AB_DISARMED,
        SERVO_TEST_AB_LINK, SERVO_TEST_AB_LEFT, SERVO_TEST_AB_SETTINGS,
        SERVO_TEST_AB_SUPPLY_LOST, SERVO_TEST_AB_SUPPLY_OFF,
        SERVO_TEST_AB_TRIPPED, SERVO_TEST_AB_INA_METER,
    };
    for (size_t i = 0; i < N_AT; ++i) {
        for (size_t w = 0; w < sizeof(k_why) / sizeof(k_why[0]); ++w) {
            if (!at_place(i)) {
                T_FAIL("place %u not reached", (unsigned)i);
                continue;
            }
            const uint16_t cmd = g.cmd;
            servo_limrun_abort(&g.run, k_why[w], g.now);
            lrun(20u);
            CHECK_EQ(g.cmd, cmd);
            CHECK_EQ(g.run.test_why, k_why[w]);
            ended_off(SERVO_LIMRUN_ABORTED, SERVO_LIMRUN_WHY_TEST);
            /* What was swept is on the card, and why it ended. */
            const bool rows = k_at[i].trip > 0u;
            CHECK_EQ(g.opens, rows ? 1u : 0u);
            CHECK_EQ(g.run.load.rows_n > 0u, rows);
            CHECK(servo_limrun_drained(&g.run));
            if (rows) {
                CHECK(strstr(csv_line(g.run.load.rows_n),
                             servo_str(servo_limrun_why_str(&g.run)))
                      != NULL);
            }
        }
    }
}

/* What a guard is held to in the sweep. */
typedef enum {
    BAD_HARD = 0, BAD_CLIPPED, BAD_STALL, BAD_SILENT, BAD_NO_VOLT, BAD_RAIL_LOW,
    BAD_RAIL_UP, BAD_SUP_LOST, BAD_SUP_TRIP, BAD_SUP_OFF, BAD_SUP_SET,
    BAD_SAFE, BADS
} bad_t;

static void do_bad(bad_t b)
{
    switch (b) {
    case BAD_HARD:     g_flat = SERVO_LIMRUN_HARD_MA; break;
    case BAD_CLIPPED:  g.clip = 1u; break;
    case BAD_STALL:    g_flat = SERVO_LIMRUN_STALL_MA + 1; break;
    case BAD_SILENT:   g.windows = false; break;
    case BAD_NO_VOLT:  g.no_volt = true; break;
    case BAD_RAIL_LOW: g.rail_mv = 2900u; break;
    case BAD_RAIL_UP:  g.rail_mv = 7100u; break;
    case BAD_SUP_LOST: g.sup.online = false; break;
    case BAD_SUP_TRIP: g.sup.trip = 1u; break;
    case BAD_SUP_OFF:  g.sup.output = false; break;
    case BAD_SUP_SET:  g.sup.set_v = 7.4f; break;
    default:           g.live = false; break;
    }
}

TEST_CASE(the_guards_of_limit_run_hold_in_the_sweep)
{
    static const servo_limrun_why_t k_why[BADS] = {
        [BAD_HARD] = SERVO_LIMRUN_WHY_HARD,
        [BAD_CLIPPED] = SERVO_LIMRUN_WHY_CLIPPED,
        [BAD_STALL] = SERVO_LIMRUN_WHY_STALL,
        [BAD_SILENT] = SERVO_LIMRUN_WHY_TEST,
        [BAD_NO_VOLT] = SERVO_LIMRUN_WHY_NO_VOLTAGE,
        [BAD_RAIL_LOW] = SERVO_LIMRUN_WHY_TEST,
        [BAD_RAIL_UP] = SERVO_LIMRUN_WHY_SUPPLY_CHANGED,
        [BAD_SUP_LOST] = SERVO_LIMRUN_WHY_TEST,
        [BAD_SUP_TRIP] = SERVO_LIMRUN_WHY_TEST,
        [BAD_SUP_OFF] = SERVO_LIMRUN_WHY_TEST,
        [BAD_SUP_SET] = SERVO_LIMRUN_WHY_SUPPLY_CHANGED,
        [BAD_SAFE] = SERVO_LIMRUN_WHY_TEST,
    };
    static const unsigned k_trip[] = { 0u, 1u, 6u };
    for (size_t t = 0; t < sizeof(k_trip) / sizeof(k_trip[0]); ++t) {
        for (int b = 0; b < (int)BADS; ++b) {
            load_rig(SERVO_LOAD_FREE);
            CHECK(start());
            CHECK(lrun_to(SERVO_LIMRUN_PH_SWEEP, k_trip[t]));
            lrun(200u);
            do_bad((bad_t)b);
            lrun(500u);
            if (servo_limrun_running(&g.run)) {
                T_FAIL("trip %u, guard %d: it goes on", k_trip[t], b);
                continue;
            }
            /* A rail that went off is the supply's OFF or a changed one. */
            if (b != (int)BAD_RAIL_LOW) {
                CHECK_EQ(g.run.why, k_why[b]);
            }
            CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
            CHECK_EQ(g.offs, 1u);
            all_off();
        }
    }
    /* 1.0A, and 350ms over it, are under the limit as in a search. */
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_to(SERVO_LIMRUN_PH_SWEEP, 1u));
    g_flat = SERVO_LIMRUN_STALL_MA;
    lrun(1000u);
    g_flat = SERVO_LIMRUN_STALL_MA + 100;
    lrun(300u);
    g_flat = 0;
    lrun(200u);
    CHECK(servo_limrun_running(&g.run));
}

TEST_CASE(a_stop_on_the_way_back_keeps_the_curve)
{
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_to(SERVO_LIMRUN_PH_RETURN, 0u));
    lrun(100u);
    const uint16_t cmd = g.cmd;
    servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
    lrun(200u);
    CHECK_EQ(g.cmd, cmd);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    CHECK(g.run.return_cut);
    CHECK(servo_limrun_load(&g.run)->whole);
    all_off();
    /* An error there takes the verdict. */
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_to(SERVO_LIMRUN_PH_RETURN, 0u));
    lrun(100u);
    servo_limrun_abort(&g.run, SERVO_TEST_AB_WIN_STALE, g.now);
    lrun(200u);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    all_off();
}

TEST_CASE(a_sweep_that_takes_too_long_ends)
{
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_to(SERVO_LIMRUN_PH_SWEEP, 1u));
    /* A caller that comes every 200ms: the ramp makes up 50ms of them. */
    servo_limrun_in_t in;
    memset(&in, 0, sizeof(in));
    in.live = true;
    const uint32_t from = g.run.load.from_ms;
    while (servo_limrun_running(&g.run) && g.now - from < 200000u) {
        servo_limrun_do_t d;
        g.now += 200u;
        servo_test_win_t w;
        memset(&w, 0, sizeof(w));
        w.current = w.voltage = true;
        w.mean_ma = 10;
        w.max_ma = 30;
        w.mean_mv = 6000u;
        w.taken_ms = g.now;
        servo_limrun_window(&g.run, &w);
        servo_limrun_step(&g.run, g.now, &in, &d);
        take(&d);
    }
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_SEARCH_LONG);
    CHECK(g.now - from >= SERVO_LIMRUN_SWEEP_MS
          && g.now - from <= SERVO_LIMRUN_SWEEP_MS + 200u);
    CHECK_EQ(g.offs, 1u);
    CHECK(g.disarms >= 1u);
}

TEST_CASE(a_port_with_no_servo_is_said_to_have_none)
{
    load_rig(SERVO_LOAD_FREE);
    CHECK(start());
    CHECK(lrun_to(SERVO_LIMRUN_PH_SWEEP, 0u));
    g_flat = SERVO_CENTER_SEEN_MA - 1;
    CHECK(lrun_out(RUN_MS));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NOT_SEEN);
    all_off();
    load_rig(SERVO_LOAD_FREE);
    CHECK(start());
    CHECK(lrun_to(SERVO_LIMRUN_PH_SWEEP, 0u));
    g_flat = SERVO_CENTER_SEEN_MA;
    CHECK(lrun_out(RUN_MS));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
}

TEST_CASE(a_range_under_200us_fails_with_all_outputs_off)
{
    load_rig(SERVO_LOAD_FREE);
    g.cfg.load_us[0] = 1400u;
    g.cfg.load_us[1] = 1599u;
    CHECK(start());
    lrun(100u);
    ended_off(SERVO_LIMRUN_FAIL, SERVO_LIMRUN_WHY_NARROW);
    CHECK_STR_EQ(servo_str(servo_limrun_why_str(&g.run)),
                 "under 200us between the ends");
    CHECK_STR_EQ(german(servo_limrun_why_str(&g.run)),
                 "unter 200us zwischen den Enden");
    CHECK_EQ(g.opens, 0u);
    load_rig(SERVO_LOAD_FREE);
    g.cfg.load_us[0] = 1400u;
    g.cfg.load_us[1] = 1600u;
    CHECK(start() && lrun_out(RUN_MS));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
}

TEST_CASE(a_read_that_fails_ends_before_the_sweep)
{
    load_port(SERVO_LOAD_FREE);
    g.fail_at = 1u;
    CHECK(start() && lrun_out(RUN_MS));
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_PROG);
    CHECK_EQ(g.offs, 1u);
    CHECK(g.safe && !g.driven);
    /* A servo whose pulses the bench's range does not hold: FAIL, its LEAVE
     * first, the supply then the panel's (servo_limit_panel.c). */
    load_port(SERVO_LOAD_FREE);
    g.cfg.min_us = 1000u;
    CHECK(start() && lrun_out(RUN_MS));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_RANGE);
    CHECK_EQ(g.leave_asks, 1u);
    CHECK(g.safe && !g.driven);
}

TEST_CASE(what_no_load_run_is_does_not_start)
{
    load_rig(SERVO_LOAD_KINDS);
    CHECK(!start());
    load_rig(SERVO_LOAD_NO);
    g.cfg.load_us[1] = 1500u;
    CHECK(!start());
    load_rig(SERVO_LOAD_LOADED);
    g.cfg.load_us[0] = 1200u;
    g.cfg.load_us[1] = 1500u;
    CHECK(!start());
    load_rig(SERVO_LOAD_FREE);
    g.cfg.load_us[0] = 1500u;
    g.cfg.load_us[1] = 1500u;
    CHECK(!start());
    load_rig(SERVO_LOAD_FREE);
    g.cfg.min_us = 700u;
    g.cfg.max_us = 2201u;
    CHECK(!start());
    g.cfg.max_us = 2200u;
    CHECK(start());
    for (int k = 0; k < 5; ++k) {
        load_port(SERVO_LOAD_FREE);
        g.cfg.program = k == 0;
        g.cfg.set_pulses = k == 1;
        g.enc = k == 2;
        g.cfg.ask.move = k == 2;
        g.cfg.read = k < 3;
        g.cfg.center_only = k == 3;
        g.cfg.fine = k == 4;
        g.cfg.fine_sign = k == 4 ? (uint8_t)SERVO_FINE_SIGN_PULSE : 0u;
        CHECK(!start());
    }
    rig_init(0u, false);
    CHECK(start());
    CHECK(servo_limrun_load(&g.run) == NULL);
    CHECK(servo_limrun_load(NULL) == NULL);
}

/* ----------------------------------------------------- the rows, the clock */

TEST_CASE(windows_past_the_rows_still_count_in_the_curve)
{
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_to(SERVO_LIMRUN_PH_SWEEP, 1u));
    servo_test_win_t w;
    memset(&w, 0, sizeof(w));
    w.current = w.voltage = true;
    w.mean_ma = -12;                    /* a shunt the other way round */
    w.min_ma = -30;
    w.max_ma = -2;
    w.mean_mv = 6000u;
    w.taken_ms = g.now - 20u;           /* taken before the trip began */
    for (unsigned i = 0; i < SERVO_LIMRUN_LOAD_ROWS + 7u; ++i) {
        servo_limrun_window(&g.run, &w);
    }
    CHECK_EQ(g.run.load.rows_n, SERVO_LIMRUN_LOAD_ROWS);
    CHECK_EQ(g.run.load.rows_past, 7);
    CHECK_EQ(g.run.load_rows[0].t_cs, 0);
    CHECK_EQ(g.run.load_rows[0].ma, 12);
    CHECK_EQ(g.run.load_rows[0].peak, 30);
    CHECK_EQ(g.run.load.curve.cell[SERVO_LOAD_RISING][0][0].n, 255);
    CHECK(lrun_out(RUN_MS));
    CHECK(servo_limrun_load(&g.run)->whole);
    CHECK_EQ(g.run.load.curve.key.mv, 6000);
}

/* The rail of a row, by the INA3221's steps of 8mV from the first one. */
TEST_CASE(a_row_holds_the_rail_of_its_window)
{
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_to(SERVO_LIMRUN_PH_SWEEP, 1u));
    static const uint16_t k_mv[] = { 5900u, 5500u, 6900u, 6893u };
    static const char *const k_v[] = { ";5.90;", ";5.50;", ";6.90;", ";6.89;" };
    servo_test_win_t w;
    memset(&w, 0, sizeof(w));
    w.current = w.voltage = true;
    w.mean_ma = 10;
    w.max_ma = 25;
    w.taken_ms = g.now;
    for (unsigned i = 0; i < 4u; ++i) {
        w.mean_mv = k_mv[i];
        servo_limrun_window(&g.run, &w);
    }
    servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
    for (unsigned i = 0; i < 4u; ++i) {
        char line[SERVO_TEST_LINE_MAX];
        CHECK(servo_limrun_csv_line(&g.run, 1u + i, line, sizeof(line)));
        if (strstr(line, k_v[i]) == NULL) {
            T_FAIL("row %u: %s", i, line);
        }
    }
    /* The widest the shell lets through, 2.0V apart. */
    load_rig(SERVO_LOAD_FREE);
    g.rail_mv = 5000u;
    CHECK(start() && lrun_to(SERVO_LIMRUN_PH_SWEEP, 1u));
    w.mean_mv = 4000u;
    servo_limrun_window(&g.run, &w);
    w.mean_mv = 6000u;
    servo_limrun_window(&g.run, &w);
    CHECK_EQ(g.run.load_rows[1].rail, 128 + 125);
    servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
}

TEST_CASE(a_run_across_the_clocks_wrap_reads_the_same)
{
    static servo_load_curve_t was;
    load_rig(SERVO_LOAD_FREE);
    CHECK(start() && lrun_out(RUN_MS));
    was = *servo_limrun_load(&g.run);
    load_rig(SERVO_LOAD_FREE);
    const uint32_t t0 = 0u - 20000u;
    g.now = g.t0 = t0;
    g.win_end = t0 + SERVO_TEST_WIN_MS;
    CHECK(start() && lrun_out(RUN_MS));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    CHECK_EQ(memcmp(&was, servo_limrun_load(&g.run), sizeof(was)), 0);
}

TEST_CASE(the_sweep_has_its_name_in_both_languages)
{
    const servo_str_t id = servo_limrun_phase_str(SERVO_LIMRUN_PH_SWEEP);
    CHECK_STR_EQ(servo_str(id), "SLOWLY UP AND DOWN");
    CHECK_STR_EQ(german(id),
                 "LANGSAM AUF UND AB");
}

int main(void)
{
    RUN(a_free_run_sweeps_its_range_three_times);
    RUN(a_loaded_run_searches_its_ends_and_sweeps_between_them);
    RUN(a_servo_on_the_port_is_read_and_never_written);
    RUN(a_servo_that_does_not_answer_is_swept_over_the_benchs_range);
    RUN(a_free_run_takes_the_part_of_the_range_it_is_told);
    RUN(a_servo_that_stands_is_marked_and_ends_nothing);
    RUN(stop_and_every_error_end_every_phase_with_all_outputs_off);
    RUN(the_guards_of_limit_run_hold_in_the_sweep);
    RUN(a_stop_on_the_way_back_keeps_the_curve);
    RUN(a_sweep_that_takes_too_long_ends);
    RUN(a_port_with_no_servo_is_said_to_have_none);
    RUN(a_range_under_200us_fails_with_all_outputs_off);
    RUN(a_read_that_fails_ends_before_the_sweep);
    RUN(what_no_load_run_is_does_not_start);
    RUN(windows_past_the_rows_still_count_in_the_curve);
    RUN(a_row_holds_the_rail_of_its_window);
    RUN(a_run_across_the_clocks_wrap_reads_the_same);
    RUN(the_sweep_has_its_name_in_both_languages);
    return test_summary("servo_limrun_load");
}
