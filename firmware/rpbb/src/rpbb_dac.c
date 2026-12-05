/**
 * @file rpbb_dac.c
 * @brief Limit DAC on the PIO I2C bus (rpbb_dac.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_dac.h"

#include <string.h>

#include "mcp4728.h"
#include "mcp4728_i2c_rp2350.h"
#include "rpbb_core1.h"
#include "rpbb_limits.h"
#include "rpbb_pins.h"
#include "rpbb_scale.h"

/** @brief Bus bit rate: I2C standard mode. */
#define BUS_HZ 100000u
/** @brief Level update period, us. */
#define POLL_US 1000u
/** @brief Read-back period without a change, us. */
#define VERIFY_US 100000u

_Static_assert(RPBB_GPIO_DSCL == RPBB_GPIO_DSDA + 1, "DSDA, DSCL in a row");

/** @brief The bus. */
static mcp4728_bus_t s_bus;
/** @brief VLIM order per converter. */
static rpbb_vlim_track_t s_track[2];
/** @brief Final target per converter, mV. */
static int32_t s_final_mv[2];
/** @brief Present (ramped) target per converter, mV. */
static int32_t s_now_mv[2];
/** @brief Discharge ramp level per converter, mV; -1 = tracking. */
static int32_t s_override[2] = {-1, -1};
/** @brief State for the console. */
static rpbb_dac_state_t s_st;
/** @brief Codes written; 0xFFFF before the first write. */
static uint16_t s_written[4] = {0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu};
/** @brief Time of the last poll, us. */
static uint32_t s_last_poll;
/** @brief Time of the last read-back, us. */
static uint32_t s_last_verify;

bool rpbb_dac_init(void)
{
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_vlim_track_init(&s_track[k]);
        s_st.ilim_ma[k] = RPBB_ILIM_MAX_MA;
    }
    s_st.bus_ok = mcp4728_bus_init(&s_bus, 0, RPBB_GPIO_DSDA, RPBB_GPIO_DSCL,
                                   BUS_HZ);
    return s_st.bus_ok;
}

/**
 * @brief Arm or disarm each converter's trip levels.
 * @param ok bit k: converter k's two channels read back
 */
static void arm(unsigned ok)
{
    s_st.verified = ok == 3u;
    for (unsigned k = 0; k < 2u; ++k) {
        s_st.armed[k] = (ok >> k) & 1u;
        if (s_st.armed[k]) {
            s_st.vlim_armed_mv[k] = s_st.vlim_mv[k];
        }
    }
}

/** @brief Forget the codes written: the next poll writes all four. */
static void forget_written(void)
{
    memset(s_written, 0xFF, sizeof s_written);
}

/**
 * @brief Read back and compare with the codes written.
 *
 * Every way the read-back fails (NAK, timeout, a block out of order, a
 * code, reference, gain or power-down that differs, e.g. after a
 * power-on reset of the DAC) leaves the DAC unknown: the codes are
 * forgotten so the next poll writes all four again, and the converters
 * concerned stay disarmed until a read-back matches.
 *
 * @return bit k: converter k's channels failed
 */
static uint8_t verify(void)
{
    uint8_t in[MCP4728_READ_BYTES];
    mcp4728_read_ch_t r[MCP4728_CHANNELS];
    if (!mcp4728_bus_read(&s_bus, MCP4728_ADDR, in, sizeof in)) {
        ++s_st.naks;
        forget_written();
        arm(0);
        return 3u;
    }
    unsigned ok = 3u;
    if (!mcp4728_parse_read(in, r)) {
        ok = 0;
    }
    for (unsigned ch = 0; ok != 0u && ch < MCP4728_CHANNELS; ++ch) {
        if (!mcp4728_reg_is_vdd(&r[ch], s_written[ch])) {
            ok &= ~(1u << (ch / 2u)); /* A, B: converter 1; C, D: 2 */
        }
    }
    if (ok != 3u) {
        ++s_st.mismatches;
        forget_written();
    }
    arm(ok);
    return (uint8_t)(~ok & 3u);
}

bool rpbb_dac_poll(uint32_t now_us, uint8_t *failed)
{
    *failed = 0;
    if (!s_st.bus_ok || (uint32_t)(now_us - s_last_poll) < POLL_US) {
        return false;
    }
    s_last_poll = now_us;
    rpbb_core1_view_t v;
    rpbb_core1_view(&v);
    const int32_t zero[2] = {RPBB_IL_ZERO_UV, RPBB_IL_ZERO_UV};
    for (unsigned k = 0; k < 2u; ++k) {
        if (s_override[k] >= 0) {
            s_st.vlim_mv[k] = s_override[k];
            rpbb_vlim_track_init(&s_track[k]); /* starts over after it */
        } else {
            s_st.vlim_mv[k] = rpbb_vlim_track(&s_track[k], s_final_mv[k],
                                              s_now_mv[k],
                                              v.s.fast.vpre_mv[k]);
        }
    }
    rpbb_limit_codes(s_st.codes, s_st.ilim_ma, zero, s_st.vlim_mv);
    if (memcmp(s_st.codes, s_written, sizeof s_written) != 0) {
        uint8_t out[MCP4728_MULTI_ALL_BYTES];
        mcp4728_pack_all_vdd(out, s_st.codes);
        ++s_st.writes;
        if (!mcp4728_bus_write(&s_bus, MCP4728_ADDR, out, sizeof out)) {
            ++s_st.naks;
            arm(0);
            /* a NAK part-way leaves the DAC unknown */
            forget_written();
            *failed = 3u;
            return true;
        }
        memcpy(s_written, s_st.codes, sizeof s_written);
        s_last_verify = now_us;
        *failed = verify();
        return true;
    }
    if ((uint32_t)(now_us - s_last_verify) >= VERIFY_US) {
        s_last_verify = now_us;
        *failed = verify();
        return true;
    }
    return false;
}

void rpbb_dac_set_ilim(unsigned conv, int32_t ma)
{
    if (conv < 2u) {
        s_st.ilim_ma[conv] = ma > RPBB_ILIM_MAX_MA ? RPBB_ILIM_MAX_MA
                                                   : (ma < 0 ? 0 : ma);
    }
}

void rpbb_dac_set_target(unsigned conv, int32_t final_mv, int32_t now_mv)
{
    if (conv < 2u) {
        s_final_mv[conv] = final_mv;
        s_now_mv[conv] = now_mv;
    }
}

void rpbb_dac_set_vlim_override(unsigned conv, int32_t mv)
{
    if (conv < 2u) {
        s_override[conv] = mv < 0 ? -1 : mv;
    }
}

void rpbb_dac_state(rpbb_dac_state_t *s)
{
    *s = s_st;
    s->timeouts = s_bus.timeouts;
}
