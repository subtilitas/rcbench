/**
 * @file
 * @brief The panel's THROTTLE and BENCH subscription to the servo node
 *         (shared/ui/node_link/srv_thr.c) through its controller (srv_node.c)
 *         on the scripted node of srv_rig.h, and the panel's writes judged by
 *         the node's own throttle rules
 *         (firmware/node/main/servo_ble/node_srv_thr.c, node_srv_policy.c).
 *
 * The failures this is about: a THROTTLE that goes before the run drives
 * or more than 50ms apart while it does; a seq that does not wrap 255 to
 * 0; a stop or a run's end that leaves a non-zero throttle as the last
 * word, or sends its zero late; a zero that timed out and is not sent
 * again; a BENCH subscription asked once and never again after a refusal
 * or a new link, or one that never ends; a page whose age leaves out the
 * node's own; a page counted as a lost STREAM packet; and a radio gap in
 * which the node keeps the motor running past 150ms or ARMED past 300ms.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

#include "heartbeat.h"
#include "link_page_ids.h"
#include "link_pages_bench.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_sense.h"
#include "node_srv_bind.h"
#include "node_srv_policy.h"
#include "node_srv_poll.h"
#include "node_srv_thr.h"
#include "rcnode_sub.h"
#include "srv_thr.h"

/** @brief S3. */
#define S3 0x0004u

/** @brief The writer the rig's controller uses. */
static srv_thr_t s_thr;

/** @brief A node with the stream, linked, INFO read, the writer attached. */
static void up(rig_t *g)
{
    rig_init(g);
    g->old_node = false;
    g->stream_ms = 50u;
    srv_thr_init(&s_thr);
    srv_node_thr(&g->c, &s_thr);
    run(g, 300u);
}

/** @brief The index of the first write of @p op from @p from on; g->nw for
 *         none. */
static unsigned first_of(const rig_t *g, uint8_t op, unsigned from)
{
    for (unsigned i = from; i < g->nw; ++i) {
        if (g->w[i].op == op) {
            return i;
        }
    }
    return g->nw;
}

/** @brief The SUB writes of slot @p slot from @p from on. */
static unsigned subs(const rig_t *g, uint8_t slot, unsigned from)
{
    unsigned n = 0u;
    for (unsigned i = from; i < g->nw; ++i) {
        n += g->w[i].op == RCNODE_OP_SRV_SUB && g->w[i].sub_slot == slot;
    }
    return n;
}

/** @brief A run on @p mask whose 0 the node took and that asks @p thr. */
static void past_zero(srv_thr_t *t, uint16_t mask, uint16_t thr)
{
    srv_thr_set(t, true, mask, 0u);
    t->zero_ok = true;
    srv_thr_set(t, true, mask, 0u);
    srv_thr_set(t, true, mask, thr);
}

/** @brief One RCNODE_T_SRV_PAGE of slot 0 from the node. */
static void page(rig_t *g, uint8_t status, uint8_t why, uint16_t age,
                 uint16_t rpm)
{
    rcnode_page_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.slot = SRV_THR_SLOT;
    p.status = status;
    p.page = LINK_PAGE_BENCH;
    p.why = why;
    p.age_ms = age;
    if (status == RCNODE_SUB_DATA) {
        p.n = LINK_BN_COUNT;
        p.regs[LINK_BN_RPM] = rpm;
        p.regs[LINK_BN_FLAGS] = LINK_BN_RPM_OK;
    }
    uint8_t b[RCNODE_PAGE_MAX];
    const size_t n = rcnode_enc_page(&p, b, sizeof b);
    CHECK(n > 0u);
    notify_cut(g, b, n);
}

/* ------------------------------------------------------------ THROTTLE */

TEST_CASE(a_throttle_goes_at_once_then_every_50ms_and_never_without_a_run)
{
    static rig_t g;
    up(&g);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_THR, 0u), 0u);
    clear_writes(&g);
    const uint32_t t0 = g.now;
    past_zero(&s_thr, S3, 5000u);
    run(&g, 1u);
    unsigned i = first_of(&g, RCNODE_OP_SRV_THR, 0u);
    CHECK(i < g.nw);
    CHECK(g.w_ms[i] - t0 <= 1u);
    CHECK_EQ(g.w[i].thr, 5000u);
    CHECK_EQ(g.w[i].thr_mask, S3);
    run(&g, 1000u);
    /* 20 more a second, 50ms apart, and the KEEPALIVE between them. */
    unsigned n = 0u;
    uint32_t last = g.w_ms[i];
    for (unsigned k = i + 1u; k < g.nw; ++k) {
        if (g.w[k].op != RCNODE_OP_SRV_THR) {
            continue;
        }
        CHECK_EQ(g.w_ms[k] - last, 50u);
        last = g.w_ms[k];
        ++n;
    }
    CHECK_EQ(n, 20u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u) >= 19u);
    /* Over the limit reads the limit. */
    past_zero(&s_thr, S3, 10001u);
    CHECK_EQ(s_thr.thr, RCNODE_THR_MAX);
    /* No outputs, no run. */
    srv_thr_set(&s_thr, true, 0u, 5000u);
    CHECK(!s_thr.run);
}

TEST_CASE(seq_counts_one_a_write_and_wraps_255_to_0)
{
    static rig_t g;
    up(&g);
    past_zero(&s_thr, S3, 3000u);
    unsigned seen = 0u;
    bool wrapped = false;
    int prev = -1;
    /* 300 writes, read 50ms at a time: the rig keeps 128. */
    for (unsigned r = 0; r < 300u; ++r) {
        clear_writes(&g);
        run(&g, 50u);
        for (unsigned k = 0; k < g.nw; ++k) {
            if (g.w[k].op != RCNODE_OP_SRV_THR) {
                continue;
            }
            if (prev >= 0) {
                CHECK_EQ(g.w[k].thr_seq, (uint8_t)(prev + 1));
                wrapped = wrapped || (prev == 255 && g.w[k].thr_seq == 0u);
            } else {
                CHECK_EQ(g.w[k].thr_seq, 0u);
            }
            prev = g.w[k].thr_seq;
            ++seen;
        }
    }
    CHECK(seen >= 300u);
    CHECK(wrapped);
}

