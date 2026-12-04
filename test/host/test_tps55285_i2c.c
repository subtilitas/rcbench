/**
 * @file test_tps55285_i2c.c
 * @brief The I2C event adapter of the TPS55285 target model
 *        (protocols/tps55285/tps55285_i2c.c).
 *
 * Under test, with the event sequences an RP2350 I2C block in target mode
 * reports: single and multi-byte writes; a write, repeated START and read
 * (register read); a current-address read after STOP; a read, repeated
 * START and read that continues the address; a read, repeated START and
 * write; the VREF low byte committed at STOP and not at a repeated START;
 * an undefined register address ACKed and counted, its bytes dropped and
 * its reads 00h; EN low: every write byte counted and dropped, each read
 * segment counted and FFh returned; a STOP with no byte (an address
 * probe) leaves the model alone; a STOP after a repeated START to the
 * other target ends both transactions, after the bytes still waiting in
 * the other block's FIFO; EN low mid-read, then a fresh
 * read; a byte without the first-byte flag after
 * STOP opens a segment; STATUS cleared by the read; NULL arguments; the
 * counter stops at UINT32_MAX.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "tps55285.h"
#include "tps55285_i2c.h"
#include "tps55285_target.h"

/** @brief A model at reset, power-on, no strap, and its adapter. */
typedef struct {
    tps55285_target_t t; /**< model */
    tps55285_i2c_t    a; /**< adapter under test */
} rig_t;

/** @brief Fresh rig: model at its reset values, adapter idle. */
static void fresh(rig_t *r)
{
    tps55285_target_init(&r->t, false, TPS55285_START_POWER_ON);
    tps55285_i2c_init(&r->a, &r->t);
    (void)tps55285_target_take(&r->t);
}

/** @brief Write @p n bytes to register @p reg in one transaction. */
static void write_regs(rig_t *r, uint8_t reg, const uint8_t *v, unsigned n)
{
    tps55285_i2c_rx(&r->a, reg, true);
    for (unsigned i = 0; i < n; ++i) {
        tps55285_i2c_rx(&r->a, v[i], false);
    }
    tps55285_i2c_stop(&r->a);
}

TEST_CASE(single_byte_write)
{
    rig_t r;
    fresh(&r);
    const uint8_t v = 0x80u; /* OE */
    write_regs(&r, TPS55285_REG_MODE, &v, 1);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_MODE), 0x80);
    CHECK_EQ(tps55285_target_take(&r.t), TPS55285_CHG_MODE);
    CHECK_EQ(r.a.acked, 0);
    CHECK(!r.a.open);
}

TEST_CASE(multi_byte_write_moves_the_address)
{
    rig_t r;
    fresh(&r);
    const uint8_t v[3] = {0x80u, 0x07u, 0x8Au}; /* VREF 780h, IOUT 8Ah */
    write_regs(&r, TPS55285_REG_REF_LSB, v, 3);
    CHECK_EQ(r.t.vref, 0x780);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_IOUT_LIMIT), 0x8A);
    CHECK_EQ(tps55285_target_take(&r.t),
             TPS55285_CHG_VREF | TPS55285_CHG_IOUT_LIMIT);
}

TEST_CASE(write_restart_read_returns_the_register)
{
    rig_t r;
    fresh(&r);
    tps55285_i2c_rx(&r.a, TPS55285_REG_VOUT_FS, true);
    tps55285_i2c_restart(&r.a);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0x03); /* VOUT_FS reset value */
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0xF0); /* CDC follows */
    tps55285_i2c_stop(&r.a);
    CHECK(!r.a.open);
    CHECK_EQ(r.t.bus, TPS55285_BUS_IDLE);
}

TEST_CASE(current_address_read_after_stop)
{
    rig_t r;
    fresh(&r);
    const uint8_t v = 0x20u;
    write_regs(&r, TPS55285_REG_MODE, &v, 1); /* address now 07h */
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0x01);    /* STATUS: buck */
    tps55285_i2c_stop(&r.a);
}

TEST_CASE(read_restart_read_continues_the_address)
{
    rig_t r;
    fresh(&r);
    tps55285_i2c_rx(&r.a, TPS55285_REG_REF_LSB, true);
    tps55285_i2c_restart(&r.a);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0xA4);
    tps55285_i2c_restart(&r.a);
    CHECK_EQ(r.t.bus, TPS55285_BUS_READ);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0x01); /* REF_MSB */
    CHECK(!r.a.restarted);
    tps55285_i2c_stop(&r.a);
}

