/**
 * @file
 * @brief The newest decoded frame of the receiver line behind the RX_FRAME
 *        and RX_FRAW pages; see rx_frame_page.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_frame_page.h"

#include <string.h>

#include "link_msg.h"

_Static_assert(LINK_RF_COUNT <= LINK_MAX_REGS && LINK_RFW_COUNT <= LINK_MAX_REGS,
               "the pages");
_Static_assert(LINK_RF_CHANNELS == RXBUS_CH_MAX, "a frame's channels");
_Static_assert(LINK_RF_RAW_BYTES == RXBUS_RAW_MAX, "a frame's bytes");
_Static_assert(RXBUS_RAW_MAX >= SUMD_FRAME_MAX, "the longest frame is whole");

/** @brief rx_frame_page_t::bus of none. */
#define NO_BUS 0xFFu

/**
 * @brief An age as a register.
 * @param v The value.
 * @return v, or 65535 above it.
 */
static uint16_t sat16(uint32_t v)
{
    return (uint16_t)(v > 0xFFFFu ? 0xFFFFu : v);
}

/**
 * @brief A time as an age shows it: held 65535ms back once it is older, so an
 *        age that has stopped does not start again when the clock wraps.
 * @param t      The time, ms.
 * @param now_ms The clock, ms.
 * @return @p t, or the clock less 65535.
 */
static uint32_t held_back(uint32_t t, uint32_t now_ms)
{
    return now_ms - t > 0xFFFFu ? now_ms - 0xFFFFu : t;
}

/**
 * @brief The latch of a line without a decoder: BUS none, the ages none, the
 *        rest 0.
 * @param g The pages.
 */
static void latch_clear(rx_frame_page_t *g)
{
    memset(g->latch, 0, sizeof(g->latch));
    g->latch[LINK_RF_BUS_NCH] = NO_BUS;
    g->latch[LINK_RF_AGE_MS] = 0xFFFFu;
    g->latch[LINK_RF_LINK_AGE_MS] = 0xFFFFu;
}

/**
 * @brief No frame, no report, the latch cleared.
 * @param g The pages.
 */
static void clear(rx_frame_page_t *g)
{
    memset(g->us, 0, sizeof(g->us));
    g->link_seq = 0u;
    g->nch = 0u;
    g->flags = 0u;
    latch_clear(g);
}

/**
 * @brief rx_frames_taker_t::frame: the newest frame.
 * @param ctx    The pages.
 * @param f      The frame.
 * @param now_ms The clock, ms.
 * @param late_ms How long before it the frame ended, ms.
 */
static void frame(void *ctx, const rxbus_frame_t *f, uint32_t now_ms,
                  uint32_t late_ms)
{
    rx_frame_page_t *g = (rx_frame_page_t *)ctx;

    /* The decoder leaves 0 in the channels the frame lacks. */
    memcpy(g->us, f->us, sizeof(g->us));
    g->nch = f->n_sent;
    g->frame_ms = now_ms - late_ms;
    g->flags = (uint8_t)((g->flags & (LINK_RF_F_ON | LINK_RF_F_LINK))
                         | LINK_RF_F_HAVE
                         | (f->failsafe ? LINK_RF_F_FAILSAFE : 0u)
                         | (f->frame_lost ? LINK_RF_F_FRAME_LOST : 0u));
}

/**
 * @brief rx_frames_taker_t::dropped: the decoder's counters hold it.
 * @param ctx    Unused.
 * @param now_ms Unused.
 */
static void dropped(void *ctx, uint32_t now_ms)
{
    (void)ctx;
    (void)now_ms;
}

void rx_frame_page_init(rx_frame_page_t *g, rx_frames_t *f)
{
    const rx_frames_taker_t t = { .frame = frame, .dropped = dropped,
                                  .ctx = g };

    memset(g, 0, sizeof(*g));
    g->f = f;
    g->bus = NO_BUS;
    clear(g);
    rx_frames_taker(f, RX_FRAMES_PAGE, &t);
}