TEST_CASE(a_stop_sends_stop_then_a_throttle_of_0_at_once)
{
    static rig_t g;
    up(&g);
    past_zero(&s_thr, S3, 8000u);
    run(&g, 220u);
    clear_writes(&g);
    const uint32_t t0 = g.now;
    g.stopped = true;
    ++g.stop_seq;
    run(&g, 1u);
    const unsigned stop = first_of(&g, RCNODE_OP_SRV_STOP, 0u);
    const unsigned zero = first_of(&g, RCNODE_OP_SRV_THR, 0u);
    CHECK(stop < g.nw);
    CHECK(zero < g.nw);
    CHECK(stop < zero);
    CHECK_EQ(g.w[zero].thr, 0u);
    CHECK_EQ(g.w[zero].thr_mask, S3);
    CHECK(g.w_ms[zero] - t0 <= 1u);
    /* The run still asks for 8000: nothing but 0 goes while stopped. */
    run(&g, 500u);
    for (unsigned k = 0; k < g.nw; ++k) {
        if (g.w[k].op == RCNODE_OP_SRV_THR) {
            CHECK_EQ(g.w[k].thr, 0u);
        }
    }
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_THR, 0u), 1u);
}

TEST_CASE(the_run_s_end_sends_one_0_at_once_and_a_timed_out_0_goes_again)
{
    static rig_t g;
    up(&g);
    past_zero(&s_thr, S3, 4000u);
    run(&g, 210u);
    clear_writes(&g);
    const uint32_t t0 = g.now;
    srv_thr_set(&s_thr, false, 0u, 0u);
    run(&g, 1u);
    unsigned zero = first_of(&g, RCNODE_OP_SRV_THR, 0u);
    CHECK(zero < g.nw);
    CHECK_EQ(g.w[zero].thr, 0u);
    CHECK_EQ(g.w[zero].thr_mask, S3);
    CHECK(g.w_ms[zero] - t0 <= 1u);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_THR, 0u), 1u);
    /* Again, with the zero's write timing out: it goes once more. */
    past_zero(&s_thr, S3, 4000u);
    run(&g, 210u);
    clear_writes(&g);
    g.wr_delay = 0u;
    srv_thr_set(&s_thr, false, 0u, 0u);
    CHECK(s_thr.zero_due);
    rcnode_ctl_t w;
    CHECK(srv_thr_build(&s_thr, g.now, &w));
    srv_thr_sent(&s_thr, &w, g.now);
    srv_thr_written(&s_thr, false, 0xFFFFu, g.now);
    CHECK(s_thr.zero_due);
    /* A refusal is not owed again. */
    CHECK(srv_thr_build(&s_thr, g.now, &w));
    srv_thr_sent(&s_thr, &w, g.now);
    srv_thr_written(&s_thr, false, 0x113u, g.now);
    CHECK(!s_thr.zero_due);
    CHECK(!srv_thr_due(&s_thr, g.now + 1000u));
}

/* -------------------------------------------------------- the BENCH page */

TEST_CASE(the_bench_subscription_goes_once_and_its_pages_carry_their_age)
{
    static rig_t g;
    up(&g);
    clear_writes(&g);
    srv_thr_want(&s_thr, true);
    run(&g, 100u);
    CHECK_EQ(subs(&g, SRV_THR_SLOT, 0u), 1u);
    CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, 0u), 1u);
    const unsigned i = first_of(&g, RCNODE_OP_SRV_SUB, 0u);
    CHECK_EQ(g.w[i].sub_slot, SRV_THR_SLOT);
    CHECK_EQ(g.w[i].sub_page, LINK_PAGE_BENCH);
    CHECK_EQ(g.w[i].sub_off, 0u);
    CHECK_EQ(g.w[i].sub_count, LINK_BN_COUNT);
    CHECK_EQ(g.w[i].sub_period, 1u);
    CHECK_EQ(s_thr.sub, SRV_SUB_ON);
    CHECK(!srv_thr_bench(&s_thr, g.now, NULL, NULL));
    const uint32_t lost = g.c.lost;
    page(&g, RCNODE_SUB_DATA, 0u, 30u, 12345u);
    uint16_t regs[LINK_BN_COUNT];
    uint32_t age = 0u;
    CHECK(srv_thr_bench(&s_thr, g.now, regs, &age));
    CHECK_EQ(regs[LINK_BN_RPM], 12345u);
    CHECK_EQ(age, 30u);
    run(&g, 120u);
    CHECK(srv_thr_bench(&s_thr, g.now, regs, &age));
    CHECK_EQ(age, 150u);
    /* The page shares the node's STREAM seq: nothing counted lost. */
    CHECK_EQ(g.c.lost, lost);
    /* No longer wanted: one end, period 0. */
    clear_writes(&g);
    srv_thr_want(&s_thr, false);
    run(&g, 500u);
    CHECK_EQ(subs(&g, SRV_THR_SLOT, 0u), 1u);
    CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, 0u), 1u);
    CHECK_EQ(g.w[first_of(&g, RCNODE_OP_SRV_SUB, 0u)].sub_period, 0u);
    page(&g, RCNODE_SUB_ENDED, 0u, 0u, 0u);
    CHECK(!srv_thr_bench(&s_thr, g.now, NULL, NULL));
}

/** @brief One RCNODE_T_SRV_PAGE of the SENSE slot: FLAGS @p flags. */
static void sense_page(rig_t *g, uint8_t status, uint16_t age, uint16_t flags)
{
    rcnode_page_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.slot = SRV_THR_SENSE_SLOT;
    p.status = status;
    p.page = LINK_PAGE_SENSE;
    p.off = LINK_SN_FLAGS;
    p.age_ms = age;
    if (status == RCNODE_SUB_DATA) {
        p.n = 1u;
        p.regs[0] = flags;
    }
    uint8_t b[RCNODE_PAGE_MAX];
    const size_t n = rcnode_enc_page(&p, b, sizeof b);
    CHECK(n > 0u);
    notify_cut(g, b, n);
}

/*
 * The SENSE slot beside the BENCH one: SENSE register FLAGS, one register,
 * every 50ms, after the BENCH SUB.  Its packet gives the INA228's clip
 * bit with its age; a refusal is asked again at 250ms, an end forgets
 * it, a new link too.
 */
