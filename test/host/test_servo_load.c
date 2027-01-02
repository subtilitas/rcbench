/**
 * @file
 * @brief LOAD RUN's evaluation (servo_load.h): against windows measured on an
 *        MG90S with weights of 0 to 200g hanging on its arm, and against the
 *        model of load_model.h for the loads that were not measured.
 *
 * The failures this is about: friction named for a weight that hangs free; a
 * servo that jerks or stands still taken for friction; a spring in the linkage
 * taken for friction; a difference between two runs of one servo taken for a
 * load; two curves compared that are not of one servo.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "load_model.h"
#include "servo_load.h"

#define UP SERVO_LOAD_RISING
#define DN SERVO_LOAD_FALLING

static servo_load_curve_t g_free, g_load;
static servo_load_result_t g_r;

/* ------------------------------------------------------ the measured runs */

/* Three passes each way of the fixture, from pass @p first on. */
static void measured(servo_load_curve_t *c, int grams, int first)
{
    FILE *f = fopen(FIXTURE_DIR "/load/mg90s.csv", "r");
    CHECK(f != NULL);
    if (f == NULL) {
        return;
    }
    char line[256];
    servo_load_watch_t w;
    int at = -1;
    unsigned n = 0u;
    CHECK(servo_load_begin(c, 1350u, 1650u));
    c->whole = true;
    c->key.mv = 5000u;
    while (fgets(line, sizeof(line), f) != NULL) {
        int g, p;
        unsigned us, ma, peak;
        char way;
        if (sscanf(line, "%d;%c;%d;%u;%u;%u", &g, &way, &p, &us, &ma, &peak)
                != 6
            || g != grams || p < first || p >= first + 3) {
            continue;
        }
        const int key = p * 2 + (way == 'F' ? 1 : 0);
        if (key != at) {
            memset(&w, 0, sizeof(w));
            at = key;
        }
        (void)servo_load_window(c, &w, way == 'F' ? DN : UP,
                                (unsigned)(p - first), (uint16_t)us,
                                (uint16_t)ma, (uint16_t)peak);
        ++n;
    }
    (void)fclose(f);
    CHECK(n > 200u);
}

TEST_CASE(a_hanging_weight_reads_as_a_pull_and_never_as_friction)
{
    static const struct {
        int g;
        servo_load_is_t is;
        int pull;
        float up, down;     /* the cost, mA */
    } k[] = {
        { 20, SERVO_LOAD_IS_PULL, -1, 6.5f, -1.8f },
        { 50, SERVO_LOAD_IS_PULL, -1, 21.1f, -3.8f },
        { 100, SERVO_LOAD_IS_PULL, -1, 56.9f, -4.6f },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        /* Against either half of the free run. */
        for (int half = 0; half < 2; ++half) {
            measured(&g_free, 0, half * 3);
            measured(&g_load, k[i].g, 0);
            servo_load_compare(&g_load, &g_free, &g_r);
            CHECK_EQ(g_r.is, k[i].is);
            CHECK_EQ(g_r.pull, k[i].pull);
            CHECK_NEAR(g_r.cost_ma[UP], k[i].up, 1.5f);
            CHECK_NEAR(g_r.cost_ma[DN], k[i].down, 1.0f);
            CHECK(g_r.noise_ma[UP] >= 1.0f && g_r.noise_ma[UP] < 6.0f);
            CHECK(g_r.noise_ma[DN] >= 1.0f && g_r.noise_ma[DN] < 5.0f);
            CHECK_EQ(g_r.stood[1][UP] + g_r.stood[1][DN], 0);
            CHECK_EQ(g_r.from_us, 1425);
            CHECK_EQ(g_r.to_us, 1575);
        }
    }
}

TEST_CASE(the_free_servo_twice_is_too_small_to_see)
{
    measured(&g_free, 0, 0);
    measured(&g_load, 0, 3);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_SMALL);
    CHECK_EQ(g_r.pull, 0);
    CHECK_NEAR(g_r.free_ma[UP], 10.6f, 1.5f);
    CHECK_NEAR(g_r.free_ma[DN], 9.5f, 1.0f);
}

