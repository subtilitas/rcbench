/**
 * @file
 * @brief TPS55285 register codec: the eight registers of the TI TPS55285
 *        buck-boost converter (data sheet SLVSI72A, section 7), their
 *        fields, reset values, write masks and the scaling of each code
 *        to volts, amperes, seconds and hertz.  No bus and no pin driver.
 *
 * Registers: 00h REF_LSB, 01h REF_MSB (VREF, 11 bits), 02h IOUT_LIMIT,
 * 03h VOUT_SR, 04h VOUT_FS, 05h CDC, 06h MODE, 07h STATUS (read only).
 * Every other register address is undefined.  Reserved bits read 0 and a
 * write to them changes nothing.
 *
 * Scaling, from SLVSI72A:
 * - VREF = 45mV + code x 0.5645mV, code 0 to 2047.
 * - Internal feedback: VOUT = VREF / ratio, ratio 0.2256, 0.1128, 0.0752,
 *   0.0564 for INTFB 00b to 11b.  External feedback:
 *   VOUT = VREF x (1 + RFB_UP / RFB_BT).
 * - Output current limit: 500mA for codes 0 to 10, code x 50mA above.
 * - OCP_DELAY 128µs, 3.072ms, 6.144ms, 12.288ms; SR 1.25, 2.5, 5,
 *   10mV/µs; FSW 400kHz, 800kHz, 1.6MHz, 2.1MHz; CDC rise code x 0.1V
 *   at 5A, linear in the output current.
 *
 * TPS55285 and Texas Instruments are names or trademarks of their owner;
 * they are used here only to say which device this module describes
 * (README.md, "Trademarks").
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef TPS55285_H
#define TPS55285_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @name I2C target addresses (7-bit), set by the MODE pin resistor
 *  @{ */
#define TPS55285_ADDR_75H 0x75u /**< MODE pin 0Ω or 24.9kΩ */
#define TPS55285_ADDR_74H 0x74u /**< MODE pin 48.7kΩ, 82.5kΩ or open */
/** @} */

/** @brief Number of defined registers, 00h to 07h. */
#define TPS55285_REG_COUNT 8u
/** @brief Number of configuration registers, 00h to 06h (STATUS excluded). */
#define TPS55285_CFG_REGS 7u

/** @brief Register addresses. */
typedef enum {
    TPS55285_REG_REF_LSB    = 0x00, /**< VREF[7:0] */
    TPS55285_REG_REF_MSB    = 0x01, /**< VREF[10:8] */
    TPS55285_REG_IOUT_LIMIT = 0x02, /**< output current limit */
    TPS55285_REG_VOUT_SR    = 0x03, /**< OCP delay and slew rate */
    TPS55285_REG_VOUT_FS    = 0x04, /**< feedback selection */
    TPS55285_REG_CDC        = 0x05, /**< fault indication masks, cable compensation */
    TPS55285_REG_MODE       = 0x06, /**< output enable and operating mode */
    TPS55285_REG_STATUS     = 0x07, /**< fault flags and operating status, read only */
} tps55285_reg_t;

/** @name Reset values (SLVSI72A Table 7-10)
 *  @{ */
#define TPS55285_RESET_REF_LSB    0xA4u /**< 00h */
#define TPS55285_RESET_REF_MSB    0x01u /**< 01h */
#define TPS55285_RESET_IOUT_LIMIT 0xE4u /**< 02h: limit on, 5A */
#define TPS55285_RESET_VOUT_SR    0x01u /**< 03h: 128µs, 2.5mV/µs */
#define TPS55285_RESET_VOUT_FS    0x03u /**< 04h: internal feedback, ratio 0.0564 */
#define TPS55285_RESET_CDC        0xF0u /**< 05h: every indication on, no compensation */
#define TPS55285_RESET_MODE       0x20u /**< 06h: OE 0, hiccup, 400kHz, PFM */
#define TPS55285_RESET_STATUS     0x01u /**< 07h: no flag, buck */
/** @} */

