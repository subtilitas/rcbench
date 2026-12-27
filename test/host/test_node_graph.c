/**
 * @file
 * @brief The display node's graph model without hardware
 *         (firmware/node/main/screen/node_graph.c).
 *
 * The failures this is about: a PEAK that misses the run's highest sample
 * or sits in the wrong column, a 20ms spike lost between two columns, a
 * ring that drops or repeats a window at its wrap, a gap drawn as 0A, a
 * run started by one window, a clock that jumps at the 2^32µs wrap of
 * t_node or writes 60.0s as "00:60.0", totals that break at the 40-bit
 * wrap of CHARGE and ENERGY, a hold that leaves the peak or the totals,
 * and an axis one ladder step off at its boundary or shrinking in a run.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "f5b_replay.h"
#include "node_graph.h"
#include "rcnode.h"

/** @brief The graph screen's inner columns. */
#define COLS 186

/** @brief The model under test, too big for a stack frame of a case. */
static ng_t s_g;

/** @brief The columns of the last ng_columns() call. */
static ng_col_t s_col[NG_COLS_MAX];

/**
 * @brief A window of a fixed current and voltage.
 * @param t_node The window's end, µs.
 * @param ma     The mean and highest current, mA.
 * @param mv     The voltage, mV.
 * @param w      Receives the window.
 */
static void flat(uint32_t t_node, int32_t ma, int32_t mv, rcnode_pwr_win_t *w)
{
    memset(w, 0, sizeof *w);
    w->hdr.type = RCNODE_T_PWR_WIN;
    w->hdr.t_node = t_node;
    w->n = 17u;
    w->i_mean = ma * 1000;
    w->i_max = ma * 1000;
    w->v_mean = rcnode_v_field(mv * 1000);
    w->v_min = w->v_mean;
}

/**
 * @brief Feed @p n windows of a fixed current at 40V, 20ms apart.
 * @param t The clock, µs; advanced.
 * @param n Windows.
 * @param a The current, A.
 */
static void feed_flat(uint32_t *t, int n, int32_t a)
{
    rcnode_pwr_win_t w;
    for (int k = 0; k < n; ++k) {
        *t += 20000u;
        flat(*t, a * 1000, 40000, &w);
        ng_window(&s_g, &w);
    }
}

/**
 * @brief The F5B replay: @p rest_ms at rest, then the run up to @p run_ms
 *        after the throttle.
 * @param rest_ms Rest before the throttle, ms, a multiple of 20.
 * @param run_ms  The last window's end after the throttle, ms, a multiple of 20.
 */
static void replay(int rest_ms, int run_ms)
{
    ng_init(&s_g);
    rcnode_pwr_win_t w;
    for (int t = -rest_ms + 20; t <= run_ms; t += 20) {
        f5b_window((int64_t)t * 1000, (uint32_t)(1000000 + rest_ms * 1000 + t * 1000), &w);
        ng_window(&s_g, &w);
    }
}

TEST_CASE(the_f5b_replay_peaks_at_196a_0_4s_in_the_highest_column)
{
    replay(5000, 1000);
    int32_t pk = 0;
    int col = -1;
    CHECK(ng_peak(&s_g, COLS, &pk, &col));
    CHECK(pk >= F5B_PEAK_MA - 300 && pk <= F5B_PEAK_MA);
    /* The window that ends at 420ms holds 0.402s: 29 windows before the
     * newest (1000ms), window 220 of 250 from the oldest.  Column c starts
     * at window floor(c x 250 / 186): 164 starts at 220. */
    CHECK_EQ(col, 164);
    CHECK_EQ(ng_columns(&s_g, COLS, s_col), COLS);
    int top = 0;
    for (int c = 1; c < COLS; ++c) {
        if (s_col[c].a != NG_NONE && s_col[c].a > s_col[top].a) {
            top = c;
        }
    }
    CHECK(top >= col - 1 && top <= col + 1);
    CHECK(s_col[top].a > 190000);
    /* The run started 100ms into the throttle: 5 windows above 5A. */
    CHECK(s_g.run);
    CHECK_EQ(ng_cells(&s_g), 10);
    ng_axes_t ax;
    ng_axes(&s_g, &ax);
    CHECK_EQ(ax.a_top, 200000);
    CHECK_EQ(ax.a_bot, -30000);
    CHECK_EQ(ax.v_top, 41000);
    CHECK_EQ(ax.v_bot, 32800);
    CHECK_EQ(ax.w_top, 8200);
    for (int c = 0; c < COLS; ++c) {
        CHECK(s_col[c].v != NG_NONE);
        CHECK(s_col[c].v >= ax.v_bot && s_col[c].v <= ax.v_top);
        CHECK(s_col[c].w <= ax.w_top);
    }
    CHECK(ng_peak_w(&s_g) > 6500 && ng_peak_w(&s_g) < 6800);
}

