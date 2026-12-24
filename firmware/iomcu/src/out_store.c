/**
 * @file
 * @brief The output configuration in flash.
 *
 * See out_store.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_store.h"

#include <stddef.h>
#include <string.h>

#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/flash.h"
#include "pico/stdlib.h"

#include "out_store_range.h"
#include "out_store_run.h"

/**
 * @brief Where it goes: the data partition "store" of partitions.json, two
 * sectors at 4MiB - 16KiB (0x3FC000), below the last 8KiB the layout
 * leaves unused.
 *
 * The build reads the offset out of that file (IOMCU_STORE_OFFSET).
 *
 * Read by its storage address, through the XIP (execute in place) window
 * that neither translates nor caches.  The image runs from slot A or B and
 * the boot ROM maps that slot to XIP_BASE, so XIP_BASE + offset is an
 * address inside the running slot, not the store.  Uncached, because an
 * erase or a program does not pass through the cache.
 *
 * Two sectors rather than one.  A record is only ever written into an erased
 * slot and a sector is only ever erased while the live record is in the other
 * one, so a power cut during either leaves the binding from before the save
 * readable.  See out_store_map.h.
 *
 * Not PICO_FLASH_SIZE_BYTES.  The build's default board file is a
 * pimoroni_pico_plus2_rp2350 and claims sixteen megabytes, while the module
 * has four; the partition table is written for the four.  The rsn9 image
 * sets IOMCU_FLASH_BYTES to the RP2354B's two (partitions-rsn9.json).
 */
#ifndef IOMCU_FLASH_BYTES
#define IOMCU_FLASH_BYTES (4u * 1024u * 1024u)
#endif
#define STORE_FLASH_BYTES IOMCU_FLASH_BYTES /**< the flash the table is for */
#define STORE_SECTORS     OUT_STORE_SECTORS /**< sectors of the store */
#define STORE_SLOT_BYTES  OUT_STORE_SLOT_BYTES /**< bytes of one slot: 512 */
/** @brief Flash offset of the store, from partitions.json. */
#define STORE_OFFSET      IOMCU_STORE_OFFSET

/**
 * @brief Where a build without a partition table kept the store: the last
 * two sectors of the 4MiB.  Read once, by out_store_load(), when the store
 * holds no record yet, so the bindings survive the USB load that installs
 * the partition table.  Never written.
 */
#define STORE_OLD_OFFSET  (STORE_FLASH_BYTES - STORE_SECTORS * FLASH_SECTOR_SIZE)

/** @brief The address the store is read at. */
#define STORE_READ_BASE   XIP_NOCACHE_NOALLOC_NOTRANSLATE_BASE

/*
 * Held at compile time as well as in the paragraph above.
 *
 * This catches a board file with less flash than the store needs, and a
 * partition table whose store partition is not the two sectors this
 * file writes.
 */
_Static_assert(STORE_FLASH_BYTES <= PICO_FLASH_SIZE_BYTES,
               "the output store is past the end of this board's flash");
_Static_assert(IOMCU_STORE_BYTES == STORE_SECTORS * FLASH_SECTOR_SIZE,
               "partitions.json: the store partition is not two sectors");
_Static_assert(STORE_OFFSET + IOMCU_STORE_BYTES <= STORE_OLD_OFFSET,
               "partitions.json: the store overlaps the old store's sectors");
_Static_assert(OUT_STORE_RANGE_SECTOR == FLASH_SECTOR_SIZE
               && OUT_STORE_RANGE_PAGE == FLASH_PAGE_SIZE,
               "out_store_range.h does not name this flash's sector and page");
_Static_assert(IOMCU_SLOT_A_OFFSET >= OUT_STORE_RANGE_FLOOR,
               "partitions.json: slot A overlaps the boot ROM's boot slots");

/* Written at OUT_STORE_VERSION; versions 3 to 8 are still read, so the
 * output bindings, the supply's wiring, the sensor bus's set-up, the
 * phase tap's and the ports an earlier build saved survive the update
 * (out_store_rec.h). */

