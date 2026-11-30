/**
 * @file servo_sweep_csv.h
 * @brief SERVO runs as the logger writes them (log_writer_servo_row()),
 *        swept by the bench's own curve (servo_sweep.h) on servo_sim's
 *        servo: the pulse the sweep commands, the current servo_sim
 *        reports for it, the horn's angle from servo_sim's position, a row
 *        every 53ms as the panel logs at 19 rows a second.
 *
 * A command of the sweep's units maps to 1000us plus the command: 0 to
 * 1000 is 1000us to 2000us, the center 1500us.  A pause holds the sweep
 * (sweep_pause()) from pause_at_s for pause_s and resumes it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "bench_state.h"
#include "log_writer.h"
#include "servo_sim.h"
#include "servo_sweep.h"

/** @brief The time between two rows, s. */
#define SWEEP_CSV_ROW_S 0.053f

/** @brief One run to write. */
typedef struct {
    sweep_kind_t kind;      /**< the curve                          */
    uint16_t     mhz;       /**< its rate, cycles a second x1000    */
    uint16_t     amplitude; /**< command units each side            */
    uint16_t     dwell_ms;  /**< the hold at each end               */
    int          rows;      /**< rows to write                      */
    float        pause_at_s;/**< a pause from here; 0 for none      */
    float        pause_s;   /**< and its length                     */
} sweep_csv_run_t;

/** @brief Where the rows go. */
typedef struct {
    char  *buf;  /**< the file's text */
    size_t cap;  /**< its bytes       */
    size_t len;  /**< written so far  */
} sweep_csv_sink_t;

/** @brief The sink's write: the bytes appended while they fit. */
static inline int sweep_csv_write(void *ctx, const void *data, size_t len)
{
    sweep_csv_sink_t *k = (sweep_csv_sink_t *)ctx;
    if (k->len + len >= k->cap) {
        return -1;
    }
    memcpy(k->buf + k->len, data, len);
    k->len += len;
    k->buf[k->len] = '\0';
    return (int)len;
}

/**
 * @brief Write one row of a run at @p ts with the pulse @p us.
 * @param w     The writer.
 * @param b     The bench's state.
 * @param t     The run's totals.
 * @param sim   The servo.
 * @param ts    The row's time, s.
 * @param us    The commanded pulse, us.
 */
static inline void sweep_csv_row(log_writer_t *w, const bench_state_t *b,
                                 bench_totals_t *t, servo_sim_t *sim,
                                 float ts, uint16_t us)
{
    log_rail_t r;
    memset(&r, 0, sizeof(r));
    r.i = servo_sim_step(sim, us, (uint32_t)lroundf(ts * 1000.0f));
    r.v = 6.0f - 0.05f * r.i;
    r.p = r.v * r.i;
    r.ok = (uint8_t)(SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT);
    log_rail_count(t, &r, SWEEP_CSV_ROW_S, true);
    const float angle = (sim->position_us - 1500.0f) * 0.09f;
    log_servo_t sv;
    log_servo_unpack(log_servo_pack(true, us, true, angle), false, &sv);
    (void)log_writer_servo_row(w, ts, b, &r, &sv);
}

/**
 * @brief Write run @p run into @p buf.
 * @param buf  Takes the file's text.
 * @param cap  Its bytes.
 * @param run  The run.
 * @return the bytes written.
 */
static inline size_t sweep_csv_make(char *buf, size_t cap,
                                    const sweep_csv_run_t *run)
{
    sweep_csv_sink_t k = { buf, cap, 0u };
    buf[0] = '\0';
    const log_sink_t sink = { .write = sweep_csv_write, .flush = NULL,
                              .ctx = &k };
    log_writer_t w;
    log_writer_init(&w, &sink);
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.valid = true;
    bench_totals_t t;
    bench_totals_reset(&t);
    servo_sim_cfg_t cfg;
    servo_sim_defaults(&cfg);
    /* A free horn over the whole sweep: the stops past its ends. */
    cfg.stop_lo_us = 900;
    cfg.stop_hi_us = 2100;
    servo_sim_t sim;
    servo_sim_init(&sim, &cfg);
    const sweep_cfg_t sc = { run->kind, run->mhz, run->amplitude,
                             run->dwell_ms, 0u };
    sweep_t sw;
    memset(&sw, 0, sizeof(sw));
    (void)sweep_start(&sw, &sc, 0u);
    bool paused = false;
    uint16_t held = SWEEP_CENTER;  /* the command a pause holds */
    for (int i = 0; i < run->rows; ++i) {
        const float ts = SWEEP_CSV_ROW_S * (float)i;
        const uint32_t ms = (uint32_t)lroundf(ts * 1000.0f);
        if (run->pause_s > 0.0f && !paused && ts >= run->pause_at_s) {
            sweep_pause(&sw, ms);
            paused = true;
        }
        if (paused && sw.paused
            && ts >= run->pause_at_s + run->pause_s) {
            (void)sweep_resume(&sw, ms);
        }
        if (!sw.paused) {
            (void)sweep_step(&sw, ms, &held);
        }
        sweep_csv_row(&w, &b, &t, &sim, ts, (uint16_t)(1000u + held));
    }
    return k.len;
}
