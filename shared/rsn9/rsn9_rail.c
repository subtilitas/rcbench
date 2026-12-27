/**
 * @file
 * @brief The rsn9 servo rail state machine (rsn9 integration notes 10.1,
 *        rules F1, F6 to F9, F11, F13).
 *
 * A start runs in the order of F11: HUSB238 contract, INA3221 limits and
 * latched alerts cleared, F7 step 0, RAIL_EN high with the heartbeat
 * running and CRIT_N high, acknowledge poll of 0x75, converter registers
 * with OE 0, then OE 1.  The converter first holds 5.0V for the gate
 * tests: F7 step 1 at every start, and the first start after init also
 * F8, F9a, F9b and the port-switch check.  Each test that blocks the gate
 * resets the converter;
 * the machine then continues from the acknowledge poll.  After the last
 * test the converter takes the requested set point and the machine
 * enters RUN, where it switches the ports and watches F1, F6 and F13.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rsn9_rail.h"

#include "link_pages_power.h"
#include "link_pw_names.h"
#include "mstime.h"
#include "tps55285.h"

_Static_assert(RSN9_R_COUNT == LINK_PW_REASON_COUNT,
               "one REASON name for each rsn9_reason_t (link_pw_names.c)");
_Static_assert(RSN9_CRIT_MIN_MA == LINK_PW_CRIT_MIN && RSN9_CRIT_MA == LINK_PW_CRIT_MAX,
               "CRIT_MA's range is the controller's");
_Static_assert(RSN9_R_CRIT == LINK_PW_REASON_CRIT
                   && RSN9_R_NO_SWITCHES == LINK_PW_REASON_NO_SWITCHES
                   && RSN9_R_PORT_SHORT == LINK_PW_REASON_PORT_SHORT
                   && RSN9_R_PORT_MISSING == LINK_PW_REASON_PORT_MISSING
                   && RSN9_R_PORT_LIVE == LINK_PW_REASON_PORT_LIVE
                   && RSN9_R_INA_LOST == LINK_PW_REASON_INA_LOST,
               "the REASON values the screens name a port by");

/** @name Gate tests still to run in a start: rsn9_rail.h's RSN9_TEST_*
 *  @{ */
#define T_F7    RSN9_TEST_F7    /**< F7 step 1 */
#define T_F8    RSN9_TEST_F8    /**< F8 */
#define T_F9A   RSN9_TEST_F9A   /**< F9a */
#define T_F9B   RSN9_TEST_F9B   /**< F9b */
#define T_PORTS RSN9_TEST_PORTS /**< the port-switch check */
#define T_ALL   RSN9_TEST_ALL   /**< the full set of the first start */
/** @} */

/** @brief MODE written with OE 0: hiccup, DISCHG, 400kHz, PFM (SLVSI72A 7.3.7). */
#define MODE_BASE (TPS55285_MODE_HICCUP | TPS55285_MODE_DISCHG)
/** @brief VOUT_FS: internal feedback, INTFB = 01, ceiling 10.64V. */
#define VOUT_FS_VAL 0x01u
/** @brief VOUT_SR: OCP delay 128µs, 2.5mV/µs. */
#define VOUT_SR_VAL 0x01u
/** @brief CDC: every fault indication on FB/INT, no cable compensation. */
#define CDC_VAL 0xF0u
/** @brief STATUS flags that stop the rail; OCP alone is the limit acting. */
#define STATUS_STOP (TPS55285_STATUS_SCP | TPS55285_STATUS_OVP | TPS55285_STATUS_TSD)

/**
 * @brief Ports just switched off: read anew before any switch-on, their
 *        settle time counted from the next step.
 * @param r    controller
 * @param bits the ports
 */
static void port_opened(rsn9_rail_t *r, uint16_t bits)
{
    r->opened |= bits;
    r->bec_read &= (uint16_t)~bits;
    r->bec_seen_on |= bits;
}

/**
 * @brief All ports off (port_en), regardless of what the controller believes.
 * @param r the controller
 */
static void ports_off(rsn9_rail_t *r)
{
    for (uint8_t k = 0u; k < RSN9_PORTS; ++k)
        r->hw->port_en(r->hw->ctx, k, false);
    port_opened(r, r->port_on);
    r->port_on = 0u;
}

/**
 * @brief Stop: every port off, RAIL_EN low, state FAULT with a reason.
 * @param r     controller
 * @param why   reason
 * @param latch true for a gate-test failure, held until init
 */
static void fail(rsn9_rail_t *r, rsn9_reason_t why, bool latch)
{
    ports_off(r);
    (void)r->hw->rail_en(r->hw->ctx, false);
    if (why == RSN9_R_GATE_BLOCK && r->want_on && !r->latched) {
        /* RAIL_EN dropped outside the machine: hold and retry. */
        r->state = RSN9_ST_HOLD;
        r->reason = why;
        r->t0 = r->hw->now_ms(r->hw->ctx);
        return;
    }
    r->state = RSN9_ST_FAULT;
    r->reason = why;
    r->latched = r->latched || latch;
    if (r->test_only) {
        /* A failed test run leaves no request behind. */
        r->test_only = false;
        r->want_on = false;
    }
}

/**
 * @brief Fail with CRIT and the port whose flag was set; reading clears it.
 * @param r the controller
 */
static void fail_crit(rsn9_rail_t *r)
{
    r->crit_port = rsn9_ina_take_alert(r->hw);
    fail(r, RSN9_R_CRIT, false);
}

