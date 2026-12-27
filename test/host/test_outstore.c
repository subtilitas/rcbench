/**
 * @file
 * @brief Where a saved output binding goes in the IOmcu's flash.
 *
 * The rules under test decide two things the bench feels: how often a save
 * costs a sector erase, and what a power cut in the middle of one leaves
 * behind.  A save that erased and programmed inside one window measured
 * 19,178us on the bring-up module, and for that long the core answers no CAN
 * (Controller Area Network) frame; the erase on its own is not measured.
 * Both are checked here rather than on the board, because the board has one
 * copy of the sector and a test needs many.
 *
 * And what a record carries: version 5 everything, and a version 3 or 4
 * record an earlier build wrote read with what it lacks at its page's
 * defaults -- the supply off, the current monitors off.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "greatest.h"

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_sense.h"
#include "link_pages_sense_map.h"
#include "link_pages_supply.h"
#include "link_pages_tone.h"
#include "out_store_map.h"
#include "out_store_rec.h"
#include "outputs_pages.h"
#include "prog_port.h"
#include "sense_page.h"
#include "tone_page.h"

/* A small geometry: the rules are the same at 2 x 16, and a case that has to
 * fill a sector reads better with four slots in it. */
#define SECTORS     2u
#define PER_SECTOR  4u
#define SLOTS       (SECTORS * PER_SECTOR)

static out_store_rec_t recs[SLOTS];

static void store_erased(void)
{
    for (unsigned i = 0; i < SLOTS; ++i) {
        recs[i].erased = true;
        recs[i].valid  = false;
        recs[i].seq    = 0u;
    }
}

/* A record that reads back: magic, version and checksum all agree. */
static void record(unsigned at, uint32_t seq)
{
    recs[at].erased = false;
    recs[at].valid  = true;
    recs[at].seq    = seq;
}

/* A slot written into and not finished: the power went while it was being
 * programmed, or an erase stopped half way through it. */
static void torn(unsigned at)
{
    recs[at].erased = false;
    recs[at].valid  = false;
    recs[at].seq    = 0u;
}

static void erase(unsigned sector)
{
    for (unsigned i = 0; i < PER_SECTOR; ++i) {
        recs[sector * PER_SECTOR + i].erased = true;
        recs[sector * PER_SECTOR + i].valid  = false;
        recs[sector * PER_SECTOR + i].seq    = 0u;
    }
}

static bool plan(out_store_write_t *w)
{
    return out_store_map_write(recs, SECTORS, PER_SECTOR, w);
}

TEST_CASE(an_empty_store_writes_the_first_record)
{
    store_erased();
    CHECK_EQ(out_store_map_newest(recs, SECTORS, PER_SECTOR), -1);
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), -1);

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK_EQ(w.at, 0);
    CHECK_EQ(w.seq, 1u);
    CHECK(!w.erase_first);
}

TEST_CASE(a_save_follows_the_live_record_in_its_own_sector)
{
    store_erased();
    record(0, 1u);

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK_EQ(w.at, 1);
    CHECK_EQ(w.seq, 2u);
    CHECK(!w.erase_first);
    /* The one that matters: fifteen saves in sixteen erase nothing. */
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), -1);
}

TEST_CASE(a_full_sector_moves_into_the_one_already_erased)
{
    store_erased();
    for (unsigned i = 0; i < PER_SECTOR; ++i) {
        record(i, i + 1u);
    }

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK_EQ(w.at, PER_SECTOR);          /* the first slot of the other one */
    CHECK_EQ(w.seq, PER_SECTOR + 1u);
    CHECK(!w.erase_first);
}

/*
 * The erase that is unavoidable, and the guarantee that survives it: the
 * sector being erased is the one the store is leaving, never the one holding
 * the record that is still wanted.
 */
TEST_CASE(a_full_store_erases_the_sector_it_is_leaving)
{
    store_erased();
    for (unsigned i = 0; i < PER_SECTOR; ++i) {
        record(i, PER_SECTOR + i + 1u);      /* sector 0: the newer half */
        record(PER_SECTOR + i, i + 1u);      /* sector 1: the older half */
    }
    const int live = out_store_map_newest(recs, SECTORS, PER_SECTOR);
    CHECK_EQ(live, (int)PER_SECTOR - 1);     /* seq 2 * PER_SECTOR */

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK(w.erase_first);
    CHECK_EQ(w.erase_sector, 1);
    CHECK_EQ(w.at, PER_SECTOR);
    CHECK_EQ(w.seq, 2u * PER_SECTOR + 1u);
    /* The live record is in sector 0 and the erase is of sector 1. */
    CHECK(w.erase_sector != (unsigned)live / PER_SECTOR);
}

TEST_CASE(a_torn_record_is_skipped_rather_than_written_over)
{
    store_erased();
    record(0, 1u);
    torn(1);

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK_EQ(w.at, 2);
    CHECK_EQ(w.seq, 2u);
    CHECK(!w.erase_first);
}

/*
 * A record is the live one because of its sequence number and not because of
 * where it sits.  A store that has wrapped has its newest record at a lower
 * address than most of the older ones.
 */
TEST_CASE(the_live_record_is_the_highest_sequence_not_the_last_slot)
{
    store_erased();
    for (unsigned i = 0; i < PER_SECTOR; ++i) {
        record(PER_SECTOR + i, i + 1u);      /* sector 1: seq 1..4 */
    }
    record(0, 9u);                           /* sector 0: the live one */

    CHECK_EQ(out_store_map_newest(recs, SECTORS, PER_SECTOR), 0);

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK_EQ(w.at, 1);
    CHECK_EQ(w.seq, 10u);
    CHECK(!w.erase_first);
    /* And sector 1 is what can be erased ahead of the save that needs it. */
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), 1);
}

TEST_CASE(the_stale_sector_is_the_one_without_the_live_record)
{
    store_erased();
    record(0, 1u);
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), -1);

    record(PER_SECTOR, 2u);   /* now the live record is in sector 1 */
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), 0);

    erase(0);
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), -1);
}

