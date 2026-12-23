/**
 * @file
 * @brief The IOmcu's one decoder of the receiver line; see rx_frames.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_frames.h"

#include <string.h>

#include "rxu_cfg.h"

_Static_assert(RX_FRAMES_TIMES >= CRSF_FRAME_MAX,
               "the arrival of every byte the CRSF decoder holds is kept");
_Static_assert(RX_FRAMES_TIMES >= SUMD_FRAME_MAX,
               "the arrival of every byte the SUMD decoder holds is kept");
_Static_assert(RX_FRAMES_TIMES <= 256u
               && (RX_FRAMES_TIMES & (RX_FRAMES_TIMES - 1u)) == 0u,
               "n_at runs round with the array");
_Static_assert((unsigned)RXBUS_SBUS == (unsigned)RXU_BUS_SBUS
               && (unsigned)RXBUS_SUMD == (unsigned)RXU_BUS_SUMD
               && (unsigned)RXBUS_CRSF == (unsigned)RXU_BUS_CRSF
               && (unsigned)RXBUS_PPM == (unsigned)RXU_BUS_PPM
               && (unsigned)RXBUS_COUNT == (unsigned)RXU_BUS_COUNT,
               "RX_CTL's buses are the decoders' ids");

/** @brief rx_frames_t::since of a taker that every frame is whole for. */
#define SINCE_ALL 0xFFFFu
/** @brief rx_frames_t::bus of none. */
#define NO_BUS 0xFFu

/**
 * @brief A count that stops at 65535.
 *
 * @param n    The count.
 * @param more What comes on top.
 * @return     The sum, or 65535 above it.
 */
static uint16_t add16(uint16_t n, uint32_t more)
{
    const uint32_t room = 0xFFFFu - (uint32_t)n;

    return (uint16_t)(n + (more < room ? more : room));
}

/**
 * @brief The decoder of @p bus, fresh.
 *
 * @param f     The decoder.
 * @param bus   An rxbus_id_t.
 * @param scale The S.BUS scale.
 * @return      false for a bus without one, with nothing changed.
 */
static bool fresh(rx_frames_t *f, uint8_t bus, uint8_t scale)
{
    switch (bus) {
    case RXBUS_SBUS:
        f->dec = rxbus_sbus_init(&f->sbus);
        rxbus_sbus_scale(&f->sbus, scale);
        break;
    case RXBUS_SUMD:
        f->dec = rxbus_sumd_init(&f->sumd);
        break;
    case RXBUS_CRSF:
        f->dec = rxbus_crsf_init(&f->crsf);
        break;
    case RXBUS_PPM:
        f->dec = rxbus_ppm_init(&f->ppm);
        break;
    default:
        return false;
    }
    f->dec->ops->stats(f->dec, &f->seen);
    f->resyncs = 0u;
    f->bad = 0u;
    f->cut = 0u;
    f->bus = bus;
    f->scale = bus == (uint8_t)RXBUS_SBUS ? scale : 0u;
    for (unsigned w = 0u; w < RX_FRAMES_TAKERS; ++w) {
        f->since[w] = SINCE_ALL;
    }
    return true;
}

void rx_frames_init(rx_frames_t *f)
{
    if (f != NULL) {
        memset(f, 0, sizeof(*f));
        f->bus = NO_BUS;
    }
}

void rx_frames_taker(rx_frames_t *f, rx_frames_who_t who,
                     const rx_frames_taker_t *t)
{
    f->taker[who] = *t;
}

bool rx_frames_on(rx_frames_t *f, rx_frames_who_t who, uint8_t bus,
                  uint8_t scale)
{
    const uint8_t bit = (uint8_t)(1u << (unsigned)who);

    if (f->on != 0u && f->bus == bus && rxbus_on_iomcu((rxbus_id_t)bus)) {
        /* It runs, for the other taker or for this one: its counters go on.
         * The frame in progress began before a taker that joins. */
        if ((f->on & bit) == 0u) {
            f->since[who] = 0u;
        }
    } else if ((f->on & (uint8_t)~bit) != 0u || !fresh(f, bus, scale)) {
        /* A fresh start would take the decoder from the other taker. */
        return false;
    }
    f->on |= bit;
    return true;
}