/**
 * @brief While RAIL_EN is high outside a test: CRIT_N high and the
 *        heartbeat running, or a failure naming which one dropped.
 * @param r controller
 * @return true when both hold
 */
static bool gate_held(rsn9_rail_t *r)
{
    const rsn9_hw_t *hw = r->hw;
    if (!hw->crit_n(hw->ctx)) {
        fail_crit(r);
        return false;
    }
    if (!hw->hb_running(hw->ctx)) {
        fail(r, RSN9_R_NO_HEARTBEAT, false);
        return false;
    }
    return true;
}

/**
 * @brief The gate's own inputs before RAIL_EN goes high: VIN 8.0V or more
 *        (F1), the heartbeat running, CRIT_N high.
 * @param r controller
 * @return true when all hold; otherwise the machine has failed
 */
static bool gate_inputs_ok(rsn9_rail_t *r)
{
    if (r->hw->vin_mv(r->hw->ctx) < RSN9_VIN_MIN_MV) {
        fail(r, RSN9_R_VIN_LOW, false);
        return false;
    }
    return gate_held(r);
}

/**
 * @brief RAIL_EN high and poll 0x75 (F11).
 * @param r the controller
 * @param now time, ms
 */
static void allow(rsn9_rail_t *r, uint32_t now)
{
    if (!gate_inputs_ok(r))
        return;
    if (!r->hw->rail_en(r->hw->ctx, true)) {
        if (r->recovering) {
            /* From HOLD: the next attempt in 100ms. */
            r->state = RSN9_ST_HOLD;
            r->reason = RSN9_R_GATE_BLOCK;
            r->t0 = now;
        } else {
            fail(r, RSN9_R_EN_REFUSED, false);
        }
        return;
    }
    r->state = RSN9_ST_ACK;
    r->t0 = now;
    r->ack_timed = true;
}

/**
 * @brief Map a converter driver result to a reason.
 * @param rc RSN9_E_*
 * @return the reason
 */
static rsn9_reason_t conv_reason(int rc)
{
    switch (rc) {
    case RSN9_E_REF:
        return RSN9_R_REF_MISMATCH;
    case RSN9_E_READBACK:
        return RSN9_R_CONV_WRITE;
    default:
        return RSN9_R_GATE_BLOCK;
    }
}

/**
 * @brief Write the converter in the order of F11 and keep the image.
 * @param r    controller
 * @param mv   set point
 * @param fpwm F6: FPWM instead of PFM
 * @return RSN9_OK or the first driver error
 */
static int configure(rsn9_rail_t *r, uint16_t mv, bool fpwm)
{
    const rsn9_hw_t *hw = r->hw;
    r->ilim_ma = rsn9_ilim_ma(&r->contract, r->vin_mv);
    const uint16_t ref = rsn9_tps_ref_code(mv);
    const uint8_t mode = (uint8_t)(MODE_BASE | (fpwm ? TPS55285_MODE_FPWM : 0u));
    r->img[TPS55285_REG_REF_LSB] = (uint8_t)(ref & 0xFFu);
    r->img[TPS55285_REG_REF_MSB] = (uint8_t)(ref >> 8);
    r->img[TPS55285_REG_IOUT_LIMIT] =
        (uint8_t)(TPS55285_IOUT_LIMIT_EN | tps55285_ilim_code(r->ilim_ma));
    r->img[TPS55285_REG_VOUT_SR] = VOUT_SR_VAL;
    r->img[TPS55285_REG_VOUT_FS] = VOUT_FS_VAL;
    r->img[TPS55285_REG_CDC] = CDC_VAL;
    r->img[TPS55285_REG_MODE] = mode;

    int rc = rsn9_tps_write(hw, TPS55285_REG_IOUT_LIMIT, r->img[TPS55285_REG_IOUT_LIMIT]);
    if (rc == RSN9_OK)
        rc = rsn9_tps_write(hw, TPS55285_REG_VOUT_FS, VOUT_FS_VAL);
    if (rc == RSN9_OK)
        rc = rsn9_tps_write_ref(hw, ref);
    if (rc == RSN9_OK)
        rc = rsn9_tps_write(hw, TPS55285_REG_VOUT_SR, VOUT_SR_VAL);
    if (rc == RSN9_OK)
        rc = rsn9_tps_write(hw, TPS55285_REG_CDC, CDC_VAL);
    if (rc == RSN9_OK)
        rc = rsn9_tps_write(hw, TPS55285_REG_MODE, mode);
    uint8_t st = 0u;
    /* Reading STATUS clears the flags of the shutdown before. */
    if (rc == RSN9_OK
        && hw->i2c_rd(hw->ctx, RSN9_BUS_I2C1, RSN9_ADDR_TPS, TPS55285_REG_STATUS,
                      &st, 1u) != 0)
        rc = RSN9_E_NACK;
    if (rc == RSN9_OK) {
        r->img[TPS55285_REG_MODE] = (uint8_t)(mode | TPS55285_MODE_OE);
        rc = rsn9_tps_write(hw, TPS55285_REG_MODE, r->img[TPS55285_REG_MODE]);
    }
    r->run_mv = mv;
    return rc;
}

/**
 * @brief Move the running converter to the requested set point: REF only,
 *        clamped and read back (F13); OE stays 1.
 * @param r controller
 * @return RSN9_OK or a driver error
 */
static int retarget(rsn9_rail_t *r)
{
    const uint16_t ref = rsn9_tps_ref_code(r->set_mv);
    r->img[TPS55285_REG_REF_LSB] = (uint8_t)(ref & 0xFFu);
    r->img[TPS55285_REG_REF_MSB] = (uint8_t)(ref >> 8);
    r->run_mv = r->set_mv;
    return rsn9_tps_write_ref(r->hw, ref);
}

