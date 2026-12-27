/**
 * @file
 * @brief The RX_FRAME and RX_FRAW pages (0x4E, 0x4F, since 4.59): the newest
 *        frame of a receiver line the IOmcu decodes, its bytes and the
 *        decoder's counters (docs/LinkRx.md, "Decoded frames").
 *
 * The page takes frames from the line's one decoder (rx_frames.h) while
 * RX_CTL holds the line with LINK_RX_BUS_FRAMES.
 *
 * A read of RX_FRAME that starts at register 0 latches the newest frame, its
 * bytes, its flags, its ages and the counters.  Every other register of both
 * pages reads from that latch until the next such read, so the channels, the
 * counters and the bytes of a frame agree over several reads.
 *
 * | Event | The pages |
 * |---|---|
 * | OPEN, REFORMAT with the bit | nothing decoded; the latch reads as after CLOSE until the next read from register 0, which reads BUS the bus and the counters 0 |
 * | OPEN, REFORMAT without it, CLOSE | BUS 0xFF, both ages 65535, the rest 0 |
 * | STOP, ABORT, a lost link, a stop edge | ON clears; the last frame and the counters stay |
 *
 * Pure logic; it runs in the main loop of core 0 only, as the page reads do.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_FRAME_PAGE_H
#define RCBENCH_RX_FRAME_PAGE_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_rx.h"
#include "rx_frames.h"
#include "rx_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The two pages.  Not to be moved after rx_frame_page_init(). */
typedef struct {
    rx_frames_t *f;           /**< the line's decoder                        */
    uint16_t us[LINK_RF_CHANNELS]; /**< the newest frame's channels, us      */
    uint16_t latch[LINK_RF_COUNT + LINK_RFW_COUNT]; /**< RX_FRAME, then
                                   RX_FRAW, as last latched                  */
    uint32_t frame_ms;        /**< when the newest frame came                */
    uint32_t link_ms;         /**< when the newest link report came          */
    uint32_t link_seq;        /**< that report's number; 0 none              */
    rxbus_link_t link;        /**< that report                               */
    uint16_t session;         /**< rx_port_t::session as last seen           */
    uint8_t  bus;             /**< the bus decoded; 0xFF in no such mode     */
    uint8_t  nch;             /**< channels the newest frame carries         */
    uint8_t  flags;           /**< LINK_RF_F_* as they stand                 */
} rx_frame_page_t;

/**
 * @brief Nothing decoded; the page becomes the decoder's taker
 *        RX_FRAMES_PAGE.
 * @param g The pages.
 * @param f The line's decoder, already initialized; kept.
 */
void rx_frame_page_init(rx_frame_page_t *g, rx_frames_t *f);

/**
 * @brief The line as it stands, after every write of RX_CTL and in every pass
 *        after rx_port_step(): the decoder follows a new session
 *        (rx_frames_line()), the pages start afresh with it, and a link
 *        report the pass brought gets its time.
 * @param g      The pages.
 * @param port   The receiver line.
 * @param now_ms The clock, ms.
 */
void rx_frame_page_line(rx_frame_page_t *g, const rx_port_t *port,
                        uint32_t now_ms);

/**
 * @brief A read of RX_FRAME; one from register 0 latches first.
 * @param g      The pages.
 * @param off    The first register.
 * @param n      Registers.
 * @param out    Takes them; left alone for a window past LINK_RF_COUNT.
 * @param now_ms The clock, ms.
 */
void rx_frame_page_read(rx_frame_page_t *g, uint8_t off, uint8_t n,
                        uint16_t *out, uint32_t now_ms);

/**
 * @brief A read of RX_FRAW: the latched frame's bytes 0 to 63.
 * @param g   The pages.
 * @param off The first register.
 * @param n   Registers.
 * @param out Takes them; left alone for a window past LINK_RFW_COUNT.
 */
void rx_frame_page_raw_read(const rx_frame_page_t *g, uint8_t off, uint8_t n,
                            uint16_t *out);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_FRAME_PAGE_H */