/*
 * Two flash pages hold a record of version 8 or 9, and a save
 * programs both in one window.
 *
 * The record's layout, its checksum and its zero count are
 * out_store_rec.c's (host-tested); the checksum is the link's, because a
 * half-written record and a corrupt frame are the same problem and there is
 * no reason for two answers to it.
 *
 * The checksum is not what says the record is whole, though, and a power cut
 * can leave one that is not.  Two ways, and they are opposites:
 *
 *   During an erase.  Bits lift towards 0xFF, so a superseded record's
 *   sequence number can grow past the live one's and outrank it.
 *   During a program.  Bits fall towards their value, so a record whose
 *   first page has landed and whose second has not ranks above the record
 *   before it and carries a configuration that is part 0xFF.
 *
 * A 16-bit checksum makes each unlikely rather than impossible.  The zero
 * count is what makes it impossible: zeros is how many 0 bits the record
 * holds from crc to its end, across both pages, written beside its own
 * complement.  An erase sets bits and a program clears them, so either one
 * cut off leaves fewer 0 bits than zeros says, and neither can keep the
 * pair: an erase would have to clear a bit to pay for one it set, a program
 * set one to pay for one it cleared (out_store_map.h).
 */

/** @brief The store: what it holds, the save asked for and its attempts.
 *         The sequence is shared/outputs/out_store_run.c, host-tested; this
 *         file gives it the flash, through the windows below. */
static out_store_run_t s_store;

/**
 * @brief One erase or one program, run inside a flash window.
 *
 * One erase or one program: interrupts off on this core, and core 1 either
 * not launched yet or parked in RAM by the multicore lock-out
 * (flash_window()), for the whole operation.  The flash cannot be read while it is being written, and
 * both cores execute from it.  That is also why none of this runs while the
 * bank is driving -- the caller's loop takes nothing off the CAN controller
 * and steps no output for the length of the window, so a disarm or a
 * command in flight waits for it.  Core 1 reads no sensor for it either,
 * and the bank is idle, so no run loses a reading.
 *
 * Both timestamps are inside the window, because the window is what is being
 * measured: taken either side of it they would also count the lock-out and
 * the restore, and the number is meant to be the time this core answered
 * nothing.  The timer is a peripheral and reads with interrupts off.
 */
typedef struct {
    uint32_t off; /**< flash offset, bytes */
    bool     erase;       /**< a sector erase; else a program of data        */
    bool     done;                /**< the operation ran                       */
    uint32_t window_us;           /**< how long the window held interrupts off, µs */
    const uint8_t *data;                /**< what a program writes */
    uint32_t len;                 /**< and how many bytes of it                */
    void   (*call)(void *);       /**< in place of either: the boot ROM's BUY  */
    void    *arg;                 /**< the argument of call                    */
} flash_op_t;

/**
 * @brief Runs the operation and records how long the window held
 * interrupts off.
 *
 * @param arg  The flash_op_t to run.
 */
static void flash_op_run(void *arg)
{
    flash_op_t *op = (flash_op_t *)arg;
    const absolute_time_t began = get_absolute_time();
    if (op->call != NULL) {
        op->call(op->arg);
    } else if (op->erase) {
        flash_range_erase(op->off, FLASH_SECTOR_SIZE);
    } else {
        flash_range_program(op->off, op->data, op->len);
    }
    op->window_us = (uint32_t)absolute_time_diff_us(began, get_absolute_time());
    op->done = true;
}

/**
 * @brief When core 1 last failed to stop, and whether that is recent.
 */
static bool     s_refused;
static uint32_t s_refused_ms; /**< the time core 1 last failed to stop, ms */