TEST_CASE(the_f5b_cut_reaches_minus_25a_below_zero_and_inside_the_axis)
{
    replay(3000, 2000);
    CHECK_EQ(ng_columns(&s_g, COLS, s_col), COLS);
    int32_t lo = 0;
    for (int c = 0; c < COLS; ++c) {
        if (s_col[c].a != NG_NONE && s_col[c].a < lo) {
            lo = s_col[c].a;
        }
    }
    ng_axes_t ax;
    ng_axes(&s_g, &ax);
    CHECK(lo <= -24000 && lo >= -25000);
    CHECK(lo > ax.a_bot);
    /* The voltage recovers to 39V and stays on its axis. */
    CHECK(s_col[COLS - 1].v > 39000 && s_col[COLS - 1].v < ax.v_top);
}

TEST_CASE(the_ring_holds_the_last_250_windows_at_255_256_and_257)
{
    static const int counts[] = { 249, 250, 255, 256, 257, 600 };
    for (size_t k = 0; k < sizeof counts / sizeof counts[0]; ++k) {
        ng_init(&s_g);
        rcnode_pwr_win_t w;
        for (int i = 1; i <= counts[k]; ++i) {
            flat((uint32_t)i * 20000u, i, 40000, &w);
            ng_window(&s_g, &w);
        }
        CHECK_EQ(ng_columns(&s_g, NG_SPAN, s_col), NG_SPAN);
        /* One window a column: the newest on the right. */
        CHECK_EQ(s_col[NG_SPAN - 1].a, counts[k]);
        if (counts[k] < NG_SPAN) {
            CHECK_EQ(s_col[0].a, NG_NONE);
            CHECK_EQ(s_col[1].a, 1);
        } else {
            CHECK_EQ(s_col[0].a, counts[k] - NG_SPAN + 1);
        }
        for (int c = 1; c < NG_SPAN; ++c) {
            if (s_col[c - 1].a != NG_NONE) {
                CHECK_EQ(s_col[c].a, s_col[c - 1].a + 1);
            }
        }
        CHECK_EQ(s_g.count, counts[k] < NG_RING ? counts[k] : NG_RING);
    }
}

TEST_CASE(a_window_without_a_sample_or_a_current_is_a_gap_not_0a)
{
    ng_init(&s_g);
    uint32_t t = 0u;
    feed_flat(&t, 10, 20);
    rcnode_pwr_win_t w;
    flat(t += 20000u, 0, 40000, &w);
    w.i_mean = 0;
    w.i_max = RCNODE_I_NONE;
    ng_window(&s_g, &w);
    flat(t += 20000u, 0, 0, &w);
    w.n = 0u;
    w.i_mean = 0;
    w.i_max = RCNODE_I_NONE;
    w.v_mean = 0u;
    w.v_min = RCNODE_V_NONE;
    ng_window(&s_g, &w);
    CHECK_EQ(ng_columns(&s_g, NG_SPAN, s_col), NG_SPAN);
    CHECK_EQ(s_col[NG_SPAN - 2].a, NG_NONE);
    CHECK_EQ(s_col[NG_SPAN - 2].w, NG_NONE);
    CHECK_EQ(s_col[NG_SPAN - 2].v, 40000);
    CHECK_EQ(s_col[NG_SPAN - 1].a, NG_NONE);
    CHECK_EQ(s_col[NG_SPAN - 1].v, NG_NONE);
    CHECK_EQ(s_col[NG_SPAN - 3].a, 20000);
    /* A gap neither starts a run nor sets the PEAK. */
    int32_t pk = 0;
    CHECK(ng_peak(&s_g, COLS, &pk, NULL));
    CHECK_EQ(pk, 20000);
    CHECK(!ng_peak(&s_g, 0, &pk, NULL));
    CHECK_EQ(ng_columns(&s_g, NG_COLS_MAX + 1, s_col), 0);
}

