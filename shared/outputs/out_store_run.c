/**
 * @file
 * @brief The output store's sequence.
 *
 * See out_store_run.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "out_store_run.h"

#include <string.h>

#include "out_store_map.h"

/** @brief Record slots in one sector. */
#define RECORDS     (OUT_STORE_RANGE_SECTOR / OUT_STORE_SLOT_BYTES)
/** @brief Record slots in the store. */
#define SLOTS       (OUT_STORE_SECTORS * RECORDS)
/** @brief The one-page slots of version 7 and older in one sector. */
#define V7_RECORDS  (OUT_STORE_RANGE_SECTOR / OUT_STORE_SLOT_BYTES_V7)
/** @brief The one-page slots in the store. */
#define V7_SLOTS    (OUT_STORE_SECTORS * V7_RECORDS)

_Static_assert(V7_SLOTS <= 255u,
               "the store has more slots than a slot index holds");
_Static_assert(OUT_STORE_SLOT_BYTES == 2u * OUT_STORE_RANGE_PAGE
               && OUT_STORE_SLOT_BYTES_V7 == OUT_STORE_RANGE_PAGE,
               "a record slot is one flash page before version 8, two from it");

/**
 * @brief What is in the store, read out of flash rather than remembered: @p
 * n slots of @p bytes, a record of @p min_version to @p max_version taken.
 *
 * Eight kilobytes of uncached reads per call, and a call happens only when
 * something is about to be written or has read back wrong.  Holding the
 * answer in RAM instead would be a second copy of the truth that a torn
 * write could disagree with.
 *
 * @param base  The store's first byte.
 * @param recs  Receives one entry per slot.
 * @param n  Number of slots.
 * @param bytes  Bytes per slot.
 * @param min_version  Lowest record version taken.
 * @param max_version  Highest record version taken.
 */
static void survey(const uint8_t *base, out_store_rec_t *recs, uint8_t n,
                   uint32_t bytes, uint16_t min_version, uint16_t max_version)
{
    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t *p = base + (size_t)i * bytes;
        uint32_t seq = 0u;
        recs[i].erased = out_store_erased(p, bytes);
        recs[i].valid  = !recs[i].erased
                         && out_store_rec_check(p, bytes, min_version,
                                                max_version, NULL, &seq);
        recs[i].seq    = recs[i].valid ? seq : 0u;
    }
}

/**
 * @brief The newest valid record of one layout.
 *
 * @param base  The store's first byte.
 * @param v7    The one-page slots of versions 3 to 7; else the two-page
 *              slots of version 8 and later.
 * @param out   Receives the configuration.
 * @return The slot the record was read from, or -1 when none is valid.
 */
static int load_from(const uint8_t *base, bool v7, out_store_t *out)
{
    out_store_rec_t recs[V7_SLOTS];
    const uint32_t bytes = v7 ? OUT_STORE_SLOT_BYTES_V7 : OUT_STORE_SLOT_BYTES;
    const uint8_t  each  = (uint8_t)(v7 ? V7_RECORDS : RECORDS);
    survey(base, recs, (uint8_t)(OUT_STORE_SECTORS * each), bytes,
           v7 ? OUT_STORE_VERSION_V3 : OUT_STORE_VERSION_V8,
           v7 ? OUT_STORE_VERSION_V7 : OUT_STORE_VERSION);
    const int newest = out_store_map_newest(recs, OUT_STORE_SECTORS, each);
    if (newest < 0) {
        return -1;
    }
    const uint8_t *p = base + (size_t)newest * bytes;
    out_store_hdr_t h;
    memcpy(&h, p, sizeof(h));
    /* Valid, so its version is one out_store_cfg_size() knows. */
    return out_store_cfg_read(h.version, p + sizeof(h), out) ? newest : -1;
}

/**
 * @brief Reads the live record of the present layout into saved.
 *
 * With none valid, saved stands only when it came from the layout before,
 * whose record nothing here has touched.
 *
 * @param r  The store.
 * @return true when a record was read.
 */
