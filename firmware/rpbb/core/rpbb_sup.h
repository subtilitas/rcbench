/**
 * @file rpbb_sup.h
 * @brief Core 0's supervision of both rpbb converters: the TPS55285
 *        register models, the EN inputs, the STATUS flags and the INT
 *        outputs, the start requests, the gated output voltage target and
 *        the limit DAC's read-back count.
 *
 * rpbb_sup_step() runs on core 0 with both I2C target interrupts masked
 * (it changes the models), with core 1's latest report
 * (rpbb_ctl_report()) and the DAC state.  Per converter:
 *
 * - EN: while ENk is low, or after a falling edge core 1 counted since the
 *   last step, the model takes EN low (every register to its reset value,
 *   SLVSI72A section 6.3.6) and its I2C block leaves the bus
 *   (@c listen false); with ENk high again the model takes EN high and
 *   the block answers again.
 * - Latch: a new core 1 latch clears MODE.OE of both models (D4).
 * - Start: each MODE.OE change from 0 to 1 is a start request.  It goes
 *   to core 1 (@c start_seq) once the gated target equals the register
 *   target and the VLIM level read back covers it, so a target and OE
 *   written together are checked against the new target.  A start refused
 *   by EN, an open NTC or the latch clears MODE.OE again, so the host
 *   reads OE 0; an output above the new target refuses nothing.
 * - Stop: each host write of OE 0 counts in the model (@c oe_offs).  A
 *   count core 0 had not seen is a stop request (@c stop_seq), and an OE
 *   of 1 after it a new start request, also when both writes came
 *   between two steps.
 * - STATUS: the fault bits core 1 collected since the last report set
 *   their flags; the bits present in the last tick stay set (a STATUS read
 *   sets them again at once).  STATUS[1:0] follow the mode.
 * - INT: NINTk is low while a STATUS flag is set whose CDC mask bit is 1
 *   (tps55285_target_int()).
 * - Target: the register's output voltage and cable compensation go to
 *   core 1 only once the VLIM level that was read back covers the highest
 *   target they reach, the set value plus the compensation at 6.35A
 *   (rpbb_map_cover_mv(), rpbb_vlim_mv() at or below the level), so on a
 *   rising target VLIM is up before the ramp starts; lower values go at
 *   once.  The DAC takes the register's highest target as its final
 *   target, and core 1's present target (or, while off, the gated highest
 *   target) as its present target.
 *
 * Discharge: while MODE.DISCHG is 1, MODE.OE is 0, ENk high and the
 * converter neither runs nor is held by a clamp event, the discharge (rpbb_dis.h) ramps
 * VLIM down from VOUT_PRE in steps timed by the CLAMPk high time, and lets
 * DISCHk
 * go high below 1.0V; while it runs, core 1 takes CLAMPk as part of it,
 * not as an over-voltage event, and opens DCON on its 10s request.  It
 * steps on each new core 1 report, with the CLAMPk high time from core
 * 1's tick count.  A start request waits until the VLIM level read back
 * covers the gated target again.
 *
 * Pull down: in a braking stop (a converter that cannot sink the charge,
 * FPWM 0, after the target fell or a start above the new target) the
 * same ramp takes the output down until the stop ends below 112.7% of
 * the target.  From the ramp's first step until the VLIM level read back
 * covers the gated target again, TRIP_Vk does not count (TRIP_Ik does),
 * CLAMPk is no over-voltage event, and no start is sent; a stopped
 * converter does not switch while TRIP_Vk does not count.
 *
 * DAC read-back (rpbb_sup_dac_result()): a failed read-back of a
 * converter's two channels (a NAK, a bus timeout or a code that differs)
 * counts while that converter runs; a good one, or the converter off,
 * clears the count.  The third failure in a row asks core 1 for a latched
 * fault on that converter (owner decision 2026-12-05); one or two are
 * retried.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_SUP_H
#define RPBB_SUP_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_ctl.h"
#include "rpbb_dis.h"
#include "rpbb_map.h"
#include "tps55285_target.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Failed DAC read-backs in a row that latch a running converter. */
#define RPBB_DAC_FAIL_LATCH 3u

/** @brief The limit DAC as core 0 sees it, per converter. */
typedef struct {
    bool armed[2];      /**< both levels of the converter read back */
    int32_t vlim_mv[2]; /**< VLIM level of the last good read-back, mV */
} rpbb_sup_dac_t;

/** @brief Supervision of one converter. */
typedef struct {
    uint32_t en_falls;     /**< EN falls of core 1 taken */
    bool oe_prev;          /**< MODE.OE at the last step */
    uint32_t start_seq;    /**< start requests sent */
    uint32_t start_done;   /**< last start answer taken */
    int32_t vset_mv;       /**< gated output voltage target, mV */
    float cdc_v_per_a;     /**< gated cable compensation, V/A */
    bool start_pending;    /**< a start waits for the gated target */
    uint32_t oe_offs;      /**< model OE 1 to 0 writes taken */
    uint32_t stop_seq;     /**< stop requests sent */
    uint8_t dac_fails;     /**< failed read-backs in a row while running */
    uint32_t dac_fault_seq; /**< DAC fault requests sent */
    rpbb_map_t map;        /**< the register image as targets */
    rpbb_dis_t dis;        /**< output discharge */
    rpbb_dis_out_t dis_out; /**< its last result */
    uint32_t clamp_ticks;  /**< CLAMPk tick count taken */
    bool pull_hold;        /**< a pull down owns VLIM, until it covers */
} rpbb_sup_conv_t;

/** @brief Supervision of the board. */
typedef struct {
    rpbb_sup_conv_t c[2];   /**< per converter */
    uint32_t latch_seen;    /**< core 1 latches taken */
    uint32_t status_seen;   /**< core 1 status hand-over taken */
    uint32_t ticks;         /**< core 1 tick count of the last report taken */
    uint32_t dis_us;        /**< discharge clock from the tick count, us */
} rpbb_sup_t;

/** @brief Outputs of a step for the hardware. */
typedef struct {
    bool listen[2];       /**< I2C block on the bus */
    bool nint[2];         /**< NINTk low */
    int32_t final_mv[2];  /**< DAC final target, mV */
    int32_t now_mv[2];    /**< DAC present target, mV */
    int32_t vlim_mv[2];   /**< VLIM of the discharge ramp, mV; -1 = none */
} rpbb_sup_out_t;

/**
 * @brief Start state: no request sent, gated target 0mV.
 * @param s supervision
 */
void rpbb_sup_init(rpbb_sup_t *s);

/**
 * @brief Run one supervision step.
 * @param s      supervision
 * @param models register models, converter 1 and 2
 * @param r      core 1's latest report
 * @param dac    DAC state
 * @param cmd    commands for core 1 (written: c[0], c[1], status_ack;
 *               connect_test kept)
 * @param out    lines and DAC targets
 */
void rpbb_sup_step(rpbb_sup_t *s, tps55285_target_t *const models[2],
                   const rpbb_report_t *r, const rpbb_sup_dac_t *dac,
                   rpbb_cmds_t *cmd, rpbb_sup_out_t *out);

/**
 * @brief Count the result of one DAC read-back.
 * @param s      supervision
 * @param r      core 1's latest report (which converters run)
 * @param failed bit k set: converter k's channels failed
 * @param cmd    commands; dac_fault_seq advances on the third failure
 */
void rpbb_sup_dac_result(rpbb_sup_t *s, const rpbb_report_t *r,
                         uint8_t failed, rpbb_cmds_t *cmd);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_SUP_H */
