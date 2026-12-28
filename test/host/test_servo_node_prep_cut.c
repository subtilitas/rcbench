/**
 * @file
 * @brief servo_node_prep.h where a step's answer never comes, on a node whose
 *        first eight slots are taken, and with a note that names nothing
 *        (servo_node_prep_rig.h).
 *
 * The failures this is about: a run on a pin that something else has, or
 * planned from pages that are not read; an output on after a step that got no
 * answer; a register written for a port that never read off; a port taken for
 * given back that was not read; a note without a sense written to a node.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_page_ids.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "servo_node_prep_rig.h"
#include "../../shared/ui/servo_node/servo_node_prep_test.h"

/** @brief A plan for S@p k on the snapshot as it stands. */
static snp_why_t plan(unsigned k, snp_for_t what, snp_note_t *o)
{
    const snp_in_t in = in_now();
    return snp_plan(&in, k, what, 5000u, o);
}

/** @brief Nothing was asked, written or kept, and nothing is under way. */
static void untouched(void)
{
    CHECK(!snp_working(&pr));
    CHECK_EQ(far.asks, 0u);
    CHECK_EQ(far.jobs, 0u);
    CHECK_EQ(far.keeps, 0u);
    CHECK(as_before());
}

/** @brief To step @p st, 20s at most. */
static void to_step(snp_st_t st)
{
    for (int i = 0; i < 1000 && pr.st != (uint8_t)st; ++i) {
        run_for(FRAME);
    }
    CHECK_EQ(pr.st, st);
}

/** @brief The run on S3 READY. */
static void ready(snp_for_t what)
{
    CHECK_EQ(begin(3u, what, 5000u), SNP_OK);
    CHECK(to_ready());
}

/** @brief Everything off, the port as it was and the note out of the flash. */
static void all_back(void)
{
    CHECK(off());
    CHECK(as_before());
    CHECK_EQ(far.flash_n, 0u);
    CHECK_EQ(far.bad, 0u);
    CHECK(!snp_owed(&pr));
}

/* ------------------------------------------------------------ the refusals */

/* One page not read, or not current, is enough. */
TEST_CASE(no_run_is_planned_from_pages_that_are_not_read)
{
    up(0u, 4u, 40u);
    bool *const k_have[] = {
        &nio_rio.snap.complete, &nio_rio.snap.have_id, &nio_rio.snap.have_out,
        &nio_rio.snap.have_cfg, &nio_rio.snap.have_prog
    };
    for (size_t i = 0u; i < sizeof(k_have) / sizeof(k_have[0]); ++i) {
        *k_have[i] = false;
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_NOT_READ);
        /* The set-up reads it through the snapshot, unseen by cppcheck. */
        // cppcheck-suppress redundantAssignment
        *k_have[i] = true;
    }
    snp_in_t in = in_now();
    bool *const k_fresh[] = { &v.fresh, &v.win_fresh, &v.pw_fresh };
    for (size_t i = 0u; i < sizeof(k_fresh) / sizeof(k_fresh[0]); ++i) {
        *k_fresh[i] = false;
        CHECK_EQ(snp_begin(&pr, &in, 3u, SNP_FOR_PORT, 5000u), SNP_NOT_READ);
        /* The set-up reads it through the snapshot, unseen by cppcheck. */
        // cppcheck-suppress redundantAssignment
        *k_fresh[i] = true;
    }
    in.snap = NULL;
    CHECK_EQ(snp_begin(&pr, &in, 3u, SNP_FOR_PORT, 5000u), SNP_NOT_READ);
    in = in_now();
    in.addr = NULL;
    CHECK_EQ(snp_begin(&pr, &in, 3u, SNP_FOR_PORT, 5000u), SNP_NOT_READ);
    in = in_now();
    in.v = NULL;
    CHECK_EQ(snp_plan(&in, 3u, SNP_FOR_PORT, 5000u, NULL), SNP_NOT_READ);
    snp_note_t o;
    memset(&o, 0xA5, sizeof(o));
    CHECK_EQ(snp_plan(NULL, 3u, SNP_FOR_PORT, 5000u, &o), SNP_NOT_READ);
    CHECK_EQ(o.k, 0u);                  /* no note comes with a refusal */
    CHECK_EQ(o.n, 0u);
    untouched();
}

