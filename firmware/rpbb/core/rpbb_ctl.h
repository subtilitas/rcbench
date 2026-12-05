/**
 * @file rpbb_ctl.h
 * @brief The core 1 control tick of both rpbb converters: start and stop
 *        requests, the fault policy, the output disconnect sequence, each
 *        converter's control step and the discharge line.
 *
 * Core 0 hands each converter a command (rpbb_cmd_t: the host's MODE.OE,
 * a start request, the gated output voltage target, the setpoint inputs,
 * the trip levels' state) through a sequence-locked mailbox; core 1
 * hands back a report (rpbb_report_t).  Per tick and converter, in order:
 *
 * 0. Trip edges of a converter that ran before this tick latch first, so
 *    a host stop and start in the same command cannot hide them.
 * 1. EN: EN low ends the converter's run and its output connection in
 *    the same tick (legs off, DCON low); its falling edges are counted
 *    for core 0, which resets the register model.
 * 2. Host OE = 0 ends the run; the output stays connected (owner decision
 *    2026-12-05), so a restart needs no new 18ms wait.  A new stop request
 *    (@c stop_seq: a host write of OE 0 that a later OE 1 hid from core 0)
 *    also stops the control step, so the following start runs a new soft
 *    start.
 * 3. A new DAC fault request (3 failed read-backs in a row while the
 *    converter runs) raises RPBB_FAULT_DAC on that converter.
 * 4. The fault policy (rpbb_fault.h) on the tick's measurements.  While
 *    a converter is off, its fault target is the gated set value, the
 *    target it starts to; between an accepted start and its first tick of
 *    switching it is the higher of that and VOUT_PRE, since the soft
 *    start ramps from the measured output (an output above the new target
 *    is pulled down, as on a TPS55285); a converter that does not switch counts as at
 *    its lower clamp, so an output driven above 115% from outside is a
 *    braking stop, not a latch.  A new latch stops both converters,
 *    ends both runs and connections and counts @c latch_count; core 0
 *    then clears MODE.OE of both models.  The DAC levels stay as they
 *    are (owner decision 2026-12-05).
 * 5. A new start request (core 0 advances @c start_seq on each OE 0 to 1)
 *    runs rpbb_fault_release() on this tick's inputs, so a target and OE
 *    written together are checked against the new target: accepted, the
 *    converter is asked to run and its output to connect; refused, core 0
 *    clears MODE.OE again.  No start before the first tick's inputs, and
 *    none in the tick that takes a latch.
 * 6. The disconnect sequence (rpbb_outsw.h).  The legs may switch when
 *    the run is asked, the converter may switch (no latch, no braking
 *    stop), the trip levels are read back (for a start; a running
 *    converter keeps running through a single failed read-back) and the
 *    discharge was off in the last tick.  A clamp event (CLAMPk) stops
 *    and disconnects only its own output.
 * 7. The converter starts (soft start from the measured VOUT_PRE) when
 *    its legs may switch and it is stopped, and stops when they may not;
 *    then its control step (rpbb_conv.h) fills the 4 compare words.  The
 *    precision VOUT (ADS131M08) feeds the voltage trim only while its
 *    frame count advanced within the last 200 ticks (1.99ms); without it
 *    the trim returns to 0 and the loops regulate on the RP2354B reading
 *    of VOUT_PRE alone (1% divider).  A lost precision path is not a
 *    fault.
 * 8. Discharge: DISCHk is high while core 0 asks for it (MODE.DISCHG and
 *    the end of the VLIM ramp, rpbb_dis.h), the converter is not asked
 *    to run and no clamp event holds the output.  While core 0's discharge
 *    runs, CLAMPk belongs to it and is no over-voltage event; its open
 *    request ends the output connection.  Every tick of such a CLAMPk
 *    run adds 8.8A x VOUT_PRE x 9.973us; past the single-pulse limit
 *    (RPBB_DIS_PULSE_UJ, 52.8mJ) core 1 opens DCON at once and reports
 *    the abort, which ends the discharge in OPEN (rpbb_dis.h).  The legs are
 *    off before DISCHk rises, and DISCHk is low for a whole tick before
 *    the legs may switch again.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_CTL_H
#define RPBB_CTL_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_conv.h"
#include "rpbb_fault.h"
#include "rpbb_outsw.h"
#include "rpbb_scale.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Oldest ADS131M08 frame the voltage trim uses, ticks (1.99ms,
 *         about 8 frames at 3.906kSPS). */