TEST_CASE(a_single_20ms_spike_keeps_its_196a_in_every_position)
{
    for (int pos = 0; pos < NG_SPAN; ++pos) {
        ng_init(&s_g);
        rcnode_pwr_win_t w;
        for (int i = 0; i < NG_SPAN; ++i) {
            flat((uint32_t)(i + 1) * 20000u, i == pos ? 196000 : 0, 40000, &w);
            ng_window(&s_g, &w);
        }
        CHECK_EQ(ng_columns(&s_g, COLS, s_col), COLS);
        int32_t hi = 0;
        int hi_c = -1;
        for (int c = 0; c < COLS; ++c) {
            if (s_col[c].a > hi) {
                hi = s_col[c].a;
                hi_c = c;
            }
        }
        CHECK_EQ(hi, 196000);
        int32_t pk = 0;
        int col = -1;
        CHECK(ng_peak(&s_g, COLS, &pk, &col));
        CHECK_EQ(pk, 196000);
        CHECK_EQ(col, hi_c);
    }
}

TEST_CASE(a_run_needs_5_windows_in_a_row_above_5a)
{
    ng_init(&s_g);
    uint32_t t = 0u;
    feed_flat(&t, 10, 0);
    feed_flat(&t, 4, 6);
    feed_flat(&t, 1, 5);   /* 5000mA is not above 5A */
    CHECK(!s_g.run);
    CHECK_EQ(ng_clock_ds(&s_g), 0u);
    CHECK_EQ(ng_cells(&s_g), 0);
    feed_flat(&t, 4, 6);
    CHECK(!s_g.run);
    feed_flat(&t, 1, 6);
    CHECK(s_g.run);
    CHECK_EQ(ng_clock_ds(&s_g), 1u);   /* 100ms in */
    /* The rest voltage is the last window's before the run. */
    CHECK_EQ(s_g.run_rest_mv, 40000);
    CHECK_EQ(ng_cells(&s_g), 10);
    /* The run goes on below the threshold. */
    feed_flat(&t, 10, 0);
    CHECK(s_g.run);
    CHECK_EQ(ng_clock_ds(&s_g), 3u);
}

TEST_CASE(the_clock_writes_59_9s_and_60_0s_and_holds_at_99_59_9)
{
    char b[12];
    CHECK_EQ(ng_fmt_clock(0u, b, sizeof b), 7u);
    CHECK_STR_EQ(b, "00:00.0");
    (void)ng_fmt_clock(599u, b, sizeof b);
    CHECK_STR_EQ(b, "00:59.9");
    (void)ng_fmt_clock(600u, b, sizeof b);
    CHECK_STR_EQ(b, "01:00.0");
    (void)ng_fmt_clock(99u * 600u + 599u, b, sizeof b);
    CHECK_STR_EQ(b, "99:59.9");
    (void)ng_fmt_clock(UINT32_MAX, b, sizeof b);
    CHECK_STR_EQ(b, "99:59.9");
    CHECK_EQ(ng_fmt_clock(0u, b, 7u), 0u);
    CHECK_EQ(ng_fmt_clock(0u, NULL, 8u), 0u);
    /* 2,995 windows after the start: 100ms + 59.9s = 60.0s. */
    ng_init(&s_g);
    uint32_t t = 0u;
    feed_flat(&t, 5, 10);
    feed_flat(&t, 2994, 10);
    CHECK_EQ(ng_clock_ds(&s_g), 599u);
    (void)ng_fmt_clock(ng_clock_ds(&s_g), b, sizeof b);
    CHECK_STR_EQ(b, "00:59.9");
    feed_flat(&t, 1, 10);
    (void)ng_fmt_clock(ng_clock_ds(&s_g), b, sizeof b);
    CHECK_STR_EQ(b, "01:00.0");
}

TEST_CASE(the_clock_crosses_the_2_32us_wrap_of_t_node)
{
    ng_init(&s_g);
    uint32_t t = UINT32_MAX - 150000u;   /* 7.5 windows before the wrap */
    feed_flat(&t, 5, 10);
    CHECK_EQ(ng_clock_ds(&s_g), 1u);
    feed_flat(&t, 20, 10);               /* across the wrap */
    CHECK(t < 400000u);
    CHECK_EQ(ng_clock_ds(&s_g), 5u);     /* 100ms + 400ms */
    CHECK_EQ(s_g.run_us, 500000u);
}