/*
 * A record this build cannot read -- a store written by a firmware with a
 * different record in it -- reads as neither erased nor valid.  It costs the
 * slot it is in and nothing else: the next save goes to an erased slot rather
 * than erasing a sector to replace it.
 */
TEST_CASE(a_store_with_no_valid_record_takes_an_erased_slot)
{
    store_erased();
    torn(PER_SECTOR);

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK_EQ(w.at, 0);
    CHECK_EQ(w.seq, 1u);
    CHECK(!w.erase_first);
    /* Sector 1 holds nothing wanted and is not erased, so it is offered. */
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), 1);
}

TEST_CASE(a_store_with_nowhere_left_erases_the_first_sector)
{
    store_erased();
    for (unsigned i = 0; i < SLOTS; ++i) {
        torn(i);
    }

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK(w.erase_first);
    CHECK_EQ(w.erase_sector, 0);
    CHECK_EQ(w.at, 0);
    CHECK_EQ(w.seq, 1u);
}

/*
 * With one sector there is no other sector to keep the live record in, and
 * the erase takes it.  This is why the IOmcu configures two: the case
 * is here so the cost of one is written down rather than assumed away.
 */
TEST_CASE(one_sector_erases_the_sector_the_live_record_is_in)
{
    store_erased();
    for (unsigned i = 0; i < PER_SECTOR; ++i) {
        record(i, i + 1u);
    }

    out_store_write_t w;
    CHECK(out_store_map_write(recs, 1u, PER_SECTOR, &w));
    CHECK(w.erase_first);
    CHECK_EQ(w.erase_sector, 0);
    CHECK_EQ(w.at, 0);
    /* And nothing can be erased ahead of time, because the only sector holds
     * the record. */
    CHECK_EQ(out_store_map_stale(recs, 1u, PER_SECTOR), -1);
}

TEST_CASE(a_geometry_with_no_slots_is_refused)
{
    store_erased();
    out_store_write_t w;
    CHECK(!out_store_map_write(NULL, SECTORS, PER_SECTOR, &w));
    CHECK(!out_store_map_write(recs, 0u, PER_SECTOR, &w));
    CHECK(!out_store_map_write(recs, SECTORS, 0u, &w));
    CHECK(!out_store_map_write(recs, SECTORS, PER_SECTOR, NULL));
    /* 16 sectors of 16 slots is 256 slots, one past what a uint8_t holds. */
    CHECK(!out_store_map_write(recs, 16u, 16u, &w));
    CHECK_EQ(out_store_map_newest(recs, 0u, PER_SECTOR), -1);
    CHECK_EQ(out_store_map_stale(recs, SECTORS, 0u), -1);
}

/* One save, the way the IOmcu takes it: the erase on one pass and the
 * record on the next.  Returns whether it had to erase. */
static bool save(uint32_t *seq_written)
{
    out_store_write_t w;
    bool erased = false;
    if (!plan(&w)) {
        T_FAIL("%s", "the store refused a plan");
        return false;
    }
    if (w.erase_first) {
        /* The guarantee, checked on every save the sweeps take: the record
         * that is still wanted is not in the sector being erased. */
        const int live = out_store_map_newest(recs, SECTORS, PER_SECTOR);
        if (live >= 0 && (unsigned)live / PER_SECTOR == w.erase_sector) {
            T_FAIL("erased sector %u, which holds the live record %d",
                   w.erase_sector, live);
        }
        erase(w.erase_sector);
        erased = true;
        if (!plan(&w)) {
            T_FAIL("%s", "the store refused a plan after its erase");
            return erased;
        }
    }
    if (!recs[w.at].erased) {
        T_FAIL("slot %u is not erased and would be programmed over", w.at);
    }
    record(w.at, w.seq);
    *seq_written = w.seq;
    return erased;
}

/*
 * Sixty-four saves with nothing erased ahead of time.  The store fills both
 * sectors from erased once and erases one sector per sector-full after that,
 * which at the IOmcu's 2 x 16 slots is one erase per sixteen saves.
 * Every other save is a page program.
 */
TEST_CASE(the_store_erases_once_per_sector_of_saves)
{
    store_erased();
    unsigned erases = 0;
    uint32_t seq = 0;
    for (unsigned i = 1; i <= 8u * SLOTS; ++i) {
        if (save(&seq)) {
            ++erases;
        }
        CHECK_EQ(seq, i);
        const int live = out_store_map_newest(recs, SECTORS, PER_SECTOR);
        CHECK(live >= 0);
        CHECK_EQ(recs[live].seq, i);
    }
    CHECK_EQ(erases, 8u * SECTORS - SECTORS);
}

/*
 * And the same run with the sector erased ahead of the save that needs it,
 * which is what out_store_reclaim() does while the bus is quiet.  No save
 * pays for an erase at all.
 */
TEST_CASE(erasing_ahead_of_time_leaves_no_save_paying_for_one)
{
    store_erased();
    uint32_t seq = 0;
    for (unsigned i = 1; i <= 8u * SLOTS; ++i) {
        if (save(&seq)) {
            T_FAIL("save %u had to erase with a sector standing ready", i);
        }
        const int stale = out_store_map_stale(recs, SECTORS, PER_SECTOR);
        if (stale >= 0) {
            const int live = out_store_map_newest(recs, SECTORS, PER_SECTOR);
            CHECK(live >= 0);
            CHECK((unsigned)live / PER_SECTOR != (unsigned)stale);
            erase((unsigned)stale);
        }
    }
    CHECK_EQ(seq, 8u * SLOTS);
}

/*
 * A power cut during a save leaves the binding from before it.  The slot
 * being programmed is torn, and the record it was to replace is still the
 * live one.
 */
