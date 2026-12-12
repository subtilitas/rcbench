/**
 * @file
 * @brief The rsn9 rail's parts on their buses: the TPS55285 converter
 *        (TI SLVSI72A section 7), the HUSB238 PD sink and the INA3221
 *        current monitors (TI SBOS576C section 8.6).  Every write is read
 *        back; a value that does not come back is an error, never a
 *        retry.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rsn9_rail.h"

#include "tps55285.h"

/* ---------------------------------------------------------- TPS55285 */

/** @brief REF code of 8.40V with INTFB = 01: the highest the driver writes (F13). */
#define REF_MAX 0x063Fu
/** @brief REF code of 0.80V with INTFB = 01 (SLVSI72A Table 7-6). */
#define REF_MIN 0x0050u
/** @brief VOUT_FS INTFB = 01: feedback ratio 0.1128. */
#define INTFB_01 1u

uint16_t rsn9_tps_ref_code(uint16_t mv)
{
    const uint16_t code = tps55285_vout_code((uint32_t)mv * 1000u, INTFB_01);
    if (code > REF_MAX)
        return REF_MAX;
    return code < REF_MIN ? (uint16_t)REF_MIN : code;
}

/**
 * @brief Read @p n registers of the converter from @p reg.
 * @param hw  board
 * @param reg first register
 * @param out bytes read
 * @param n   count
 * @return RSN9_OK or RSN9_E_NACK
 */
static int tps_read(const rsn9_hw_t *hw, uint8_t reg, uint8_t *out, size_t n)
{
    return hw->i2c_rd(hw->ctx, RSN9_BUS_I2C1, RSN9_ADDR_TPS, reg, out, n) == 0
               ? RSN9_OK : RSN9_E_NACK;
}

int rsn9_tps_write(const rsn9_hw_t *hw, uint8_t reg, uint8_t v)
{
    const uint8_t buf[2] = {reg, v};
    if (hw->i2c_wr(hw->ctx, RSN9_BUS_I2C1, RSN9_ADDR_TPS, buf, 2u) != 0)
        return RSN9_E_NACK;
    uint8_t back = 0u;
    if (tps_read(hw, reg, &back, 1u) != RSN9_OK)
        return RSN9_E_NACK;
    return back == v ? RSN9_OK : RSN9_E_READBACK;
}

int rsn9_tps_write_ref(const rsn9_hw_t *hw, uint16_t code)
{
    if (code > REF_MAX)
        code = REF_MAX;
    /* One write, 00h then 01h by auto-increment (SLVSI72A Figure 6-11):
     * VREF takes effect with 01h, so no STOP ever commits a new low byte
     * beside the old high byte (063Fh to 05DBh would pass 06DBh). */
    const uint8_t buf[3] = {TPS55285_REG_REF_LSB, (uint8_t)(code & 0xFFu),
                            (uint8_t)(code >> 8)};
    if (hw->i2c_wr(hw->ctx, RSN9_BUS_I2C1, RSN9_ADDR_TPS, buf, 3u) != 0)
        return RSN9_E_NACK;
    uint8_t back[2] = {0u, 0u};
    if (tps_read(hw, TPS55285_REG_REF_LSB, back, 2u) != RSN9_OK)
        return RSN9_E_NACK;
    return (back[0] == buf[1] && back[1] == buf[2]) ? RSN9_OK : RSN9_E_REF;
}

int rsn9_tps_check(const rsn9_hw_t *hw, const uint8_t img[RSN9_TPS_REGS])
{
    uint8_t now[RSN9_TPS_REGS];
    if (tps_read(hw, TPS55285_REG_REF_LSB, now, RSN9_TPS_REGS) != RSN9_OK)
        return RSN9_E_NACK;
    if ((img[TPS55285_REG_MODE] & TPS55285_MODE_OE) != 0u
        && (now[TPS55285_REG_MODE] & TPS55285_MODE_OE) == 0u)
        return RSN9_E_RESET;
    if (now[TPS55285_REG_REF_LSB] != img[TPS55285_REG_REF_LSB]
        || now[TPS55285_REG_REF_MSB] != img[TPS55285_REG_REF_MSB])
        return RSN9_E_REF;
    for (unsigned i = TPS55285_REG_IOUT_LIMIT; i < RSN9_TPS_REGS; ++i) {
        if (now[i] != img[i])
            return RSN9_E_READBACK;
    }
    return RSN9_OK;
}

bool rsn9_tps_answers(const rsn9_hw_t *hw)
{
    uint8_t mode = 0u;
    return tps_read(hw, TPS55285_REG_MODE, &mode, 1u) == RSN9_OK;
}

/* ----------------------------------------------------------- HUSB238 */

