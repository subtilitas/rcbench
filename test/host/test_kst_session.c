/**
 * @file
 * @brief KST session against a simulated servo: entry, the read passes, a
 *         plan's writes with read-back, retry and roll-back, the full verify,
 *         and what the master does on the wire while it runs them.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "kst_session.h"
#include "kst_sim.h"

static sim_t g_sim;
static sim_t g_sim_b;
static kst_session_t g_ses;
static kst_session_t g_ses_b;

#define BIT(reg) ((uint32_t)1 << (reg))

/* A servo and a session that has not entered yet. */
static void fresh(sim_t *sim, kst_session_t *s)
{
    kst_driver_t d;

    sim_init(sim);
    d = sim_driver(sim);
    CHECK(kst_session_init(s, &d));
}

static void enter(sim_t *sim, kst_session_t *s)
{
    CHECK_EQ(kst_session_enter(s), KST_SES_BUSY);
    CHECK_EQ(sim_run(sim, s), KST_SES_OK);
    /* The gaps of the entry sequence are its own; the cases measure what
     * follows. */
    sim->min_gap_us = 0xFFFFFFFFu;
    sim->min_gap_after_silence_us = 0xFFFFFFFFu;
}

static void read_all(sim_t *sim, kst_session_t *s)
{
    CHECK_EQ(kst_session_read_all(s), KST_SES_BUSY);
    CHECK_EQ(sim_run(sim, s), KST_SES_OK);
}

/* In programming mode with the image read. */
static void up(sim_t *sim, kst_session_t *s)
{
    fresh(sim, s);
    enter(sim, s);
    read_all(sim, s);
}

static kst_ses_t run_plan(sim_t *sim, kst_session_t *s, const kst_plan_t *plan)
{
    const kst_ses_t r = kst_session_write(s, plan, false);

    return r == KST_SES_BUSY ? sim_run(sim, s) : r;
}

/* A plan that sets one field of the session's image. */
static kst_plan_t edit_plan(const kst_session_t *s, kst_field_id_t id,
                            unsigned raw)
{
    kst_image_t target = s->image;
    kst_plan_t plan;

    CHECK(kst_field_edit(&target, id, (uint16_t)raw));
    CHECK_EQ(kst_plan_edit(&s->image, &target, 0, &plan, NULL), KST_PLAN_OK);
    return plan;
}

/* What no session may do, whatever the servo does. */
static void conduct(const sim_t *sim)
{
    CHECK_EQ(sim->n_bad_frames, 0);
    CHECK_EQ(sim->n_bad_writes, 0);
    CHECK_EQ(sim->n_overlap, 0);
    CHECK(sim->min_gap_us >= KST_GAP_US);
    CHECK(sim->min_gap_after_silence_us >= KST_GAP_AFTER_FAULT_US);
}

static bool servo_holds(const sim_t *sim, const kst_image_t *img)
{
    return memcmp(sim->reg, img->r, KST_REG_COUNT) == 0;
}

/* The next 3 reads of @p reg after @p skip answer 3 different wrong
 * values: with 2 true reads left in 5, no 3 agree. */
static void spoil_reads(sim_t *sim, int reg, unsigned skip)
{
    sim_add_fault(sim, SIM_READ, reg, skip, 1, SIM_F_READ_VALUE, 0xE1);
    sim_add_fault(sim, SIM_READ, reg, skip, 1, SIM_F_READ_VALUE, 0xE2);
    sim_add_fault(sim, SIM_READ, reg, skip, 1, SIM_F_READ_VALUE, 0xE3);
}

/* --- init and arguments --------------------------------------------------------- */

TEST_CASE(a_driver_without_all_3_functions_is_refused)
{
    sim_init(&g_sim);
    {
        kst_driver_t d = sim_driver(&g_sim);

        CHECK(!kst_session_init(NULL, &d));
        CHECK(!kst_session_init(&g_ses, NULL));
        d.start = NULL;
        CHECK(!kst_session_init(&g_ses, &d));
        d = sim_driver(&g_sim);
        d.poll = NULL;
        CHECK(!kst_session_init(&g_ses, &d));
        d = sim_driver(&g_sim);
        d.now_us = NULL;
        CHECK(!kst_session_init(&g_ses, &d));
        /* Such a session starts nothing. */
        CHECK_EQ(kst_session_enter(&g_ses), KST_SES_ERR_ARG);
        CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_ERR_ARG);
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_OK);
        d = sim_driver(&g_sim);
        CHECK(kst_session_init(&g_ses, &d));
    }
    CHECK_EQ(g_ses.in_mode, 0);
    CHECK_EQ(g_ses.has_image, 0);
    CHECK_EQ(g_ses.has_backup, 0);
    CHECK_EQ(g_ses.locked, 0);
    CHECK_EQ(g_sim.n_frames, 0);
}

TEST_CASE(missing_arguments_are_refused)
{
    const kst_image_t img = sim_bench_image();
    kst_plan_t plan;

    CHECK_EQ(kst_session_enter(NULL), KST_SES_ERR_ARG);
    CHECK_EQ(kst_session_read_all(NULL), KST_SES_ERR_ARG);
    CHECK_EQ(kst_session_verify(NULL, &img), KST_SES_ERR_ARG);
    CHECK_EQ(kst_plan_release_pairing(&img, &plan), KST_PLAN_OK);
    CHECK_EQ(kst_session_write(NULL, &plan, false), KST_SES_ERR_ARG);
    CHECK_EQ(kst_session_step(NULL), KST_SES_ERR_ARG);
    kst_session_abort(NULL);
    kst_session_power_cycled(NULL);

    up(&g_sim, &g_ses);
    CHECK_EQ(kst_session_verify(&g_ses, NULL), KST_SES_ERR_ARG);
    CHECK_EQ(g_ses.result, KST_SES_ERR_ARG);
    CHECK_EQ(kst_session_write(&g_ses, NULL, false), KST_SES_ERR_ARG);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_ARG);
}

TEST_CASE(nothing_but_enter_runs_outside_programming_mode)
{
    const kst_image_t img = sim_bench_image();
    kst_plan_t plan;

    fresh(&g_sim, &g_ses);
    CHECK_EQ(kst_plan_release_pairing(&img, &plan), KST_PLAN_OK);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(g_ses.result, KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(kst_session_verify(&g_ses, &img), KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(g_sim.n_frames, 0);
}

TEST_CASE(one_operation_runs_at_a_time)
{
    const kst_image_t img = sim_bench_image();
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    CHECK_EQ(kst_plan_release_pairing(&img, &plan), KST_PLAN_OK);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_ERR_BUSY);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_ERR_BUSY);
    CHECK_EQ(kst_session_verify(&g_ses, &img), KST_SES_ERR_BUSY);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BUSY);
    /* The running operation is not disturbed. */
    CHECK_EQ(g_ses.result, KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_sim.n_reads, 2u * 96u);
    conduct(&g_sim);
}

/* --- entry --------------------------------------------------------------------- */

TEST_CASE(entry_holds_the_line_low_100_ms_then_reads_and_syncs)
{
    fresh(&g_sim, &g_ses);
    g_sim.now_us = 777;
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(g_ses.result, KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.result, KST_SES_OK);
    CHECK_EQ(g_ses.in_mode, 1);
    CHECK(g_sim.in_mode);
    CHECK_EQ(g_sim.n_frames, 2);
    CHECK_EQ(g_sim.log[0].kind, SIM_READ);
    CHECK_EQ(g_sim.log[0].reg, 0x01);
    CHECK(g_sim.log[0].t_us - 777u >= KST_ENTRY_LOW_US);
    CHECK(g_sim.log[0].t_us - 777u < KST_ENTRY_LOW_US + 200u);
    CHECK_EQ(g_sim.log[1].kind, SIM_SYNC);
    /* The acknowledge: flags 10, value 00. */
    CHECK_EQ(g_ses.last_reply.result, KST_RX_OK);
    CHECK_EQ(g_ses.last_reply.flags, 2);
    CHECK_EQ(g_ses.last_reply.value, 0);
    /* 3ms after the read that nothing answered, not 20ms. */
    CHECK(g_sim.min_gap_after_silence_us >= KST_GAP_US);
    CHECK(g_sim.min_gap_after_silence_us < KST_GAP_US + 200u);
    CHECK_EQ(g_ses.stats.replies, 1);
    CHECK_EQ(g_ses.stats.faults, 1);
    CHECK_EQ(g_sim.n_bad_frames, 0);
    CHECK_EQ(g_sim.n_overlap, 0);
    /* The result again on every later call. */
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_OK);
    CHECK_EQ(g_sim.n_frames, 2);
}

TEST_CASE(a_servo_already_in_the_mode_answers_the_first_read)
{
    fresh(&g_sim, &g_ses);
    g_sim.in_mode = true;
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.in_mode, 1);
    CHECK_EQ(g_sim.n_frames, 1);
    CHECK_EQ(g_sim.n_syncs, 0);
    CHECK_EQ(g_ses.last_reply.flags, 3);
    CHECK_EQ(g_ses.last_reply.value, 0xF5);
}

TEST_CASE(a_servo_in_the_mode_does_not_acknowledge_a_sync)
{
    /* The first read is lost; the sync is not answered; the last read is. */
    fresh(&g_sim, &g_ses);
    g_sim.in_mode = true;
    sim_add_fault(&g_sim, SIM_READ, -1, 0, 1, SIM_F_NO_REPLY, 0);
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.in_mode, 1);
    CHECK_EQ(g_sim.n_frames, 3);
    CHECK_EQ(g_sim.log[0].kind, SIM_READ);
    CHECK_EQ(g_sim.log[1].kind, SIM_SYNC);
    CHECK_EQ(g_sim.log[2].kind, SIM_READ);
    CHECK_EQ(g_sim.log[2].reg, 0x01);
    CHECK(g_sim.min_gap_us >= KST_GAP_US);
    CHECK(g_sim.min_gap_after_silence_us < KST_GAP_US + 200u);
}

TEST_CASE(a_lost_acknowledge_is_found_by_the_last_read)
{
    fresh(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_SYNC, -1, 0, 1, SIM_F_NO_REPLY, 0);
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.in_mode, 1);
    CHECK_EQ(g_sim.n_frames, 3);
}

TEST_CASE(no_servo_ends_the_entry_after_read_sync_read)
{
    fresh(&g_sim, &g_ses);
    g_sim.powered = false;
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_NO_SERVO);
    CHECK_EQ(g_ses.result, KST_SES_ERR_NO_SERVO);
    CHECK_EQ(g_ses.in_mode, 0);
    CHECK_EQ(g_sim.n_frames, 3);
    CHECK_EQ(g_ses.last_reply.result, KST_RX_NO_REPLY);
    CHECK_EQ(g_ses.stats.faults, 3);
    CHECK_EQ(g_ses.stats.replies, 0);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_ERR_NOT_IN_MODE);
    /* A second try is a whole sequence again. */
    g_sim.powered = true;
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_sim.n_frames, 5);
    CHECK(g_sim.log[3].t_us - g_sim.log[2].t_us >= KST_ENTRY_LOW_US);
    CHECK_EQ(g_sim.n_overlap, 0);
}

TEST_CASE(an_acknowledge_at_another_bit_rate_is_no_entry)
{
    /* Half-cell 51.15us: half the bit rate.  No other rate is tried. */
    fresh(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_SYNC, -1, 0, 1, SIM_F_SHAPE_HALF, 51150);
    sim_add_fault(&g_sim, SIM_READ, -1, 0, 2, SIM_F_NO_REPLY, 0);
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_NO_SERVO);
    CHECK_EQ(g_ses.in_mode, 0);
    CHECK_EQ(g_sim.n_frames, 3);
}

/* --- read all ------------------------------------------------------------------ */

TEST_CASE(read_all_is_3_passes_over_32_registers)
{
    const kst_image_t bench = sim_bench_image();

    up(&g_sim, &g_ses);
    CHECK_EQ(g_sim.n_reads, 96);
    CHECK_EQ(g_sim.n_frames, 2 + 96);
    for (unsigned i = 0; i < 96u; ++i) {
        CHECK_EQ(g_sim.log[2u + i].kind, SIM_READ);
        CHECK_EQ(g_sim.log[2u + i].reg, i % 32u);
    }
    CHECK_EQ(g_ses.has_image, 1);
    CHECK_EQ(g_ses.has_backup, 1);
    CHECK_EQ(g_ses.fingerprint_ok, 1);
    CHECK_EQ(g_ses.fingerprint.rules, 0);
    CHECK_EQ(g_ses.bad_regs, 0);
    CHECK_EQ(memcmp(&g_ses.image, &bench, sizeof(bench)), 0);
    CHECK_EQ(memcmp(&g_ses.backup, &bench, sizeof(bench)), 0);
    CHECK_EQ(g_ses.locked, 0);
    /* Timing of the reads, as the servo sends them. */
    CHECK_EQ(g_ses.stats.replies, 97);
    CHECK_EQ(g_ses.stats.faults, 1);
    CHECK(g_ses.stats.delay_min_ns >= 437000u);
    CHECK(g_ses.stats.delay_max_ns <= 439000u);
    CHECK(g_ses.stats.delay_min_ns <= g_ses.stats.delay_max_ns);
    CHECK(g_ses.stats.half_min_ns >= 25500u);
    CHECK(g_ses.stats.half_max_ns <= 25650u);
    CHECK(g_ses.stats.half_min_ns <= g_ses.stats.half_max_ns);
    /* 3ms between a reply window and the next frame, and no more than a
     * step of the caller on top. */
    conduct(&g_sim);
    CHECK(g_sim.min_gap_us < KST_GAP_US + 200u);
}

TEST_CASE(the_first_image_read_stays_the_backup)
{
    const kst_image_t bench = sim_bench_image();

    up(&g_sim, &g_ses);
    g_sim.reg[0x03] = 0x21;
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_ses.image.r[0x03], 0x21);
    CHECK_EQ(memcmp(&g_ses.backup, &bench, sizeof(bench)), 0);
}

TEST_CASE(one_deviating_read_costs_2_more_passes)
{
    up(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_READ, 0x05, 0, 1, SIM_F_READ_VALUE, 0x00);
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_sim.n_reads, 96 + 160);
    CHECK_EQ(g_ses.image.r[0x05], 0x77);
    CHECK_EQ(g_ses.bad_regs, 0);
    conduct(&g_sim);
}

