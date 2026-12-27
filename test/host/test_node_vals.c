/**
 * @file
 * @brief The values the nodes' screens show
 *         (firmware/node/main/screen/node_vals.c), on the critical sections of
 *         nc_stub/, which this suite counts.
 *
 * Under test: what `pwr` hands over reaches the frame, the graph's copy, the
 * totals and the LED strip; RESET starts the highest and lowest and the run
 * again and corrects the frame on screen; SAVE clears the frame too; the
 * hottest tile that answers, a tile out of range dropped; the calibration
 * kept when a packet has none; the run's charge and energy, each in its own
 * total; the language, English for another value; and every call takes the
 * lock once and gives it back.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "freertos/task.h"

#include "node_vals.h"

static int g_depth;   /**< critical sections open */
static int g_enters;  /**< entered since the last look */

void nc_stub_enter(portMUX_TYPE *m)
{
    (void)m;
    CHECK_EQ(g_depth, 0);
    ++g_depth;
    ++g_enters;
}

void nc_stub_exit(portMUX_TYPE *m)
{
    (void)m;
    --g_depth;
    CHECK_EQ(g_depth, 0);
}

/** @brief The lock was taken once since the last look, and given back. */
static void locked_once(void)
{
    CHECK_EQ(g_enters, 1);
    CHECK_EQ(g_depth, 0);
    g_enters = 0;
}

/** @brief A closed window of @p ma at @p mv, 20ms after the last. */
static void window(int32_t ma, uint16_t mv)
{
    static uint32_t t;
    rcnode_pwr_win_t w;

    memset(&w, 0, sizeof w);
    t += 20000u;
    w.hdr.type = RCNODE_T_PWR_WIN;
    w.hdr.t_node = t;
    w.n = 17u;
    w.i_mean = ma * 1000;
    w.i_max = ma * 1000;
    w.v_mean = (uint16_t)(mv / 2u);
    w.v_min = (uint16_t)(mv / 2u);
    node_vals_window(&w);
    locked_once();
}

/** @brief Power-on. */
static void fresh(void)
{
    node_vals_init();
    locked_once();
    for (int k = 0; k < NGV_TILES; ++k) {
        node_vals_temp(k, false, 0);
        locked_once();
    }
}

TEST_CASE(the_windows_reach_the_frame_the_graph_and_the_strip)
{
    nv_frame_t f;
    ls_input_t in;
    static ng_t g;
    ngv_temp_t t[NGV_TILES];

    fresh();
    memset(&f, 0, sizeof f);
    window(5000, 12000u);
    window(20000, 11000u);
    node_vals_temp(3, true, 41000);
    locked_once();
    node_vals_frame(&f);
    locked_once();
    CHECK(f.ok);
    CHECK(f.val[NV_Q_V] <= 12000 && f.val[NV_Q_V] >= 11000);
    node_vals_graph(&g, t);
    locked_once();
    CHECK_EQ(g.count, 2u);
    CHECK(t[3].ok);
    CHECK_EQ(t[3].mdeg, 41000);
    CHECK(!t[2].ok);
    node_vals_light(&in);
    locked_once();
    CHECK_EQ(in.power_mw, 220000);
    CHECK(in.temp_ok);
}

TEST_CASE(a_reset_starts_the_extremes_and_the_run_again)
{
    nv_frame_t f;
    static ng_t g;
    ngv_temp_t t[NGV_TILES];
    nv_stats_t none;

    fresh();
    memset(&f, 0, sizeof f);
    for (int k = 0; k < 20; ++k) {
        window(20000, 11000u);
    }
    node_vals_frame(&f);
    locked_once();
    node_vals_graph(&g, t);
    locked_once();
    CHECK(g.run);
    nv_stats_init(&none);
    CHECK(memcmp(&f.ext[NV_Q_A], &none.ext[NV_Q_A], sizeof f.ext[0]) != 0);
    const int32_t shown = f.val[NV_Q_A];
    node_vals_reset(&f);
    locked_once();
    CHECK_EQ(memcmp(f.ext, none.ext, sizeof f.ext), 0);
    CHECK_EQ(f.val[NV_Q_A], shown);         /* the reading stays */
    node_vals_graph(&g, t);
    locked_once();
    CHECK(!g.run);
    CHECK_EQ(g.count, 20u);                 /* the windows on the graph stay */
    /* SAVE in SETUP: the frame too. */
    for (int k = 0; k < 20; ++k) {
        window(20000, 11000u);
    }
    node_vals_graph(&g, t);
    locked_once();
    CHECK(g.run);
    node_vals_frame(&f);
    locked_once();
    node_vals_restart(&f);
    locked_once();
    CHECK(!f.ok);
    CHECK_EQ(f.val[NV_Q_A], 0);
    node_vals_frame(&f);
    locked_once();
    CHECK(!f.ok);
    node_vals_graph(&g, t);
    locked_once();
    CHECK(!g.run);                          /* and the run */
}