/**
 * @brief A start from OFF: F7 step 1 alone once a start has passed every test,
 *        every test until then.
 * @param r the controller
 * @param now time, ms
 */
static void start(rsn9_rail_t *r, uint32_t now)
{
    const rsn9_hw_t *hw = r->hw;
    r->reason = RSN9_R_NONE;
    r->crit_port = 0xFFu;
    r->recovering = false;
    r->tests_run = 0u;      /* this start's passes only */
    /* Without port switches the rail would reach the servos directly; a
     * port check that found none counts as none. */
    if (!hw->sw_fitted(hw->ctx) || (r->ports_checked && r->found == 0u)) {
        fail(r, RSN9_R_NO_SWITCHES, false);
        return;
    }
    (void)rsn9_pd_read(hw, &r->contract);
    for (uint8_t part = 0u; part < RSN9_INA_PARTS; ++part) {
        if (rsn9_ina_setup(hw, part, &r->crit_ma[(size_t)part * 3u]) != RSN9_OK) {
            fail(r, RSN9_R_INA_SETUP, false);
            return;
        }
    }
    r->crit_due = 0u;   /* every limit as it stands, written above */
    if (r->vin_mv < RSN9_VIN_MIN_MV) {
        fail(r, RSN9_R_VIN_LOW, false);
        return;
    }
    /* F7 step 0: with RAIL_EN low the converter is shut down. */
    if (rsn9_tps_answers(hw)) {
        fail(r, RSN9_R_F7_STEP0, true);
        return;
    }
    if (!r->test_only)
        r->tests = r->tested ? T_F7 : T_ALL;
    /* Only a start that runs every test can make the rail tested. */
    r->full = !r->test_only && r->tests == T_ALL;
    allow(r, now);
}

/**
 * @brief Begin the next gate test.
 * @param r   controller
 * @param now time, ms
 */
static void begin_test(rsn9_rail_t *r, uint32_t now)
{
    const rsn9_hw_t *hw = r->hw;
    r->t0 = now;
    r->phase = 0u;
    if ((r->tests & T_F7) != 0u) {
        (void)hw->rail_en(hw->ctx, false);
        r->f7_fall_ms = 0u;
        r->state = RSN9_ST_F7;
    } else if ((r->tests & T_F8) != 0u) {
        hw->hb_pause_req(hw->ctx, RSN9_HB_PAUSE_MS);
        r->f8_fall_ms = 0u;
        r->state = RSN9_ST_F8;
    } else if ((r->tests & T_F9A) != 0u) {
        const uint8_t mode = (uint8_t)(r->img[TPS55285_REG_MODE]
                                       & ~(TPS55285_MODE_OE | TPS55285_MODE_DISCHG));
        const int rc = rsn9_tps_write(hw, TPS55285_REG_MODE, mode);
        if (rc != RSN9_OK) {
            fail(r, conv_reason(rc), false);
            return;
        }
        r->state = RSN9_ST_F9A;
    } else if ((r->tests & T_F9B) != 0u) {
        r->crit_seen = false;
        r->f9b_fall_ms = 0u;
        if (rsn9_ina_set_crit(hw, 0u, RSN9_F9B_LIMIT_MA) != RSN9_OK) {
            fail(r, RSN9_R_INA_SETUP, false);
            return;
        }
        r->state = RSN9_ST_F9B;
    } else {
        /* Every PORT_EN is low already; the first reading after 4ms. */
        r->port_fault = 0xFFu;
        r->state = RSN9_ST_PORTS;
    }
}

/**
 * @brief Note the time from the test's start to RAIL under 1.0V, once.
 * @param r   controller
 * @param now time, ms
 * @param ms  the field to fill; 0 until RAIL is seen under 1.0V
 */
static void note_fall(const rsn9_rail_t *r, uint32_t now, uint16_t *ms)
{
    if (*ms == 0u && r->rail_mv < RSN9_RAIL_OFF_MV) {
        const uint32_t d = now - r->t0;
        *ms = d == 0u ? 1u : (uint16_t)(d > 0xFFFFu ? 0xFFFFu : d);
    }
}

/**
 * @brief A test passed: its bit off, on to the next.
 * @param r the controller
 * @param test the test, an RSN9_TEST_ bit
 */
static void passed(rsn9_rail_t *r, uint8_t test)
{
    r->tests &= (uint8_t)~test;
    r->tests_run |= test;
}

/**
 * @brief Judge a gate block 20ms after it (F7 step 1, F9b): pass with
 *        0x75 silent and RAIL under 1.0V.
 * @param r         controller
 * @param gate      reason when 0x75 still answers
 * @param discharge reason when 0x75 is silent and RAIL is 1.0V or more
 * @return true on a pass; on a fail the machine has failed and latched
 */
static bool judge_block(rsn9_rail_t *r, rsn9_reason_t gate, rsn9_reason_t discharge)
{
    if (rsn9_tps_answers(r->hw)) {
        fail(r, gate, true);
        return false;
    }
    if (r->rail_mv >= RSN9_RAIL_OFF_MV) {
        fail(r, discharge, true);
        return false;
    }
    return true;
}

/**
 * @brief Converter answers: write it for the tests or for the set point.
 * @param r the controller
 * @param now time, ms
 */
