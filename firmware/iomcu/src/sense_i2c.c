/**
 * @file
 * @brief The sensor bus on the RP2350's I2C block, through the I2C
 *        transaction queue.
 *
 * See sense_i2c.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sense_i2c.h"

#include <string.h>

#include "pico/stdlib.h"
#if SENSE_I2C_SHARED
#include "hardware/sync.h"
#endif

#include "i2c_txq.h"
#include "i2c_txq_block.h"
#include "link_pages_sense.h"
#include "sense_txq.h"

/* The sensor bus's timing is the queue's: each figure sense_i2c.h names is
 * the one the queue runs on. */
_Static_assert(SENSE_I2C_HZ == I2C_TXQ_HZ,
               "the sensor bus clock is the queue's");
_Static_assert(SENSE_I2C_TIMEOUT_US == I2C_TXQ_TIMEOUT_US,
               "one transaction's limit is the queue's timeout");
_Static_assert(SENSE_I2C_IDLE_US == I2C_TXQ_SETTLE_US,
               "the lines' time to come back high is the queue's settle");
_Static_assert(SENSE_I2C_PROBE_US == I2C_TXQ_PROBE_US,
               "the pad pull-up probe is the queue's");
_Static_assert(SENSE_I2C_CLEAR_HALF_US == I2C_TXQ_CLEAR_HALF_US,
               "the bus clear's half clock is the queue's");
_Static_assert(SENSE_I2C_CLEAR_STRETCH_US == I2C_TXQ_CLEAR_STRETCH_US,
               "the bus clear's stretch limit is the queue's");
_Static_assert(SENSE_TXQ_SETTLE_US == SENSE_I2C_IDLE_US,
               "a lost arbitration gets the lines' idle time");

static i2c_txq_block_t s_bus;   /**< the queue on the block of the pins */
static sense_txq_t     s_wire;  /**< the wire the drivers call through   */
static bool            s_init;  /**< s_bus set up by i2c_txq_block_init() */
static bool            s_open;  /**< between a good open and the close    */

#if SENSE_I2C_SHARED
/* --- the shared bus: the block open for good, and core 0's slot -------- */

/** @brief The slot's states. */
enum {
    OUT_IDLE = 0,   /**< free for core 0                                 */
    OUT_POSTED,     /**< core 0 filled it; core 1 has not taken it       */
    OUT_TAKEN,      /**< handed to the queue (s_out_x)                   */
    OUT_DONE,       /**< its result in the slot, for core 0              */
    OUT_LET_GO,     /**< taken, and core 0 stopped waiting: dropped at
                         its end                                         */
};

static bool            s_pinned;    /**< sense_i2c_pin() opened the block */
static uint8_t         s_pin_sda;   /**< its SDA                          */
static uint8_t         s_pin_scl;   /**< its SCL                          */
static volatile bool   s_pin_up;    /**< read by core 0: the block is open */
static spin_lock_t    *s_out_lock;  /**< guards the slot                  */
static volatile uint8_t s_out_st;   /**< OUT_*                            */
static uint8_t         s_out_addr;  /**< the slot: address                */
static uint8_t         s_out_wr[I2C_TXQ_WR_MAX];  /**< bytes written       */
static uint8_t         s_out_wr_n;  /**< their count                      */
static uint8_t         s_out_rd[I2C_TXQ_RD_MAX];  /**< bytes read          */
static uint8_t         s_out_rd_n;  /**< their count                      */
static uint8_t         s_out_res;   /**< the queue's result               */
static uint64_t        s_out_at;    /**< when core 0 posted it, us        */
static i2c_txq_xfer_t  s_out_x;     /**< core 1's descriptor for it       */
static uint32_t        s_out_done;  /**< ended with a result              */
static uint32_t        s_out_late;  /**< waits ended without one          */
static uint32_t        s_out_max;   /**< longest wait with a result, us   */

