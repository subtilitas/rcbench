/**
 * @file
 * @brief TPS55285 register codec: fields, reset values, masks and scaling
 *        of TI SLVSI72A section 7 (tps55285.h).
 *
 * Voltages are computed in units of 0.1uV, where one VREF step is exactly
 * 5645 and 45mV is 450000, so a result is rounded once, at the end.
 *
 * SPDX-License-Identifier: MIT
 */
#include "tps55285.h"

#include <stddef.h>

/** @brief VREF at code 0, in 0.1uV. */
#define VREF0_E1   450000u
/** @brief One VREF step, in 0.1uV. */
#define VSTEP_E1   5645u

/** @brief Reset values, 00h to 07h (SLVSI72A Table 7-10). */
static const uint8_t k_reset[TPS55285_REG_COUNT] = {
    TPS55285_RESET_REF_LSB, TPS55285_RESET_REF_MSB,
    TPS55285_RESET_IOUT_LIMIT, TPS55285_RESET_VOUT_SR,
    TPS55285_RESET_VOUT_FS, TPS55285_RESET_CDC,
    TPS55285_RESET_MODE, TPS55285_RESET_STATUS,
};

/** @brief R/W bits, 00h to 07h. */
static const uint8_t k_write[TPS55285_REG_COUNT] = {
    0xFFu, TPS55285_REF_MSB_VREF, 0xFFu,
    TPS55285_VOUT_SR_OCP_DELAY | TPS55285_VOUT_SR_SR,
    TPS55285_VOUT_FS_FB | TPS55285_VOUT_FS_FB_OVP | TPS55285_VOUT_FS_INTFB,
    0xFFu, 0xFFu, 0x00u,
};

/** @brief Internal feedback ratios x 10^6, INTFB 00b to 11b. */
static const uint32_t k_ratio_e6[4] = { 225600u, 112800u, 75200u, 56400u };
/** @brief OCP_DELAY in microseconds: 128us and 1.024 x 3, 6, 12ms. */
static const uint32_t k_ocp_us[4] = { 128u, 3072u, 6144u, 12288u };
/** @brief SR in microvolts per microsecond. */
static const uint32_t k_sr[4] = { 1250u, 2500u, 5000u, 10000u };
/** @brief FSW in hertz. */
static const uint32_t k_fsw[4] = { 400000u, 800000u, 1600000u, 2100000u };

/**
 * @brief Divide rounding half up, saturating at UINT32_MAX.
 * @param n numerator
 * @param d denominator, not 0
 * @return n / d rounded to the nearest, a half up, at most UINT32_MAX
 */
static uint32_t div_round_sat(uint64_t n, uint64_t d)
{
    uint64_t q = n / d;
    if (n % d >= d - d / 2u)
        ++q;
    return q > UINT32_MAX ? UINT32_MAX : (uint32_t)q;
}

/**
 * @brief VREF of a code in 0.1uV.
 * @param code VREF code; a code above 2047 counts as 2047
 * @return 450000 + code x 5645
 */
static uint32_t vref_e1(uint16_t code)
{
    if (code > TPS55285_VREF_MAX)
        code = TPS55285_VREF_MAX;
    return VREF0_E1 + (uint32_t)code * VSTEP_E1;
}

/**
 * @brief Nearest VREF code to a value in 0.1uV times @p scale.
 * @param v_scaled VREF in 0.1uV, multiplied by @p scale
 * @param scale    the factor @p v_scaled carries
 * @return 0 to 2047
 */
static uint16_t vref_code_scaled(uint64_t v_scaled, uint64_t scale)
{
    const uint64_t zero = (uint64_t)VREF0_E1 * scale;
    if (v_scaled <= zero)
        return 0u;
    const uint32_t k = div_round_sat(v_scaled - zero,
                                     (uint64_t)VSTEP_E1 * scale);
    return k > TPS55285_VREF_MAX ? (uint16_t)TPS55285_VREF_MAX : (uint16_t)k;
}

bool tps55285_reg_defined(uint8_t addr)
{
    return addr < TPS55285_REG_COUNT;
}

uint8_t tps55285_reset_value(uint8_t addr)
{
    return tps55285_reg_defined(addr) ? k_reset[addr] : 0u;
}

uint8_t tps55285_write_mask(uint8_t addr)
{
    return tps55285_reg_defined(addr) ? k_write[addr] : 0u;
}

uint8_t tps55285_read_mask(uint8_t addr)
{
    if (addr == TPS55285_REG_STATUS)
        return TPS55285_STATUS_FAULTS | TPS55285_STATUS_OP;
    return tps55285_write_mask(addr);
}

void tps55285_cfg_reset(tps55285_cfg_t *c, bool default_oe)
{
    if (c == NULL)
        return;
    tps55285_decode(k_reset, c);
    if (default_oe) {
        c->oe = true;
        c->fb = true;
    }
}