/**
 * @brief An accumulator packet with both counts read.
 * @param epoch  The set-ups.
 * @param charge CHARGE, 40 bits.
 * @param energy ENERGY, 40 bits.
 * @param a      Receives the packet.
 */
static void acc(uint8_t epoch, uint64_t charge, uint64_t energy,
                rcnode_pwr_acc_t *a)
{
    memset(a, 0, sizeof *a);
    a->hdr.type = RCNODE_T_PWR_ACC;
    a->flags = RCNODE_AF_CHARGE_OK | RCNODE_AF_ENERGY_OK | RCNODE_AF_ONLINE;
    a->epoch = epoch;
    a->charge = charge & 0xFFFFFFFFFFull;
    a->energy = energy & 0xFFFFFFFFFFull;
}

TEST_CASE(totals_cross_the_40_bit_charge_wrap_and_a_restart)
{
    /* 125µΩ at ADCRANGE 1: CURRENT_LSB 625µA, 625µC and 32mJ a step. */
    ina228_cal_t cal;
    CHECK_EQ(ina228_calibrate(125u, 300000u, &cal), INA228_SETUP_OK);
    CHECK_EQ(cal.adcrange, 1u);
    ng_init(&s_g);
    rcnode_pwr_acc_t a;
    const uint64_t top = 1ull << 40;
    acc(1u, top - 1000u, 2000u, &a);
    ng_acc(&s_g, &a, &cal);                     /* before the run: the start */
    int64_t mwh = -1;
    int64_t mah = -1;
    CHECK(!ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mwh, 0);
    uint32_t t = 0u;
    feed_flat(&t, 5, 100);
    CHECK(s_g.run);
    /* 5,760,000 steps of 625µC = 1,000mAh, CHARGE across its wrap from
     * -1000; 1,125,000 steps of 32mJ = 10,000mWh.  ENERGY never wraps on a
     * bench (2^40 steps): a fall is a restart (rcnode_acc_restarted()). */
    acc(1u, 5760000u - 1000u, 1125000u + 2000u, &a);
    ng_acc(&s_g, &a, &cal);
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mwh, 10000);
    CHECK_EQ(mah, 1000);
    /* Charge flowing back: CHARGE falls. */
    acc(1u, 5760000u - 1000u - 2880000u, 1125000u + 2000u, &a);
    ng_acc(&s_g, &a, &cal);
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mah, 500);
    /* A set-up restarts the counts: the new count adds from 0. */
    acc(2u, 2880000u, 1125000u, &a);
    ng_acc(&s_g, &a, &cal);
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mah, 1000);
    CHECK_EQ(mwh, 20000);
    /* A packet without both counts is not taken. */
    acc(2u, 0u, 0u, &a);
    a.flags = RCNODE_AF_ONLINE;
    ng_acc(&s_g, &a, &cal);
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mwh, 20000);
    /* A packet without a calibration is not taken. */
    acc(2u, 2880000u * 2u, 1125000u * 2u, &a);
    ng_acc(&s_g, &a, NULL);
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mwh, 20000);
}

TEST_CASE(the_hold_resets_peak_clock_and_totals_and_keeps_the_graph)
{
    ina228_cal_t cal;
    CHECK_EQ(ina228_calibrate(125u, 300000u, &cal), INA228_SETUP_OK);
    replay(3000, 1000);
    rcnode_pwr_acc_t a;
    acc(0u, 0u, 0u, &a);
    ng_acc(&s_g, &a, &cal);
    acc(0u, 1000u, 1000u, &a);
    ng_acc(&s_g, &a, &cal);
    int64_t mwh = 0;
    CHECK(ng_totals(&s_g, &mwh, NULL));
    CHECK(mwh > 0);
    CHECK(ng_clock_ds(&s_g) > 0u);
    ng_reset(&s_g);
    int32_t pk = 0;
    CHECK(!ng_peak(&s_g, COLS, &pk, NULL));
    CHECK_EQ(ng_clock_ds(&s_g), 0u);
    CHECK(!ng_totals(&s_g, &mwh, NULL));
    CHECK_EQ(mwh, 0);
    CHECK_EQ(ng_peak_w(&s_g), 0);
    CHECK_EQ(ng_cells(&s_g), 0);
    CHECK_EQ(ng_columns(&s_g, COLS, s_col), COLS);
    CHECK(s_col[COLS / 2].a != NG_NONE);
    /* The axis starts again at 50A. */
    ng_axes_t ax;
    ng_axes(&s_g, &ax);
    CHECK_EQ(ax.a_top, 50000);
    /* The next window sets the PEAK. */
    rcnode_pwr_win_t w;
    flat(s_g.t_last + 20000u, 3000, 40000, &w);
    ng_window(&s_g, &w);
    CHECK(ng_peak(&s_g, COLS, &pk, NULL));
    CHECK_EQ(pk, 3000);
}

