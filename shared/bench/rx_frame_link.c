/**
 * @file
 * @brief The panel's end of RX_FRAME and RX_FRAW.  See rx_frame_link.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_frame_link.h"

#include <string.h>

#include "link_pages_rx.h"

_Static_assert(RXBUS_CH_MAX == LINK_RF_CHANNELS, "a frame's channels");
_Static_assert(RXBUS_RAW_MAX == LINK_RF_RAW_BYTES, "a frame's bytes");
_Static_assert(LINK_RF_COUNT - LINK_RF_RAW_TAIL
                   == sizeof(((rx_frame_link_t *)0)->raw_tail) / sizeof(uint16_t),
               "RAW_TAIL");

void rx_frame_link_reset(rx_frame_link_t *f)
{
    memset(f, 0, sizeof(*f));
}

void rx_frame_link_lost(rx_frame_link_t *f)
{
    rx_frame_link_reset(f);
    f->rejoin = true;
}

bool rx_frame_link_due(const rx_frame_link_t *f, uint32_t now_ms)
{
    return !f->polled || (uint32_t)(now_ms - f->poll_ms) >= RX_FRAME_POLL_MS;
}

uint8_t rx_frame_link_regs(rx_frame_link_t *f, uint32_t now_ms)
{
    f->polled = true;
    f->poll_ms = now_ms;
    return (uint8_t)(f->len > LINK_RFW_BYTES ? LINK_RF_COUNT : LINK_RF_RAW_TAIL);
}

uint32_t rx_frame_link_take(rx_frame_link_t *f, const uint16_t *regs,
                            unsigned n, uint8_t bus, uint32_t now_ms)
{
    const uint32_t frames = (uint32_t)regs[LINK_RF_FRAMES_LO]
                            | ((uint32_t)regs[LINK_RF_FRAMES_HI] << 16);
    const uint16_t flags = regs[LINK_RF_FLAGS];
    const uint8_t nch = (uint8_t)(regs[LINK_RF_BUS_NCH] >> 8);
    uint32_t fresh;

    if ((uint8_t)regs[LINK_RF_BUS_NCH] != bus) {
        return 0u;
    }
    fresh = frames - f->stats.frames;
    if (fresh > 0x7FFFFFFFu) {
        /* The count went back: a new session whose command was answered into
         * a lost reply. */
        fresh = frames;
    }
    if (f->rejoin) {
        f->rejoin = false;
        fresh = fresh != 0u ? 1u : 0u;
    }
    f->stats.frames = frames;
    f->stats.resyncs = regs[LINK_RF_RESYNC];
    f->stats.bad_tail = regs[LINK_RF_BAD];
    f->have = (flags & LINK_RF_F_HAVE) != 0u;
    f->len = (uint8_t)regs[LINK_RF_RAW_LEN];
    f->frame_ms = now_ms - regs[LINK_RF_AGE_MS];
    f->frame.n = nch < RXBUS_CH_MAX ? nch : (uint8_t)RXBUS_CH_MAX;
    f->frame.n_sent = nch;
    f->frame.failsafe = (flags & LINK_RF_F_FAILSAFE) != 0u;
    f->frame.frame_lost = (flags & LINK_RF_F_FRAME_LOST) != 0u;
    memcpy(f->frame.us, &regs[LINK_RF_US], sizeof(f->frame.us));
    f->link_have = (flags & LINK_RF_F_LINK) != 0u;
    f->link_ms = now_ms - regs[LINK_RF_LINK_AGE_MS];
    f->link.rssi_dbm = (int16_t)regs[LINK_RF_RSSI];
    f->link.lq = (uint8_t)regs[LINK_RF_LQ_SNR];
    f->link.snr = (int8_t)(regs[LINK_RF_LQ_SNR] >> 8);
    f->tail = n >= LINK_RF_COUNT;
    if (f->tail) {
        memcpy(f->raw_tail, &regs[LINK_RF_RAW_TAIL], sizeof(f->raw_tail));
    }
    return fresh;
}

uint8_t rx_frame_link_raw_regs(rx_frame_link_t *f, uint32_t now_ms)
{
    if (!f->have || (f->len > LINK_RFW_BYTES && !f->tail)
        || (f->raw_polled
            && (uint32_t)(now_ms - f->raw_ms) < RX_FRAME_RAW_MS)) {
        return 0u;
    }
    f->raw_polled = true;
    f->raw_ms = now_ms;
    return (uint8_t)(f->len > LINK_RFW_BYTES ? LINK_RFW_COUNT
                                             : (f->len + 1u) / 2u);
}

void rx_frame_link_raw_take(rx_frame_link_t *f, const uint16_t *regs)
{
    for (unsigned i = 0u; i < RXBUS_RAW_MAX; ++i) {
        const uint16_t w = i < LINK_RFW_BYTES
                               ? regs[i / 2u]
                               : f->raw_tail[(i - LINK_RFW_BYTES) / 2u];

        f->raw[i] = i < f->len ? (uint8_t)(w >> ((i % 2u) * 8u)) : 0u;
    }
    f->raw_len = f->len < RXBUS_RAW_MAX ? f->len : (uint8_t)RXBUS_RAW_MAX;
}
