/**
 * @file
 * @brief The telemetry line on one RP2350 pin: one PIO (programmable
 *        input/output) state machine (btline.pio) and two DMA (direct memory
 *        access) channels.
 *
 * Resources.  btl_line_open() claims 1 state machine, BTL_PROGRAM_WORDS
 * words of program space in a PIO block that reaches the pin, and 2 DMA
 * channels; btl_line_close() gives them back.  No interrupt is used.  An open
 * refused leaves nothing claimed and the pin as it was.
 *
 * | State | Pad | Input buffer |
 * |---|---|---|
 * | open, btl_line_park() | input, pull-down | off |
 * | btl_line_send(), the bits | driven, both levels | on |
 * | btl_line_send(), after them, and btl_line_listen() | input, pulled to the idle level | on |
 * | btl_line_close() | input, pull-down, SIO function | on |
 *
 * The pull of a wire that rests low is the pull-down, which erratum
 * RP2350-E9 lets an A2 chip lose: a pin nobody drives can rest at about
 * 2.2V.  The pad leaves the poll driven low, and the sensor holds its own
 * wire.  An open wire then reads busy, and no character arrives.
 *
 * Drive.  2mA and slow slew while open; the close puts both back.
 *
 * No call waits for the wire.  Every function is called from one context.
 * The system clock must not change while the line is open.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef BTL_LINE_H
#define BTL_LINE_H

#include <stdbool.h>
#include <stdint.h>

#include "btl_form.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Why an open is refused. */
typedef enum {
    BTL_LINE_OK = 0,
    BTL_LINE_ERR_ARG,   /**< no line, no such pin or no such format         */
    BTL_LINE_ERR_CLOCK, /**< the system clock gives no divider              */
    BTL_LINE_ERR_PIO,   /**< no state machine, or no program space          */
    BTL_LINE_ERR_DMA,   /**< fewer than 2 free DMA channels                 */
} btl_line_err_t;

/** @brief One line.  The caller keeps the object; the fields are the
 *         driver's. */
typedef struct {
    void    *pio;        /**< the PIO block                                 */
    const btl_form_t *form; /**< the format                                 */
    uint32_t sm;         /**< the state machine                             */
    uint32_t offset;     /**< where the program loaded                      */
    uint32_t err_ppm;    /**< the bit time's error, ppm                     */
    int8_t   dma_tx;     /**< the channel of the stream                     */
    int8_t   dma_rx;     /**< the channel of the answer                     */
    uint8_t  pin;        /**< the GPIO                                      */
    uint8_t  taken;      /**< characters handed out since the last start    */
    uint8_t  was_drive;  /**< the drive strength before the open            */
    uint8_t  was_slew;   /**< the slew rate before the open                 */
    bool     open;       /**< from open to close                            */
    bool     running;    /**< sending or receiving                          */
    uint32_t tx[BTL_TX_WORDS]; /**< the stream                              */
    uint32_t rx[BTL_RX_MAX];   /**< the answer, a word a character          */
} btl_line_t;

/**
 * @brief Mark a line closed.  Called once, before the first open.
 * @param line the line
 */
void btl_line_init(btl_line_t *line);

/**
 * @brief Claim the resources and take the pin, parked.
 *
 * The caller has stopped every other use of the pin.  An open line is closed
 * first.
 *
 * @param line the line
 * @param pin  GPIO number
 * @param form the baud rate, polarity and parity to open it with
 * @return BTL_LINE_OK, or why it was refused
 */
btl_line_err_t btl_line_open(btl_line_t *line, unsigned pin, unsigned form);

/**
 * @brief End what runs, give back the resources and leave the pad an input
 *        with its pull-down.  Safe on a closed line.
 * @param line the line
 */
void btl_line_close(btl_line_t *line);

/**
 * @brief Send characters and receive what follows, up to BTL_RX_MAX
 *        characters.  Whatever ran before ends, and its characters are gone.
 * @param line  the line
 * @param chars the characters
 * @param n     1 to BTL_TX_MAX
 * @return false on a closed line or a count out of range; nothing changes
 */
bool btl_line_send(btl_line_t *line, const uint16_t *chars, unsigned n);

/**
 * @brief Receive without sending, up to BTL_RX_MAX characters.
 * @param line the line
 * @return false on a closed line
 */
bool btl_line_listen(btl_line_t *line);

/**
 * @brief The characters received since the last call.
 * @param line the line
 * @param out  takes them
 * @param max  room in @p out
 * @param lost set when the line has received BTL_RX_MAX characters or found
 *             its receive FIFO full; never cleared here
 * @return characters written
 */
unsigned btl_line_take(btl_line_t *line, btl_char_t *out, unsigned max,
                       bool *lost);

/**
 * @brief Stop at once: the pad an input in this call, before anything else.
 * @param line the line
 */
void btl_line_park(btl_line_t *line);

/**
 * @brief Whether a line is open.
 * @param line the line, may be NULL
 * @return true from an open to its close
 */
bool btl_line_is_open(const btl_line_t *line);

#ifdef __cplusplus
}
#endif

#endif /* BTL_LINE_H */