/** @name REF_MSB (01h) and VREF
 *  @{ */
#define TPS55285_REF_MSB_VREF   0x07u   /**< VREF[10:8]; bits 7:3 reserved */
#define TPS55285_VREF_MAX       2047u   /**< largest 11-bit code */
#define TPS55285_VREF_RESET     0x1A4u  /**< 282mV */
/** @} */

/** @name IOUT_LIMIT (02h)
 *  @{ */
#define TPS55285_IOUT_LIMIT_EN      0x80u /**< Current_Limit_EN: 1 = limit on */
#define TPS55285_IOUT_LIMIT_SETTING 0x7Fu /**< Current_Limit_Setting */
/** @} */

/** @name VOUT_SR (03h)
 *  @{ */
#define TPS55285_VOUT_SR_OCP_DELAY       0x30u /**< OCP_DELAY[1:0] */
#define TPS55285_VOUT_SR_OCP_DELAY_SHIFT 4u /**< position of OCP_DELAY */
#define TPS55285_VOUT_SR_SR              0x03u /**< SR[1:0]; bits 7:6, 3:2 reserved */
/** @} */

/** @name VOUT_FS (04h)
 *  @{ */
#define TPS55285_VOUT_FS_FB     0x80u /**< 1 = external feedback divider */
#define TPS55285_VOUT_FS_FB_OVP 0x40u /**< 1 = 115% output OVP disabled */
#define TPS55285_VOUT_FS_INTFB  0x03u /**< INTFB[1:0]; bits 5:2 reserved */
/** @} */

/** @name CDC (05h); a mask bit of 1 enables the indication on FB/INT
 *  @{ */
#define TPS55285_CDC_SC_MASK    0x80u /**< SC indication */
#define TPS55285_CDC_OCP_MASK   0x40u /**< OCP indication */
#define TPS55285_CDC_OVP_MASK   0x20u /**< OVP indication */
#define TPS55285_CDC_TSD_MASK   0x10u /**< TSD indication */
#define TPS55285_CDC_OPTION     0x08u /**< 1 = cable compensation on */
#define TPS55285_CDC_CDC        0x07u /**< CDC[2:0] */
/** @} */

/** @name MODE (06h)
 *  @{ */
#define TPS55285_MODE_OE             0x80u /**< 1 = output enabled */
#define TPS55285_MODE_SPREADSPECTRUM 0x40u /**< 1 = frequency dithering on */
#define TPS55285_MODE_HICCUP         0x20u /**< 1 = hiccup on output short circuit */
#define TPS55285_MODE_DISCHG         0x10u /**< 1 = output discharge when OE is cleared */
#define TPS55285_MODE_FSW            0x0Cu /**< FSW[1:0] */
#define TPS55285_MODE_FSW_SHIFT      2u /**< position of FSW */
#define TPS55285_MODE_FPWM           0x02u /**< 1 = FPWM, 0 = PFM at light load */
#define TPS55285_MODE_DISCHG_2       0x01u /**< 1 = no discharge while VREF falls */
/** @} */

/** @name STATUS (07h)
 *  @{ */
#define TPS55285_STATUS_SCP    0x80u /**< short circuit */
#define TPS55285_STATUS_OCP    0x40u /**< output current at the limit */
#define TPS55285_STATUS_OVP    0x20u /**< output overvoltage */
#define TPS55285_STATUS_TSD    0x10u /**< thermal shutdown */
#define TPS55285_STATUS_FAULTS 0xF0u /**< the four clear-on-read flags */
#define TPS55285_STATUS_OP     0x03u /**< STATUS[1:0], operating status */
/** @} */

/** @name Data-sheet typical values (SLVSI72A section 5 and 6)
 *  @{ */
