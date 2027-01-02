/**
 * @file
 * @brief The line formats of the telemetry wires, the clock divider, the
 *        stream the PIO (programmable input/output) program sends and the
 *        words it receives.
 *
 * The module carries characters and knows nothing of the frames in them.
 * The state machine runs BTL_CYCLES_PER_BIT cycles a bit.  A character's
 * value holds up to 9 data bits; the parity bit is made here and checked
 * here.
 *
 * The functions include nothing outside the C standard headers and hold no
 * global state.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef BTL_FORM_H
#define BTL_FORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief State machine cycles in one bit. */
#define BTL_CYCLES_PER_BIT 16u
/** @brief Smallest clock divider: the input synchroniser's 2 system clock
 *         cycles are then half a state machine cycle or less, and the bit
 *         time is 0.05% off at most. */
#define BTL_MIN_DIV 4u
/** @brief Instruction words of btline.pio. */
#define BTL_PROGRAM_WORDS 12u
/** @brief Characters one poll sends at most. */
#define BTL_TX_MAX 16u
/** @brief Characters one answer holds at most. */
#define BTL_RX_MAX 64u
/** @brief Words of the longest stream: the count and 13 bits a character
 *         behind one idle bit. */
#define BTL_TX_WORDS (1u + (BTL_TX_MAX * 13u + 1u + 31u) / 32u)

/** @brief The parity bit of a format. */
typedef enum {
    BTL_PARITY_NONE = 0, /**< no parity bit                                 */
    BTL_PARITY_EVEN,     /**< the ones of data and parity are even          */
    BTL_PARITY_ODD,      /**< the ones of data and parity are odd           */
} btl_parity_t;

/** @brief The formats. */
typedef enum {
    BTL_57600_8N1_INV = 0, /**< 57600 baud, rests low                       */
    BTL_19200_8N1,         /**< 19200 baud, rests high                      */
    BTL_125000_8N1,        /**< 125000 baud, rests high                     */
    BTL_9600_9O2,          /**< 9600 baud, 9 data bits, odd, rests high     */
    BTL_100000_8E2_INV,    /**< 100000 baud, even, rests low                */
    BTL_FORMS,             /**< how many there are                          */
} btl_form_id_t;

/** @brief One line format. */
typedef struct {
    uint32_t baud;    /**< bits a second                                    */
    uint8_t  data;    /**< data bits: 8 or 9                                */
    uint8_t  parity;  /**< a btl_parity_t                                   */
    uint8_t  stop;    /**< stop bits sent: 1 or 2; the first is checked     */
    bool     invert;  /**< the wire rests low                               */
} btl_form_t;

/** @brief The divider at one system clock. */
typedef struct {
    uint32_t div256;  /**< the divider times 256                            */
    uint32_t err_ppm; /**< the bit time's error, ppm, rounded up            */
} btl_clock_t;

/** @brief One received character. */
typedef struct {
    uint16_t value;   /**< the data bits                                    */
    bool     parity;  /**< the parity bit is wrong                          */
    bool     framing; /**< the stop bit is low                              */
} btl_char_t;

/**
 * @brief A line format.
 * @param id which one, below BTL_FORMS
 * @return the format; NULL past BTL_FORMS
 */
const btl_form_t *btl_form(unsigned id);

/**
 * @brief Bits of one character on the wire: start, data, parity and stop.
 * @param form the format
 * @return 10, 12 or 13
 */
unsigned btl_char_bits(const btl_form_t *form);

/**
 * @brief Time @p n characters take on the wire.
 * @param form the format
 * @param n    characters
 * @return the time in us, rounded up
 */
uint32_t btl_chars_us(const btl_form_t *form, unsigned n);

/**
 * @brief The divider of a format at a system clock: 162 + 195/256 at 150MHz
 *        for 57600 baud.
 * @param sys_hz the system clock, Hz
 * @param form   the format
 * @param out    takes the divider; left as it was on false
 * @return false for a NULL, a clock of 0 or a divider below BTL_MIN_DIV
 */
bool btl_clock(uint32_t sys_hz, const btl_form_t *form, btl_clock_t *out);

/**
 * @brief The words the program sends for some characters: the bit count less
 *        one, then one idle bit and the characters.
 * @param form  the format
 * @param chars the characters, each at most the format's data bits
 * @param n     1 to BTL_TX_MAX
 * @param words takes up to BTL_TX_WORDS words
 * @return words written; 0 for a NULL or a count out of range
 */
unsigned btl_stream(const btl_form_t *form, const uint16_t *chars, unsigned n,
                    uint32_t words[BTL_TX_WORDS]);

/**
 * @brief The operand of the program's `set x` for a format: the sampled data
 *        and parity bits less one.
 * @param form the format
 * @return 7 to 9
 */
unsigned btl_count(const btl_form_t *form);

/**
 * @brief The push threshold for a format: data, parity and stop bit.
 * @param form the format
 * @return 9 to 11
 */
unsigned btl_push_bits(const btl_form_t *form);

/**
 * @brief The character in a word of the receive FIFO.
 * @param form the format
 * @param word the word
 * @return the character
 */
btl_char_t btl_decode(const btl_form_t *form, uint32_t word);

#ifdef __cplusplus
}
#endif

#endif /* BTL_FORM_H */
