/**
 * @file
 * @brief Core 1: the sensor bus and the hand-over.
 *
 * See sense_core1.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sense_core1.h"

#include <string.h>

#include "hardware/sync.h"
#include "pico/flash.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"

#include "sense_i2c.h"
#include "tone_core1.h"
#if SENSE_I2C_SHARED
#include "rsn9_pins.h"
#endif
#if SENSE_TRACE
#include "sense_trace_hw.h"
#endif

/* --- shared between the cores, under s_lock --------------------------- */

static spin_lock_t   *s_lock;   /**< guards s_order, s_shared and s_shared_seq */
static sense_cmd_t    s_order;          /**< core 0 writes, core 1 copies   */
static sense_snap_t   s_shared;         /**< core 1 writes, core 0 copies   */
/**
 * @brief Moved under the lock with each snapshot; read without it by core 0
 * to see whether there is one to copy.  A 32-bit load is one access.
 */
static volatile uint32_t s_shared_seq;

/* --- core 1's own ------------------------------------------------------- */

/**
 * @brief The sensor service: static rather than on core 1's stack, because
 * it holds the schedule with 13 sources' windows and FAST's history,
 * 2,384 bytes (arm-none-eabi, this build).
 */
static sense_svc_t  s_svc;
static sense_cmd_t  s_cmd;   /**< core 1's copy of the order */
static sense_snap_t s_snap;  /**< core 1's snapshot, before it is shared */

/**
 * @brief Core 1's stack, 4kB: the default 2kB was the sensor bus's, and the
 * tone service runs on it too.
 */
static uint32_t s_stack[1024];

/* --- core 0's own ------------------------------------------------------- */

static uint32_t s_taken_seq;   /**< the s_shared_seq core 0 last copied */

/**
 * @brief Reads the 64-bit microsecond timer for the sensor schedule.
 *
 * @param ctx  Unused.
 * @return The current time, in microseconds.
 */
static uint64_t clock_us(void *ctx)
{
    (void)ctx;
    return time_us_64();
}

/**
 * @brief Clears the sensor bus with sense_i2c_recover().
 *
 * @param ctx  Unused.
 */
static void recover(void *ctx)
{
    (void)ctx;
    sense_i2c_recover();
}

/**
 * @brief Opens the sensor bus on the given pins.
 *
 * @param ctx  Unused.
 * @param sda  GPIO number of SDA.
 * @param scl  GPIO number of SCL.
 * @return True when the bus opened.
 */
static bool bus_open(void *ctx, uint8_t sda, uint8_t scl)
{
    (void)ctx;
    return sense_i2c_open(sda, scl);
}

/**
 * @brief Closes the sensor bus.
 *
 * @param ctx  Unused.
 */
static void bus_close(void *ctx)
{
    (void)ctx;
    sense_i2c_close();
}

/**
 * @brief Asks whether a device acknowledges on the sensor bus.
 *
 * @param ctx  Unused.
 * @param addr  I2C address of the device.
 * @return The result of sense_i2c_ask().
 */
static sense_err_t bus_ask(void *ctx, uint8_t addr)
{
    (void)ctx;
    return sense_i2c_ask(addr);
}

/**
 * @brief Core 1's entry point: runs the sensor loop, one step per
 * tick, forever.
 */
static void core1_main(void)
{
    /* First: the flash store may not stop this core before it can be
     * parked in RAM. */
    (void)flash_safe_execute_core_init();
#if SENSE_I2C_SHARED
    /* Board 4: I2C0 open for good, the rail controller's bus as well as
     * SENSE's (sense_i2c.h).  A block that does not open leaves core 0's
     * transactions answered SENSE_I2C_OUT_NO_BUS. */
    (void)sense_i2c_pin((uint8_t)RSN9_PIN_I2C0_SDA, (uint8_t)RSN9_PIN_I2C0_SCL);
#endif

    const sense_svc_io_t io = {
        .sched = { .i2c     = { sense_i2c_read, sense_i2c_write, NULL },
                   .now_us  = clock_us,
                   .recover = recover,
                   .ctx     = NULL,
                   .done_us = sense_i2c_done_us },
        .open  = bus_open,
        .close = bus_close,
        .ask   = bus_ask,
    };
    sense_svc_init(&s_svc, &io);

    uint64_t next = time_us_64();
    for (;;) {
        /* Paced on the timer, not on the work: a tick that ran long (a
         * probe is 1.1ms of bus, a scan 0.8ms) is followed at once, and
         * one that ran past a whole tick starts the count again from now
         * rather than running the missed ones back to back. */
        while ((int64_t)(time_us_64() - next) < 0) {
            tight_loop_contents();
#if SENSE_I2C_SHARED
            sense_i2c_serve();      /* core 0's transaction, between ticks */
#endif
        }
        const uint64_t now = time_us_64();
        next = (now - next >= SENSE_TICK_US) ? now + SENSE_TICK_US
                                             : next + SENSE_TICK_US;
        /* The sensor bus's queue at a fixed interval, whatever the step
         * sends: an end its interrupt has not taken, and a transaction
         * that waits. */
        sense_i2c_poll();

        uint32_t irq = spin_lock_blocking(s_lock);
        memcpy(&s_cmd, &s_order, sizeof(s_cmd));
        spin_unlock(s_lock, irq);

        sense_svc_step(&s_svc, &s_cmd, &s_snap);
#if SENSE_TRACE
        /* The trace build: this tick's CH1 sample into the ring.  Memory
         * only, after the reads; the time is the one read above. */
        sense_trace_hw_feed(&s_svc, now);
#endif
        /* The phase tap's pass: the words the PIO left in its ring since
         * the last tick.  Nothing when no tap runs. */
        tone_core1_step();

        irq = spin_lock_blocking(s_lock);
        memcpy(&s_shared, &s_snap, sizeof(s_shared));
        s_shared_seq = s_shared_seq + 1u;
        spin_unlock(s_lock, irq);
    }
}

bool sense_core1_start(const sense_cmd_t *first)
{
    s_lock = spin_lock_instance((uint)spin_lock_claim_unused(true));
#if SENSE_I2C_SHARED
    sense_i2c_share_init();
#endif
    s_order = *first;
    multicore_launch_core1_with_stack(core1_main, s_stack, sizeof(s_stack));
    const uint64_t until = time_us_64() + SENSE_CORE1_START_MS * 1000u;
    while (!multicore_lockout_victim_is_initialized(1u)) {
        if (time_us_64() >= until) {
            return false;
        }
        tight_loop_contents();
    }
    return true;
}

void sense_core1_order(const sense_cmd_t *cmd)
{
    if (s_lock == NULL) {
        return;                         /* not started */
    }
    const uint32_t irq = spin_lock_blocking(s_lock);
    memcpy(&s_order, cmd, sizeof(s_order));
    spin_unlock(s_lock, irq);
}

bool sense_core1_snapshot(sense_snap_t *out)
{
    if (s_lock == NULL || s_shared_seq == s_taken_seq) {
        return false;
    }
    const uint32_t irq = spin_lock_blocking(s_lock);
    memcpy(out, &s_shared, sizeof(*out));
    s_taken_seq = s_shared_seq;
    spin_unlock(s_lock, irq);
    return true;
}