void rx_frames_off(rx_frames_t *f, rx_frames_who_t who)
{
    f->on &= (uint8_t)~(1u << (unsigned)who);
    if (f->on == 0u) {
        f->dec = NULL;
        f->bus = NO_BUS;
        f->scale = 0u;
    }
}

void rx_frames_line(rx_frames_t *f, uint16_t session, uint8_t bus)
{
    if (f->session == session) {
        return;
    }
    f->session = session;
    f->lag_ms = 0u;         /* the bytes that waited were the old session's */
    if (f->on != 0u && !fresh(f, bus, f->scale)) {
        f->on = 0u;
        f->dec = NULL;
        f->bus = NO_BUS;
        f->scale = 0u;
    }
}

void rx_frames_counts(const rx_frames_t *f, rx_frames_counts_t *out)
{
    memset(out, 0, sizeof(*out));
    if (f->dec != NULL) {
        f->dec->ops->stats(f->dec, &out->dec);
        out->dec.resyncs = f->resyncs;
        out->dec.bad_tail = f->bad;
        out->cut = f->cut;
    }
}

unsigned rx_frames_raw(const rx_frames_t *f, uint8_t *out, unsigned max)
{
    return f->dec != NULL ? f->dec->ops->raw(f->dec, out, max) : 0u;
}

bool rx_frames_link(const rx_frames_t *f, rxbus_link_t *out, uint32_t *seq)
{
    return f->dec != NULL && f->dec->ops->link != NULL
           && f->dec->ops->link(f->dec, out, seq);
}

/**
 * @brief Tells every taker that asks of a dropped frame.
 *
 * @param f The decoder.
 */
static void dropped(const rx_frames_t *f)
{
    for (unsigned w = 0u; w < RX_FRAMES_TAKERS; ++w) {
        if ((f->on & (1u << w)) != 0u) {
            f->taker[w].dropped(f->taker[w].ctx, f->last_ms);
        }
    }
}

/**
 * @brief Bytes the decoder still holds after the frame it just completed: a
 *        frame found again after a wrong CRC can have some behind it.
 *
 * @param f The decoder, on a bus a second taker can join.
 * @return  How many.
 */
static unsigned held(const rx_frames_t *f)
{
    return f->bus == (uint8_t)RXBUS_CRSF ? f->crsf.dec.len : f->sumd.dec.len;
}

/**
 * @brief Whether the frame just completed is whole for taker @p w: its first
 *        byte came after the taker asked.  A frame found again after a wrong
 *        CRC ends before the byte just taken: the decoder still holds the
 *        bytes that followed it.
 *
 * @param f The decoder.
 * @param w The taker.
 * @return  true when it is; every later frame is then, too.
 */
static bool whole(rx_frames_t *f, unsigned w)
{
    uint8_t raw[RXBUS_RAW_MAX];

    if (f->since[w] != SINCE_ALL
        && f->since[w] >= f->dec->ops->raw(f->dec, raw, sizeof(raw))
                              + held(f)) {
        f->since[w] = SINCE_ALL;
    }
    return f->since[w] == SINCE_ALL;
}

uint32_t rx_frames_elapsed(const rx_frames_t *f, uint32_t now_ms,
                           uint32_t since)
{
    const uint32_t ms = now_ms - f->lag_ms - since;

    return ms < 0x80000000u ? ms : 0u;
}

/**
 * @brief How long ago the frame just found ended: when its own last byte
 *        arrived, which is the last one the decoder does not hold.
 *
 * @param f       The decoder.
 * @param late_ms How long ago the last byte of all arrived, ms.
 * @return        ms, late_ms or more; late_ms on S.BUS and PPM, whose frames
 *                end at the byte just taken.
 */
static uint32_t frame_late(const rx_frames_t *f, uint32_t late_ms)
{
    if (!rxbus_on_iomcu((rxbus_id_t)f->bus)) {
        return late_ms;
    }
    const uint16_t at = f->at[(uint8_t)(f->n_at - 1u - held(f))
                              % RX_FRAMES_TIMES];
    const uint16_t ago = (uint16_t)((uint16_t)f->byte_ms - at);

    /* A byte's time can read 1ms after the next one's. */
    return late_ms + (ago < 0x8000u ? ago : 0u);
}

