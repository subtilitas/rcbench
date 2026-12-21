/**
 * @file rxu_line.h
 * @brief The receiver line on one RP2350 pin: one PIO (programmable
 *        input/output) state machine (rxu_line.pio) that receives bytes, or
 *        on the edge bus the edges of the pin, and two chained DMA (direct
 *        memory access) channels that write each word, and the 1us timer
 *        after it, into two rings.
 *
 * The line receives and never drives: no program instruction sets the pin's
 * direction or level.  Reading the rings is rxu_ring_take(), and on the edge
 * bus (RXU_BUS_PPM, the PPM (pulse-position modulation) sum signal)
 * rxu_edge_take(); rxu_line_take() does either.
 *
 * Resources.  rxu_line_open() claims 1 state machine, 11 words of program
 * space (5 on the edge bus) in a PIO block that reaches the pin, and 2 DMA
 * channels;
 * rxu_line_close() gives all of them back.  No interrupt and no PIO
 * interrupt flag is used.  An open refused leaves nothing claimed and the pin
 * untouched.  The caller keeps the two rings of 8KiB (rxu_rings_t, 16,384B on
 * an 8KiB boundary); the line object is under 200B.
 *
 * Clock.  The divider comes from clock_get_hz(clk_sys) at the open, 16 state
 * machine cycles a bit (rxu_clock()).  The open is refused when the divider
 * is below 4 or the bit time more than 0.05% off.  The edge bus runs at
 * divider 1 and has no bit time.  The system clock must not change while the
 * line is open.
 *
 * Pad.  The line states:
 *
 * | State | Pad | Input buffer | State machine |
 * |---|---|---|---|
 * | rxu_line_open(), rxu_line_park(): a stop, link loss | input, pull-down | off | stopped |
 * | rxu_line_listen(), S.BUS | input, inverted, pull-down | on | running |
 * | rxu_line_listen(), the other buses, PPM included | input, pull-up | on | running |
 * | rxu_line_close() | input, pull-down, SIO function, not inverted | on | given back |
 * | a restart of the chip | the chip's reset state | | |
 *
 * The input buffer is off while parked since erratum RP2350-E9 holds an A2
 * chip's input pad at around 2.2V, leaking typically 120uA, against its
 * pull-down while the buffer is on.  The same erratum holds an open S.BUS pad
 * at around 2.2V with the buffer on, which the inversion reads as a low line:
 * the program sees a start bit, one framing error, and waits for the line to
 * go high.  An open pin is no stream of bytes.  The pull-up is not affected;
 * its leakage into an unpowered receiver is not measured.
 *
 * Received.  A character whose stop bit the state machine sampled before
 * rxu_line_quiesce() is received: it is in both rings after the call, or the
 * call returns false.  A character still being shifted in is not; the state
 * machine stops without pushing it.
 *
 * Stops.  rxu_line_park() stops the state machine and the channels, the
 * enable of each cleared before its abort so a chained trigger cannot start
 * it again (RP2350-E5).  The bytes still in the rings are not given back.
 *
 * Losses.  rxu_line_take() reports a loss when the state machine's receive
 * FIFO stalled (FDEBUG.RXSTALL: the channels did not keep up) or a channel
 * took a bus error since the last call; a ring that the line filled ahead of
 * the reader is counted in the reader.
 *
 * Time of a call: not measured.  None of them waits for the wire.
 *
 * Every function is called from one context.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RXU_LINE_H
#define RXU_LINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rxu_cfg.h"
#include "rxu_edge.h"
#include "rxu_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The longest wait for the FIFO and the channels to settle in a stop on
 *         the edge bus, us. */
#define RXU_LINE_EDGE_QUIESCE_US 20u

/** @brief Why an open is refused. */
typedef enum {
    RXU_LINE_OK = 0,
    RXU_LINE_ERR_ARG,   /**< no line object, a pin the chip does not have, or no rings on an 8KiB boundary */
    RXU_LINE_ERR_BUS,   /**< no such bus                                      */
    RXU_LINE_ERR_CLOCK, /**< the system clock gives no divider                */
    RXU_LINE_ERR_PIO,   /**< no state machine, or no program space            */
    RXU_LINE_ERR_DMA,   /**< fewer than 2 free DMA channels                   */
} rxu_line_err_t;

/** @brief The two rings the channels write: words first, stamps after, the
 *         whole on an 8KiB boundary so the channels' address wrap holds. */
typedef struct {
    uint32_t words[RXU_RING_ENTRIES];  /**< a word a character          */
    uint32_t stamps[RXU_RING_ENTRIES]; /**< the 1us timer at that word  */
} rxu_rings_t __attribute__((aligned(8192)));

