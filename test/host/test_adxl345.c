/**
 * @file
 * @brief The ADXL345's codec (shared/sense/adxl345.c): the set-up's writes, the
 *         SPI command byte, an axis from its bytes, FIFO_STATUS's entries and
 *         the self-test's limits, against the data sheet, Rev.
 *
 * G.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>

#include "greatest.h"

#include "adxl345.h"

TEST_CASE(the_setup_writes_measure_last_and_off_first)
{
    const adxl345_write_t *w = adxl345_setup();
    CHECK_EQ(w[0].reg, 0x2D);
    CHECK_EQ(w[0].val, 0x00);
    CHECK_EQ(w[ADXL345_SETUP_N - 1u].reg, 0x2D);
    CHECK_EQ(w[ADXL345_SETUP_N - 1u].val, 0x08);
    /* DATA_FORMAT: FULL_RES, ±16g, right-justified, 4-wire, INT active
     * high, self-test off. */
    CHECK_EQ(w[1].reg, 0x31);
    CHECK_EQ(w[1].val, 0x0B);
    /* BW_RATE: normal power, rate code 1111, 3,200Hz. */
    CHECK_EQ(w[2].reg, 0x2C);
    CHECK_EQ(w[2].val, 0x0F);
    /* FIFO_CTL: stream (10), trigger 0, 16 samples. */
    CHECK_EQ(w[3].reg, 0x38);
    CHECK_EQ(w[3].val, 0x90);
    /* Every interrupt on INT1, the watermark alone enabled. */
    CHECK_EQ(w[4].reg, 0x2F);
    CHECK_EQ(w[4].val, 0x00);
    CHECK_EQ(w[5].reg, 0x2E);
    CHECK_EQ(w[5].val, 0x02);
}

TEST_CASE(the_command_byte_sets_read_and_multiple)
{
    CHECK_EQ(adxl345_cmd(ADXL345_DEVID, true, false), 0x80);
    CHECK_EQ(adxl345_cmd(ADXL345_DATAX0, true, true), 0xF2);
    CHECK_EQ(adxl345_cmd(ADXL345_POWER_CTL, false, false), 0x2D);
    CHECK_EQ(adxl345_cmd(ADXL345_FIFO_STATUS, true, false), 0xB9);
    /* Only six address bits: a register past 0x3F is cut to them. */
    CHECK_EQ(adxl345_cmd(0x7F, false, false), 0x3F);
}

TEST_CASE(an_axis_reads_twos_complement_low_byte_first)
{
    const uint8_t zero[2] = { 0x00, 0x00 };
    const uint8_t one_g[2] = { 0x00, 0x01 };     /* 256 */
    const uint8_t minus1[2] = { 0xFF, 0xFF };
    const uint8_t top[2] = { 0xFF, 0x0F };       /* 4,095 */
    const uint8_t bottom[2] = { 0x00, 0xF0 };    /* -4,096 */
    CHECK_EQ(adxl345_axis(zero), 0);
    CHECK_EQ(adxl345_axis(one_g), 256);
    CHECK_EQ(adxl345_axis(minus1), -1);
    CHECK_EQ(adxl345_axis(top), ADXL345_COUNT_MAX);
    CHECK_EQ(adxl345_axis(bottom), ADXL345_COUNT_MIN);
}

TEST_CASE(fifo_status_entries_are_its_low_six_bits)
{
    CHECK_EQ(adxl345_entries(0x10), 16);
    CHECK_EQ(adxl345_entries(0x20), 32);
    CHECK_EQ(adxl345_entries(0x80 | 0x05), 5);   /* FIFO_TRIG set */
    CHECK_EQ(adxl345_entries(0x40 | 0x3F), 63);
}

TEST_CASE(the_self_test_limits_cover_2v0_to_3v6)
{
    /* Typical at 2.5V lies inside. */
    CHECK(adxl345_selftest_ok(200, -200, 300));
    /* The ends: Table 15 x Table 14 at 2.0V and at 3.6V. */
    CHECK(adxl345_selftest_ok(32, -32, 60));
    CHECK(adxl345_selftest_ok(1140, -1140, 1479));
    CHECK(!adxl345_selftest_ok(31, -200, 300));
    CHECK(!adxl345_selftest_ok(1141, -200, 300));
    CHECK(!adxl345_selftest_ok(200, -31, 300));
    CHECK(!adxl345_selftest_ok(200, -1141, 300));
    CHECK(!adxl345_selftest_ok(200, -200, 59));
    CHECK(!adxl345_selftest_ok(200, -200, 1480));
    /* No change at all: a part that does not move. */
    CHECK(!adxl345_selftest_ok(0, 0, 0));
}

/* A fake ADXL345 FIFO: entries waiting, the overrun bit, samples that
 * arrive while the host pops, an overrun forced before a given batch. */
typedef struct {
    int16_t next;        /* the next sample's value: a running count */
    unsigned entries;    /* in the FIFO */
    bool overrun;        /* INT_SOURCE bit 0 */
    unsigned arrive;     /* samples that arrive with each FIFO_STATUS read */
    int overrun_at;      /* the INT_SOURCE read that finds an overrun, -1 none */
    int src_reads;       /* INT_SOURCE reads so far */
    unsigned pops;       /* pops so far */
} fake_t;

