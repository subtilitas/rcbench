/**
 * @file
 * @brief The pulse input's ring reader and its windowed rpm.
 *
 * See pulse_in.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "pulse_in.h"

#include <stddef.h>
#include <string.h>

/** @brief Ticks of @p us microseconds, in 32 bits. */
#define TICKS(us) ((uint32_t)((us) * 75ull / 2ull))

#define RING_MASK (PULSE_IN_RING_WORDS - 1u)   /**< a slot of the ring      */
#define HIST_MASK (PULSE_IN_EDGES - 1u)        /**< a slot of the history   */
/** @brief The shortest window in ticks. */
#define SPAN_MIN TICKS(PULSE_IN_SPAN_MIN_US)
/** @brief The longest window and the silence in ticks, with the allowance. */
#define SPAN_MAX TICKS(PULSE_IN_QUIET_US + PULSE_IN_SLACK_US)
/** @brief Half the counter's range: the limit of a wrap-safe distance. */
#define HALF 0x80000000u
/** @brief How far an edge can lead the caller's present tick. */
#define LEAD TICKS(PULSE_IN_SLACK_US)

_Static_assert((PULSE_IN_RING_WORDS & RING_MASK) == 0u, "a power of two");
_Static_assert((PULSE_IN_EDGES & HIST_MASK) == 0u, "a power of two");

uint64_t pulse_in_ticks(uint64_t us)
{
    return us * 75u / 2u;
}

uint32_t pulse_in_hold_ticks(uint32_t ns)
{
    if (ns == 0u || ns > PULSE_IN_HOLD_MAX_NS) {
        return 0u;
    }
    return (ns * 3u + 79u) / 80u;     /* 26.67ns a tick */
}

uint32_t pulse_in_per_turn(uint32_t poles, uint32_t per_eturn)
{
    const uint32_t pairs = poles / 2u;
    if (pairs == 0u || (poles & 1u) != 0u || per_eturn == 0u
        || per_eturn > PULSE_IN_PER_TURN_MAX / pairs) {
        return 0u;
    }
    return pairs * per_eturn;
}

void pulse_in_init(pulse_in_t *p)
{
    if (p != NULL) {
        memset(p, 0, sizeof(*p));   /* last = 0: the word of an empty slot */
    }
}

/**
 * @brief The edge @p back places before the newest.
 *
 * @param p     The reader, its history longer than @p back.
 * @param back  0 for the newest.
 * @return      The edge's tick modulo 2^32.
 */
static uint32_t edge_at(const pulse_in_t *p, uint32_t back)
{
    return p->hist[(p->head - 1u - back) & HIST_MASK];
}

/**
 * @brief Put an edge into the history.  A pause longer than the longest
 *        window before it starts the history anew.
 *
 * @param p  The reader.
 * @param t  The edge's tick.
 */
static void edge_add(pulse_in_t *p, uint64_t t)
{
    if (t - p->t_last > SPAN_MAX) {
        p->n = 0u;
    }
    p->hist[p->head] = (uint32_t)t;
    p->head = (p->head + 1u) & HIST_MASK;
    if (p->n < PULSE_IN_EDGES) {
        ++p->n;
    }
    p->t_last = t;
    ++p->edges;
}

/**
 * @brief The 64-bit tick of a word.
 *
 * @param w    The word.
 * @param now  The present tick, at most LEAD behind the edge.
 * @return     The newest tick the word can stand for; 0 when that is before
 *             the start.
 */
static uint64_t word_tick(uint32_t w, uint64_t now)
{
    const uint32_t lead = (0u - w) - (uint32_t)now;
    if (lead <= LEAD) {
        return now + lead;
    }
    const uint32_t age = 0u - lead;
    return age < now ? now - age : 0u;
}

/**
 * @brief Take the words up to @p wr into the history.
 *
 * With an address that wraps, the channel's write position runs ahead of the
 * memory by the transfers in flight (RP2350 datasheet, 12.6.1).  A slot that
 * is not written yet holds a word one ring older, or the 0 of the cleared
 * ring: it reads as older than the word before it, and stays for the next
 * call.
 *
 * @param p     The reader.
 * @param ring  The ring.
 * @param wr    The slot the DMA writes next.
 * @param now   The present tick.
 * @return      false when the DMA lapped the reader, before or during the
 *              call.
 */