static void step_ack(rsn9_rail_t *r, uint32_t now)
{
    if (!gate_held(r))
        return;
    if (!rsn9_tps_answers(r->hw)) {
        if (mstime_elapsed(now, r->t0, RSN9_ACK_MS))
            fail(r, r->recovering ? RSN9_R_GATE_BLOCK : RSN9_R_NO_ACK, false);
        return;
    }
    if (r->ack_timed)
        r->ack_ms = (uint16_t)(now - r->t0);
    r->ack_timed = false;
    const bool final = r->tests == 0u;
    const int rc = configure(r, final ? r->set_mv : (uint16_t)RSN9_TEST_MV,
                             final && rsn9_fpwm_allowed(&r->contract, r->vin_mv));
    if (rc != RSN9_OK) {
        fail(r, conv_reason(rc), false);
        return;
    }
    r->state = RSN9_ST_RAMP;
    r->t0 = now;
}

/**
 * @brief Whether RAIL is within 10% of the set point the converter holds.
 * @param r the controller
 * @return true within it
 */
static bool rail_settled(const rsn9_rail_t *r)
{
    const uint32_t lo = (uint32_t)r->run_mv * 9u / 10u;
    const uint32_t hi = (uint32_t)r->run_mv * 11u / 10u;
    return r->rail_mv >= lo && r->rail_mv <= hi;
}

/**
 * @brief Wait for the rail, then the next test, the set point, or RUN.
 * @param r the controller
 * @param now time, ms
 */
static void step_ramp(rsn9_rail_t *r, uint32_t now)
{
    if (!gate_held(r))
        return;
    if (!rail_settled(r)) {
        if (mstime_elapsed(now, r->t0, RSN9_RAMP_MS))
            fail(r, RSN9_R_RAIL_NOT_UP, false);
        return;
    }
    if (r->tests != 0u) {
        begin_test(r, now);
        return;
    }
    if (r->test_only) {
        /* The test run is over: the rail off, nothing kept. */
        ports_off(r);
        (void)r->hw->rail_en(r->hw->ctx, false);
        r->test_only = false;
        r->want_on = false;
        r->state = RSN9_ST_OFF;
        return;
    }
    r->tested = r->tested || r->full;
    if (r->run_mv != r->set_mv) {
        /* After the tests the converter still holds the test voltage. */
        const int rc = retarget(r);
        if (rc != RSN9_OK)
            fail(r, conv_reason(rc), false);
        r->t0 = now;
        return;
    }
    r->state = RSN9_ST_RUN;
    for (unsigned p = 0; p < RSN9_INA_PARTS; ++p)
        r->ina_miss[p] = 0u;    /* counted in RUN only, from its start */
    r->recovering = false;
    r->next_check = now + RSN9_CHECK_MS;
    r->next_pd = now + RSN9_PD_POLL_MS;
}

/**
 * @brief F7 step 1: 20ms after RAIL_EN low.
 * @param r the controller
 * @param now time, ms
 */
static void step_f7(rsn9_rail_t *r, uint32_t now)
{
    note_fall(r, now, &r->f7_fall_ms);
    if (!mstime_elapsed(now, r->t0, RSN9_GATE_TEST_MS))
        return;
    if (!judge_block(r, RSN9_R_F7_GATE, RSN9_R_F7_DISCHARGE))
        return;
    passed(r, T_F7);
    allow(r, now);
}

/**
 * @brief F8: the rail falls with the heartbeat paused, then the heartbeat
 *        returns.
 * @param r the controller
 * @param now time, ms
 */
static void step_f8(rsn9_rail_t *r, uint32_t now)
{
    const rsn9_hw_t *hw = r->hw;
    if (r->phase == 0u) {
        note_fall(r, now, &r->f8_fall_ms);
        if (r->rail_mv < RSN9_RAIL_OFF_MV)
            r->phase = 1u;
        else if (mstime_elapsed(now, r->t0, RSN9_F8_FALL_MS))
            fail(r, RSN9_R_F8_HEARTBEAT, true);
        return;
    }
    if (mstime_elapsed(now, r->t0, RSN9_HB_PAUSE_MS) && hw->hb_running(hw->ctx)) {
        passed(r, T_F8);
        r->state = RSN9_ST_ACK;
        r->t0 = now;
    } else if (mstime_elapsed(now, r->t0, RSN9_HB_PAUSE_MS + RSN9_HB_RESUME_MS)) {
        fail(r, RSN9_R_NO_HEARTBEAT, false);
    }
}

/**
 * @brief F9a: RAIL holds 90% of 5.0V for 50ms with OE 0 and DISCHG 0.
 * @param r the controller
 * @param now time, ms
 */
static void step_f9a(rsn9_rail_t *r, uint32_t now)
{
    if (!mstime_elapsed(now, r->t0, RSN9_F9A_MS))
        return;
    r->f9a_mv = r->rail_mv;
    if ((uint32_t)r->rail_mv * 10u < (uint32_t)r->run_mv * 9u) {
        fail(r, RSN9_R_F9A_LOAD, true);
        return;
    }
    const int rc = rsn9_tps_write(r->hw, TPS55285_REG_MODE, r->img[TPS55285_REG_MODE]);
    if (rc != RSN9_OK) {
        fail(r, conv_reason(rc), false);
        return;
    }
    passed(r, T_F9A);
    r->state = RSN9_ST_RAMP;
    r->t0 = now;
}

/**
 * @brief F9b: the gate blocks through CRIT_N; then the limit returns.
 * @param r the controller
 * @param now time, ms
 */
