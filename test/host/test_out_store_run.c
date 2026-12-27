/**
 * @file
 * @brief The output store's sequence as the IOmcu runs it (out_store_run.h):
 *         load, save, the passes that write it, and the erase of a spare
 *         sector, on a modelled flash of 8KiB.
 *
 * The flash can program bits wrong, take no program, erase nothing, refuse a
 * window, or read back wrong once.
 *
 *
 * Cases: a good save, one lost attempt, a failed save, the set-up in flash
 * in use again, a good record misread, a sector that does not erase in a
 * save and in the idle erase, refused windows, a record of the layout
 * before, the times.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages.h"
#include "out_store_run.h"

#define SECTOR OUT_STORE_RANGE_SECTOR
#define QUIET  100000u

/** The modelled flash: a program clears bits, an erase sets them. */
static _Alignas(4) uint8_t F[OUT_STORE_BYTES];
static _Alignas(4) uint8_t OLD[OUT_STORE_BYTES];
static uint8_t  s_stuck;       /* bits a program leaves set in byte 100    */
static bool     s_no_program;  /* programs do nothing                      */
static bool     s_no_erase;    /* erases do nothing                        */
static bool     s_refuse;      /* no window opens                          */
static int      s_misread;     /* the program whose read-back is wrong once */
static unsigned s_programs, s_erases;
static uint32_t s_now;
static out_store_run_t R;

static bool f_erase(uint8_t sector, uint32_t *us)
{
    if (s_refuse) {
        return false;
    }
    CHECK(sector < OUT_STORE_SECTORS);
    ++s_erases;
    if (!s_no_erase) {
        memset(&F[sector * SECTOR], 0xFF, SECTOR);
    }
    *us = 18000u;
    return true;
}

static bool f_program(uint8_t slot, const uint8_t *data, size_t n,
                      uint32_t *us)
{
    if (s_refuse) {
        return false;
    }
    CHECK_EQ(n, (size_t)OUT_STORE_SLOT_BYTES);
    ++s_programs;
    uint8_t *p = &F[slot * OUT_STORE_SLOT_BYTES];
    for (size_t i = 0; !s_no_program && i < n; ++i) {
        p[i] &= (uint8_t)(data[i] | (i == 100u ? s_stuck : 0u));
    }
    *us = 1100u;
    return true;
}

static const out_store_flash_t k_flash = { F, OLD, f_erase, f_program };

static out_store_t cfg(uint16_t mark)
{
    out_store_t c;
    memset(&c, 0, sizeof(c));
    c.chan_cfg[0] = mark;
    c.supply[1]   = mark;
    return c;
}

static void fresh(void)
{
    memset(F, 0xFF, sizeof(F));
    memset(OLD, 0xFF, sizeof(OLD));
    s_stuck = 0u;
    s_no_program = s_no_erase = s_refuse = false;
    s_programs = s_erases = 0u;
    s_now = 1000u;
    out_store_run_init(&R, &k_flash);
}

/** What a restart brings back: the mark, or -1 with nothing saved. */
static int restart(void)
{
    static out_store_run_t r;
    out_store_t c;
    out_store_run_init(&r, &k_flash);
    return out_store_run_load(&r, &c) ? (int)c.chan_cfg[0] : -1;
}

/** Passes every ms until one does something, at most 3000. */
static out_store_step_t step(void)
{
    for (unsigned i = 0; i < 3000u; ++i) {
        const out_store_step_t s = out_store_run_tick(&R, QUIET, ++s_now);
        if (s != OUT_STORE_IDLE) {
            return s;
        }
    }
    return OUT_STORE_IDLE;
}

static void ask_cfg(const out_store_t *c)
{
    out_store_run_save(&R, c, s_now);
}

static void ask(uint16_t mark)
{
    const out_store_t c = cfg(mark);
    ask_cfg(&c);
}