TEST_CASE(read_restart_write_opens_a_write)
{
    rig_t r;
    fresh(&r);
    tps55285_i2c_rx(&r.a, TPS55285_REG_CDC, true);
    tps55285_i2c_restart(&r.a);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0xF0);
    tps55285_i2c_restart(&r.a);
    tps55285_i2c_rx(&r.a, TPS55285_REG_CDC, true);
    tps55285_i2c_rx(&r.a, 0x05u, false);
    tps55285_i2c_stop(&r.a);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_CDC), 0x05);
    CHECK(!r.a.reading);
}

TEST_CASE(vref_low_byte_commits_at_stop_not_at_restart)
{
    rig_t r;
    fresh(&r);
    tps55285_i2c_rx(&r.a, TPS55285_REG_REF_LSB, true);
    tps55285_i2c_rx(&r.a, 0x10u, false);
    tps55285_i2c_restart(&r.a);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0x01); /* REF_MSB, address moved on */
    CHECK_EQ(r.t.vref, 0x1A4);             /* not yet committed */
    tps55285_i2c_stop(&r.a);
    CHECK_EQ(r.t.vref, 0x110);
    CHECK_EQ(tps55285_target_take(&r.t), TPS55285_CHG_VREF);
}

TEST_CASE(undefined_address_is_acked_counted_and_dropped)
{
    rig_t r;
    fresh(&r);
    const uint8_t v[2] = {0x55u, 0xAAu};
    write_regs(&r, 0x08u, v, 2);
    /* a TPS55285 NACKs the address byte and ignores the rest */
    CHECK_EQ(r.a.acked, 3);
    CHECK_EQ(tps55285_target_take(&r.t), 0);
    for (uint8_t a = 0; a < TPS55285_CFG_REGS; ++a) {
        CHECK_EQ(tps55285_target_reg(&r.t, a), tps55285_reset_value(a));
    }
    /* a read there returns 00h */
    tps55285_i2c_rx(&r.a, 0xFFu, true);
    tps55285_i2c_restart(&r.a);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0x00);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0xA4); /* FFh wraps to 00h */
    tps55285_i2c_stop(&r.a);
    CHECK_EQ(r.a.acked, 4);
}

TEST_CASE(write_to_status_is_acked_and_changes_nothing)
{
    rig_t r;
    fresh(&r);
    const uint8_t v = 0xF0u;
    write_regs(&r, TPS55285_REG_STATUS, &v, 1);
    CHECK_EQ(r.a.acked, 0);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_STATUS), 0x01);
}

TEST_CASE(en_low_counts_and_drops_every_byte)
{
    rig_t r;
    fresh(&r);
    tps55285_target_set_en(&r.t, false);
    const uint8_t v = 0x80u;
    write_regs(&r, TPS55285_REG_MODE, &v, 1);
    CHECK_EQ(r.a.acked, 2);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_MODE), 0x20);
    /* a read segment: counted once, every byte FFh */
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0xFF);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0xFF);
    tps55285_i2c_stop(&r.a);
    CHECK_EQ(r.a.acked, 3);
    /* EN high again: the next transaction works */
    tps55285_target_set_en(&r.t, true);
    write_regs(&r, TPS55285_REG_MODE, &v, 1);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_MODE), 0x80);
    CHECK_EQ(r.a.acked, 3);
}

TEST_CASE(stop_without_bytes_leaves_the_model_alone)
{
    rig_t r;
    fresh(&r);
    /* an address probe: the block reports the STOP and no byte */
    tps55285_i2c_stop(&r.a);
    CHECK(!r.a.open);
    CHECK_EQ(r.t.bus, TPS55285_BUS_IDLE);
    CHECK_EQ(tps55285_target_take(&r.t), 0);
    /* a repeated START with nothing open marks only the boundary */
    tps55285_i2c_restart(&r.a);
    CHECK(!r.a.open);
}