TEST_CASE(the_sense_flags_slot_carries_the_ina228_clip_bit)
{
    static rig_t g;
    up(&g);
    clear_writes(&g);
    srv_thr_want(&s_thr, true);
    run(&g, 100u);
    const unsigned b = first_of(&g, RCNODE_OP_SRV_SUB, 0u);
    CHECK(b < g.nw);
    CHECK_EQ(g.w[b].sub_slot, SRV_THR_SLOT);
    const unsigned k = first_of(&g, RCNODE_OP_SRV_SUB, b + 1u);
    CHECK(k < g.nw);
    CHECK_EQ(g.w[k].sub_slot, SRV_THR_SENSE_SLOT);
    CHECK_EQ(g.w[k].sub_page, LINK_PAGE_SENSE);
    CHECK_EQ(g.w[k].sub_off, LINK_SN_FLAGS);
    CHECK_EQ(g.w[k].sub_count, 1u);
    CHECK_EQ(g.w[k].sub_period, SRV_THR_PERIOD);
    CHECK_EQ(s_thr.sense, SRV_SUB_ON);
    bool clipped = true;
    uint32_t age = 0u;
    CHECK(!srv_thr_clip(&s_thr, g.now, &clipped, &age));
    CHECK(!srv_thr_clip(NULL, g.now, NULL, NULL));
    sense_page(&g, RCNODE_SUB_DATA, 20u, LINK_SN_I228_CLIPPED);
    CHECK(srv_thr_clip(&s_thr, g.now, &clipped, &age));
    CHECK(clipped);
    CHECK_EQ(age, 20u);
    run(&g, 30u);
    sense_page(&g, RCNODE_SUB_DATA, 0u, 0u);
    CHECK(srv_thr_clip(&s_thr, g.now, &clipped, NULL));
    CHECK(!clipped);
    /* The BENCH page leaves the clip bit alone, and the reverse. */
    page(&g, RCNODE_SUB_DATA, 0u, 0u, 100u);
    CHECK(srv_thr_clip(&s_thr, g.now, NULL, NULL));
    CHECK(srv_thr_bench(&s_thr, g.now, NULL, NULL));
    /* Refused: forgotten, asked again at 250ms, not at 249ms. */
    clear_writes(&g);
    sense_page(&g, RCNODE_SUB_REFUSED, 0u, 0u);
    CHECK(!srv_thr_clip(&s_thr, g.now, NULL, NULL));
    CHECK_EQ(s_thr.sense, SRV_SUB_REFUSED);
    run(&g, SRV_THR_SUB_RETRY_MS - 1u);
    CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, 0u), 0u);
    run(&g, 1u);
    CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, 0u), 1u);
    CHECK_EQ(subs(&g, SRV_THR_SLOT, 0u), 0u);
    /* A NACK ends the slot; an ENDED of a running slot owes it again. */
    sense_page(&g, RCNODE_SUB_NACK, 0u, 0u);
    CHECK_EQ(s_thr.sense, SRV_SUB_NACK);
    s_thr.sense = (uint8_t)SRV_SUB_ON;
    sense_page(&g, RCNODE_SUB_ENDED, 0u, 0u);
    CHECK_EQ(s_thr.sense, SRV_SUB_OWED);
    run(&g, 100u);
    sense_page(&g, RCNODE_SUB_DATA, 0u, LINK_SN_I228_CLIPPED);
    /* A new link forgets it and owes it again. */
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    feed(&g, &e);
    CHECK(!srv_thr_clip(&s_thr, g.now, NULL, NULL));
    CHECK_EQ(s_thr.sense, SRV_SUB_OWED);
    /* No longer wanted: both slots end, period 0. */
    srv_thr_t t;
    srv_thr_init(&t);
    srv_thr_want(&t, true);
    t.sub = (uint8_t)SRV_SUB_ON;
    t.sense = (uint8_t)SRV_SUB_ON;
    srv_thr_want(&t, false);
    CHECK_EQ(t.sub, SRV_SUB_END);
    CHECK_EQ(t.sense, SRV_SUB_END);
    rcnode_ctl_t w;
    CHECK(srv_thr_build(&t, 0u, &w));
    CHECK_EQ(w.sub_slot, SRV_THR_SLOT);
    CHECK_EQ(w.sub_period, 0u);
    srv_thr_sent(&t, &w, 0u);
    srv_thr_written(&t, true, 0u, 1u);
    CHECK(srv_thr_build(&t, 1u, &w));
    CHECK_EQ(w.sub_slot, SRV_THR_SENSE_SLOT);
    CHECK_EQ(w.sub_period, 0u);
    srv_thr_sent(&t, &w, 1u);
    CHECK_EQ(t.sense, SRV_SUB_OFF);
}

TEST_CASE(a_refused_subscription_is_asked_again_at_250ms_and_a_nack_ends_it)
{
    static rig_t g;
    up(&g);
    srv_thr_want(&s_thr, true);
    run(&g, 100u);
    clear_writes(&g);
    page(&g, RCNODE_SUB_REFUSED, RCNODE_SOY_NO_PANEL, 0u, 0u);
    CHECK_EQ(s_thr.sub, SRV_SUB_REFUSED);
    CHECK_EQ(s_thr.why, RCNODE_SOY_NO_PANEL);
    const uint32_t t0 = g.now;
    run(&g, SRV_THR_SUB_RETRY_MS - 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SUB, 0u), 0u);
    run(&g, 1u);
    CHECK_EQ(subs(&g, SRV_THR_SLOT, 0u), 1u);
    CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, 0u), 0u);   /* not refused */
    CHECK_EQ(g.w_ms[first_of(&g, RCNODE_OP_SRV_SUB, 0u)] - t0,
             SRV_THR_SUB_RETRY_MS);
    /* The IOmcu refuses the read: ended until wanted again. */
    clear_writes(&g);
    page(&g, RCNODE_SUB_NACK, 2u, 0u, 0u);
    CHECK_EQ(s_thr.sub, SRV_SUB_NACK);
    run(&g, 2000u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SUB, 0u), 0u);
    srv_thr_want(&s_thr, false);
    srv_thr_want(&s_thr, true);
    run(&g, 100u);
    CHECK_EQ(subs(&g, SRV_THR_SLOT, 0u), 1u);
    CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, 0u), 1u);
}