/**
 * @brief How a window opens, by where core 1 stands (out_store.h):
 *
 *   ALONE     core 1 has not been launched.  Interrupts off on this core
 *             and the operation run directly: nothing else executes from
 *             flash.  flash_safe_execute() is not used here, because
 *             whether it lets this through depends on a pico-sdk option.
 *             In 2.3.0, multicore_lockout_ready() answers true for a
 *             core 1 that never ran only while
 *             PICO_MULTICORE_LOCKOUT_BEFORE_CORE1_STARTED is set
 *             (multicore.c:374-381; it defaults to 1).  Without it,
 *             default_enter_safe_zone_timeout_ms() reaches the
 *             assert(false) at flash.c:189-190 under
 *             PICO_FLASH_ASSERT_ON_UNSAFE, or refuses the window.
 *   PARKABLE  core 1 registered for the lock-out (out_store_core1_parkable()):
 *             every window through flash_safe_execute(), which parks it.
 *   OFF       core 1 was launched and did not register (out_store_off()):
 *             no window opens at all, since the direct path would fault a
 *             core 1 executing from flash and flash_safe_execute() would
 *             take that same assert, or refuse.
 */
typedef enum {
    STORE_ALONE = 0, /**< core 1 not launched, see above */
    STORE_PARKABLE,  /**< core 1 parks for a window */
    STORE_OFF        /**< no window opens */
} store_mode_t;
/** @brief The mode the store is in. */
static store_mode_t s_mode = STORE_ALONE;

void out_store_core1_parkable(void)
{
    if (s_mode == STORE_ALONE) {
        s_mode = STORE_PARKABLE;
    }
}

void out_store_off(void)
{
    s_mode          = STORE_OFF;
    s_store.pending = false;
}

bool out_store_is_off(void)
{
    return s_mode == STORE_OFF;
}

/**
 * @brief Reads the clock in milliseconds since boot.
 *
 * @return The time since boot, in milliseconds.
 */
static uint32_t clock_ms(void)
{
    return (uint32_t)to_ms_since_boot(get_absolute_time());
}

/**
 * @brief Tells whether windows are refused because core 1 did not stop.
 *
 * @return True while a window is refused. The refusal lapses
 *         after OUT_STORE_REFUSED_WAIT_MS.
 */
static bool refusing(void)
{
    if (s_refused
        && (uint32_t)(clock_ms() - s_refused_ms) >= OUT_STORE_REFUSED_WAIT_MS) {
        s_refused = false;
    }
    return s_refused;
}

/** @brief Called before every window; NULL for nothing. */
static void (*s_before_window)(void);

void out_store_before_window(void (*fn)(void))
{
    s_before_window = fn;
}

/** @brief Windows opened since boot; see out_store_windows(). */
static uint32_t s_windows;

uint32_t out_store_windows(void)
{
    return s_windows;
}

/**
 * @brief True when the operation ran.
 *
 * flash_safe_execute() answers a timeout on
 * the way in (nothing ran) and on the way out (it ran) with the same code,
 * so the operation says for itself.
 *
 * @param op  The operation. Its done field is set.
 * @return True when the operation ran.
 */
static bool flash_window(flash_op_t *op)
{
    op->done = false;
    /* The watchdog fed before the wait for core 1 and the window: a reset
     * never falls into an erase or a program (loop_watch.h). */
    if (s_before_window != NULL && s_mode != STORE_OFF) {
        s_before_window();
    }
    switch (s_mode) {
    case STORE_ALONE: {
        const uint32_t irq = save_and_disable_interrupts();
        flash_op_run(op);
        restore_interrupts(irq);
        ++s_windows;
        return op->done;
    }
    case STORE_PARKABLE:
        (void)flash_safe_execute(flash_op_run, op, OUT_STORE_LOCKOUT_MS);
        /* Counted whether or not the operation ran: a refused window held
         * this core for up to OUT_STORE_LOCKOUT_MS as well. */
        ++s_windows;
        if (!op->done) {
            s_refused    = true;
            s_refused_ms = clock_ms();
        }
        return op->done;
    case STORE_OFF:
    default:
        return false;             /* the gate: no window, no lock-out */
    }
}