TEST_CASE(three_equal_reads_in_5_are_enough_and_2_are_not)
{
    /* 2 wrong reads, 3 true ones. */
    up(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_READ, 0x05, 1, 2, SIM_F_READ_VALUE, 0x00);
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_sim.n_reads, 96 + 160);
    CHECK_EQ(g_ses.image.r[0x05], 0x77);

    /* 3 different wrong reads, 2 true ones. */
    up(&g_sim, &g_ses);
    spoil_reads(&g_sim, 0x05, 0);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_READ);
    CHECK_EQ(g_sim.n_reads, 96 + 160);
    CHECK(g_ses.bad_regs == BIT(0x05));
    /* The image is the last good one. */
    CHECK_EQ(g_ses.image.r[0x05], 0x77);
    CHECK_EQ(g_ses.has_image, 1);

    /* 2 lost reads and 1 wrong one: 2 true ones are left. */
    up(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_READ, 0x1F, 0, 2, SIM_F_NO_REPLY, 0);
    sim_add_fault(&g_sim, SIM_READ, 0x1F, 0, 1, SIM_F_READ_VALUE, 0x01);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_READ);
    CHECK(g_ses.bad_regs == BIT(0x1F));
    conduct(&g_sim);
}

TEST_CASE(a_first_read_that_fails_leaves_no_backup)
{
    kst_plan_t plan;

    fresh(&g_sim, &g_ses);
    enter(&g_sim, &g_ses);
    spoil_reads(&g_sim, 0x00, 0);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_READ);
    CHECK(g_ses.bad_regs == BIT(0x00));
    CHECK_EQ(g_ses.has_image, 0);
    CHECK_EQ(g_ses.has_backup, 0);
    {
        const kst_image_t img = sim_bench_image();

        CHECK_EQ(kst_plan_release_pairing(&img, &plan), KST_PLAN_OK);
    }
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_NO_BACKUP);
    CHECK_EQ(g_ses.result, KST_SES_ERR_NO_BACKUP);
    CHECK_EQ(g_sim.n_writes, 0);
}

TEST_CASE(a_pass_without_a_single_reply_is_no_servo)
{
    up(&g_sim, &g_ses);
    g_sim.powered = false;
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_NO_SERVO);
    CHECK_EQ(g_sim.n_frames, 2 + 96 + 32);
    CHECK(g_ses.bad_regs == 0xFFFFFFFFu);
    /* 20ms after every window that held nothing. */
    conduct(&g_sim);
    CHECK(g_sim.min_gap_after_silence_us < KST_GAP_AFTER_FAULT_US + 200u);
    /* The image read before is kept. */
    CHECK_EQ(g_ses.has_image, 1);
}

TEST_CASE(a_servo_that_goes_silent_in_a_later_pass_is_no_servo)
{
    /* The supply drops after pass 1 and after pass 2. */
    for (unsigned pass = 1; pass < KST_READ_PASSES; ++pass) {
        unsigned frames;

        up(&g_sim, &g_ses);
        CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
        while (g_sim.busy || g_sim.n_reads < 96u + 32u * pass) {
            CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
            g_sim.now_us += 100u;
        }
        frames = g_sim.n_frames;
        g_sim.powered = false;
        CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_NO_SERVO);
        /* The read ends with the silent pass. */
        CHECK_EQ(g_sim.n_frames, frames + 32u);
        CHECK_EQ(g_ses.has_image, 1);
        conduct(&g_sim);
    }
}

TEST_CASE(a_lost_reply_is_followed_by_20_ms_of_silence)
{
    up(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_READ, 0x07, 0, 1, SIM_F_NO_REPLY, 0);
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_sim.n_reads, 96 + 160);
    CHECK_EQ(g_ses.stats.faults, 2);
    conduct(&g_sim);
    CHECK(g_sim.min_gap_after_silence_us < KST_GAP_AFTER_FAULT_US + 200u);
    CHECK(g_sim.min_gap_us < KST_GAP_US + 200u);
}

/* A read-all with one reply bent; returns the number of reads it took. */
static unsigned reads_with(sim_action_t action, uint32_t arg,
                           kst_rx_t *result)
{
    up(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_READ, 0x1F, 0, 1, action, arg);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    /* Pass 0, register 0x1F: 32 reads in. */
    while (g_sim.n_reads < 96u + 32u || g_sim.busy) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    *result = g_ses.last_reply.result;
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.image.r[0x1F], 0x00);
    conduct(&g_sim);
    return g_sim.n_reads - 96u;
}

TEST_CASE(a_reply_outside_its_time_or_rate_is_not_taken)
{
    kst_rx_t rx = KST_RX_OK;

    /* The accept window of a read reply is 350us to 600us. */
    CHECK_EQ(reads_with(SIM_F_SHAPE_DELAY, 350000, &rx), 96);
    CHECK_EQ(rx, KST_RX_OK);
    CHECK_EQ(g_ses.stats.delay_min_ns, 350000);
    CHECK_EQ(reads_with(SIM_F_SHAPE_DELAY, 349000, &rx), 160);
    CHECK(rx != KST_RX_OK);
    CHECK_EQ(reads_with(SIM_F_SHAPE_DELAY, 600000, &rx), 96);
    CHECK_EQ(rx, KST_RX_OK);
    CHECK_EQ(g_ses.stats.delay_max_ns, 600000);
    CHECK_EQ(reads_with(SIM_F_SHAPE_DELAY, 601000, &rx), 160);
    CHECK_EQ(rx, KST_RX_LATE);

    /* Half-cell 25.575us +/- 5%. */
    CHECK_EQ(reads_with(SIM_F_SHAPE_HALF, KST_RX_HALF_CELL_MIN_NS, &rx), 96);
    CHECK_EQ(rx, KST_RX_OK);
    CHECK_EQ(g_ses.stats.half_min_ns, KST_RX_HALF_CELL_MIN_NS);
    CHECK_EQ(reads_with(SIM_F_SHAPE_HALF, KST_RX_HALF_CELL_MIN_NS - 100u, &rx),
             160);
    CHECK(rx != KST_RX_OK);
    CHECK_EQ(reads_with(SIM_F_SHAPE_HALF, KST_RX_HALF_CELL_MAX_NS, &rx), 96);
    CHECK_EQ(rx, KST_RX_OK);
    CHECK_EQ(g_ses.stats.half_max_ns, KST_RX_HALF_CELL_MAX_NS);
    CHECK_EQ(reads_with(SIM_F_SHAPE_HALF, KST_RX_HALF_CELL_MAX_NS + 100u, &rx),
             160);
    CHECK(rx != KST_RX_OK);

    /* A 1us pulse inside a cell is dropped and counted. */
    CHECK_EQ(reads_with(SIM_F_SHAPE_GLITCH, 30000, &rx), 96);
    CHECK_EQ(rx, KST_RX_OK);
}

/* --- writes -------------------------------------------------------------------- */

TEST_CASE(a_write_is_read_before_read_back_twice_and_verified_in_full)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    /* The plan is copied. */
    memset(&plan, 0xFF, sizeof(plan));
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_sim.n_reads, 96 + 96 + 2 + 96);
    CHECK_EQ(g_sim.log[2 + 96 + 96].kind, SIM_WRITE);
    CHECK_EQ(g_sim.log[2 + 96 + 96].reg, 0x03);
    CHECK_EQ(g_sim.log[2 + 96 + 96].value, 19);
    CHECK_EQ(g_sim.log[2 + 96 + 97].kind, SIM_READ);
    CHECK_EQ(g_sim.log[2 + 96 + 97].reg, 0x03);
    CHECK_EQ(g_sim.log[2 + 96 + 98].kind, SIM_READ);
    CHECK_EQ(g_sim.log[2 + 96 + 98].reg, 0x03);
    CHECK_EQ(g_sim.log[2 + 96 + 99].reg, 0x00);
    CHECK_EQ(g_sim.reg[0x03], 19);
    CHECK_EQ(g_ses.image.r[0x03], 19);
    CHECK_EQ(g_ses.backup.r[0x03], 20);
    CHECK_EQ(g_ses.step_index, 1);
    CHECK_EQ(g_ses.diff_regs, 0);
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);
}

TEST_CASE(a_plan_of_no_writes_reads_and_ends)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    CHECK_EQ(kst_plan_edit(&g_ses.image, &g_ses.image, 0, &plan, NULL),
             KST_PLAN_OK);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_sim.n_reads, 96 + 96);
}

TEST_CASE(max_duty_goes_to_02_then_to_01)
{
    kst_plan_t plan;
    unsigned at = 2 + 96 + 96;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_DUTY, 200);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 2);
    CHECK_EQ(g_sim.log[at].kind, SIM_WRITE);
    CHECK_EQ(g_sim.log[at].reg, 0x02);
    CHECK_EQ(g_sim.log[at + 3].kind, SIM_WRITE);
    CHECK_EQ(g_sim.log[at + 3].reg, 0x01);
    CHECK_EQ(g_sim.reg[0x01], 200);
    CHECK_EQ(g_sim.reg[0x02], 200);
    CHECK_EQ(g_ses.step_index, 2);
    conduct(&g_sim);
}

TEST_CASE(the_reply_to_a_write_is_not_what_the_write_is_judged_by)
{
    kst_plan_t plan;

    /* No reply to the write at all. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, -1, 0, 1, SIM_F_NO_REPLY, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_ses.stats.faults, 2);
    conduct(&g_sim);
    CHECK(g_sim.min_gap_after_silence_us < KST_GAP_AFTER_FAULT_US + 200u);

    /* A reply before 3.3ms and one after 4.2ms. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, -1, 0, 1, SIM_F_SHAPE_DELAY, 3299000);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_ses.stats.faults, 2);
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, -1, 0, 1, SIM_F_SHAPE_DELAY, 4201000);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_ses.stats.faults, 2);
    /* At the bounds the reply counts. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, -1, 0, 1, SIM_F_SHAPE_DELAY, 3300000);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_ses.stats.faults, 1);
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, -1, 0, 1, SIM_F_SHAPE_DELAY, 4200000);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_ses.stats.faults, 1);
    /* The write timing is not in the read statistics. */
    CHECK(g_ses.stats.delay_max_ns <= 439000u);
}

TEST_CASE(a_lost_read_back_is_settled_by_a_full_read)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    /* 3 reads of 0x03 before the write, then the first read-back. */
    sim_add_fault(&g_sim, SIM_READ, 0x03, 3, 1, SIM_F_NO_REPLY, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_sim.n_reads, 96 + 96 + 2 + 96 + 96);

    /* The second read-back wrong. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_READ, 0x03, 4, 1, SIM_F_READ_VALUE, 20);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_sim.n_reads, 96 + 96 + 2 + 96 + 96);
    conduct(&g_sim);
}

TEST_CASE(a_write_that_does_not_take_is_tried_3_times)
{
    kst_plan_t plan;

    /* 2 writes ignored: the third takes. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 2, SIM_F_WRITE_IGNORE, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 3);
    CHECK_EQ(g_sim.reg[0x03], 19);
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);

    /* 3 writes ignored: given up, nothing to undo. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 3, SIM_F_WRITE_IGNORE, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_WRITE_FAILED);
    CHECK_EQ(g_sim.n_writes, 3);
    CHECK_EQ(g_sim.reg[0x03], 20);
    CHECK_EQ(g_ses.image.r[0x03], 20);
    CHECK_EQ(g_ses.step_index, 0);
    CHECK_EQ(g_ses.locked, 0);
    /* Every write is followed by reads, never by another write. */
    for (unsigned i = 0; i + 1u < g_sim.n_frames; ++i) {
        if (g_sim.log[i].kind == SIM_WRITE) {
            CHECK_EQ(g_sim.log[i + 1u].kind, SIM_READ);
        }
    }
    conduct(&g_sim);
    /* The session takes the next plan. */
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.reg[0x03], 19);
}

TEST_CASE(a_failed_write_keeps_the_steps_that_were_settled_before_it)
{
    kst_image_t target;
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    target = g_ses.image;
    CHECK(kst_field_edit(&target, KST_F_BOOST, 19));
    CHECK(kst_field_edit(&target, KST_F_DEAD_BAND, 50));
    CHECK_EQ(kst_plan_edit(&g_ses.image, &target, 0, &plan, NULL), KST_PLAN_OK);
    CHECK_EQ(plan.n, 2);
    sim_add_fault(&g_sim, SIM_WRITE, 0x05, 0, 3, SIM_F_WRITE_IGNORE, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_WRITE_FAILED);
    CHECK_EQ(g_ses.step_index, 1);
    CHECK_EQ(g_sim.reg[0x03], 19);
    CHECK_EQ(g_sim.reg[0x05], 0x77);
    CHECK(servo_holds(&g_sim, &g_ses.image));
    CHECK_EQ(g_ses.locked, 0);
    CHECK_EQ(g_sim.n_writes, 4);
    conduct(&g_sim);
}

TEST_CASE(a_register_left_at_a_third_value_is_written_back)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 3, SIM_F_WRITE_VALUE, 0x55);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_ROLLED_BACK);
    CHECK_EQ(g_sim.n_writes, 4);
    CHECK_EQ(g_sim.log[g_sim.n_frames - 96u - 3u].kind, SIM_WRITE);
    CHECK_EQ(g_sim.log[g_sim.n_frames - 96u - 3u].value, 20);
    CHECK_EQ(g_sim.reg[0x03], 20);
    CHECK(servo_holds(&g_sim, &g_ses.backup));
    CHECK_EQ(g_ses.step_index, 0);
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);
}

TEST_CASE(a_torn_duty_pair_is_rolled_back)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_DUTY, 200);
    /* 02 takes, 01 does not. */
    sim_add_fault(&g_sim, SIM_WRITE, 0x01, 0, 3, SIM_F_WRITE_IGNORE, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_ROLLED_BACK);
    CHECK_EQ(g_sim.n_writes, 1 + 3 + 1);
    CHECK_EQ(g_sim.reg[0x01], 0xF5);
    CHECK_EQ(g_sim.reg[0x02], 0xF5);
    CHECK(servo_holds(&g_sim, &g_ses.image));
    CHECK(servo_holds(&g_sim, &g_ses.backup));
    CHECK_EQ(g_ses.step_index, 0);
    CHECK_EQ(g_ses.diff_regs, 0);
    CHECK_EQ(g_ses.locked, 0);
    /* The undo of 02 is read back twice and the whole image after it. */
    {
        const unsigned undo = g_sim.n_frames - 96u - 3u;

        CHECK_EQ(g_sim.log[undo].kind, SIM_WRITE);
        CHECK_EQ(g_sim.log[undo].reg, 0x02);
        CHECK_EQ(g_sim.log[undo].value, 0xF5);
        CHECK_EQ(g_sim.log[undo + 1u].reg, 0x02);
        CHECK_EQ(g_sim.log[undo + 2u].reg, 0x02);
    }
    conduct(&g_sim);
}

