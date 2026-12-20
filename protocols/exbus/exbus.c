/**
 * @file
 * @brief EX Bus packet decoder and encoder.  See exbus.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "exbus.h"

#include <string.h>

uint16_t exbus_crc16(uint16_t crc, uint8_t data)
{
    uint8_t d = (uint8_t)(data ^ (uint8_t)(crc & 0xFFu));

    d = (uint8_t)(d ^ (uint8_t)(d << 4));
    return (uint16_t)((((uint16_t)d << 8) | ((crc & 0xFF00u) >> 8))
                      ^ (uint16_t)(d >> 4) ^ (uint16_t)((uint16_t)d << 3));
}

uint16_t exbus_to_us(uint16_t counts)
{
    return (uint16_t)(((uint32_t)counts + 4u) / 8u);
}

uint16_t exbus_from_us(uint16_t us)
{
    return us > 8191u ? 65535u : (uint16_t)(us * 8u);
}

void exbus_decoder_reset(exbus_decoder_t *d)
{
    if (d != NULL) {
        memset(d, 0, sizeof(*d));
    }
}

/**
 * @brief Drops the first held byte and counts it.
 * @param d The decoder.
 */
static void drop_first(exbus_decoder_t *d)
{
    --d->len;
    memmove(d->buf, d->buf + 1, d->len);
    ++d->resyncs;
}

/**
 * @brief Whether the data blocks of a packet fill it exactly.
 * @param b   The packet's bytes.
 * @param len Its length.
 * @return true when block after block ends on the first byte of the CRC.
 */
static bool blocks_fill(const uint8_t *b, unsigned len)
{
    unsigned at = 4u;

    while (at + 2u <= len - 2u) {
        at += 2u + b[at + 1u];
    }
    return at == len - 2u;
}

/**
 * @brief The CRC of the first @p n bytes of @p b, low byte first on the wire.
 * @param b The bytes.
 * @param n How many.
 * @return The register.
 */
static uint16_t crc_of(const uint8_t *b, unsigned n)
{
    uint16_t crc = 0u;

    for (unsigned i = 0u; i < n; ++i) {
        crc = exbus_crc16(crc, b[i]);
    }
    return crc;
}

bool exbus_decode_byte(exbus_decoder_t *d, uint8_t byte, exbus_packet_t *out)
{
    if (d == NULL) {
        return false;
    }
    d->buf[d->len++] = byte;
    while (d->len > 0u) {
        unsigned total;

        if (d->buf[0] != EXBUS_HEAD_CHANNELS && d->buf[0] != EXBUS_HEAD_REQUEST) {
            drop_first(d);
            continue;
        }
        if (d->len >= 2u && d->buf[1] != EXBUS_KIND_ANSWER
            && d->buf[1] != EXBUS_KIND_NO_ANSWER) {
            drop_first(d);
            continue;
        }
        if (d->len < 3u) {
            break;
        }
        total = d->buf[2];
        if (total < EXBUS_LEN_MIN || total > EXBUS_LEN_MAX) {
            drop_first(d);
            continue;
        }
        if (d->len < total) {
            break;
        }
        {
            const uint16_t crc = crc_of(d->buf, total - 2u);
            const uint16_t got = (uint16_t)(d->buf[total - 2u]
                                            | ((unsigned)d->buf[total - 1u] << 8));

            if (crc != got) {
                ++d->bad_crc;
                drop_first(d);
                continue;
            }
        }
        if (!blocks_fill(d->buf, total)) {
            ++d->bad_form;
            drop_first(d);
            continue;
        }
        if (out != NULL) {
            memset(out, 0, sizeof(*out));
            out->len = (uint8_t)total;
            memcpy(out->bytes, d->buf, total);
        }
        ++d->packets;
        d->len = (uint8_t)(d->len - total);
        memmove(d->buf, d->buf + total, d->len);
        return true;
    }
    return false;
}

const uint8_t *exbus_block(const exbus_packet_t *p, uint8_t data_id,
                           uint8_t *len)
{
    unsigned at = 4u;

    if (p == NULL || p->len < EXBUS_LEN_MIN) {
        return NULL;
    }
    while (at + 2u <= (unsigned)p->len - 2u) {
        const unsigned n = p->bytes[at + 1u];

        if (at + 2u + n > (unsigned)p->len - 2u) {
            return NULL;
        }
        if (p->bytes[at] == data_id) {
            if (len != NULL) {
                *len = (uint8_t)n;
            }
            return &p->bytes[at + 2u];
        }
        at += 2u + n;
    }
    return NULL;
}

unsigned exbus_channels(const exbus_packet_t *p, uint16_t *counts,
                        unsigned max)
{
    uint8_t n = 0u;
    const uint8_t *b = exbus_block(p, EXBUS_ID_CHANNELS, &n);
    const unsigned ch = n / 2u;

    if (b == NULL) {
        return 0u;
    }
    for (size_t i = 0u; i < ch && i < max && counts != NULL; ++i) {
        counts[i] = (uint16_t)(b[2u * i] | ((unsigned)b[2u * i + 1u] << 8));
    }
    return ch;
}

size_t exbus_encode(uint8_t head0, uint8_t head1, uint8_t id, uint8_t data_id,
                    const uint8_t *blk, size_t blk_len, uint8_t *out,
                    size_t cap)
{
    size_t total;
    uint16_t crc;

    /* The length is held against the room before the packet's 8 bytes of
     * overhead are added to it: 8 + SIZE_MAX would wrap to 7. */
    if (blk_len > (size_t)EXBUS_LEN_MAX - 8u) {
        return 0u;
    }
    total = 8u + blk_len;
    if (out == NULL || (head0 != EXBUS_HEAD_CHANNELS && head0 != EXBUS_HEAD_REQUEST)
        || (head1 != EXBUS_KIND_ANSWER && head1 != EXBUS_KIND_NO_ANSWER)
        || total > EXBUS_LEN_MAX || cap < total
        || (blk == NULL && blk_len != 0u)) {
        return 0u;
    }
    out[0] = head0;
    out[1] = head1;
    out[2] = (uint8_t)total;
    out[3] = id;
    out[4] = data_id;
    out[5] = (uint8_t)blk_len;
    if (blk_len != 0u) {
        memcpy(out + 6, blk, blk_len);
    }
    crc = crc_of(out, (unsigned)total - 2u);
    out[total - 2u] = (uint8_t)(crc & 0xFFu);
    out[total - 1u] = (uint8_t)(crc >> 8);
    return total;
}

size_t exbus_encode_channels(uint8_t head1, uint8_t id, const uint16_t *counts,
                             unsigned n, uint8_t *out, size_t cap)
{
    uint8_t blk[2u * EXBUS_CH_MAX];

    if (n > EXBUS_CH_MAX || (counts == NULL && n != 0u)) {
        return 0u;
    }
    for (size_t i = 0u; i < n; ++i) {
        blk[2u * i] = (uint8_t)(counts[i] & 0xFFu);
        blk[2u * i + 1u] = (uint8_t)(counts[i] >> 8);
    }
    return exbus_encode(EXBUS_HEAD_CHANNELS, head1, id, EXBUS_ID_CHANNELS, blk,
                        (size_t)2u * n, out, cap);
}
