/**
 * @file rxu_block.c
 * @brief The block queue of the receiver line; see rxu_block.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxu_block.h"

#include <string.h>

_Static_assert(RXU_BLOCK_BYTES % 2u == 0u, "a block is whole registers");
_Static_assert(RXU_BLOCK_RING >= 2u && RXU_BLOCK_RING <= 255u,
               "the queue's counts are bytes");

void rxu_block_init(rxu_block_t *b)
{
    if (b != NULL) {
        memset(b, 0, sizeof(*b));
        b->next_seq = 1u;
    }
}

/**
 * @brief The slot after the newest sealed block.
 * @param b the queue
 * @return its index
 */
static unsigned tail_slot(const rxu_block_t *b)
{
    return ((unsigned)b->first + b->count) % RXU_BLOCK_RING;
}

/**
 * @brief The block being filled becomes the newest sealed block.
 * @param b the queue, not full, the block being filled not empty
 */
static void seal_now(rxu_block_t *b)
{
    const unsigned at = tail_slot(b);

    memcpy(b->ring[at], b->cur, RXU_BLOCK_BYTES);
    b->seq[at] = b->next_seq;
    b->next_seq = (uint16_t)(b->next_seq == 0xFFFFu ? 1u : b->next_seq + 1u);
    ++b->count;
    ++b->sealed;
    memset(b->cur, 0, sizeof(b->cur));
    b->cur_used = 0u;
}

void rxu_block_seal(rxu_block_t *b)
{
    /* Sealed blocks wait: the block stays open for the next record, and the
     * host's next acknowledgement seals it (rxu_block_flush()). */
    if (b != NULL && b->cur_used != 0u && b->count == 0u) {
        seal_now(b);
    }
}

void rxu_block_flush(rxu_block_t *b)
{
    if (b != NULL && b->cur_used != 0u && b->count < RXU_BLOCK_RING) {
        seal_now(b);
    }
}

bool rxu_block_put(rxu_block_t *b, const rxu_rec_t *rec)
{
    unsigned used;
    uint8_t flags;

    if (b == NULL || rec == NULL || rec->len == 0u
        || rec->len > RXU_REC_DATA_MAX) {
        return false;
    }
    if (b->cur_used + RXU_REC_HEAD + rec->len > RXU_BLOCK_BYTES) {
        rxu_block_flush(b);
        if (b->cur_used + RXU_REC_HEAD + rec->len > RXU_BLOCK_BYTES) {
            ++b->dropped;
            b->dropped_bytes += rec->len;
            b->drop_next = true;
            return false;
        }
    }
    used = b->cur_used;
    flags = rec->flags;
    if (b->drop_next) {
        flags |= RXU_F_DROP;
        b->drop_next = false;
    }
    b->cur[used] = rec->len;
    b->cur[used + 1u] = flags;
    b->cur[used + 2u] = (uint8_t)rec->stamp_us;
    b->cur[used + 3u] = (uint8_t)(rec->stamp_us >> 8);
    b->cur[used + 4u] = (uint8_t)(rec->stamp_us >> 16);
    b->cur[used + 5u] = (uint8_t)(rec->stamp_us >> 24);
    memcpy(&b->cur[used + RXU_REC_HEAD], rec->data, rec->len);
    b->cur_used = (uint8_t)(used + RXU_REC_HEAD + rec->len);
    return true;
}

uint16_t rxu_block_front(const rxu_block_t *b, uint16_t *regs)
{
    if (b == NULL || regs == NULL) {
        return 0u;
    }
    memset(regs, 0, RXU_BLOCK_REGS * sizeof(regs[0]));
    if (b->count == 0u) {
        return 0u;
    }
    regs[0] = b->seq[b->first];
    for (size_t i = 0u; i < RXU_BLOCK_BYTES / 2u; ++i) {
        const uint8_t *two = &b->ring[b->first][2u * i];

        regs[1u + i] = (uint16_t)(two[0] | ((uint16_t)two[1] << 8));
    }
    return regs[0];
}

bool rxu_block_ack(rxu_block_t *b, uint16_t seq)
{
    if (b == NULL) {
        return false;
    }
    if (b->count == 0u || seq != b->seq[b->first]) {
        ++b->stale_acks;
        return false;
    }
    b->first = (uint8_t)((b->first + 1u) % RXU_BLOCK_RING);
    --b->count;
    ++b->acked;
    return true;
}