TEST_CASE(the_servo_that_jerks_at_200g_gives_no_figure)
{
    measured(&g_free, 0, 0);
    measured(&g_load, 200, 0);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_STANDS);
    CHECK(g_r.stood[1][UP] >= 2u);
    CHECK_EQ(g_r.stood[0][UP] + g_r.stood[0][DN], 0);
    CHECK_EQ(g_r.pull, 0);
    CHECK(g_r.cost_ma[UP] == 0.0f && g_r.cost_ma[DN] == 0.0f);
}

/* ------------------------------------------------------ the modelled ones */

/* A curve of the model over @p lo to @p hi, 3.1us a window and half that on a
 * rising pass's start, the passes 0.3mA apart. */
static void modelled(servo_load_curve_t *c, const load_model_t *l,
                     uint16_t lo, uint16_t hi)
{
    CHECK(servo_load_begin(c, lo, hi));
    c->whole = true;
    c->key.mv = 5000u;
    for (unsigned way = 0; way < 2u; ++way) {
        for (unsigned p = 0; p < SERVO_LOAD_CYCLES; ++p) {
            servo_load_watch_t w;
            memset(&w, 0, sizeof(w));
            unsigned k = 0u;
            for (float d = 1.5f; d < (float)(hi - lo); d += 3.1f, ++k) {
                const float us = way == UP ? (float)lo + d : (float)hi - d;
                const float ma = load_model_ma(l, way == UP, us)
                                 + 0.3f * ((float)p - 1.0f)
                                 + (k % 3u == 0u ? 2.0f : -1.0f);
                CHECK_EQ(servo_load_window(c, &w, way, p, (uint16_t)us,
                                           (uint16_t)(ma + 0.5f),
                                           (uint16_t)(ma * 1.6f)),
                         SERVO_LOAD_MOVES);
            }
        }
    }
}

/* What the evaluation says of a load against the free servo. */
static servo_load_is_t says(load_model_t l)
{
    const load_model_t none = { 0.0f, 0.0f, 0.0f };
    modelled(&g_free, &none, 1000u, 2000u);
    modelled(&g_load, &l, 1000u, 2000u);
    servo_load_compare(&g_load, &g_free, &g_r);
    return g_r.is;
}

TEST_CASE(each_load_of_the_model_reads_as_what_it_is)
{
    static const struct {
        load_model_t l;
        servo_load_is_t is;
        int pull;
    } k[] = {
        { { 0.0f, 0.0f, 0.0f }, SERVO_LOAD_IS_SMALL, 0 },
        { { 50.0f, 0.0f, 0.0f }, SERVO_LOAD_IS_PULL, -1 },
        { { -50.0f, 0.0f, 0.0f }, SERVO_LOAD_IS_PULL, 1 },
        { { 0.0f, 20.0f, 0.0f }, SERVO_LOAD_IS_FRICTION, 0 },
        { { 0.0f, 60.0f, 0.0f }, SERVO_LOAD_IS_FRICTION, 0 },
        { { 20.0f, 40.0f, 0.0f }, SERVO_LOAD_IS_BOTH, -1 },
        { { -20.0f, 40.0f, 0.0f }, SERVO_LOAD_IS_BOTH, 1 },
        /* The weight helps more than the friction costs: a pull is sure,
         * friction beside it is not seen. */
        { { 50.0f, 30.0f, 0.0f }, SERVO_LOAD_IS_PULL, -1 },
        /* A friction that takes what the weight saves. */
        { { 30.0f, 30.0f, 0.0f }, SERVO_LOAD_IS_PULL, -1 },
        /* A spring costs on both ways in the mean. */
        { { 0.0f, 0.0f, 80.0f }, SERVO_LOAD_IS_TURNS, 0 },
        { { 0.0f, 0.0f, -80.0f }, SERVO_LOAD_IS_TURNS, 0 },
        { { 0.0f, 20.0f, 80.0f }, SERVO_LOAD_IS_TURNS, 0 },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        const servo_load_is_t is = says(k[i].l);
        if (is != k[i].is || g_r.pull != k[i].pull) {
            T_FAIL("load %u: %s, pull %d, cost %.1f and %.1fmA", (unsigned)i,
                   servo_load_word(is), g_r.pull, (double)g_r.cost_ma[UP],
                   (double)g_r.cost_ma[DN]);
        }
    }
    /* 100us off at each end of the range. */
    CHECK_EQ(g_r.from_us, 1100);
    CHECK_EQ(g_r.to_us, 1900);
}

