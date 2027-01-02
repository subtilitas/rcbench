/**
 * @file
 * @brief The poll and the answer of S.Port; see sport.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sport.h"

/** @brief The sum of a whole frame, the check byte included. */
#define SUM_WHOLE 0xFFu

/**
 * @brief A bit of a number.
 * @param v where the bit is read
 * @param n which one, 0 the lowest
 * @return 0 or 1
 */
static unsigned bit(unsigned v, unsigned n)
{
    return (v >> n) & 1u;
}

/**
 * @brief The running sum with a byte added: the carry goes back into the low
 *        bits.
 * @param sum  the sum so far, 0 to 255
 * @param byte what is added, 0 to 255
 * @return the new sum, 0 to 255
 */
static unsigned sum_add(unsigned sum, uint8_t byte)
{
    sum += byte;
    return (sum + (sum >> 8)) & 0xFFu;
}

bool sport_id_byte(uint8_t id, uint8_t *out)
{
    if (id >= SPORT_IDS || out == NULL) {
        return false;
    }
    const unsigned check = (bit(id, 0u) ^ bit(id, 1u) ^ bit(id, 2u))
                           | ((bit(id, 2u) ^ bit(id, 3u) ^ bit(id, 4u)) << 1)
                           | ((bit(id, 0u) ^ bit(id, 2u) ^ bit(id, 4u)) << 2);

    *out = (uint8_t)(id | (check << 5));
    return true;
}

bool sport_id_of(uint8_t byte, uint8_t *id)
{
    const uint8_t low = byte & 0x1Fu;
    uint8_t want;

    if (id == NULL || !sport_id_byte(low, &want) || want != byte) {
        return false;
    }
    *id = low;
    return true;
}

bool sport_poll(uint8_t id, uint8_t out[SPORT_POLL_BYTES])
{
    if (out == NULL || !sport_id_byte(id, &out[1])) {
        return false;
    }
    out[0] = SPORT_START;
    return true;
}

void sport_rx_start(sport_rx_t *rx)
{
    if (rx != NULL) {
        *rx = (sport_rx_t){ 0 };
    }
}

/**
 * @brief What the 8 bytes of a frame come to.
 * @param rx  the frame, whole
 * @param out takes the value
 * @return SPORT_VALUE and the like: what the frame holds or what is wrong with
 *         it
 */
static sport_result_t judge(const sport_rx_t *rx, sport_value_t *out)
{
    const uint8_t *b = rx->byte;
    unsigned sum = 0u;

    for (unsigned i = 0u; i < SPORT_FRAME_BYTES; ++i) {
        sum = sum_add(sum, b[i]);
    }
    if (sum != SUM_WHOLE) {
        return SPORT_BAD_SUM;
    }
    if (b[0] == SPORT_TYPE_EMPTY) {
        return SPORT_EMPTY;
    }
    if (b[0] != SPORT_TYPE_VALUE) {
        return SPORT_OTHER;
    }
    out->id = (uint16_t)(b[1] | ((unsigned)b[2] << 8));
    out->value = b[3] | ((uint32_t)b[4] << 8) | ((uint32_t)b[5] << 16)
                 | ((uint32_t)b[6] << 24);
    return SPORT_VALUE;
}

sport_result_t sport_rx_feed(sport_rx_t *rx, uint8_t byte, sport_value_t *out)
{
    if (rx == NULL || out == NULL || rx->over) {
        return SPORT_MORE;
    }
    if (byte == SPORT_START) {
        rx->over = true;
        return SPORT_BAD_FORM;
    }
    if (rx->stuffed) {
        rx->stuffed = false;
        byte ^= SPORT_STUFF_XOR;
        if (byte != SPORT_START && byte != SPORT_STUFF) {
            rx->over = true;
            return SPORT_BAD_FORM;
        }
    } else if (byte == SPORT_STUFF) {
        rx->stuffed = true;
        return SPORT_MORE;
    }
    rx->byte[rx->n++] = byte;
    if (rx->n < SPORT_FRAME_BYTES) {
        return SPORT_MORE;
    }
    rx->over = true;
    return judge(rx, out);
}

sport_kind_t sport_kind(uint16_t id)
{
    switch (id & (uint16_t)~SPORT_DATA_INSTANCE) {
    case SPORT_DATA_CURRENT:
        return SPORT_KIND_CURRENT;
    case SPORT_DATA_VOLTAGE:
        return SPORT_KIND_VOLTAGE;
    default:
        return SPORT_KIND_OTHER;
    }
}

bool sport_current_ca(const sport_value_t *v, int16_t *ca)
{
    if (v == NULL || ca == NULL || sport_kind(v->id) != SPORT_KIND_CURRENT) {
        return false;
    }
    const int64_t tenths = v->value < 0x80000000u
                               ? (int64_t)v->value
                               : (int64_t)v->value - 0x100000000ll;
    const int64_t got = tenths * 10;

    if (got > INT16_MAX || got < INT16_MIN) {
        return false;
    }
    *ca = (int16_t)got;
    return true;
}

bool sport_voltage_cv(const sport_value_t *v, uint16_t *cv)
{
    if (v == NULL || cv == NULL || sport_kind(v->id) != SPORT_KIND_VOLTAGE
        || v->value > UINT16_MAX) {
        return false;
    }
    *cv = (uint16_t)v->value;
    return true;
}

size_t sport_answer(uint8_t type, uint16_t id, uint32_t value,
                    uint8_t out[SPORT_ANSWER_MAX])
{
    const uint8_t raw[SPORT_FRAME_BYTES - 1u] = {
        type, (uint8_t)id, (uint8_t)(id >> 8), (uint8_t)value,
        (uint8_t)(value >> 8), (uint8_t)(value >> 16), (uint8_t)(value >> 24),
    };
    unsigned sum = 0u;
    size_t n = 0u;

    for (unsigned i = 0u; i < SPORT_FRAME_BYTES; ++i) {
        const uint8_t b = i < sizeof(raw) ? raw[i]
                                          : (uint8_t)(SUM_WHOLE - sum);

        sum = sum_add(sum, b);
        if (i > 0u && (b == SPORT_START || b == SPORT_STUFF)) {
            out[n++] = SPORT_STUFF;
            out[n++] = (uint8_t)(b ^ SPORT_STUFF_XOR);
        } else {
            out[n++] = b;
        }
    }
    return n;
}
