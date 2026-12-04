/**
 * @file rpbb_ads.h
 * @brief Frame codec of the ADS131M08 precision ADC (analog-to-digital
 *        converter) on the rpbb board: command words, frame packing, the
 *        output CRC (cyclic redundancy check) and the channel data.
 *
 * Facts from the TI data sheet SBAS950B:
 * - SPI (serial peripheral interface) mode 1: CPOL 0, CPHA 1.
 * - One frame is 10 words of 24 bits (the reset word length, MODE
 *   WLENGTH 01b): on DIN the command word, then data words of a WREG,
 *   then zero words; on DOUT the response to the previous frame's
 *   command, the 8 channel words and the CRC word.  Commands, responses,
 *   registers and the CRC carry 16 bits, MSB (most significant bit)
 *   aligned with 8 zero bits after them (8.5.1.8).
 * - Channel data are 24-bit two's complement; 1 LSB = 2.4V / 2^24 at
 *   gain 1, so 7FFFFFh is +1.2V - 1 LSB and 800000h is -1.2V (Eq. 10).
 * - The output CRC is always present.  CCITT polynomial
 *   x^16 + x^12 + x^5 + 1, seed FFFFh (8.3.12), over every byte of the
 *   frame before the CRC word, padding bits included.
 * - RESET is 0011h; the device answers FF28h in the next frame when the
 *   reset took place, 0011h when the frame was cut short (8.5.1.10.2).
 *   The command acts only at the end of a full 10-word frame; the host
 *   then waits tREGACQ, 5us, before the next frame.
 * - NULL (0000h) answers the STATUS register.  RREG is
 *   101a aaaa annn nnnn, WREG 011a aaaa annn nnnn, n = count - 1; a WREG
 *   is answered 010a aaaa ammm mmmm (Table 8-11).
 *
 * On the board the SYNC/RESET pin is held high (10kOhm), so RESET over
 * SPI is the only reset; CLKIN is 8.000MHz from the RP2354B, so the
 * crystal oscillator is switched off (CLOCK XTAL_DIS); everything else
 * stays at its reset value: 8 channels, OSR (oversampling ratio) 1024,
 * high-resolution mode, gain 1, 3.906kSPS.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_ADS_H
#define RPBB_ADS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Channels of the ADS131M08. */
#define RPBB_ADS_CHANNELS 8u
/** @brief Bytes per word at the reset word length (24 bits). */
#define RPBB_ADS_WORD_BYTES 3u
/** @brief Words per frame: response, 8 channels, CRC. */
#define RPBB_ADS_FRAME_WORDS 10u
/** @brief Bytes per frame. */
#define RPBB_ADS_FRAME_BYTES 30u

/** @brief NULL command: no operation, answers STATUS. */
#define RPBB_ADS_CMD_NULL 0x0000u
/** @brief RESET command. */
#define RPBB_ADS_CMD_RESET 0x0011u
/** @brief Answer to a RESET that took place (8 channels). */
#define RPBB_ADS_RESET_ACK 0xFF28u
/** @brief CRC seed. */
#define RPBB_ADS_CRC_SEED 0xFFFFu
/** @brief Longest wait after a RESET frame before the next frame, us. */
#define RPBB_ADS_REGACQ_US 5u

/** @brief Register addresses (Table 8-12). */
#define RPBB_ADS_REG_ID 0x00u     /**< 28xxh */
#define RPBB_ADS_REG_STATUS 0x01u /**< reset 0500h */
#define RPBB_ADS_REG_MODE 0x02u   /**< reset 0510h */
#define RPBB_ADS_REG_CLOCK 0x03u  /**< reset FF0Eh */

/** @brief ID register: bits 15:8 read 28h on the 8-channel part. */
#define RPBB_ADS_ID_MASK 0xFF00u
/** @brief ID register value of bits 15:8. */
#define RPBB_ADS_ID_M08 0x2800u