TEST_CASE(a_free_run_that_draws_more_is_refused)
{
    const load_model_t rubs = { 0.0f, 20.0f, 0.0f };
    const load_model_t none = { 0.0f, 0.0f, 0.0f };
    modelled(&g_free, &rubs, 1000u, 2000u);
    modelled(&g_load, &none, 1000u, 2000u);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_FREE_MORE);
}

TEST_CASE(a_wider_free_run_serves_a_narrower_loaded_one)
{
    const load_model_t none = { 0.0f, 0.0f, 0.0f };
    const load_model_t rubs = { 0.0f, 20.0f, 0.0f };
    modelled(&g_free, &none, 900u, 2100u);
    modelled(&g_load, &rubs, 1310u, 1890u);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_FRICTION);
    CHECK_EQ(g_r.from_us, 1425);        /* whole bins from 1410us on */
    CHECK_EQ(g_r.to_us, 1775);          /* and up to 1790us */
    modelled(&g_load, &rubs, 1000u, 1200u);
    modelled(&g_free, &none, 1100u, 2100u);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_NARROW);
    modelled(&g_load, &rubs, 1000u, 1200u);
    modelled(&g_free, &none, 1500u, 2100u);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_NARROW);
}

/* ------------------------------------------------------------ made curves */

/* Every bin of @p c at @p up and @p dn mA, in hundredths by 100 windows a bin;
 * pass p adds p x @p step. */
static void flat_curve(servo_load_curve_t *c, unsigned up, unsigned dn,
                       unsigned step)
{
    CHECK(servo_load_begin(c, 1000u, 2000u));
    c->whole = true;
    for (unsigned p = 0; p < SERVO_LOAD_CYCLES; ++p) {
        for (unsigned b = 0; b < c->bins; ++b) {
            c->cell[UP][p][b].n = 100u;
            c->cell[UP][p][b].sum = (up + p * step) & 0x7FFFFFu;
            c->cell[DN][p][b].n = 100u;
            c->cell[DN][p][b].sum = (dn + p * step) & 0x7FFFFFu;
        }
    }
}

static servo_load_is_t of(unsigned up, unsigned dn)
{
    flat_curve(&g_free, 1000u, 1000u, 0u);
    flat_curve(&g_load, up, dn, 0u);
    servo_load_compare(&g_load, &g_free, &g_r);
    return g_r.is;
}

/* Without scatter the noise is its floor, 1.0mA each way, 1.41mA for the
 * difference of the two. */