static uint8_t fake_rd(void *ctx, uint8_t reg)
{
    fake_t *f = ctx;
    if (reg == ADXL345_INT_SOURCE) {
        if (f->src_reads++ == f->overrun_at) {
            /* The FIFO filled and overwrote: 40 samples lost. */
            f->overrun = true;
            f->next = (int16_t)(f->next + 40 + (int)f->entries);
            f->entries = 32u;
        }
        return (uint8_t)((f->entries >= 16u ? ADXL345_INT_WATERMARK : 0u)
                         | (f->overrun ? ADXL345_INT_OVERRUN : 0u));
    }
    if (reg == ADXL345_FIFO_STATUS) {
        f->entries += f->arrive;
        if (f->entries > 32u) {
            f->entries = 32u;
        }
        return (uint8_t)f->entries;
    }
    return 0u;
}

static int16_t fake_pop(void *ctx)
{
    fake_t *f = ctx;
    ++f->pops;
    if (f->entries == 0u) {
        return 0;
    }
    --f->entries;
    f->overrun = false;  /* cleared when the FIFO is read */
    return (int16_t)(f->next - (int16_t)f->entries - 1);
}

TEST_CASE(a_drain_takes_every_batch_in_order)
{
    fake_t f = { .next = 100, .entries = 16u, .arrive = 0u, .overrun_at = -1 };
    const adxl345_io_t io = { fake_rd, fake_pop, &f };
    int16_t x[ADXL345_DRAIN_MAX];
    adxl345_drain_t d = adxl345_drain(&io, x);
    CHECK_EQ(d.n, 16u);
    CHECK(!d.overrun);
    for (unsigned k = 0; k < d.n; ++k) {
        CHECK_EQ(x[k], 84 + (int)k);
    }
    /* Samples arriving while it pops: it reads FIFO_STATUS again and
     * takes them while they fill a watermark. */
    fake_t g = { .next = 0, .entries = 0u, .arrive = 16u, .overrun_at = -1 };
    const adxl345_io_t io2 = { fake_rd, fake_pop, &g };
    d = adxl345_drain(&io2, x);
    CHECK_EQ(d.n, ADXL345_DRAIN_ROUNDS * 16u);
    CHECK(!d.overrun);
    /* Nothing waiting: nothing taken. */
    fake_t e = { .overrun_at = -1 };
    const adxl345_io_t io3 = { fake_rd, fake_pop, &e };
    d = adxl345_drain(&io3, x);
    CHECK_EQ(d.n, 0u);
    CHECK_EQ(e.pops, 0u);
}

TEST_CASE(an_overrun_before_any_batch_stops_the_drain_there)
{
    int16_t x[ADXL345_DRAIN_MAX];
    /* Before the first batch: nothing valid; the FIFO is emptied so the
     * overrun clears. */
    fake_t f = { .next = 100, .entries = 20u, .overrun_at = 0 };
    const adxl345_io_t io = { fake_rd, fake_pop, &f };
    adxl345_drain_t d = adxl345_drain(&io, x);
    CHECK(d.overrun);
    CHECK_EQ(d.n, 0u);
    CHECK_EQ(f.entries, 0u);
    CHECK(!f.overrun);
    /* Before the second batch: the first batch stands, the rest is
     * dropped. */
    fake_t g = { .next = 0, .entries = 16u, .arrive = 16u, .overrun_at = 1 };
    const adxl345_io_t io2 = { fake_rd, fake_pop, &g };
    d = adxl345_drain(&io2, x);
    CHECK(d.overrun);
    CHECK_EQ(d.n, 32u);
    for (unsigned k = 1; k < d.n; ++k) {
        CHECK_EQ(x[k], x[k - 1] + 1);
    }
    CHECK_EQ(g.entries, 0u);
}

TEST_CASE(a_watermark_stamp_names_the_sample_count_it_belongs_to)
{
    adxl345_marks_t m;
    adxl345_marks_init(&m);
    uint32_t n = 0u;
    uint64_t t = 0u;
    CHECK(!adxl345_marks_take(&m, &n, &t));
    /* Idle: the FIFO filled to 16 after 0 popped: sample count 16. */
    adxl345_marks_isr(&m, 5000u);
    CHECK(adxl345_marks_take(&m, &n, &t));
    CHECK_EQ(n, 16u);
    CHECK_EQ(t, 5000u);
    CHECK(!adxl345_marks_take(&m, &n, &t));
    /* A watermark while the task pops: its count is not exact, no mark. */
    adxl345_marks_pop_begin(&m);
    adxl345_marks_isr(&m, 9000u);
    adxl345_marks_pop_end(&m, 16u);
    CHECK(!adxl345_marks_take(&m, &n, &t));
    /* After the pops are published, during the slow push and search of
     * the samples: the count includes them. */
    adxl345_marks_isr(&m, 10000u);
    CHECK(adxl345_marks_take(&m, &n, &t));
    CHECK_EQ(n, 32u);
    /* A pop ends with no samples; a dropped mark stays dropped. */
    adxl345_marks_pop_begin(&m);
    adxl345_marks_pop_end(&m, 0u);
    adxl345_marks_isr(&m, 11000u);
    adxl345_marks_drop(&m);
    CHECK(!adxl345_marks_take(&m, &n, &t));
    CHECK_EQ(adxl345_marks_popped(&m), 16u);
    /* NULL outputs are allowed. */
    adxl345_marks_isr(&m, 12000u);
    CHECK(adxl345_marks_take(&m, NULL, NULL));
}

int main(void)
{
    RUN(the_setup_writes_measure_last_and_off_first);
    RUN(the_command_byte_sets_read_and_multiple);
    RUN(an_axis_reads_twos_complement_low_byte_first);
    RUN(fifo_status_entries_are_its_low_six_bits);
    RUN(the_self_test_limits_cover_2v0_to_3v6);
    RUN(a_drain_takes_every_batch_in_order);
    RUN(an_overrun_before_any_batch_stops_the_drain_there);
    RUN(a_watermark_stamp_names_the_sample_count_it_belongs_to);
    return test_summary("adxl345");
}