static void step_f9b(rsn9_rail_t *r, uint32_t now)
{
    const rsn9_hw_t *hw = r->hw;
    if (r->phase == 0u) {
        if (!hw->crit_n(hw->ctx))
            r->crit_seen = true;
        note_fall(r, now, &r->f9b_fall_ms);
        if (!mstime_elapsed(now, r->t0, RSN9_GATE_TEST_MS))
            return;
        if (!r->crit_seen) {
            /* No reading over the limit: without a load the INA3221 never
             * alerts.  Skipped, not failed; the gate never blocked. */
            if (rsn9_ina_set_crit(hw, 0u, (int32_t)r->crit_ma[0]) != RSN9_OK) {
                fail(r, RSN9_R_INA_SETUP, false);
                return;
            }
            (void)rsn9_ina_take_alert(hw);
            r->f9b_skipped = true;
            r->tests &= (uint8_t)~T_F9B;
            r->state = RSN9_ST_RAMP;
            r->t0 = now;
            return;
        }
        if (!judge_block(r, RSN9_R_F9B_GATE, RSN9_R_F9B_DISCHARGE))
            return;
        if (rsn9_ina_set_crit(hw, 0u, (int32_t)r->crit_ma[0]) != RSN9_OK) {
            fail(r, RSN9_R_INA_SETUP, false);
            return;
        }
        (void)rsn9_ina_take_alert(hw);
        r->phase = 1u;
        r->t0 = now;
        return;
    }
    if (hw->crit_n(hw->ctx)) {
        passed(r, T_F9B);
        r->f9b_skipped = false;
        r->state = RSN9_ST_ACK;
        r->t0 = now;
    } else if (mstime_elapsed(now, r->t0, RSN9_CRIT_CLEAR_MS)) {
        fail(r, RSN9_R_INA_CLEAR, true);
    }
}

/**
 * @brief Read one port's switched side.
 * @param r  controller
 * @param k  port
 * @param mv out
 * @return true on a reading; on a silent INA3221 the machine has failed
 */
static bool port_read(rsn9_rail_t *r, uint8_t k, uint16_t *mv)
{
    if (rsn9_ina_bus_mv(r->hw, k, mv) != RSN9_OK) {
        fail(r, RSN9_R_INA_SETUP, false);
        return false;
    }
    return true;
}

/**
 * @brief Fail the port check for port @p k: powered with its EN low.
 * @param r the controller
 * @param k the port, 0 to RSN9_PORTS - 1
 */
static void port_short(rsn9_rail_t *r, uint8_t k)
{
    r->port_fault = k;
    fail(r, RSN9_R_PORT_SHORT, true);
}

/**
 * @brief Phase 0 of the port check: every port off reads under 0.5V.
 * @param r   controller
 * @param now time, ms
 */
static void ports_all_off(rsn9_rail_t *r, uint32_t now)
{
    for (uint8_t k = 0u; k < RSN9_PORTS; ++k) {
        uint16_t mv = 0u;
        if (!port_read(r, k, &mv))
            return;
        if (mv >= RSN9_PORT_LOW_MV) {
            port_short(r, k);
            return;
        }
    }
    r->probe = 0u;      /* found keeps the last finished check until this one ends */
    r->port_k = 0u;
    r->phase = 1u;
    r->t0 = now;
    r->hw->port_en(r->hw->ctx, 0u, true);
}

/**
 * @brief The port check's end: the ports found, then on to the next test
 *        or the set point; none found is NO_SWITCHES.
 * @param r   controller
 * @param now time, ms
 */
static void ports_done(rsn9_rail_t *r, uint32_t now)
{
    r->found = r->probe;
    r->ports_checked = true;
    if (r->found == 0u) {
        fail(r, RSN9_R_NO_SWITCHES, true);
        return;
    }
    passed(r, T_PORTS);
    r->state = RSN9_ST_RAMP;
    r->t0 = now;
}

/**
 * @brief The port-switch check: every port off, then one port at a time
 *        on and off again (rsn9_rail.h).
 * @param r   controller
 * @param now time, ms
 */
static void step_ports(rsn9_rail_t *r, uint32_t now)
{
    if (!gate_held(r))
        return;
    const uint8_t k = r->port_k;
    if (!mstime_elapsed(now, r->t0, RSN9_PORT_SETTLE_MS))
        return;
    if (r->phase == 0u) {
        ports_all_off(r, now);
        return;
    }
    uint16_t mv = 0u;
    if (!port_read(r, k, &mv))
        return;
    const uint16_t bit = (uint16_t)(1u << k);
    if (r->phase == 1u) {
        r->port_on_mv[k] = mv;
        if ((uint32_t)mv * 100u > (uint32_t)r->rail_mv * RSN9_PORT_ON_PCT)
            r->probe |= bit;
        r->hw->port_en(r->hw->ctx, k, false);
        r->phase = 2u;
        r->t0 = now;
        return;
    }
    r->port_off_mv[k] = mv;
    /* Off, or still falling: a switch without a load discharges slowly. */
    const bool off = mv < RSN9_PORT_LOW_MV
                     || (uint32_t)mv * 10u < (uint32_t)r->port_on_mv[k] * 9u;
    if (!off) {
        port_short(r, k);
        return;
    }
    if (k + 1u >= RSN9_PORTS) {
        ports_done(r, now);
        return;
    }
    r->port_k = (uint8_t)(k + 1u);
    r->phase = 1u;
    r->t0 = now;
    r->hw->port_en(r->hw->ctx, r->port_k, true);
}

/**
 * @brief HOLD: every 100ms a new enable, with F7 step 1 before any port.
 * @param r   controller
 * @param now time, ms
 */