TEST_CASE(the_findings_turn_at_their_limits)
{
    CHECK_EQ(of(1100u, 1100u), SERVO_LOAD_IS_SMALL);      /* at the noise */
    CHECK_EQ(of(900u, 900u), SERVO_LOAD_IS_SMALL);
    CHECK_EQ(of(1101u, 1101u), SERVO_LOAD_IS_FRICTION);
    CHECK_EQ(of(899u, 899u), SERVO_LOAD_IS_FREE_MORE);
    /* One way more: by what is open until the two differ for sure. */
    CHECK_EQ(of(1120u, 1000u), SERVO_LOAD_IS_OPEN);
    CHECK_EQ(g_r.pull, 0);
    CHECK_EQ(of(1000u, 1120u), SERVO_LOAD_IS_OPEN);
    CHECK_EQ(of(1150u, 1000u), SERVO_LOAD_IS_PULL);
    CHECK_EQ(g_r.pull, -1);
    CHECK_EQ(of(1000u, 1150u), SERVO_LOAD_IS_PULL);
    CHECK_EQ(g_r.pull, 1);
    /* One way less is a load that helps there. */
    CHECK_EQ(of(1000u, 880u), SERVO_LOAD_IS_PULL);
    CHECK_EQ(g_r.pull, -1);
    CHECK_EQ(of(880u, 1000u), SERVO_LOAD_IS_PULL);
    CHECK_EQ(g_r.pull, 1);
    /* Both more: the difference over a quarter of the larger one. */
    CHECK_EQ(of(3000u, 2500u), SERVO_LOAD_IS_FRICTION);
    CHECK_EQ(of(3000u, 2501u), SERVO_LOAD_IS_FRICTION);
    CHECK_EQ(of(3000u, 2490u), SERVO_LOAD_IS_BOTH);
    CHECK_EQ(g_r.pull, -1);
    CHECK_EQ(of(2490u, 3000u), SERVO_LOAD_IS_BOTH);
    CHECK_EQ(g_r.pull, 1);
    CHECK_NEAR(g_r.cost_ma[UP], 14.9f, 0.01f);
    CHECK_NEAR(g_r.cost_ma[DN], 20.0f, 0.01f);
    CHECK_NEAR(g_r.noise_ma[UP], 1.0f, 0.001f);
}

TEST_CASE(the_noise_is_the_scatter_from_pass_to_pass)
{
    /* Passes at 10, 11 and 12mA against a free run without scatter: a
     * standard deviation of 1.0mA, over 3 passes 0.577mA, times 4.604. */
    flat_curve(&g_free, 1000u, 1000u, 0u);
    flat_curve(&g_load, 1000u, 1000u, 100u);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_NEAR(g_r.noise_ma[UP], 2.658f, 0.005f);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_SMALL);     /* 1.0mA more */
    /* A pass fewer: 3 + 2, and 5.841. */
    g_load.cell[UP][2][20].sign = 1u;
    g_load.cell[UP][2][20].sum = 75000u;
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.stood[1][UP], 1);
    CHECK_NEAR(g_r.noise_ma[UP], 5.841f * 0.5f, 0.005f);
    CHECK_NEAR(g_r.load_ma[UP], 10.5f, 0.001f);
    CHECK_NEAR(g_r.load_ma[DN], 11.0f, 0.001f);
    /* 2 + 2, and 9.925. */
    g_free.cell[UP][0][20].sign = 1u;
    g_free.cell[UP][0][20].sum = 75000u;
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.stood[0][UP], 1);
    CHECK_NEAR(g_r.noise_ma[UP], 9.925f * 0.5f, 0.005f);
}

/* The servo stood in bin @p b of a pass, at @p ma mA. */
static void stood(servo_load_curve_t *c, unsigned way, unsigned p, unsigned b,
                  unsigned ma)
{
    c->cell[way][p][b].sign = 1u;
    c->cell[way][p][b].sum = (100u * ma) & 0x7FFFFFu;
}

TEST_CASE(a_sign_under_100ma_over_the_free_servo_leaves_no_pass_out)
{
    (void)of(3000u, 3000u);
    for (unsigned p = 0; p < 3u; ++p) {
        g_load.cell[UP][p][20].sign = 1u;       /* 30mA, free 10mA */
        g_free.cell[UP][p][20].sign = 1u;
    }
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_FRICTION);
    CHECK_EQ(g_r.stood[1][UP], 0);
    stood(&g_load, UP, 0u, 20u, 109u);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.stood[1][UP], 0);
    stood(&g_load, UP, 0u, 20u, 110u);
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.stood[1][UP], 1);
    /* A servo with no ripple at all, 150mA free and 170mA loaded. */
    flat_curve(&g_free, 15000u, 15000u, 0u);
    flat_curve(&g_load, 17000u, 17000u, 0u);
    for (unsigned b = 0; b < g_load.bins; ++b) {
        for (unsigned p = 0; p < 3u; ++p) {
            g_load.cell[UP][p][b].sign = g_load.cell[DN][p][b].sign = 1u;
            g_free.cell[UP][p][b].sign = g_free.cell[DN][p][b].sign = 1u;
        }
    }
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_FRICTION);
}