/** @brief PD_STATUS0 PD_SRC_VOLTAGE 1..6, mV; 0 = no contract. */
static const uint16_t k_pd_mv[16] = {0u, 5000u, 9000u, 12000u, 15000u, 18000u,
                                     20000u};
/** @brief PD_STATUS0 PD_SRC_CURRENT 0..15, mA. */
static const uint16_t k_pd_ma[16] = {500u,  700u,  1000u, 1250u, 1500u, 1750u,
                                     2000u, 2250u, 2500u, 2750u, 3000u, 3250u,
                                     3500u, 4000u, 4500u, 5000u};
/** @brief PD_STATUS1 5V_CURRENT 0..3, mA (0 = USB default current). */
static const uint16_t k_5v_ma[4] = {500u, 1500u, 2400u, 3000u};

#define PD_S1_ATTACH 0x40u /**< PD_STATUS1 bit 6 */
#define PD_S1_5V     0x04u /**< PD_STATUS1 bit 2: a 5V contract */

void rsn9_pd_decode(uint8_t s0, uint8_t s1, rsn9_contract_t *c)
{
    c->read_ok = true;
    c->attached = (s1 & PD_S1_ATTACH) != 0u;
    c->mv = 0u;
    c->ma = 0u;
    if (!c->attached)
        return;
    const uint16_t mv = k_pd_mv[s0 >> 4];
    if (mv != 0u) {
        c->mv = mv;
        c->ma = k_pd_ma[s0 & 0x0Fu];
    } else if ((s1 & PD_S1_5V) != 0u) {
        c->mv = 5000u;
        c->ma = k_5v_ma[s1 & 0x03u];
    }
}

bool rsn9_pd_read(const rsn9_hw_t *hw, rsn9_contract_t *c)
{
    uint8_t s[2] = {0u, 0u};
    if (hw->i2c_rd(hw->ctx, RSN9_BUS_I2C0, RSN9_ADDR_PD, 0x00u, s, 2u) != 0) {
        c->read_ok = false;
        c->attached = false;
        c->mv = 0u;
        c->ma = 0u;
        return false;
    }
    rsn9_pd_decode(s[0], s[1], c);
    return true;
}

uint16_t rsn9_ilim_ma(const rsn9_contract_t *c, uint16_t vin_mv)
{
    uint32_t in_mw;
    if (c->read_ok && !c->attached)
        return (uint16_t)RSN9_ILIM_PACK_MA;
    if (c->read_ok && c->mv != 0u)
        in_mw = (uint32_t)c->mv * c->ma / 1000u;
    else
        in_mw = (uint32_t)vin_mv * RSN9_USB_MA / 1000u;
    if (in_mw <= RSN9_LOGIC_MW)
        return 500u;
    /* mW / mV is A; x permille / 1000 x 1000 gives mA. */
    const uint32_t ma = (in_mw - RSN9_LOGIC_MW) * RSN9_EFF_PERMILLE
                        / RSN9_SET_MAX_MV;
    if (ma > RSN9_ILIM_PACK_MA)
        return (uint16_t)RSN9_ILIM_PACK_MA;
    return ma < 500u ? 500u : (uint16_t)ma;
}

bool rsn9_fpwm_allowed(const rsn9_contract_t *c, uint16_t vin_mv)
{
    return c->read_ok && !c->attached && vin_mv >= RSN9_VIN_MIN_MV
           && vin_mv <= RSN9_PACK_MAX_MV;
}

/* ----------------------------------------------------------- INA3221 */

#define INA_CONFIG   0x00u   /**< Configuration */
#define INA_BUS1     0x02u   /**< Channel-1 bus voltage; +2 per channel */
#define INA_CRIT1    0x07u   /**< Channel-1 Critical limit; +2 per channel */
#define INA_ME       0x0Fu   /**< Mask/Enable */
#define INA_CFG_VAL  0x7007u /**< 3 channels, 1 average, 140µs, continuous */
#define INA_ME_VAL   0x0400u /**< CEN: Critical alert latched */
#define INA_ME_CF    0x0380u /**< CF1..CF3 */

uint16_t rsn9_ina_crit_reg(int32_t ma)
{
    /* mA x 20000µΩ / 1000 = µV; 40µV a step. */
    int32_t code = ma * (int32_t)(RSN9_SHUNT_UOHM / 1000u) / 40;
    if (code > 4095)
        code = 4095;
    if (code < -4096)
        code = -4096;
    return (uint16_t)((uint32_t)code << 3);
}

/**
 * @brief Write a 16-bit INA3221 register, most significant byte first.
 * @param hw   board
 * @param part 0..2
 * @param reg  register
 * @param v    value
 * @return RSN9_OK or RSN9_E_NACK
 */