/** @brief CLOCK register at reset: 8 channels, OSR 1024, high resolution. */
#define RPBB_ADS_CLOCK_RESET 0xFF0Eu
/** @brief CLOCK bit 7: crystal oscillator off. */
#define RPBB_ADS_CLOCK_XTAL_DIS 0x0080u
/** @brief CLOCK value the firmware writes: reset value, crystal off. */
#define RPBB_ADS_CLOCK_RPBB (RPBB_ADS_CLOCK_RESET | RPBB_ADS_CLOCK_XTAL_DIS)

/** @brief STATUS bits (Table 8-15). */
#define RPBB_ADS_ST_LOCK 0x8000u     /**< interface locked */
#define RPBB_ADS_ST_F_RESYNC 0x4000u /**< ADC resynchronised */
#define RPBB_ADS_ST_REG_MAP 0x2000u  /**< register map CRC changed */
#define RPBB_ADS_ST_CRC_ERR 0x1000u  /**< input CRC error */
#define RPBB_ADS_ST_RESET 0x0400u    /**< a reset took place */
#define RPBB_ADS_ST_WLENGTH 0x0300u  /**< word length field */
#define RPBB_ADS_ST_WL24 0x0100u     /**< word length 24 bits */
#define RPBB_ADS_ST_DRDY 0x00FFu     /**< new data per channel */

/** @brief One received frame. */
typedef struct {
    uint16_t response;                /**< answer to the previous command */
    int32_t ch[RPBB_ADS_CHANNELS];    /**< channel codes, sign-extended */
    uint16_t crc;                     /**< CRC word as received */
    bool crc_ok;                      /**< crc matches the frame */
} rpbb_ads_frame_t;

/**
 * @brief CRC-16 CCITT, MSB first, no reflection, no final XOR.
 * @param p    bytes
 * @param n    byte count
 * @param seed start value; RPBB_ADS_CRC_SEED for a frame
 * @return the CRC
 */
uint16_t rpbb_ads_crc(const uint8_t *p, size_t n, uint16_t seed);

/**
 * @brief RREG command word.
 * @param addr  first register, 0 to 3Fh
 * @param count registers, 1 to 128
 * @return 101a aaaa annn nnnn; 0 (NULL) for an address or count out of range
 */
uint16_t rpbb_ads_rreg(uint8_t addr, uint8_t count);

/**
 * @brief WREG command word.
 * @param addr  first register, 0 to 3Fh
 * @param count registers, 1 to 128
 * @return 011a aaaa annn nnnn; 0 (NULL) for an address or count out of range
 */
uint16_t rpbb_ads_wreg(uint8_t addr, uint8_t count);

/**
 * @brief Expected answer to a one-register WREG at @p addr.
 * @param addr register
 * @return 010a aaaa a000 0000
 */
uint16_t rpbb_ads_wreg_ack(uint8_t addr);

/**
 * @brief A full frame carrying @p cmd and zero words after it.
 * @param out RPBB_ADS_FRAME_BYTES bytes
 * @param cmd command word
 */
void rpbb_ads_frame_cmd(uint8_t out[RPBB_ADS_FRAME_BYTES], uint16_t cmd);

/**
 * @brief A full frame writing one register: WREG, the value, zero words.
 * @param out  RPBB_ADS_FRAME_BYTES bytes
 * @param addr register
 * @param val  value
 */
void rpbb_ads_frame_wreg1(uint8_t out[RPBB_ADS_FRAME_BYTES], uint8_t addr,
                          uint16_t val);

/**
 * @brief Split a received frame into response, channels and CRC.
 * @param in  RPBB_ADS_FRAME_BYTES bytes as clocked in on DOUT
 * @param f   result
 * @return f->crc_ok
 */
bool rpbb_ads_parse(const uint8_t in[RPBB_ADS_FRAME_BYTES],
                    rpbb_ads_frame_t *f);

/**
 * @brief A channel code in microvolts at the ADC input, gain 1, rounded.
 * @param code 24-bit code, sign-extended
 * @return code x 1.2V / 2^23, uV
 */
int32_t rpbb_ads_uv(int32_t code);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_ADS_H */