TEST_CASE(a_servo_that_stands_in_two_passes_of_a_way_gives_no_figure)
{
    for (unsigned cu = 0; cu < 2u; ++cu) {
        for (unsigned way = 0; way < 2u; ++way) {
            (void)of(3000u, 3000u);
            servo_load_curve_t *c = cu == 0u ? &g_free : &g_load;
            stood(c, way, 0u, 10u, 750u);
            servo_load_compare(&g_load, &g_free, &g_r);
            CHECK_EQ(g_r.is, SERVO_LOAD_IS_FRICTION);
            /* In the turn, which no figure takes. */
            stood(c, way, 1u, 1u, 750u);
            servo_load_compare(&g_load, &g_free, &g_r);
            CHECK_EQ(g_r.is, SERVO_LOAD_IS_FRICTION);
            CHECK_EQ(g_r.stood[cu][way], 1);
            stood(c, way, 1u, 30u, 750u);
            servo_load_compare(&g_load, &g_free, &g_r);
            CHECK_EQ(g_r.is, SERVO_LOAD_IS_STANDS);
            CHECK_EQ(g_r.stood[cu][way], 2);
        }
    }
}

TEST_CASE(a_bin_a_pass_did_not_cross_is_left_out_of_all)
{
    (void)of(3000u, 3000u);
    CHECK_EQ(g_r.from_us, 1100);
    g_load.cell[DN][1][4].n = 0u;       /* 1100 to 1125us */
    g_load.cell[UP][0][4].sum = 900000u;
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.from_us, 1125);
    CHECK_NEAR(g_r.load_ma[UP], 30.0f, 0.001f);
    for (unsigned b = 0; b < g_free.bins; ++b) {
        if (b < 10u || b > 11u) {
            g_free.cell[UP][0][b].n = 0u;
        }
    }
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_NARROW);
}

TEST_CASE(only_two_whole_curves_of_one_servo_are_compared)
{
    (void)of(3000u, 3000u);
    servo_load_compare(NULL, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_NOTHING);
    servo_load_compare(&g_load, NULL, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_NOTHING);
    g_load.whole = false;
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_NOTHING);
    g_load.whole = true;
    g_free.whole = false;
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_NOTHING);
    g_free.whole = true;

    const servo_load_key_t a = { .read = true, .end = { 150u, 140u },
                                 .pulse_dus = { 15000u, 9000u, 21000u },
                                 .port = 1u, .frame_hz = 50u, .mv = 5000u };
    servo_load_key_t b = a;
    CHECK_EQ(servo_load_same(&a, &b), SERVO_LOAD_SAME);
    b.read = false;
    CHECK_EQ(servo_load_same(&a, &b), SERVO_LOAD_DIFF_ENDS);
    b = a;
    b.end[1] = 141u;
    CHECK_EQ(servo_load_same(&a, &b), SERVO_LOAD_DIFF_ENDS);
    b = a;
    b.pulse_dus[2] = 20000u;
    CHECK_EQ(servo_load_same(&a, &b), SERVO_LOAD_DIFF_PULSES);
    b = a;
    b.port = 2u;
    CHECK_EQ(servo_load_same(&a, &b), SERVO_LOAD_DIFF_PORT);
    b = a;
    b.frame_hz = 333u;
    CHECK_EQ(servo_load_same(&a, &b), SERVO_LOAD_DIFF_PORT);
    b = a;
    b.mv = 5100u;
    CHECK_EQ(servo_load_same(&a, &b), SERVO_LOAD_SAME);
    CHECK_EQ(servo_load_same(&b, &a), SERVO_LOAD_SAME);
    b.mv = 5101u;
    CHECK_EQ(servo_load_same(&a, &b), SERVO_LOAD_DIFF_SUPPLY);
    CHECK_EQ(servo_load_same(&b, &a), SERVO_LOAD_DIFF_SUPPLY);

    g_load.key = a;
    g_free.key = b;
    servo_load_compare(&g_load, &g_free, &g_r);
    CHECK_EQ(g_r.is, SERVO_LOAD_IS_OTHER);
    CHECK_EQ(g_r.diff, SERVO_LOAD_DIFF_SUPPLY);
}