uint8_t tps55285_encode_reg(const tps55285_cfg_t *c, uint8_t addr)
{
    if (c == NULL)
        return 0u;
    switch (addr) {
    case TPS55285_REG_REF_LSB:
        return (uint8_t)(c->vref & 0xFFu);
    case TPS55285_REG_REF_MSB:
        return (uint8_t)((c->vref >> 8) & TPS55285_REF_MSB_VREF);
    case TPS55285_REG_IOUT_LIMIT:
        return (uint8_t)((c->current_limit_en ? TPS55285_IOUT_LIMIT_EN : 0u)
                         | (c->current_limit & TPS55285_IOUT_LIMIT_SETTING));
    case TPS55285_REG_VOUT_SR:
        return (uint8_t)(((unsigned)(c->ocp_delay & 3u)
                          << TPS55285_VOUT_SR_OCP_DELAY_SHIFT)
                         | (c->sr & TPS55285_VOUT_SR_SR));
    case TPS55285_REG_VOUT_FS:
        return (uint8_t)((c->fb ? TPS55285_VOUT_FS_FB : 0u)
                         | (c->fb_ovp ? TPS55285_VOUT_FS_FB_OVP : 0u)
                         | (c->intfb & TPS55285_VOUT_FS_INTFB));
    case TPS55285_REG_CDC:
        return (uint8_t)((c->sc_mask ? TPS55285_CDC_SC_MASK : 0u)
                         | (c->ocp_mask ? TPS55285_CDC_OCP_MASK : 0u)
                         | (c->ovp_mask ? TPS55285_CDC_OVP_MASK : 0u)
                         | (c->tsd_mask ? TPS55285_CDC_TSD_MASK : 0u)
                         | (c->cdc_option ? TPS55285_CDC_OPTION : 0u)
                         | (c->cdc & TPS55285_CDC_CDC));
    case TPS55285_REG_MODE:
        return (uint8_t)((c->oe ? TPS55285_MODE_OE : 0u)
                         | (c->spreadspectrum ? TPS55285_MODE_SPREADSPECTRUM : 0u)
                         | (c->hiccup ? TPS55285_MODE_HICCUP : 0u)
                         | (c->dischg ? TPS55285_MODE_DISCHG : 0u)
                         | ((unsigned)(c->fsw & 3u) << TPS55285_MODE_FSW_SHIFT)
                         | (c->fpwm ? TPS55285_MODE_FPWM : 0u)
                         | (c->dischg_2 ? TPS55285_MODE_DISCHG_2 : 0u));
    default:
        return 0u;
    }
}

bool tps55285_decode_reg(tps55285_cfg_t *c, uint8_t addr, uint8_t value)
{
    if (c == NULL)
        return false;
    switch (addr) {
    case TPS55285_REG_REF_LSB:
        c->vref = (uint16_t)((c->vref & 0x700u) | value);
        return true;
    case TPS55285_REG_REF_MSB:
        c->vref = (uint16_t)((c->vref & 0xFFu)
                             | ((unsigned)(value & TPS55285_REF_MSB_VREF) << 8));
        return true;
    case TPS55285_REG_IOUT_LIMIT:
        c->current_limit_en = (value & TPS55285_IOUT_LIMIT_EN) != 0u;
        c->current_limit = (uint8_t)(value & TPS55285_IOUT_LIMIT_SETTING);
        return true;
    case TPS55285_REG_VOUT_SR:
        c->ocp_delay = (uint8_t)((value & TPS55285_VOUT_SR_OCP_DELAY)
                                 >> TPS55285_VOUT_SR_OCP_DELAY_SHIFT);
        c->sr = (uint8_t)(value & TPS55285_VOUT_SR_SR);
        return true;
    case TPS55285_REG_VOUT_FS:
        c->fb = (value & TPS55285_VOUT_FS_FB) != 0u;
        c->fb_ovp = (value & TPS55285_VOUT_FS_FB_OVP) != 0u;
        c->intfb = (uint8_t)(value & TPS55285_VOUT_FS_INTFB);
        return true;
    case TPS55285_REG_CDC:
        c->sc_mask = (value & TPS55285_CDC_SC_MASK) != 0u;
        c->ocp_mask = (value & TPS55285_CDC_OCP_MASK) != 0u;
        c->ovp_mask = (value & TPS55285_CDC_OVP_MASK) != 0u;
        c->tsd_mask = (value & TPS55285_CDC_TSD_MASK) != 0u;
        c->cdc_option = (value & TPS55285_CDC_OPTION) != 0u;
        c->cdc = (uint8_t)(value & TPS55285_CDC_CDC);
        return true;
    case TPS55285_REG_MODE:
        c->oe = (value & TPS55285_MODE_OE) != 0u;
        c->spreadspectrum = (value & TPS55285_MODE_SPREADSPECTRUM) != 0u;
        c->hiccup = (value & TPS55285_MODE_HICCUP) != 0u;
        c->dischg = (value & TPS55285_MODE_DISCHG) != 0u;
        c->fsw = (uint8_t)((value & TPS55285_MODE_FSW) >> TPS55285_MODE_FSW_SHIFT);
        c->fpwm = (value & TPS55285_MODE_FPWM) != 0u;
        c->dischg_2 = (value & TPS55285_MODE_DISCHG_2) != 0u;
        return true;
    default:
        return false;
    }
}

