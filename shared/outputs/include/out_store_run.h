/**
 * @file
 * @brief The output store's sequence: what is loaded at boot, when a save is
 *        written, tried again or given up, and when a spare sector is erased.
 *
 * The IOmcu's firmware (firmware/iomcu/src/out_store.c) supplies the flash:
 * where it reads, one erase and one program, each a window that stops the
 * core.  It also holds every call back while anything is driven, core 1 did
 * not stop, or the store is off.  The rest is here, so the host suite runs
 * the sequence the board runs (test_out_store_run), on a flash that takes a
 * write wrong, not at all, or reads back wrong once.
 *
 * What the store knows of its flash is `saved`: the configuration a restart
 * brings back.  It is set by the load, by a save that read back as written,
 * and after a record that did not, from the newest valid record there is.
 *
 * Pure C: no flash API and no clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "out_store_range.h"
#include "out_store_rec.h"
#include "out_store_verify.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long after the last write the save is taken, ms. */
#define OUT_STORE_SETTLE_MS  400u

/**
 * @brief How long the bus is quiet before a window is opened in it, ms.
 *
 * The panel polls every 50ms and each poll is a run of back-to-back
 * transactions, so silence longer than any gap inside a run means the run is
 * over.  Five milliseconds is that.
 *
 * It is a minimum and nothing more.  The test says the last frame was 5ms
 * ago; it does not say how much of the gap is left, so a window can open in
 * front of the next run as well as behind the last one.  A run that has just
 * ended leaves up to 45ms before the next, which is more than the 19,178us
 * an erase and a program together measured; a 5ms lull inside a run leaves
 * whatever the run has left.  Nothing enforces the pattern either -- a write
 * from a screen arrives when a finger moves.  This narrows the odds rather
 * than removing them.
 */
#define OUT_STORE_QUIET_MS  5u

/**
 * @brief How long a settled save waits for a gap before taking one anyway, ms.
 *
 * A save that waits for ever is a binding an operator set that the next boot
 * does not have.  One second is twenty of the panel's poll periods.
 */
#define OUT_STORE_GAP_WAIT_MS  1000u

/**
 * @brief From an attempt that read back wrong to the next, ms.
 *
 * A save that fails is then under way for OUT_STORE_SETTLE_MS and two of
 * these, 1400ms at least.  For that long STATUS says no failure, and the
 * panel, which reads STATUS about every 500ms, sees the bit rise again and
 * says it again.
 */
#define OUT_STORE_RETRY_MS  500u

/**
 * @brief How many sectors the store spans, so a caller reclaiming at boot can
 * bound its loop by the store's shape rather than by the flash answering.
 */
#define OUT_STORE_SECTORS  2u

/** @brief The store's bytes. */
#define OUT_STORE_BYTES (OUT_STORE_SECTORS * OUT_STORE_RANGE_SECTOR)

/** @brief What a pass of out_store_run_tick() did. */
typedef enum {
    OUT_STORE_IDLE = 0,   /**< nothing to do, or not yet the moment for it */
    OUT_STORE_ERASED,     /**< a sector was erased; the record follows */
    OUT_STORE_WROTE,      /**< the record is in flash */
    /** @brief Core 1 did not stop within OUT_STORE_LOCKOUT_MS: nothing was
     *  written, the save stays asked for, and no window is tried for
     *  OUT_STORE_REFUSED_WAIT_MS. */
    OUT_STORE_REFUSED,
    /** @brief The erase or the record read back wrong: the save stays asked
     *  for and is tried again on a later pass (out_store_verify.h). */
    OUT_STORE_BAD,
    /** @brief As OUT_STORE_BAD with no attempt left: the save is given up,
     *  the record before it stays the live one, and out_store_run_failed()
     *  is true. */
    OUT_STORE_FAILED
} out_store_step_t;

/** @brief The flash, as the store drives it. */
typedef struct {
    /** @brief The store's OUT_STORE_BYTES, readable, 32-bit aligned. */
    const uint8_t *store;
    /** @brief The same bytes where a build without a partition table kept
     *         the store; read by the load only, never written. */
    const uint8_t *old;
    /** @brief Erases one sector of the store in a window; its length into
     *         @p us when it ran.  False when no window opened. */
    bool (*erase)(uint8_t sector, uint32_t *us);
    /** @brief Programs the @p n bytes at @p data into record slot @p slot in
     *         a window, as erase(). */
    bool (*program)(uint8_t slot, const uint8_t *data, size_t n, uint32_t *us);
} out_store_flash_t;

