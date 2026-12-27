/**
 * @file
 * @brief The shared sensor bus of board 4 (firmware/iomcu/src/sense_i2c.c built
 *         with SENSE_I2C_SHARED 1): core 1's queue owns I2C0, and core 0's rail
 *         controller hands its transactions to it through one slot.
 *
 * Built from the firmware source over this suite's own i2c_txq_block_*() on
 * the modelled bus (i2c_txq_model.c), the timer of sense_i2c_stub/pico and the
 * spin lock of sense_i2c_stub/hardware.  One thread plays both cores: core 0
 * waits in sense_i2c_outside(), and each pass of its busy-wait runs
 * fake_tight_hook, core 1's side -- the tick's poll and serve.
 *
 *
 * Under test: no bus before core 1 pins it; the counts the queue refuses;
 * a read and a write carried whole; core 0's transaction started ahead of
 * a SENSE transaction submitted after it was posted, behind the one on
 * the wire; a transaction core 1 never takes ends LATE at the wait and is
 * never sent; one taken and let go runs to its end and frees the slot; a
 * timeout on the wire reaches core 0 as the queue's TIMEOUT within the
 * wait; SENSE's open takes the pinned pins only and its close leaves the
 * block open; the lock is never taken twice and never left held.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "hardware/sync.h"
#include "i2c_txq_block.h"
#include "i2c_txq_model.h"
#include "pico/stdlib.h"
#include "sense_bus.h"
#include "sense_i2c.h"

uint64_t fake_us;
uint32_t fake_park_us;
void (*fake_tight_hook)(void);
spin_lock_t fake_spin_lock;
unsigned fake_spin_takes;
bool fake_spin_held;
bool fake_spin_nested;

#define SDA  4u
#define SCL  1u
#define INA  0x40u
#define PD   0x08u
#define T0   20000000u

/* ------------------------------------------- the block, over the model */

static model_t          m;
static i2c_txq_block_t *g_bus;          /* the glue's, as opened */
static i2c_txq_block_err_t g_open_rc;   /* what the next open answers */
static unsigned g_opens, g_closes, g_polls;
static unsigned g_open_sda, g_open_scl;

/* The model's clock to the timer's. */
static void sync_clock(void)
{
    if (m.now < fake_us) {
        m.now = fake_us;
    }
}

void i2c_txq_block_init(i2c_txq_block_t *b)
{
    memset(b, 0, sizeof(*b));
}

i2c_txq_block_err_t i2c_txq_block_open(i2c_txq_block_t *b, unsigned sda,
                                       unsigned scl, const i2c_txq_cfg_t *cfg)
{
    g_opens++;
    g_open_sda = sda;
    g_open_scl = scl;
    if (g_open_rc != I2C_TXQ_BLOCK_OK) {
        return g_open_rc;
    }
    sync_clock();
    if (!i2c_txq_init(&b->q, &model_ops, &m, cfg)) {
        return I2C_TXQ_BLOCK_ERR_ARG;
    }
    b->open = true;
    b->sda = (uint8_t)sda;
    b->scl = (uint8_t)scl;
    g_bus = b;
    return I2C_TXQ_BLOCK_OK;
}

void i2c_txq_block_close(i2c_txq_block_t *b)
{
    g_closes++;
    if (b->open) {
        b->open = false;
        sync_clock();
        i2c_txq_shut(&b->q, m.now);
    }
}

i2c_txq_err_t i2c_txq_block_submit(i2c_txq_block_t *b, i2c_txq_xfer_t *x)
{
    if (!b->open) {
        return I2C_TXQ_E_CLOSED;
    }
    sync_clock();
    const i2c_txq_err_t e = i2c_txq_submit(&b->q, x);
    if (e == I2C_TXQ_E_OK) {
        i2c_txq_poll(&b->q, m.now);
    }
    return e;
}

bool i2c_txq_block_abort(i2c_txq_block_t *b, i2c_txq_xfer_t *x)
{
    sync_clock();
    return b->open && i2c_txq_abort(&b->q, x, m.now);
}

bool i2c_txq_block_recover(i2c_txq_block_t *b)
{
    sync_clock();
    return b->open && i2c_txq_recover(&b->q, m.now);
}