static void step_hold(rsn9_rail_t *r, uint32_t now)
{
    if (!mstime_elapsed(now, r->t0, RSN9_RETRY_MS))
        return;
    r->tests |= T_F7;
    r->recovering = true;
    if (r->restarts < UINT16_MAX)
        r->restarts++;
    allow(r, now);
}

/**
 * @brief Ports to the request: on only with RAIL at 2.7V or more.
 * @param r the controller
 */
static void drive_ports(rsn9_rail_t *r)
{
    for (uint8_t k = 0u; k < RSN9_PORTS; ++k) {
        const uint16_t bit = (uint16_t)(1u << k);
        /* The port check's result wins over SW_FITTED. */
        const bool want = (r->port_req & r->found & bit) != 0u;
        /* A port with a source of its own (the BEC check), or not read
         * since its EN last went low, is not switched on. */
        const bool may = (r->bec_read & (uint16_t)~r->bec & bit) != 0u;
        const bool on = (r->port_on & bit) != 0u;
        if (want && may && !on && r->rail_mv >= RSN9_PORT_MIN_MV) {
            r->hw->port_en(r->hw->ctx, k, true);
            r->port_on |= bit;
            r->bec_seen_on |= bit;      /* seen on even if off by the next step */
        } else if (!want && on) {
            r->hw->port_en(r->hw->ctx, k, false);
            r->port_on &= (uint16_t)~bit;
            port_opened(r, bit);
        }
    }
}

/**
 * @brief RUN's converter writes: the set point (REF), IOUT_LIMIT from the
 *        contract polled every 500ms (F11), and MODE's FPWM bit (F6,
 *        VIN at every step).  Before any write the registers are read
 *        back against the image, so a reset converter (OE 0) is never
 *        written, and never enabled again, unconfigured.
 * @param r   controller
 * @param now time, ms
 * @return RSN9_OK or a driver error; RSN9_E_RESET for a reset converter
 */
static int keep_conv(rsn9_rail_t *r, uint32_t now)
{
    const rsn9_hw_t *hw = r->hw;
    if (mstime_reached(now, r->next_pd)) {
        (void)rsn9_pd_read(hw, &r->contract);
        r->next_pd = now + RSN9_PD_POLL_MS;
        r->ilim_ma = rsn9_ilim_ma(&r->contract, r->vin_mv);
    }
    const uint8_t ilim = (uint8_t)(TPS55285_IOUT_LIMIT_EN | tps55285_ilim_code(r->ilim_ma));
    const bool fpwm = rsn9_fpwm_allowed(&r->contract, r->vin_mv);
    const uint8_t mode = r->img[TPS55285_REG_MODE];
    const uint8_t want_mode = (uint8_t)(fpwm ? (mode | TPS55285_MODE_FPWM)
                                             : (mode & ~TPS55285_MODE_FPWM));
    const bool ref = r->set_mv != r->run_mv;
    if (!ref && ilim == r->img[TPS55285_REG_IOUT_LIMIT] && want_mode == mode)
        return RSN9_OK;
    int rc = rsn9_tps_check(hw, r->img);
    r->next_check = now + RSN9_CHECK_MS;
    if (rc == RSN9_OK && ilim != r->img[TPS55285_REG_IOUT_LIMIT]) {
        r->img[TPS55285_REG_IOUT_LIMIT] = ilim;
        rc = rsn9_tps_write(hw, TPS55285_REG_IOUT_LIMIT, ilim);
    }
    if (rc == RSN9_OK && ref)
        rc = retarget(r);
    if (rc == RSN9_OK && want_mode != mode) {
        r->img[TPS55285_REG_MODE] = want_mode;
        rc = rsn9_tps_write(hw, TPS55285_REG_MODE, want_mode);
    }
    return rc;
}

/**
 * @brief RUN: the gate inputs, converter faults, set point, F6, F13, ports.
 * @param r the controller
 * @param now time, ms
 */
static void step_run(rsn9_rail_t *r, uint32_t now)
{
    const rsn9_hw_t *hw = r->hw;
    if (!gate_held(r))
        return;
    if (r->crit_due != 0u) {
        /* A changed limit, one port a step; a limit under the port's
         * current takes CRIT_N low, which the next step's gate reads. */
        unsigned k = 0u;
        while ((r->crit_due & (1u << k)) == 0u)
            ++k;
        r->crit_due &= (uint16_t)~(1u << k);
        if (rsn9_ina_set_crit(hw, (uint8_t)k, (int32_t)r->crit_ma[k]) != RSN9_OK) {
            fail(r, RSN9_R_INA_SETUP, false);
            return;
        }
    }
    if (!hw->tps_int_n(hw->ctx)) {
        uint8_t st = 0u;
        if (hw->i2c_rd(hw->ctx, RSN9_BUS_I2C1, RSN9_ADDR_TPS, TPS55285_REG_STATUS,
                       &st, 1u) != 0) {
            fail(r, RSN9_R_GATE_BLOCK, false);
            return;
        }
        r->conv_status = st;
        if ((st & STATUS_STOP) != 0u) {
            fail(r, RSN9_R_CONV_FAULT, false);
            return;
        }
    }
    int rc = keep_conv(r, now);
    if (rc == RSN9_OK && mstime_reached(now, r->next_check)) {
        rc = rsn9_tps_check(hw, r->img);
        r->next_check = now + RSN9_CHECK_MS;
    }
    if (rc != RSN9_OK) {
        fail(r, conv_reason(rc), false);
        return;
    }
    drive_ports(r);
}