/**
 * @brief The end of core 0's transaction into the slot; one core 0 let go
 *        frees it.
 *
 * @param res  The queue's result.
 */
static void out_end(uint8_t res)
{
    const uint32_t irq = spin_lock_blocking(s_out_lock);
    if (s_out_st == OUT_TAKEN) {
        memcpy(s_out_rd, s_out_x.rd, sizeof(s_out_rd));
        s_out_res = res;
        s_out_st  = OUT_DONE;
    } else if (s_out_st == OUT_LET_GO) {
        s_out_st = OUT_IDLE;
    }
    spin_unlock(s_out_lock, irq);
}

/**
 * @brief The queue's done callback: core 0's transaction ended, and the
 *        next one core 0 posted taken at once.
 *
 * @param user  Unused.
 * @param x     The transaction that ended.
 */
static void out_done_cb(void *user, i2c_txq_xfer_t *x)
{
    (void)user;
    if (x == &s_out_x) {
        out_end(x->result);
    }
    sense_i2c_serve();
}

void sense_i2c_serve(void)
{
    if (s_out_st != OUT_POSTED || !s_pinned
        || s_out_x.state == I2C_TXQ_ST_QUEUED
        || s_out_x.state == I2C_TXQ_ST_RUNNING) {
        return;
    }
    const uint32_t irq = spin_lock_blocking(s_out_lock);
    const bool mine = s_out_st == OUT_POSTED;
    if (mine) {
        const uint8_t state = s_out_x.state;
        memset(&s_out_x, 0, sizeof(s_out_x));
        s_out_x.state  = state;
        s_out_x.addr   = s_out_addr;
        memcpy(s_out_x.wr, s_out_wr, sizeof(s_out_x.wr));
        s_out_x.wr_len = s_out_wr_n;
        s_out_x.rd_len = s_out_rd_n;
        s_out_x.cls    = I2C_TXQ_HARD;
        /* Due since core 0 asked: ahead of every SENSE transaction
         * submitted after it. */
        s_out_x.not_before_us = time_us_64();
        s_out_x.deadline_us   = s_out_at;
        s_out_st = OUT_TAKEN;
    }
    spin_unlock(s_out_lock, irq);
    if (mine && i2c_txq_block_submit(&s_bus, &s_out_x) != I2C_TXQ_E_OK) {
        out_end((uint8_t)I2C_TXQ_FAULT);    /* refused: nothing sent */
    }
}

void sense_i2c_share_init(void)
{
    s_out_lock = spin_lock_instance((uint)spin_lock_claim_unused(true));
}

bool sense_i2c_pin(uint8_t sda, uint8_t scl)
{
    if (!s_init) {
        i2c_txq_block_init(&s_bus);
        s_init = true;
    }
    i2c_txq_cfg_t cfg;
    i2c_txq_cfg_default(&cfg);
    cfg.done = out_done_cb;
    if (s_out_lock == NULL || sda >= NUM_BANK0_GPIOS
        || scl >= NUM_BANK0_GPIOS || !link_sn_pins_pair(sda, scl)
        || i2c_txq_block_open(&s_bus, sda, scl, &cfg) != I2C_TXQ_BLOCK_OK) {
        return false;
    }
    s_pinned  = true;
    s_pin_sda = sda;
    s_pin_scl = scl;
    s_pin_up  = true;
    return true;
}