void i2c_txq_block_hold(i2c_txq_block_t *b, bool on)
{
    i2c_txq_hold(&b->q, on);
}

/* The interrupt is masked here: the poll takes an end the model has. */
void i2c_txq_block_poll(i2c_txq_block_t *b)
{
    g_polls++;
    if (!b->open) {
        return;
    }
    sync_clock();
    model_report(&m, &b->q);
    i2c_txq_poll(&b->q, m.now);
}

const i2c_txq_t *i2c_txq_block_queue(const i2c_txq_block_t *b)
{
    return b == NULL ? NULL : &b->q;
}

/* ------------------------------------------------------------- rig */

/* The order transactions reached the wire, by address. */
static uint8_t  g_order[16];
static unsigned g_n;

static model_answer_t respond(void *ctx, const i2c_txq_xfer_t *x, uint8_t *rx)
{
    (void)ctx;
    if (g_n < sizeof(g_order)) {
        g_order[g_n++] = x->addr;
    }
    if (m.stall) {
        return MODEL_HANG;
    }
    if (x->addr != INA && x->addr != PD && x->addr != 0x45u) {
        return MODEL_NACK_ADDR;
    }
    for (unsigned k = 0; k < x->rd_len; ++k) {
        rx[k] = (uint8_t)(x->addr + k);
    }
    return MODEL_ANSWER;
}

/* Core 1 as its tick wait runs it: the poll, which serves the slot. */
static bool g_core1_stuck;
static void core1(void)
{
    if (!g_core1_stuck) {
        sense_i2c_poll();
    }
}

static bool g_shared;   /* sense_i2c_share_init() run: once per process */

static void wired(void)
{
    if (!g_shared) {
        sense_i2c_share_init();
        g_shared = true;
    }
    fake_us = T0;
    fake_park_us = 0u;
    fake_tight_hook = NULL;
    model_init(&m, T0);
    m.respond = respond;
    g_n = 0u;
    g_core1_stuck = false;
    g_open_rc = I2C_TXQ_BLOCK_OK;
    g_opens = g_closes = g_polls = 0u;
    fake_spin_takes = 0u;
    fake_spin_nested = false;
}

/* --------------------------------------------------------------- cases */

TEST_CASE(nothing_is_sent_before_core_1_pins_the_bus)
{
    wired();
    uint8_t rd[2];
    const uint8_t ptr = 0x01u;
    CHECK_EQ(sense_i2c_outside(INA, &ptr, 1u, rd, 2u, 2500u),
             SENSE_I2C_OUT_NO_BUS);
    CHECK_EQ(m.starts, 0u);
    /* Not a pair: the block is not asked. */
    CHECK(!sense_i2c_pin(4u, 3u));
    CHECK_EQ(g_opens, 0u);
    CHECK(sense_i2c_pin((uint8_t)SDA, (uint8_t)SCL));
    CHECK_EQ(g_opens, 1u);
    CHECK_EQ(g_open_sda, SDA);
    CHECK_EQ(g_open_scl, SCL);
}

TEST_CASE(counts_the_queue_refuses_are_refused_at_once)
{
    wired();
    uint8_t b[8] = {0};
    CHECK_EQ(sense_i2c_outside(INA, b, 6u, NULL, 0u, 2500u), SENSE_I2C_OUT_ARG);
    CHECK_EQ(sense_i2c_outside(INA, b, 1u, b, 7u, 2500u), SENSE_I2C_OUT_ARG);
    CHECK_EQ(sense_i2c_outside(INA, NULL, 0u, NULL, 0u, 2500u),
             SENSE_I2C_OUT_ARG);
    CHECK_EQ(sense_i2c_outside(INA, NULL, 1u, NULL, 0u, 2500u),
             SENSE_I2C_OUT_ARG);
    CHECK_EQ(fake_us, (uint64_t)T0);
    CHECK_EQ(m.starts, 0u);
}