TEST_CASE(a_roll_back_that_fails_3_times_leaves_the_session_locked)
{
    kst_plan_t plan;
    kst_plan_t restore;
    kst_plan_t boost;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_DUTY, 200);
    boost = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x01, 0, 3, SIM_F_WRITE_IGNORE, 0);
    /* The first write of 02 takes; the 3 that undo it do not. */
    sim_add_fault(&g_sim, SIM_WRITE, 0x02, 1, 3, SIM_F_WRITE_IGNORE, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_TORN);
    CHECK_EQ(g_sim.n_writes, 1 + 3 + 3);
    CHECK_EQ(g_sim.reg[0x01], 0xF5);
    CHECK_EQ(g_sim.reg[0x02], 200);
    CHECK_EQ(g_ses.locked, 1);
    /* The image is the last one read: the torn pair. */
    CHECK_EQ(g_ses.image.r[0x01], 0xF5);
    CHECK_EQ(g_ses.image.r[0x02], 200);
    conduct(&g_sim);

    /* Only a restore is taken now. */
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_ses.fingerprint_ok, 0);
    CHECK(g_ses.fingerprint.rules == ((uint16_t)1 << KST_FP_DUTY_COPY));
    CHECK_EQ(kst_session_write(&g_ses, &boost, false), KST_SES_ERR_LOCKED);
    CHECK_EQ(g_ses.result, KST_SES_ERR_LOCKED);
    CHECK_EQ(kst_plan_release_pairing(&g_ses.image, &plan), KST_PLAN_OK);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_LOCKED);
    CHECK_EQ(kst_plan_restore(&g_ses.image, &g_ses.backup, &restore),
             KST_PLAN_OK);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &restore), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &g_ses.backup));
    CHECK_EQ(g_ses.locked, 0);
    CHECK_EQ(g_ses.fingerprint_ok, 1);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    conduct(&g_sim);
}

TEST_CASE(a_torn_position_pair_is_rolled_back)
{
    kst_plan_t plan;

    /* Lower 0x465 to 0x500: 09 then 07. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_PULSE_LOWER, 0x500);
    CHECK_EQ(plan.n, 2);
    CHECK_EQ(plan.step[1].reg, 0x07);
    sim_add_fault(&g_sim, SIM_WRITE, 0x07, 0, 3, SIM_F_WRITE_IGNORE, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_ROLLED_BACK);
    CHECK(servo_holds(&g_sim, &g_ses.backup));
    CHECK_EQ(g_ses.step_index, 0);
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);
}

TEST_CASE(a_plan_with_an_extra_write_rolls_back_through_it)
{
    kst_image_t start = sim_bench_image();
    kst_plan_t plan;

    CHECK(kst_field_edit(&start, KST_F_PULSE_UPPER, 0xBFF));
    CHECK(kst_field_edit(&start, KST_F_UNCONT_POS, 0xB20));
    fresh(&g_sim, &g_ses);
    memcpy(g_sim.reg, start.r, sizeof(g_sim.reg));
    enter(&g_sim, &g_ses);
    read_all(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_PULSE_UPPER, 0xC00);
    CHECK_EQ(plan.n, 3);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 3);
    CHECK_EQ(g_sim.reg[0x08], 0x00);
    CHECK_EQ(g_sim.reg[0x09] & 0xF0, 0xC0);

    /* The last of the 3 writes fails: 09 and the first write go back. */
    fresh(&g_sim, &g_ses);
    memcpy(g_sim.reg, start.r, sizeof(g_sim.reg));
    enter(&g_sim, &g_ses);
    read_all(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_PULSE_UPPER, 0xC00);
    sim_add_fault(&g_sim, SIM_WRITE, 0x08, 1, 3, SIM_F_WRITE_IGNORE, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_ROLLED_BACK);
    CHECK_EQ(g_sim.n_writes, 2 + 3 + 2);
    CHECK(servo_holds(&g_sim, &start));
    CHECK_EQ(g_ses.step_index, 0);
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);
}

/* --- address errors -------------------------------------------------------------- */

TEST_CASE(a_write_that_lands_in_another_register_ends_the_plan)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 1, SIM_F_WRITE_TO, 0x13);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_UNINTENDED);
    CHECK(g_ses.diff_regs == BIT(0x13));
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_ses.image.r[0x13], 19);
    CHECK_EQ(g_ses.locked, 1);
    conduct(&g_sim);
}

TEST_CASE(a_write_that_lands_in_a_second_register_is_caught_by_the_verify)
{
    kst_plan_t plan;
    kst_plan_t restore;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    /* The read-back of 0x03 is right both times. */
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 1, SIM_F_WRITE_ALSO, 0x13);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_VERIFY);
    CHECK(g_ses.diff_regs == BIT(0x13));
    CHECK_EQ(g_sim.n_reads, 96 + 96 + 2 + 96);
    CHECK_EQ(g_ses.image.r[0x03], 19);
    CHECK_EQ(g_ses.image.r[0x13], 19);
    CHECK_EQ(g_ses.step_index, 1);
    CHECK_EQ(g_ses.locked, 1);

    /* A verify that passes against another image does not unlock. */
    {
        const kst_image_t seen = g_ses.image;

        CHECK_EQ(kst_session_verify(&g_ses, &seen), KST_SES_BUSY);
        CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
        CHECK_EQ(g_ses.locked, 1);
    }
    /* The restore reaches 0x13, a register no edit writes. */
    CHECK_EQ(kst_plan_restore(&g_ses.image, &g_ses.backup, &restore),
             KST_PLAN_OK);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &restore), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &g_ses.backup));
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);
}

TEST_CASE(an_undo_that_lands_in_a_second_register_is_caught)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 3, SIM_F_WRITE_VALUE, 0x55);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 1, SIM_F_WRITE_ALSO, 0x13);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_VERIFY);
    CHECK(g_ses.diff_regs == BIT(0x13));
    CHECK_EQ(g_ses.locked, 1);
}

TEST_CASE(a_servo_that_differs_from_the_plans_start_is_not_written)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    g_sim.reg[0x10] = 0x95;
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_CHANGED);
    CHECK(g_ses.diff_regs == BIT(0x10));
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_ses.locked, 0);
    /* The image held is not replaced by the one that did not fit: the
     * next plan does not start from it. */
    CHECK(g_ses.image.r[0x10] != 0x95);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_CHANGED);
    CHECK_EQ(g_sim.n_writes, 0);
}

/* The backup of one servo does not reach another.  A servo that differs
 * from the backup in a register the session never wrote is not the
 * backup's: the restore ends before its first write, the first time and
 * every time after, read in between or not. */
TEST_CASE(a_restore_goes_to_the_servo_of_the_backup_only)
{
    static const uint8_t foreign[] = { 0x01, 0x06, 0x0E, 0x10, 0x15,
                                       0x1D, 0x1E, 0x1F };
    kst_plan_t plan;

    for (size_t i = 0; i < sizeof(foreign); ++i) {
        const uint8_t reg = foreign[i];
        uint8_t before[KST_REG_COUNT];

        up(&g_sim, &g_ses);
        CHECK_EQ(g_ses.wrote_regs, 0u);
        plan = edit_plan(&g_ses, KST_F_BOOST, 19);
        CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
        CHECK(g_ses.wrote_regs != 0u);
        CHECK((g_ses.wrote_regs & BIT(reg)) == 0u);
        /* Another servo on the line. */
        g_sim.reg[reg] ^= 0x21u;
        memcpy(before, g_sim.reg, sizeof(before));
        g_sim.n_writes = 0;
        for (unsigned again = 0; again < 3u; ++again) {
            CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_BUSY);
            CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_CHANGED);
            CHECK((g_ses.diff_regs & BIT(reg)) != 0u);
            CHECK_EQ(g_sim.n_writes, 0);
            CHECK(memcmp(before, g_sim.reg, sizeof(before)) == 0);
            if (again == 1u) {
                read_all(&g_sim, &g_ses);
            }
        }
        /* The backup's servo back: the restore runs. */
        g_sim.reg[reg] ^= 0x21u;
        read_all(&g_sim, &g_ses);
        CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_BUSY);
        CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
        CHECK(servo_holds(&g_sim, &g_ses.backup));
        conduct(&g_sim);
    }
}

/* What a write of the session changed beside its own register is the
 * session's to take back, and so is what a write left unread. */
TEST_CASE(a_restore_takes_back_what_the_sessions_writes_changed)
{
    kst_plan_t plan;

    /* A write that lands in a second register too. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 3, SIM_F_WRITE_VALUE, 0x55);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 1, SIM_F_WRITE_ALSO, 0x13);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_VERIFY);
    CHECK((g_ses.wrote_regs & BIT(0x13)) != 0u);
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &g_ses.backup));
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);
}

/* --- refusals before any frame --------------------------------------------------- */

TEST_CASE(a_plan_that_no_planner_builds_is_refused)
{
    kst_plan_t good;
    kst_plan_t plan;
    unsigned frames;

    up(&g_sim, &g_ses);
    frames = g_sim.n_frames;
    good = edit_plan(&g_ses, KST_F_BOOST, 19);

    plan = good;
    plan.n = KST_PLAN_MAX_STEPS + 1u;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    CHECK_EQ(g_ses.result, KST_SES_ERR_BAD_PLAN);
    plan = good;
    plan.kind = 3;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* A step that does not start from what the step before left. */
    plan = good;
    plan.step[0].prev = 21;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* Register 0x00 and an address above 0x1F. */
    plan = good;
    plan.step[0].reg = 0x00;
    plan.step[0].prev = 0x00;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    plan = good;
    plan.step[0].reg = 0x20;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* Steps that do not end on the target. */
    plan = good;
    plan.target.r[0x05] = 0x78;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* An edit that writes 0x1D. */
    plan = good;
    plan.step[0].reg = 0x1D;
    plan.step[0].prev = 0x10;
    plan.step[0].value = 0x00;
    plan.target = plan.start;
    plan.target.r[0x1D] = 0x00;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* A release that writes something else. */
    plan = good;
    plan.kind = KST_PLAN_RELEASE_PAIRING;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* An edit whose target breaks a hard rule: Max Duty raw 251. */
    plan = good;
    plan.n = 2;
    plan.step[0].reg = 0x02;
    plan.step[0].prev = 0xF5;
    plan.step[0].value = 251;
    plan.step[1].reg = 0x01;
    plan.step[1].prev = 0xF5;
    plan.step[1].value = 251;
    plan.target = plan.start;
    plan.target.r[0x01] = 251;
    plan.target.r[0x02] = 251;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* Raw 250 is the limit: the planner's plan for it is taken. */
    plan = edit_plan(&g_ses, KST_F_DUTY, 250);
    CHECK_EQ(plan.n, 2);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    kst_session_abort(&g_ses);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_ABORTED);
    /* The same 2 writes in the other order. */
    {
        const kst_write_t first = plan.step[0];

        plan.step[0].reg = plan.step[1].reg;
        plan.step[1].reg = first.reg;
        CHECK_EQ(kst_session_write(&g_ses, &plan, false),
                 KST_SES_ERR_BAD_PLAN);
    }
    /* A settled mark moved to the write that tears the pair. */
    plan = edit_plan(&g_ses, KST_F_DUTY, 250);
    CHECK_EQ(plan.step[0].settled, 0);
    plan.step[0].settled = 1;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* A locked field without its unlock. */
    plan = good;
    plan.step[0].reg = 0x04;
    plan.step[0].prev = 0x48;
    plan.step[0].value = 0x08;
    plan.target = plan.start;
    plan.target.r[0x04] = 0x08;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    /* An edit marked unchecked. */
    plan = good;
    plan.unchecked = 1;
    CHECK_EQ(kst_session_write(&g_ses, &plan, true), KST_SES_ERR_BAD_PLAN);
    /* A restore to something that is not the backup. */
    plan = good;
    plan.kind = KST_PLAN_RESTORE;
    CHECK_EQ(kst_session_write(&g_ses, &plan, true), KST_SES_ERR_BAD_PLAN);
    /* The planner's own restore plan to an image that is not the backup. */
    CHECK_EQ(kst_plan_restore(&g_ses.image, &good.target, &plan), KST_PLAN_OK);
    CHECK_EQ(plan.unchecked, 0);
    CHECK_EQ(kst_session_write(&g_ses, &plan, true), KST_SES_ERR_BAD_PLAN);

    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_ses.locked, 0);
}

TEST_CASE(a_servo_that_fails_the_fingerprint_is_read_only)
{
    kst_plan_t plan;

    fresh(&g_sim, &g_ses);
    g_sim.reg[0x06] = 0x05;
    enter(&g_sim, &g_ses);
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_ses.fingerprint_ok, 0);
    CHECK(g_ses.fingerprint.rules == ((uint16_t)1 << KST_FP_R06));
    CHECK(g_ses.fingerprint.regs == BIT(0x06));
    CHECK_EQ(g_ses.has_backup, 1);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_FINGERPRINT);
    CHECK_EQ(kst_plan_release_pairing(&g_ses.image, &plan), KST_PLAN_OK);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_FINGERPRINT);
    CHECK_EQ(g_sim.n_writes, 0);
    /* Reading and verifying stay open. */
    CHECK_EQ(kst_session_verify(&g_ses, &g_ses.backup), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
}

/* --- restore, pairing, verify ---------------------------------------------------- */

TEST_CASE(releasing_the_pairing_and_restoring_it)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    CHECK_EQ(kst_plan_release_pairing(&g_ses.image, &plan), KST_PLAN_OK);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.reg[0x1D], 0x00);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_ses.locked, 0);
    CHECK_EQ(kst_plan_restore(&g_ses.image, &g_ses.backup, &plan), KST_PLAN_OK);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_sim.reg[0x1D], 0x10);
    CHECK(servo_holds(&g_sim, &g_ses.backup));
    conduct(&g_sim);
}

TEST_CASE(an_unchecked_restore_needs_its_confirmation)
{
    kst_image_t first = sim_bench_image();
    kst_plan_t plan;

    CHECK(kst_field_edit(&first, KST_F_PULSE_UPPER, 0xC00));
    CHECK(kst_field_edit(&first, KST_F_UNCONT_POS, 0xBFF));
    fresh(&g_sim, &g_ses);
    memcpy(g_sim.reg, first.r, sizeof(g_sim.reg));
    enter(&g_sim, &g_ses);
    read_all(&g_sim, &g_ses);
    /* The servo as another tool left it. */
    g_sim.reg[0x08] = 0xFF;
    g_sim.reg[0x09] = (uint8_t)((g_sim.reg[0x09] & 0x0Fu) | 0xB0u);
    read_all(&g_sim, &g_ses);
    CHECK_EQ(kst_plan_restore(&g_ses.image, &g_ses.backup, &plan), KST_PLAN_OK);
    CHECK_EQ(plan.unchecked, 1);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_UNCONFIRMED);
    CHECK_EQ(g_ses.result, KST_SES_ERR_UNCONFIRMED);
    CHECK_EQ(g_sim.n_writes, 0);
    /* The mark cleared by the caller: not the planner's plan, with or
     * without the confirmation. */
    plan.unchecked = 0;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    CHECK_EQ(kst_session_write(&g_ses, &plan, true), KST_SES_ERR_BAD_PLAN);
    CHECK_EQ(g_sim.n_writes, 0);
    plan.unchecked = 1;
    /* Confirmed, it is taken; registers no write of the session changed
     * are not the backup's servo, and the restore ends before a write. */
    CHECK_EQ(kst_session_write(&g_ses, &plan, true), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_CHANGED);
    CHECK_EQ(g_sim.n_writes, 0);
    /* As writes of the session left it, it runs. */
    g_ses.wrote_regs |= BIT(0x08) | BIT(0x09);
    CHECK_EQ(kst_session_write(&g_ses, &plan, true), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &first));
    CHECK_EQ(g_sim.n_writes, 2);
    conduct(&g_sim);
}