TEST_CASE(a_new_link_owes_the_subscription_again_and_forgets_its_page)
{
    static rig_t g;
    up(&g);
    srv_thr_want(&s_thr, true);
    past_zero(&s_thr, S3, 2000u);
    run(&g, 100u);
    page(&g, RCNODE_SUB_DATA, 0u, 0u, 900u);
    CHECK(srv_thr_bench(&s_thr, g.now, NULL, NULL));
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    feed(&g, &e);
    CHECK(!srv_thr_bench(&s_thr, g.now, NULL, NULL));
    CHECK_EQ(s_thr.sub, SRV_SUB_OWED);
    CHECK(!s_thr.any);
    clear_writes(&g);
    run(&g, 3000u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_SUB, 0u) >= 1u);
    /* The new link's first THROTTLE starts its seq at 0 again. */
    const unsigned i = first_of(&g, RCNODE_OP_SRV_THR, 0u);
    CHECK(i < g.nw);
    CHECK_EQ(g.w[i].thr_seq, 0u);
}

/*
 * A link whose writes take 50ms: the run's THROTTLE is due at every turn,
 * and the SUB still goes, once, after a THROTTLE; a THROTTLE of 0 owed
 * never waits for it.
 */
TEST_CASE(a_due_subscription_gets_a_turn_while_the_throttle_streams)
{
    static rig_t g;
    up(&g);
    past_zero(&s_thr, S3, 5000u);
    run(&g, 100u);
    clear_writes(&g);
    g.wr_delay = 50u;
    run(&g, 100u);
    const unsigned from = g.nw;
    srv_thr_want(&s_thr, true);
    run(&g, 400u);
    const unsigned sub = first_of(&g, RCNODE_OP_SRV_SUB, from);
    CHECK(sub < g.nw);
    CHECK(sub > 0u);
    /* The writer's last write before it, the KEEPALIVEs aside: a
     * THROTTLE. */
    unsigned before = sub;
    while (before > 0u && g.w[before - 1u].op == RCNODE_OP_SRV_KAT) {
        --before;
    }
    CHECK(before > 0u);
    CHECK_EQ(g.w[before > 0u ? before - 1u : 0u].op, RCNODE_OP_SRV_THR);
    CHECK_EQ(subs(&g, SRV_THR_SLOT, 0u), 1u);
    CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, 0u), 1u);
    /* The THROTTLE went on after it. */
    CHECK(first_of(&g, RCNODE_OP_SRV_THR, sub) < g.nw);
    g.wr_delay = 0u;
    /* The turn order, write by write: after a THROTTLE a due SUB, after
     * the SUB the THROTTLE; a zero owed before either. */
    srv_thr_t t;
    srv_thr_init(&t);
    past_zero(&t, S3, 5000u);
    rcnode_ctl_t w;
    CHECK(srv_thr_build(&t, 1000u, &w));
    CHECK_EQ(w.op, RCNODE_OP_SRV_THR);
    srv_thr_sent(&t, &w, 1000u);
    srv_thr_written(&t, true, 0u, 1050u);
    srv_thr_want(&t, true);
    CHECK(srv_thr_build(&t, 1050u, &w));
    CHECK_EQ(w.op, RCNODE_OP_SRV_SUB);
    srv_thr_sent(&t, &w, 1050u);
    srv_thr_written(&t, false, 0xFFFFu, 1100u);   /* timed out: owed */
    CHECK(srv_thr_build(&t, 1100u, &w));
    CHECK_EQ(w.op, RCNODE_OP_SRV_THR);
    srv_thr_sent(&t, &w, 1100u);
    srv_thr_written(&t, true, 0u, 1150u);
    srv_thr_panel(&t, true);                      /* a stop: 0 owed */
    CHECK(srv_thr_build(&t, 1150u, &w));
    CHECK_EQ(w.op, RCNODE_OP_SRV_THR);
    CHECK_EQ(w.thr, 0u);
}

/** @brief The longest gap between two writes of @p op from @p from on. */
static uint32_t max_gap(const rig_t *g, uint8_t op, unsigned from)
{
    uint32_t most = 0u;
    bool have = false;
    uint32_t last = 0u;
    for (unsigned k = from; k < g->nw; ++k) {
        if (g->w[k].op != op) {
            continue;
        }
        if (have && g->w_ms[k] - last > most) {
            most = g->w_ms[k] - last;
        }
        have = true;
        last = g->w_ms[k];
    }
    return most;
}

/** @brief The longest gap between two KEEPALIVEs (KA or KAT) from @p from. */
static uint32_t max_ka_gap(const rig_t *g, unsigned from)
{
    uint32_t most = 0u;
    bool have = false;
    uint32_t last = 0u;
    for (unsigned k = from; k < g->nw; ++k) {
        if (g->w[k].op != RCNODE_OP_SRV_KAT && g->w[k].op != RCNODE_OP_SRV_KA) {
            continue;
        }
        if (have && g->w_ms[k] - last > most) {
            most = g->w_ms[k] - last;
        }
        have = true;
        last = g->w_ms[k];
    }
    return most;
}

/*
 * Writes that take 7, 8, 15, 30 and 60ms each, and the SUB coming due at
 * every ms of a write's time while the run streams with the KEEPALIVE
 * due too: at most one other write stands between two THROTTLEs.  The
 * gap stays within the larger of 50ms plus one write and two writes
 * (120ms at 60ms, under the node's 150ms), the KEEPALIVE under the
 * node's 300ms, and the SUB goes.  The sequence THROTTLE 1521, KAT 1581,
 * SUB 1641, THROTTLE 1701 (a 180ms gap) does not occur.
 */