static bool reload(out_store_run_t *r)
{
    const int at = load_from(r->flash->store, false, &r->saved);
    if (at < 0) {
        r->known = r->known && r->old_layout;
        return false;
    }
    r->known       = true;
    r->old_layout  = false;
    r->last_record = (uint8_t)at;
    return true;
}

void out_store_run_init(out_store_run_t *r, const out_store_flash_t *flash)
{
    memset(r, 0, sizeof(*r));
    r->flash          = flash;
    r->keep_sector    = -1;
    r->reclaim_wanted = true;
}

bool out_store_run_load(out_store_run_t *r, out_store_t *out)
{
    if (out == NULL) {
        return false;
    }
    if (!reload(r)) {
        /* No record of the two-page layout: one of version 7 or older in
         * its one-page slot, its sector kept until the first record of the
         * new layout is written. */
        int at = load_from(r->flash->store, true, &r->saved);
        if (at >= 0) {
            r->keep_sector = at / (int)V7_RECORDS;
        } else {
            /* Nothing saved since the partition table went in: the bindings
             * of the build before it, where that build kept them. */
            at = load_from(r->flash->old, true, &r->saved);
        }
        r->known = r->old_layout = at >= 0;
    }
    if (r->known) {
        *out = r->saved;
    }
    return r->known;
}

void out_store_run_save(out_store_run_t *r, const out_store_t *cfg,
                        uint32_t now_ms)
{
    if (cfg == NULL) {
        return;
    }
    /* A record written to say what is already saved is a slot spent on
     * nothing, and the store is written every time an operator ticks a
     * pin.  One of the older layout is written again once, in the present
     * one -- but not to repeat a save the flash has just failed. */
    if (r->known && memcmp(&r->saved, cfg, sizeof(*cfg)) == 0
        && (!r->old_layout || r->save.failed)) {
        r->pending = false;
        out_store_save_kept(&r->save);
        return;
    }
    r->want     = *cfg;
    r->asked_ms = now_ms;
    r->pending  = true;
    out_store_save_asked(&r->save);
}

/**
 * @brief What a pass whose read-back was not good returns, and the save no
 *        longer waited for once no attempt is left.
 *
 * @param r  The store.
 * @param v  The verdict, OUT_STORE_SAVE_AGAIN or OUT_STORE_SAVE_FAILED.
 * @param now_ms  The clock, ms.
 * @return OUT_STORE_BAD or OUT_STORE_FAILED.
 */
static out_store_step_t attempt_lost(out_store_run_t *r, out_store_verdict_t v,
                                     uint32_t now_ms)
{
    r->lost_ms = now_ms;
    if (v != OUT_STORE_SAVE_FAILED) {
        return OUT_STORE_BAD;
    }
    r->pending = false;
    return OUT_STORE_FAILED;
}