TEST_CASE(a_power_cut_during_a_save_leaves_the_record_before_it)
{
    store_erased();
    record(0, 1u);
    record(1, 2u);

    out_store_write_t w;
    CHECK(plan(&w));
    CHECK_EQ(w.at, 2);
    torn(w.at);                       /* the power went mid-program */

    const int live = out_store_map_newest(recs, SECTORS, PER_SECTOR);
    CHECK_EQ(live, 1);
    CHECK_EQ(recs[live].seq, 2u);
    /* And the save that follows steps over the torn slot. */
    CHECK(plan(&w));
    CHECK_EQ(w.at, 3);
    CHECK_EQ(w.seq, 3u);
}

/*
 * A power cut during an erase leaves that sector unreadable and the live
 * record where it was.  Half an erased record can read as valid only if its
 * checksum still agrees, which is why the IOmcu's checksum covers the
 * sequence number: an erase lifts bits towards 0xFF and could otherwise make
 * an old record outrank the live one.
 */
TEST_CASE(a_power_cut_during_an_erase_leaves_the_live_record)
{
    store_erased();
    record(0, 5u);
    for (unsigned i = 0; i < PER_SECTOR; ++i) {
        record(PER_SECTOR + i, i + 1u);
    }
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), 1);

    /* The erase stopped part way: two slots gone, two half written. */
    recs[PER_SECTOR].erased = true;
    recs[PER_SECTOR].valid  = false;
    recs[PER_SECTOR + 1].erased = true;
    recs[PER_SECTOR + 1].valid  = false;
    torn(PER_SECTOR + 2);
    torn(PER_SECTOR + 3);

    const int live = out_store_map_newest(recs, SECTORS, PER_SECTOR);
    CHECK_EQ(live, 0);
    CHECK_EQ(recs[live].seq, 5u);
    /* The sector is still stale, so the next quiet moment finishes the job. */
    CHECK_EQ(out_store_map_stale(recs, SECTORS, PER_SECTOR), 1);
}

/*
 * A record that was not finished, in either direction, is rejected.
 *
 * An erase sets bits and a program clears them, so a record caught in either
 * holds fewer 0 bits than it was written with.  The count that says how many
 * is itself held against its complement, and neither a set bit nor a cleared
 * one can be paid for in that pair.  Exhaustive over the 32 bit positions of
 * both words.
 */
TEST_CASE(an_unfinished_write_is_rejected)
{
    static const uint32_t counts[] = {
        0u, 1u, 2u, 17u, 255u, 256u, 0x0000FFFFuL, 0x12345678uL,
        0x7FFFFFFFuL, 0x80000000uL, 0xFFFFFFFEuL, 0xFFFFFFFFuL,
    };
    for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); ++i) {
        const uint32_t z = counts[i];
        const uint32_t inv = ~z;
        CHECK(out_store_intact(z, inv, z));
        for (unsigned b = 0; b < 32u; ++b) {
            const uint32_t bit = 1uL << b;
            /* The count word, lifted by an erase or cleared by a program. */
            if ((z & bit) == 0u) {
                CHECK(!out_store_intact(z | bit, inv, z | bit));
                CHECK(!out_store_intact(z | bit, inv, z));
            } else {
                CHECK(!out_store_intact(z & ~bit, inv, z & ~bit));
            }
            /* And the complement word. */
            if ((inv & bit) == 0u) {
                CHECK(!out_store_intact(z, inv | bit, z));
            } else {
                CHECK(!out_store_intact(z, inv & ~bit, z));
            }
        }
        /* The record's own bits, one short of what it claims: a program that
         * did not finish, or an erase that had started. */
        if (z > 0u) {
            CHECK(!out_store_intact(z, inv, z - 1u));
        }
        CHECK(!out_store_intact(z, inv, z + 1u));
    }
    /* A fully erased slot reads 0xFFFFFFFF in both words, which is a pair no
     * record is ever written with. */
    CHECK(!out_store_intact(0xFFFFFFFFuL, 0xFFFFFFFFuL, 0u));
}

/* A configuration whose every register is its own index plus @p base, so a
 * field read from the wrong place shows. */
static void numbered(out_store_t *c, uint16_t base)
{
    uint16_t *w = (uint16_t *)(void *)c;
    for (size_t i = 0; i < sizeof(*c) / sizeof(uint16_t); ++i) {
        w[i] = (uint16_t)(base + i);
    }
    /* Each slot's run one channel of its own, inside every version's
     * channels: slot s on channel s. */
    for (unsigned s = 0; s < LINK_OUT_SLOTS; ++s) {
        c->slots[s * LINK_OS_STRIDE + LINK_OS_RANGE] = LINK_OS_RANGE_OF(s, 1u);
        c->slots_hi[s * LINK_OS_STRIDE + LINK_OS_RANGE] =
            LINK_OS_RANGE_OF(8u + s, 1u);
    }
}

/* Each version appends to the one before: 64 registers of bindings, then
 * 4 of supply wiring, then 12 of sensor set-up, then 7 of the phase tap's
 * and a spare to keep the set a whole number of 32-bit words, then 16 of
 * the programming ports', then the INA3221s' map (26), whether it is in
 * force, 12 limits and a spare. */
TEST_CASE(each_record_version_carries_the_one_before_and_more)
{
    CHECK_EQ(out_store_cfg_size(3u), 128u);
    CHECK_EQ(out_store_cfg_size(4u), 136u);
    CHECK_EQ(out_store_cfg_size(5u), 160u);
    CHECK_EQ(out_store_cfg_size(6u), 176u);
    CHECK_EQ(out_store_cfg_size(7u), 208u);
    CHECK_EQ(out_store_cfg_size(8u), 288u);
    CHECK_EQ(out_store_cfg_size(9u), 416u);
    CHECK_EQ(OUT_STORE_VERSION, 9u);
    CHECK_EQ(sizeof(((out_store_t *)0)->prog),
             PROG_PORT_KEPT_COUNT * sizeof(uint16_t));
    CHECK_EQ(out_store_cfg_size(OUT_STORE_VERSION), sizeof(out_store_t));
    CHECK_EQ(sizeof(out_store_t) % 4u, 0u);
    CHECK_EQ(out_store_cfg_size(2u), 0u);
    CHECK_EQ(out_store_cfg_size(10u), 0u);
    /* A header of 20 bytes: version 7 fits one 256-byte flash page,
     * versions 8 and 9 take two. */
    CHECK_EQ(out_store_rec_size(7u), 228u);
    CHECK_EQ(out_store_rec_size(8u), 308u);
    CHECK_EQ(out_store_rec_size(9u), 436u);
    CHECK_EQ(out_store_rec_size(10u), 0u);
    CHECK(out_store_rec_size(7u) <= OUT_STORE_SLOT_BYTES_V7);
    CHECK(out_store_rec_size(8u) > 256u);
    CHECK(out_store_rec_size(9u) <= OUT_STORE_SLOT_BYTES);
    CHECK_EQ(OUT_STORE_SLOT_BYTES, 512u);
}