TEST_CASE(byte_without_first_flag_after_stop_opens_a_segment)
{
    rig_t r;
    fresh(&r);
    tps55285_i2c_rx(&r.a, TPS55285_REG_MODE, false);
    tps55285_i2c_rx(&r.a, 0x80u, false);
    tps55285_i2c_stop(&r.a);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_MODE), 0x80);
}

TEST_CASE(first_flag_inside_a_write_opens_a_new_segment)
{
    rig_t r;
    fresh(&r);
    /* write, repeated START, write: the block flags the new address */
    tps55285_i2c_rx(&r.a, TPS55285_REG_CDC, true);
    tps55285_i2c_rx(&r.a, 0x01u, false);
    tps55285_i2c_rx(&r.a, TPS55285_REG_MODE, true);
    tps55285_i2c_rx(&r.a, 0x80u, false);
    tps55285_i2c_restart(&r.a); /* reported after the bytes were drained */
    tps55285_i2c_stop(&r.a);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_CDC), 0x01);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_MODE), 0x80);
}

TEST_CASE(status_read_clears_its_flags)
{
    rig_t r;
    fresh(&r);
    tps55285_target_set_faults(&r.t, TPS55285_STATUS_OCP);
    tps55285_target_set_faults(&r.t, 0);
    tps55285_i2c_rx(&r.a, TPS55285_REG_STATUS, true);
    tps55285_i2c_restart(&r.a);
    CHECK_EQ(tps55285_i2c_tx(&r.a), TPS55285_STATUS_OCP | 0x01);
    tps55285_i2c_stop(&r.a);
    CHECK_EQ(tps55285_target_reg(&r.t, TPS55285_REG_STATUS), 0x01);
    CHECK_EQ(tps55285_target_take(&r.t), TPS55285_CHG_STATUS_READ);
}

TEST_CASE(stop_after_a_restart_to_the_other_target_commits_both)
{
    /* 75h: REF_LSB only; repeated START to 74h: one byte; STOP.  Only
     * 74h's block was addressed at the STOP; the STOP ends both. */
    rig_t r[2];
    fresh(&r[0]);
    fresh(&r[1]);
    tps55285_i2c_t units[2];
    tps55285_i2c_init(&units[0], &r[0].t);
    tps55285_i2c_init(&units[1], &r[1].t);
    tps55285_i2c_rx(&units[0], TPS55285_REG_REF_LSB, true);
    tps55285_i2c_rx(&units[0], 0x10u, false);
    tps55285_i2c_rx(&units[1], TPS55285_REG_CDC, true);
    tps55285_i2c_rx(&units[1], 0x02u, false);
    tps55285_i2c_bus_stop(units, 2, NULL, NULL);
    CHECK_EQ(r[0].t.vref, 0x110);
    CHECK_EQ(tps55285_target_take(&r[0].t), TPS55285_CHG_VREF);
    CHECK_EQ(tps55285_target_reg(&r[1].t, TPS55285_REG_CDC), 0x02);
    CHECK(!units[0].open && !units[1].open);
    /* a STOP with nothing open changes nothing; NULL does nothing */
    tps55285_i2c_bus_stop(units, 2, NULL, NULL);
    tps55285_i2c_bus_stop(NULL, 2, NULL, NULL);
    CHECK_EQ(tps55285_target_take(&r[0].t), 0);
}

/** @brief Bytes still in each block's receive FIFO, for the drain hook. */
typedef struct {
    tps55285_i2c_t *units;  /**< the adapters */
    uint8_t         fifo[2][4]; /**< bytes waiting per unit */
    unsigned        len[2];     /**< bytes waiting per unit */
    unsigned        calls;      /**< drain calls */
} fifo_t;

/** @brief Drain hook: feed unit @p u's waiting bytes to its adapter. */
static void drain(unsigned u, void *ctx)
{
    fifo_t *f = ctx;
    f->calls++;
    for (unsigned i = 0; i < f->len[u]; ++i) {
        tps55285_i2c_rx(&f->units[u], f->fifo[u][i], false);
    }
    f->len[u] = 0;
}

