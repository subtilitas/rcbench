/**
 * @file
 * @brief The panel's end of RX_FRAME and RX_FRAW (docs/LinkRx.md, "Decoded
 *        frames"): when each page is read, how much of it, and what the
 *        registers say.
 *
 * Pure: it makes no exchange.  rx_link.c asks rx_frame_link_due(), reads the
 * registers rx_frame_link_regs() names, hands them to rx_frame_link_take(),
 * and asks rx_frame_link_raw_regs() whether the bytes follow.
 *
 * The IOmcu decodes every frame; the panel fetches the newest one at most
 * every RX_FRAME_POLL_MS and its bytes at most every RX_FRAME_RAW_MS.  The
 * bytes are read right after a read of RX_FRAME, so they are the bytes of the
 * frame that read latched.  The frames between two polls are counted by the
 * IOmcu's FRAMES and are no loss.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_FRAME_LINK_H
#define RCBENCH_RX_FRAME_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages.h"
#include "rxbus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief RX_FRAME is read at most this often, ms. */
#define RX_FRAME_POLL_MS 15u
/** @brief RX_FRAW is read at most this often, ms. */
#define RX_FRAME_RAW_MS 100u

/** @brief What the pages said since the line opened. */
typedef struct {
    bool     polled;        /**< poll_ms means something                     */
    bool     raw_polled;    /**< raw_ms means something                      */
    bool     have;          /**< a frame came                                */
    bool     link_have;     /**< a link report came                          */
    bool     rejoin;        /**< the link was lost and the line may run on:
                                 the first read counts 1 frame at most       */
    bool     tail;          /**< the last read of RX_FRAME held RAW_TAIL     */
    uint8_t  len;           /**< bytes of the frame last latched             */
    uint8_t  raw_len;       /**< bytes held in raw                           */
    uint8_t  raw[RXBUS_RAW_MAX]; /**< the bytes last read                    */
    uint16_t raw_tail[4];   /**< RAW_TAIL as last read                       */
    uint32_t poll_ms;       /**< when RX_FRAME was last read                 */
    uint32_t raw_ms;        /**< when RX_FRAW was last read                  */
    uint32_t frame_ms;      /**< when the newest frame came                  */
    uint32_t link_ms;       /**< when the link report came                   */
    rxbus_frame_t frame;    /**< the newest frame                            */
    rxbus_link_t  link;     /**< the link report                             */
    rxbus_stats_t stats;    /**< the IOmcu's decoder's counters              */
} rx_frame_link_t;

/**
 * @brief Forgets the session: nothing read, the counters 0.
 * @param f The module.
 */
void rx_frame_link_reset(rx_frame_link_t *f);

/**
 * @brief Forgets the session after a lost link.  The IOmcu may have kept the
 *        line running, and its count then holds the frames of the whole
 *        session: the next read tells that a frame came, not how many.
 * @param f The module.
 */
void rx_frame_link_lost(rx_frame_link_t *f);

/**
 * @brief Whether RX_FRAME is due.
 * @param f      The module.
 * @param now_ms The time, ms.
 * @return true at once after a reset, then every RX_FRAME_POLL_MS.
 */
bool rx_frame_link_due(const rx_frame_link_t *f, uint32_t now_ms);

/**
 * @brief Starts a read of RX_FRAME.
 * @param f      The module.
 * @param now_ms The time, ms.
 * @return The registers to read from register 0: 28, or all 32 while the
 *         frames are longer than RX_FRAW's 64 bytes.
 */
uint8_t rx_frame_link_regs(rx_frame_link_t *f, uint32_t now_ms);

/**
 * @brief Takes the registers of RX_FRAME.
 * @param f      The module.
 * @param regs   The registers.
 * @param n      How many were read, as rx_frame_link_regs() said.
 * @param bus    The bus asked, an rxbus_id_t: a page that decodes another
 *               one is left.
 * @param now_ms The time, ms.
 * @return The frames decoded since the last read, 0 for a page that is left,
 *         and at most 1 at the first read after rx_frame_link_lost().
 */
uint32_t rx_frame_link_take(rx_frame_link_t *f, const uint16_t *regs,
                            unsigned n, uint8_t bus, uint32_t now_ms);

/**
 * @brief Whether RX_FRAW follows the read just taken, and how much of it.
 * @param f      The module.
 * @param now_ms The time, ms.
 * @return Registers to read from register 0, 1 to 32; 0 while no frame came,
 *         while RX_FRAME_RAW_MS has not passed, and for a frame of over 64
 *         bytes whose last bytes the read did not hold.
 */
uint8_t rx_frame_link_raw_regs(rx_frame_link_t *f, uint32_t now_ms);

/**
 * @brief Takes the registers of RX_FRAW.
 * @param f    The module.
 * @param regs The registers, as many as rx_frame_link_raw_regs() said.
 */
void rx_frame_link_raw_take(rx_frame_link_t *f, const uint16_t *regs);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_FRAME_LINK_H */