TEST_CASE(a_version_9_record_reads_back_whole)
{
    out_store_t in;
    out_store_t out;
    numbered(&in, 0x1000u);
    memset(&out, 0, sizeof(out));
    CHECK(out_store_cfg_read(9u, &in, &out));
    CHECK_EQ(memcmp(&in, &out, sizeof(in)), 0);
}

/* A record from before protocol 4.41: everything it carries, no slot past
 * slot 8, and channels 9 to 16 as CHAN_CFG_HI starts. */
TEST_CASE(a_version_8_record_leaves_slots_9_to_16_unbound)
{
    out_store_t in;
    out_store_t out;
    numbered(&in, 0x1100u);
    memset(&out, 0xA5, sizeof(out));
    CHECK(out_store_cfg_read(8u, &in, &out));
    CHECK_EQ(memcmp(&out, &in, offsetof(out_store_t, slots_hi)), 0);
    uint16_t cc[LINK_CC_COUNT];
    outputs_chan_cfg_defaults(cc);
    CHECK_EQ(memcmp(out.chan_cfg_hi, cc, sizeof(cc)), 0);
    CHECK_EQ(cc[LINK_CC_ROLE], LINK_CC_ROLE_SURFACE);
    for (unsigned i = 0; i < LINK_OS_COUNT; ++i) {
        CHECK_EQ(out.slots_hi[i], 0u);
    }
}

/* A record from before the map: everything it carries; the map not in
 * force, so SENSE's one part is the map again; no limit. */
TEST_CASE(a_version_7_record_keeps_everything_and_leaves_the_map_derived)
{
    out_store_t in;
    out_store_t out;
    numbered(&in, 0x1200u);
    memset(&out, 0xA5, sizeof(out));
    CHECK(out_store_cfg_read(7u, &in, &out));
    CHECK_EQ(memcmp(&out, &in, offsetof(out_store_t, sense_map)), 0);
    for (unsigned k = 0; k < LINK_SM_KEPT; ++k) {
        CHECK_EQ(out.sense_map[k], 0u);
    }
    CHECK_EQ(out.sense_map_set, 0u);
    for (unsigned c = 0; c < LINK_SM_CHANNELS; ++c) {
        CHECK_EQ(out.sense_limit[c], 0u);
    }
    CHECK_EQ(out.order, 0u);
}

/* A record as a save stages it: two pages, the record and then 0xFF. */
static uint8_t g_slot[OUT_STORE_SLOT_BYTES];

/* A record of the two-page layout: version 8 or 9. */
static bool check8(uint32_t *seq)
{
    uint16_t version = 0u;
    return out_store_rec_check(g_slot, sizeof(g_slot), 8u, 9u, &version, seq)
           && (version == 8u || version == 9u);
}

TEST_CASE(a_record_over_two_pages_is_whole_or_no_record)
{
    out_store_t cfg;
    numbered(&cfg, 0x5000u);
    CHECK(out_store_rec_build(g_slot, sizeof(g_slot), OUT_STORE_VERSION, 41u,
                              &cfg));
    uint32_t seq = 0u;
    CHECK(check8(&seq));
    CHECK_EQ(seq, 41u);
    for (size_t b = out_store_rec_size(9u); b < sizeof(g_slot); ++b) {
        CHECK_EQ(g_slot[b], 0xFFu);
    }
    /* Its configuration where the record says it is. */
    out_store_t back;
    CHECK(out_store_cfg_read(9u, g_slot + sizeof(out_store_hdr_t), &back));
    CHECK_EQ(memcmp(&back, &cfg, sizeof(cfg)), 0);
    /* The first page programmed, the second not yet: no record. */
    uint8_t keep[OUT_STORE_SLOT_BYTES];
    memcpy(keep, g_slot, sizeof(keep));
    memset(g_slot + 256, 0xFF, 256u);
    CHECK(!check8(&seq));
    /* The second page and the first not: no magic, no record. */
    memcpy(g_slot, keep, sizeof(keep));
    memset(g_slot, 0xFF, 256u);
    CHECK(!check8(&seq));
    /* One bit of the second page's configuration still erased. */
    memcpy(g_slot, keep, sizeof(keep));
    for (size_t b = 300u; b < out_store_rec_size(9u); ++b) {
        if (g_slot[b] != 0xFFu) {
            g_slot[b] = (uint8_t)(g_slot[b] | 0x01u
                                  | (uint8_t)~g_slot[b]);   /* all set */
            break;
        }
    }
    CHECK(!check8(&seq));
    /* An erase cut off: one bit lifted in the sequence number. */
    memcpy(g_slot, keep, sizeof(keep));
    g_slot[offsetof(out_store_hdr_t, seq)] |= 0x80u;
    CHECK(!check8(&seq));
    /* The record whole again, and a slot too short to hold it. */
    memcpy(g_slot, keep, sizeof(keep));
    CHECK(check8(&seq));
    CHECK(!out_store_rec_check(g_slot, 435u, 8u, 9u, NULL, NULL));
    CHECK(!out_store_rec_check(g_slot, 10u, 8u, 9u, NULL, NULL));
    CHECK(!out_store_rec_check(NULL, 512u, 8u, 9u, NULL, NULL));
    CHECK(out_store_rec_check(g_slot, 436u, 8u, 9u, NULL, NULL));
    /* An image of protocol 4.40 reads version 8 alone: no record. */
    CHECK(!out_store_rec_check(g_slot, sizeof(g_slot), 8u, 8u, NULL, NULL));
    /* An erased slot is no record. */
    memset(g_slot, 0xFF, sizeof(g_slot));
    CHECK(!check8(&seq));
    CHECK(!out_store_rec_build(NULL, sizeof(g_slot), 8u, 1u, &cfg));
    CHECK(!out_store_rec_build(g_slot, 256u, 8u, 1u, &cfg));  /* too long */
    CHECK(!out_store_rec_build(g_slot, sizeof(g_slot), 10u, 1u, &cfg));
}