/** The save asked for run to its end. */
static out_store_step_t run(void)
{
    for (unsigned i = 0; i < 10u; ++i) {
        const out_store_step_t s = step();
        if (s != OUT_STORE_ERASED && s != OUT_STORE_BAD) {
            return s;
        }
    }
    T_FAIL("the save did not end%s", "");
    return OUT_STORE_IDLE;
}

static out_store_step_t save(uint16_t mark)
{
    ask(mark);
    return run();
}

TEST_CASE(a_save_is_what_a_restart_brings_back)
{
    fresh();
    CHECK_EQ(restart(), -1);
    for (uint16_t m = 1u; m <= 40u; ++m) {
        CHECK_EQ(save(m), OUT_STORE_WROTE);
        CHECK_EQ(restart(), (int)m);
        CHECK(!R.pending && !out_store_run_failed(&R));
    }
    CHECK_EQ(s_programs, 40u);
    CHECK_EQ(R.program_us, 1100u);
    CHECK_EQ(R.erase_us, 18000u);
    /* The same again is not a write. */
    ask(40u);
    CHECK(!R.pending);
    CHECK_EQ(step(), OUT_STORE_IDLE);
}

TEST_CASE(a_lost_attempt_is_made_again_500ms_later)
{
    fresh();
    CHECK_EQ(save(1u), OUT_STORE_WROTE);
    s_stuck = 0xFFu;
    const uint32_t t0 = s_now;
    ask(2u);
    CHECK_EQ(step(), OUT_STORE_BAD);
    CHECK_EQ(s_now - t0, OUT_STORE_SETTLE_MS);
    CHECK(R.pending && !out_store_run_failed(&R));
    CHECK_EQ(restart(), 1);
    s_stuck = 0u;
    const uint32_t t1 = s_now;
    CHECK_EQ(step(), OUT_STORE_WROTE);
    CHECK_EQ(s_now - t1, OUT_STORE_RETRY_MS);
    CHECK_EQ(restart(), 2);
    CHECK_EQ(s_programs, 3u);
}

TEST_CASE(a_new_request_after_a_lost_attempt_has_every_attempt)
{
    fresh();
    s_stuck = 0xFFu;
    ask(2u);
    CHECK_EQ(step(), OUT_STORE_BAD);
    ask(3u);
    CHECK_EQ(R.save.tries, 0u);
    CHECK_EQ(step(), OUT_STORE_BAD);
    CHECK_EQ(step(), OUT_STORE_BAD);
    CHECK_EQ(step(), OUT_STORE_FAILED);
    CHECK_EQ(s_programs, 1u + OUT_STORE_TRIES);
}

TEST_CASE(three_wrong_records_are_a_failed_save)
{
    fresh();
    CHECK_EQ(save(1u), OUT_STORE_WROTE);
    s_stuck = 0xFFu;
    CHECK_EQ(save(2u), OUT_STORE_FAILED);
    CHECK(out_store_run_failed(&R) && !R.pending);
    CHECK_EQ(s_programs, 1u + OUT_STORE_TRIES);
    CHECK_EQ(restart(), 1);
    CHECK_EQ(step(), OUT_STORE_IDLE);       /* given up */
}

TEST_CASE(the_set_up_in_flash_in_use_again_ends_the_failure)
{
    fresh();
    CHECK_EQ(save(1u), OUT_STORE_WROTE);
    s_no_program = true;
    CHECK_EQ(save(2u), OUT_STORE_FAILED);
    s_programs = 0u;
    /* Back to what the flash holds, on a flash that still fails. */
    ask(1u);
    CHECK(!out_store_run_failed(&R));
    CHECK(!R.pending);
    CHECK_EQ(step(), OUT_STORE_IDLE);
    CHECK_EQ(s_programs, 0u);
    CHECK_EQ(restart(), 1);
    /* And what failed is asked for in earnest again. */
    ask(2u);
    CHECK(R.pending);
}

