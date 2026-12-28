/**
 * @file
 * @brief PPM sum input decoder.  Rules and sources: README.md and ppmin.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "ppmin.h"

#include <string.h>

/**
 * @brief Forget the frame in progress and wait for a sync slot.
 * @param d the decoder; its channel-count lock stays
 */
static void drop(ppmin_t *d)
{
    d->sync_pending = false;
    d->collecting = false;
    d->n = 0u;
    d->sum_hi = 0u;
    d->sum_lo = 0u;
    d->run = 0u;
}

/**
 * @brief Take this edge as the reference of the next slot.
 * @param d the decoder
 * @param level the level after the edge, true high
 */
static void reference(ppmin_t *d, bool level)
{
    d->have_edge = true;
    d->level = level;
    d->have_rise = level;
    d->hi = 0u;
}

/**
 * @brief Count a complete frame against the channel-count lock.
 * @param d the decoder
 * @param n the frame's channels, PPMIN_CH_MIN to PPMIN_CH_MAX
 * @return true when the frame is to be shown.
 */
static bool lock_accepts(ppmin_t *d, uint8_t n)
{
    if (d->run_n == n && d->run > 0u) {
        ++d->run;
    } else {
        d->run_n = n;
        d->run = 1u;
    }
    if (d->locked_n == 0u) {
        if (d->run >= PPMIN_LOCK_FIRST) {
            d->locked_n = n;
            d->run = 0u;
            return true;
        }
        ++d->st.pending;
        return false;
    }
    if (n == d->locked_n) {
        d->run = 0u;
        return true;
    }
    if (d->run >= PPMIN_LOCK_CHANGE) {
        d->locked_n = n;
        d->run = 0u;
        return true;
    }
    ++d->st.bad_count;
    return false;
}

/**
 * @brief The sync slot ended and its closing pulse is confirmed: close the
 *        frame in progress and start the next.
 * @param d the decoder
 * @param hi the sync slot's high part, us
 * @param lo its low part, us
 * @param out takes the frame when it is shown
 * @return true when @p out holds a frame
 */
static bool sync_slot(ppmin_t *d, uint16_t hi, uint16_t lo, ppmin_frame_t *out)
{
    const uint32_t slot = (uint32_t)hi + lo;
    bool shown = false;

    if (d->collecting) {
        if (d->n < PPMIN_CH_MIN) {
            ++d->st.bad_count;
            d->run = 0u;
        } else if (lock_accepts(d, d->n)) {
            /* The sync slot's long level is the idle level; the other level
             * is the mark. */
            const bool negative = hi > lo;
            const uint32_t marks = (negative ? d->sum_lo + lo : d->sum_hi + hi);
            uint32_t total = slot;

            for (uint8_t i = 0u; i < d->n; ++i) {
                out->slot_us[i] = d->slot[i];
                total += d->slot[i];
            }
            out->n = d->n;
            out->negative = negative;
            out->mark_us = (uint16_t)((marks + (d->n + 1u) / 2u) / (d->n + 1u));
            out->frame_us = total;
            ++d->st.frames;
            shown = true;
        }
    }
    d->collecting = true;
    d->n = 0u;
    d->sum_hi = 0u;
    d->sum_lo = 0u;
    return shown;
}

/**
 * @brief A slot ended at a rising edge.
 *
 * A sync slot only sets sync_pending: the rising edge may start a spurious
 * pulse, which the next edge shows.  Nothing reaches the caller or the lock
 * from it until ppmin_edge() has confirmed that edge.
 *
 * @param d the decoder
 * @param hi the slot's high part, us
 * @param lo its low part, us
 */
static void slot_done(ppmin_t *d, uint16_t hi, uint16_t lo)
{
    const uint32_t slot = (uint32_t)hi + lo;

    if (slot >= PPMIN_SYNC_MIN_US) {
        d->sync_pending = true;
        d->sync_hi = hi;
        d->sync_lo = lo;
        return;
    }
    if (!d->collecting) {
        return;
    }
    if (slot < PPMIN_SLOT_MIN_US || slot > PPMIN_SLOT_MAX_US) {
        ++d->st.bad_slot;
        drop(d);
        return;
    }
    if (d->n >= PPMIN_CH_MAX) {
        ++d->st.bad_count;
        drop(d);
        return;
    }
    d->slot[d->n++] = (uint16_t)slot;
    d->sum_hi += hi;
    d->sum_lo += lo;
}

void ppmin_init(ppmin_t *d)
{
    memset(d, 0, sizeof(*d));
}

bool ppmin_edge(ppmin_t *d, bool level, uint16_t delta_us, ppmin_frame_t *out)
{
    const uint16_t delta = (delta_us > PPMIN_DELTA_MAX)
                               ? (uint16_t)PPMIN_DELTA_MAX : delta_us;
    bool shown = false;

    if (!d->have_edge) {
        reference(d, level);
        return false;
    }
    if (level == d->level) {
        ++d->st.missed_edges;
        drop(d);
        reference(d, level);
        return false;
    }
    if (delta < PPMIN_GLITCH_US) {
        ++d->st.glitches;
        drop(d);
        reference(d, level);
        return false;
    }
    d->level = level;
    /* This edge ends the pulse the sync slot's rising edge started, and
     * the pulse is 20us or longer: the sync slot stands. */
    if (d->sync_pending) {
        d->sync_pending = false;
        shown = sync_slot(d, d->sync_hi, d->sync_lo, out);
    }
    if (!level) {
        d->hi = delta;
        return shown;
    }
    if (!d->have_rise) {
        d->have_rise = true;
        return shown;
    }
    slot_done(d, d->hi, delta);
    return shown;
}

bool ppmin_stamp(ppmin_t *d, bool level, uint16_t stamp_us, ppmin_frame_t *out)
{
    const uint16_t delta = (uint16_t)(stamp_us - d->last_stamp);

    d->last_stamp = stamp_us;
    return ppmin_edge(d, level, delta, out);
}

void ppmin_resync(ppmin_t *d)
{
    ++d->st.restarts;
    drop(d);
    d->have_edge = false;
    d->have_rise = false;
}

void ppmin_stats(const ppmin_t *d, ppmin_stats_t *out)
{
    *out = d->st;
}