#define TPS55285_SOFT_START_US     3900u   /**< reference ramp, 0V to the set VREF */
#define TPS55285_HICCUP_OFF_US     76000u  /**< switching off between restarts */
#define TPS55285_SCP_VOUT_MV       800u    /**< short circuit: VOUT below this at the limit */
#define TPS55285_OVP_PERMILLE      1150u   /**< output OVP, of the target */
#define TPS55285_OVP_HYST_PERMILLE 23u     /**< output OVP hysteresis, of the target */
#define TPS55285_VIN_OVP_MV        22500u  /**< input OVP, rising */
#define TPS55285_VIN_OVP_HYST_MV   900u    /**< input OVP hysteresis */
#define TPS55285_DISCHG_MA         100u    /**< discharge current with DISCHG = 1, OE cleared */
#define TPS55285_ILIM_AVG_MA       8000u   /**< average inductor current limit */
/** @} */

/** @brief Operating status, STATUS[1:0]. */
typedef enum {
    TPS55285_OP_BOOST      = 0, /**< 00b */
    TPS55285_OP_BUCK       = 1, /**< 01b, also the reset value */
    TPS55285_OP_BUCK_BOOST = 2, /**< 10b */
    TPS55285_OP_RESERVED   = 3, /**< 11b */
} tps55285_op_t;

/** @brief Resistor from the MODE pin to AGND (SLVSI72A Table 6-2). */
typedef enum {
    TPS55285_MODE_PIN_0R   = 0, /**< 0Ω: 75h, default OE 0 */
    TPS55285_MODE_PIN_24K9 = 1, /**< 24.9kΩ: 75h, default OE 1 */
    TPS55285_MODE_PIN_48K7 = 2, /**< 48.7kΩ: 74h, default OE 0 */
    TPS55285_MODE_PIN_OPEN = 3, /**< 82.5kΩ or open: 74h, default OE 1 */
} tps55285_mode_pin_t;

/**
 * @brief The configuration registers 00h to 06h as fields.  Each field
 *        holds the bit value as the data sheet names it, so a flag whose
 *        bit means "off" (fb_ovp, dischg_2) is true when that bit is 1.
 */
typedef struct {
    uint16_t vref;           /**< VREF[10:0], 0 to 2047 */
    bool     current_limit_en; /**< IOUT_LIMIT[7] */
    uint8_t  current_limit;  /**< Current_Limit_Setting, 0 to 127 */
    uint8_t  ocp_delay;      /**< OCP_DELAY, 0 to 3 */
    uint8_t  sr;             /**< SR, 0 to 3 */
    bool     fb;             /**< FB: true = external feedback */
    bool     fb_ovp;         /**< FB_OVP: true = 115% OVP disabled */
    uint8_t  intfb;          /**< INTFB, 0 to 3 */
    bool     sc_mask;        /**< SC indication on FB/INT enabled */
    bool     ocp_mask;       /**< OCP indication on FB/INT enabled */
    bool     ovp_mask;       /**< OVP indication on FB/INT enabled */
    bool     tsd_mask;       /**< TSD indication on FB/INT enabled */
    bool     cdc_option;     /**< cable compensation enabled */
    uint8_t  cdc;            /**< CDC, 0 to 7 */
    bool     oe;             /**< output enable */
    bool     spreadspectrum; /**< frequency dithering enabled */
    bool     hiccup;         /**< hiccup on output short circuit */
    bool     dischg;         /**< output discharge on OE cleared */
    uint8_t  fsw;            /**< FSW, 0 to 3 */
    bool     fpwm;           /**< true = FPWM, false = PFM at light load */
    bool     dischg_2;       /**< true = no discharge while VREF falls */
} tps55285_cfg_t;

/** @brief The STATUS register (07h) as fields. */
typedef struct {
    bool          scp; /**< short circuit */
    bool          ocp; /**< output current at the limit */
    bool          ovp; /**< output overvoltage */
    bool          tsd; /**< thermal shutdown */
    tps55285_op_t op;  /**< operating status */
} tps55285_status_t;

