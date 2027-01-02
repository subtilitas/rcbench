/**
 * @file
 * @brief The line formats, the divider and the words of the telemetry line;
 *        see btl_form.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "btl_form.h"

/** @brief The table, in btl_form_id_t order. */
static const btl_form_t k_form[BTL_FORMS] = {
    [BTL_57600_8N1_INV]  = { 57600u,  8u, BTL_PARITY_NONE, 1u, true },
    [BTL_19200_8N1]      = { 19200u,  8u, BTL_PARITY_NONE, 1u, false },
    [BTL_125000_8N1]     = { 125000u, 8u, BTL_PARITY_NONE, 1u, false },
    [BTL_9600_9O2]       = { 9600u,   9u, BTL_PARITY_ODD,  2u, false },
    [BTL_100000_8E2_INV] = { 100000u, 8u, BTL_PARITY_EVEN, 2u, true },
};

/**
 * @brief Whether a format has a parity bit.
 * @param form the format
 * @return 1 or 0, as a count of bits
 */
static unsigned parity_bits(const btl_form_t *form)
{
    return form->parity != (uint8_t)BTL_PARITY_NONE ? 1u : 0u;
}

/**
 * @brief The parity bit of some data.
 * @param form the format, with a parity bit
 * @param data the data bits
 * @return 0 or 1
 */
static unsigned parity_of(const btl_form_t *form, unsigned data)
{
    unsigned odd = form->parity == (uint8_t)BTL_PARITY_ODD ? 1u : 0u;

    for (; data != 0u; data >>= 1) {
        odd ^= data & 1u;
    }
    return odd;
}

const btl_form_t *btl_form(unsigned id)
{
    return id < (unsigned)BTL_FORMS ? &k_form[id] : NULL;
}

unsigned btl_char_bits(const btl_form_t *form)
{
    return 1u + form->data + parity_bits(form) + form->stop;
}

uint32_t btl_chars_us(const btl_form_t *form, unsigned n)
{
    return (uint32_t)(((uint64_t)n * btl_char_bits(form) * 1000000u
                       + form->baud - 1u) / form->baud);
}

bool btl_clock(uint32_t sys_hz, const btl_form_t *form, btl_clock_t *out)
{
    if (form == NULL || out == NULL || sys_hz == 0u) {
        return false;
    }
    const uint64_t den = (uint64_t)form->baud * BTL_CYCLES_PER_BIT;
    const uint64_t want = (uint64_t)sys_hz * 256u;
    const uint64_t div256 = (want + den / 2u) / den;
    const uint64_t got = div256 * den;
    const uint64_t err = got > want ? got - want : want - got;

    if (div256 < (uint64_t)BTL_MIN_DIV * 256u) {
        return false;
    }
    out->div256 = (uint32_t)div256;
    out->err_ppm = (uint32_t)((err * 1000000u + want - 1u) / want);
    return true;
}

unsigned btl_stream(const btl_form_t *form, const uint16_t *chars, unsigned n,
                    uint32_t words[BTL_TX_WORDS])
{
    if (form == NULL || chars == NULL || words == NULL || n == 0u
        || n > BTL_TX_MAX) {
        return 0u;
    }
    const unsigned len = btl_char_bits(form);
    const unsigned bits = 1u + n * len;
    const unsigned total = 1u + (bits + 31u) / 32u;
    unsigned at = 1u;

    for (unsigned i = 1u; i < total; ++i) {
        words[i] = 0u;
    }
    words[0] = bits - 1u;
    words[1] = 1u;                              /* the idle bit */
    for (unsigned c = 0u; c < n; ++c) {
        const unsigned data = chars[c] & ((1u << form->data) - 1u);
        /* The start bit is the 0 in front. */
        uint32_t ch = data << 1;

        if (parity_bits(form) != 0u) {
            ch |= parity_of(form, data) << (1u + form->data);
        }
        ch |= ((1u << form->stop) - 1u)
              << (1u + form->data + parity_bits(form));
        for (unsigned b = 0u; b < len; ++b, ++at) {
            words[1u + at / 32u] |= ((ch >> b) & 1u) << (at % 32u);
        }
    }
    return total;
}

unsigned btl_count(const btl_form_t *form)
{
    return form->data + parity_bits(form) - 1u;
}

unsigned btl_push_bits(const btl_form_t *form)
{
    return btl_count(form) + 2u;
}

btl_char_t btl_decode(const btl_form_t *form, uint32_t word)
{
    const unsigned n = btl_push_bits(form);
    const uint32_t bits = word >> (32u - n);
    const unsigned data = bits & ((1u << form->data) - 1u);
    const btl_char_t c = {
        .value = (uint16_t)data,
        .parity = parity_bits(form) != 0u
                  && ((bits >> form->data) & 1u) != parity_of(form, data),
        .framing = (word >> 31) == 0u,
    };

    return c;
}