static int ina_wr(const rsn9_hw_t *hw, uint8_t part, uint8_t reg, uint16_t v)
{
    const uint8_t buf[3] = {reg, (uint8_t)(v >> 8), (uint8_t)(v & 0xFFu)};
    return hw->i2c_wr(hw->ctx, RSN9_BUS_I2C0, (uint8_t)(RSN9_ADDR_INA + part),
                      buf, 3u) == 0 ? RSN9_OK : RSN9_E_NACK;
}

/**
 * @brief Read a 16-bit INA3221 register.
 * @param hw   board
 * @param part 0..2
 * @param reg  register
 * @param v    out
 * @return RSN9_OK or RSN9_E_NACK
 */
static int ina_rd(const rsn9_hw_t *hw, uint8_t part, uint8_t reg, uint16_t *v)
{
    uint8_t b[2] = {0u, 0u};
    if (hw->i2c_rd(hw->ctx, RSN9_BUS_I2C0, (uint8_t)(RSN9_ADDR_INA + part),
                   reg, b, 2u) != 0)
        return RSN9_E_NACK;
    *v = (uint16_t)(((unsigned)b[0] << 8) | b[1]);
    return RSN9_OK;
}

/**
 * @brief Write a 16-bit register and read it back.
 * @param hw   board
 * @param part 0..2
 * @param reg  register
 * @param v    value
 * @return RSN9_OK, RSN9_E_NACK or RSN9_E_READBACK
 */
static int ina_wr_check(const rsn9_hw_t *hw, uint8_t part, uint8_t reg,
                        uint16_t v)
{
    uint16_t back = 0u;
    if (ina_wr(hw, part, reg, v) != RSN9_OK || ina_rd(hw, part, reg, &back) != RSN9_OK)
        return RSN9_E_NACK;
    return back == v ? RSN9_OK : RSN9_E_READBACK;
}

int rsn9_ina_setup(const rsn9_hw_t *hw, uint8_t part, const uint16_t ma[3])
{
    int rc = ina_wr_check(hw, part, INA_CONFIG, INA_CFG_VAL);
    for (uint8_t ch = 0u; ch < 3u && rc == RSN9_OK; ++ch)
        rc = ina_wr_check(hw, part, (uint8_t)(INA_CRIT1 + 2u * ch),
                          rsn9_ina_crit_reg((int32_t)ma[ch]));
    if (rc == RSN9_OK && ina_wr(hw, part, INA_ME, INA_ME_VAL) != RSN9_OK)
        rc = RSN9_E_NACK;
    uint16_t me = 0u;
    /* The read clears a latched alert; CEN must read back set. */
    if (rc == RSN9_OK && ina_rd(hw, part, INA_ME, &me) != RSN9_OK)
        rc = RSN9_E_NACK;
    if (rc == RSN9_OK && (me & INA_ME_VAL) == 0u)
        rc = RSN9_E_READBACK;
    return rc;
}

int rsn9_ina_set_crit(const rsn9_hw_t *hw, uint8_t port, int32_t ma)
{
    const uint8_t part = (uint8_t)(port / 3u);
    const uint8_t ch = (uint8_t)(port % 3u);
    return ina_wr_check(hw, part, (uint8_t)(INA_CRIT1 + 2u * ch),
                        rsn9_ina_crit_reg(ma));
}

int rsn9_ina_bus_mv(const rsn9_hw_t *hw, uint8_t port, uint16_t *mv)
{
    uint16_t v = 0u;
    if (port >= RSN9_PORTS
        || ina_rd(hw, (uint8_t)(port / 3u), (uint8_t)(INA_BUS1 + 2u * (port % 3u)),
                  &v) != RSN9_OK)
        return RSN9_E_NACK;
    /* Bits 15-3, 8mV a step; the sign bit reads 0 on a bus at 0V or more. */
    *mv = (v & 0x8000u) != 0u ? 0u : (uint16_t)((v >> 3) * 8u);
    return RSN9_OK;
}

uint8_t rsn9_ina_take_alert(const rsn9_hw_t *hw)
{
    uint8_t port = 0xFFu;
    for (uint8_t part = 0u; part < RSN9_INA_PARTS; ++part) {
        uint16_t me = 0u;
        if (ina_rd(hw, part, INA_ME, &me) != RSN9_OK || port != 0xFFu
            || (me & INA_ME_CF) == 0u)
            continue;
        /* CF1 bit 9, CF2 bit 8, CF3 bit 7. */
        for (uint8_t ch = 0u; ch < 3u; ++ch) {
            if ((me & (0x0200u >> ch)) != 0u) {
                port = (uint8_t)(part * 3u + ch);
                break;
            }
        }
    }
    return port;
}