/**
 * @brief Whether @p addr is one of the registers 00h to 07h.
 * @param addr register address
 * @return true for 00h to 07h
 */
bool tps55285_reg_defined(uint8_t addr);

/**
 * @brief Reset value of a register.
 * @param addr register address
 * @return the value of SLVSI72A Table 7-10, 0 for an undefined address
 */
uint8_t tps55285_reset_value(uint8_t addr);

/**
 * @brief The bits of a register that a host write changes.
 * @param addr register address
 * @return the R/W bits; 0 for STATUS and for an undefined address
 */
uint8_t tps55285_write_mask(uint8_t addr);

/**
 * @brief The bits of a register that read back other than 0.
 * @param addr register address
 * @return every bit that is not reserved; 0 for an undefined address
 */
uint8_t tps55285_read_mask(uint8_t addr);

/**
 * @brief Fill @p c with the reset values.
 * @param c          configuration to fill; NULL does nothing
 * @param default_oe the MODE pin's default OE bit: true sets OE and FB
 *                   (SLVSI72A 6.3.2)
 */
void tps55285_cfg_reset(tps55285_cfg_t *c, bool default_oe);

/**
 * @brief Encode one configuration register from its fields.  A field
 *        wider than its bits is cut to them.
 * @param c    configuration; NULL encodes 0
 * @param addr 00h to 06h
 * @return the register byte, reserved bits 0; 0 for STATUS and for an
 *         undefined address
 */
uint8_t tps55285_encode_reg(const tps55285_cfg_t *c, uint8_t addr);

/**
 * @brief Decode one configuration register into its fields.  Reserved
 *        bits are ignored.  REF_LSB and REF_MSB each set their part of
 *        vref and keep the other.
 * @param c     configuration to update; NULL refuses
 * @param addr  00h to 06h
 * @param value register byte
 * @return false for NULL, STATUS or an undefined address, with @p c
 *         unchanged
 */
bool tps55285_decode_reg(tps55285_cfg_t *c, uint8_t addr, uint8_t value);

/**
 * @brief Encode the registers 00h to 06h.
 * @param c    configuration; NULL leaves @p regs untouched
 * @param regs out: TPS55285_CFG_REGS bytes; NULL does nothing
 */
void tps55285_encode(const tps55285_cfg_t *c, uint8_t regs[TPS55285_CFG_REGS]);

/**
 * @brief Decode the registers 00h to 06h.
 * @param regs TPS55285_CFG_REGS bytes; NULL leaves @p c untouched
 * @param c    out; NULL does nothing
 */
void tps55285_decode(const uint8_t regs[TPS55285_CFG_REGS], tps55285_cfg_t *c);

/**
 * @brief Encode STATUS.
 * @param s status; NULL encodes the reset value 01h
 * @return the register byte, reserved bits 0
 */
uint8_t tps55285_status_encode(const tps55285_status_t *s);

/**
 * @brief Decode STATUS; reserved bits are ignored.
 * @param value register byte
 * @param s     out; NULL does nothing
 */
void tps55285_status_decode(uint8_t value, tps55285_status_t *s);

/**
 * @brief The I2C address a MODE pin resistor selects.
 * @param pin MODE pin resistor; a value outside the enum gives 74h
 * @return 75h or 74h
 */
uint8_t tps55285_mode_pin_addr(tps55285_mode_pin_t pin);

/**
 * @brief The default OE bit a MODE pin resistor selects.
 * @param pin MODE pin resistor; a value outside the enum gives true
 * @return true for 24.9kΩ and for 82.5kΩ or open
 */
bool tps55285_mode_pin_default_oe(tps55285_mode_pin_t pin);

/**
 * @brief Reference voltage of a VREF code.
 * @param code VREF, 0 to 2047; a larger code counts as 2047
 * @return VREF in microvolts, rounded to the nearest: 45000 at 000h,
 *         282090 at 1A4h, 1200532 at 7FFh
 */