TEST_CASE(verify_names_the_registers_that_differ)
{
    kst_image_t want;

    up(&g_sim, &g_ses);
    want = g_ses.image;
    CHECK_EQ(kst_session_verify(&g_ses, &want), KST_SES_BUSY);
    /* The expected image is copied. */
    memset(&want, 0xEE, sizeof(want));
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.diff_regs, 0);
    CHECK_EQ(g_sim.n_reads, 96 + 96);

    want = g_ses.image;
    g_sim.reg[0x00] = 0x01;
    g_sim.reg[0x1F] = 0x80;
    CHECK_EQ(kst_session_verify(&g_ses, &want), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_VERIFY);
    CHECK(g_ses.diff_regs == (BIT(0x00) | BIT(0x1F)));
    CHECK_EQ(g_ses.image.r[0x1F], 0x80);
    CHECK_EQ(g_ses.fingerprint_ok, 0);
    /* A verify alone locks nothing. */
    CHECK_EQ(g_ses.locked, 0);

    /* A read that fails is not a verify result. */
    spoil_reads(&g_sim, 0x0A, 0);
    CHECK_EQ(kst_session_verify(&g_ses, &want), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_READ);
    CHECK(g_ses.bad_regs == BIT(0x0A));
    conduct(&g_sim);
}

TEST_CASE(a_verify_against_the_backup_unlocks)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 1, SIM_F_WRITE_TO, 0x13);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_UNINTENDED);
    CHECK_EQ(g_ses.locked, 1);
    /* Still different: stays locked. */
    CHECK_EQ(kst_session_verify(&g_ses, &g_ses.backup), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_VERIFY);
    CHECK_EQ(g_ses.locked, 1);
    /* Put right by other means. */
    g_sim.reg[0x13] = 0x01;
    CHECK_EQ(kst_session_verify(&g_ses, &g_ses.backup), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.locked, 0);
}

/* --- reads that fail inside a plan ------------------------------------------------ */

TEST_CASE(a_failed_read_before_the_first_write_locks_nothing)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    spoil_reads(&g_sim, 0x09, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_READ);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_ses.locked, 0);

    g_sim.powered = false;
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_NO_SERVO);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_ses.locked, 0);
}

TEST_CASE(a_failed_read_after_a_write_locks_the_session)
{
    kst_plan_t plan;

    /* In the verify after the last write: 3 reads of 0x09 before it. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    spoil_reads(&g_sim, 0x09, 3);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_READ);
    CHECK(g_ses.bad_regs == BIT(0x09));
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_ses.locked, 1);

    /* In the full read after a read-back that did not match. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 1, SIM_F_WRITE_IGNORE, 0);
    spoil_reads(&g_sim, 0x09, 3);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_READ);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_ses.locked, 1);

    /* In the full read after the roll-back: 3 + 3 * 3 reads before it. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, 0x03, 0, 3, SIM_F_WRITE_IGNORE, 0);
    spoil_reads(&g_sim, 0x09, 12);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_READ);
    CHECK_EQ(g_sim.n_writes, 3);
    CHECK_EQ(g_ses.locked, 1);
    conduct(&g_sim);
}

/* --- abort, power, driver --------------------------------------------------------- */

TEST_CASE(an_abort_in_the_entry_wait_sends_nothing)
{
    fresh(&g_sim, &g_ses);
    kst_session_abort(&g_ses);   /* nothing runs: no effect */
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    for (unsigned i = 0; i < 500u; ++i) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    kst_session_abort(&g_ses);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_ses.result, KST_SES_ERR_ABORTED);
    CHECK_EQ(g_sim.n_frames, 0);
    CHECK_EQ(g_ses.in_mode, 0);
    /* The session starts again. */
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
}

/* An abort in the gap before the first write frame: nothing was written,
 * and no register counts as written, so that a restore still tells another
 * servo by that register. */
TEST_CASE(an_abort_before_the_first_write_frame_marks_no_register)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    for (unsigned i = 0; i < 200000u
                         && g_ses.t_expect != (uint8_t)KST_EXPECT_WRITE; ++i) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    CHECK_EQ(g_ses.t_expect, KST_EXPECT_WRITE);
    CHECK_EQ(g_sim.n_writes, 0);
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_sim.reg[0x03], 20);
    CHECK_EQ(g_ses.wrote_regs, 0u);
    CHECK_EQ(g_ses.locked, 0);
    /* The write that goes marks its register. */
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_ses.wrote_regs, BIT(0x03));
}

TEST_CASE(an_abort_never_cuts_a_frame)
{
    unsigned frames;

    up(&g_sim, &g_ses);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    while (!g_sim.busy || g_sim.n_reads < 96u + 10u) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    frames = g_sim.n_frames;
    kst_session_abort(&g_ses);
    /* The transaction on the wire runs to its end first. */
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK(!g_sim.busy);
    CHECK_EQ(g_sim.n_frames, frames);
    /* The next operation keeps the gap. */
    read_all(&g_sim, &g_ses);
    conduct(&g_sim);
}

TEST_CASE(an_abort_after_the_first_write_locks_and_before_it_does_not)
{
    kst_plan_t plan;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_DUTY, 200);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    while (g_sim.n_reads < 96u + 40u) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_ses.locked, 0);

    /* In the gap before the first write frame: the read of the start image
     * is done and nothing is written. */
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    while (g_sim.busy || g_sim.n_reads < 96u + 40u + 96u) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_ses.locked, 0);

    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    while (g_sim.n_writes < 1u) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_sim.reg[0x02], 200);
    CHECK_EQ(g_sim.reg[0x01], 0xF5);
    CHECK_EQ(g_ses.locked, 1);
    CHECK_EQ(g_ses.step_index, 0);
    conduct(&g_sim);
}

TEST_CASE(a_restore_with_nothing_to_write_unlocks)
{
    kst_plan_t plan;
    kst_plan_t restore;

    /* The write lands and the abort after it locks the session; the servo
     * is then put back from outside. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    while (g_sim.n_writes < 1u) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_ses.locked, 1);
    g_sim.reg[0x03] = 20;
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_ses.locked, 1);
    CHECK_EQ(kst_plan_restore(&g_ses.image, &g_ses.backup, &restore),
             KST_PLAN_OK);
    CHECK_EQ(restore.n, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &restore), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_ses.locked, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);

    /* An edit with nothing to write does not unlock. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    while (g_sim.n_writes < 1u) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    g_sim.reg[0x03] = 20;
    read_all(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 20);
    CHECK_EQ(plan.n, 0);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_LOCKED);
    CHECK_EQ(g_ses.locked, 1);
    conduct(&g_sim);
}

TEST_CASE(a_power_cycle_leaves_the_mode_and_ends_what_runs)
{
    up(&g_sim, &g_ses);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    for (unsigned i = 0; i < 300u; ++i) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    g_sim.in_mode = false;
    kst_session_power_cycled(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_ses.in_mode, 0);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_ERR_NOT_IN_MODE);
    /* The backup of the session went with the supply. */
    CHECK_EQ(g_ses.has_backup, 0);
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_sim.n_syncs, 2);
    CHECK_EQ(g_ses.last_reply.flags, 2);
    CHECK_EQ(kst_session_verify(&g_ses, &g_ses.image), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_sim.n_overlap, 0);
}

/* After a power cycle the servo on the port may be another one of the same
 * type.  Servo B equals A's backup in every field the session did not
 * write and differs in the one it wrote: the record of A's writes would let
 * A's value through the comparison.  The backup and the record go with the
 * supply; a restore is refused until a read, and the read is B's backup. */
TEST_CASE(a_power_cycle_drops_the_backup_so_a_swapped_servo_gets_none_of_it)
{
    kst_image_t a_first, b;
    kst_plan_t plan;
    kst_ses_t r;

    up(&g_sim, &g_ses);
    memcpy(a_first.r, g_sim.reg, sizeof(a_first.r));
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK(g_ses.wrote_regs != 0u);
    b = a_first;
    CHECK(kst_field_edit(&b, KST_F_BOOST, 25));
    for (unsigned reg = 0; reg < KST_REG_COUNT; ++reg) {
        if (b.r[reg] != a_first.r[reg]) {
            CHECK((g_ses.wrote_regs & BIT(reg)) != 0u);
        }
    }
    CHECK(memcmp(b.r, a_first.r, sizeof(b.r)) != 0);

    g_sim.in_mode = false;
    kst_session_power_cycled(&g_ses);
    CHECK_EQ(g_ses.has_backup, 0);
    CHECK_EQ(g_ses.wrote_regs, 0u);
    CHECK_EQ(g_ses.locked, 0);
    /* Servo B in place of A. */
    memcpy(g_sim.reg, b.r, sizeof(g_sim.reg));
    enter(&g_sim, &g_ses);
    g_sim.n_writes = 0;
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_ERR_NO_BACKUP);
    CHECK_EQ(g_ses.result, KST_SES_ERR_NO_BACKUP);
    CHECK_EQ(kst_session_write(&g_ses, &plan, true), KST_SES_ERR_NO_BACKUP);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK(servo_holds(&g_sim, &b));

    /* A read of B: its own backup, and the restore takes B to B. */
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_ses.has_backup, 1);
    CHECK(memcmp(g_ses.backup.r, b.r, sizeof(b.r)) == 0);
    CHECK_EQ(g_ses.wrote_regs, 0u);
    r = kst_session_restore(&g_ses, true);
    CHECK_EQ(r == KST_SES_BUSY ? sim_run(&g_sim, &g_ses) : r, KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK(servo_holds(&g_sim, &b));
    conduct(&g_sim);
}

TEST_CASE(a_driver_that_refuses_a_frame_ends_the_operation)
{
    kst_plan_t plan;

    fresh(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_ANY, -1, 0, 1, SIM_F_START_FAIL, 0);
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_DRIVER);
    CHECK_EQ(g_ses.in_mode, 0);
    CHECK_EQ(g_sim.n_frames, 0);

    up(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_READ, 0x04, 0, 1, SIM_F_START_FAIL, 0);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_DRIVER);
    CHECK_EQ(g_sim.n_reads, 96 + 4);
    read_all(&g_sim, &g_ses);

    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, -1, 0, 1, SIM_F_START_FAIL, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_DRIVER);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_sim.reg[0x03], 20);
    CHECK_EQ(g_sim.n_overlap, 0);
    /* No write frame left the driver: the servo is not in doubt, and no
     * register counts as written by this session. */
    CHECK_EQ(g_ses.locked, 0);
    CHECK_EQ(g_ses.wrote_regs, 0u);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK_EQ(g_ses.wrote_regs, BIT(0x03));

    /* The second write frame refused: one write is on the servo. */
    plan = edit_plan(&g_ses, KST_F_DUTY, 200);
    sim_add_fault(&g_sim, SIM_WRITE, -1, 1, 1, SIM_F_START_FAIL, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_DRIVER);
    CHECK_EQ(g_sim.n_writes, 2);
    CHECK_EQ(g_sim.reg[0x02], 200);
    CHECK_EQ(g_ses.locked, 1);
}

TEST_CASE(a_driver_that_never_finishes_ends_the_operation)
{
    kst_plan_t plan;
    uint32_t t0;

    up(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_READ, 0x04, 0, 1, SIM_F_STALL, 0);
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    while (!g_sim.stalled) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    t0 = g_sim.now_us;
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_DRIVER);
    /* Frame 1.3ms, window 1.5ms, slack 5ms. */
    CHECK(g_sim.now_us - t0 > 7700u);
    CHECK(g_sim.now_us - t0 < 8200u);
    CHECK_EQ(g_ses.locked, 0);

    /* After a write frame the servo is in doubt. */
    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    sim_add_fault(&g_sim, SIM_WRITE, -1, 0, 1, SIM_F_STALL, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_ERR_DRIVER);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(g_ses.locked, 1);
}

/* The entry with its first capture handed over @p late_us after the window;
 * the clock moves 1us per step. */
static kst_ses_t enter_with_late_poll(uint32_t late_us)
{
    fresh(&g_sim, &g_ses);
    sim_add_fault(&g_sim, SIM_READ, -1, 0, 1, SIM_F_POLL_LATE, late_us);
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    for (unsigned i = 0; i < 400000u; ++i) {
        const kst_ses_t r = kst_session_step(&g_ses);

        if (r != KST_SES_BUSY) {
            return r;
        }
        g_sim.now_us += 1u;
    }
    return KST_SES_BUSY;
}

TEST_CASE(the_driver_has_5_ms_after_the_window)
{
    /* A read of 0x01 is 52 half-cells, 1320.8us; the window 1500us. */
    CHECK_EQ(enter_with_late_poll(KST_DRIVER_SLACK_US), KST_SES_OK);
    CHECK_EQ(g_sim.n_frames, 2);
    CHECK_EQ(enter_with_late_poll(KST_DRIVER_SLACK_US + 1u),
             KST_SES_ERR_DRIVER);
    CHECK_EQ(g_sim.n_frames, 1);
    CHECK_EQ(g_ses.in_mode, 0);
}

/* --- clock and instances ---------------------------------------------------------- */

TEST_CASE(the_clock_may_wrap_in_any_wait)
{
    kst_plan_t plan;

    /* The wrap falls into the 100ms of the entry. */
    fresh(&g_sim, &g_ses);
    g_sim.now_us = 0xFFFFFFFFu - 50000u;
    {
        const kst_driver_t d = sim_driver(&g_sim);

        CHECK(kst_session_init(&g_ses, &d));
    }
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(g_sim.log[0].t_us < 0x80000000u);
    CHECK(g_sim.log[0].t_us - (0xFFFFFFFFu - 50000u) >= KST_ENTRY_LOW_US);
    CHECK(g_sim.log[0].t_us - (0xFFFFFFFFu - 50000u) < KST_ENTRY_LOW_US + 200u);

    /* The wrap falls into the reads and writes of a plan. */
    fresh(&g_sim, &g_ses);
    g_sim.now_us = 0xFFFFFFFFu - 900000u;
    {
        const kst_driver_t d = sim_driver(&g_sim);

        CHECK(kst_session_init(&g_ses, &d));
    }
    enter(&g_sim, &g_ses);
    read_all(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_DUTY, 200);
    sim_add_fault(&g_sim, SIM_READ, 0x11, 0, 1, SIM_F_NO_REPLY, 0);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK(g_sim.now_us < 0x80000000u);
    conduct(&g_sim);
    CHECK(g_sim.min_gap_us < KST_GAP_US + 200u);
    CHECK(g_sim.min_gap_after_silence_us < KST_GAP_AFTER_FAULT_US + 200u);
}