TEST_CASE(axis_steps_at_each_ladder_boundary_and_never_shrink_in_a_run)
{
    CHECK_EQ(ng_a_top(NG_NONE), 50000);
    CHECK_EQ(ng_a_top(-25000), 50000);
    CHECK_EQ(ng_a_top(50000), 50000);
    CHECK_EQ(ng_a_top(50001), 100000);
    CHECK_EQ(ng_a_top(100000), 100000);
    CHECK_EQ(ng_a_top(100001), 200000);
    CHECK_EQ(ng_a_top(200000), 200000);
    CHECK_EQ(ng_a_top(200001), 300000);
    CHECK_EQ(ng_a_top(300000), 300000);
    CHECK_EQ(ng_a_top(300001), 500000);
    CHECK_EQ(ng_a_top(500000), 500000);
    CHECK_EQ(ng_a_top(900000), 500000);
    /* The F5B peak leaves the graph after 5s; the axis stays at 200A. */
    replay(3000, 8000);
    int32_t pk = 0;
    CHECK(ng_peak(&s_g, COLS, &pk, NULL));
    CHECK_EQ(pk, 0);
    ng_axes_t ax;
    ng_axes(&s_g, &ax);
    CHECK_EQ(ax.a_top, 200000);
    CHECK_EQ(ax.a_bot, -30000);
    /* The voltage top is the rest at the run's start, not the recovery. */
    CHECK_EQ(ax.v_top, 41000);
    /* Rest exactly on a volt stays on it. */
    ng_init(&s_g);
    uint32_t t = 0u;
    feed_flat(&t, 3, 0);
    ng_axes(&s_g, &ax);
    CHECK_EQ(ax.v_top, 40000);
    CHECK_EQ(ax.v_bot, 32000);
    CHECK_EQ(ax.w_top, 2000);
    ng_init(&s_g);
    ng_axes(&s_g, &ax);
    CHECK_EQ(ax.v_top, 0);
    CHECK_EQ(ax.w_top, 0);
}

TEST_CASE(an_accumulator_packet_during_the_debounce_counts_for_the_run)
{
    /* 125µΩ: 625µC a step.  The packet before the 5A windows is the
     * start; one lands after the 2nd of the 5 windows, one after the run. */
    ina228_cal_t cal;
    CHECK_EQ(ina228_calibrate(125u, 300000u, &cal), INA228_SETUP_OK);
    ng_init(&s_g);
    uint32_t t = 0u;
    feed_flat(&t, 10, 0);
    rcnode_pwr_acc_t a;
    acc(1u, 0u, 0u, &a);
    ng_acc(&s_g, &a, &cal);
    feed_flat(&t, 2, 10);
    acc(1u, 2880000u, 562500u, &a);      /* 500mAh, 5,000mWh */
    ng_acc(&s_g, &a, &cal);
    feed_flat(&t, 3, 10);
    CHECK(s_g.run);
    acc(1u, 5760000u, 1125000u, &a);     /* 500mAh, 5,000mWh more */
    ng_acc(&s_g, &a, &cal);
    int64_t mwh = 0;
    int64_t mah = 0;
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mah, 1000);
    CHECK_EQ(mwh, 10000);
    /* A debounce that breaks drops what it counted. */
    ng_init(&s_g);
    feed_flat(&t, 3, 0);
    acc(1u, 0u, 0u, &a);
    ng_acc(&s_g, &a, &cal);
    feed_flat(&t, 2, 10);
    acc(1u, 2880000u, 562500u, &a);
    ng_acc(&s_g, &a, &cal);
    feed_flat(&t, 1, 0);
    feed_flat(&t, 5, 10);
    acc(1u, 5760000u, 1125000u, &a);
    ng_acc(&s_g, &a, &cal);
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mah, 500);
}