int sense_i2c_outside(uint8_t addr, const uint8_t *wr, size_t wr_n,
                      uint8_t *rd, size_t rd_n, uint32_t wait_us)
{
    if (wr_n > I2C_TXQ_WR_MAX || rd_n > I2C_TXQ_RD_MAX || wr_n + rd_n == 0u
        || (wr_n != 0u && wr == NULL) || (rd_n != 0u && rd == NULL)) {
        return SENSE_I2C_OUT_ARG;
    }
    if (s_out_lock == NULL || !s_pin_up) {
        return SENSE_I2C_OUT_NO_BUS;
    }
    const uint64_t t0 = time_us_64();
    bool posted = false;
    for (;;) {
        const uint64_t waited = time_us_64() - t0;
        uint32_t irq = spin_lock_blocking(s_out_lock);
        if (!posted && s_out_st == OUT_IDLE) {
            s_out_addr = addr;
            memset(s_out_wr, 0, sizeof(s_out_wr));
            if (wr_n != 0u) {
                memcpy(s_out_wr, wr, wr_n);
            }
            s_out_wr_n = (uint8_t)wr_n;
            s_out_rd_n = (uint8_t)rd_n;
            s_out_at   = time_us_64();
            s_out_st   = OUT_POSTED;
            posted     = true;
        } else if (posted && s_out_st == OUT_DONE) {
            if (rd_n != 0u) {
                memcpy(rd, s_out_rd, rd_n);
            }
            const int res = (int)s_out_res;
            s_out_st = OUT_IDLE;
            s_out_done++;
            if (waited > s_out_max) {
                s_out_max = (waited > UINT32_MAX) ? UINT32_MAX
                                                  : (uint32_t)waited;
            }
            spin_unlock(s_out_lock, irq);
            return res;
        } else if (waited >= wait_us) {
            if (posted) {
                /* Not taken yet: never sent.  Taken: dropped at its end. */
                s_out_st = (s_out_st == OUT_POSTED) ? (uint8_t)OUT_IDLE
                                                    : (uint8_t)OUT_LET_GO;
            }
            s_out_late++;
            spin_unlock(s_out_lock, irq);
            return SENSE_I2C_OUT_LATE;
        }
        spin_unlock(s_out_lock, irq);
        tight_loop_contents();
    }
}

void sense_i2c_outside_counts(uint32_t *done, uint32_t *late,
                              uint32_t *wait_max)
{
    *done     = s_out_done;
    *late     = s_out_late;
    *wait_max = s_out_max;
}
#endif /* SENSE_I2C_SHARED */

/**
 * @brief sense_txq_io_t's submit: on the block, started on an idle bus.
 *
 * @param ctx  Unused.
 * @param x    The transaction.
 * @return What i2c_txq_block_submit() answers.
 */
static i2c_txq_err_t io_submit(void *ctx, i2c_txq_xfer_t *x)
{
    (void)ctx;
    return i2c_txq_block_submit(&s_bus, x);
}

/**
 * @brief sense_txq_io_t's pump: the end the interrupt has not taken, then
 *        a poll.
 *
 * @param ctx  Unused.
 */
static void io_pump(void *ctx)
{
    (void)ctx;
    tight_loop_contents();
    i2c_txq_block_poll(&s_bus);
#if SENSE_I2C_SHARED
    sense_i2c_serve();
#endif
}

/**
 * @brief sense_txq_io_t's abort.
 *
 * @param ctx  Unused.
 * @param x    The transaction.
 * @return What i2c_txq_block_abort() answers.
 */
static bool io_abort(void *ctx, i2c_txq_xfer_t *x)
{
    (void)ctx;
    return i2c_txq_block_abort(&s_bus, x);
}

/**
 * @brief sense_txq_io_t's recover.
 *
 * @param ctx  Unused.
 * @return What i2c_txq_block_recover() answers.
 */
static bool io_recover(void *ctx)
{
    (void)ctx;
    return i2c_txq_block_recover(&s_bus);
}

/**
 * @brief sense_txq_io_t's queue.
 *
 * @param ctx  Unused.
 * @return The block's queue.
 */
static const i2c_txq_t *io_queue(void *ctx)
{
    (void)ctx;
    return i2c_txq_block_queue(&s_bus);
}

/**
 * @brief sense_txq_io_t's clock: the 64-bit microsecond timer.
 *
 * @param ctx  Unused.
 * @return The present time, in us.
 */