TEST_CASE(a_slow_caller_makes_the_gaps_longer_and_nothing_else)
{
    kst_plan_t plan;
    kst_ses_t r = KST_SES_BUSY;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_DUTY, 200);
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_BUSY);
    /* One call every 4.7ms. */
    for (unsigned i = 0; i < 20000u && r == KST_SES_BUSY; ++i) {
        r = kst_session_step(&g_ses);
        g_sim.now_us += 4700u;
    }
    CHECK_EQ(r, KST_SES_OK);
    CHECK_EQ(g_sim.reg[0x01], 200);
    conduct(&g_sim);
}

TEST_CASE(two_sessions_run_side_by_side)
{
    kst_plan_t plan_a;
    kst_plan_t plan_b;
    kst_ses_t a = KST_SES_BUSY;
    kst_ses_t b = KST_SES_BUSY;

    fresh(&g_sim, &g_ses);
    fresh(&g_sim_b, &g_ses_b);
    g_sim_b.reg[0x03] = 0x30;
    g_sim_b.now_us = 123456;
    CHECK_EQ(kst_session_enter(&g_ses), KST_SES_BUSY);
    CHECK_EQ(kst_session_enter(&g_ses_b), KST_SES_BUSY);
    for (unsigned i = 0; i < 100000u && (a == KST_SES_BUSY || b == KST_SES_BUSY);
         ++i) {
        a = kst_session_step(&g_ses);
        b = kst_session_step(&g_ses_b);
        g_sim.now_us += 100u;
        g_sim_b.now_us += 130u;
    }
    CHECK_EQ(a, KST_SES_OK);
    CHECK_EQ(b, KST_SES_OK);
    g_sim.min_gap_after_silence_us = 0xFFFFFFFFu;
    g_sim_b.min_gap_after_silence_us = 0xFFFFFFFFu;
    CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_BUSY);
    CHECK_EQ(kst_session_read_all(&g_ses_b), KST_SES_BUSY);
    a = KST_SES_BUSY;
    b = KST_SES_BUSY;
    for (unsigned i = 0; i < 100000u && (a == KST_SES_BUSY || b == KST_SES_BUSY);
         ++i) {
        a = kst_session_step(&g_ses);
        b = kst_session_step(&g_ses_b);
        g_sim.now_us += 100u;
        g_sim_b.now_us += 130u;
    }
    CHECK_EQ(a, KST_SES_OK);
    CHECK_EQ(b, KST_SES_OK);
    CHECK_EQ(g_ses.image.r[0x03], 0x14);
    CHECK_EQ(g_ses_b.image.r[0x03], 0x30);

    plan_a = edit_plan(&g_ses, KST_F_BOOST, 19);
    plan_b = edit_plan(&g_ses_b, KST_F_DEAD_BAND, 50);
    CHECK_EQ(kst_session_write(&g_ses, &plan_a, false), KST_SES_BUSY);
    CHECK_EQ(kst_session_write(&g_ses_b, &plan_b, false), KST_SES_BUSY);
    a = KST_SES_BUSY;
    b = KST_SES_BUSY;
    for (unsigned i = 0; i < 100000u && (a == KST_SES_BUSY || b == KST_SES_BUSY);
         ++i) {
        a = kst_session_step(&g_ses);
        b = kst_session_step(&g_ses_b);
        g_sim.now_us += 100u;
        g_sim_b.now_us += 130u;
    }
    CHECK_EQ(a, KST_SES_OK);
    CHECK_EQ(b, KST_SES_OK);
    CHECK_EQ(g_sim.reg[0x03], 19);
    CHECK_EQ(g_sim.reg[0x05], 0x77);
    CHECK_EQ(g_sim_b.reg[0x03], 0x30);
    CHECK_EQ(g_sim_b.reg[0x05], 0x72);
    conduct(&g_sim);
    conduct(&g_sim_b);
}

/* --- which plans kst_session_write() takes --------------------------------------- */

/* The classes of change to a plan the planner built. */
enum {
    GATE_OWN = 0,     /* the planner's plan, unchanged */
    GATE_FAILED,      /* what the planner leaves when it refuses */
    GATE_START,       /* one bit of one register of the start image */
    GATE_TARGET,      /* one bit of one register of the target image */
    GATE_UNLOCKED,    /* one bit of the unlock set */
    GATE_KIND,
    GATE_N,           /* the number of writes, the steps as they are */
    GATE_UNCHECKED,
    GATE_STEP,        /* one member of one write */
    GATE_BEYOND,      /* a member of a step past the last write */
    GATE_EXTENDED,    /* one more write */
    GATE_REORDERED,   /* two writes in each other's place */
    GATE_RETARGETED,  /* the writes of one plan, the target of another */
    GATE_CLASSES
};

/* A digest over every answer, and per class the calls and the plans taken. */
typedef struct {
    uint64_t digest;
    unsigned calls[GATE_CLASSES];
    unsigned taken[GATE_CLASSES];
    unsigned bad_plan;
    unsigned unchecked;  /* the planner's own plans that are */
    unsigned extra;      /* and those with an extra write */
    unsigned wrong;  /* an answer that no input of its class may get */
} gate_t;

static void gate_begin(gate_t *g)
{
    memset(g, 0, sizeof(*g));
    g->digest = UINT64_C(0xCBF29CE484222325);
}

/* One call on g_ses, which is in programming mode with a backup.  A plan
 * that is taken is aborted before its first frame. */
static kst_ses_t gate_try(gate_t *g, unsigned cls, const kst_plan_t *plan,
                          bool confirm)
{
    const kst_ses_t r = kst_session_write(&g_ses, plan, confirm);

    g->digest = (g->digest ^ (uint8_t)r) * UINT64_C(0x100000001B3);
    g->calls[cls]++;
    g->wrong += g_ses.result != (uint8_t)r;
    if (r == KST_SES_BUSY) {
        g->taken[cls]++;
        kst_session_abort(&g_ses);
        g->wrong += kst_session_step(&g_ses) != KST_SES_ERR_ABORTED;
    } else if (r == KST_SES_ERR_BAD_PLAN) {
        g->bad_plan++;
    }
    return r;
}

/* A changed plan that no planner builds: KST_SES_ERR_BAD_PLAN. */
static void gate_bad(gate_t *g, unsigned cls, const kst_plan_t *plan,
                     bool confirm)
{
    g->wrong += gate_try(g, cls, plan, confirm) != KST_SES_ERR_BAD_PLAN;
}

/* Every single-member change of @p good, which got @p base. */
static void gate_members(gate_t *g, const kst_plan_t *good, bool confirm,
                         kst_ses_t base)
{
    static const uint8_t k_n[] = { 0, 1, KST_PLAN_MAX_STEPS,
                                   KST_PLAN_MAX_STEPS + 1u, 255 };
    static const uint8_t k_flip[] = { 0x01, 0x20, 0x80, 0xFF };
    kst_plan_t m;

    for (unsigned reg = 0; reg < KST_REG_COUNT; ++reg) {
        for (unsigned bit = 0; bit < 8u; bit += 7u) {
            m = *good;
            m.start.r[reg] ^= (uint8_t)(1u << bit);
            gate_bad(g, GATE_START, &m, confirm);
            m = *good;
            m.target.r[reg] ^= (uint8_t)(1u << bit);
            gate_bad(g, GATE_TARGET, &m, confirm);
        }
    }
    /* An unlock no changed field needs leaves the planner's edit plan as it
     * is: these are pinned by the digest and the tally. */
    for (unsigned bit = 0; bit < 64u; ++bit) {
        m = *good;
        m.unlocked ^= (kst_field_set_t)1 << bit;
        (void)gate_try(g, GATE_UNLOCKED, &m, confirm);
    }
    /* A restore to the backup and an edit to it can be the same writes. */
    for (unsigned kind = 0; kind < 5u; ++kind) {
        if (kind != good->kind) {
            m = *good;
            m.kind = (uint8_t)(kind == 4u ? 255u : kind);
            (void)gate_try(g, GATE_KIND, &m, confirm);
        }
    }
    for (unsigned i = 0; i < sizeof(k_n) + 2u; ++i) {
        const unsigned n = i < sizeof(k_n)
                               ? k_n[i]
                               : (unsigned)(good->n + 2u * (i - sizeof(k_n))
                                            - 1u);

        if ((uint8_t)n != good->n) {
            m = *good;
            m.n = (uint8_t)n;
            gate_bad(g, GATE_N, &m, confirm);
        }
    }
    m = *good;
    m.unchecked ^= 1u;
    gate_bad(g, GATE_UNCHECKED, &m, confirm);
    m = *good;
    m.unchecked |= 2u;
    gate_bad(g, GATE_UNCHECKED, &m, confirm);
    for (unsigned i = 0; i < good->n; ++i) {
        for (unsigned f = 0; f < sizeof(k_flip); ++f) {
            m = *good;
            m.step[i].reg ^= k_flip[f];
            gate_bad(g, GATE_STEP, &m, confirm);
            m = *good;
            m.step[i].value ^= k_flip[f];
            gate_bad(g, GATE_STEP, &m, confirm);
            m = *good;
            m.step[i].prev ^= k_flip[f];
            gate_bad(g, GATE_STEP, &m, confirm);
            m = *good;
            m.step[i].settled ^= k_flip[f];
            gate_bad(g, GATE_STEP, &m, confirm);
        }
    }
    /* A step past the last write is not part of the plan. */
    for (unsigned i = good->n; i < KST_PLAN_MAX_STEPS; ++i) {
        if (i == good->n || i == KST_PLAN_MAX_STEPS - 1u) {
            m = *good;
            m.step[i].reg ^= 0xFFu;
            m.step[i].value ^= 0xFFu;
            m.step[i].prev ^= 0xFFu;
            m.step[i].settled ^= 0xFFu;
            g->wrong += gate_try(g, GATE_BEYOND, &m, confirm) != base;
        }
    }
}

/* @p good with one more write, and with two writes in each other's place. */
static void gate_shapes(gate_t *g, const kst_plan_t *good, bool confirm)
{
    kst_plan_t m;

    if (good->n < KST_PLAN_MAX_STEPS) {
        /* the last write once more */
        if (good->n > 0u) {
            m = *good;
            m.step[m.n] = m.step[m.n - 1u];
            m.step[m.n].prev = m.step[m.n].value;
            m.n++;
            gate_bad(g, GATE_EXTENDED, &m, confirm);
        }
        /* a register that does not change, written with the value it has */
        for (unsigned reg = 1; reg <= KST_REG_MAX; reg += 5u) {
            if (good->start.r[reg] == good->target.r[reg]) {
                m = *good;
                m.step[m.n].reg = (uint8_t)reg;
                m.step[m.n].value = m.start.r[reg];
                m.step[m.n].prev = m.start.r[reg];
                m.step[m.n].settled = 1;
                m.n++;
                gate_bad(g, GATE_EXTENDED, &m, confirm);
            }
        }
    }
    for (unsigned i = 0; i < good->n; ++i) {
        for (unsigned j = i + 1u; j < good->n; ++j) {
            m = *good;
            m.step[i] = good->step[j];
            m.step[j] = good->step[i];
            gate_bad(g, GATE_REORDERED, &m, confirm);
            /* the registers alone, each write keeping its value and its
             * marks; an extra write and the write after it are to the same
             * register */
            if (good->step[i].reg != good->step[j].reg) {
                m = *good;
                m.step[i].reg = good->step[j].reg;
                m.step[j].reg = good->step[i].reg;
                gate_bad(g, GATE_REORDERED, &m, confirm);
            }
        }
    }
}

/* The planner's own plan, then every change of it.  @p r is the planner's
 * result for @p plan.  The plan before it lends its target. */
static void gate_plan(gate_t *g, kst_plan_result_t r, const kst_plan_t *plan,
                      kst_plan_t *before)
{
    kst_ses_t base;

    if (r != KST_PLAN_OK) {
        gate_bad(g, GATE_FAILED, plan, true);
        return;
    }
    if (plan->unchecked != 0u) {
        g->unchecked++;
        g->wrong += gate_try(g, GATE_OWN, plan, false)
                    != KST_SES_ERR_UNCONFIRMED;
    }
    for (unsigned i = 1; i < plan->n; ++i) {
        for (unsigned j = 0; j < i; ++j) {
            g->extra += plan->step[i].reg == plan->step[j].reg;
        }
    }
    base = gate_try(g, GATE_OWN, plan, true);
    /* An edit or a release from an image that fails the fingerprint is the
     * planner's plan and is refused for its start. */
    g->wrong += base != (kst_fingerprint(&plan->start, NULL)
                         || plan->kind == KST_PLAN_RESTORE
                             ? KST_SES_BUSY : KST_SES_ERR_FINGERPRINT);
    gate_members(g, plan, true, base);
    gate_shapes(g, plan, true);
    if (memcmp(&before->target, &plan->target, sizeof(plan->target)) != 0) {
        kst_plan_t m = *plan;

        m.target = before->target;
        gate_bad(g, GATE_RETARGETED, &m, true);
    }
    *before = *plan;
}

static void gate_report(const gate_t *g)
{
    printf("      digest 0x%016llX bad_plan %u unchecked %u extra %u wrong %u\n"
           "      calls", (unsigned long long)g->digest, g->bad_plan,
           g->unchecked, g->extra, g->wrong);
    for (unsigned i = 0; i < GATE_CLASSES; ++i) {
        printf(" %u", g->calls[i]);
    }
    printf("\n      taken");
    for (unsigned i = 0; i < GATE_CLASSES; ++i) {
        printf(" %u", g->taken[i]);
    }
    printf("\n");
}

/* The digest; the calls in all; the plans taken of the planner's own, of
 * the changed unlock sets, of the changed kinds and of those with a changed
 * step past the last write; the answers KST_SES_ERR_BAD_PLAN; the planner's
 * own plans that are unchecked and those with an extra write.  gate_bad()
 * counts a changed start, target, count, mark, write or order that is not
 * answered with KST_SES_ERR_BAD_PLAN as wrong. */
