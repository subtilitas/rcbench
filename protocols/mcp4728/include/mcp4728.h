/**
 * @file mcp4728.h
 * @brief Microchip MCP4728 4-channel 12-bit DAC (digital-to-analog
 *        converter) on I2C (Inter-Integrated Circuit): command bytes,
 *        read-back parsing, code conversion, and the record format of
 *        the RP2350 PIO (programmable input/output) bus driver.
 *
 * Facts from data sheet DS22187E:
 * - 7-bit address 1100 A2 A1 A0; factory A2:A0 = 000, so 60h (Table 4-2).
 * - Multi-Write (C2:C0 = 010, W1:W0 = 00) writes DAC input registers, one
 *   channel per 3 bytes, EEPROM untouched (5.6.2, Figure 5-8):
 *   `0100 0 DAC1 DAC0 UDAC`, `VREF PD1 PD0 Gx D11..D8`, `D7..D0`.  VREF 0
 *   selects VDD as the reference, 1 the internal 2.048V; Gx 0 is gain 1;
 *   PD 00 is normal operation.  With UDAC 0 or LDAC low the output
 *   follows at the acknowledge of the channel's last byte.
 * - A read returns 24 bytes, per channel A to D the input register and
 *   then the EEPROM, 3 bytes each: `RDY/BSY POR DAC1 DAC0 0 A2 A1 A0`,
 *   `VREF PD1 PD0 Gx D11..D8`, `D7..D0` (Figure 5-15).  RDY/BSY 0 means
 *   an EEPROM write is under way; POR 1 means powered.
 * - Accuracy at gain 1: offset 5mV typical, 20mV maximum at code 000h;
 *   gain error +-1.25% of full scale maximum; INL +-2 LSB typical,
 *   +-13 LSB maximum (Electrical Characteristics, p.4).
 * - The factory EEPROM holds code 0, internal reference, PD normal, so
 *   every output starts at 0V.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef MCP4728_H
#define MCP4728_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 7-bit address with A2:A0 = 000. */
#define MCP4728_ADDR 0x60u
/** @brief Channels. */
#define MCP4728_CHANNELS 4u
/** @brief Codes of the 12-bit DAC. */
#define MCP4728_CODES 4096u
/** @brief Highest code. */
#define MCP4728_CODE_MAX 4095u
/** @brief Bytes of a Multi-Write of one channel. */
#define MCP4728_MULTI_BYTES 3u
/** @brief Bytes of a Multi-Write of all four channels. */
#define MCP4728_MULTI_ALL_BYTES 12u
/** @brief Bytes of a full read. */
#define MCP4728_READ_BYTES 24u

/** @brief One channel's settings. */
typedef struct {
    uint16_t code;  /**< 0 to 4095 */
    bool vref_int;  /**< true: internal 2.048V; false: VDD */
    bool gain2;     /**< true: gain 2 (internal reference only) */
    uint8_t pd;     /**< power-down bits PD1:PD0, 0 = normal */
} mcp4728_ch_t;

/** @brief One channel as read back. */
typedef struct {
    mcp4728_ch_t reg;    /**< input register */
    mcp4728_ch_t eeprom; /**< EEPROM */
    bool ready;          /**< RDY/BSY of the input register block */
    bool por;            /**< POR of the input register block */
} mcp4728_read_ch_t;

/**
 * @brief Multi-Write bytes of one channel.
 * @param out 3 bytes
 * @param ch  channel, 0 (A) to 3 (D); taken modulo 4
 * @param c   settings; code above 4095 counts as 4095, pd taken modulo 4
 */
void mcp4728_pack_multi(uint8_t out[MCP4728_MULTI_BYTES], unsigned ch,
                        const mcp4728_ch_t *c);

/**
 * @brief Multi-Write bytes of all four channels with VDD as reference,
 *        gain 1, normal operation.
 * @param out   12 bytes
 * @param codes A to D; above 4095 counts as 4095
 */
void mcp4728_pack_all_vdd(uint8_t out[MCP4728_MULTI_ALL_BYTES],
                          const uint16_t codes[MCP4728_CHANNELS]);

/**
 * @brief Parse a full read.
 * @param in  24 bytes
 * @param out 4 channels
 * @return false when a block's channel bits or its fixed 0 bit do not
 *         match the A, A, B, B, C, C, D, D order
 */
bool mcp4728_parse_read(const uint8_t in[MCP4728_READ_BYTES],
                        mcp4728_read_ch_t out[MCP4728_CHANNELS]);

/**
 * @brief Whether a read-back input register holds exactly @p code with
 *        VDD as reference, gain 1 and normal operation.
 * @param r    read-back channel
 * @param code expected code
 * @return true on a match
 */
bool mcp4728_reg_is_vdd(const mcp4728_read_ch_t *r, uint16_t code);

/**
 * @brief Code for an output voltage, rounded, clamped to 0 to 4095.
 * @param uv     output, uV (negative counts as 0)
 * @param vref_uv reference (VDD), uV; 0 gives code 0
 * @return the code
 */
uint16_t mcp4728_code_of_uv(int64_t uv, uint32_t vref_uv);

/**
 * @brief Nominal output of a code with VDD as reference, gain 1.
 * @param code    0 to 4095
 * @param vref_uv reference, uV
 * @return code x vref / 4096, uV, rounded
 */
uint32_t mcp4728_uv_of_code(uint16_t code, uint32_t vref_uv);

/**
 * @name PIO bus record format (rp2350/mcp4728_i2c.pio)
 *
 * One TX word per bus step, MSB first: bit 31 START (or repeated START)
 * before the byte; bit 30 STOP only (no byte); bits 29:22 the byte; bit
 * 21 the acknowledge bit the controller sends (1 releases SDA, so the
 * target acknowledges a written byte; 0 acknowledges a read byte).  Each
 * byte record returns one RX word: bits 8:1 the byte on SDA, bit 0 the
 * acknowledge bit (0 = ACK).
 * @{
 */

/**
 * @brief TX word of a byte record.
 * @param start  START before the byte
 * @param byte   byte to clock (FFh to read)
 * @param ack_out acknowledge bit to send: true releases SDA
 * @return the word
 */
uint32_t mcp4728_pio_byte(bool start, uint8_t byte, bool ack_out);

/**
 * @brief TX word of a STOP record.
 * @return the word
 */
uint32_t mcp4728_pio_stop(void);

/**
 * @brief Byte of an RX word.
 * @param rx RX word
 * @return bits 8:1
 */
uint8_t mcp4728_pio_rx_byte(uint32_t rx);

/**
 * @brief Whether an RX word carries an ACK.
 * @param rx RX word
 * @return true when bit 0 is 0
 */
bool mcp4728_pio_rx_acked(uint32_t rx);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* MCP4728_H */