void rsn9_rail_init(rsn9_rail_t *r, const rsn9_hw_t *hw)
{
    *r = (rsn9_rail_t){0};
    r->hw = hw;
    r->set_mv = RSN9_TEST_MV;
    r->run_mv = 0u;
    r->crit_port = 0xFFu;
    r->next_bec = hw->now_ms(hw->ctx);
    for (unsigned k = 0; k < RSN9_PORTS; ++k) {
        r->crit_ma[k] = RSN9_CRIT_MA;
        r->off_since[k] = r->next_bec;
    }
    r->port_fault = 0xFFu;
    (void)hw->rail_en(hw->ctx, false);
    ports_off(r);
}

static void ina_count(rsn9_rail_t *r, uint8_t miss, uint8_t hit);

/**
 * @brief The BEC check (rsn9_rail.h): each port off and settled read on its
 *        switched side every RSN9_BEC_MS, outside a start and its tests.
 * @param r   controller
 * @param now time, ms
 */
static void bec_check(rsn9_rail_t *r, uint32_t now)
{
    const bool quiet = r->state == RSN9_ST_OFF || r->state == RSN9_ST_RUN
                       || r->state == RSN9_ST_HOLD || r->state == RSN9_ST_FAULT;
    for (uint8_t k = 0u; k < RSN9_PORTS; ++k) {
        const uint16_t bit = (uint16_t)(1u << k);
        /* A test toggles EN itself; a port that just went off discharges. */
        if (!quiet || (r->port_on & bit) != 0u
            || (r->bec_seen_on & bit) != 0u)
            r->off_since[k] = now;
        /* A port on, or on at the last step, is read anew once off. */
        if ((r->port_on & bit) != 0u || (r->bec_seen_on & bit) != 0u)
            r->bec_read &= (uint16_t)~bit;
    }
    r->bec_seen_on = r->port_on;
    if (!quiet) {
        /* A start, its tests and the port check drive EN themselves. */
        r->bec_read = 0u;
        return;
    }
    if (!mstime_reached(now, r->next_bec))
        return;
    r->next_bec = now + RSN9_BEC_MS;
    uint8_t miss = 0u;
    uint8_t hit = 0u;
    for (uint8_t k = 0u; k < RSN9_PORTS; ++k) {
        const uint16_t bit = (uint16_t)(1u << k);
        const uint8_t part = (uint8_t)(1u << (k / 3u));
        uint16_t mv = 0u;
        if ((r->port_on & bit) != 0u
            || !mstime_elapsed(now, r->off_since[k], RSN9_BEC_SETTLE_MS))
            continue;
        if (rsn9_ina_bus_mv(r->hw, k, &mv) != RSN9_OK) {
            /* Unread: not switched on on an old reading. */
            r->bec_read &= (uint16_t)~bit;
            miss |= part;
            continue;
        }
        hit |= part;
        r->bec_read |= bit;
        if (mv >= RSN9_BEC_MV)
            r->bec |= bit;
        else
            r->bec &= (uint16_t)~bit;
    }
    if (r->state != RSN9_ST_RUN)
        return;
    /* In RUN every part answers once a round: a part with no port due is
     * read on its first channel, the reading itself unused.  A dead part
     * has lost its critical alert (CRIT_N) as well. */
    for (uint8_t p = 0u; p < RSN9_INA_PARTS; ++p) {
        const uint8_t bit = (uint8_t)(1u << p);
        uint16_t mv = 0u;
        if (((miss | hit) & bit) != 0u)
            continue;
        if (rsn9_ina_bus_mv(r->hw, (uint8_t)(p * 3u), &mv) != RSN9_OK)
            miss |= bit;
        else
            hit |= bit;
    }
    ina_count(r, miss, (uint8_t)(hit & (uint8_t)~miss));
}

/**
 * @brief The failed read rounds of each INA3221 in RUN counted (cleared on
 *        entering RUN); RSN9_INA_LOST_N in a row fail the rail.
 * @param r    controller
 * @param miss bit p, part p failed a read this round
 * @param hit  bit p, part p answered every read this round
 */
static void ina_count(rsn9_rail_t *r, uint8_t miss, uint8_t hit)
{
    for (uint8_t p = 0u; p < RSN9_INA_PARTS; ++p) {
        const uint8_t bit = (uint8_t)(1u << p);
        if ((miss & bit) != 0u) {
            if (r->ina_miss[p] < UINT8_MAX)
                r->ina_miss[p]++;
        } else if ((hit & bit) != 0u) {
            r->ina_miss[p] = 0u;
        }
        if (r->ina_miss[p] >= RSN9_INA_LOST_N) {
            fail(r, RSN9_R_INA_LOST, false);
            return;
        }
    }
}

void rsn9_rail_step(rsn9_rail_t *r, uint32_t now)
{
    const rsn9_hw_t *hw = r->hw;
    r->vin_mv = hw->vin_mv(hw->ctx);
    r->rail_mv = hw->rail_mv(hw->ctx);
    bec_check(r, now);
    if (r->state == RSN9_ST_FAULT)
        return;
    /* F13: above 9.0V the clamp takes the converter's current limit. */
    if (r->rail_mv > RSN9_RAIL_MAX_MV) {
        fail(r, RSN9_R_RAIL_HIGH, false);
        return;
    }
    if (r->state == RSN9_ST_OFF) {
        if (r->want_on)
            start(r, now);
        return;
    }
    /* F1, the machine's half; the firmware's ADC interrupt is the fast one. */
    if (r->vin_mv < RSN9_VIN_MIN_MV) {
        fail(r, RSN9_R_VIN_LOW, false);
        return;
    }
    switch (r->state) {
    case RSN9_ST_ACK:
        step_ack(r, now);
        break;
    case RSN9_ST_RAMP:
        step_ramp(r, now);
        break;
    case RSN9_ST_F7:
        step_f7(r, now);
        break;
    case RSN9_ST_F8:
        step_f8(r, now);
        break;
    case RSN9_ST_F9A:
        step_f9a(r, now);
        break;
    case RSN9_ST_F9B:
        step_f9b(r, now);
        break;
    case RSN9_ST_PORTS:
        step_ports(r, now);
        break;
    case RSN9_ST_HOLD:
        step_hold(r, now);
        break;
    default:
        step_run(r, now);
        break;
    }
}