static uint64_t io_now(void *ctx)
{
    (void)ctx;
    return time_us_64();
}

#if SENSE_I2C_SHARED
/**
 * @brief Whether the queue still holds SENSE's descriptor.
 *
 * @return True while it is queued or running.
 */
static bool wire_busy(void)
{
    return s_wire.x.state == I2C_TXQ_ST_QUEUED
           || s_wire.x.state == I2C_TXQ_ST_RUNNING;
}
#endif

/**
 * @brief The wire SENSE's transactions go through, on the block as opened.
 */
static void wire_init(void)
{
    const sense_txq_io_t io = {
        io_submit, io_pump, io_abort, io_recover, io_queue, io_now, NULL,
    };
    sense_txq_init(&s_wire, &io);
    s_open = true;
}

bool sense_i2c_open(uint8_t sda, uint8_t scl)
{
#if SENSE_I2C_SHARED
    if (s_pinned) {
        /* The block stays as sense_i2c_pin() opened it: SENSE takes its
         * pins and no others. */
        sense_i2c_close();
        if (sda != s_pin_sda || scl != s_pin_scl || wire_busy()) {
            return false;
        }
        wire_init();
        return true;
    }
#endif
    if (!s_init) {
        i2c_txq_block_init(&s_bus);
        s_init = true;
    }
    sense_i2c_close();
    if (sda >= NUM_BANK0_GPIOS || scl >= NUM_BANK0_GPIOS
        || !link_sn_pins_pair(sda, scl)) {
        return false;
    }
    if (i2c_txq_block_open(&s_bus, sda, scl, NULL) != I2C_TXQ_BLOCK_OK) {
        return false;
    }
    wire_init();
    return true;
}

void sense_i2c_close(void)
{
    if (!s_open) {
        return;
    }
#if SENSE_I2C_SHARED
    if (s_pinned) {
        /* SENSE lets go of the wire and the block stays open.  A
         * transaction of its own still queued is taken back; one on the
         * wire ends within its timeout, and is waited for, so the next
         * open does not reuse a descriptor the queue still holds. */
        (void)i2c_txq_block_abort(&s_bus, &s_wire.x);
        const uint64_t t0 = time_us_64();
        while (wire_busy() && time_us_64() - t0 < 2u * SENSE_I2C_TIMEOUT_US) {
            io_pump(NULL);
        }
        s_open = false;
        return;
    }
#endif
    i2c_txq_block_close(&s_bus);
    s_open = false;
}

sense_err_t sense_i2c_read(void *ctx, uint8_t addr, uint8_t reg,
                           uint8_t *buf, size_t n)
{
    (void)ctx;
    if (!s_open) {
        return SENSE_BAD_ARG;
    }
    return sense_txq_read(&s_wire, addr, reg, buf, n);
}

sense_err_t sense_i2c_write(void *ctx, uint8_t addr, uint8_t reg,
                            const uint8_t *buf, size_t n)
{
    (void)ctx;
    if (!s_open) {
        return SENSE_BAD_ARG;
    }
    return sense_txq_write(&s_wire, addr, reg, buf, n);
}

sense_err_t sense_i2c_ask(uint8_t addr)
{
    if (!s_open) {
        return SENSE_BAD_ARG;
    }
    return sense_txq_ask(&s_wire, addr);
}

void sense_i2c_recover(void)
{
    if (s_open) {
        sense_txq_recover(&s_wire);
    }
}

void sense_i2c_poll(void)
{
#if SENSE_I2C_SHARED
    if (s_pinned) {
        i2c_txq_block_poll(&s_bus);
        sense_i2c_serve();
        return;
    }
#endif
    if (s_open) {
        i2c_txq_block_poll(&s_bus);
    }
}

uint64_t sense_i2c_done_us(void *ctx)
{
    (void)ctx;
    return s_open ? sense_txq_done_us(&s_wire) : time_us_64();
}