/*
 * A slot whose channel run reaches the bank's channels past the link's
 * starts unbound and drives nothing.  A record of version 8 or older is
 * of a link with channels 1 to 8: a run past channel 8 meant that image's
 * bench throttle (channel 8), its programming ports (9 to 12) or no page's
 * channel.  A version 9 record, or any page, with a run past channel 16
 * reaches this image's throttle (16) and ports (17 to 20).
 */
TEST_CASE(a_kept_slot_past_the_links_channels_starts_unbound)
{
    static const uint16_t k_old[] = {
        LINK_OS_RANGE_OF(8u, 1u), LINK_OS_RANGE_OF(16u, 1u),
        LINK_OS_RANGE_OF(7u, 2u), LINK_OS_RANGE_OF(12u, 1u),
    };
    for (unsigned v = 3u; v <= 8u; ++v) {
        for (size_t k = 0; k < sizeof(k_old) / sizeof(k_old[0]); ++k) {
            out_store_t in;
            out_store_cfg_defaults(&in);
            for (unsigned s = 0; s < 2u; ++s) {
                uint16_t *r = &in.slots[s * LINK_OS_STRIDE];
                r[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
                r[LINK_OS_PIN]     = (uint16_t)(2u + s);
                r[LINK_OS_RATE_HZ] = 50u;
            }
            in.slots[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0u, 1u);
            in.slots[LINK_OS_STRIDE + LINK_OS_RANGE] = k_old[k];
            out_store_t out;
            CHECK(out_store_cfg_read((uint16_t)v, &in, &out));
            CHECK_EQ(out.slots[LINK_OS_DRIVER], LINK_DRIVER_PWM);
            CHECK_EQ(out.slots[LINK_OS_STRIDE + LINK_OS_DRIVER],
                     LINK_DRIVER_NONE);
        }
    }
    /* Version 9: channel 16 is the last a slot renders; the boot frees a
     * run past it and the bank never configures one. */
    static const struct { uint16_t range; bool kept; } k_new[] = {
        { LINK_OS_RANGE_OF(15u, 1u), true },  { LINK_OS_RANGE_OF(16u, 1u), false },
        { LINK_OS_RANGE_OF(8u, 8u), true },   { LINK_OS_RANGE_OF(9u, 8u), false },
        { LINK_OS_RANGE_OF(20u, 1u), false }, { LINK_OS_RANGE_OF(255u, 1u), false },
    };
    for (size_t k = 0; k < sizeof(k_new) / sizeof(k_new[0]); ++k) {
        out_store_t in;
        out_store_cfg_defaults(&in);
        uint16_t *r = &in.slots_hi[7u * LINK_OS_STRIDE];      /* slot 16 */
        const bool ppm = LINK_OS_CHANNELS(k_new[k].range) > 1u;
        r[LINK_OS_DRIVER]  = ppm ? LINK_DRIVER_PPM : LINK_DRIVER_PWM;
        r[LINK_OS_PIN]     = 20u;
        r[LINK_OS_RANGE]   = k_new[k].range;
        r[LINK_OS_RATE_HZ] = ppm ? 40u : 50u;
        CHECK(out_store_rec_build(g_slot, sizeof(g_slot), OUT_STORE_VERSION,
                                  3u, &in));
        out_store_t got;
        CHECK(out_store_cfg_read(OUT_STORE_VERSION,
                                 g_slot + sizeof(out_store_hdr_t), &got));
        /* As main() restores it: the two pages, held to the write rules. */
        uint16_t pages[LINK_OS_ALL];
        memcpy(pages, got.slots, sizeof(got.slots));
        memcpy(&pages[LINK_OS_COUNT], got.slots_hi, sizeof(got.slots_hi));
        CHECK_EQ(outputs_slots_free_unwritable(pages), k_new[k].kept ? 0u : 1u);
        outputs_t o;
        outputs_init(&o, 0u);
        outputs_slots_apply(&o, pages);
        CHECK_EQ(o.slot[15].driver != OUT_DRIVER_NONE, k_new[k].kept);
        /* And the bank alone, handed the raw page, configures nothing past
         * channel 16 either. */
        memcpy(&pages[LINK_OS_COUNT], got.slots_hi, sizeof(got.slots_hi));
        outputs_init(&o, 0u);
        outputs_slots_apply(&o, pages);
        CHECK_EQ(o.slot[15].driver != OUT_DRIVER_NONE, k_new[k].kept);
        for (unsigned i = 0; i < OUT_MAX_SLOTS; ++i) {
            CHECK(o.slot[i].driver == OUT_DRIVER_NONE
                  || (unsigned)o.slot[i].first_channel + o.slot[i].channels
                         <= LINK_OUT_CHANNELS_ALL);
        }
    }
}

/*
 * A 4.40 bench's motor stays bound across the update.  The binding model
 * puts a motor on a channel of its own among channels 1 to 8 with the
 * THROTTLE role on CHAN_CFG; the bank's throttle channel (8 under 4.40,
 * 16 here) has no slot and reaches the motor through that role.  The
 * slot, the role and the throttle command all come through, and the
 * record saves as version 9 and reads back the same.
 */
TEST_CASE(a_4_40_motor_keeps_its_slot_and_its_throttle_after_the_update)
{
    out_store_t in;
    out_store_cfg_defaults(&in);
    static const struct { uint16_t driver, pin, rate; uint8_t ch; bool motor; }
        k_bench[] = {
            { LINK_DRIVER_DSHOT_BIDIR, 0u, 600u, 0u, true },
            { LINK_DRIVER_PWM,         1u, 50u, 1u, true },
            { LINK_DRIVER_PWM,         2u, 50u, 2u, false },
            { LINK_DRIVER_PWM,         13u, 50u, 7u, false },
        };
    for (unsigned i = 0; i < 4u; ++i) {
        uint16_t *r = &in.slots[i * LINK_OS_STRIDE];
        r[LINK_OS_DRIVER]  = k_bench[i].driver;
        r[LINK_OS_PIN]     = k_bench[i].pin;
        r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(k_bench[i].ch, 1u);
        r[LINK_OS_RATE_HZ] = k_bench[i].rate;
        in.chan_cfg[k_bench[i].ch * LINK_CC_STRIDE + LINK_CC_ROLE] =
            (uint16_t)(k_bench[i].motor ? LINK_CC_ROLE_THROTTLE
                                      : LINK_CC_ROLE_SURFACE);
    }
    for (unsigned v = 3u; v <= 8u; ++v) {
        out_store_t got;
        CHECK(out_store_cfg_read((uint16_t)v, &in, &got));
        CHECK_EQ(memcmp(got.slots, in.slots, sizeof(in.slots)), 0);
        /* As main() restores it. */
        uint16_t pages[LINK_OS_ALL];
        memcpy(pages, got.slots, sizeof(got.slots));
        memcpy(&pages[LINK_OS_COUNT], got.slots_hi, sizeof(got.slots_hi));
        CHECK_EQ(outputs_slots_free_unwritable(pages), 0u);
        uint16_t kept[LINK_CC_ALL], cfg[LINK_CC_ALL];
        memcpy(kept, got.chan_cfg, sizeof(got.chan_cfg));
        memcpy(&kept[LINK_CC_COUNT], got.chan_cfg_hi, sizeof(got.chan_cfg_hi));
        outputs_chan_cfg_restore(cfg, kept);
        CHECK_EQ(prog_port_slots_free(pages), 0u);
        outputs_t o;
        outputs_init(&o, 0u);
        outputs_slots_apply(&o, pages);
        outputs_chan_cfg_apply(&o, cfg);
        for (unsigned i = 0; i < 4u; ++i) {
            CHECK(o.slot[i].driver != OUT_DRIVER_NONE);
            CHECK_EQ(o.slot[i].first_channel, k_bench[i].ch);
            CHECK_EQ(o.channel[k_bench[i].ch].role == OUT_ROLE_THROTTLE,
                     k_bench[i].motor);
        }
        /* The control page's throttle, as the IOmcu sets it: the bank's
         * throttle channel and every channel with the THROTTLE role. */
        (void)outputs_set(&o, (uint8_t)LINK_OUT_CHANNELS_ALL, 300u, 0u);
        (void)outputs_set_role_channels(&o, OUT_ROLE_THROTTLE,
                                        (uint8_t)(PROG_PORT_CHANNEL0
                                                  + LINK_PG_PORTS_MAX),
                                        300u, 0u);
        for (unsigned i = 0; i < 4u; ++i) {
            CHECK_EQ(outputs_command(&o, k_bench[i].ch) == 300u,
                     k_bench[i].motor);
        }
        /* Saved as version 9 and read back the same. */
        CHECK(out_store_rec_build(g_slot, sizeof(g_slot), OUT_STORE_VERSION,
                                  4u, &got));
        out_store_t back;
        CHECK(out_store_cfg_read(OUT_STORE_VERSION,
                                 g_slot + sizeof(out_store_hdr_t), &back));
        CHECK_EQ(memcmp(&back, &got, sizeof(got)), 0);
    }
}

/* The update to 4.41: a version 8 record in its two-page slot, read by this
 * build with slots 9 to 16 unbound, saved again as version 9 and read back
 * whole. */
TEST_CASE(a_version_8_record_in_flash_is_read_and_saved_as_version_9)
{
    out_store_t cfg;
    numbered(&cfg, 0x7000u);
    CHECK(out_store_rec_build(g_slot, sizeof(g_slot), 8u, 12u, &cfg));
    for (size_t b = out_store_rec_size(8u); b < sizeof(g_slot); ++b) {
        CHECK_EQ(g_slot[b], 0xFFu);
    }
    uint16_t version = 0u;
    uint32_t seq = 0u;
    CHECK(out_store_rec_check(g_slot, sizeof(g_slot), OUT_STORE_VERSION_V8,
                              OUT_STORE_VERSION, &version, &seq));
    CHECK_EQ(version, 8u);
    CHECK_EQ(seq, 12u);
    out_store_t got;
    CHECK(out_store_cfg_read(version, g_slot + sizeof(out_store_hdr_t),
                             &got));
    CHECK_EQ(memcmp(&got, &cfg, offsetof(out_store_t, slots_hi)), 0);
    CHECK_EQ(got.slots_hi[LINK_OS_DRIVER], (uint16_t)LINK_DRIVER_NONE);
    CHECK_EQ(got.chan_cfg_hi[LINK_CC_MAX_US], LINK_CC_DEFAULT_MAX);

    /* Slot 9 bound and saved: a version 9 record, slot 9 read back. */
    got.slots_hi[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    got.slots_hi[LINK_OS_PIN] = 16u;
    got.slots_hi[LINK_OS_RANGE] = LINK_OS_RANGE_OF(8u, 1u);
    got.slots_hi[LINK_OS_RATE_HZ] = 50u;
    CHECK(out_store_rec_build(g_slot, sizeof(g_slot), OUT_STORE_VERSION,
                              seq + 1u, &got));
    CHECK(out_store_rec_check(g_slot, sizeof(g_slot), OUT_STORE_VERSION_V8,
                              OUT_STORE_VERSION, &version, &seq));
    CHECK_EQ(version, 9u);
    CHECK_EQ(seq, 13u);
    out_store_t back;
    CHECK(out_store_cfg_read(version, g_slot + sizeof(out_store_hdr_t),
                             &back));
    CHECK_EQ(memcmp(&back, &got, sizeof(got)), 0);
}

/* Each layout takes its own versions: a version 7 record that starts a
 * two-page slot is not read as one of the new layout. */
TEST_CASE(a_version_7_record_belongs_to_the_one_page_layout)
{
    out_store_t cfg;
    numbered(&cfg, 0x6000u);
    /* A version 7 record as an earlier build wrote it, in a one-page
     * slot that begins a two-page one. */
    CHECK(out_store_rec_build(g_slot, sizeof(g_slot), 7u, 7u, &cfg));
    uint16_t version = 0u;
    uint32_t seq = 0u;
    CHECK(out_store_rec_check(g_slot, OUT_STORE_SLOT_BYTES_V7, 3u, 7u,
                              &version, &seq));
    CHECK_EQ(version, 7u);
    CHECK_EQ(seq, 7u);
    CHECK(!check8(NULL));
    /* And a version 8 record is not read as the one-page layout's. */
    CHECK(out_store_rec_build(g_slot, sizeof(g_slot), 8u, 8u, &cfg));
    CHECK(!out_store_rec_check(g_slot, sizeof(g_slot), 3u, 7u, NULL, NULL));
    CHECK(check8(NULL));
}

/* The store moving to two-page slots: until a version 8 record is
 * written, the sector holding the live record of the one-page layout is
 * neither erased for room nor offered for reclaim. */
TEST_CASE(the_one_page_layouts_live_sector_is_kept_until_replaced)
{
    /* 2 sectors of 8 two-page slots, none valid, none erased: the old
     * records fill both. */
    out_store_rec_t r16[16];
    memset(r16, 0, sizeof(r16));
    out_store_write_t w;
    CHECK(out_store_map_write_keep(r16, 2u, 8u, 0, &w));
    CHECK(w.erase_first);
    CHECK_EQ(w.erase_sector, 1u);
    CHECK_EQ(w.at, 8u);
    CHECK(out_store_map_write_keep(r16, 2u, 8u, 1, &w));
    CHECK_EQ(w.erase_sector, 0u);
    CHECK(out_store_map_write_keep(r16, 2u, 8u, -1, &w));
    CHECK_EQ(w.erase_sector, 0u);
    CHECK_EQ(out_store_map_stale_keep(r16, 2u, 8u, 0), 1);
    CHECK_EQ(out_store_map_stale_keep(r16, 2u, 8u, 1), 0);
    CHECK_EQ(out_store_map_stale(r16, 2u, 8u), 0);
    /* An erased slot in the kept sector is taken as it is: a program
     * there leaves the old record beside it. */
    r16[5].erased = true;
    CHECK(out_store_map_write_keep(r16, 2u, 8u, 0, &w));
    CHECK(!w.erase_first);
    CHECK_EQ(w.at, 5u);
    /* Once a version 8 record is valid the old layout counts for nothing:
     * the sector without the live record is the stale one. */
    r16[5].erased = false;
    r16[5].valid = true;
    r16[5].seq = 1u;
    CHECK_EQ(out_store_map_stale_keep(r16, 2u, 8u, 0), 1);
    r16[5].valid = false;
    r16[12].valid = true;
    r16[12].seq = 1u;
    CHECK_EQ(out_store_map_stale_keep(r16, 2u, 8u, 0), 0);
    /* One sector: nowhere else to go. */
    CHECK(out_store_map_write_keep(r16, 1u, 8u, 0, &w));
    CHECK_EQ(w.erase_sector, 0u);
}

/* A record from before the programming ports: everything it carries, and
 * port 0 on its default pin with the other ports unwired. */
TEST_CASE(a_version_6_record_keeps_its_tap_and_gives_the_port_its_default_pin)
{
    out_store_t in;
    out_store_t out;
    numbered(&in, 0x1400u);
    memset(&out, 0xA5, sizeof(out));
    CHECK(out_store_cfg_read(6u, &in, &out));
    CHECK_EQ(memcmp(out.slots, in.slots, sizeof(in.slots)), 0);
    CHECK_EQ(memcmp(out.chan_cfg, in.chan_cfg, sizeof(in.chan_cfg)), 0);
    CHECK_EQ(memcmp(out.supply, in.supply, sizeof(in.supply)), 0);
    CHECK_EQ(memcmp(out.sense, in.sense, sizeof(in.sense)), 0);
    CHECK_EQ(memcmp(out.tone, in.tone, sizeof(in.tone)), 0);
    uint16_t want[PROG_PORT_KEPT_COUNT];
    prog_port_defaults(want, PROG_PORT_DEFAULT_PIN);
    CHECK_EQ(memcmp(out.prog, want, sizeof(want)), 0);
    CHECK_EQ(out.prog[0], 13u);
    for (unsigned port = 1; port < LINK_PG_PORTS_MAX; ++port) {
        CHECK_EQ(out.prog[port * PROG_PORT_KEPT], LINK_PG_PIN_NONE);
    }
    /* The same for every older record. */
    for (uint16_t v = 3u; v < 6u; ++v) {
        memset(&out, 0xA5, sizeof(out));
        CHECK(out_store_cfg_read(v, &in, &out));
        CHECK_EQ(memcmp(out.prog, want, sizeof(want)), 0);
    }
}

TEST_CASE(a_version_5_record_keeps_its_sensors_and_leaves_the_tap_off)
{
    out_store_t in;
    out_store_t out;
    numbered(&in, 0x1800u);
    memset(&out, 0xA5, sizeof(out));
    CHECK(out_store_cfg_read(5u, &in, &out));
    CHECK_EQ(memcmp(out.slots, in.slots, sizeof(in.slots)), 0);
    CHECK_EQ(memcmp(out.chan_cfg, in.chan_cfg, sizeof(in.chan_cfg)), 0);
    CHECK_EQ(memcmp(out.supply, in.supply, sizeof(in.supply)), 0);
    CHECK_EQ(memcmp(out.sense, in.sense, sizeof(in.sense)), 0);
    uint16_t want[LINK_TN_CONFIG_COUNT];
    tone_page_defaults(want);
    CHECK_EQ(memcmp(out.tone, want, sizeof(want)), 0);
    CHECK_EQ(out.tone[LINK_TN_ENABLE], 0u);
    CHECK_EQ(out.tone[LINK_TN_PIN], 22u);
    CHECK_EQ(out.prog_func, 0u);
}

TEST_CASE(a_version_4_record_keeps_its_wiring_and_leaves_the_sensors_off)
{
    out_store_t in;
    out_store_t out;
    numbered(&in, 0x2000u);
    memset(&out, 0xA5, sizeof(out));
    CHECK(out_store_cfg_read(4u, &in, &out));
    CHECK_EQ(memcmp(out.slots, in.slots, sizeof(in.slots)), 0);
    CHECK_EQ(memcmp(out.chan_cfg, in.chan_cfg, sizeof(in.chan_cfg)), 0);
    CHECK_EQ(memcmp(out.supply, in.supply, sizeof(in.supply)), 0);
    uint16_t want[LINK_SN_CONFIG_COUNT];
    sense_page_defaults(want);
    CHECK_EQ(memcmp(out.sense, want, sizeof(want)), 0);
    CHECK_EQ(out.sense[LINK_SN_ENABLE], 0u);
    CHECK_EQ(out.tone[LINK_TN_ENABLE], 0u);
}

TEST_CASE(a_version_3_record_keeps_its_bindings_and_leaves_the_rest_off)
{
    out_store_t in;
    out_store_t out;
    numbered(&in, 0x3000u);
    memset(&out, 0xA5, sizeof(out));
    CHECK(out_store_cfg_read(3u, &in, &out));
    CHECK_EQ(memcmp(out.slots, in.slots, sizeof(in.slots)), 0);
    CHECK_EQ(memcmp(out.chan_cfg, in.chan_cfg, sizeof(in.chan_cfg)), 0);
    /* The supply as its page starts: disabled, at 19200 baud. */
    CHECK_EQ(out.supply[LINK_SP_ENABLE], 0u);
    CHECK_EQ(out.supply[LINK_SP_TX_PIN], 0u);
    CHECK_EQ(out.supply[LINK_SP_RX_PIN], 0u);
    CHECK_EQ(out.supply[LINK_SP_BAUD], 1u);
    CHECK_EQ(out.sense[LINK_SN_ENABLE], 0u);
    CHECK_EQ(out.sense[LINK_SN_SDA_PIN], 16u);
}

TEST_CASE(a_record_of_another_version_reads_as_nothing)
{
    out_store_t in;
    out_store_t out;
    out_store_t was;
    numbered(&in, 0x4000u);
    memset(&out, 0x5A, sizeof(out));
    was = out;
    CHECK(!out_store_cfg_read(2u, &in, &out));
    CHECK(!out_store_cfg_read(10u, &in, &out));
    CHECK(!out_store_cfg_read(7u, NULL, &out));
    CHECK_EQ(memcmp(&out, &was, sizeof(out)), 0);
    CHECK(!out_store_cfg_read(7u, &in, NULL));
}

int main(void)
{
    RUN(an_unfinished_write_is_rejected);
    RUN(an_empty_store_writes_the_first_record);
    RUN(a_save_follows_the_live_record_in_its_own_sector);
    RUN(a_full_sector_moves_into_the_one_already_erased);
    RUN(a_full_store_erases_the_sector_it_is_leaving);
    RUN(a_torn_record_is_skipped_rather_than_written_over);
    RUN(the_live_record_is_the_highest_sequence_not_the_last_slot);
    RUN(the_stale_sector_is_the_one_without_the_live_record);
    RUN(a_store_with_no_valid_record_takes_an_erased_slot);
    RUN(a_store_with_nowhere_left_erases_the_first_sector);
    RUN(one_sector_erases_the_sector_the_live_record_is_in);
    RUN(a_geometry_with_no_slots_is_refused);
    RUN(the_store_erases_once_per_sector_of_saves);
    RUN(erasing_ahead_of_time_leaves_no_save_paying_for_one);
    RUN(a_power_cut_during_a_save_leaves_the_record_before_it);
    RUN(a_power_cut_during_an_erase_leaves_the_live_record);
    RUN(each_record_version_carries_the_one_before_and_more);
    RUN(a_version_9_record_reads_back_whole);
    RUN(a_version_8_record_leaves_slots_9_to_16_unbound);
    RUN(a_version_7_record_keeps_everything_and_leaves_the_map_derived);
    RUN(a_record_over_two_pages_is_whole_or_no_record);
    RUN(a_version_8_record_in_flash_is_read_and_saved_as_version_9);
    RUN(a_kept_slot_past_the_links_channels_starts_unbound);
    RUN(a_4_40_motor_keeps_its_slot_and_its_throttle_after_the_update);
    RUN(a_version_7_record_belongs_to_the_one_page_layout);
    RUN(the_one_page_layouts_live_sector_is_kept_until_replaced);
    RUN(a_version_6_record_keeps_its_tap_and_gives_the_port_its_default_pin);
    RUN(a_version_5_record_keeps_its_sensors_and_leaves_the_tap_off);
    RUN(a_version_4_record_keeps_its_wiring_and_leaves_the_sensors_off);
    RUN(a_version_3_record_keeps_its_bindings_and_leaves_the_rest_off);
    RUN(a_record_of_another_version_reads_as_nothing);
    return test_summary("outstore");
}
