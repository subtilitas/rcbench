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
 * @brief Arm or disarm both converters' trip lines.
 * @param ok read-back matched
 */
static void arm(bool ok)
{
    s_st.verified = ok;
    for (unsigned k = 0; k < 2u; ++k) {
        if (ok) {
            rpbb_core1_set_vtrip(k, s_st.vlim_mv[k]);
        }
        rpbb_core1_set_levels_armed(k, ok);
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
 * Every way the read-back fails (NAK, a block out of order, a code,
 * reference, gain or power-down that differs, e.g. after a power-on reset
 * of the DAC) leaves the DAC unknown: the codes are forgotten so the next
 * poll writes all four again, and the trips stay disarmed until a
 * read-back matches.
 */
static void verify(void)
{
    uint8_t in[MCP4728_READ_BYTES];
    mcp4728_read_ch_t r[MCP4728_CHANNELS];
    if (!mcp4728_bus_read(&s_bus, MCP4728_ADDR, in, sizeof in)) {
        ++s_st.naks;
        forget_written();
        arm(false);
        return;
    }
    bool ok = mcp4728_parse_read(in, r);
    for (unsigned ch = 0; ok && ch < MCP4728_CHANNELS; ++ch) {
        ok = mcp4728_reg_is_vdd(&r[ch], s_written[ch]);
    }
    if (!ok) {
        ++s_st.mismatches;
        forget_written();
    }
    arm(ok);
}

void rpbb_dac_poll(uint32_t now_us)
{
    if (!s_st.bus_ok || (uint32_t)(now_us - s_last_poll) < POLL_US) {
        return;
    }
    s_last_poll = now_us;
    rpbb_core1_view_t v;
    rpbb_core1_view(&v);
    const int32_t zero[2] = {RPBB_IL_ZERO_UV, RPBB_IL_ZERO_UV};
    for (unsigned k = 0; k < 2u; ++k) {
        s_st.vlim_mv[k] = rpbb_vlim_track(&s_track[k], s_final_mv[k],
                                          s_now_mv[k], v.s.fast.vpre_mv[k]);
    }
    rpbb_limit_codes(s_st.codes, s_st.ilim_ma, zero, s_st.vlim_mv);
    if (memcmp(s_st.codes, s_written, sizeof s_written) != 0) {
        uint8_t out[MCP4728_MULTI_ALL_BYTES];
        mcp4728_pack_all_vdd(out, s_st.codes);
        ++s_st.writes;
        if (!mcp4728_bus_write(&s_bus, MCP4728_ADDR, out, sizeof out)) {
            ++s_st.naks;
            arm(false);
            /* a NAK part-way leaves the DAC unknown */
            forget_written();
            return;
        }
        memcpy(s_written, s_st.codes, sizeof s_written);
        s_last_verify = now_us;
        verify();
    } else if ((uint32_t)(now_us - s_last_verify) >= VERIFY_US) {
        s_last_verify = now_us;
        verify();
    }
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

void rpbb_dac_state(rpbb_dac_state_t *s)
{
    *s = s_st;
}