/* Every programming port has a throttle, or a pin the IOmcu refuses. */
TEST_CASE(no_free_programming_port_is_refused)
{
    up(0u, 0u, 40u);
    uint16_t *g = nio_rio.snap.prog;
    CHECK_EQ(plan(3u, SNP_FOR_PORT, NULL), SNP_OK);
    g[LINK_PG_FLAGS] |= (uint16_t)(LINK_PG_F_REFUSED(0u)
                                   | LINK_PG_F_REFUSED(1u));
    g[LINK_PG_FUNC(2u)] = LINK_PG_FN_DSHOT300;
    g[LINK_PG_FUNC(3u)] = LINK_PG_FN_DSHOT600;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_FULL);
    /* A pin without a function, and one on every other port. */
    g[LINK_PG_FLAGS] = 0u;
    for (unsigned p = 0u; p < LINK_PG_PORTS_MAX; ++p) {
        g[LINK_PG_FUNC(p)] = LINK_PG_FN_NONE;
        g[LINK_PG_REG(p, LINK_PG_PIN)] = nio_gpio(p + 4u);
    }
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_FULL);
    g[LINK_PG_COUNT] = 0u;              /* a build with none */
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_FULL);
    untouched();
}

/* TEST needs a slot of its own and a servo's channel that no slot renders. */
TEST_CASE(no_free_slot_or_channel_is_refused)
{
    up(0u, 0u, 40u);
    rio_snap_t *s = &nio_rio.snap;
    for (unsigned i = 0u; i < LINK_OUT_SLOTS_ALL; ++i) {
        s->out[i * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        s->out[i * LINK_OS_STRIDE + LINK_OS_PIN] = 99u;
        /* Past the 32 channels: it takes none of them. */
        s->out[i * LINK_OS_STRIDE + LINK_OS_RANGE] = LINK_OS_RANGE_OF(40u, 1u);
    }
    CHECK_EQ(begin(3u, SNP_FOR_SLOT, 0u), SNP_FULL);
    /* The last slot free, and every channel a throttle's or rendered. */
    s->out[(LINK_OUT_SLOTS_ALL - 1u) * LINK_OS_STRIDE + LINK_OS_DRIVER] =
        LINK_DRIVER_NONE;
    CHECK_EQ(plan(3u, SNP_FOR_SLOT, NULL), SNP_OK);
    for (unsigned c = 1u; c < LINK_OUT_CHANNELS_ALL; ++c) {
        s->cfg[c * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    }
    CHECK_EQ(plan(3u, SNP_FOR_SLOT, NULL), SNP_OK);
    s->out[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0u, 1u);
    CHECK_EQ(begin(3u, SNP_FOR_SLOT, 0u), SNP_FULL);
    /* S3's own slot on a channel no page describes: not one servo's. */
    s->out[LINK_OS_PIN] = nio_gpio(3u);
    s->out[LINK_OS_RANGE] = LINK_OS_RANGE_OF(40u, 1u);
    CHECK_EQ(begin(3u, SNP_FOR_SLOT, 0u), SNP_OTHER_DRV);
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OTHER_DRV);
    untouched();
}

/* --------------------------------------------------- eight slots are taken */

/* S9 for TEST with nothing bound, on the first page of slots and of channels,
 * and with S1 to S8 there, on the second; its channel has another range.  Set
 * up, given back; and owed after a lost link, with a person's change to it or
 * without. */
TEST_CASE(a_slot_and_its_channel_go_back_on_both_pages)
{
    for (int i = 0; i < 6; ++i) {
        const int how = i % 3;
        const unsigned at = i < 3 ? 0u : 8u;
        up(0u, at != 0u ? 0x0FFu : 0u, 40u);
        nio.cfg[at * LINK_CC_STRIDE + LINK_CC_MIN_US] = 1200u;
        nio_read_all();
        remember();
        CHECK_EQ(begin(9u, SNP_FOR_SLOT, 0u), SNP_OK);
        CHECK(to_ready());
        bool cfg = false, out = false;
        for (unsigned b = 0u; b < pr.note.n; ++b) {
            const uint8_t page = pr.note.blk[b].page;
            cfg = cfg || page == (at != 0u ? LINK_PAGE_CHAN_CFG_HI
                                           : LINK_PAGE_CHAN_CFG);
            out = out || page == (at != 0u ? LINK_PAGE_OUTPUTS_HI
                                           : LINK_PAGE_OUTPUTS);
        }
        CHECK(cfg && out);
        CHECK_EQ(nio_owners(9u), 1u);
        CHECK_EQ(nio.cfg[at * LINK_CC_STRIDE + LINK_CC_MIN_US], 1000u);
        if (how == 0) {
            end(SNP_OK);
        } else {
            far.up = far.rail = false;
            far.n = 0u;
            end(SNP_LINK);
            run_for(200u);
            CHECK(snp_owed(&pr));
            if (how == 2) {             /* a person's rate */
                nio.slots[at * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 100u;
            }
            far.up = true;
            run_for(200u);
        }
        const unsigned jobs = far.jobs;
        CHECK(to_idle());
        if (how == 2) {
            CHECK_EQ(snp_take_say(&pr), SNP_SAY_CHANGED);
            CHECK_EQ(far.jobs, jobs);
            CHECK_EQ(nio_owners(9u), 1u);
            CHECK_EQ(far.flash_n, 0u);
            CHECK(off());
            continue;
        }
        all_back();
        CHECK_EQ(nio_owners(9u), 0u);
    }
}

/* The pin stood on a port without a function: the run gives it one, and the
 * port has none again after it. */
TEST_CASE(a_pin_on_a_port_without_a_function_goes_back_without_one)
{
    static const uint16_t none = LINK_PG_FN_NONE;
    up(3u, 0u, 40u);
    CHECK_EQ(nio_prog_put(LINK_PG_FUNC(0u), 1u, &none), 0);
    nio_read_all();
    remember();
    ready(SNP_FOR_PORT);
    CHECK_EQ(nio_rio.snap.prog[LINK_PG_FUNC(0u)], LINK_PG_FN_SERVO_PWM);
    CHECK_EQ(far.ports, 4u);
    end(SNP_OK);
    CHECK(to_idle());
    all_back();
    uint16_t is[LINK_PG_REGS];
    prog_port_read(&nio.prog, 0u, LINK_PG_REGS, is);
    CHECK_EQ(is[LINK_PG_FUNC(0u)], LINK_PG_FN_NONE);
}

/* ------------------------------------------- an answer that never comes */

/* The node stays ARMED for all the OFFs: after 3000ms it is left, with
 * nothing written; and it takes no other run until it reads off. */
TEST_CASE(a_node_that_never_reads_off_is_left_as_it_is)
{
    up(0u, 4u, 40u);
    far.armed = true;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    const uint32_t from = nio_now;
    while (pr.st == SNP_OFF && nio_now - from < 10000u) {
        run_for(FRAME);
    }
    CHECK_EQ(pr.why, SNP_NOT_OFF);
    CHECK(nio_now - from >= SNP_VIEW_MS);
    CHECK(nio_now - from <= SNP_VIEW_MS + 2u * FRAME);
    run_for(20000u);
    CHECK_EQ(pr.st, SNP_END);           /* off is read, never assumed */
    CHECK(!pr.proven);
    CHECK_EQ(begin(4u, SNP_FOR_PORT, 5000u), SNP_OWED);
    const unsigned asks = far.asks;
    end(SNP_STOPPED);                   /* once more: nothing */
    CHECK_EQ(far.asks, asks);
    CHECK_EQ(pr.why, SNP_NOT_OFF);
    far.armed = false;
    CHECK(to_idle());
    CHECK(pr.proven);
    CHECK_EQ(far.jobs, 0u);
    CHECK_EQ(far.keeps, 0u);
    CHECK_EQ(far.srcs + far.mvs + far.ons, 0u);
    all_back();
    CHECK_EQ(begin(4u, SNP_FOR_PORT, 5000u), SNP_OK);
}

/** @brief What gets no answer on the way there. */
typedef enum { A_SOURCE, A_WRITER, A_READ, A_PAGE, A_VOLT, A_RAIL,
               A_STREAM, A_PORT, A_COUNT } gap_t;

/* Each step of the way there without its answer: every output off, what was
 * written back as it stood. */
TEST_CASE(a_step_without_its_answer_ends_off_and_as_before)
{
    static const snp_why_t k_why[A_COUNT] = {
        SNP_NO_SOURCE, SNP_REFUSED, SNP_REFUSED, SNP_REFUSED, SNP_NO_VOLT,
        SNP_NO_RAIL, SNP_LINK, SNP_NO_PORT };
    for (int g = 0; g < (int)A_COUNT; ++g) {
        up(0u, 4u, 40u);
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
        switch ((gap_t)g) {
        case A_SOURCE:                  /* the sources read no more */
            to_step(SNP_SOURCE);
            far.no_pass = true;
            break;
        case A_WRITER: far.no_write = true; break;
        case A_READ:                    /* taken, and never read back */
            to_step(SNP_READ);
            far.no_read = true;
            break;
        case A_PAGE:                    /* taken, and it does not stand */
            far.answer = OUTPUTS_OK;
            break;
        case A_VOLT:
            to_step(SNP_VOLT);
            far.no_pw = true;
            break;
        case A_RAIL:                    /* 101mV below the set point */
            far.rail_is = 5000u - SNP_TOL_MV - 1u;
            break;
        case A_STREAM:
            to_step(SNP_READ);
            far.no_win = true;
            break;
        default: far.deaf_port = true; break;
        }
        const uint32_t from = nio_now;
        CHECK(!to_ready());
        CHECK_EQ(pr.why, k_why[g]);
        CHECK(nio_now - from <= SNP_READ_MS + 5000u);
        CHECK_EQ(far.ports, 0u);
        /* Of the ONs the rail's alone, and only at its step or past it. */
        CHECK_EQ(far.ons, g == (int)A_PORT || g == (int)A_RAIL ? 1u : 0u);
        far.no_pass = far.no_write = far.no_read = far.no_pw = false;
        far.deaf_port = far.no_win = false;
        far.answer = 0u;
        far.rail_is = 0u;
        run_for(1000u);
        CHECK(off());
        for (int i = 0; i < 300 && far.flash_n != 0u; ++i) {
            run_for(100u);
        }
        CHECK(to_idle());
        all_back();
        CHECK_EQ(far.set_mv, 7400u);
        CHECK_EQ(far.src[2], RCNODE_SSRC_BENCH);
    }
}

/* The way back without its answer: the outputs are off all the while, no
 * refusal is counted, and the port goes back once there is one. */
TEST_CASE(a_way_back_without_an_answer_waits_and_goes_on)
{
    for (int g = 0; g < 5; ++g) {
        up(0u, 4u, 40u);
        far.set_mv = 4800u;
        ready(SNP_FOR_PORT);
        switch (g) {
        case 0: far.no_read = true; break;      /* nothing to compare */
        case 1: far.no_write = true; break;     /* the writer is busy */
        case 2: far.answer = OUTPUTS_OK; break; /* it does not stand */
        default: break;
        }
        end(SNP_OK);
        if (g == 3) {
            to_step(SNP_B_VOLT);
            far.no_pw = true;                   /* no set point is read */
            far.n = 0u;
        } else if (g == 4) {                    /* somebody arms the node */
            to_step(SNP_B_READ);
            far.armed = true;
        }
        const unsigned jobs = far.jobs;
        run_for(30000u);
        CHECK(g != 4 || far.jobs == jobs);
        CHECK(off());
        CHECK(far.flash_n != 0u);
        CHECK(snp_owed(&pr));
        CHECK_EQ(pr.tries, 0u);
        CHECK_EQ(snp_take_say(&pr), SNP_SAY_NONE);
        CHECK_EQ(begin(4u, SNP_FOR_PORT, 5000u), SNP_OWED);
        far.no_read = far.no_write = far.no_pw = far.armed = false;
        far.answer = 0u;
        for (int i = 0; i < 300 && far.flash_n != 0u; ++i) {
            run_for(100u);
        }
        CHECK(to_idle());
        all_back();
        CHECK_EQ(far.set_mv, 4800u);
    }
}

/* The link is lost before the note is kept: nothing was changed, so nothing
 * is owed, and the next run goes. */
TEST_CASE(a_link_lost_before_the_first_change_owes_nothing)
{
    up(0u, 4u, 40u);
    far.armed = true;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    run_for(200u);
    CHECK_EQ(pr.st, SNP_OFF);
    far.up = false;
    far.n = 0u;
    run_for(100u);
    CHECK_EQ(pr.why, SNP_LINK);
    CHECK(!snp_working(&pr));
    CHECK(!snp_owed(&pr));
    CHECK(!pr.proven);
    CHECK_EQ(far.jobs + far.keeps, 0u);
    CHECK(as_before());
    far.up = true;
    far.armed = false;
    run_for(200u);
    ready(SNP_FOR_PORT);
}

/* The flash holds a note marked as given back and takes no new one: the next
 * run does not start, and the old one is still not given back again. */
TEST_CASE(a_flash_that_takes_no_note_after_a_marked_one_starts_no_run)
{
    up(0u, 4u, 40u);
    far.no_erase = true;
    ready(SNP_FOR_PORT);
    end(SNP_OK);
    CHECK(to_idle());
    CHECK_EQ(far.flash_n, 2u);          /* the mark alone */
    far.full = true;
    const unsigned jobs = far.jobs, ons = far.ons;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(!to_ready());
    CHECK_EQ(pr.why, SNP_NO_NOTE);
    CHECK(to_idle());
    run_for(20000u);
    CHECK_EQ(far.jobs, jobs);
    CHECK_EQ(far.ons, ons);
    CHECK_EQ(far.flash_n, 2u);
    far.full = far.no_erase = false;
    run_for(SNP_AGAIN_MS + 100u);
    all_back();
}

/* ----------------------------------------------------- nodes of their own */

/* A port without a switch of its own has the rail's voltage at once. */
TEST_CASE(a_port_without_a_switch_is_asked_for_no_on)
{
    up(0u, 4u, 40u);
    far.bare = 4u;
    ready(SNP_FOR_PORT);
    CHECK(far.rail);
    CHECK_EQ(far.ports, 0u);
    CHECK_EQ(far.ons, 1u);              /* the rail's */
    end(SNP_OK);
    CHECK(to_idle());
    all_back();
}

/* An IOmcu without PASS has no source: none is asked, there and back. */
TEST_CASE(an_iomcu_without_pass_is_asked_for_no_source)
{
    up(0u, 4u, 40u);
    far.no_pass = true;
    ready(SNP_FOR_PORT);
    CHECK_EQ(pr.note.src, SNP_SRC_NONE);
    end(SNP_OK);
    CHECK(to_idle());
    CHECK_EQ(far.srcs, 0u);
    CHECK_EQ(snp_take_say(&pr), SNP_SAY_NONE);
    all_back();
    CHECK_EQ(far.set_mv, 7400u);
}

/* A set point that read 0 before is none to go back to. */
TEST_CASE(a_set_point_that_was_not_read_is_left)
{
    up(0u, 4u, 40u);
    far.set_mv = 0u;
    ready(SNP_FOR_PORT);
    CHECK_EQ(far.mvs, 1u);
    end(SNP_OK);
    CHECK(to_idle());
    CHECK_EQ(far.mvs, 1u);
    CHECK_EQ(far.set_mv, 5000u);
    all_back();
}

/* ------------------------------------------------------ the note's own sense */

/** @brief The note of a run on S3 after a lost link, the panel restarted with
 *         @p o in its place. */
static void with_note(const snp_note_t *o)
{
    uint8_t b[SNP_NOTE_MAX];
    far.flash_n = snp_note_put(o, far.flash);
    memcpy(b, far.flash, sizeof(b));
    snp_init(&pr, &k_io, b, far.flash_n);
}

/* Its check sum is right and it names no port, no register or no node: it
 * does not read, so nothing is written, and a person has to see it. */
TEST_CASE(a_whole_note_without_a_sense_is_never_given_back)
{
    for (int i = 0; i < 5; ++i) {
        up(0u, 4u, 40u);
        lost_at_ready(3u, SNP_FOR_PORT);
        snp_note_t o = pr.note;
        CHECK(o.n > 1u);
        switch (i) {
        case 0: o.k = 0u; break;
        case 1: o.k = PORT_REF_NODE_PORTS + 1u; break;
        case 2: o.blk[1].n = 0u; break;
        case 3: o.blk[1].n = RIO_BIND_BLK_REGS + 1u; break;
        default: memset(o.addr, 'A', sizeof(o.addr)); break;
        }
        with_note(&o);
        CHECK(pr.bad);
        CHECK(!snp_owed(&pr));
        const unsigned jobs = far.jobs, asks = far.asks;
        far.up = true;
        run_for(20000u);
        CHECK_EQ(far.jobs, jobs);
        CHECK_EQ(far.asks, asks);
        CHECK(off());
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OWED);
        CHECK(far.flash_n != 0u);
        snp_leave(&pr);
        CHECK_EQ(far.flash_n, 0u);
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    }
    /* Two bytes are a note given back, or none that reads. */
    static const uint8_t k_two[3][2] = { { 0x5Eu, 0xDDu }, { 0x5Eu, 0x01u },
                                         { 0x01u, 0xDDu } };
    for (int i = 0; i < 3; ++i) {
        snp_init(&pr, &k_io, k_two[i], 2u);
        CHECK_EQ(pr.bad, i != 0);
        CHECK_EQ(pr.stale, i == 0);
        CHECK(!snp_owed(&pr));
    }
    CHECK(!snp_note_get(NULL, SNP_NOTE_MAX, &pr.note));
    CHECK(!snp_note_get(far.flash, SNP_NOTE_MAX, NULL));
}

/* A page this build does not give back is a change: nothing is written. */
TEST_CASE(a_note_of_another_page_is_left_and_said)
{
    up(0u, 0u, 40u);
    lost_at_ready(3u, SNP_FOR_PORT);
    snp_note_t o = pr.note;
    o.blk[0].page = LINK_PAGE_IDENTITY;
    with_note(&o);
    CHECK(snp_owed(&pr));
    const unsigned jobs = far.jobs, asks = far.asks;
    far.up = true;
    run_for(100u);
    CHECK(to_idle());
    CHECK_EQ(far.jobs, jobs);
    CHECK_EQ(far.asks, asks);
    CHECK_EQ(snp_take_say(&pr), SNP_SAY_CHANGED);
    CHECK_EQ(far.flash_n, 0u);
}

/* A run that changed no register is given back by its source and set point
 * alone; an end or a write's result nobody waits for changes nothing. */
TEST_CASE(a_result_nobody_waits_for_changes_nothing)
{
    up(0u, 0u, 40u);
    rio_bind_res_t res;
    memset(&res, 0, sizeof(res));
    res.result = OUTPUTS_REFUSED;
    const snp_t was = pr;
    snp_written(&pr, &res);
    end(SNP_LINK);
    CHECK_EQ(memcmp(&was, &pr, sizeof(was)), 0);
    untouched();
    /* The write is on its way as the run ends: its result starts no READ. */
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    for (int i = 0; i < 500 && !pr.posted; ++i) {
        run_for(FRAME);
    }
    CHECK(pr.posted);
    end(SNP_STOPPED);
    res.result = OUTPUTS_OK;
    res.end_ms = nio_now;
    const rio_bind_job_t job = far.job;
    rio_bind_run(&nio_rio, &job, 1000u, 2000u, nio_now, &res);
    far.job_due = false;
    snp_written(&pr, &res);
    CHECK_EQ(pr.st, SNP_END);
    CHECK_EQ(far.ons, 0u);
    CHECK(to_idle());
    all_back();
}

/* STOP on the node, or an error there, for one frame at any moment of the
 * set-up: it ends, and no ON is asked after it, though the panel's own STOP
 * did not latch. */
TEST_CASE(a_halt_on_the_node_ends_the_set_up_at_any_moment)
{
    unsigned cuts = 0u;
    for (uint32_t t = 0u; t < 60000u; t += FRAME) {
        up(0u, 4u, 80u);
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
        run_for(t);
        if (pr.st >= (uint8_t)SNP_READY) {
            break;
        }
        ++cuts;
        const unsigned ons = far.ons;
        far.halted = true;
        run_for(FRAME);
        far.halted = false;
        if (pr.st < (uint8_t)SNP_END && pr.st != (uint8_t)SNP_IDLE) {
            T_FAIL("%ums in: step %u goes on", (unsigned)t, pr.st);
        }
        run_for(3000u);
        CHECK(far.ons - ons <= 1u);     /* one was on its way */
        CHECK(to_idle());
        all_back();
    }
    CHECK(cuts > 10u);
}

int main(void)
{
    RUN(no_run_is_planned_from_pages_that_are_not_read);
    RUN(no_free_programming_port_is_refused);
    RUN(no_free_slot_or_channel_is_refused);
    RUN(a_slot_and_its_channel_go_back_on_both_pages);
    RUN(a_pin_on_a_port_without_a_function_goes_back_without_one);
    RUN(a_node_that_never_reads_off_is_left_as_it_is);
    RUN(a_step_without_its_answer_ends_off_and_as_before);
    RUN(a_way_back_without_an_answer_waits_and_goes_on);
    RUN(a_link_lost_before_the_first_change_owes_nothing);
    RUN(a_flash_that_takes_no_note_after_a_marked_one_starts_no_run);
    RUN(a_port_without_a_switch_is_asked_for_no_on);
    RUN(an_iomcu_without_pass_is_asked_for_no_source);
    RUN(a_set_point_that_was_not_read_is_left);
    RUN(a_whole_note_without_a_sense_is_never_given_back);
    RUN(a_note_of_another_page_is_left_and_said);
    RUN(a_result_nobody_waits_for_changes_nothing);
    RUN(a_halt_on_the_node_ends_the_set_up_at_any_moment);
    return test_summary("servo_node_prep_cut");
}