static bool words_take(pulse_in_t *p, const volatile uint32_t *ring,
                       uint32_t wr, uint64_t now)
{
    const uint32_t mark = (p->rd - 1u) & RING_MASK;
    const uint32_t held = p->last;
    while (p->rd != wr) {
        const uint32_t w = ring[p->rd];
        const uint64_t t = word_tick(w, now);
        if (t <= p->t_word) {
            break;
        }
        p->t_word = t;
        edge_add(p, t);
        p->last = w;
        p->rd = (p->rd + 1u) & RING_MASK;
    }
    /* The DMA fills the slot before the first one read last of all: while it
     * holds its word, every slot read since held its own. */
    return ring[mark] == held;
}

/**
 * @brief Drop the ring's content and the history.
 *
 * @param p     The reader.
 * @param ring  The ring.
 * @param wr    The slot the DMA writes next.
 * @param now   The present tick: edges came until now.
 */
static void lost(pulse_in_t *p, const volatile uint32_t *ring, uint32_t wr,
                 uint64_t now)
{
    p->n = 0u;
    p->rd = wr;
    p->last = ring[(wr - 1u) & RING_MASK];
    p->t_word = word_tick(p->last, now);
    p->t_last = now;
    ++p->overruns;
}

/**
 * @brief The window: how many of the newest pulses the value is taken from.
 *
 * @param p         The reader.
 * @param now       The present tick.
 * @param per_turn  Pulses a turn.
 * @param fast      Set when the whole history is shorter than the shortest
 *                  window.
 * @return          The pulses; 0 when there are too few for a value.
 */
static uint32_t window(const pulse_in_t *p, uint64_t now, uint32_t per_turn,
                       bool *fast)
{
    if (p->n < 2u) {
        return 0u;
    }
    const uint32_t newest = edge_at(p, 0u);
    const uint32_t most = p->n - 1u;
    for (uint32_t k = per_turn; k <= most; k += per_turn) {
        const uint32_t span = newest - edge_at(p, k);
        if (span > SPAN_MAX) {
            break;
        }
        if (span >= SPAN_MIN) {
            return k;
        }
    }
    const uint32_t oldest = edge_at(p, most);
    if (p->n == PULSE_IN_EDGES && newest - oldest < SPAN_MAX) {
        *fast = true;
        return 0u;
    }
    /* A turn can still complete within the longest window. */
    if ((uint32_t)now - oldest < TICKS(PULSE_IN_QUIET_US)) {
        return 0u;
    }
    uint32_t k = most;
    while (k > 0u && newest - edge_at(p, k) > SPAN_MAX) {
        --k;
    }
    return (k > 0u && newest - edge_at(p, k) >= SPAN_MIN) ? k : 0u;
}

/**
 * @brief The frequency and the rpm of a window.
 *
 * @param p         The reader.
 * @param k         The window's pulses, 1 or more.
 * @param per_turn  Pulses a turn.
 * @param out       The reading.
 */
static void value(const pulse_in_t *p, uint32_t k, uint32_t per_turn,
                  pulse_in_reading_t *out)
{
    const uint64_t span = edge_at(p, 0u) - edge_at(p, k);
    const uint64_t ticks = (uint64_t)k * PULSE_IN_TICK_HZ;
    const uint64_t chz = (ticks * 100u + span / 2u) / span;
    if (chz > PULSE_IN_HZ_MAX * 101ull) {
        out->state = PULSE_IN_FAST;
        return;
    }
    const uint64_t turns = span * per_turn;
    out->state = PULSE_IN_RUNS;
    out->chz = (uint32_t)chz;
    out->rpm = (uint32_t)((ticks * 60u + turns / 2u) / turns);
    out->window = k;
}

bool pulse_in_step(pulse_in_t *p, const volatile uint32_t *ring, uint32_t wr,
                   uint64_t now, bool dropped, uint32_t per_turn,
                   pulse_in_reading_t *out)
{
    if (p == NULL || ring == NULL || out == NULL || per_turn == 0u
        || per_turn > PULSE_IN_PER_TURN_MAX) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    wr &= RING_MASK;
    const bool late = now - p->t_call >= HALF;
    p->t_call = now;
    if (late || dropped || !words_take(p, ring, wr, now)) {
        lost(p, ring, wr, now);
        out->overrun = true;
    }

    const uint64_t age = now > p->t_last ? now - p->t_last : 0u;
    out->age_ms = (uint32_t)(age / (PULSE_IN_TICK_HZ / 1000u));
    out->edges = p->edges;
    out->overruns = p->overruns;
    if (age > SPAN_MAX) {
        p->n = 0u;
        out->state = PULSE_IN_QUIET;
        return true;
    }
    bool fast = false;
    const uint32_t k = window(p, now, per_turn, &fast);
    if (k > 0u) {
        value(p, k, per_turn, out);
    } else if (fast) {
        out->state = PULSE_IN_FAST;
    }
    return true;
}