TEST_CASE(the_totals_name_the_hottest_tile_and_keep_the_calibration)
{
    node_vals_totals_t t;
    rcnode_pwr_acc_t a;
    ina228_cal_t cal;

    fresh();
    node_vals_totals(&t);
    locked_once();
    CHECK(!t.temp_ok);
    CHECK(!t.acc);
    CHECK(!t.have_cal);
    node_vals_temp(-1, true, 99000);
    node_vals_temp(NGV_TILES, true, 99000);
    CHECK_EQ(g_enters, 0);
    node_vals_temp(1, true, -5000);
    locked_once();
    node_vals_totals(&t);
    locked_once();
    CHECK(t.temp_ok);
    CHECK_EQ(t.temp_mdeg, -5000);
    node_vals_temp(6, true, 30000);
    locked_once();
    node_vals_temp(7, false, 80000);        /* no answer */
    locked_once();
    memset(&a, 0, sizeof a);
    a.flags = RCNODE_AF_CHARGE_OK | RCNODE_AF_ENERGY_OK;
    memset(&cal, 0, sizeof cal);
    cal.shunt_uohm = 125u;
    cal.adcrange = 1u;
    node_vals_acc(&a, &cal);
    locked_once();
    node_vals_acc(&a, NULL);
    locked_once();
    node_vals_totals(&t);
    locked_once();
    CHECK_EQ(t.temp_mdeg, 30000);
    CHECK(t.acc);
    CHECK(t.have_cal);
    CHECK_EQ(t.cal.shunt_uohm, 125u);
    CHECK_EQ(t.cal.adcrange, 1u);
}

TEST_CASE(the_totals_carry_the_runs_charge_and_energy_apart)
{
    /* 125uOhm at ADCRANGE 1 with SHUNT_CAL 4096: 625uC and 32mJ a step. */
    const ina228_cal_t cal = { .shunt_uohm = 125u, .shunt_cal = 4096u,
                               .adcrange = 1u };
    rcnode_pwr_acc_t a;
    node_vals_totals_t t;
    nv_frame_t f;

    fresh();
    memset(&f, 0, sizeof f);
    node_vals_restart(&f);
    locked_once();
    for (int k = 0; k < 20; ++k) {
        window(20000, 11000u);
    }
    memset(&a, 0, sizeof a);
    a.flags = RCNODE_AF_CHARGE_OK | RCNODE_AF_ENERGY_OK;
    node_vals_acc(&a, &cal);
    locked_once();
    node_vals_totals(&t);
    locked_once();
    CHECK(t.acc);
    CHECK_EQ(t.q_uc, 0);
    CHECK_EQ(t.e_mj, 0);
    a.charge = 1000u;
    a.energy = 500u;
    node_vals_acc(&a, &cal);
    locked_once();
    node_vals_totals(&t);
    locked_once();
    CHECK_EQ(t.q_uc, 625000);
    CHECK_EQ(t.e_mj, 16000);
}

TEST_CASE(another_language_is_english)
{
    CHECK_EQ(node_vals_lang(), RCNODE_LANG_EN);
    node_vals_set_lang(RCNODE_LANG_DE);
    CHECK_EQ(node_vals_lang(), RCNODE_LANG_DE);
    node_vals_set_lang(77u);
    CHECK_EQ(node_vals_lang(), RCNODE_LANG_EN);
    CHECK_EQ(g_enters, 0);
}

int main(void)
{
    RUN(the_windows_reach_the_frame_the_graph_and_the_strip);
    RUN(a_reset_starts_the_extremes_and_the_run_again);
    RUN(the_totals_name_the_hottest_tile_and_keep_the_calibration);
    RUN(the_totals_carry_the_runs_charge_and_energy_apart);
    RUN(another_language_is_english);
    return test_summary("node_vals");
}