/* ------------------------------------------------------------- the windows */

TEST_CASE(a_range_is_200_to_1500us)
{
    CHECK(!servo_load_begin(&g_load, 1000u, 1199u));
    CHECK_EQ(g_load.bins, 0);
    CHECK(servo_load_begin(&g_load, 1000u, 1200u));
    CHECK(!servo_load_begin(&g_load, 1200u, 1000u));
    CHECK(servo_load_begin(&g_load, 740u, 2240u));
    CHECK(g_load.bins <= SERVO_LOAD_BINS);
    CHECK_EQ(g_load.bin0, 29);
    CHECK_EQ(g_load.bins, 61);          /* 725 to 2250us */
    CHECK(!servo_load_begin(&g_load, 740u, 2241u));
}

TEST_CASE(a_window_outside_the_curve_changes_nothing)
{
    static servo_load_curve_t was;
    servo_load_watch_t w;
    memset(&w, 0, sizeof(w));
    CHECK(servo_load_begin(&g_load, 1000u, 1500u));
    was = g_load;
    (void)servo_load_window(&g_load, &w, UP, 0u, 999u, 10u, 20u);
    (void)servo_load_window(&g_load, &w, UP, 0u, 1525u, 10u, 20u);
    (void)servo_load_window(&g_load, &w, 2u, 0u, 1200u, 10u, 20u);
    (void)servo_load_window(&g_load, &w, UP, SERVO_LOAD_CYCLES, 1200u, 10u,
                            20u);
    CHECK_EQ(memcmp(&was, &g_load, sizeof(was)), 0);
    /* A bin takes 255 windows; the next ones are left out. */
    for (int i = 0; i < 300; ++i) {
        (void)servo_load_window(&g_load, &w, DN, 2u, 1210u, 3000u, 9000u);
    }
    CHECK_EQ(g_load.cell[DN][2][8].n, 255);
    CHECK_EQ(g_load.cell[DN][2][8].sum, 765000);
}

/* The last sign of stands(). */
static servo_load_sign_t g_sign;

/* A pass of windows 25us apart from 1200us, mean and peak: a bit for each
 * that shows a sign. */
static unsigned stands(const uint16_t (*win)[2], unsigned n)
{
    servo_load_watch_t w;
    memset(&w, 0, sizeof(w));
    CHECK(servo_load_begin(&g_load, 1000u, 2000u));
    unsigned seen = 0u;
    for (unsigned i = 0; i < n; ++i) {
        const servo_load_sign_t is = servo_load_window(
            &g_load, &w, UP, 0u, (uint16_t)(1200u + 25u * i), win[i][0],
            win[i][1]);
        seen |= is != SERVO_LOAD_MOVES ? 1u << i : 0u;
        g_sign = is != SERVO_LOAD_MOVES ? is : g_sign;
    }
    return seen;
}

/** @brief The windows of a literal. */
#define STANDS(...)                                                         \
    stands((const uint16_t[][2]){ __VA_ARGS__ },                            \
           sizeof((const uint16_t[][2]){ __VA_ARGS__ }) / (2u * sizeof(uint16_t)))