void rx_frame_page_line(rx_frame_page_t *g, const rx_port_t *port,
                        uint32_t now_ms)
{
    rxbus_link_t l;
    uint32_t seq = 0u;

    rx_frames_line(g->f, port->session, port->bus);
    if (g->session != port->session) {
        g->session = port->session;
        clear(g);
        if (port->frames
            && rx_frames_on(g->f, RX_FRAMES_PAGE, port->bus, 0u)) {
            g->bus = port->bus;
        } else {
            rx_frames_off(g->f, RX_FRAMES_PAGE);
            g->bus = NO_BUS;
        }
    }
    if (g->bus == NO_BUS) {
        return;
    }
    if (rx_port_state(port) == LINK_RX_RUN) {
        g->flags |= LINK_RF_F_ON;
    } else {
        g->flags &= (uint8_t)~LINK_RF_F_ON;
    }
    g->frame_ms = held_back(g->frame_ms, now_ms);
    g->link_ms = held_back(g->link_ms, now_ms);
    if (rx_frames_link(g->f, &l, &seq) && seq != g->link_seq) {
        g->link_seq = seq;
        g->link = l;
        g->link_ms = now_ms - g->f->lag_ms;
        g->flags |= LINK_RF_F_LINK;
    }
}

/**
 * @brief The latch taken from the page and the decoder as they stand.
 * @param g      The pages.
 * @param now_ms The clock, ms.
 */
static void latch(rx_frame_page_t *g, uint32_t now_ms)
{
    uint16_t *r = g->latch;
    uint8_t raw[LINK_RF_RAW_BYTES] = { 0u };
    rx_frames_counts_t c;
    unsigned len = 0u;

    latch_clear(g);
    if (g->bus == NO_BUS) {
        return;
    }
    rx_frames_counts(g->f, &c);
    r[LINK_RF_FRAMES_LO] = (uint16_t)c.dec.frames;
    r[LINK_RF_FRAMES_HI] = (uint16_t)(c.dec.frames >> 16);
    r[LINK_RF_FLAGS] = g->flags;
    r[LINK_RF_BUS_NCH] = (uint16_t)(g->bus | ((uint16_t)g->nch << 8));
    r[LINK_RF_RESYNC] = (uint16_t)c.dec.resyncs;     /* stop at 65535 */
    r[LINK_RF_BAD] = (uint16_t)c.dec.bad_tail;
    r[LINK_RF_CUT] = (uint16_t)c.cut;
    if ((g->flags & LINK_RF_F_HAVE) != 0u) {
        r[LINK_RF_AGE_MS] = sat16(rx_frames_elapsed(g->f, now_ms, g->frame_ms));
        len = rx_frames_raw(g->f, raw, sizeof(raw));
    }
    r[LINK_RF_RAW_LEN] = (uint16_t)len;
    if ((g->flags & LINK_RF_F_LINK) != 0u) {
        r[LINK_RF_RSSI] = (uint16_t)g->link.rssi_dbm;
        r[LINK_RF_LQ_SNR] = (uint16_t)(g->link.lq
                                       | ((uint16_t)(uint8_t)g->link.snr << 8));
        r[LINK_RF_LINK_AGE_MS] = sat16(rx_frames_elapsed(g->f, now_ms, g->link_ms));
    }
    memcpy(&r[LINK_RF_US], g->us, sizeof(g->us));
    for (unsigned i = 0u; i < LINK_RF_RAW_BYTES; i += 2u) {
        const uint16_t w = (uint16_t)(raw[i] | ((uint16_t)raw[i + 1u] << 8));

        if (i < LINK_RFW_BYTES) {
            r[LINK_RF_COUNT + i / 2u] = w;
        } else {
            r[LINK_RF_RAW_TAIL + (i - LINK_RFW_BYTES) / 2u] = w;
        }
    }
}

void rx_frame_page_read(rx_frame_page_t *g, uint8_t off, uint8_t n,
                        uint16_t *out, uint32_t now_ms)
{
    if ((unsigned)off + n > LINK_RF_COUNT) {
        return;
    }
    if (off == 0u) {
        latch(g, now_ms);
    }
    memcpy(out, &g->latch[off], (size_t)n * sizeof(out[0]));
}

void rx_frame_page_raw_read(const rx_frame_page_t *g, uint8_t off, uint8_t n,
                            uint16_t *out)
{
    if ((unsigned)off + n > LINK_RFW_COUNT) {
        return;
    }
    memcpy(out, &g->latch[(size_t)LINK_RF_COUNT + off],
           (size_t)n * sizeof(out[0]));
}