#define RPBB_PREC_MAX_AGE_TICKS 200u

/** @brief Measurements and input lines of one tick. */
typedef struct {
    rpbb_fast_t fast;         /**< RP2354B ADC */
    rpbb_prec_t prec;         /**< ADS131M08, last frame with a good CRC */
    bool prec_valid;          /**< prec holds a frame */
    uint32_t prec_frames;     /**< frames with a good CRC */
    uint32_t prec_crc_errors; /**< frames with a bad CRC */
    bool trip_i[2];           /**< TRIP_Ik high */
    bool trip_v[2];           /**< TRIP_Vk high */
    bool clamp[2];            /**< CLAMPk high: clamp current above 0.08A */
    bool en[2];               /**< ENk high */
    bool adc_ok;              /**< ADC sequence running */
} rpbb_sample_t;

/** @brief Core 0's command for one converter. */
typedef struct {
    bool run;               /**< MODE.OE */
    uint32_t start_seq;     /**< advanced for each start request */
    uint32_t stop_seq;      /**< advanced for each host OE 1 to 0 write */
    int32_t vset_mv;        /**< output voltage target, gated, mV */
    rpbb_sp_cfg_t sp;       /**< setpoint inputs; vset comes from vset_mv */
    bool fpwm;              /**< MODE.FPWM */
    bool dischg;            /**< DISCHk asked (MODE.DISCHG, ramp ended) */
    bool dis_owns_clamp;    /**< a discharge runs: CLAMPk is no OV event */
    bool dis_open;          /**< discharge: open the output disconnect */
    uint32_t dac_fault_seq; /**< advanced for a DAC read-back fault */
    bool levels_armed;      /**< both trip levels read back: TRIP_Ik counts */
    bool vtrip_armed;       /**< TRIP_Vk counts: VLIM read back covers the
                                 target and no pull down owns VLIM */
    int32_t vtrip_mv;       /**< VLIM trip level in force, mV of VOUT_PRE */
    bool connect_test;      /**< console: connect while not started, EN
                                 high and no discharge open request */
} rpbb_cmd_t;

/** @brief Core 0's commands. */
typedef struct {
    rpbb_cmd_t c[2];     /**< per converter */
    uint32_t status_ack; /**< last report status_seq core 0 applied */
} rpbb_cmds_t;

/** @brief One converter in the report. */
typedef struct {
    bool en;             /**< ENk high */
    uint32_t en_falls;   /**< falling EN edges */
    bool want;           /**< started and asked to run */
    bool connect;        /**< output connection asked */
    bool running;        /**< control step running */
    bool legs;           /**< OE lines low */
    bool dcon;           /**< DCON level */
    bool disch;          /**< DISCH level */
    bool clamped;        /**< held off by a clamp event */
    bool ovp_stop;       /**< braking overvoltage stop */
    uint32_t start_ack;  /**< last start request answered */
    bool start_ok;       /**< its answer */
    uint8_t op;          /**< STATUS[1:0] of the present mode */
    uint8_t live;        /**< STATUS fault bits present in the last tick */
    int32_t vtarget_mv;  /**< present target with CDC, mV; 0 when stopped */
    int32_t iout_ma;     /**< output current estimate, mA */
    int32_t vpre_mv;     /**< VOUT_PRE of the last tick, mV */
    uint32_t clamp_ticks; /**< ticks with CLAMPk high, wraps */
    bool dis_abort;      /**< a discharge's clamp run passed the pulse limit */
} rpbb_report_conv_t;