TEST_CASE(a_plateau_is_two_flat_windows_from_100ma_on)
{
    CHECK_EQ(STANDS({ 100, 110 }, { 100, 110 }), 2u);
    CHECK_EQ(g_sign, SERVO_LOAD_FLAT);
    /* The first of them stood as well. */
    CHECK_EQ(g_load.cell[UP][0][8].sign, 1);
    CHECK_EQ(g_load.cell[UP][0][9].sign, 1);
    CHECK_EQ(g_load.cell[UP][0][10].sign, 0);
    CHECK_EQ(STANDS({ 99, 99 }, { 99, 99 }, { 99, 99 }), 0u);
    CHECK_EQ(STANDS({ 100, 111 }, { 100, 111 }, { 100, 111 }), 0u);
    CHECK_EQ(STANDS({ 700, 714 }, { 90, 150 }, { 700, 714 }), 0u);
    CHECK_EQ(STANDS({ 781, 800 }, { 779, 795 }, { 778, 793 }, { 60, 120 }),
             6u);
    /* A servo that holds with 33mA and a peak of 48mA. */
    CHECK_EQ(STANDS({ 33, 48 }, { 33, 48 }, { 33, 48 }), 0u);
}

TEST_CASE(a_climb_that_falls_to_half_is_a_servo_that_broke_loose)
{
    /* As measured at 200g. */
    CHECK_EQ(STANDS({ 157, 210 }, { 175, 225 }, { 229, 290 }, { 283, 365 },
                    { 120, 300 }),
             1u << 4);
    CHECK_EQ(g_sign, SERVO_LOAD_JERK);
    CHECK_EQ(g_load.cell[UP][0][11].sign, 1);
    /* In the window after the next. */
    CHECK_EQ(STANDS({ 157, 210 }, { 175, 225 }, { 229, 290 }, { 283, 365 },
                    { 200, 300 }, { 141, 190 }),
             1u << 5);
    /* One later is no fall of that climb. */
    CHECK_EQ(STANDS({ 157, 210 }, { 175, 225 }, { 229, 290 }, { 283, 365 },
                    { 200, 300 }, { 190, 280 }, { 120, 190 }),
             0u);
    /* Two rises are scatter. */
    CHECK_EQ(STANDS({ 175, 225 }, { 229, 290 }, { 283, 365 }, { 120, 300 }),
             0u);
    /* Not to half. */
    CHECK_EQ(STANDS({ 157, 210 }, { 175, 225 }, { 229, 290 }, { 283, 365 },
                    { 142, 300 }, { 142, 300 }),
             0u);
    /* A top under 100mA. */
    CHECK_EQ(STANDS({ 20, 40 }, { 40, 70 }, { 70, 120 }, { 99, 150 },
                    { 20, 40 }),
             0u);
}

TEST_CASE(every_finding_has_a_word)
{
    for (int i = 0; i < (int)SERVO_LOAD_IS_COUNT; ++i) {
        CHECK(servo_load_word((servo_load_is_t)i)[0] != '\0');
    }
    CHECK_STR_EQ(servo_load_word(SERVO_LOAD_IS_COUNT), "");
    CHECK_STR_EQ(servo_load_word(SERVO_LOAD_IS_PULL), "load pulls one way");
}

int main(void)
{
    RUN(a_hanging_weight_reads_as_a_pull_and_never_as_friction);
    RUN(the_free_servo_twice_is_too_small_to_see);
    RUN(the_servo_that_jerks_at_200g_gives_no_figure);
    RUN(each_load_of_the_model_reads_as_what_it_is);
    RUN(a_free_run_that_draws_more_is_refused);
    RUN(a_wider_free_run_serves_a_narrower_loaded_one);
    RUN(the_findings_turn_at_their_limits);
    RUN(the_noise_is_the_scatter_from_pass_to_pass);
    RUN(a_sign_under_100ma_over_the_free_servo_leaves_no_pass_out);
    RUN(a_servo_that_stands_in_two_passes_of_a_way_gives_no_figure);
    RUN(a_bin_a_pass_did_not_cross_is_left_out_of_all);
    RUN(only_two_whole_curves_of_one_servo_are_compared);
    RUN(a_range_is_200_to_1500us);
    RUN(a_window_outside_the_curve_changes_nothing);
    RUN(a_plateau_is_two_flat_windows_from_100ma_on);
    RUN(a_climb_that_falls_to_half_is_a_servo_that_broke_loose);
    RUN(every_finding_has_a_word);
    return test_summary("servo_load");
}