TEST_CASE(a_read_and_a_write_are_carried_whole)
{
    wired();
    fake_tight_hook = core1;
    uint8_t rd[2] = {0};
    const uint8_t ptr = 0x03u;
    CHECK_EQ(sense_i2c_outside(INA, &ptr, 1u, rd, 2u, 2500u), (int)I2C_TXQ_OK);
    CHECK_EQ(rd[0], INA);
    CHECK_EQ(rd[1], INA + 1u);
    CHECK_EQ(m.last.wr[0], 0x03u);
    CHECK_EQ(m.last.rd_len, 2u);
    CHECK_EQ(m.last.cls, I2C_TXQ_HARD);
    /* Pointer and 2 bytes: 120us of bus, a few us of passes beside it. */
    CHECK(fake_us - T0 >= 120u && fake_us - T0 < 130u);
    const uint8_t w[3] = { 0x07u, 0x12u, 0x34u };
    CHECK_EQ(sense_i2c_outside(INA, w, 3u, NULL, 0u, 2500u), (int)I2C_TXQ_OK);
    CHECK_EQ(m.last.wr_len, 3u);
    CHECK_EQ(m.last.wr[2], 0x34u);
    CHECK_EQ(m.last.rd_len, 0u);
    /* Nothing at the address: the queue's NACK reaches core 0. */
    CHECK_EQ(sense_i2c_outside(0x50u, w, 1u, NULL, 0u, 2500u),
             (int)I2C_TXQ_NACK_ADDR);
    uint32_t done, late, wmax;
    sense_i2c_outside_counts(&done, &late, &wmax);
    CHECK_EQ(done, 3u);
    CHECK_EQ(late, 0u);
    CHECK(wmax >= 120u);
    CHECK(!fake_spin_nested);
    CHECK(!fake_spin_held);
}

/* A SENSE transaction submitted after core 0 posted: queued behind it. */
static i2c_txq_xfer_t g_sense;
static bool g_sense_sent;
static void core1_with_sense(void)
{
    if (!g_sense_sent) {
        g_sense_sent = true;
        memset(&g_sense, 0, sizeof(g_sense));
        g_sense.addr = 0x45u;
        g_sense.wr[0] = 0x07u;
        g_sense.wr_len = 1u;
        g_sense.rd_len = 5u;
        g_sense.cls = I2C_TXQ_HARD;
        g_sense.not_before_us = fake_us;
        g_sense.deadline_us = fake_us;
        CHECK_EQ(i2c_txq_block_submit(g_bus, &g_sense), I2C_TXQ_E_OK);
    }
    core1();
}

TEST_CASE(core_0s_transaction_goes_ahead_of_sense_traffic_behind_the_wire)
{
    wired();
    /* One SENSE read on the wire when core 0 asks. */
    i2c_txq_xfer_t on_wire;
    memset(&on_wire, 0, sizeof(on_wire));
    on_wire.addr = 0x45u;
    on_wire.wr_len = 1u;
    on_wire.rd_len = 6u;
    on_wire.cls = I2C_TXQ_HARD;
    on_wire.not_before_us = T0;
    on_wire.deadline_us = T0;
    CHECK_EQ(i2c_txq_block_submit(g_bus, &on_wire), I2C_TXQ_E_OK);
    CHECK_EQ(on_wire.state, I2C_TXQ_ST_RUNNING);
    g_sense_sent = false;
    fake_tight_hook = core1_with_sense;
    uint8_t rd[2];
    const uint8_t ptr = 0x00u;
    CHECK_EQ(sense_i2c_outside(PD, &ptr, 1u, rd, 2u, 2500u), (int)I2C_TXQ_OK);
    /* The read on the wire (210us), then core 0's (120us). */
    CHECK(fake_us - T0 >= 330u && fake_us - T0 < 345u);
    fake_tight_hook = NULL;
    while (g_sense.state != I2C_TXQ_ST_DONE) {
        fake_us++;
        sense_i2c_poll();
    }
    CHECK_EQ(g_n, 3u);
    CHECK_EQ(g_order[0], 0x45u);
    CHECK_EQ(g_order[1], PD);
    CHECK_EQ(g_order[2], 0x45u);
    CHECK_EQ(g_sense.result, I2C_TXQ_OK);
}