/** @brief The store. */
typedef struct {
    const out_store_flash_t *flash; /**< the flash                          */
    bool        pending;       /**< want waits to be written                */
    uint32_t    asked_ms;      /**< when it was asked for, ms               */
    out_store_t want;          /**< the configuration the save writes       */
    bool        known;         /**< saved is what a restart brings back     */
    bool        old_layout;    /**< saved is from a record of version 7 or
                                    older: the next save is written even
                                    with the same content                   */
    out_store_t saved;         /**< the last one read or written            */
    uint8_t     last_record;   /**< the slot of the live record             */
    /** @brief The sector of the live record of the layout before version 8,
     *         never erased while the store holds no newer one; -1 for none. */
    int         keep_sector;
    bool        reclaim_wanted; /**< a sector may be worth erasing          */
    out_store_save_t save;     /**< the save's attempts and outcome         */
    uint32_t    lost_ms;       /**< when an attempt was last lost, ms       */
    uint32_t    erase_us;      /**< how long the last erase's window was    */
    uint32_t    program_us;    /**< how long the last program's window was  */
    union {
        uint8_t  bytes[OUT_STORE_SLOT_BYTES]; /**< the slot's bytes         */
        uint32_t align;        /**< 32-bit alignment of bytes               */
    } page;                    /**< the slot staged for the next program    */
} out_store_run_t;

/**
 * @brief An empty store over @p flash, before the load.
 *
 * @param r      The store.
 * @param flash  The flash; kept, not copied.
 */
void out_store_run_init(out_store_run_t *r, const out_store_flash_t *flash);

/**
 * @brief Reads what was saved: the valid record with the highest sequence
 *        number, a record of an older layout when there is none, then one
 *        where a build without a partition table kept it.
 *
 * @param r    The store.
 * @param out  Receives the configuration; untouched when none is valid.
 * @return true when a record was read.
 */
bool out_store_run_load(out_store_run_t *r, out_store_t *out);

/**
 * @brief Asks for @p cfg to be written; restarts the settle window.
 *
 * What the flash holds already is not written.  It ends a failure as well:
 * the configuration in use is again the one a restart brings back.
 *
 * @param r       The store.
 * @param cfg     The configuration.
 * @param now_ms  The clock, ms.
 */
void out_store_run_save(out_store_run_t *r, const out_store_t *cfg,
                        uint32_t now_ms);

/**
 * @brief One look at the save asked for: at most one erase or one program,
 *        read back.
 *
 * Called only while a window may open.
 *
 * @param r         The store.
 * @param quiet_ms  How long no frame has arrived, ms.
 * @param now_ms    The clock, ms.
 * @return What was done.
 */
out_store_step_t out_store_run_tick(out_store_run_t *r, uint32_t quiet_ms,
                                    uint32_t now_ms);

/**
 * @brief Erases one sector that holds nothing still wanted, ahead of the save
 *        that would have to.
 *
 * Called only while a window may open.  A sector that does not read as
 * erased afterwards is not tried again until a save has been good.
 *
 * @param r         The store.
 * @param quiet_ms  How long no frame has arrived, ms.
 * @return true on the call that erased a sector.
 */
bool out_store_run_reclaim(out_store_run_t *r, uint32_t quiet_ms);

/**
 * @brief Whether the last save has failed and no other is under way.
 *
 * STATUS carries it as LINK_FAULT_STORE_OFF.  A save asked for takes it back
 * until its own outcome: a failure shows again after 1400ms at the earliest.
 *
 * @param r  The store.
 * @return true while the configuration in use is known not to be in flash.
 */
bool out_store_run_failed(const out_store_run_t *r);

/**
 * @brief Whether a restart finds the PD mini's wiring @p supply in flash.
 *
 * @param r       The store.
 * @param supply  SUPPLY's registers ENABLE to BAUD, LINK_SP_OUTPUT of them.
 * @return true when the live record carries the same.
 */
bool out_store_run_holds_supply(const out_store_run_t *r,
                                const uint16_t *supply);

#ifdef __cplusplus
}
#endif
