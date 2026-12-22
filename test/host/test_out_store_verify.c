/*
 * The read-back of the output store (out_store_verify.h), on a modelled
 * flash of 2 sectors with 8 slots that the store's own plan
 * (out_store_map.h) and record (out_store_rec.h) run on: a good write, a
 * record that reads back wrong, a sector that takes no program, one that
 * does not erase, and the live record and the next save after a failure.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "out_store_map.h"
#include "out_store_rec.h"
#include "out_store_verify.h"

#define SECTORS 2u
#define SLOTS   8u
#define SECTOR  (SLOTS * OUT_STORE_SLOT_BYTES)

/** The modelled flash: a program clears bits, an erase sets them. */
static _Alignas(4) uint8_t F[SECTORS * SECTOR];
static uint8_t  s_stuck;        /* bits every program leaves set in byte 100 */
static bool     s_no_program;   /* programs do nothing                       */
static bool     s_no_erase;     /* erases do nothing                         */
static unsigned s_programs, s_erases;
static out_store_save_t S;

typedef enum { ST_DONE, ST_ERASED, ST_BAD, ST_FAILED } step_t;

static void fresh(void)
{
    memset(F, 0xFF, sizeof(F));
    s_stuck = 0u;
    s_no_program = s_no_erase = false;
    s_programs = s_erases = 0u;
    memset(&S, 0, sizeof(S));
}

static void survey(out_store_rec_t r[SECTORS * SLOTS])
{
    for (unsigned i = 0; i < SECTORS * SLOTS; ++i) {
        const uint8_t *p = &F[i * OUT_STORE_SLOT_BYTES];
        uint32_t seq = 0u;
        r[i].erased = out_store_erased(p, OUT_STORE_SLOT_BYTES);
        r[i].valid  = !r[i].erased
                      && out_store_rec_check(p, OUT_STORE_SLOT_BYTES,
                                             OUT_STORE_VERSION_V8,
                                             OUT_STORE_VERSION, NULL, &seq);
        r[i].seq    = r[i].valid ? seq : 0u;
    }
}

/** The configuration's mark in the live record, -1 with none. */
static int live(void)
{
    out_store_rec_t r[SECTORS * SLOTS];
    survey(r);
    const int at = out_store_map_newest(r, SECTORS, SLOTS);
    if (at < 0) {
        return -1;
    }
    out_store_t c;
    const uint8_t *p = &F[(unsigned)at * OUT_STORE_SLOT_BYTES];
    CHECK(out_store_cfg_read(OUT_STORE_VERSION, p + sizeof(out_store_hdr_t),
                             &c));
    return (int)c.chan_cfg[0];
}

/** One pass of the store's tick with a save of @p mark pending. */
static step_t pass(uint16_t mark)
{
    out_store_rec_t r[SECTORS * SLOTS];
    survey(r);
    out_store_write_t w;
    CHECK(out_store_map_write(r, SECTORS, SLOTS, &w));
    if (w.erase_first) {
        ++s_erases;
        uint8_t *p = &F[w.erase_sector * SECTOR];
        if (!s_no_erase) {
            memset(p, 0xFF, SECTOR);
        }
        const bool ok = out_store_erased(p, SECTOR);
        const out_store_verdict_t v = out_store_save_erased(&S, ok);
        return ok ? ST_ERASED : v == OUT_STORE_SAVE_FAILED ? ST_FAILED : ST_BAD;
    }
    out_store_t c;
    memset(&c, 0, sizeof(c));
    c.chan_cfg[0] = mark;
    static _Alignas(4) uint8_t page[OUT_STORE_SLOT_BYTES];
    CHECK(out_store_rec_build(page, sizeof(page), OUT_STORE_VERSION, w.seq,
                              &c));
    ++s_programs;
    uint8_t *p = &F[w.at * OUT_STORE_SLOT_BYTES];
    if (!s_no_program) {
        for (size_t i = 0; i < sizeof(page); ++i) {
            p[i] &= (uint8_t)(page[i] | (i == 100u ? s_stuck : 0u));
        }
    }
    switch (out_store_save_wrote(&S, out_store_verify(page, p,
                                                      sizeof(page)))) {
    case OUT_STORE_SAVE_DONE:   return ST_DONE;
    case OUT_STORE_SAVE_FAILED: return ST_FAILED;
    case OUT_STORE_SAVE_AGAIN:
    default:                    return ST_BAD;
    }
}

/** A save run to its end; the passes it may take are bounded. */
static step_t save(uint16_t mark)
{
    out_store_save_asked(&S);
    for (unsigned i = 0; i < 10u; ++i) {
        const step_t s = pass(mark);
        if (s == ST_DONE || s == ST_FAILED) {
            return s;
        }
    }
    T_FAIL("a save of %u did not end", (unsigned)mark);
    return ST_BAD;
}