void tps55285_encode(const tps55285_cfg_t *c, uint8_t regs[TPS55285_CFG_REGS])
{
    if (c == NULL || regs == NULL)
        return;
    for (uint8_t a = 0; a < TPS55285_CFG_REGS; ++a)
        regs[a] = tps55285_encode_reg(c, a);
}

void tps55285_decode(const uint8_t regs[TPS55285_CFG_REGS], tps55285_cfg_t *c)
{
    if (regs == NULL || c == NULL)
        return;
    for (uint8_t a = 0; a < TPS55285_CFG_REGS; ++a)
        (void)tps55285_decode_reg(c, a, regs[a]);
}

uint8_t tps55285_status_encode(const tps55285_status_t *s)
{
    if (s == NULL)
        return TPS55285_RESET_STATUS;
    return (uint8_t)((s->scp ? TPS55285_STATUS_SCP : 0u)
                     | (s->ocp ? TPS55285_STATUS_OCP : 0u)
                     | (s->ovp ? TPS55285_STATUS_OVP : 0u)
                     | (s->tsd ? TPS55285_STATUS_TSD : 0u)
                     | ((unsigned)s->op & TPS55285_STATUS_OP));
}

void tps55285_status_decode(uint8_t value, tps55285_status_t *s)
{
    if (s == NULL)
        return;
    s->scp = (value & TPS55285_STATUS_SCP) != 0u;
    s->ocp = (value & TPS55285_STATUS_OCP) != 0u;
    s->ovp = (value & TPS55285_STATUS_OVP) != 0u;
    s->tsd = (value & TPS55285_STATUS_TSD) != 0u;
    s->op = (tps55285_op_t)(value & TPS55285_STATUS_OP);
}

uint8_t tps55285_mode_pin_addr(tps55285_mode_pin_t pin)
{
    return (pin == TPS55285_MODE_PIN_0R || pin == TPS55285_MODE_PIN_24K9)
               ? TPS55285_ADDR_75H : TPS55285_ADDR_74H;
}

bool tps55285_mode_pin_default_oe(tps55285_mode_pin_t pin)
{
    return pin != TPS55285_MODE_PIN_0R && pin != TPS55285_MODE_PIN_48K7;
}

uint32_t tps55285_vref_uv(uint16_t code)
{
    return div_round_sat(vref_e1(code), 10u);
}

uint16_t tps55285_vref_code(uint32_t vref_uv)
{
    return vref_code_scaled((uint64_t)vref_uv * 10u, 1u);
}

uint32_t tps55285_intfb_ratio_e6(uint8_t intfb)
{
    return k_ratio_e6[intfb & 3u];
}

uint32_t tps55285_vout_uv(uint16_t code, uint8_t intfb)
{
    /* VOUT[uV] = VREF[0.1uV] / 10 / (ratio_e6 / 10^6). */
    return div_round_sat((uint64_t)vref_e1(code) * 100000u,
                         tps55285_intfb_ratio_e6(intfb));
}

uint16_t tps55285_vout_code(uint32_t vout_uv, uint8_t intfb)
{
    /* VREF[0.1uV] x 10^5 = VOUT[uV] x ratio_e6. */
    return vref_code_scaled((uint64_t)vout_uv * tps55285_intfb_ratio_e6(intfb),
                            100000u);
}

uint32_t tps55285_vout_ext_uv(uint16_t code, uint32_t up_ohm, uint32_t bt_ohm)
{
    if (bt_ohm == 0u)
        return 0u;
    /* VREF[0.1uV] x (up + bt) / (bt x 10); at most 1.2e7 x 8.6e9. */
    return div_round_sat((uint64_t)vref_e1(code)
                             * ((uint64_t)up_ohm + bt_ohm),
                         (uint64_t)bt_ohm * 10u);
}

uint32_t tps55285_ilim_ma(uint8_t setting)
{
    setting &= TPS55285_IOUT_LIMIT_SETTING;
    return setting <= 10u ? 500u : (uint32_t)setting * 50u;
}

uint8_t tps55285_ilim_code(uint32_t ma)
{
    const uint32_t k = ma / 50u;
    if (k < 10u)
        return 10u;
    return k > TPS55285_IOUT_LIMIT_SETTING ? (uint8_t)TPS55285_IOUT_LIMIT_SETTING
                                           : (uint8_t)k;
}

uint32_t tps55285_ocp_delay_us(uint8_t code)
{
    return k_ocp_us[code & 3u];
}

uint32_t tps55285_sr_uv_per_us(uint8_t code)
{
    return k_sr[code & 3u];
}

uint32_t tps55285_fsw_hz(uint8_t code)
{
    return k_fsw[code & 3u];
}

uint32_t tps55285_cdc_rise_uv(uint8_t code, uint32_t iout_ma)
{
    /* code x 100mV per 5A = code x 20uV per mA. */
    const uint64_t v = (uint64_t)(code & TPS55285_CDC_CDC) * 20u * iout_ma;
    return v > UINT32_MAX ? UINT32_MAX : (uint32_t)v;
}