uint32_t tps55285_vref_uv(uint16_t code);

/**
 * @brief VREF code nearest to a reference voltage.
 * @param vref_uv reference voltage in microvolts
 * @return 0 to 2047, the nearest code; 0 below 45mV, 2047 above 1200.532mV
 */
uint16_t tps55285_vref_code(uint32_t vref_uv);

/**
 * @brief Internal feedback ratio of an INTFB code.
 * @param intfb INTFB, 0 to 3; cut to 2 bits
 * @return the ratio x 10^6: 225600, 112800, 75200, 56400
 */
uint32_t tps55285_intfb_ratio_e6(uint8_t intfb);

/**
 * @brief Output voltage with internal feedback: VREF / ratio.
 * @param code  VREF, 0 to 2047; a larger code counts as 2047
 * @param intfb INTFB, 0 to 3; cut to 2 bits
 * @return VOUT in microvolts, rounded to the nearest
 */
uint32_t tps55285_vout_uv(uint16_t code, uint8_t intfb);

/**
 * @brief VREF code whose internal-feedback output voltage is nearest to
 *        @p vout_uv.
 * @param vout_uv output voltage in microvolts
 * @param intfb   INTFB, 0 to 3; cut to 2 bits
 * @return 0 to 2047, clamped at both ends
 */
uint16_t tps55285_vout_code(uint32_t vout_uv, uint8_t intfb);

/**
 * @brief Output voltage with external feedback: VREF x (1 + up / bottom).
 * @param code   VREF, 0 to 2047; a larger code counts as 2047
 * @param up_ohm RFB_UP in ohms
 * @param bt_ohm RFB_BT in ohms
 * @return VOUT in microvolts, rounded to the nearest; 0 when @p bt_ohm
 *         is 0; UINT32_MAX when the result does not fit
 */
uint32_t tps55285_vout_ext_uv(uint16_t code, uint32_t up_ohm, uint32_t bt_ohm);

/**
 * @brief Output current limit of a Current_Limit_Setting code.
 * @param setting 0 to 127; cut to 7 bits
 * @return milliamperes: 500 for 0 to 10, setting x 50 above
 */
uint32_t tps55285_ilim_ma(uint8_t setting);

/**
 * @brief Current_Limit_Setting code of the highest limit at or below
 *        @p ma.
 * @param ma current limit in milliamperes
 * @return 10 to 127: 10 (500mA) for anything below 550mA, 127 (6.35A)
 *         at or above 6350mA
 */
uint8_t tps55285_ilim_code(uint32_t ma);

/**
 * @brief OCP response delay of an OCP_DELAY code.
 * @param code 0 to 3; cut to 2 bits
 * @return microseconds: 128, 3072, 6144, 12288
 */
uint32_t tps55285_ocp_delay_us(uint8_t code);

/**
 * @brief Output voltage slew rate of an SR code.
 * @param code 0 to 3; cut to 2 bits
 * @return microvolts per microsecond: 1250, 2500, 5000, 10000
 */
uint32_t tps55285_sr_uv_per_us(uint8_t code);

/**
 * @brief Switching frequency of an FSW code.  SLVSI72A Table 7-8 lists 11b
 *        twice; 10b is read as 1.6MHz from the order of section 6.3.7.
 * @param code 0 to 3; cut to 2 bits
 * @return hertz: 400000, 800000, 1600000, 2100000
 */
uint32_t tps55285_fsw_hz(uint8_t code);

/**
 * @brief Cable compensation rise: code x 0.1V at 5A, linear in current.
 * @param code    CDC, 0 to 7; cut to 3 bits
 * @param iout_ma output current in milliamperes
 * @return microvolts: code x 20 x @p iout_ma; UINT32_MAX when the result
 *         does not fit
 */
uint32_t tps55285_cdc_rise_uv(uint8_t code, uint32_t iout_ma);

#ifdef __cplusplus
}
#endif

#endif /* TPS55285_H */
