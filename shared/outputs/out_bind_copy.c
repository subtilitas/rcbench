/**
 * @file
 * @brief COPY S.BUS: the pins that carry the pulse of one channel of the
 *        S.BUS line, and what the binding keeps for them.
 *
 * See out_bind.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_bind.h"

#include <stddef.h>

#include "link_pages_outputs.h"

/**
 * @brief Whether bit @p i of @p set is set; false past the set's 32 bits.
 * @param set 32 bits
 * @param i the bit
 * @return true when it is set
 */
static bool has_bit(uint32_t set, uint8_t i)
{
    return i < 32u && (set & ((uint32_t)1u << i)) != 0u;
}

bool outbind_has_sbus(const outbind_t *b)
{
    return b != NULL && (b->pins[OUTBIND_PROTO_SBUS]
                         | b->pins[OUTBIND_PROTO_SBUS + 1u]) != 0u;
}

bool outbind_proto_offered_in(const outbind_t *b, uint8_t proto)
{
    if (b == NULL || !outbind_proto_offered(proto)) {
        return false;
    }
    return proto != OUTBIND_PROTO_COPY || outbind_has_sbus(b);
}

uint8_t outbind_copy_ch(const outbind_t *b, uint8_t index)
{
    if (b == NULL || index >= OUTBIND_PINS
        || !has_bit(b->pins[OUTBIND_PROTO_COPY], index)) {
        return 0u;
    }
    const uint8_t ch = b->copy_ch[index];
    return (ch >= 1u && ch <= OUTBIND_COPY_CHANNELS) ? ch : 0u;
}

uint8_t outbind_copy_user(const outbind_t *b, uint8_t ch)
{
    for (uint8_t i = 0; b != NULL && i < OUTBIND_PINS; ++i) {
        if (outbind_copy_ch(b, i) == ch && ch != 0u) {
            return i;
        }
    }
    return (uint8_t)OUTBIND_PINS;
}

bool outbind_set_copy_ch(outbind_t *b, uint8_t index, uint8_t ch)
{
    if (b == NULL || index >= OUTBIND_PINS || ch < 1u
        || ch > OUTBIND_COPY_CHANNELS
        || !has_bit(b->pins[OUTBIND_PROTO_COPY], index)) {
        return false;
    }
    const uint8_t user = outbind_copy_user(b, ch);
    if (user != OUTBIND_PINS && user != index) {
        return false;
    }
    b->copy_ch[index] = ch;
    return true;
}

void outbind_copy_settle(outbind_t *b)
{
    if (b == NULL) {
        return;
    }
    if (!outbind_has_sbus(b)) {
        b->pins[OUTBIND_PROTO_COPY] = 0u;
    }
    uint16_t used = 0u;                 /* bit n: channel n + 1 is taken */
    for (uint8_t i = 0; i < OUTBIND_PINS; ++i) {
        const uint8_t ch = b->copy_ch[i];
        const bool keep = has_bit(b->pins[OUTBIND_PROTO_COPY], i)
                          && ch >= 1u && ch <= OUTBIND_COPY_CHANNELS
                          && (used & (uint16_t)(1u << (ch - 1u))) == 0u;
        if (keep) {
            used |= (uint16_t)(1u << (ch - 1u));
        } else {
            b->copy_ch[i] = 0u;
        }
    }
    for (uint8_t i = 0; i < OUTBIND_PINS; ++i) {
        if (!has_bit(b->pins[OUTBIND_PROTO_COPY], i) || b->copy_ch[i] != 0u) {
            continue;
        }
        uint8_t ch = 0u;
        while (ch < OUTBIND_COPY_CHANNELS
               && (used & (uint16_t)(1u << ch)) != 0u) {
            ++ch;
        }
        if (ch == OUTBIND_COPY_CHANNELS) {
            b->pins[OUTBIND_PROTO_COPY] &= ~((uint32_t)1u << i);
            continue;                   /* all 8 channels copied already */
        }
        used |= (uint16_t)(1u << ch);
        b->copy_ch[i] = (uint8_t)(ch + 1u);
    }
}

uint8_t outbind_sbus_first(const outbind_t *b)
{
    if (b == NULL || !outbind_has_sbus(b)) {
        return 0xFFu;
    }
    const outbind_proto_t *protos = outbind_protos();
    uint8_t channel = 0u;
    const uint8_t cells = outbind_cell_count(b->board);
    for (uint8_t c = 0; c < cells; ++c) {
        const uint8_t g = outbind_group_of(b, outbind_cell_index(b->board, c));
        if (g == 0u || g == OUTBIND_PROTO_COPY) {
            continue;
        }
        if (g == OUTBIND_PROTO_SBUS || g == OUTBIND_PROTO_SBUS + 1u) {
            return channel;
        }
        channel = (uint8_t)(channel + protos[g].channels);
    }
    return 0xFFu;
}

bool outbind_page_sbus_run(const uint16_t *regs, uint8_t *first,
                           uint8_t *count)
{
    for (unsigned slot = 0; regs != NULL && slot < LINK_OUT_SLOTS; ++slot) {
        const uint16_t *r = &regs[(size_t)slot * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_SBUS) {
            *first = LINK_OS_FIRST(r[LINK_OS_RANGE]);
            *count = LINK_OS_CHANNELS(r[LINK_OS_RANGE]);
            return true;
        }
    }
    return false;
}

bool outbind_slot_is_copy(const uint16_t *r, uint8_t first, uint8_t count)
{
    const unsigned at = LINK_OS_FIRST(r[LINK_OS_RANGE]);
    return r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_PWM
           && LINK_OS_CHANNELS(r[LINK_OS_RANGE]) == 1u && at >= first
           && at < (unsigned)first + count;
}
