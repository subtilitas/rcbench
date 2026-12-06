/**
 * @file
 * @brief The ADXL345 over SPI (adxl345.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "adxl345.h"

#include <stddef.h>

/** @brief The set-up (adxl345.h). */
static const adxl345_write_t k_setup[ADXL345_SETUP_N] = {
    { ADXL345_POWER_CTL, 0x00u },
    { ADXL345_DATA_FORMAT, ADXL345_FULL_RES | ADXL345_RANGE_16G },
    { ADXL345_BW_RATE, ADXL345_RATE_3200 },
    { ADXL345_FIFO_CTL, ADXL345_FIFO_STREAM | ADXL345_WATERMARK },
    { ADXL345_INT_MAP, 0x00u },
    { ADXL345_INT_ENABLE, ADXL345_INT_WATERMARK },
    { ADXL345_POWER_CTL, ADXL345_MEASURE },
};

_Static_assert(ADXL345_WATERMARK > 0u && ADXL345_WATERMARK < ADXL345_FIFO_DEPTH,
               "the watermark leaves room before the FIFO is full");

const adxl345_write_t *adxl345_setup(void)
{
    return k_setup;
}

uint8_t adxl345_cmd(uint8_t reg, bool read, bool multi)
{
    return (uint8_t)((reg & 0x3Fu) | (read ? ADXL345_SPI_READ : 0u)
                     | (multi ? ADXL345_SPI_MULTI : 0u));
}

int16_t adxl345_axis(const uint8_t b[2])
{
    return (int16_t)(uint16_t)((uint16_t)b[0] | ((uint16_t)b[1] << 8));
}

uint8_t adxl345_entries(uint8_t status)
{
    return (uint8_t)(status & ADXL345_ENTRIES_MASK);
}

bool adxl345_selftest_ok(int32_t dx, int32_t dy, int32_t dz)
{
    /* Table 15 (2.5V): X 50 to 540, Y -540 to -50, Z 75 to 875 counts;
     * x 0.64 / 2.11 (X, Y) and x 0.8 / 1.69 (Z), rounded outwards. */
    return dx >= 32 && dx <= 1140 && dy >= -1140 && dy <= -32
           && dz >= 60 && dz <= 1479;
}

adxl345_drain_t adxl345_drain(const adxl345_io_t *io, int16_t *x)
{
    adxl345_drain_t d = { 0u, false };
    for (unsigned round = 0; round < ADXL345_DRAIN_ROUNDS; ++round) {
        const bool lost = (io->rd(io->ctx, ADXL345_INT_SOURCE) & ADXL345_INT_OVERRUN) != 0u;
        const uint8_t e = adxl345_entries(io->rd(io->ctx, ADXL345_FIFO_STATUS));
        const uint8_t take = e > ADXL345_FIFO_DEPTH ? ADXL345_FIFO_DEPTH : e;
        if (lost) {
            for (unsigned k = 0; k < take; ++k) {
                (void)io->pop_x(io->ctx);
            }
            d.overrun = true;
            return d;
        }
        for (unsigned k = 0; k < take; ++k) {
            x[d.n++] = io->pop_x(io->ctx);
        }
        if (take < ADXL345_WATERMARK) {
            break;
        }
    }
    return d;
}

void adxl345_marks_init(adxl345_marks_t *m)
{
    m->popped = 0u;
    m->popping = false;
    m->ok = false;
    m->n = 0u;
    m->t = 0u;
}

void adxl345_marks_isr(adxl345_marks_t *m, uint64_t t)
{
    m->t = t;
    m->n = m->popped + ADXL345_WATERMARK;
    m->ok = !m->popping;
}

void adxl345_marks_pop_begin(adxl345_marks_t *m)
{
    m->popping = true;
}

void adxl345_marks_pop_end(adxl345_marks_t *m, uint32_t n)
{
    m->popped += n;
    m->popping = false;
}

bool adxl345_marks_take(adxl345_marks_t *m, uint32_t *n, uint64_t *t)
{
    const bool ok = m->ok;
    if (n != NULL) {
        *n = m->n;
    }
    if (t != NULL) {
        *t = m->t;
    }
    m->ok = false;
    return ok;
}

void adxl345_marks_drop(adxl345_marks_t *m)
{
    m->ok = false;
}

uint32_t adxl345_marks_popped(const adxl345_marks_t *m)
{
    return m->popped;
}
