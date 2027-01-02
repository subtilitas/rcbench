/**
 * @file
 * @brief The readings of a bus telemetry sensor; see bustel_read.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "bustel_read.h"

#include <string.h>

/** @brief The length of a second of the ring, ms. */
#define SECOND_MS 1000u

/**
 * @brief A time as a register.
 * @param ms the time
 * @return ms, or 65535 above it
 */
static uint16_t sat16(uint32_t ms)
{
    return (uint16_t)(ms > UINT16_MAX ? UINT16_MAX : ms);
}

void bustel_read_init(bustel_read_t *r, uint32_t now_ms)
{
    memset(r, 0, sizeof(*r));
    r->sec_ms = now_ms;
}

/**
 * @brief The interval that ends now, and the count of readings.
 * @param r      the readings
 * @param now_ms the clock, ms
 */
static void pair(bustel_read_t *r, uint32_t now_ms)
{
    if (!r->new_v || !r->new_a) {
        return;
    }
    if (r->has_pair) {
        bustel_second_t *s = &r->sec[r->at];
        const uint16_t ms = sat16(now_ms - r->pair_ms);

        s->min = s->n == 0u || ms < s->min ? ms : s->min;
        s->max = ms > s->max ? ms : s->max;
        s->sum += ms;
        ++s->n;
    }
    r->new_v = false;
    r->new_a = false;
    r->has_pair = true;
    r->pair_ms = now_ms;
    ++r->seq;
}

void bustel_read_volt(bustel_read_t *r, uint16_t cv, uint32_t now_ms)
{
    bustel_read_step(r, now_ms);
    r->cv = cv;
    r->v_ms = now_ms;
    r->has_v = true;
    r->new_v = true;
    pair(r, now_ms);
}

void bustel_read_curr(bustel_read_t *r, int16_t ca, uint32_t now_ms)
{
    bustel_read_step(r, now_ms);
    r->ca = ca;
    r->a_ms = now_ms;
    r->has_a = true;
    r->new_a = true;
    pair(r, now_ms);
}

void bustel_read_step(bustel_read_t *r, uint32_t now_ms)
{
    for (unsigned i = 0u; i < BUSTEL_READ_SECONDS
                          && now_ms - r->sec_ms >= SECOND_MS; ++i) {
        r->sec_ms += SECOND_MS;
        r->at = (uint8_t)((r->at + 1u) % BUSTEL_READ_SECONDS);
        memset(&r->sec[r->at], 0, sizeof(r->sec[0]));
    }
    if (now_ms - r->sec_ms >= SECOND_MS) {
        r->sec_ms = now_ms;     /* longer than the ring: it is empty */
    }
    if (r->has_v && now_ms - r->v_ms > LINK_BT_FRESH_MS) {
        r->has_v = false;
        r->new_v = false;
    }
    if (r->has_a && now_ms - r->a_ms > LINK_BT_FRESH_MS) {
        r->has_a = false;
        r->new_a = false;
    }
    /* A gap longer than the ring is no interval of the next reading. */
    if (r->has_pair
        && now_ms - r->pair_ms >= BUSTEL_READ_SECONDS * SECOND_MS) {
        r->has_pair = false;
    }
}

void bustel_read_regs(const bustel_read_t *r, uint32_t now_ms,
                      uint16_t out[LINK_BTD_COUNT])
{
    const uint32_t v_age = now_ms - r->v_ms;
    const uint32_t a_age = now_ms - r->a_ms;
    const bool v = r->has_v && v_age <= LINK_BT_FRESH_MS;
    const bool a = r->has_a && a_age <= LINK_BT_FRESH_MS;
    uint32_t sum = 0u;
    uint32_t n = 0u;
    uint32_t min = UINT16_MAX;
    uint32_t max = 0u;

    for (unsigned i = 0u; i < BUSTEL_READ_SECONDS; ++i) {
        const bustel_second_t *s = &r->sec[i];

        if (s->n != 0u) {
            sum += s->sum;
            n += s->n;
            min = s->min < min ? s->min : min;
            max = s->max > max ? s->max : max;
        }
    }
    if (r->has_pair && now_ms - r->pair_ms > max) {
        max = now_ms - r->pair_ms;      /* the silence under way */
    }
    memset(out, 0, LINK_BTD_COUNT * sizeof(out[0]));
    out[LINK_BTD_SEQ] = r->seq;
    out[LINK_BTD_FLAGS] = (uint16_t)((v ? LINK_BTD_F_VOLT : 0u)
                                     | (a ? LINK_BTD_F_CURR : 0u));
    out[LINK_BTD_VOLT] = v ? r->cv : 0u;
    out[LINK_BTD_CURR] = a ? (uint16_t)r->ca : 0u;
    out[LINK_BTD_V_AGE] = v ? sat16(v_age) : UINT16_MAX;
    out[LINK_BTD_A_AGE] = a ? sat16(a_age) : UINT16_MAX;
    out[LINK_BTD_IV_MIN] = (uint16_t)(n != 0u ? min : 0u);
    out[LINK_BTD_IV_MEAN] = (uint16_t)(n != 0u ? (sum + n / 2u) / n : 0u);
    out[LINK_BTD_IV_MAX] = sat16(max);
    out[LINK_BTD_IV_N] = sat16(n);
    out[LINK_BTD_ID] = LINK_BT_NO_ID;
}