TEST_CASE(one_write_at_most_between_two_throttles_at_every_write_time)
{
    static const uint32_t k_wr[] = { 7u, 8u, 15u, 30u, 60u };
    for (unsigned i = 0; i < sizeof k_wr / sizeof k_wr[0]; ++i) {
        const uint32_t wr = k_wr[i];
        const uint32_t bound = SRV_THR_MS + wr > 2u * wr ? SRV_THR_MS + wr
                                                         : 2u * wr;
        for (uint32_t at = 0u; at < wr; ++at) {
            static rig_t g;
            up(&g);
            past_zero(&s_thr, S3, 5000u);
            g.wr_delay = wr;
            run(&g, 300u + at);
            const unsigned from = g.nw;
            srv_thr_want(&s_thr, true);
            run(&g, 1000u);
            CHECK(max_gap(&g, RCNODE_OP_SRV_THR, from) <= bound);
            CHECK(max_gap(&g, RCNODE_OP_SRV_THR, from) < RCNODE_THR_AGE_MS);
            CHECK(max_ka_gap(&g, from) < NODE_SRV_KA_MS);
            CHECK_EQ(subs(&g, SRV_THR_SLOT, from), 1u);
            CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, from), 1u);
            /* Between two THROTTLEs one other write at most. */
            unsigned others = 0u;
            bool seen = false;
            for (unsigned k = from; k < g.nw; ++k) {
                if (g.w[k].op == RCNODE_OP_SRV_THR) {
                    if (seen) {
                        CHECK(others <= 1u);
                    }
                    seen = true;
                    others = 0u;
                } else if (wr >= SRV_THR_MS) {
                    ++others;
                }
            }
        }
    }
    /* The writer's rule alone: a THROTTLE due after another write goes
     * first; right after a THROTTLE it does not claim the turn. */
    srv_thr_t t;
    srv_thr_init(&t);
    CHECK(!srv_thr_first(NULL, 0u));
    srv_thr_other(NULL);
    past_zero(&t, S3, 5000u);
    rcnode_ctl_t w;
    CHECK(srv_thr_build(&t, 1000u, &w));
    srv_thr_sent(&t, &w, 1000u);
    srv_thr_written(&t, true, 0u, 1060u);
    CHECK(!srv_thr_first(&t, 1060u));
    srv_thr_other(&t);
    CHECK(!srv_thr_first(&t, 1049u));
    CHECK(srv_thr_first(&t, 1050u));
    srv_thr_want(&t, true);
    CHECK(srv_thr_build(&t, 1120u, &w));
    CHECK_EQ(w.op, RCNODE_OP_SRV_THR);   /* not the SUB: a write went */
}

/* ---------------------------------------------- the node's own judgement */

/** @brief Board 4 with a DShot throttle on S3, every row read. */
static void node_view(node_srv_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = NODE_SRV_IOMCU_BOARD_RSN9;
    v->identity[LINK_ID_PROTOCOL_MINOR] = 47u;
    v->read_rows = 0xFFFFFFFFu;
    uint16_t *o = &v->outputs[0];
    o[LINK_OS_DRIVER] = LINK_DRIVER_DSHOT;
    o[LINK_OS_PIN] = nsb_pin(v->board, 2u);
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0u, 1u);
    o[LINK_OS_RATE_HZ] = 600u;
}

/** @brief The node's policy linked, accepted and ARMED for the throttle at
 *         @p t0; returns when. */
static uint32_t node_armed(node_srv_pol_t *p, uint32_t t0)
{
    node_srv_out_t o;
    node_srv_pol_init(p, t0);
    node_srv_pol_answer(p, t0);
    CHECK(node_srv_pol_identity(p, 4u, 47u, 4u));
    node_srv_pol_step(p, t0, &o);
    node_srv_pol_off_done(p, o.off_gen);
    node_srv_pol_ble(p, t0, true);
    node_srv_pol_accept(p);
    node_srv_pol_keepalive(p, t0, false);
    CHECK_EQ(node_srv_pol_arm(p, t0, LINK_ARM_THROTTLE), NODE_SRV_ARM_OK);
    const uint32_t t = t0 + HEARTBEAT_SETTLE_MS;
    node_srv_pol_answer(p, t);
    node_srv_pol_keepalive(p, t, false);
    node_srv_pol_status(p, t, 0u);
    node_srv_pol_step(p, t, &o);
    node_srv_pol_ctl_sent(p, LINK_ARM_THROTTLE, 0u);
    node_srv_pol_ctl_done(p, LINK_ARM_THROTTLE, 0u);
    node_srv_pol_arm_done(p, t, true);
    node_srv_pol_step(p, t, &o);
    CHECK_EQ(p->arm, NODE_SRV_ARMED);
    return t;
}

/**
 * @brief The panel drives 6000 on S3 for 500ms; its writes reach the
 *        node's judgement at their times; then the radio goes quiet.  The
 *        node writes the throttle until 149ms after the last THROTTLE and
 *        0 from 150ms; it stays ARMED until 299ms after the last
 *        KEEPALIVE and is SAFE at 300ms.
 */
TEST_CASE(a_radio_gap_stops_the_motor_at_150ms_and_the_node_at_300ms)
{
    static rig_t g;
    up(&g);
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    node_view(&v);
    nthr_init(&t);
    clear_writes(&g);
    const uint32_t a = node_armed(&p, g.now);
    g.now = a;
    node_srv_pol_throttle(&p, a, 0u);   /* the run's 0 */
    past_zero(&s_thr, S3, 6000u);
    run(&g, 500u);
    uint32_t last_thr = 0u;
    uint32_t last_ka = 0u;
    for (unsigned k = 0; k < g.nw; ++k) {
        node_srv_pol_answer(&p, g.w_ms[k]);
        if (g.w[k].op == RCNODE_OP_SRV_THR) {
            node_srv_pol_thr_age(&p, g.w_ms[k]);
            const nthr_verdict_t r = nthr_judge(&t, &p, &v, &g.w[k], true);
            CHECK(r.take);
            node_srv_pol_throttle(&p, g.w_ms[k], g.w[k].thr);
            last_thr = g.w_ms[k];
        } else if (g.w[k].op == RCNODE_OP_SRV_KAT) {
            node_srv_pol_keepalive(&p, g.w_ms[k], false);
            last_ka = g.w_ms[k];
        }
        node_srv_out_t o;
        node_srv_pol_step(&p, g.w_ms[k], &o);
        if (g.w[k].op == RCNODE_OP_SRV_THR) {
            CHECK_EQ(o.throttle, 6000u);
        }
    }
    CHECK(last_thr != 0u);
    CHECK(last_ka != 0u);
    node_srv_out_t o;
    node_srv_pol_answer(&p, last_thr + 149u);
    node_srv_pol_step(&p, last_thr + 149u, &o);
    CHECK_EQ(o.throttle, 6000u);
    node_srv_pol_answer(&p, last_thr + 150u);
    node_srv_pol_step(&p, last_thr + 150u, &o);
    CHECK_EQ(o.throttle, 0u);
    CHECK(p.thr_aged);
    node_srv_pol_answer(&p, last_ka + 299u);
    node_srv_pol_step(&p, last_ka + 299u, &o);
    CHECK_EQ(o.arm, LINK_ARM_THROTTLE);
    node_srv_pol_answer(&p, last_ka + 300u);
    node_srv_pol_step(&p, last_ka + 300u, &o);
    CHECK_EQ(o.arm, 0u);
    CHECK_EQ(p.panel, NODE_SRV_PANEL_LOST);
}

/* ------------------------------------------------------------- the bond */