/** @brief Core 1's report. */
typedef struct {
    rpbb_report_conv_t c[2];   /**< per converter */
    bool latched;              /**< fault latch */
    bool reset_only;           /**< only a reset ends the latch */
    rpbb_fault_cause_t cause;  /**< first cause */
    uint8_t cause_conv;        /**< its converter, or 0xFF */
    uint32_t latch_count;      /**< latches taken */
    uint8_t status_bits[2];    /**< STATUS fault bits since the last report */
    uint32_t status_seq;       /**< advanced with each new status_bits */
    uint32_t ticks;            /**< control ticks, wraps */
} rpbb_report_t;

/** @brief Outputs of one tick. */
typedef struct {
    uint32_t words[2][RPBB_PERIODS_PER_TICK]; /**< compare words */
    bool legs[2];  /**< OE lines low */
    bool dcon[2];  /**< DCON levels */
    bool disch[2]; /**< DISCH levels */
    bool latch_now; /**< a new latch: all four OE lines high at once */
} rpbb_ctl_out_t;

/** @brief Control state of the board. */
typedef struct {
    rpbb_fault_t fault;        /**< fault policy */
    rpbb_conv_t conv[2];       /**< control step per converter */
    rpbb_outsw_t sw[2];        /**< disconnect sequence per output */
    bool want[2];              /**< started and asked to run */
    bool ran[2];               /**< switched since the start was accepted */
    bool connect[2];           /**< output connection asked */
    bool en_prev[2];           /**< EN of the last tick */
    uint32_t en_falls[2];      /**< falling EN edges */
    uint32_t start_seen[2];    /**< last start request taken */
    uint32_t stop_seen[2];     /**< last stop request taken */
    bool start_ok[2];          /**< its answer */
    uint32_t dac_seen[2];      /**< last DAC fault request taken */
    bool disch[2];             /**< DISCH of the last tick */
    bool legs[2];              /**< OE lines low in the last tick */
    bool dcon[2];              /**< DCON of the last tick */
    bool clamped[2];           /**< clamp hold of the last tick */
    uint32_t latch_count;      /**< latches taken */
    uint8_t status_bits[2];    /**< bits handed out with status_seq */
    uint32_t status_seq;       /**< status hand-over count */
    uint32_t ticks;            /**< control ticks */
    uint32_t clamp_ticks[2];   /**< ticks with CLAMPk high */
    int32_t vpre_mv[2];        /**< VOUT_PRE of the last tick, mV */
    uint64_t run_uj[2];        /**< clamp energy of the CLAMPk run, upper bound */
    bool dis_abort[2];         /**< the run passed RPBB_DIS_PULSE_UJ */
    uint32_t prec_frames;      /**< ADS131M08 frame count last seen */
    uint32_t prec_age;         /**< ticks since it last advanced */
} rpbb_ctl_t;

/**
 * @brief Start state: both converters stopped, outputs disconnected, no
 *        request taken; EN counts as low until the first tick.
 * @param c     control state
 * @param cause reset cause, for the fault state
 */
void rpbb_ctl_init(rpbb_ctl_t *c, rpbb_reset_t cause);

/**
 * @brief Run one control tick.
 * @param c      control state
 * @param cmd    core 0's commands
 * @param s      measurements and lines
 * @param trips  trip edges since the last tick: bit 0 TRIP_I1, 1 TRIP_V1,
 *               2 TRIP_I2, 3 TRIP_V2
 * @param hb_ok  heartbeat line running
 * @param now_us time, us (wraps at 2^32)
 * @param out    lines and words for the hardware
 */
void rpbb_ctl_step(rpbb_ctl_t *c, const rpbb_cmds_t *cmd,
                   const rpbb_sample_t *s, uint32_t trips, bool hb_ok,
                   uint32_t now_us, rpbb_ctl_out_t *out);

/**
 * @brief Fill the report.  When core 0 has applied the last status bits
 *        (@p status_ack equals the last status_seq), the bits collected
 *        since then are taken (rpbb_fault_take_status()) and status_seq
 *        advances; otherwise they keep collecting.
 * @param c          control state
 * @param status_ack core 0's acknowledge (rpbb_cmds_t.status_ack)
 * @param r          report out
 */
void rpbb_ctl_report(rpbb_ctl_t *c, uint32_t status_ack, rpbb_report_t *r);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_CTL_H */