out_store_step_t out_store_run_tick(out_store_run_t *r, uint32_t quiet_ms,
                                    uint32_t now_ms)
{
    if (!r->pending) {
        return OUT_STORE_IDLE;
    }
    /*
     * And not until the writes have stopped.  CHAN_CFG and OUTPUTS arrive as
     * two transactions, so a save taken between them would record one page's
     * new content against the other's old, and that mismatched pair is what
     * would be restored at the next boot.
     */
    const uint32_t waited = (uint32_t)(now_ms - r->asked_ms);
    if (waited < OUT_STORE_SETTLE_MS) {
        return OUT_STORE_IDLE;
    }
    /* After an attempt that read back wrong, not at once. */
    if (r->save.tries != 0u
        && (uint32_t)(now_ms - r->lost_ms) < OUT_STORE_RETRY_MS) {
        return OUT_STORE_IDLE;
    }
    /*
     * Then into a gap in the traffic, because a frame that arrives while this
     * core is writing is a frame nobody collects.  Bounded: a bus that never
     * goes quiet must not lose the operator's binding.
     */
    if (quiet_ms < OUT_STORE_QUIET_MS
        && waited < OUT_STORE_SETTLE_MS + OUT_STORE_GAP_WAIT_MS) {
        return OUT_STORE_IDLE;
    }

    out_store_rec_t recs[SLOTS];
    survey(r->flash->store, recs, SLOTS, OUT_STORE_SLOT_BYTES,
           OUT_STORE_VERSION_V8, OUT_STORE_VERSION);
    out_store_write_t w;
    if (!out_store_map_write_keep(recs, OUT_STORE_SECTORS, RECORDS,
                                  r->keep_sector, &w)) {
        return OUT_STORE_IDLE;   /* the geometry is a compile-time constant */
    }

    /*
     * An erase and the record that follows it are two windows on two passes,
     * not one long one.  The caller services the CAN controller between
     * passes, so each window meets the controller's two empty receive buffers
     * rather than one window meeting them once.
     */
    if (w.erase_first) {
        if (!r->flash->erase(w.erase_sector, &r->erase_us)) {
            return OUT_STORE_REFUSED;
        }
        /* A sector that did not erase uses an attempt: without that the
         * plan above would ask for the same erase on every pass. */
        const bool erased = out_store_erased(
            r->flash->store + (size_t)w.erase_sector * OUT_STORE_RANGE_SECTOR,
            OUT_STORE_RANGE_SECTOR);
        const out_store_verdict_t e = out_store_save_erased(&r->save, erased);
        return erased ? OUT_STORE_ERASED : attempt_lost(r, e, now_ms);
    }

    (void)out_store_rec_build(r->page.bytes, sizeof(r->page.bytes),
                              OUT_STORE_VERSION, w.seq, &r->want);
    if (!r->flash->program(w.at, r->page.bytes, sizeof(r->page.bytes),
                           &r->program_us)) {
        return OUT_STORE_REFUSED;   /* still pending; nothing changed */
    }
    /* Read back after the window: the flash's program says nothing about
     * its outcome. */
    out_store_read_t read = out_store_verify(
        r->page.bytes, r->flash->store + (size_t)w.at * OUT_STORE_SLOT_BYTES,
        sizeof(r->page.bytes));
    if (read != OUT_STORE_READ_GOOD && reload(r)
        && memcmp(&r->saved, &r->want, sizeof(r->want)) == 0) {
        /* The read was wrong and not the record: read again it is whole,
         * the newest, and what was asked for. */
        read = OUT_STORE_READ_GOOD;
    }
    const out_store_verdict_t v = out_store_save_wrote(&r->save, read);
    if (v != OUT_STORE_SAVE_DONE) {
        return attempt_lost(r, v, now_ms);
    }
    r->last_record    = w.at;
    r->keep_sector    = -1;     /* the layout before is superseded */
    r->reclaim_wanted = true;   /* this record may have left a sector behind */
    r->saved          = r->want;
    r->known          = true;
    r->old_layout     = false;
    r->pending        = false;
    return OUT_STORE_WROTE;
}

bool out_store_run_reclaim(out_store_run_t *r, uint32_t quiet_ms)
{
    /* A pending save comes first: it takes the erase it needs itself, and
     * two erases of the same sector would be one wasted cycle. */
    if (r->pending || !r->reclaim_wanted || quiet_ms < OUT_STORE_QUIET_MS) {
        return false;
    }
    out_store_rec_t recs[SLOTS];
    survey(r->flash->store, recs, SLOTS, OUT_STORE_SLOT_BYTES,
           OUT_STORE_VERSION_V8, OUT_STORE_VERSION);
    const int stale = out_store_map_stale_keep(recs, OUT_STORE_SECTORS,
                                               RECORDS, r->keep_sector);
    if (stale < 0) {
        r->reclaim_wanted = false;
        return false;
    }
    if (!r->flash->erase((uint8_t)stale, &r->erase_us)) {
        return false;
    }
    /* A sector that did not erase would be found stale again on the next
     * pass, and every pass after it. */
    r->reclaim_wanted = out_store_erased(
        r->flash->store + (size_t)stale * OUT_STORE_RANGE_SECTOR,
        OUT_STORE_RANGE_SECTOR);
    return r->reclaim_wanted;
}

bool out_store_run_failed(const out_store_run_t *r)
{
    return r->save.failed && !r->pending;
}

bool out_store_run_holds_supply(const out_store_run_t *r,
                                const uint16_t *supply)
{
    return r->known
           && memcmp(r->saved.supply, supply, sizeof(r->saved.supply)) == 0;
}