TEST_CASE(the_read_back_is_told_apart)
{
    uint8_t want[512], got[512];
    for (unsigned i = 0; i < sizeof(want); ++i) {
        want[i] = (uint8_t)i;
    }
    memcpy(got, want, sizeof(got));
    CHECK_EQ(out_store_verify(want, got, 512u), OUT_STORE_READ_GOOD);
    /* One bit, at either end and in the middle. */
    const unsigned at[3] = { 0u, 255u, 511u };
    for (unsigned k = 0; k < 3u; ++k) {
        got[at[k]] ^= 0x10u;
        CHECK_EQ(out_store_verify(want, got, 512u), OUT_STORE_READ_WRONG);
        got[at[k]] ^= 0x10u;
    }
    memset(got, 0xFF, sizeof(got));
    CHECK_EQ(out_store_verify(want, got, 512u), OUT_STORE_READ_NOTHING);
    got[511] = 0x7Fu;
    CHECK_EQ(out_store_verify(want, got, 512u), OUT_STORE_READ_WRONG);
    memset(got, 0x00, sizeof(got));
    CHECK_EQ(out_store_verify(want, got, 512u), OUT_STORE_READ_NOTHING);
    memset(got, 0x5A, sizeof(got));
    CHECK_EQ(out_store_verify(want, got, 512u), OUT_STORE_READ_WRONG);
}

TEST_CASE(one_bit_says_a_sector_is_not_erased)
{
    fresh();
    CHECK(out_store_erased(F, SECTOR));
    const unsigned at[4] = { 0u, 3u, 2049u, SECTOR - 1u };
    for (unsigned k = 0; k < 4u; ++k) {
        F[at[k]] = 0xFEu;
        CHECK(!out_store_erased(F, SECTOR));
        F[at[k]] = 0xFFu;
    }
}

TEST_CASE(a_good_write_is_done_at_once)
{
    fresh();
    for (uint16_t m = 1u; m <= 40u; ++m) {
        CHECK_EQ(save(m), ST_DONE);
        CHECK_EQ(live(), (int)m);
        CHECK(!S.failed);
    }
    CHECK_EQ(s_programs, 40u);
}

TEST_CASE(a_wrong_record_is_written_again_in_the_next_slot)
{
    fresh();
    CHECK_EQ(save(1u), ST_DONE);
    s_stuck = 0xFFu;
    out_store_save_asked(&S);
    CHECK_EQ(pass(2u), ST_BAD);
    CHECK_EQ(live(), 1);
    CHECK(!S.failed);
    s_stuck = 0u;
    CHECK_EQ(pass(2u), ST_DONE);
    CHECK_EQ(live(), 2);
    CHECK_EQ(s_programs, 3u);
}

TEST_CASE(three_wrong_records_are_a_failed_save)
{
    fresh();
    CHECK_EQ(save(1u), ST_DONE);
    s_stuck = 0xFFu;
    CHECK_EQ(save(2u), ST_FAILED);
    CHECK(S.failed);
    CHECK_EQ(s_programs, 1u + OUT_STORE_TRIES);
    CHECK_EQ(live(), 1);            /* a restart brings the one before */
    /* Asked again it has every attempt, and the failure stands until the
     * save is good. */
    s_stuck = 0u;
    out_store_save_asked(&S);
    CHECK(S.failed);
    CHECK_EQ(save(2u), ST_DONE);
    CHECK(!S.failed);
    CHECK_EQ(live(), 2);
}

TEST_CASE(the_set_up_in_flash_in_use_again_ends_the_failure)
{
    fresh();
    CHECK_EQ(save(1u), ST_DONE);
    s_no_program = true;
    CHECK_EQ(save(2u), ST_FAILED);
    out_store_save_kept(&S);
    CHECK(!S.failed);
    CHECK_EQ(S.tries, 0u);
}

TEST_CASE(a_flash_that_takes_no_program_fails)
{
    fresh();
    CHECK_EQ(save(1u), ST_DONE);
    s_no_program = true;
    CHECK_EQ(save(2u), ST_FAILED);
    CHECK_EQ(s_programs, 1u + OUT_STORE_TRIES);
    CHECK_EQ(live(), 1);
}

TEST_CASE(a_sector_that_does_not_erase_ends_the_save)
{
    fresh();
    /* Both sectors used: the save after 16 has to erase one. */
    for (uint16_t m = 1u; m <= 16u; ++m) {
        CHECK_EQ(save(m), ST_DONE);
    }
    s_no_erase = true;
    s_erases = 0u;
    CHECK_EQ(save(17u), ST_FAILED);
    CHECK_EQ(s_erases, OUT_STORE_TRIES);
    CHECK_EQ(live(), 16);
    s_no_erase = false;
    CHECK_EQ(save(17u), ST_DONE);
    CHECK_EQ(live(), 17);
}

int main(void)
{
    RUN(the_read_back_is_told_apart);
    RUN(one_bit_says_a_sector_is_not_erased);
    RUN(a_good_write_is_done_at_once);
    RUN(a_wrong_record_is_written_again_in_the_next_slot);
    RUN(three_wrong_records_are_a_failed_save);
    RUN(the_set_up_in_flash_in_use_again_ends_the_failure);
    RUN(a_flash_that_takes_no_program_fails);
    RUN(a_sector_that_does_not_erase_ends_the_save);
    return test_summary("out_store_verify");
}