#define CHECK_GATE(g, want_digest, want_calls, want_own, want_unlocked,       \
                   want_kind, want_beyond, want_bad_plan, want_unchecked,     \
                   want_extra)                                                \
    do {                                                                      \
        const gate_t *_g = (g);                                               \
        unsigned _calls = 0;                                                  \
        for (unsigned _i = 0; _i < GATE_CLASSES; ++_i) {                      \
            _calls += _g->calls[_i];                                          \
        }                                                                     \
        if (_g->digest != (want_digest) || _calls != (want_calls)             \
            || _g->taken[GATE_OWN] != (want_own)                              \
            || _g->taken[GATE_UNLOCKED] != (want_unlocked)                    \
            || _g->taken[GATE_KIND] != (want_kind)                            \
            || _g->taken[GATE_BEYOND] != (want_beyond)                        \
            || _g->bad_plan != (want_bad_plan)                                \
            || _g->unchecked != (want_unchecked)                              \
            || _g->extra != (want_extra) || _g->wrong != 0u) {                \
            T_FAIL("the session's answers differ from the pinned ones");      \
            gate_report(_g);                                                  \
        }                                                                     \
    } while (0)

static uint32_t rng_next(uint32_t *state)
{
    uint32_t x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static unsigned rng_below(uint32_t *state, unsigned n)
{
    return (unsigned)(rng_next(state) % n);
}

/* 1 to 4 changes to @p from: an end point or Uncontrolled Pos close to the
 * others, a speed, a duty with its copy, any field or any register. */
static kst_image_t rng_image(uint32_t *state, const kst_image_t *from)
{
    kst_image_t img = *from;
    const unsigned changes = 1u + rng_below(state, 4);

    for (unsigned i = 0; i < changes; ++i) {
        const unsigned lower = kst_field_get(&img, KST_F_PULSE_LOWER);
        const unsigned upper = kst_field_get(&img, KST_F_PULSE_UPPER);
        const unsigned kind = rng_below(state, 7);
        kst_field_id_t id = KST_F_PULSE_LOWER;
        unsigned raw = KST_PULSE_RAW_MIN + rng_below(state, 900);

        if (kind == 1u) {
            id = KST_F_PULSE_UPPER;
            raw = KST_PULSE_RAW_MAX - rng_below(state, 900);
        } else if (kind == 2u) {
            id = KST_F_UNCONT_POS;
            raw = rng_below(state, 2) != 0u ? lower + rng_below(state, 3)
                                            : upper - rng_below(state, 3);
        } else if (kind == 3u) {
            id = KST_F_SPD;
            raw = rng_below(state, KST_SPD_RAW_MAX + 1u);
        } else if (kind == 4u) {
            id = KST_F_DUTY;
            raw = KST_DUTY_RAW_MIN
                  + rng_below(state, KST_DUTY_RAW_MAX - KST_DUTY_RAW_MIN + 1u);
            img.r[KST_REG_DUTY_COPY] = (uint8_t)raw;
        } else if (kind == 5u) {
            id = (kst_field_id_t)rng_below(state, KST_F_COUNT);
            raw = rng_below(state, kst_field_raw_max(id) + 1u);
        } else if (kind == 6u) {
            img.r[1u + rng_below(state, KST_REG_MAX)] =
                (uint8_t)rng_below(state, 256);
            continue;
        }
        (void)kst_field_set(&img, id,
                            (uint16_t)(raw & kst_field_raw_max(id)));
    }
    return img;
}

/* After the refusals: no frame went out, nothing is locked, and the next
 * plan runs to its end. */
static void gate_end(unsigned frames)
{
    kst_plan_t plan;

    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_ses.locked, 0);
    CHECK_EQ(g_ses.has_backup, 1);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &plan.target));
    conduct(&g_sim);
}

TEST_CASE(an_edit_plan_is_taken_as_the_planner_built_it_and_in_no_other_form)
{
    const kst_image_t bench = sim_bench_image();
    uint32_t state = 0x4B535432u;
    kst_plan_t before;
    kst_plan_t plan;
    unsigned frames;
    gate_t g;

    up(&g_sim, &g_ses);
    frames = g_sim.n_frames;
    gate_begin(&g);
    memset(&before, 0, sizeof(before));
    /* every field at its ends and in the middle, locked and unlocked */
    for (unsigned f = 0; f < KST_F_COUNT; ++f) {
        const kst_field_id_t id = (kst_field_id_t)f;
        const unsigned max = kst_field_raw_max(id);
        const unsigned raws[] = { 0, 1, max / 2u, max - 1u, max };

        for (unsigned i = 0; i < 10u; ++i) {
            kst_image_t target = g_ses.image;

            (void)kst_field_set(&target, id, (uint16_t)raws[i / 2u]);
            gate_plan(&g, kst_plan_edit(&g_ses.image, &target,
                                        i % 2u != 0u ? ~(kst_field_set_t)0
                                                     : 0u, &plan, NULL),
                      &plan, &before);
        }
    }
    /* seeded pairs, from the bench image and from a changed one */
    for (unsigned i = 0; i < 150u; ++i) {
        const kst_image_t a = i % 2u != 0u ? rng_image(&state, &bench) : bench;
        const kst_image_t b = rng_image(&state, &a);

        gate_plan(&g, kst_plan_edit(&a, &b, ~(kst_field_set_t)0, &plan, NULL),
                  &plan, &before);
    }
    /* Pulse Upper across a change of its high part with Uncontrolled Pos
     * beside it: an extra write where one helps, no plan where none does */
    for (unsigned lo = 0; lo < 256u; lo += 15u) {
        kst_image_t a = bench;
        kst_image_t b;

        CHECK(kst_field_set(&a, KST_F_PULSE_UPPER, 0xBFF));
        CHECK(kst_field_set(&a, KST_F_UNCONT_POS, (uint16_t)(0xB00u + lo)));
        b = a;
        CHECK(kst_field_set(&b, KST_F_PULSE_UPPER, 0xC00));
        gate_plan(&g, kst_plan_edit(&a, &b, ~(kst_field_set_t)0, &plan, NULL),
                  &plan, &before);
        gate_plan(&g, kst_plan_edit(&b, &a, ~(kst_field_set_t)0, &plan, NULL),
                  &plan, &before);
    }
    CHECK_GATE(&g, UINT64_C(0x0B208ECDCDF5B84D), 72487u, 292u,
               18647u, 51u, 584u, 52513u, 0u, 7u);
    gate_end(frames);
}

TEST_CASE(a_restore_and_a_release_are_taken_as_the_planner_built_them)
{
    uint32_t state = 0x4B535433u;
    kst_plan_t before;
    kst_plan_t plan;
    unsigned frames;
    gate_t g;

    up(&g_sim, &g_ses);
    frames = g_sim.n_frames;
    gate_begin(&g);
    memset(&before, 0, sizeof(before));
    for (unsigned i = 0; i < 120u; ++i) {
        kst_image_t current = rng_image(&state, &g_ses.backup);

        if (i % 3u == 0u) {
            current = rng_image(&state, &current);
        }
        gate_plan(&g, kst_plan_restore(&current, &g_ses.backup, &plan),
                  &plan, &before);
        /* the planner's restore to an image that is not the backup */
        if (kst_plan_restore(&g_ses.backup, &current, &plan) == KST_PLAN_OK
            && plan.n != 0u) {
            gate_bad(&g, GATE_RETARGETED, &plan, true);
        }
        if (i % 4u == 0u) {
            gate_plan(&g, kst_plan_release_pairing(&current, &plan), &plan,
                      &before);
        }
    }
    gate_plan(&g, kst_plan_release_pairing(&g_ses.image, &plan), &plan,
              &before);
    gate_end(frames);
    /* A backup with Pulse Lower on a change of its high part and
     * Uncontrolled Pos beside it: the restore from one step below has an
     * extra write, or no checked order and asks for its confirmation. */
    for (unsigned lo = 0; lo < 256u; lo += 15u) {
        kst_image_t a = sim_bench_image();
        kst_image_t b;

        CHECK(kst_field_set(&a, KST_F_PULSE_LOWER, 0x300));
        CHECK(kst_field_set(&a, KST_F_UNCONT_POS, (uint16_t)(0x300u + lo)));
        b = a;
        CHECK(kst_field_set(&b, KST_F_PULSE_LOWER, 0x2FF));
        fresh(&g_sim, &g_ses);
        memcpy(g_sim.reg, a.r, sizeof(a.r));
        enter(&g_sim, &g_ses);
        read_all(&g_sim, &g_ses);
        frames = g_sim.n_frames;
        gate_plan(&g, kst_plan_restore(&b, &g_ses.backup, &plan), &plan,
                  &before);
        CHECK_EQ(g_sim.n_frames, frames);
    }
    CHECK_GATE(&g, UINT64_C(0x5F6C2FA2BEE900D9), 48184u, 162u,
               0u, 90u, 324u, 47573u, 8u, 9u);
}

/**
 * @brief A plan pointer @p off bytes from @p p: the address of a plan that
 *        lies across the session's own copy, which the session must refuse
 *        before it reads it.  The base goes through a volatile, so an -O3
 *        build does not take the copy's bounds for the plan's.
 * @param p   the session's copy
 * @param off the offset, bytes
 * @return the pointer
 */
static const kst_plan_t *at_offset(const kst_plan_t *p, ptrdiff_t off)
{
    const uint8_t *volatile base = (const uint8_t *)p;
    return (const kst_plan_t *)(const void *)(base + off);
}

/* The session checks a plan against the planner's, built into its own
 * copy: a plan that is that copy, or lies across it, cannot be checked. */
TEST_CASE(the_sessions_own_copy_is_not_a_plan_to_run)
{
    kst_plan_t plan;
    unsigned frames;

    up(&g_sim, &g_ses);
    plan = edit_plan(&g_ses, KST_F_BOOST, 19);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    frames = g_sim.n_frames;
    /* the plan that ran last, handed back */
    CHECK_EQ(kst_session_write(&g_ses, &g_ses.plan, false), KST_SES_ERR_ARG);
    CHECK_EQ(g_ses.result, KST_SES_ERR_ARG);
    /* a plan whose last byte is the copy's first, and the other way round */
    CHECK_EQ(kst_session_write(
                 &g_ses,
                 at_offset(&g_ses.plan, -(ptrdiff_t)sizeof(plan) + 1),
                 false), KST_SES_ERR_ARG);
    CHECK_EQ(kst_session_write(
                 &g_ses,
                 at_offset(&g_ses.plan, (ptrdiff_t)sizeof(plan) - 1),
                 false), KST_SES_ERR_ARG);
    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(g_ses.locked, 0);
    /* A refused plan leaves the planner's work in the copy; the next plan
     * replaces it and runs. */
    plan = edit_plan(&g_ses, KST_F_BOOST, 20);
    plan.step[0].value ^= 1u;
    CHECK_EQ(kst_session_write(&g_ses, &plan, false), KST_SES_ERR_BAD_PLAN);
    plan = edit_plan(&g_ses, KST_F_BOOST, 21);
    CHECK_EQ(run_plan(&g_sim, &g_ses, &plan), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &plan.target));
    conduct(&g_sim);
}

/* --- operations that plan inside the session -------------------------------------- */

static kst_image_t image_of(const char *hex)
{
    kst_image_t img;

    for (unsigned i = 0; i < KST_REG_COUNT; ++i) {
        unsigned v = 0;

        (void)sscanf(hex + 2u * i, "%2x", &v);
        img.r[i] = (uint8_t)v;
    }
    return img;
}

/* In programming mode with the image read, the servo holding @p img. */
static void up_with(sim_t *sim, kst_session_t *s, const kst_image_t *img)
{
    fresh(sim, s);
    memcpy(sim->reg, img->r, sizeof(sim->reg));
    enter(sim, s);
    read_all(sim, s);
}

/* The start of an edit that needs an extra write (@p path) or has no order
 * at all; its target sets Pulse Upper to 0xC00. */
static kst_image_t upper_start(bool path)
{
    kst_image_t img = sim_bench_image();

    (void)kst_field_set(&img, KST_F_PULSE_UPPER, 0xBFF);
    (void)kst_field_set(&img, KST_F_UNCONT_POS, path ? 0xB20 : 0xBFF);
    return img;
}

static kst_image_t upper_target(const kst_image_t *start)
{
    kst_image_t img = *start;

    (void)kst_field_set(&img, KST_F_PULSE_UPPER, 0xC00);
    return img;
}

/* An edit of 86,312 units: 864 slices. */
static const char k_long_a[] =
    "00f5f514487704eff4b20fc710091400969600010b000000000000e301100000";
static const char k_long_b[] =
    "00f5f51448770465cb840d8e66041400969600010b000000000000e301100000";

/* Step through the planning.  Every call is one slice: it returns
 * KST_SES_BUSY, sends nothing and takes KST_PLAN_SLICE_UNITS units or up to
 * one piece more.  The number of calls, the last one included. */
static unsigned plan_through(sim_t *sim, kst_session_t *s)
{
    const unsigned frames = sim->n_frames;
    unsigned calls = 0;

    while (s->planning != 0u && calls < 4000u) {
        const uint32_t before = kst_plan_units(&s->job);
        const kst_ses_t r = kst_session_step(s);
        const uint32_t took = kst_plan_units(&s->job) - before;

        calls++;
        sim->now_us += 100u;
        CHECK_EQ(sim->n_frames, frames);
        CHECK(!sim->busy);
        CHECK(took < KST_PLAN_SLICE_UNITS + KST_PLAN_PIECE_UNITS);
        if (s->planning != 0u) {
            CHECK_EQ(r, KST_SES_BUSY);
            CHECK_EQ(s->result, KST_SES_BUSY);
            CHECK_EQ(s->plan_result, KST_PLAN_BUSY);
            CHECK(took >= KST_PLAN_SLICE_UNITS);
        }
    }
    return calls;
}

static bool same_wire(const sim_t *a, const sim_t *b, unsigned from)
{
    if (a->n_frames != b->n_frames || a->n_writes != b->n_writes) {
        return false;
    }
    for (unsigned i = from; i < a->n_frames && i < SIM_LOG_MAX; ++i) {
        if (a->log[i].kind != b->log[i].kind || a->log[i].reg != b->log[i].reg
            || a->log[i].value != b->log[i].value) {
            return false;
        }
    }
    return true;
}

