/**
 * @file
 * @brief The bus search of the RECEIVER screen.  See rxbus_auto.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus_auto.h"

#include <string.h>

/** @brief The order of preference; undecoded buses are skipped, and PPM,
 *         the last entry, only when the IOmcu takes it. */
static const rxbus_id_t k_order[] = {
    RXBUS_SBUS, RXBUS_SUMD, RXBUS_CRSF, RXBUS_EXBUS_FAST, RXBUS_EXBUS,
    RXBUS_PPM,
};

/** @brief Entries of k_order. */
#define ORDER_N (sizeof(k_order) / sizeof(k_order[0]))

/**
 * @brief Whether a bus of the order is tried.
 * @param id  The bus.
 * @param ppm The IOmcu takes PPM.
 * @return true when the panel decodes it and, for PPM, the IOmcu takes it.
 */
static bool is_tried(rxbus_id_t id, bool ppm)
{
    return rxbus_decoded(id) && (id != RXBUS_PPM || ppm);
}

unsigned rxbus_auto_count(bool ppm)
{
    unsigned n = 0u;

    for (unsigned i = 0u; i < ORDER_N; ++i) {
        if (is_tried(k_order[i], ppm)) {
            ++n;
        }
    }
    return n;
}

rxbus_id_t rxbus_auto_at(unsigned i, bool ppm)
{
    for (unsigned k = 0u; k < ORDER_N; ++k) {
        if (is_tried(k_order[k], ppm)) {
            if (i == 0u) {
                return k_order[k];
            }
            --i;
        }
    }
    return RXBUS_SBUS;
}

void rxbus_auto_reset(rxbus_auto_t *a)
{
    if (a != NULL) {
        memset(a, 0, sizeof(*a));
    }
}

void rxbus_auto_hold(rxbus_auto_t *a)
{
    if (a != NULL) {
        a->counting = false;
        a->silent_on = false;
    }
}

rxbus_id_t rxbus_auto_bus(const rxbus_auto_t *a)
{
    return a != NULL ? rxbus_auto_at(a->idx, a->ppm) : RXBUS_SBUS;
}

/**
 * @brief Gives up on the bus asked and asks the next one.
 * @param a The machine.
 */
static void next_bus(rxbus_auto_t *a)
{
    const unsigned n = rxbus_auto_count(a->ppm);

    a->idx = (uint8_t)((a->idx + 1u) % (n != 0u ? n : 1u));
    a->counting = false;
    ++a->tried;
}

rxbus_id_t rxbus_auto_step(rxbus_auto_t *a, const rxbus_auto_in_t *in)
{
    if (a == NULL || in == NULL) {
        return RXBUS_SBUS;
    }
    if (a->state == RXBUS_AUTO_OFF) {
        a->state = RXBUS_AUTO_TRYING;
    }
    a->ppm = in->ppm;
    if (a->idx >= rxbus_auto_count(a->ppm)) {
        /* The IOmcu no longer takes PPM, the last of the order. */
        a->idx = 0u;
        a->counting = false;
    }
    if (!in->running) {
        /* The line is closing or opening, or parked: no clock runs. */
        a->counting = false;
        return rxbus_auto_at(a->idx, a->ppm);
    }
    if (a->state == RXBUS_AUTO_TRYING) {
        if (!a->counting) {
            a->counting = true;
            a->start_ms = in->now_ms;
            a->base_frames = in->frames;
            a->base_bad = in->bad;
        }
        /* A count below the note is a decoder that was reset: from zero. */
        if (in->frames < a->base_frames || in->bad < a->base_bad) {
            a->base_frames = 0u;
            a->base_bad = 0u;
        }
        const uint32_t frames = in->frames - a->base_frames;
        const uint32_t bad = in->bad - a->base_bad;

        if (frames >= RXBUS_AUTO_FRAMES
            && bad * RXBUS_AUTO_BAD_RATIO <= frames) {
            a->state = RXBUS_AUTO_FOUND;
            a->silent_on = false;
        } else if ((uint32_t)(in->now_ms - a->start_ms)
                   >= RXBUS_AUTO_DWELL_MS) {
            next_bus(a);
        }
    } else if (!in->silent) {
        a->silent_on = false;
    } else if (!a->silent_on) {
        a->silent_on = true;
        a->silent_ms = in->now_ms;
    } else if ((uint32_t)(in->now_ms - a->silent_ms) >= RXBUS_AUTO_LOSS_MS) {
        a->state = RXBUS_AUTO_TRYING;
        a->idx = 0u;
        a->counting = false;
        a->silent_on = false;
    }
    return rxbus_auto_at(a->idx, a->ppm);
}