/*
 * A link without its bond carries no THROTTLE and no BENCH subscription,
 * whatever the run asks; the KEEPALIVE and STOP still go.  The bond's
 * arrival lets the THROTTLE go at once, its seq from 0, and the SUB.
 */
TEST_CASE(an_unbonded_link_carries_no_throttle_and_the_bond_lets_it_go)
{
    static rig_t g;
    rig_init(&g);
    g.unbonded = true;
    g.old_node = false;
    g.stream_ms = 50u;
    srv_thr_init(&s_thr);
    srv_node_thr(&g.c, &s_thr);
    run(&g, 300u);
    srv_thr_want(&s_thr, true);
    past_zero(&s_thr, S3, 5000u);
    clear_writes(&g);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_THR, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SUB, 0u), 0u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u)
          + writes_of(&g, RCNODE_OP_SRV_KA, 0u) >= 9u);
    /* The bond arrives: the THROTTLE within 1ms, seq 0; the SUB after. */
    clear_writes(&g);
    const uint32_t t0 = g.now;
    g.unbonded = false;
    run(&g, 1u);
    const unsigned i = first_of(&g, RCNODE_OP_SRV_THR, 0u);
    CHECK(i < g.nw);
    CHECK(g.w_ms[i] - t0 <= 1u);
    CHECK_EQ(g.w[i].thr_seq, 0u);
    /* Nothing was delivered before: 0 first, and 5000 waits for a 0. */
    CHECK_EQ(g.w[i].thr, 0u);
    CHECK(srv_thr_waits(&s_thr));
    run(&g, 100u);
    CHECK_EQ(subs(&g, SRV_THR_SLOT, 0u), 1u);
    CHECK_EQ(subs(&g, SRV_THR_SENSE_SLOT, 0u), 1u);
    /* The bond ends again: none of either from that step on, the STOP
     * of the panel's error goes within 1ms. */
    clear_writes(&g);
    const uint32_t t1 = g.now;
    g.unbonded = true;
    g.stopped = true;
    ++g.stop_seq;
    run(&g, 1u);
    const unsigned stop = first_of(&g, RCNODE_OP_SRV_STOP, 0u);
    CHECK(stop < g.nw);
    CHECK(g.w_ms[stop] - t1 <= 1u);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_THR, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SUB, 0u), 0u);
    CHECK_EQ(s_thr.sub, SRV_SUB_OWED);
    CHECK(!s_thr.any);
}

/*
 * The bond ends while the panel drives 6000 on S3 for the node: no
 * THROTTLE goes from that step on.  The node's own rule makes the last
 * one's 6000 the motor's until 149ms after it and 0 from 150ms, inside
 * the KEEPALIVE's 300ms; the panel's error STOP that follows within 1ms
 * makes the node SAFE with the throttle 0 at once.
 */
TEST_CASE(the_bond_s_end_mid_run_stops_the_motor_within_150ms)
{
    static rig_t g;
    up(&g);
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    node_view(&v);
    nthr_init(&t);
    clear_writes(&g);
    const uint32_t a = node_armed(&p, g.now);
    g.now = a;
    node_srv_pol_throttle(&p, a, 0u);   /* the run's 0 */
    past_zero(&s_thr, S3, 6000u);
    run(&g, 500u);
    const uint32_t lost = g.now;
    g.unbonded = true;
    run(&g, 1u);
    g.stopped = true;   /* the panel's error, on the next pass */
    ++g.stop_seq;
    run(&g, 300u);
    uint32_t last_thr = 0u;
    uint32_t stop_at = 0u;
    bool stopped = false;
    for (unsigned k = 0; k < g.nw; ++k) {
        node_srv_pol_answer(&p, g.w_ms[k]);
        if (g.w[k].op == RCNODE_OP_SRV_THR) {
            CHECK((int32_t)(g.w_ms[k] - lost) < 0);
            node_srv_pol_thr_age(&p, g.w_ms[k]);
            const nthr_verdict_t r = nthr_judge(&t, &p, &v, &g.w[k], true);
            CHECK(r.take);
            node_srv_pol_throttle(&p, g.w_ms[k], g.w[k].thr);
            last_thr = g.w_ms[k];
            node_srv_out_t o;
            node_srv_pol_step(&p, g.w_ms[k], &o);
            CHECK_EQ(o.throttle, 6000u);   /* the bonded run drives */
        } else if (g.w[k].op == RCNODE_OP_SRV_STOP && !stopped) {
            stopped = true;
            stop_at = g.w_ms[k];
        } else if ((g.w[k].op == RCNODE_OP_SRV_KAT
                    || g.w[k].op == RCNODE_OP_SRV_KA) && !stopped) {
            node_srv_pol_keepalive(&p, g.w_ms[k], false);
        }
    }
    CHECK(last_thr != 0u);
    CHECK(stopped);
    CHECK(stop_at - (lost + 1u) <= 1u);
    CHECK(last_thr + RCNODE_THR_AGE_MS - lost <= RCNODE_THR_AGE_MS);
    CHECK(RCNODE_THR_AGE_MS < NODE_SRV_KA_MS);
    /* The node without the STOP: its throttle rule alone. */
    node_srv_pol_t q = p;
    node_srv_out_t o;
    node_srv_pol_answer(&q, last_thr + 149u);
    node_srv_pol_step(&q, last_thr + 149u, &o);
    CHECK_EQ(o.throttle, 6000u);
    node_srv_pol_answer(&q, last_thr + 150u);
    node_srv_pol_step(&q, last_thr + 150u, &o);
    CHECK_EQ(o.throttle, 0u);
    /* With the STOP: SAFE and 0 at once. */
    node_srv_pol_answer(&p, stop_at);
    node_srv_pol_stop(&p, stop_at);
    node_srv_pol_step(&p, stop_at, &o);
    CHECK_EQ(o.throttle, 0u);
    CHECK_EQ(o.arm, 0u);
}

/** @brief The THROTTLE values written from @p from on: the highest. */
static uint16_t highest(const rig_t *g, unsigned from)
{
    uint16_t v = 0u;
    for (unsigned k = from; k < g->nw; ++k) {
        if (g->w[k].op == RCNODE_OP_SRV_THR && g->w[k].thr > v) {
            v = g->w[k].thr;
        }
    }
    return v;
}

/*
 * The slider stands at 6000 before the first THROTTLE of the run reached
 * the node: 0 goes, and 6000 counts only after the run asked 0 once.
 */