TEST_CASE(a_transaction_core_1_never_takes_ends_late_and_is_never_sent)
{
    wired();
    g_core1_stuck = true;
    fake_tight_hook = core1;
    uint32_t d0, l0, w0;
    sense_i2c_outside_counts(&d0, &l0, &w0);
    const uint8_t ptr = 0x00u;
    CHECK_EQ(sense_i2c_outside(INA, &ptr, 1u, NULL, 0u, 2500u),
             SENSE_I2C_OUT_LATE);
    CHECK_EQ(fake_us - T0, 2500u);
    g_core1_stuck = false;
    for (unsigned k = 0; k < 500u; ++k) {
        fake_us++;
        sense_i2c_poll();
    }
    CHECK_EQ(m.starts, 0u);
    uint32_t d1, l1, w1;
    sense_i2c_outside_counts(&d1, &l1, &w1);
    CHECK_EQ(l1, l0 + 1u);
    CHECK_EQ(d1, d0);
    /* The slot is free again. */
    CHECK_EQ(sense_i2c_outside(INA, &ptr, 1u, NULL, 0u, 2500u),
             (int)I2C_TXQ_OK);
}

TEST_CASE(a_transaction_let_go_runs_to_its_end_and_frees_the_slot)
{
    wired();
    fake_tight_hook = core1;
    uint8_t rd[2];
    const uint8_t ptr = 0x02u;
    /* 120us of bus against a 50us wait. */
    CHECK_EQ(sense_i2c_outside(INA, &ptr, 1u, rd, 2u, 50u), SENSE_I2C_OUT_LATE);
    CHECK_EQ(m.starts, 1u);
    /* The next one waits for the slot, then goes. */
    const uint8_t w[3] = { 0x07u, 0x00u, 0x01u };
    CHECK_EQ(sense_i2c_outside(INA, w, 3u, NULL, 0u, 2500u), (int)I2C_TXQ_OK);
    CHECK_EQ(m.starts, 2u);
    CHECK_EQ(m.last.wr_len, 3u);
}

TEST_CASE(a_timeout_on_the_wire_reaches_core_0_within_the_wait)
{
    wired();
    fake_tight_hook = core1;
    m.stall = true;
    uint8_t rd[2];
    const uint8_t ptr = 0x02u;
    const int rc = sense_i2c_outside(INA, &ptr, 1u, rd, 2u, 2500u);
    CHECK_EQ(rc, (int)I2C_TXQ_TIMEOUT);
    CHECK(fake_us - T0 >= (uint64_t)SENSE_I2C_TIMEOUT_US
          && fake_us - T0 < 2500u);
    m.stall = false;
    CHECK_EQ(sense_i2c_outside(INA, &ptr, 1u, rd, 2u, 2500u), (int)I2C_TXQ_OK);
}

TEST_CASE(sense_takes_the_pinned_pins_only_and_its_close_keeps_the_block)
{
    wired();
    CHECK(!sense_i2c_open(16u, 17u));
    CHECK(sense_i2c_open((uint8_t)SDA, (uint8_t)SCL));
    CHECK_EQ(g_opens, 0u);
    CHECK_EQ(g_closes, 0u);
    uint8_t buf[2];
    CHECK_EQ(sense_i2c_read(NULL, INA, 0x01u, buf, 2u), SENSE_OK);
    sense_i2c_close();
    CHECK_EQ(g_closes, 0u);
    CHECK(g_bus->open);
    CHECK_EQ(sense_i2c_read(NULL, INA, 0x01u, buf, 2u), SENSE_BAD_ARG);
    /* Core 0's transactions go on. */
    fake_tight_hook = core1;
    const uint8_t ptr = 0x01u;
    CHECK_EQ(sense_i2c_outside(INA, &ptr, 1u, buf, 2u, 2500u),
             (int)I2C_TXQ_OK);
    CHECK(!fake_spin_nested);
    CHECK(!fake_spin_held);
}

int main(void)
{
    RUN(nothing_is_sent_before_core_1_pins_the_bus);
    RUN(counts_the_queue_refuses_are_refused_at_once);
    RUN(a_read_and_a_write_are_carried_whole);
    RUN(core_0s_transaction_goes_ahead_of_sense_traffic_behind_the_wire);
    RUN(a_transaction_core_1_never_takes_ends_late_and_is_never_sent);
    RUN(a_transaction_let_go_runs_to_its_end_and_frees_the_slot);
    RUN(a_timeout_on_the_wire_reaches_core_0_within_the_wait);
    RUN(sense_takes_the_pinned_pins_only_and_its_close_keeps_the_block);
    return test_summary("sense_i2c_share");
}