/**
 * @brief One line.
 *
 * The caller keeps the object; the fields are the driver's.  @c clock,
 * @c overruns and @c dma_errors may be read for a report.
 */
typedef struct {
    rxu_rings_t *rings;         /**< the rings, given at the open            */
    rxu_ring_t  ring;           /**< the reader                              */
    rxu_edge_t  edge;           /**< the edge reader, on the edge bus        */
    rxu_clock_t clock;          /**< the divider                             */
    rxu_cfg_t   cfg;            /**< the bus's line format                   */
    void    *pio;               /**< the PIO block                           */
    uint32_t sm;                /**< the state machine                       */
    uint32_t offset;            /**< where the program loaded                */
    uint8_t  entry;             /**< the program's first instruction, from
                                     @c offset                               */
    uint32_t overruns;          /**< times the receive FIFO stalled          */
    uint32_t dma_errors;        /**< times a channel took a bus error        */
    int8_t   dma_w;             /**< the channel of the words                */
    int8_t   dma_s;             /**< the channel of the stamps               */
    uint8_t  pin;               /**< the GPIO                                */
    uint8_t  open;              /**< 1 from open to close                    */
    uint8_t  listening;         /**< 1 from rxu_line_listen() to a park      */
} rxu_line_t;

/**
 * @brief Mark @p line closed.  Call once, before the first open.
 * @param line the line
 */
void rxu_line_init(rxu_line_t *line);

/**
 * @brief Claim the resources and park the pad.
 * @param line  the line
 * @param rings the rings, on an 8KiB boundary; they stay the line's until the
 *              close
 * @param pin   the GPIO
 * @param bus   an rxu_bus_t
 * @return RXU_LINE_OK, or why not, with nothing claimed
 */
rxu_line_err_t rxu_line_open(rxu_line_t *line, rxu_rings_t *rings,
                             unsigned pin, unsigned bus);

/**
 * @brief Give back the resources; the pad is an input with its pull-down.
 * @param line the line; a closed or NULL one is ignored
 */
void rxu_line_close(rxu_line_t *line);

/**
 * @brief Whether the line is open.
 * @param line the line, may be NULL
 * @return true from a good open to the close
 */
bool rxu_line_is_open(const rxu_line_t *line);

/**
 * @brief Whether the line receives.
 * @param line the line, may be NULL
 * @return true from rxu_line_listen() to the next park
 */
bool rxu_line_is_listening(const rxu_line_t *line);

/**
 * @brief Receive: the rings empty, the pad pulled and inverted as the bus
 *        asks, the state machine and the channels running.
 * @param line the line
 */
void rxu_line_listen(rxu_line_t *line);

/**
 * @brief The ordered stop that keeps what was received: (1) the state machine
 *        is disabled, so no new character starts; (2) wait until its receive
 *        FIFO is empty and the word channel and the stamp channel stand on
 *        the same ring entry, seen twice in a row 1us apart, for at most
 *        2 character times (240us on S.BUS, 100000 baud 8E2; 174us at the
 *        slowest 8N1 bus, 115200 baud; RXU_LINE_EDGE_QUIESCE_US on the edge
 *        bus); (3) both channels are aborted.  The
 *        rings and the line stay readable by rxu_line_take() until
 *        rxu_line_park().  The bytes in the rings stay; the pad is
 *        unchanged.
 * @param line the line; one that does not listen is ignored
 * @return true when everything the state machine pushed is in the rings;
 *         false when the time ran out with a word in the FIFO or a word
 *         written without its stamp: that entry is lost, and the caller
 *         counts it
 */
bool rxu_line_quiesce(rxu_line_t *line);

/**
 * @brief Stop receiving at once and park the pad.
 * @param line the line
 */
void rxu_line_park(rxu_line_t *line);

/**
 * @brief The bytes the line received since the last call.
 *
 * On the edge bus the bytes are edges, 2 bytes each (rxu_edge.h); the first
 * edge after rxu_line_listen() is the level of the pin at the start.
 *
 * @param line the line
 * @param out  takes them
 * @param max  room in @p out
 * @param lost set to true when bytes were lost in the state machine's FIFO or
 *             when a read finds the ring lapped and returns no byte (a lap a
 *             read returns bytes after is marked on the first byte instead) or
 *             a channel failed since the last call; may be NULL
 * @return bytes written to @p out; 0 while not listening
 */
size_t rxu_line_take(rxu_line_t *line, rxu_ev_t *out, size_t max, bool *lost);

/**
 * @brief The 1us timer the stamps come from.
 * @return its low 32 bits
 */
uint32_t rxu_line_now_us(void);

#ifdef __cplusplus
}
#endif

#endif /* RXU_LINE_H */
