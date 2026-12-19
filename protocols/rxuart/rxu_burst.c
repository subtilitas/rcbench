/**
 * @file rxu_burst.c
 * @brief The grouping of received bytes into records; see rxu_burst.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxu_burst.h"

#include <stddef.h>
#include <string.h>

void rxu_burst_init(rxu_burst_t *b, rxu_block_t *sink, uint32_t gap_us)
{
    if (b == NULL) {
        return;
    }
    memset(b, 0, sizeof(*b));
    b->sink = sink;
    b->gap_us = gap_us != 0u ? gap_us : 1u;
}

/**
 * @brief Hand the record being filled to the queue.
 * @param b the burst
 */
static void close_rec(rxu_burst_t *b)
{
    if (b->open) {
        (void)rxu_block_put(b->sink, &b->rec);
        b->open = false;
    }
}

/**
 * @brief Start a record with one byte.
 * @param b    the burst
 * @param ev   the byte
 * @param cont true for the second and later record of a burst
 */
static void open_rec(rxu_burst_t *b, const rxu_ev_t *ev, bool cont)
{
    b->rec.len = 0u;
    b->rec.flags = (uint8_t)(b->pend | (cont ? RXU_F_CONT : 0u));
    b->rec.stamp_us = ev->stamp_us;
    b->pend = 0u;
    b->open = true;
}

void rxu_burst_lost(rxu_burst_t *b)
{
    if (b == NULL) {
        return;
    }
    close_rec(b);
    b->pend |= RXU_F_LOST;
    ++b->lost;
}

void rxu_burst_byte(rxu_burst_t *b, const rxu_ev_t *ev)
{
    bool cont = false;

    if (b == NULL || ev == NULL) {
        return;
    }
    if ((ev->flags & RXU_EV_LOST) != 0u) {
        rxu_burst_lost(b);
    }
    if (b->open) {
        if ((uint32_t)(ev->stamp_us - b->last_us) >= b->gap_us) {
            close_rec(b);
        } else if (b->rec.len >= RXU_REC_DATA_MAX) {
            close_rec(b);
            cont = true;
        }
    }
    if (!b->open) {
        open_rec(b, ev, cont);
        if (!cont) {
            ++b->bursts;
        }
    }
    b->rec.data[b->rec.len++] = ev->byte;
    if ((ev->flags & RXU_EV_PARITY) != 0u) {
        b->rec.flags |= RXU_F_PARITY;
        ++b->parity;
    }
    if ((ev->flags & RXU_EV_FRAMING) != 0u) {
        b->rec.flags |= RXU_F_FRAMING;
        ++b->framing;
    }
    b->last_us = ev->stamp_us;
    ++b->bytes;
}

void rxu_burst_idle(rxu_burst_t *b, uint32_t now_us)
{
    if (b != NULL && b->open && (uint32_t)(now_us - b->last_us) >= b->gap_us) {
        close_rec(b);
    }
}