/**
 * @brief What the decoder counted and found since the last look, told to the
 *        takers: a drop first, then the frame.
 *
 * @param f       The decoder.
 * @param fr      The frame, or NULL for none.
 * @param now_ms  The clock, ms.
 * @param late_ms How long before it the last byte arrived, ms.
 */
static void tell(rx_frames_t *f, const rxbus_frame_t *fr, uint32_t now_ms,
                 uint32_t late_ms)
{
    rxbus_stats_t st;

    f->dec->ops->stats(f->dec, &st);
    /* A PPM frame the decoder gives up is counted as a resync (a glitch or a
     * missed edge) or as bad (a slot out of range, a channel count the lock
     * does not hold); the frame it was collecting yields no value. */
    const bool bad_edge = f->bus == (uint8_t)RXBUS_PPM
                          && st.resyncs != f->seen.resyncs;

    if (st.resyncs != f->seen.resyncs) {
        f->resyncs = add16(f->resyncs, st.resyncs - f->seen.resyncs);
        f->seen.resyncs = st.resyncs;
    }
    if (st.bad_tail != f->seen.bad_tail || bad_edge) {
        /* A frame of the right length with a wrong tail or CRC, before the
         * one that was found. */
        f->bad = add16(f->bad, st.bad_tail - f->seen.bad_tail);
        f->seen.bad_tail = st.bad_tail;
        dropped(f);
    }
    for (unsigned w = 0u; fr != NULL && w < RX_FRAMES_TAKERS; ++w) {
        if ((f->on & (1u << w)) != 0u && whole(f, w)) {
            f->taker[w].frame(f->taker[w].ctx, fr, now_ms,
                              frame_late(f, late_ms));
        }
    }
}

/**
 * @brief The bytes CRSF's decoder holds, once the line is idle: the whole
 *        frames among them go out, the rest is dropped.
 *
 * @param f       The decoder.
 * @param now_ms  The clock, ms.
 * @param late_ms How far behind it the line has been read to, ms.
 */
static void idle(rx_frames_t *f, uint32_t now_ms, uint32_t late_ms)
{
    const uint32_t gap = now_ms - late_ms - f->byte_ms;

    if (f->dec == NULL || f->bus != (uint8_t)RXBUS_CRSF
        || f->crsf.dec.len == 0u || gap < RX_FRAMES_IDLE_MS
        || gap >= 0x80000000u) {
        return;
    }
    for (bool got = true; got;) {
        rxbus_frame_t fr;

        got = rxbus_crsf_idle(&f->crsf, &fr);
        tell(f, got ? &fr : NULL, now_ms, late_ms + gap);
    }
}

bool rx_frames_tap(void *ctx, const rxu_ev_t *ev, uint32_t now_ms,
                   uint32_t late_ms)
{
    rx_frames_t *f = (rx_frames_t *)ctx;
    rxbus_frame_t fr;

    if (f == NULL) {
        return false;
    }
    if (ev == NULL) {
        f->lag_ms = late_ms;
        idle(f, now_ms, late_ms);
        return false;
    }
    if (f->dec == NULL) {
        return false;
    }
    idle(f, now_ms, late_ms);
    f->last_ms = now_ms;
    f->byte_ms = now_ms - late_ms;
    f->at[f->n_at % RX_FRAMES_TIMES] = (uint16_t)f->byte_ms;
    ++f->n_at;
    for (unsigned w = 0u; w < RX_FRAMES_TAKERS; ++w) {
        if (f->since[w] < SINCE_ALL - 1u) {
            ++f->since[w];
        }
    }
    if ((ev->flags & (RXU_EV_PARITY | RXU_EV_FRAMING | RXU_EV_LOST)) != 0u) {
        /* The character is not trusted, and neither is the frame it is in. */
        f->dec->ops->resync(f->dec);
        f->cut = add16(f->cut, 1u);
        dropped(f);
        return true;
    }
    const bool got = f->dec->ops->byte(f->dec, ev->byte, ev->stamp_us, &fr);

    tell(f, got ? &fr : NULL, now_ms, late_ms);
    return true;
}

void rx_frames_tap_lost(void *ctx)
{
    rx_frames_t *f = (rx_frames_t *)ctx;

    if (f != NULL && f->dec != NULL) {
        f->dec->ops->resync(f->dec);
        f->cut = add16(f->cut, 1u);
        dropped(f);
    }
}
