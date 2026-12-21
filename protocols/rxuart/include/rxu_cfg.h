/**
 * @file rxu_cfg.h
 * @brief The line formats a receiver bus uses and the clock divider that
 *        reads them: baud, character format, input inversion and idle pull.
 *
 * The module receives bytes from a receiver's signal wire and carries them,
 * with the time each arrived, to a host.  It knows the line (baud, 8N1 or
 * 8E2, inverted or not) and nothing of the frames on it: finding a frame in
 * the bytes is the host's decoder.  One bus is not a UART: RXU_BUS_PPM, the
 * PPM (pulse-position modulation) sum signal, is carried as edges, each as 2
 * bytes (rxu_edge.h).
 *
 * Receiver names (S.BUS, iBUS, SUMD, CRSF, SRXL2, EX Bus) are the names of
 * their owners and are used here only to say which line format a table row
 * is; the README's Trademarks section has the notice.
 *
 * The state machine runs RXU_CYCLES_PER_BIT cycles a bit.  rxu_clock()
 * computes the divider from the system clock.  The module includes nothing
 * outside the C standard headers and its own folder and holds no global
 * state.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RXU_CFG_H
#define RXU_CFG_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief State machine cycles in one bit. */
#define RXU_CYCLES_PER_BIT 16u
/**
 * @brief Smallest clock divider: the input synchroniser's 2 system clock
 *        cycles are then half a state machine cycle or less.
 */
#define RXU_MIN_DIV 4u
/** @brief Largest bit time error a clock may give, ppm: 0.05%. */
#define RXU_MAX_ERROR_PPM 500u
/** @brief Character times of silence that end a burst. */
#define RXU_GAP_CHARS 4u
/**
 * @brief The silence that ends a burst on an edge bus, us.
 *
 * Chosen: the longest interval between two edges inside a PPM frame is 2200us
 * (a channel slot of 2300us less a mark of 100us), and the sync slot is 2700us
 * or more, so a burst is one frame.
 */
#define RXU_EDGE_GAP_US 2400u

/** @brief The buses the line formats are held for. */
typedef enum {
    RXU_BUS_SBUS = 0,    /**< 100000 baud 8E2, inverted, idle low on the wire */
    RXU_BUS_IBUS,        /**< 115200 baud 8N1                                */
    RXU_BUS_SUMD,        /**< 115200 baud 8N1                                */
    RXU_BUS_CRSF,        /**< 416666 baud 8N1                                */
    RXU_BUS_SRXL2,       /**< 115200 baud 8N1, listening only                */
    RXU_BUS_EXBUS,       /**< 125000 baud 8N1                                */
    RXU_BUS_EXBUS_FAST,  /**< 250000 baud 8N1                                */
    RXU_BUS_PPM,         /**< PPM sum signal, carried as edges (rxu_edge.h)  */
    RXU_BUS_COUNT        /**< buses                                          */
} rxu_bus_t;

/** @brief One line format. */
typedef struct {
    uint32_t baud;     /**< bits a second; 0 on an edge bus                  */
    bool     even;     /**< 8E2: a parity bit and 2 stop bits; else 8N1      */
    bool     invert;   /**< the input is inverted before the state machine   */
    bool     pull_up;  /**< the idle pull is up; else down                   */
    uint8_t  char_bits; /**< bits of one character on the wire: 10 or 12; 0
                             on an edge bus                                   */
    bool     edge;     /**< the pin's edges are carried, not characters: the
                            state machine runs at the system clock and
                            baud, even and char_bits are not used            */
} rxu_cfg_t;

/** @brief The divider at one system clock. */
typedef struct {
    uint32_t sys_hz;  /**< the system clock, Hz                              */
    uint32_t baud;    /**< the line's baud                                   */
    uint32_t div256;  /**< the divider times 256                             */
    uint32_t err_ppm; /**< the bit time's error, ppm, rounded up             */
} rxu_clock_t;

/**
 * @brief The line format of a bus.
 * @param bus an rxu_bus_t
 * @return the format; NULL for a bus past RXU_BUS_COUNT
 */
const rxu_cfg_t *rxu_cfg_get(unsigned bus);

/**
 * @brief The time one character takes on the wire.
 * @param cfg the line format
 * @return the time in us, rounded up; 0 for NULL and for an edge bus
 */
uint32_t rxu_char_us(const rxu_cfg_t *cfg);

/**
 * @brief The silence that ends a burst: RXU_GAP_CHARS character times, or
 *        RXU_EDGE_GAP_US on an edge bus.
 * @param cfg the line format
 * @return the time in us; 0 for NULL
 */
uint32_t rxu_gap_us(const rxu_cfg_t *cfg);

/**
 * @brief The divider at a system clock: 93 + 192/256 at 150MHz for 100000
 *        baud.
 * @param sys_hz the system clock, Hz
 * @param baud   the line's baud, 1 to sys_hz / (RXU_CYCLES_PER_BIT *
 *               RXU_MIN_DIV)
 * @param out    takes the divider; left as it was on false
 * @return false for a NULL, a zero, a divider below RXU_MIN_DIV or a bit time
 *         more than RXU_MAX_ERROR_PPM off
 */
bool rxu_clock(uint32_t sys_hz, uint32_t baud, rxu_clock_t *out);

/**
 * @brief The bit time a divider gives.
 * @param clock the divider
 * @return the time in ns, rounded; 0 for NULL
 */
uint32_t rxu_bit_ns(const rxu_clock_t *clock);

#ifdef __cplusplus
}
#endif

#endif /* RXU_CFG_H */