TEST_CASE(a_run_starts_at_0_and_the_slider_counts_after_it_was_at_0)
{
    static rig_t g;
    up(&g);
    clear_writes(&g);
    srv_thr_set(&s_thr, true, S3, 6000u);
    run(&g, 500u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_THR, 0u) >= 9u);
    CHECK_EQ(highest(&g, 0u), 0u);
    CHECK(srv_thr_waits(&s_thr));
    srv_thr_set(&s_thr, true, S3, 0u);
    CHECK(!srv_thr_waits(&s_thr));
    run(&g, 60u);
    srv_thr_set(&s_thr, true, S3, 6000u);
    run(&g, 60u);
    CHECK_EQ(highest(&g, 0u), 6000u);
    /* The next run starts at 0 again. */
    srv_thr_set(&s_thr, false, 0u, 0u);
    run(&g, 60u);
    clear_writes(&g);
    srv_thr_set(&s_thr, true, S3, 6000u);
    run(&g, 300u);
    CHECK_EQ(highest(&g, 0u), 0u);
}

/* ESC STICK's entry position is a wanted first value: after the node took
 * the 0, once a run. */
TEST_CASE(esc_stick_s_entry_value_counts_after_the_node_took_the_0)
{
    static rig_t g;
    up(&g);
    clear_writes(&g);
    srv_thr_entry(&s_thr, true);
    srv_thr_set(&s_thr, true, S3, 10000u);
    CHECK(!srv_thr_waits(&s_thr));
    run(&g, 120u);
    const unsigned i = first_of(&g, RCNODE_OP_SRV_THR, 0u);
    CHECK(i < g.nw);
    CHECK_EQ(g.w[i].thr, 0u);
    CHECK_EQ(highest(&g, 0u), 10000u);
    /* Not a second time in the run. */
    srv_thr_link(&s_thr, true);
    clear_writes(&g);
    run(&g, 300u);
    CHECK_EQ(highest(&g, 0u), 0u);
    CHECK(srv_thr_waits(&s_thr));
    srv_thr_entry(NULL, true);
    CHECK(!srv_thr_waits(NULL));
}

/* No THROTTLE reached the node for 150ms: it holds 0, and so does the
 * writer until the run asks 0; at 149ms the value goes on. */
TEST_CASE(a_gap_of_150ms_without_a_throttle_starts_at_0_again)
{
    for (uint32_t gap = 149u; gap <= 150u; ++gap) {
        srv_thr_t t;
        rcnode_ctl_t w;
        uint32_t now = 0xFFFFFFC0u;
        srv_thr_init(&t);
        srv_thr_set(&t, true, S3, 0u);
        CHECK(srv_thr_build(&t, now, &w));
        srv_thr_sent(&t, &w, now);
        srv_thr_written(&t, true, 0u, now);
        srv_thr_set(&t, true, S3, 5000u);
        now += gap;
        CHECK(srv_thr_build(&t, now, &w));
        CHECK_EQ(w.thr, gap < 150u ? 5000u : 0u);
        srv_thr_sent(&t, &w, now);
        srv_thr_written(&t, true, 0u, now);
        now += SRV_THR_MS;
        CHECK(srv_thr_build(&t, now, &w));
        CHECK_EQ(w.thr, gap < 150u ? 5000u : 0u);
        CHECK_EQ(srv_thr_waits(&t), gap >= 150u);
    }
}

TEST_CASE(a_refused_throttle_of_a_run_is_counted_once)
{
    srv_thr_t t;
    srv_thr_init(&t);
    srv_thr_op(&t, 4u, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED,
               RCNODE_SOY_NOT_THROTTLE);
    CHECK_EQ(t.refusals, 0u);              /* from before the first look */
    srv_thr_op(&t, 5u, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED,
               RCNODE_SOY_NOT_THROTTLE);
    CHECK_EQ(t.refusals, 0u);              /* no run */
    srv_thr_set(&t, true, S3, 0u);
    srv_thr_op(&t, 5u, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED,
               RCNODE_SOY_NOT_THROTTLE);
    CHECK_EQ(t.refusals, 0u);              /* the same one */
    srv_thr_op(&t, 6u, RCNODE_OP_SRV_THR, RCNODE_SOR_TAKEN, 0u);
    srv_thr_op(&t, 7u, RCNODE_OP_SRV_SETMV, RCNODE_SOR_REFUSED,
               RCNODE_SOY_NOT_THROTTLE);
    CHECK_EQ(t.refusals, 0u);
    srv_thr_op(&t, 8u, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED,
               RCNODE_SOY_NOT_THROTTLE);
    CHECK_EQ(t.refusals, 1u);
    /* An age-out is the pair's error, not a refusal of its own. */
    srv_thr_op(&t, 9u, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED,
               RCNODE_SOY_THR_AGED);
    CHECK_EQ(t.refusals, 1u);
    srv_thr_op(NULL, 0u, 0u, 0u, 0u);
}

/** @brief Hand over the THROTTLE due at @p now, ended @p ok; its value. */
static uint16_t went(srv_thr_t *t, uint32_t now, bool ok)
{
    rcnode_ctl_t w;
    CHECK(srv_thr_build(t, now, &w));
    CHECK_EQ(w.op, RCNODE_OP_SRV_THR);
    srv_thr_sent(t, &w, now);
    srv_thr_written(t, ok, ok ? 0u : 0xFFFFu, now);
    return w.thr;
}

/* A 0 whose write failed is none the node took: with a node that takes any
 * first value the panel alone holds this. */
TEST_CASE(a_0_that_did_not_arrive_opens_nothing)
{
    srv_thr_t t;
    srv_thr_init(&t);
    srv_thr_set(&t, true, S3, 0u);
    CHECK_EQ(went(&t, 0u, false), 0u);
    srv_thr_set(&t, true, S3, 0u);
    srv_thr_set(&t, true, S3, 7000u);
    CHECK(srv_thr_waits(&t));
    CHECK_EQ(went(&t, 50u, true), 0u);
    CHECK_EQ(went(&t, 100u, true), 0u);     /* 0 not asked since */
    srv_thr_set(&t, true, S3, 0u);
    srv_thr_set(&t, true, S3, 7000u);
    CHECK_EQ(went(&t, 150u, true), 7000u);
}

/* After a gap the node takes a new 0 before a value counts, though the
 * run took one before the gap. */