TEST_CASE(an_edit_planned_by_the_session_is_the_planners_plan_on_the_wire)
{
    const kst_image_t bench = sim_bench_image();
    kst_image_t a[5];
    kst_image_t b[5];

    a[0] = bench;                       /* nothing to write */
    b[0] = bench;
    a[1] = bench;                       /* one register */
    b[1] = bench;
    CHECK(kst_field_edit(&b[1], KST_F_BOOST, 19));
    a[2] = bench;                       /* the duty pair */
    b[2] = bench;
    CHECK(kst_field_edit(&b[2], KST_F_DUTY, 200));
    a[3] = upper_start(true);           /* an extra write */
    b[3] = upper_target(&a[3]);
    a[4] = bench;                       /* both searched groups and more */
    b[4] = bench;
    CHECK(kst_field_edit(&b[4], KST_F_PULSE_UPPER, 0xA40));
    CHECK(kst_field_edit(&b[4], KST_F_PULSE_LOWER, 0x520));
    CHECK(kst_field_edit(&b[4], KST_F_UNCONT_POS, 0x800));
    CHECK(kst_field_edit(&b[4], KST_F_SPD, 0x234));
    CHECK(kst_field_edit(&b[4], KST_F_DUTY, 200));
    CHECK(kst_field_edit(&b[4], KST_F_BOOST, 30));

    for (unsigned i = 0; i < 5u; ++i) {
        kst_plan_t plan;
        unsigned frames;

        /* the caller's plan through kst_session_write() */
        up_with(&g_sim_b, &g_ses_b, &a[i]);
        CHECK_EQ(kst_plan_edit(&a[i], &b[i], 0, &plan, NULL), KST_PLAN_OK);
        CHECK_EQ(run_plan(&g_sim_b, &g_ses_b, &plan), KST_SES_OK);

        up_with(&g_sim, &g_ses, &a[i]);
        frames = g_sim.n_frames;
        CHECK_EQ(kst_session_edit(&g_ses, &b[i], 0), KST_SES_BUSY);
        CHECK_EQ(g_ses.planning, 1);
        CHECK_EQ(g_ses.plan_result, KST_PLAN_BUSY);
        CHECK(plan_through(&g_sim, &g_ses) >= 1u);
        CHECK_EQ(g_ses.plan_result, KST_PLAN_OK);
        CHECK(kst_session_plan(&g_ses) == &g_ses.plan);
        CHECK(memcmp(kst_session_plan(&g_ses), &plan, sizeof(plan)) == 0);
        CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
        CHECK(servo_holds(&g_sim, &b[i]));
        CHECK(same_wire(&g_sim, &g_sim_b, frames));
        CHECK_EQ(g_ses.step_index, plan.n);
        CHECK_EQ(g_ses.locked, 0);
        CHECK(memcmp(&g_ses.image, &b[i], sizeof(b[i])) == 0);
        CHECK(memcmp(&g_ses.plan, &plan, sizeof(plan)) == 0);
        conduct(&g_sim);
    }
    CHECK(kst_session_plan(NULL) == NULL);
}

TEST_CASE(a_restore_planned_by_the_session_puts_the_backup_back_and_unlocks)
{
    kst_image_t target = sim_bench_image();
    const kst_image_t bench = target;
    kst_plan_t plan;

    CHECK(kst_field_edit(&target, KST_F_PULSE_UPPER, 0xA40));
    CHECK(kst_field_edit(&target, KST_F_SPD, 0x234));
    CHECK(kst_field_edit(&target, KST_F_BOOST, 19));
    up(&g_sim, &g_ses);
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_BUSY);
    while (g_sim.n_writes < 1u) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_ses.locked, 1);
    read_all(&g_sim, &g_ses);
    /* Locked: no edit and no release, at once. */
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_ERR_LOCKED);
    CHECK_EQ(g_ses.result, KST_SES_ERR_LOCKED);
    CHECK_EQ(kst_session_release_pairing(&g_ses), KST_SES_ERR_LOCKED);
    CHECK_EQ(g_ses.planning, 0);
    /* The way back. */
    CHECK_EQ(kst_plan_restore(&g_ses.image, &bench, &plan), KST_PLAN_OK);
    CHECK(plan.n >= 1u);
    CHECK_EQ(kst_session_restore(&g_ses, false), KST_SES_BUSY);
    CHECK_EQ(g_ses.planning, 1);
    (void)plan_through(&g_sim, &g_ses);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_OK);
    CHECK(memcmp(kst_session_plan(&g_ses), &plan, sizeof(plan)) == 0);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &bench));
    CHECK_EQ(g_ses.locked, 0);
    /* With nothing to write it succeeds as well. */
    CHECK_EQ(kst_session_restore(&g_ses, false), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(kst_session_plan(&g_ses)->n, 0);
    conduct(&g_sim);
}

TEST_CASE(the_session_releases_the_pairing_without_a_planning_phase)
{
    unsigned frames;

    up(&g_sim, &g_ses);
    frames = g_sim.n_frames;
    CHECK_EQ(kst_session_release_pairing(&g_ses), KST_SES_BUSY);
    CHECK_EQ(g_ses.planning, 0);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_OK);
    CHECK_EQ(kst_session_plan(&g_ses)->kind, KST_PLAN_RELEASE_PAIRING);
    CHECK_EQ(kst_session_plan(&g_ses)->n, 1);
    /* The first step is on the wire. */
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(g_sim.n_frames > frames);
    CHECK_EQ(g_sim.reg[0x1D], 0x00);
    CHECK_EQ(g_sim.n_writes, 1);
    /* Released already: no write. */
    CHECK_EQ(kst_session_release_pairing(&g_ses), KST_SES_BUSY);
    CHECK_EQ(kst_session_plan(&g_ses)->n, 0);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_sim.n_writes, 1);
    CHECK_EQ(kst_session_restore(&g_ses, false), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_sim.reg[0x1D], 0x10);
    conduct(&g_sim);
}

TEST_CASE(an_unchecked_restore_planned_by_the_session_ends_unconfirmed)
{
    kst_image_t first = sim_bench_image();
    unsigned frames;

    CHECK(kst_field_edit(&first, KST_F_PULSE_UPPER, 0xC00));
    CHECK(kst_field_edit(&first, KST_F_UNCONT_POS, 0xBFF));
    up_with(&g_sim, &g_ses, &first);
    /* The servo as writes of the session left it. */
    g_ses.wrote_regs |= BIT(0x08) | BIT(0x09);
    g_sim.reg[0x08] = 0xFF;
    g_sim.reg[0x09] = (uint8_t)((g_sim.reg[0x09] & 0x0Fu) | 0xB0u);
    read_all(&g_sim, &g_ses);
    frames = g_sim.n_frames;
    /* Whether the plan is unchecked is known when the planning ends. */
    CHECK_EQ(kst_session_restore(&g_ses, false), KST_SES_BUSY);
    (void)plan_through(&g_sim, &g_ses);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_UNCONFIRMED);
    CHECK_EQ(g_ses.result, KST_SES_ERR_UNCONFIRMED);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_OK);
    CHECK_EQ(kst_session_plan(&g_ses)->unchecked, 1);
    CHECK_EQ(kst_session_plan(&g_ses)->n, 2);
    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(g_ses.locked, 0);
    /* The confirmation does not carry over to another operation. */
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_BUSY);
    kst_session_abort(&g_ses);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(kst_session_restore(&g_ses, false), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_UNCONFIRMED);
    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &first));
    CHECK_EQ(g_sim.n_writes, 2);
    conduct(&g_sim);
}

TEST_CASE(a_long_plan_is_one_slice_per_step_and_sends_nothing_until_it_is_there)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);
    kst_plan_t plan;
    unsigned calls;

    up_with(&g_sim, &g_ses, &a);
    CHECK_EQ(g_ses.fingerprint_ok, 1);
    CHECK_EQ(g_ses.plan_cap, KST_PLAN_WORK_CAP);
    CHECK_EQ(kst_plan_edit(&a, &b, ~(kst_field_set_t)0, &plan, NULL),
             KST_PLAN_OK);
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    calls = plan_through(&g_sim, &g_ses);
    CHECK_EQ(kst_plan_units(&g_ses.job), 86312u);
    CHECK(calls >= 86312u / (KST_PLAN_SLICE_UNITS + KST_PLAN_PIECE_UNITS));
    CHECK(calls <= 86312u / KST_PLAN_SLICE_UNITS + 1u);
    CHECK(memcmp(kst_session_plan(&g_ses), &plan, sizeof(plan)) == 0);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &b));
    conduct(&g_sim);
}

TEST_CASE(an_abort_while_the_session_plans_sends_nothing_and_locks_nothing)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);
    unsigned frames;

    up_with(&g_sim, &g_ses, &a);
    frames = g_sim.n_frames;
    /* at the first step, in the middle and at the last slice but one */
    for (unsigned stop = 0; stop < 3u; ++stop) {
        const unsigned slices = stop == 0u ? 0u : stop == 1u ? 400u : 840u;

        CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0),
                 KST_SES_BUSY);
        for (unsigned i = 0; i < slices; ++i) {
            CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
            g_sim.now_us += 100u;
        }
        CHECK_EQ(g_ses.planning, 1);
        kst_session_abort(&g_ses);
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_ABORTED);
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_ABORTED);
        CHECK_EQ(g_ses.result, KST_SES_ERR_ABORTED);
        CHECK_EQ(g_ses.planning, 0);
        CHECK_EQ(g_ses.locked, 0);
        CHECK_EQ(g_ses.in_mode, 1);
        CHECK_EQ(g_sim.n_frames, frames);
        CHECK(servo_holds(&g_sim, &a));
    }
    /* The same request again: planned from its start and run. */
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    (void)plan_through(&g_sim, &g_ses);
    CHECK_EQ(kst_plan_units(&g_ses.job), 86312u);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &b));
    /* A restore ends the same way. */
    frames = g_sim.n_frames;
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_BUSY);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    kst_session_abort(&g_ses);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);
}

TEST_CASE(a_power_cycle_while_the_session_plans_ends_it_with_nothing_sent)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);
    unsigned frames;

    up_with(&g_sim, &g_ses, &a);
    frames = g_sim.n_frames;
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    for (unsigned i = 0; i < 10u; ++i) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    }
    kst_session_power_cycled(&g_ses);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_ses.in_mode, 0);
    CHECK_EQ(g_ses.planning, 0);
    CHECK_EQ(g_ses.locked, 0);
    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0),
             KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(kst_session_restore(&g_ses, false), KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(kst_session_release_pairing(&g_ses), KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(g_ses.result, KST_SES_ERR_NOT_IN_MODE);
}

/* A power cycle under a write: the write's end, which records what it may
 * have written and locks the session, comes after the call.  The servo is
 * forgotten after that end, not before it. */
TEST_CASE(a_power_cycle_under_a_write_forgets_the_servo_when_the_write_ends)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);

    up_with(&g_sim, &g_ses, &a);
    g_sim.n_writes = 0;
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    for (unsigned i = 0; i < 200000u && g_sim.n_writes == 0u; ++i) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
        g_sim.now_us += 100u;
    }
    CHECK(g_sim.n_writes > 0u);
    g_sim.in_mode = false;
    kst_session_power_cycled(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_ses.in_mode, 0);
    CHECK_EQ(g_ses.has_backup, 0);
    CHECK_EQ(g_ses.wrote_regs, 0u);
    CHECK_EQ(g_ses.locked, 0);
    enter(&g_sim, &g_ses);
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_ERR_NO_BACKUP);
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_ses.has_backup, 1);
    CHECK(servo_holds(&g_sim, &g_ses.backup));
    /* The read after the cycle records no write. */
    CHECK_EQ(g_ses.wrote_regs, 0u);
    conduct(&g_sim);
}

TEST_CASE(a_second_request_while_the_session_plans_is_refused_and_changes_nothing)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);
    kst_image_t other = a;
    kst_plan_t plan;

    CHECK(kst_field_edit(&other, KST_F_BOOST, 19));
    CHECK_EQ(kst_plan_edit(&a, &other, 0, &plan, NULL), KST_PLAN_OK);
    up_with(&g_sim, &g_ses, &a);
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    for (unsigned i = 0; i < 300u; ++i) {
        if (i == 0u || i == 150u) {
            CHECK_EQ(kst_session_edit(&g_ses, &other, 0), KST_SES_ERR_BUSY);
            CHECK_EQ(kst_session_edit(&g_ses, NULL, 0), KST_SES_ERR_BUSY);
            CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_ERR_BUSY);
            CHECK_EQ(kst_session_release_pairing(&g_ses), KST_SES_ERR_BUSY);
            CHECK_EQ(kst_session_write(&g_ses, &plan, false),
                     KST_SES_ERR_BUSY);
            CHECK_EQ(kst_session_read_all(&g_ses), KST_SES_ERR_BUSY);
            CHECK_EQ(kst_session_verify(&g_ses, &a), KST_SES_ERR_BUSY);
            CHECK_EQ(kst_session_enter(&g_ses), KST_SES_ERR_BUSY);
            CHECK_EQ(g_ses.result, KST_SES_BUSY);
            CHECK_EQ(g_ses.planning, 1);
        }
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    }
    (void)plan_through(&g_sim, &g_ses);
    /* The units of the first request, not one more or less. */
    CHECK_EQ(kst_plan_units(&g_ses.job), 86312u);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &b));
    conduct(&g_sim);
}

TEST_CASE(what_the_planner_refuses_at_once_starts_no_operation)
{
    const kst_image_t bench = sim_bench_image();
    kst_image_t target = bench;
    unsigned frames;

    /* no target: the same answer in every state of the session */
    fresh(&g_sim, &g_ses);
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_ERR_NOT_IN_MODE);
    CHECK_EQ(kst_session_edit(&g_ses, NULL, 0), KST_SES_ERR_ARG);
    CHECK_EQ(g_ses.result, KST_SES_ERR_ARG);
    enter(&g_sim, &g_ses);
    CHECK_EQ(kst_session_edit(&g_ses, NULL, 0), KST_SES_ERR_ARG);
    read_all(&g_sim, &g_ses);
    g_ses.locked = 1;
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_ERR_LOCKED);
    CHECK_EQ(kst_session_edit(&g_ses, NULL, 0), KST_SES_ERR_ARG);
    g_ses.locked = 0;
    g_ses.fingerprint_ok = 0;
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_ERR_FINGERPRINT);
    CHECK_EQ(kst_session_edit(&g_ses, NULL, 0), KST_SES_ERR_ARG);
    CHECK_EQ(g_ses.result, KST_SES_ERR_ARG);
    CHECK_EQ(g_ses.planning, 0);
    /* no backup */
    fresh(&g_sim, &g_ses);
    enter(&g_sim, &g_ses);
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_ERR_NO_BACKUP);
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_ERR_NO_BACKUP);
    CHECK_EQ(kst_session_release_pairing(&g_ses), KST_SES_ERR_NO_BACKUP);
    CHECK_EQ(g_ses.result, KST_SES_ERR_NO_BACKUP);
    /* no session */
    CHECK_EQ(kst_session_edit(NULL, &target, 0), KST_SES_ERR_ARG);
    CHECK_EQ(kst_session_restore(NULL, true), KST_SES_ERR_ARG);
    CHECK_EQ(kst_session_release_pairing(NULL), KST_SES_ERR_ARG);

    read_all(&g_sim, &g_ses);
    frames = g_sim.n_frames;
    CHECK_EQ(kst_session_edit(&g_ses, NULL, 0), KST_SES_ERR_ARG);
    CHECK_EQ(g_ses.result, KST_SES_ERR_ARG);
    /* register 0x00 */
    target.r[0x00] ^= 0x01u;
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.result, KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_ERR_R00);
    CHECK_EQ(g_ses.planning, 0);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_NO_PLAN);
    /* register 0x1D */
    target = bench;
    target.r[0x1D] = 0x00;
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_ERR_PAIRING);
    /* a hard rule: Pulse Lower above Pulse Upper */
    target = bench;
    (void)kst_field_set(&target, KST_F_PULSE_LOWER, 0xFFF);
    CHECK_EQ(kst_session_edit(&g_ses, &target, ~(kst_field_set_t)0),
             KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_ERR_RULES);
    CHECK(g_ses.plan_rules != 0u);
    CHECK_EQ(g_ses.planning, 0);
    CHECK_EQ(g_sim.n_frames, frames);
    /* The next request that plans clears the rules. */
    target = bench;
    CHECK(kst_field_edit(&target, KST_F_BOOST, 19));
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_BUSY);
    CHECK_EQ(g_ses.plan_rules, 0);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);

    /* A backup that differs in register 0x00 is not restored. */
    g_sim.reg[0x00] ^= 0x01u;
    read_all(&g_sim, &g_ses);
    frames = g_sim.n_frames;
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_ERR_R00);
    CHECK_EQ(g_ses.planning, 0);
    CHECK_EQ(g_sim.n_frames, frames);
    conduct(&g_sim);
}