TEST_CASE(skipped_windows_become_gaps_and_break_the_debounce)
{
    ng_init(&s_g);
    uint32_t t = 0u;
    feed_flat(&t, 10, 20);
    /* The next window ends 200ms after the last: 9 windows skipped. */
    t += 180000u;
    feed_flat(&t, 1, 20);
    CHECK_EQ(s_g.count, 20u);
    CHECK_EQ(ng_columns(&s_g, NG_SPAN, s_col), NG_SPAN);
    CHECK_EQ(s_col[NG_SPAN - 1].a, 20000);
    for (int c = NG_SPAN - 10; c < NG_SPAN - 1; ++c) {
        CHECK_EQ(s_col[c].a, NG_NONE);
    }
    CHECK_EQ(s_col[NG_SPAN - 11].a, 20000);
    /* 3 windows above, a skipped one, 2 above: no run. */
    ng_init(&s_g);
    t = 0u;
    feed_flat(&t, 5, 0);
    feed_flat(&t, 3, 10);
    t += 20000u;
    feed_flat(&t, 2, 10);
    CHECK(!s_g.run);
    feed_flat(&t, 3, 10);
    CHECK(s_g.run);
    CHECK_EQ(ng_clock_ds(&s_g), 1u);
    /* A stall of 10s fills the ring with gaps, not more. */
    t += 10000000u;
    feed_flat(&t, 1, 10);
    CHECK_EQ(s_g.count, NG_RING);
    CHECK_EQ(ng_clock_ds(&s_g), 101u);
}

TEST_CASE(a_shunt_changed_in_a_run_keeps_the_totals_counted_before)
{
    /* 1,000mAh counted on 125µΩ (625µC a step), then the panel writes
     * 250µΩ: the set-up restarts the counts (a new epoch), and 2,880,000
     * steps of 312.5µC add 250mAh, not 500mAh. */
    ina228_cal_t c125;
    ina228_cal_t c250;
    CHECK_EQ(ina228_calibrate(125u, 300000u, &c125), INA228_SETUP_OK);
    CHECK_EQ(ina228_calibrate(250u, 160000u, &c250), INA228_SETUP_OK);
    ng_init(&s_g);
    uint32_t t = 0u;
    feed_flat(&t, 3, 0);
    rcnode_pwr_acc_t a;
    acc(1u, 0u, 0u, &a);
    ng_acc(&s_g, &a, &c125);
    feed_flat(&t, 5, 10);
    acc(1u, 5760000u, 1125000u, &a);
    ng_acc(&s_g, &a, &c125);
    int64_t mwh = 0;
    int64_t mah = 0;
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mah, 1000);
    CHECK_EQ(mwh, 10000);
    acc(2u, 2880000u, 1125000u, &a);
    ng_acc(&s_g, &a, &c250);
    CHECK(ng_totals(&s_g, &mwh, &mah));
    CHECK_EQ(mah, 1250);
    CHECK_EQ(mwh, 15000);
}

int main(void)
{
    RUN(the_f5b_replay_peaks_at_196a_0_4s_in_the_highest_column);
    RUN(the_f5b_cut_reaches_minus_25a_below_zero_and_inside_the_axis);
    RUN(the_ring_holds_the_last_250_windows_at_255_256_and_257);
    RUN(a_window_without_a_sample_or_a_current_is_a_gap_not_0a);
    RUN(a_single_20ms_spike_keeps_its_196a_in_every_position);
    RUN(a_run_needs_5_windows_in_a_row_above_5a);
    RUN(the_clock_writes_59_9s_and_60_0s_and_holds_at_99_59_9);
    RUN(the_clock_crosses_the_2_32us_wrap_of_t_node);
    RUN(totals_cross_the_40_bit_charge_wrap_and_a_restart);
    RUN(the_hold_resets_peak_clock_and_totals_and_keeps_the_graph);
    RUN(axis_steps_at_each_ladder_boundary_and_never_shrink_in_a_run);
    RUN(an_accumulator_packet_during_the_debounce_counts_for_the_run);
    RUN(skipped_windows_become_gaps_and_break_the_debounce);
    RUN(a_shunt_changed_in_a_run_keeps_the_totals_counted_before);
    return test_summary("node_graph");
}