TEST_CASE(a_failure_is_said_again_only_after_1400ms)
{
    fresh();
    s_no_program = true;
    CHECK_EQ(save(2u), OUT_STORE_FAILED);
    const uint32_t t0 = s_now;
    ask(2u);
    CHECK(R.pending);
    CHECK(!out_store_run_failed(&R));       /* under way: not failed */
    unsigned under_way = 0u;
    while (!out_store_run_failed(&R) && under_way < 5000u) {
        (void)out_store_run_tick(&R, QUIET, ++s_now);
        ++under_way;
    }
    CHECK(out_store_run_failed(&R));
    CHECK_EQ(s_now - t0, 1400u);
}

/** The passes of f_program, then one byte wrong for the read-back alone. */
static bool f_program_misread(uint8_t slot, const uint8_t *data, size_t n,
                              uint32_t *us)
{
    /* The staged slot differs from the flash as a wrong read would show:
     * the comparison sees one bit, the record in flash is whole. */
    const bool ok = f_program(slot, data, n, us);
    if (ok && --s_misread == 0) {

        R.page.bytes[100] ^= 0x01u;
    }
    return ok;
}

TEST_CASE(a_good_record_read_wrong_once_is_a_good_save)
{
    static const out_store_flash_t k = { F, OLD, f_erase, f_program_misread };
    fresh();
    out_store_run_init(&R, &k);
    s_misread = 2;
    CHECK_EQ(save(1u), OUT_STORE_WROTE);
    CHECK_EQ(save(2u), OUT_STORE_WROTE);
    CHECK_EQ(s_programs, 2u);
    CHECK_EQ(restart(), 2);
    CHECK_EQ(R.last_record, 1u);
    ask(2u);
    CHECK(!R.pending);
}

TEST_CASE(a_sector_that_does_not_erase_ends_the_save)
{
    fresh();
    for (uint16_t m = 1u; m <= 16u; ++m) {
        CHECK_EQ(save(m), OUT_STORE_WROTE);
    }
    s_no_erase = true;
    s_erases = 0u;
    CHECK_EQ(save(17u), OUT_STORE_FAILED);
    CHECK_EQ(s_erases, OUT_STORE_TRIES);
    CHECK_EQ(restart(), 16);
    s_no_erase = false;
    CHECK_EQ(save(17u), OUT_STORE_WROTE);
    CHECK_EQ(restart(), 17);
}

TEST_CASE(a_spare_sector_is_erased_once)
{
    fresh();
    CHECK(!out_store_run_reclaim(&R, QUIET));       /* nothing in it */
    for (uint16_t m = 1u; m <= 9u; ++m) {
        CHECK_EQ(save(m), OUT_STORE_WROTE);
    }
    s_erases = 0u;
    CHECK(!out_store_run_reclaim(&R, OUT_STORE_QUIET_MS - 1u));
    CHECK(out_store_run_reclaim(&R, OUT_STORE_QUIET_MS));
    for (unsigned i = 0; i < 1000u; ++i) {
        CHECK(!out_store_run_reclaim(&R, QUIET));
    }
    CHECK_EQ(s_erases, 1u);
    CHECK_EQ(restart(), 9);
}

TEST_CASE(a_spare_sector_that_does_not_erase_waits_for_a_good_save)
{
    fresh();
    for (uint16_t m = 1u; m <= 9u; ++m) {
        CHECK_EQ(save(m), OUT_STORE_WROTE);
    }
    s_no_erase = true;
    s_erases = 0u;
    for (unsigned i = 0; i < 1000u; ++i) {
        CHECK(!out_store_run_reclaim(&R, QUIET));
    }
    CHECK_EQ(s_erases, 1u);
    s_no_erase = false;
    CHECK(!out_store_run_reclaim(&R, QUIET));
    CHECK_EQ(save(10u), OUT_STORE_WROTE);
    CHECK(out_store_run_reclaim(&R, QUIET));
    CHECK_EQ(s_erases, 2u);
}