TEST_CASE(a_servo_that_fails_the_fingerprint_is_restored_and_not_edited)
{
    kst_image_t target;
    unsigned frames;

    up(&g_sim, &g_ses);
    g_sim.reg[0x06] = 0x05;
    read_all(&g_sim, &g_ses);
    CHECK_EQ(g_ses.fingerprint_ok, 0);
    frames = g_sim.n_frames;
    target = g_ses.image;
    CHECK(kst_field_edit(&target, KST_F_BOOST, 19));
    CHECK_EQ(kst_session_edit(&g_ses, &target, 0), KST_SES_ERR_FINGERPRINT);
    CHECK_EQ(g_ses.result, KST_SES_ERR_FINGERPRINT);
    CHECK_EQ(kst_session_release_pairing(&g_ses), KST_SES_ERR_FINGERPRINT);
    CHECK_EQ(g_sim.n_frames, frames);
    /* The restore is taken, and ends before a write: register 06 is one
     * the session never wrote. */
    CHECK_EQ(kst_session_restore(&g_ses, false), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_CHANGED);
    CHECK_EQ(g_sim.reg[0x06], 0x05);
    CHECK_EQ(g_sim.n_frames > frames, 1);
    conduct(&g_sim);
}

TEST_CASE(no_path_and_a_spent_cap_end_with_no_plan_and_tell_which)
{
    const kst_image_t none = upper_start(false);
    const kst_image_t some = upper_start(true);
    const kst_image_t none_b = upper_target(&none);
    const kst_image_t some_b = upper_target(&some);
    uint32_t units;
    unsigned frames;

    /* The planner's verdict: no order. */
    up_with(&g_sim, &g_ses, &none);
    frames = g_sim.n_frames;
    CHECK_EQ(kst_session_edit(&g_ses, &none_b, 0), KST_SES_BUSY);
    CHECK(plan_through(&g_sim, &g_ses) > 1u);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.result, KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_ERR_NO_PATH);
    CHECK_EQ(kst_session_plan(&g_ses)->n, 0);
    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(g_ses.locked, 0);

    /* The cap one unit below the need: no verdict. */
    up_with(&g_sim, &g_ses, &some);
    CHECK_EQ(kst_session_edit(&g_ses, &some_b, 0), KST_SES_BUSY);
    (void)plan_through(&g_sim, &g_ses);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_OK);
    units = kst_plan_units(&g_ses.job);
    CHECK(units > KST_PLAN_SLICE_UNITS);
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_sim.n_writes, 0);

    g_ses.plan_cap = units - 1u;
    frames = g_sim.n_frames;
    CHECK_EQ(kst_session_edit(&g_ses, &some_b, 0), KST_SES_BUSY);
    (void)plan_through(&g_sim, &g_ses);
    CHECK_EQ(kst_session_step(&g_ses), KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_ERR_TOO_COMPLEX);
    CHECK_EQ(kst_session_plan(&g_ses)->n, 0);
    CHECK_EQ(g_sim.n_frames, frames);
    CHECK_EQ(g_ses.locked, 0);
    /* A restore under the same cap. */
    g_sim.reg[0x08] = some_b.r[0x08];
    g_sim.reg[0x09] = some_b.r[0x09];
    read_all(&g_sim, &g_ses);
    g_ses.plan_cap = 20u;
    frames = g_sim.n_frames;
    CHECK_EQ(kst_session_restore(&g_ses, true), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_NO_PLAN);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_ERR_TOO_COMPLEX);
    CHECK_EQ(g_sim.n_frames, frames);
    g_sim.reg[0x08] = some.r[0x08];
    g_sim.reg[0x09] = some.r[0x09];
    read_all(&g_sim, &g_ses);

    /* The cap at the need: the plan, and it runs. */
    g_ses.plan_cap = units;
    CHECK_EQ(kst_session_edit(&g_ses, &some_b, 0), KST_SES_BUSY);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_OK);
    CHECK(servo_holds(&g_sim, &some_b));
    conduct(&g_sim);
}

/* A caller that asks again for the target of the session's plan passes
 * an image that lies in the plan the request clears. */
TEST_CASE(the_target_of_the_sessions_own_plan_is_planned_again)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);
    kst_plan_t plan;

    CHECK_EQ(kst_plan_edit(&a, &b, ~(kst_field_set_t)0, &plan, NULL),
             KST_PLAN_OK);
    up_with(&g_sim, &g_ses, &a);
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    for (unsigned i = 0; i < 100u; ++i) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    }
    kst_session_abort(&g_ses);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_ABORTED);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK(memcmp(&kst_session_plan(&g_ses)->target, &b, sizeof(b)) == 0);

    CHECK_EQ(kst_session_edit(&g_ses, &kst_session_plan(&g_ses)->target,
                              ~(kst_field_set_t)0), KST_SES_BUSY);
    CHECK(memcmp(&kst_session_plan(&g_ses)->target, &b, sizeof(b)) == 0);
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_OK);
    CHECK_EQ(g_ses.plan_result, KST_PLAN_OK);
    CHECK(memcmp(kst_session_plan(&g_ses), &plan, sizeof(plan)) == 0);
    CHECK(servo_holds(&g_sim, &b));
    conduct(&g_sim);
}

TEST_CASE(a_servo_that_changes_while_the_session_plans_is_not_written)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);

    up_with(&g_sim, &g_ses, &a);
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    for (unsigned i = 0; i < 100u; ++i) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    }
    g_sim.reg[0x03] = 0x15;
    CHECK_EQ(sim_run(&g_sim, &g_ses), KST_SES_ERR_CHANGED);
    CHECK_EQ(g_ses.diff_regs, BIT(0x03));
    CHECK_EQ(g_ses.plan_result, KST_PLAN_OK);
    CHECK_EQ(g_sim.n_writes, 0);
    CHECK_EQ(g_ses.locked, 0);
    conduct(&g_sim);
}

TEST_CASE(a_session_moved_while_it_plans_builds_its_own_plan)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);
    kst_plan_t plan;

    CHECK_EQ(kst_plan_edit(&a, &b, ~(kst_field_set_t)0, &plan, NULL),
             KST_PLAN_OK);
    up_with(&g_sim, &g_ses, &a);
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    for (unsigned i = 0; i < 300u; ++i) {
        CHECK_EQ(kst_session_step(&g_ses), KST_SES_BUSY);
    }
    memcpy(&g_ses_b, &g_ses, sizeof(g_ses));
    memset(&g_ses, 0x5A, sizeof(g_ses));
    (void)plan_through(&g_sim, &g_ses_b);
    CHECK(memcmp(kst_session_plan(&g_ses_b), &plan, sizeof(plan)) == 0);
    CHECK_EQ(sim_run(&g_sim, &g_ses_b), KST_SES_OK);
    CHECK(servo_holds(&g_sim, &b));
    conduct(&g_sim);
}

TEST_CASE(two_sessions_plan_side_by_side)
{
    const kst_image_t a = image_of(k_long_a);
    const kst_image_t b = image_of(k_long_b);
    const kst_image_t c = upper_start(true);
    const kst_image_t d = upper_target(&c);
    kst_ses_t ra = KST_SES_BUSY;
    kst_ses_t rb = KST_SES_BUSY;

    up_with(&g_sim, &g_ses, &a);
    up_with(&g_sim_b, &g_ses_b, &c);
    CHECK_EQ(kst_session_edit(&g_ses, &b, ~(kst_field_set_t)0), KST_SES_BUSY);
    CHECK_EQ(kst_session_edit(&g_ses_b, &d, 0), KST_SES_BUSY);
    for (unsigned i = 0;
         i < 100000u && (ra == KST_SES_BUSY || rb == KST_SES_BUSY); ++i) {
        ra = kst_session_step(&g_ses);
        rb = kst_session_step(&g_ses_b);
        g_sim.now_us += 100u;
        g_sim_b.now_us += 130u;
    }
    CHECK_EQ(ra, KST_SES_OK);
    CHECK_EQ(rb, KST_SES_OK);
    CHECK(servo_holds(&g_sim, &b));
    CHECK(servo_holds(&g_sim_b, &d));
    conduct(&g_sim);
    conduct(&g_sim_b);
}

int main(void)
{
    RUN(a_driver_without_all_3_functions_is_refused);
    RUN(missing_arguments_are_refused);
    RUN(nothing_but_enter_runs_outside_programming_mode);
    RUN(one_operation_runs_at_a_time);
    RUN(entry_holds_the_line_low_100_ms_then_reads_and_syncs);
    RUN(a_servo_already_in_the_mode_answers_the_first_read);
    RUN(a_servo_in_the_mode_does_not_acknowledge_a_sync);
    RUN(a_lost_acknowledge_is_found_by_the_last_read);
    RUN(no_servo_ends_the_entry_after_read_sync_read);
    RUN(an_acknowledge_at_another_bit_rate_is_no_entry);
    RUN(read_all_is_3_passes_over_32_registers);
    RUN(the_first_image_read_stays_the_backup);
    RUN(one_deviating_read_costs_2_more_passes);
    RUN(three_equal_reads_in_5_are_enough_and_2_are_not);
    RUN(a_first_read_that_fails_leaves_no_backup);
    RUN(a_pass_without_a_single_reply_is_no_servo);
    RUN(a_servo_that_goes_silent_in_a_later_pass_is_no_servo);
    RUN(a_lost_reply_is_followed_by_20_ms_of_silence);
    RUN(a_reply_outside_its_time_or_rate_is_not_taken);
    RUN(a_write_is_read_before_read_back_twice_and_verified_in_full);
    RUN(a_plan_of_no_writes_reads_and_ends);
    RUN(max_duty_goes_to_02_then_to_01);
    RUN(the_reply_to_a_write_is_not_what_the_write_is_judged_by);
    RUN(a_lost_read_back_is_settled_by_a_full_read);
    RUN(a_write_that_does_not_take_is_tried_3_times);
    RUN(a_failed_write_keeps_the_steps_that_were_settled_before_it);
    RUN(a_register_left_at_a_third_value_is_written_back);
    RUN(a_torn_duty_pair_is_rolled_back);
    RUN(a_roll_back_that_fails_3_times_leaves_the_session_locked);
    RUN(a_torn_position_pair_is_rolled_back);
    RUN(a_plan_with_an_extra_write_rolls_back_through_it);
    RUN(a_write_that_lands_in_another_register_ends_the_plan);
    RUN(a_write_that_lands_in_a_second_register_is_caught_by_the_verify);
    RUN(an_undo_that_lands_in_a_second_register_is_caught);
    RUN(a_servo_that_differs_from_the_plans_start_is_not_written);
    RUN(a_restore_goes_to_the_servo_of_the_backup_only);
    RUN(a_restore_takes_back_what_the_sessions_writes_changed);
    RUN(a_plan_that_no_planner_builds_is_refused);
    RUN(a_servo_that_fails_the_fingerprint_is_read_only);
    RUN(releasing_the_pairing_and_restoring_it);
    RUN(an_unchecked_restore_needs_its_confirmation);
    RUN(verify_names_the_registers_that_differ);
    RUN(a_verify_against_the_backup_unlocks);
    RUN(a_failed_read_before_the_first_write_locks_nothing);
    RUN(a_failed_read_after_a_write_locks_the_session);
    RUN(an_abort_in_the_entry_wait_sends_nothing);
    RUN(an_abort_before_the_first_write_frame_marks_no_register);
    RUN(an_abort_never_cuts_a_frame);
    RUN(an_abort_after_the_first_write_locks_and_before_it_does_not);
    RUN(a_restore_with_nothing_to_write_unlocks);
    RUN(a_power_cycle_leaves_the_mode_and_ends_what_runs);
    RUN(a_power_cycle_drops_the_backup_so_a_swapped_servo_gets_none_of_it);
    RUN(a_driver_that_refuses_a_frame_ends_the_operation);
    RUN(a_driver_that_never_finishes_ends_the_operation);
    RUN(the_driver_has_5_ms_after_the_window);
    RUN(the_clock_may_wrap_in_any_wait);
    RUN(a_slow_caller_makes_the_gaps_longer_and_nothing_else);
    RUN(two_sessions_run_side_by_side);
    RUN(an_edit_plan_is_taken_as_the_planner_built_it_and_in_no_other_form);
    RUN(a_restore_and_a_release_are_taken_as_the_planner_built_them);
    RUN(the_sessions_own_copy_is_not_a_plan_to_run);
    RUN(an_edit_planned_by_the_session_is_the_planners_plan_on_the_wire);
    RUN(a_restore_planned_by_the_session_puts_the_backup_back_and_unlocks);
    RUN(the_session_releases_the_pairing_without_a_planning_phase);
    RUN(an_unchecked_restore_planned_by_the_session_ends_unconfirmed);
    RUN(a_long_plan_is_one_slice_per_step_and_sends_nothing_until_it_is_there);
    RUN(an_abort_while_the_session_plans_sends_nothing_and_locks_nothing);
    RUN(a_power_cycle_while_the_session_plans_ends_it_with_nothing_sent);
    RUN(a_power_cycle_under_a_write_forgets_the_servo_when_the_write_ends);
    RUN(a_second_request_while_the_session_plans_is_refused_and_changes_nothing);
    RUN(what_the_planner_refuses_at_once_starts_no_operation);
    RUN(a_servo_that_fails_the_fingerprint_is_restored_and_not_edited);
    RUN(no_path_and_a_spent_cap_end_with_no_plan_and_tell_which);
    RUN(the_target_of_the_sessions_own_plan_is_planned_again);
    RUN(a_servo_that_changes_while_the_session_plans_is_not_written);
    RUN(a_session_moved_while_it_plans_builds_its_own_plan);
    RUN(two_sessions_plan_side_by_side);
    return test_summary("kst_session");
}