TEST_CASE(after_a_gap_the_node_takes_a_new_0_first)
{
    srv_thr_t t;
    rcnode_ctl_t w;
    srv_thr_init(&t);
    srv_thr_set(&t, true, S3, 0u);
    CHECK_EQ(went(&t, 0u, true), 0u);
    srv_thr_set(&t, true, S3, 7000u);
    CHECK_EQ(went(&t, 50u, true), 7000u);
    CHECK(srv_thr_build(&t, 200u, &w));
    CHECK_EQ(w.thr, 0u);
    srv_thr_sent(&t, &w, 200u);
    /* On its way still: 0 asked and 7000 again. */
    srv_thr_set(&t, true, S3, 0u);
    srv_thr_set(&t, true, S3, 7000u);
    CHECK(srv_thr_waits(&t));
    srv_thr_written(&t, false, 0xFFFFu, 210u);
    CHECK_EQ(went(&t, 250u, true), 0u);
}

/* Other outputs are another run: its value starts at 0. */
TEST_CASE(a_run_on_other_outputs_starts_at_0)
{
    srv_thr_t t;
    srv_thr_init(&t);
    past_zero(&t, S3, 7000u);
    CHECK_EQ(went(&t, 0u, true), 7000u);
    srv_thr_set(&t, true, S3 | 0x0010u, 7000u);
    CHECK_EQ(went(&t, 50u, true), 0u);
    CHECK(srv_thr_waits(&t));
}

/* A new link's first op_seq is no refusal of the run. */
TEST_CASE(a_new_link_s_first_op_seq_counts_nothing)
{
    srv_thr_t t;
    srv_thr_init(&t);
    srv_thr_set(&t, true, S3, 0u);
    srv_thr_op(&t, 3u, 0u, 0u, 0u);
    srv_thr_link(&t, true);
    srv_thr_op(&t, 200u, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED,
               RCNODE_SOY_NOT_ARMED);
    CHECK_EQ(t.refusals, 0u);
    srv_thr_op(&t, 201u, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED,
               RCNODE_SOY_NOT_ARMED);
    CHECK_EQ(t.refusals, 1u);
}

/*
 * The writer's figures pinned: a case written in the names alone moves
 * along with a changed figure.
 */
TEST_CASE(the_writer_s_times_and_slot_hold_their_figures)
{
    CHECK_EQ(SRV_THR_MS, 50u);
    CHECK_EQ(SRV_THR_SUB_RETRY_MS, 250u);
    CHECK_EQ(SRV_THR_SLOT, 0u);
    CHECK_EQ(SRV_THR_PERIOD, 1u);
}

/* Nothing of the run passes a SAFE or a STOP that failed and waits: no
 * THROTTLE, due or first after another write, no run's end, no LANG. */
TEST_CASE(nothing_passes_a_safe_or_stop_that_waits_for_its_retry)
{
    for (unsigned stop = 0; stop < 2u; ++stop) {
        for (uint32_t ms = 0; ms <= 40u; ms += 40u) {
            static rig_t g;
            up(&g);
            past_zero(&s_thr, S3, 5000u);
            srv_node_run_scope(&g.c, true);
            run(&g, 300u);
            g.safe_st = 0x10Eu;
            g.stop_st = 0x10Eu;
            g.wr_delay = ms;
            srv_node_run_scope(&g.c, false);
            g.c.lang_sent = false;
            if (stop != 0u) {
                g.c.stop_due = true;        /* the writer not told of it */
            } else {
                CHECK(srv_node_safe(&g.c));
            }
            clear_writes(&g);
            for (unsigned i = 0; i < 400u; ++i) {
                past_zero(&s_thr, S3, 5000u);
                run(&g, 1u);
            }
            CHECK(g.safe_tries + g.stop_tries >= 3u);
            for (unsigned i = 0; i < g.nw; ++i) {
                /* One in flight at the ask lands; else the KEEPALIVE with
                 * the STOP flag alone. */
                CHECK(g.w_ms[i] <= g.now - 400u + ms
                      || (stop != 0u && g.w[i].op == RCNODE_OP_SRV_KAT
                          && (g.w[i].ka & RCNODE_KA_STOP) != 0u)
                      || (g.w[i].op == RCNODE_OP_SRV_THR && g.w[i].thr == 0u));
            }
            g.safe_st = 0u;
            g.stop_st = 0u;
            g.wr_delay = 0u;
            clear_writes(&g);
            run(&g, 100u);
            CHECK(writes_of(&g, RCNODE_OP_LANG, 0u) == 1u);
        }
    }
}

int main(void)
{
    RUN(the_writer_s_times_and_slot_hold_their_figures);
    RUN(a_throttle_goes_at_once_then_every_50ms_and_never_without_a_run);
    RUN(seq_counts_one_a_write_and_wraps_255_to_0);
    RUN(a_stop_sends_stop_then_a_throttle_of_0_at_once);
    RUN(the_run_s_end_sends_one_0_at_once_and_a_timed_out_0_goes_again);
    RUN(the_bench_subscription_goes_once_and_its_pages_carry_their_age);
    RUN(a_refused_subscription_is_asked_again_at_250ms_and_a_nack_ends_it);
    RUN(the_sense_flags_slot_carries_the_ina228_clip_bit);
    RUN(a_new_link_owes_the_subscription_again_and_forgets_its_page);
    RUN(a_due_subscription_gets_a_turn_while_the_throttle_streams);
    RUN(one_write_at_most_between_two_throttles_at_every_write_time);
    RUN(a_radio_gap_stops_the_motor_at_150ms_and_the_node_at_300ms);
    RUN(an_unbonded_link_carries_no_throttle_and_the_bond_lets_it_go);
    RUN(the_bond_s_end_mid_run_stops_the_motor_within_150ms);
    RUN(nothing_passes_a_safe_or_stop_that_waits_for_its_retry);
    RUN(a_run_starts_at_0_and_the_slider_counts_after_it_was_at_0);
    RUN(esc_stick_s_entry_value_counts_after_the_node_took_the_0);
    RUN(a_gap_of_150ms_without_a_throttle_starts_at_0_again);
    RUN(a_refused_throttle_of_a_run_is_counted_once);
    RUN(a_0_that_did_not_arrive_opens_nothing);
    RUN(after_a_gap_the_node_takes_a_new_0_first);
    RUN(a_run_on_other_outputs_starts_at_0);
    RUN(a_new_link_s_first_op_seq_counts_nothing);
    return test_summary("srv_thr");
}