/** A record of the layout before, version 7 in a one-page slot. */
static void old_record(uint8_t *at, uint16_t mark)
{
    static _Alignas(4) uint8_t page[OUT_STORE_SLOT_BYTES_V7];
    const out_store_t c = cfg(mark);
    CHECK(out_store_rec_build(page, sizeof(page), OUT_STORE_VERSION_V7, 5u,
                              &c));
    memcpy(at, page, sizeof(page));
}

TEST_CASE(a_record_of_the_layout_before_is_written_again_once)
{
    for (unsigned k = 0; k < 2u; ++k) {
        fresh();
        old_record(k == 0u ? F : OLD, 7u);
        out_store_t c;
        CHECK(out_store_run_load(&R, &c));
        CHECK_EQ(c.chan_cfg[0], 7u);
        ask_cfg(&c);                /* the same content, the new layout */
        CHECK_EQ(run(), OUT_STORE_WROTE);
        CHECK_EQ(s_programs, 1u);
        ask_cfg(&c);
        CHECK(!R.pending);
        CHECK_EQ(restart(), 7);
    }
}

TEST_CASE(a_failed_save_leaves_the_record_of_the_layout_before)
{
    for (unsigned k = 0; k < 2u; ++k) {
        fresh();
        old_record(k == 0u ? F : OLD, 7u);
        out_store_t c;
        CHECK(out_store_run_load(&R, &c));
        s_stuck = 0xFFu;
        CHECK_EQ(save(8u), OUT_STORE_FAILED);
        CHECK_EQ(restart(), 7);
        ask_cfg(&c);
        CHECK(!out_store_run_failed(&R) && !R.pending);
        CHECK_EQ(restart(), 7);
    }
}

TEST_CASE(the_supplys_wiring_is_told_from_the_live_record)
{
    fresh();
    const out_store_t a = cfg(1u);
    const out_store_t b = cfg(2u);
    CHECK(!out_store_run_holds_supply(&R, a.supply));
    CHECK_EQ(save(1u), OUT_STORE_WROTE);
    CHECK(out_store_run_holds_supply(&R, a.supply));
    CHECK(!out_store_run_holds_supply(&R, b.supply));
    s_no_program = true;
    ask(2u);
    CHECK(!out_store_run_holds_supply(&R, b.supply));   /* pending */
    CHECK_EQ(save(2u), OUT_STORE_FAILED);
    CHECK(!out_store_run_holds_supply(&R, b.supply));
    CHECK(out_store_run_holds_supply(&R, a.supply));
    /* As loaded at a start. */
    out_store_run_init(&R, &k_flash);
    out_store_t c;
    CHECK(out_store_run_load(&R, &c));
    CHECK(out_store_run_holds_supply(&R, a.supply));
}

TEST_CASE(a_refused_window_uses_no_attempt)
{
    fresh();
    s_refuse = true;
    ask(1u);
    for (unsigned i = 0; i < 10u; ++i) {
        CHECK_EQ(step(), OUT_STORE_REFUSED);
    }
    CHECK(R.pending);
    CHECK_EQ(R.save.tries, 0u);
    s_refuse = false;
    CHECK_EQ(step(), OUT_STORE_WROTE);
}

TEST_CASE(a_busy_bus_holds_a_save_1000ms_at_most)
{
    fresh();
    ask(1u);
    const uint32_t t0 = s_now;
    out_store_step_t s = OUT_STORE_IDLE;
    while (s == OUT_STORE_IDLE && s_now - t0 < 5000u) {
        s = out_store_run_tick(&R, OUT_STORE_QUIET_MS - 1u, ++s_now);
    }
    CHECK_EQ(s, OUT_STORE_WROTE);
    CHECK_EQ(s_now - t0, OUT_STORE_SETTLE_MS + OUT_STORE_GAP_WAIT_MS);
}