/**
 * @brief Erases one sector of the store inside a flash window
 *        (out_store_flash_t's erase).
 *
 * @param sector  Sector index within the store.
 * @param window_us  Receives how long the window held interrupts off, in
 *                   microseconds. Written only when the erase ran.
 * @return True when the erase ran.
 */
static bool erase_sector(uint8_t sector, uint32_t *window_us)
{
    flash_op_t op = {
        .off   = STORE_OFFSET + (uint32_t)sector * FLASH_SECTOR_SIZE,
        .erase = true,
    };
    if (!flash_window(&op)) {
        return false;
    }
    *window_us = op.window_us;
    return true;
}

/**
 * @brief The staged slot, both of its pages, in one window
 *        (out_store_flash_t's program).
 *
 * @param slot  Slot index within the store.
 * @param data  The slot's bytes, in RAM.
 * @param n     How many, whole pages.
 * @param window_us  Receives how long the window held interrupts off, in
 *                   microseconds. Written only when the program ran.
 * @return True when the program ran.
 */
static bool program_record(uint8_t slot, const uint8_t *data, size_t n,
                           uint32_t *window_us)
{
    flash_op_t op = {
        .off   = STORE_OFFSET + (uint32_t)slot * STORE_SLOT_BYTES,
        .erase = false,
        .data  = data,
        .len   = (uint32_t)n,
    };
    if (!flash_window(&op)) {
        return false;
    }
    *window_us = op.window_us;
    return true;
}

bool out_store_load(out_store_t *out)
{
    static const out_store_flash_t k_flash = {
        .store   = (const uint8_t *)(STORE_READ_BASE + STORE_OFFSET),
        .old     = (const uint8_t *)(STORE_READ_BASE + STORE_OLD_OFFSET),
        .erase   = erase_sector,
        .program = program_record,
    };
    out_store_run_init(&s_store, &k_flash);
    return out_store_run_load(&s_store, out);
}

void out_store_save(const out_store_t *cfg, uint32_t now_ms)
{
    if (s_mode != STORE_OFF) {    /* off: the set-up lives in RAM only */
        out_store_run_save(&s_store, cfg, now_ms);
    }
}

bool out_store_pending(void) { return s_store.pending; }

bool out_store_failed(void) { return out_store_run_failed(&s_store); }

bool out_store_holds_supply(const uint16_t *supply)
{
    return out_store_run_holds_supply(&s_store, supply);
}

uint32_t out_store_last_erase_us(void) { return s_store.erase_us; }

uint32_t out_store_last_program_us(void) { return s_store.program_us; }

uint8_t out_store_last_record(void) { return s_store.last_record; }

out_store_step_t out_store_tick(bool driving, uint32_t quiet_ms,
                                uint32_t now_ms)
{
    if (s_mode == STORE_OFF || driving || refusing()) {
        return OUT_STORE_IDLE;
    }
    return out_store_run_tick(&s_store, quiet_ms, now_ms);
}

bool out_store_reclaim(bool driving, uint32_t quiet_ms)
{
    return s_mode != STORE_OFF && !driving && !refusing()
           && out_store_run_reclaim(&s_store, quiet_ms);
}

/* ------------------------------------------------- the firmware update's */

bool out_store_window_open(void)
{
    return s_mode != STORE_OFF && !s_store.pending && !refusing();
}

bool out_store_flash_erase(uint32_t off)
{
    if (!out_store_range_erase_ok(off, STORE_OFFSET)) {
        return false;
    }
    flash_op_t op = { .off = off, .erase = true };
    return flash_window(&op);
}

bool out_store_flash_program(uint32_t off, const uint8_t *data, uint32_t len)
{
    if (data == NULL || !out_store_range_program_ok(off, len, STORE_OFFSET)) {
        return false;
    }
    flash_op_t op = { .off = off, .erase = false, .data = data, .len = len };
    return flash_window(&op);
}

bool out_store_flash_call(void (*fn)(void *), void *arg)
{
    if (fn == NULL) {
        return false;
    }
    flash_op_t op = { .call = fn, .arg = arg };
    return flash_window(&op);
}