void rsn9_rail_request(rsn9_rail_t *r, bool on, uint16_t mv)
{
    if (on && r->test_only)
        return;     /* a test run is not a start: its rail stays a test's */
    if (mv > RSN9_SET_MAX_MV)
        mv = RSN9_SET_MAX_MV;
    r->set_mv = mv < RSN9_SET_MIN_MV ? (uint16_t)RSN9_SET_MIN_MV : mv;
    r->want_on = on;
    r->test_only = false;
    if (on)
        return;
    ports_off(r);
    (void)r->hw->rail_en(r->hw->ctx, false);
    if (r->latched)
        return;
    r->state = RSN9_ST_OFF;
    r->reason = RSN9_R_NONE;
}

bool rsn9_rail_test(rsn9_rail_t *r, uint8_t tests)
{
    if (r->state != RSN9_ST_OFF)
        return false;
    r->set_mv = RSN9_TEST_MV;
    r->want_on = true;
    r->test_only = true;
    r->tests = (uint8_t)(tests & T_ALL);
    /* This run's results only: a failure or a cancel shows none of the
     * last run's passes or readings. */
    r->tests_run = 0u;
    r->f7_fall_ms = 0u;
    r->f8_fall_ms = 0u;
    r->f9b_fall_ms = 0u;
    r->f9a_mv = 0u;
    r->f9b_skipped = false;
    r->port_fault = 0xFFu;
    for (unsigned k = 0; k < RSN9_PORTS; ++k) {
        r->port_on_mv[k] = 0u;
        r->port_off_mv[k] = 0u;
    }
    return true;
}

void rsn9_rail_port_enable(rsn9_rail_t *r, uint8_t k, bool on)
{
    if (k >= RSN9_PORTS)
        return;
    const uint16_t bit = (uint16_t)(1u << k);
    if (on) {
        r->port_req |= bit;
        return;
    }
    r->port_req &= (uint16_t)~bit;
    if ((r->port_on & bit) != 0u)
        port_opened(r, bit);
    r->port_on &= (uint16_t)~bit;
    r->hw->port_en(r->hw->ctx, k, false);
}

uint16_t rsn9_rail_take_opened(rsn9_rail_t *r)
{
    const uint16_t o = r->opened;
    r->opened = 0u;
    return o;
}

void rsn9_rail_set_crit(rsn9_rail_t *r, uint8_t k, uint16_t ma)
{
    if (k >= RSN9_PORTS)
        return;
    if (ma == 0u || ma > RSN9_CRIT_MA)
        ma = (uint16_t)RSN9_CRIT_MA;
    if (ma < RSN9_CRIT_MIN_MA)
        ma = (uint16_t)RSN9_CRIT_MIN_MA;
    if (ma != r->crit_ma[k]) {
        r->crit_ma[k] = ma;
        r->crit_due |= (uint16_t)(1u << k);
    }
}

void rsn9_rail_status(const rsn9_rail_t *r, rsn9_status_t *st)
{
    st->state = r->state;
    st->reason = r->reason;
    st->contract = r->contract;
    st->vin_mv = r->vin_mv;
    st->rail_mv = r->rail_mv;
    st->set_mv = r->set_mv;
    st->run_mv = r->run_mv;
    st->ilim_ma = r->ilim_ma;
    for (unsigned k = 0; k < RSN9_PORTS; ++k)
        st->crit_ma[k] = r->crit_ma[k];
    st->ports = r->port_on;
    st->fpwm = (r->img[TPS55285_REG_MODE] & TPS55285_MODE_FPWM) != 0u
               && r->state == RSN9_ST_RUN;
    st->tested = r->tested;
    st->conv_status = r->conv_status;
    st->crit_port = r->crit_port;
    st->sw_fitted = r->hw->sw_fitted(r->hw->ctx);
    st->restarts = r->restarts;
    st->f9b_skipped = r->f9b_skipped;
    st->ack_ms = r->ack_ms;
    st->ports_checked = r->ports_checked;
    st->ports_found = r->found;
    st->sw_mismatch = r->ports_checked && st->sw_fitted
                      && r->found != (uint16_t)((1u << RSN9_PORTS) - 1u);
    st->port_fault = r->port_fault;
    for (unsigned k = 0; k < RSN9_PORTS; ++k) {
        st->port_on_mv[k] = r->port_on_mv[k];
        st->port_off_mv[k] = r->port_off_mv[k];
    }
    st->tests_run = r->tests_run;
    st->test_only = r->test_only;
    st->f7_fall_ms = r->f7_fall_ms;
    st->f8_fall_ms = r->f8_fall_ms;
    st->f9b_fall_ms = r->f9b_fall_ms;
    st->f9a_mv = r->f9a_mv;
    st->latched = r->latched;
    st->bec = r->bec;
    st->bec_read = r->bec_read;
}

const char *rsn9_reason_name(rsn9_reason_t why)
{
    return link_pw_reason_name((unsigned)why);
}