TEST_CASE(bus_stop_feeds_every_waiting_byte_before_the_stop)
{
    /* the write to 74h ends with REF_LSB = 10h, REF_MSB = 02h; REF_MSB is
     * still in I2C1's FIFO when I2C0's interrupt takes the STOP */
    rig_t r[2];
    fresh(&r[0]);
    fresh(&r[1]);
    tps55285_i2c_t units[2];
    tps55285_i2c_init(&units[0], &r[0].t);
    tps55285_i2c_init(&units[1], &r[1].t);
    tps55285_i2c_rx(&units[1], TPS55285_REG_REF_LSB, true);
    tps55285_i2c_rx(&units[1], 0x10u, false);
    fifo_t f = {.units = units, .fifo = {{0}, {0x02u}}, .len = {0, 1}};
    tps55285_i2c_bus_stop(units, 2, drain, &f);
    CHECK_EQ(f.calls, 2);
    CHECK_EQ(f.len[1], 0);
    /* the byte landed inside the transaction: VREF 210h, from 01h */
    CHECK_EQ(r[1].t.vref, 0x210);
    CHECK_EQ(tps55285_target_reg(&r[1].t, TPS55285_REG_REF_MSB), 0x02);
    CHECK(!units[1].open);
    CHECK_EQ(units[1].acked, 0);
}

TEST_CASE(abort_mid_read_lets_the_next_read_start_fresh)
{
    rig_t r;
    fresh(&r);
    tps55285_i2c_rx(&r.a, TPS55285_REG_CDC, true);
    tps55285_i2c_restart(&r.a);
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0xF0);
    /* EN falls mid-read: the model resets, the block goes off the bus */
    tps55285_target_set_en(&r.t, false);
    r.a.acked = 7u;
    tps55285_i2c_abort(&r.a);
    CHECK(!r.a.open && !r.a.reading && !r.a.restarted);
    CHECK_EQ(r.a.acked, 7); /* the count is kept */
    tps55285_target_set_en(&r.t, true);
    /* a current-address read starts at 00h after the reset */
    CHECK_EQ(tps55285_i2c_tx(&r.a), 0xA4);
    tps55285_i2c_stop(&r.a);
    tps55285_i2c_abort(NULL);
}

TEST_CASE(null_arguments)
{
    tps55285_i2c_init(NULL, NULL);
    tps55285_i2c_rx(NULL, 0, true);
    tps55285_i2c_restart(NULL);
    tps55285_i2c_stop(NULL);
    CHECK_EQ(tps55285_i2c_tx(NULL), 0xFF);
    /* an adapter without a model counts what it ACKs */
    tps55285_i2c_t a;
    tps55285_i2c_init(&a, NULL);
    tps55285_i2c_rx(&a, 0x06u, true);
    CHECK_EQ(tps55285_i2c_tx(&a), 0xFF);
    tps55285_i2c_stop(&a);
    CHECK_EQ(a.acked, 2);
}

TEST_CASE(counter_stops_at_its_top)
{
    rig_t r;
    fresh(&r);
    r.a.acked = UINT32_MAX - 1u;
    tps55285_i2c_rx(&r.a, 0x09u, true);
    tps55285_i2c_rx(&r.a, 0x00u, false);
    tps55285_i2c_rx(&r.a, 0x00u, false);
    tps55285_i2c_stop(&r.a);
    CHECK(r.a.acked == UINT32_MAX);
}

int main(void)
{
    RUN(single_byte_write);
    RUN(multi_byte_write_moves_the_address);
    RUN(write_restart_read_returns_the_register);
    RUN(current_address_read_after_stop);
    RUN(read_restart_read_continues_the_address);
    RUN(read_restart_write_opens_a_write);
    RUN(vref_low_byte_commits_at_stop_not_at_restart);
    RUN(undefined_address_is_acked_counted_and_dropped);
    RUN(write_to_status_is_acked_and_changes_nothing);
    RUN(en_low_counts_and_drops_every_byte);
    RUN(stop_without_bytes_leaves_the_model_alone);
    RUN(byte_without_first_flag_after_stop_opens_a_segment);
    RUN(first_flag_inside_a_write_opens_a_new_segment);
    RUN(status_read_clears_its_flags);
    RUN(stop_after_a_restart_to_the_other_target_commits_both);
    RUN(bus_stop_feeds_every_waiting_byte_before_the_stop);
    RUN(abort_mid_read_lets_the_next_read_start_fresh);
    RUN(null_arguments);
    RUN(counter_stops_at_its_top);
    return test_summary("tps55285_i2c");
}