TEST_CASE(a_refused_window_of_every_save_and_erase_loses_nothing)
{
    fresh();
    unsigned erases_refused = 0u, idle_refused = 0u;
    for (uint16_t m = 1u; m <= 40u; ++m) {
        ask(m);
        out_store_step_t s = OUT_STORE_IDLE;
        do {
            /* The window of this pass refused first: an erase or a program. */
            const unsigned e = s_erases;
            s_refuse = true;
            CHECK_EQ(step(), OUT_STORE_REFUSED);
            CHECK(R.pending && !out_store_run_failed(&R));
            CHECK_EQ(R.save.tries, 0u);
            CHECK_EQ(restart(), m > 1u ? (int)m - 1 : -1);
            s_refuse = false;
            s = step();
            erases_refused += s_erases != e ? 1u : 0u;
        } while (s == OUT_STORE_ERASED);
        CHECK_EQ(s, OUT_STORE_WROTE);
        CHECK_EQ(restart(), (int)m);
        /* The spare sector's erase between two saves: asked for again. */
        const unsigned e = s_erases;
        s_refuse = true;
        const bool wanted = R.reclaim_wanted;
        CHECK(!out_store_run_reclaim(&R, QUIET));
        CHECK_EQ(s_erases, e);
        if (wanted && R.reclaim_wanted) {
            ++idle_refused;
            s_refuse = false;
            (void)out_store_run_reclaim(&R, QUIET);
            CHECK_EQ(s_erases, e + 1u);
            CHECK_EQ(restart(), (int)m);
        }
        s_refuse = false;
    }
    CHECK(erases_refused + idle_refused > 0u);
    CHECK(idle_refused > 0u);
}

/* The erase a save needs itself: no idle pass came between the saves. */
TEST_CASE(a_refused_erase_of_a_save_is_asked_for_again)
{
    fresh();
    unsigned refused = 0u;
    for (uint16_t m = 1u; m <= 40u; ++m) {
        ask(m);
        s_refuse = true;
        CHECK_EQ(step(), OUT_STORE_REFUSED);
        s_refuse = false;
        const out_store_step_t s = step();
        if (s == OUT_STORE_ERASED) {
            ++refused;
            CHECK_EQ(restart(), (int)m - 1);
            CHECK_EQ(step(), OUT_STORE_WROTE);
        } else {
            CHECK_EQ(s, OUT_STORE_WROTE);
        }
        CHECK_EQ(restart(), (int)m);
    }
    CHECK(refused > 0u);
}

TEST_CASE(no_configuration_loads_and_saves_nothing)
{
    fresh();
    CHECK_EQ(save(7u), OUT_STORE_WROTE);
    CHECK(!out_store_run_load(&R, NULL));
    out_store_run_save(&R, NULL, s_now);
    CHECK(!R.pending);
    CHECK_EQ(step(), OUT_STORE_IDLE);
    CHECK_EQ(restart(), 7);
}

int main(void)
{
    RUN(a_save_is_what_a_restart_brings_back);
    RUN(a_lost_attempt_is_made_again_500ms_later);
    RUN(a_new_request_after_a_lost_attempt_has_every_attempt);
    RUN(three_wrong_records_are_a_failed_save);
    RUN(the_set_up_in_flash_in_use_again_ends_the_failure);
    RUN(a_failure_is_said_again_only_after_1400ms);
    RUN(a_good_record_read_wrong_once_is_a_good_save);
    RUN(a_sector_that_does_not_erase_ends_the_save);
    RUN(a_spare_sector_is_erased_once);
    RUN(a_spare_sector_that_does_not_erase_waits_for_a_good_save);
    RUN(a_record_of_the_layout_before_is_written_again_once);
    RUN(a_failed_save_leaves_the_record_of_the_layout_before);
    RUN(the_supplys_wiring_is_told_from_the_live_record);
    RUN(a_refused_window_uses_no_attempt);
    RUN(a_busy_bus_holds_a_save_1000ms_at_most);
    RUN(a_refused_window_of_every_save_and_erase_loses_nothing);
    RUN(a_refused_erase_of_a_save_is_asked_for_again);
    RUN(no_configuration_loads_and_saves_nothing);
    return test_summary("out_store_run");
}
