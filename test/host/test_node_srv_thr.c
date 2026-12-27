/**
 * @file
 * @brief A central's THROTTLE on the servo node (firmware/node/main/
 *         node_srv_thr.c), with the policy's age and latch (node_srv_policy.c),
 *         the frame's flag and the dispatch (node_srv_frame.c), and the channel
 *         commands' rule for throttles (node_srv_win.c).
 *
 * The failures this is about: a throttle kept at 150ms or cut at 149ms; a
 * radio gap of 150 to 299ms that cuts the motor and then restores the old
 * throttle in one step; the age-out not shown to the panel, or shown and
 * then lost at a SAFE; a THROTTLE taken while SAFE, armed for surfaces
 * only, or for channels that are not exactly the node's throttles (the
 * IOmcu writes one THROTTLE to every throttle-bound channel); a repeated
 * write that keeps an old throttle alive; a STOP that leaves a throttle
 * standing; and a channel command (SRV_CMD) written to a throttle.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "heartbeat.h"
#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_prog.h"
#include "node_srv_bind.h"
#include "node_srv_frame.h"
#include "node_srv_policy.h"
#include "node_srv_poll.h"
#include "node_srv_thr.h"
#include "node_srv_win.h"
#include "rcnode_sub.h"

#include <string.h>

/** @brief A start that wraps the clock 1000ms in. */
#define T_WRAP (0xFFFFFFFFu - 999u)

/** @brief S3 and S5. @{ */
#define S3 0x0004u
#define S5 0x0010u
/** @} */

/** @brief A policy linked, accepted and the IOmcu taken at @p t0. */
static void linked_at(node_srv_pol_t *p, uint32_t t0)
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
    (void)node_srv_pol_events(p);
}

/** @brief ARMED for @p roles, no THROTTLE taken yet; returns when. */
static uint32_t bare_armed_at(node_srv_pol_t *p, uint32_t t0, uint16_t roles)
{
    node_srv_out_t o;
    linked_at(p, t0);
    CHECK_EQ(node_srv_pol_arm(p, t0, roles), NODE_SRV_ARM_OK);
    const uint32_t t = t0 + HEARTBEAT_SETTLE_MS;
    node_srv_pol_answer(p, t);
    node_srv_pol_keepalive(p, t, false);
    node_srv_pol_status(p, t, 0u);
    node_srv_pol_step(p, t, &o);
    node_srv_pol_ctl_sent(p, roles, 0u);
    node_srv_pol_ctl_done(p, roles, 0u);
    node_srv_pol_arm_done(p, t, true);
    node_srv_pol_step(p, t, &o);
    CHECK_EQ(p->arm, NODE_SRV_ARMED);
    (void)node_srv_pol_events(p);
    return t;
}

/** @brief ARMED for @p roles with the run's first THROTTLE, 0, taken;
 *         returns when. */
static uint32_t armed_at(node_srv_pol_t *p, uint32_t t0, uint16_t roles)
{
    const uint32_t t = bare_armed_at(p, t0, roles);
    node_srv_pol_throttle(p, t, 0u);
    return t;
}

/** @brief Step at @p now and return the output. */
static node_srv_out_t step(node_srv_pol_t *p, uint32_t now)
{
    node_srv_out_t o;
    node_srv_pol_step(p, now, &o);
    return o;
}

/** @brief Board 4, every row read, no slot bound. */
static void view(node_srv_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = NODE_SRV_IOMCU_BOARD_RSN9;
    v->identity[LINK_ID_PROTOCOL_MINOR] = 47u;
    v->read_rows = 0xFFFFFFFFu;
    for (unsigned k = 0; k < LINK_PA_CHANNELS; ++k) {
        v->pass[LINK_PA_SOURCE(k)] = LINK_PA_SRC_BENCH;
    }
}

/** @brief Bind OUTPUTS slot @p s to output @p k's pin with @p driver and
 *         first channel @p ch, its CHAN_CFG ROLE @p role. */
static void bind(node_srv_view_t *v, unsigned s, unsigned k, uint16_t driver,
                 unsigned ch, uint16_t role)
{
    uint16_t *o = &v->outputs[s * LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = driver;
    o[LINK_OS_PIN] = nsb_pin(v->board, k);
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(ch, 1u);
    o[LINK_OS_RATE_HZ] = driver == LINK_DRIVER_PWM ? 50u : 600u;
    v->chan_cfg[ch * LINK_CC_STRIDE + LINK_CC_ROLE] = role;
}

/** @brief A view with a DShot throttle on S3 (slot 0, channel 0) and a
 *         surface on S1 (slot 1, channel 1). */
static void view_s3(node_srv_view_t *v)
{
    view(v);
    bind(v, 0u, 2u, LINK_DRIVER_DSHOT, 0u, LINK_CC_ROLE_THROTTLE);
    bind(v, 1u, 0u, LINK_DRIVER_PWM, 1u, LINK_CC_ROLE_SURFACE);
}

/** @brief A THROTTLE write. */
static rcnode_ctl_t thr(uint8_t seq, uint16_t value, uint16_t mask)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_THR;
    c.thr_seq = seq;
    c.thr = value;
    c.thr_mask = mask;
    return c;
}

/** @brief Judge a THROTTLE and hand it to the policy as the glue does. */
static nthr_verdict_t feed(nthr_t *t, node_srv_pol_t *p, const node_srv_view_t *v,
                           uint32_t at, uint8_t seq, uint16_t value, uint16_t mask)
{
    const rcnode_ctl_t c = thr(seq, value, mask);
    const nthr_verdict_t r = nthr_judge(t, p, v, &c, true);
    if (r.take) {
        node_srv_pol_throttle(p, at, c.thr);
    }
    return r;
}

/* -------------------------------------------------------------- the age */

/** @brief 149ms keeps the value, 150ms writes 0 and latches it. */
static void age_at_149_and_150(uint32_t t0)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    const uint32_t a = armed_at(&p, t0, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 8000u, S3).take);
    node_srv_pol_keepalive(&p, a + 100u, false);
    node_srv_pol_answer(&p, a + 149u);
    CHECK_EQ(step(&p, a + 149u).throttle, 8000u);
    CHECK(!p.thr_aged);
    node_srv_pol_answer(&p, a + 150u);
    node_srv_out_t o = step(&p, a + 150u);
    CHECK_EQ(o.throttle, 0u);
    CHECK(o.ctl_now == false || o.throttle == 0u);
    CHECK(p.thr_aged);
    CHECK_EQ(o.arm, LINK_ARM_THROTTLE);    /* ARMED until the 300ms */
    /* 8000 at 160ms is not written. */
    const nthr_verdict_t r = feed(&t, &p, &v, a + 160u, 2u, 8000u, S3);
    CHECK(!r.take);
    CHECK_EQ(r.why, RCNODE_SOY_THR_AGED);
    node_srv_pol_keepalive(&p, a + 160u, false);
    CHECK_EQ(step(&p, a + 160u).throttle, 0u);
    /* 0, then 8000: written. */
    CHECK(feed(&t, &p, &v, a + 170u, 3u, 0u, S3).take);
    CHECK(!p.thr_aged);
    CHECK_EQ(step(&p, a + 170u).throttle, 0u);
    CHECK(feed(&t, &p, &v, a + 180u, 4u, 8000u, S3).take);
    CHECK_EQ(step(&p, a + 180u).throttle, 8000u);
}

TEST_CASE(a_throttle_is_kept_at_149ms_and_written_as_0_at_150ms)
{
    age_at_149_and_150(1000u);
}

TEST_CASE(the_age_and_the_latch_hold_across_the_wrap)
{
    age_at_149_and_150(T_WRAP);
    age_at_149_and_150(0xFFFFFFFFu - 100u - 149u);
}

TEST_CASE(a_gap_of_150_to_299ms_never_restores_the_old_throttle_in_one_step)
{
    for (uint32_t gap = 150u; gap < 300u; gap += 7u) {
        node_srv_pol_t p;
        node_srv_view_t v;
        nthr_t t;
        view_s3(&v);
        nthr_init(&t);
        const uint32_t a = armed_at(&p, 0u, LINK_ARM_ALL);
        CHECK(feed(&t, &p, &v, a, 1u, 8000u, S3).take);
        node_srv_pol_answer(&p, a + gap);
        (void)step(&p, a + gap);
        /* The radio returns with the old value: still 0. */
        node_srv_pol_keepalive(&p, a + gap, false);
        (void)feed(&t, &p, &v, a + gap, 2u, 8000u, S3);
        const node_srv_out_t o = step(&p, a + gap);
        CHECK_EQ(o.throttle, 0u);
        CHECK_EQ(o.arm, LINK_ARM_ALL);
    }
}

TEST_CASE(the_flag_rises_once_shows_in_the_frame_and_ends_with_a_throttle_of_0)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    const uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 5000u, S3).take);
    unsigned rises = 0u;
    bool was = false;
    for (uint32_t ms = 0u; ms <= 280u; ms += 10u) {
        node_srv_pol_answer(&p, a + ms);
        (void)step(&p, a + ms);
        if (p.thr_aged && !was) {
            ++rises;
        }
        was = p.thr_aged;
        node_srv_view_t fv = v;
        fv.pol = p;
        rcnode_srv_t f;
        memset(&f, 0, sizeof f);
        node_srv_frame_fill(&fv, 0u, &f);
        CHECK_EQ((f.flags & RCNODE_SF_THR_AGED) != 0u, p.thr_aged);
        CHECK_EQ(f.events & 0x80u, 0u);       /* a flag, not an event */
        if ((ms % 50u) == 0u) {
            node_srv_pol_keepalive(&p, a + ms, false);
        }
        if (ms >= 160u && (ms % 50u) == 10u) {
            /* The THROTTLEs come back with the old value: refused. */
            CHECK_EQ(feed(&t, &p, &v, a + ms, (uint8_t)(2u + ms / 50u), 5000u, S3).why,
                     RCNODE_SOY_THR_AGED);
        }
    }
    CHECK_EQ(rises, 1u);
    CHECK(p.thr_aged);
    CHECK(feed(&t, &p, &v, a + 285u, 99u, 0u, S3).take);
    CHECK(!p.thr_aged);
}

TEST_CASE(the_flag_stays_through_a_safe_and_ends_at_the_next_arm_and_the_link_end)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 5000u, S3).take);
    node_srv_pol_answer(&p, a + 150u);
    (void)step(&p, a + 150u);
    CHECK(p.thr_aged);
    node_srv_pol_safe(&p);                     /* the panel's SAFE */
    (void)step(&p, a + 151u);
    CHECK(p.thr_aged);
    /* The next ARM held on the card ends it. */
    node_srv_pol_keepalive(&p, a + 152u, false);
    node_srv_pol_ctl_done(&p, 0u, 0u);
    CHECK_EQ(node_srv_pol_arm(&p, a + 152u, LINK_ARM_THROTTLE), NODE_SRV_ARM_OK);
    CHECK(!p.thr_aged);
    /* The link's end ends it too. */
    a = armed_at(&p, 5000u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 7u, 5000u, S3).take);
    node_srv_pol_answer(&p, a + 200u);
    (void)step(&p, a + 200u);
    CHECK(p.thr_aged);
    node_srv_pol_ble(&p, a + 201u, false);
    CHECK(!p.thr_aged);
}

/** @brief A new value arriving in the pass the old one ages out in, at
 *         @p arrive ms after it: judged after the age, as the glue does. */
static void value_at_the_age_out(uint32_t arrive)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    const uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 8000u, S3).take);
    node_srv_pol_answer(&p, a + 149u);
    node_srv_pol_keepalive(&p, a + 149u, false);
    CHECK_EQ(step(&p, a + 149u).throttle, 8000u);    /* the last step */
    node_srv_pol_thr_age(&p, a + arrive);            /* the glue, first */
    const nthr_verdict_t r = feed(&t, &p, &v, a + arrive, 2u, 8000u, S3);
    const node_srv_out_t o = step(&p, a + arrive);
    if (arrive >= 150u) {
        CHECK(!r.take);
        CHECK_EQ(r.why, RCNODE_SOY_THR_AGED);
        CHECK(p.thr_aged);
        CHECK_EQ(o.throttle, 0u);
    } else {
        CHECK(r.take);
        CHECK(!p.thr_aged);
        CHECK_EQ(o.throttle, 8000u);
    }
}

TEST_CASE(a_value_arriving_at_149ms_is_taken_and_at_150ms_meets_the_latch)
{
    value_at_the_age_out(149u);
    value_at_the_age_out(150u);
    value_at_the_age_out(151u);
}

TEST_CASE(a_dshot_programming_port_is_a_throttle_output)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    /* PROG port 0 on S5's pin, DSHOT600. */
    v.prog[LINK_PG_COUNT] = 1u;
    v.prog[LINK_PG_REG(0u, LINK_PG_PIN)] = nsb_pin(v.board, 4u);
    v.prog[LINK_PG_FUNC(0u)] = LINK_PG_FN_DSHOT600;
    CHECK_EQ(nthr_bound(&v, NULL), (uint16_t)(S3 | S5));
    const uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK_EQ(feed(&t, &p, &v, a, 1u, 3000u, S3).why, RCNODE_SOY_NOT_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 2u, 3000u, S3 | S5).take);
    /* A servo pulse on the port is no throttle; a refused port drives nothing. */
    v.prog[LINK_PG_FUNC(0u)] = LINK_PG_FN_SERVO_PWM;
    CHECK_EQ(nthr_bound(&v, NULL), S3);
    v.prog[LINK_PG_FUNC(0u)] = LINK_PG_FN_DSHOT150;
    v.prog[LINK_PG_FLAGS] = LINK_PG_F_REFUSED(0u);
    CHECK_EQ(nthr_bound(&v, NULL), S3);
    /* PROG not read: not known. */
    v.prog[LINK_PG_FLAGS] = 0u;
    v.read_rows &= ~(1u << NODE_SRV_ROW_PROG);
    bool known = true;
    CHECK_EQ(nthr_bound(&v, &known), 0u);
    CHECK(!known);
    /* The channel commands leave the port's output out too. */
    view(&v);
    bind(&v, 1u, 4u, LINK_DRIVER_PWM, 1u, LINK_CC_ROLE_SURFACE);   /* S5 surface */
    CHECK_EQ(nsw_cmd_channels(&v, NULL), S5);
    v.prog[LINK_PG_COUNT] = 1u;
    v.prog[LINK_PG_REG(0u, LINK_PG_PIN)] = nsb_pin(v.board, 4u);
    v.prog[LINK_PG_FUNC(0u)] = LINK_PG_FN_DSHOT300;
    CHECK_EQ(nsw_cmd_channels(&v, NULL), 0u);
    /* PROG unread: no channel takes a command. */
    v.prog[LINK_PG_COUNT] = 0u;
    CHECK_EQ(nsw_cmd_channels(&v, NULL), S5);
    v.read_rows &= ~(1u << NODE_SRV_ROW_PROG);
    CHECK_EQ(nsw_cmd_channels(&v, NULL), 0u);
}

/* ------------------------------------------------------- the judgement */

TEST_CASE(a_throttle_while_safe_or_armed_for_surfaces_only_is_refused)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    linked_at(&p, 0u);
    nthr_verdict_t r = feed(&t, &p, &v, 1u, 1u, 3000u, S3);
    CHECK(!r.take);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_ARMED);
    CHECK(r.report);
    CHECK_EQ(step(&p, 2u).throttle, 0u);
    /* A throttle of 0 while SAFE is refused as well, and ends no latch. */
    r = feed(&t, &p, &v, 3u, 2u, 0u, S3);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_ARMED);
    CHECK(!r.report);                          /* the same verdict again */
    nthr_init(&t);
    uint32_t a = armed_at(&p, 100u, LINK_ARM_SURFACE);
    r = feed(&t, &p, &v, a, 1u, 3000u, S3);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_ARMED);
    CHECK_EQ(step(&p, a).throttle, 0u);
    nthr_init(&t);
    a = armed_at(&p, 1000u, LINK_ARM_ALL);
    r = feed(&t, &p, &v, a, 1u, 3000u, S3);
    CHECK(r.take);
    CHECK(!r.report);                          /* OK after a new link: nothing new */
    CHECK_EQ(step(&p, a).throttle, 3000u);
}

/*
 * The slider moved while the central's zeros never arrived: the first
 * THROTTLE after an ARM is written only when it is 0.  A central that
 * begins at 0, an older panel among them, sees no change; ESC STICK's
 * entry value comes after a 0.
 */
TEST_CASE(the_first_throttle_after_an_arm_is_taken_only_when_it_is_0)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    uint32_t a = bare_armed_at(&p, 0u, LINK_ARM_THROTTLE);
    nthr_verdict_t r = feed(&t, &p, &v, a, 1u, 6000u, S3);
    CHECK(!r.take);
    CHECK(r.report);
    CHECK_EQ(r.why, RCNODE_SOY_THR_FIRST);
    /* The policy alone holds as well. */
    node_srv_pol_throttle(&p, a, 6000u);
    CHECK_EQ(step(&p, a).throttle, 0u);
    CHECK(!feed(&t, &p, &v, a + 50u, 2u, 1u, S3).take);
    CHECK(!p.thr_aged);
    CHECK(feed(&t, &p, &v, a + 60u, 3u, 0u, S3).take);
    CHECK(feed(&t, &p, &v, a + 70u, 4u, 6000u, S3).take);
    CHECK_EQ(step(&p, a + 70u).throttle, 6000u);
    /* The next ARM starts at 0 again. */
    a = bare_armed_at(&p, 5000u, LINK_ARM_THROTTLE);
    CHECK_EQ(feed(&t, &p, &v, a, 5u, 6000u, S3).why, RCNODE_SOY_THR_FIRST);
}

/* The same refusal in the next run is named again: the panel cleared its
 * line when the first run ended. */
TEST_CASE(a_refusal_of_the_last_run_is_named_again_in_the_next)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    uint32_t a = bare_armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 6000u, S3).report);
    CHECK(!feed(&t, &p, &v, a + 50u, 2u, 6000u, S3).report);
    /* SAFE in between sends no THROTTLE.  A new run: named again, once. */
    a = bare_armed_at(&p, 1000u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 3u, 6000u, S3).report);
    CHECK(!feed(&t, &p, &v, a + 50u, 4u, 6000u, S3).report);
}

TEST_CASE(a_throttle_for_channels_that_are_not_exactly_the_throttles_is_refused)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    const uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    /* S1 is a surface. */
    nthr_verdict_t r = feed(&t, &p, &v, a, 1u, 3000u, 0x0001u);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_THROTTLE);
    /* S3 and S1. */
    r = feed(&t, &p, &v, a, 2u, 3000u, S3 | 0x0001u);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_THROTTLE);
    CHECK_EQ(step(&p, a).throttle, 0u);
    /* A second throttle bound on S5 (a PWM slot whose ROLE is the
     * throttle): S3 alone no longer names them all. */
    bind(&v, 2u, 4u, LINK_DRIVER_PWM, 2u, LINK_CC_ROLE_THROTTLE);
    CHECK_EQ(nthr_bound(&v, NULL), (uint16_t)(S3 | S5));
    r = feed(&t, &p, &v, a, 3u, 3000u, S3);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_THROTTLE);
    r = feed(&t, &p, &v, a, 4u, 3000u, S3 | S5);
    CHECK(r.take);
    CHECK(r.report);                           /* taken after refusals: named */
    CHECK_EQ(step(&p, a).throttle, 3000u);
    /* CHAN_CFG_HI not read: not known, refused. */
    v.read_rows &= ~(1u << NODE_SRV_ROW_CHAN_CFG_HI);
    bool known = true;
    CHECK_EQ(nthr_bound(&v, &known), 0u);
    CHECK(!known);
    r = feed(&t, &p, &v, a, 5u, 3000u, S3 | S5);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_THROTTLE);
    /* Each page the mask is read from, unread alone: not known. */
    static const unsigned rows[5] = { NODE_SRV_ROW_OUTPUTS, NODE_SRV_ROW_OUTPUTS_HI,
                                      NODE_SRV_ROW_CHAN_CFG, NODE_SRV_ROW_CHAN_CFG_HI,
                                      NODE_SRV_ROW_PROG };
    for (unsigned i = 0; i < 5u; ++i) {
        view_s3(&v);
        bind(&v, 2u, 4u, LINK_DRIVER_PWM, 2u, LINK_CC_ROLE_THROTTLE);
        CHECK_EQ(nthr_bound(&v, &known), (uint16_t)(S3 | S5));
        CHECK(known);
        v.read_rows &= ~(1u << rows[i]);
        CHECK_EQ(nthr_bound(&v, &known), 0u);
        CHECK(!known);
        r = feed(&t, &p, &v, a, (uint8_t)(10u + i), 3000u, S3 | S5);
        CHECK_EQ(r.why, RCNODE_SOY_NOT_THROTTLE);
        /* Not refreshed: the last value taken goes to 0 at its 150ms. */
        node_srv_pol_answer(&p, a + 150u);
        node_srv_pol_keepalive(&p, a + 150u, false);
        CHECK_EQ(step(&p, a + 150u).throttle, 0u);
    }
    /* No IDENTITY: not known. */
    view_s3(&v);
    v.linked = false;
    CHECK_EQ(nthr_bound(&v, &known), 0u);
    CHECK(!known);
}

TEST_CASE(an_arm_kept_across_a_disconnect_is_not_the_next_centrals)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    const uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 3000u, S3).take);
    /* The central leaves; `srv ka on` keeps the policy's link and the ARM
     * (the pump: node_srv_pol_ble() up, the card lost). */
    node_srv_pol_ble(&p, a + 10u, true);
    node_srv_pol_card_lost(&p);
    node_srv_pol_accept(&p);
    CHECK_EQ(p.arm, NODE_SRV_ARMED);
    /* A new central, without a hold on the card: refused, whatever it sends. */
    nthr_init(&t);
    nthr_verdict_t r = feed(&t, &p, &v, a + 20u, 1u, 9000u, S3);
    CHECK(!r.take);
    CHECK_EQ(r.why, RCNODE_SOY_NO_PANEL);
    CHECK(r.report);
    r = feed(&t, &p, &v, a + 30u, 2u, 0u, S3);
    CHECK_EQ(r.why, RCNODE_SOY_NO_PANEL);
    /* Not linked at all: refused as well. */
    p.card = true;
    p.ble = false;
    CHECK_EQ(feed(&t, &p, &v, a + 40u, 3u, 0u, S3).why, RCNODE_SOY_NO_PANEL);
    p.ble = true;
    p.card = false;
    /* Its own hold on the ACCEPT card: taken. */
    node_srv_pol_keepalive(&p, a + 50u, false);
    node_srv_pol_answer(&p, a + 50u);
    CHECK_EQ(node_srv_pol_accept_card(&p, a + 50u), NODE_SRV_ARM_OK);
    r = feed(&t, &p, &v, a + 50u, 4u, 0u, S3);
    CHECK(r.take);
    CHECK(r.report);
    CHECK(feed(&t, &p, &v, a + 60u, 5u, 2500u, S3).take);
}

TEST_CASE(a_tunnel_write_to_a_binding_page_refuses_throttle_until_read_again)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    const uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 3000u, S3).take);
    /* Every binding page names the five rows; other pages none. */
    const uint32_t rows = (1u << NODE_SRV_ROW_OUTPUTS) | (1u << NODE_SRV_ROW_OUTPUTS_HI)
                          | (1u << NODE_SRV_ROW_CHAN_CFG) | (1u << NODE_SRV_ROW_CHAN_CFG_HI)
                          | (1u << NODE_SRV_ROW_PROG);
    static const uint8_t pages[10] = {
        LINK_PAGE_OUTPUTS, LINK_PAGE_OUTPUTS_HI, LINK_PAGE_CHAN_CFG, LINK_PAGE_CHAN_CFG_HI,
        LINK_PAGE_PROG, LINK_PAGE_BIND_CFG, LINK_PAGE_BIND_OUT, LINK_PAGE_BIND,
        LINK_PAGE_BIND_CFG_HI, LINK_PAGE_BIND_OUT_HI };
    for (unsigned i = 0; i < 10u; ++i) {
        CHECK_EQ(nthr_wrote(pages[i]), rows);
    }
    CHECK_EQ(nthr_wrote(LINK_PAGE_CONTROL), 0u);
    CHECK_EQ(nthr_wrote(LINK_PAGE_KST), 0u);
    CHECK_EQ(nthr_wrote(LINK_PAGE_SENSE_LIMIT), 0u);
    /* A write to CHAN_CFG that makes S5's PWM slot a throttle: the view
     * still holds the old rows, S3 alone; refused until they are read. */
    bind(&v, 2u, 4u, LINK_DRIVER_PWM, 2u, LINK_CC_ROLE_SURFACE);
    CHECK_EQ(nthr_bound(&v, NULL), S3);
    v.stale_rows |= nthr_wrote(LINK_PAGE_CHAN_CFG);
    bool known = true;
    CHECK_EQ(nthr_bound(&v, &known), 0u);
    CHECK(!known);
    nthr_verdict_t r = feed(&t, &p, &v, a + 10u, 2u, 3000u, S3);
    CHECK(!r.take);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_THROTTLE);
    /* Read again, one row at a time (node_srv_view_took_row()): known only
     * with the last. */
    v.chan_cfg[2u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    static const unsigned order[5] = { NODE_SRV_ROW_OUTPUTS, NODE_SRV_ROW_OUTPUTS_HI,
                                       NODE_SRV_ROW_CHAN_CFG, NODE_SRV_ROW_CHAN_CFG_HI,
                                       NODE_SRV_ROW_PROG };
    for (unsigned i = 0; i < 5u; ++i) {
        CHECK_EQ(feed(&t, &p, &v, a + 20u, (uint8_t)(3u + i), 0u, S3 | S5).why,
                 RCNODE_SOY_NOT_THROTTLE);
        node_srv_view_took_row(&v, (node_srv_row_t)order[i]);
    }
    CHECK_EQ(nthr_bound(&v, &known), (uint16_t)(S3 | S5));
    CHECK(known);
    CHECK_EQ(feed(&t, &p, &v, a + 30u, 10u, 3000u, S3).why, RCNODE_SOY_NOT_THROTTLE);
    CHECK(feed(&t, &p, &v, a + 40u, 11u, 0u, S3 | S5).take);
    /* A new IDENTITY forgets the stale rows with the read ones. */
    v.stale_rows = rows;
    node_srv_view_forget(&v, 0u);
    CHECK_EQ(v.stale_rows, 0u);
    CHECK_EQ(v.read_rows, 0u);
}

TEST_CASE(a_ppm_slot_with_a_throttle_past_its_first_channel_is_a_throttle)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view(&v);
    nthr_init(&t);
    /* Every channel a surface first (CHAN_CFG's 0 is the throttle). */
    for (unsigned c = 0; c < LINK_OUT_CHANNELS_ALL; ++c) {
        v.chan_cfg[c * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    }
    /* PPM on S3, channels 0 to 7, channel 1 the throttle. */
    bind(&v, 0u, 2u, LINK_DRIVER_PPM, 0u, LINK_CC_ROLE_SURFACE);
    v.outputs[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0u, 8u);
    v.chan_cfg[1u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    /* PWM on S5, channel 8 the throttle. */
    bind(&v, 1u, 4u, LINK_DRIVER_PWM, 8u, LINK_CC_ROLE_THROTTLE);
    CHECK_EQ(nthr_bound(&v, NULL), (uint16_t)(S3 | S5));
    const uint32_t a = armed_at(&p, 0u, LINK_ARM_ALL);
    nthr_verdict_t r = feed(&t, &p, &v, a, 1u, 3000u, S5);
    CHECK(!r.take);
    CHECK_EQ(r.why, RCNODE_SOY_NOT_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 2u, 3000u, S3 | S5).take);
    /* SRV_CMD leaves the PPM output out as well. */
    CHECK_EQ(nsw_cmd_channels(&v, NULL) & S3, 0u);
    /* The throttle past the range: S3 is no throttle. */
    v.outputs[LINK_OS_RANGE] = LINK_OS_RANGE_OF(2u, 6u);
    CHECK_EQ(nthr_bound(&v, NULL), S5);
    /* Channel 7, the range's last: a throttle again. */
    v.outputs[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0u, 8u);
    v.chan_cfg[1u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    v.chan_cfg[7u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    CHECK_EQ(nthr_bound(&v, NULL), (uint16_t)(S3 | S5));
}

TEST_CASE(seq_wraps_255_to_0_and_a_repeat_keeps_nothing_alive)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    const uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 255u, 4000u, S3).take);
    CHECK(feed(&t, &p, &v, a + 50u, 0u, 4100u, S3).take);
    CHECK_EQ(step(&p, a + 50u).throttle, 4100u);
    /* The same seq again at 100ms: a repeat, not taken. */
    const nthr_verdict_t r = feed(&t, &p, &v, a + 100u, 0u, 4100u, S3);
    CHECK(!r.take);
    CHECK(!r.report);
    CHECK_EQ(t.repeats, 1u);
    node_srv_pol_answer(&p, a + 199u);
    node_srv_pol_keepalive(&p, a + 199u, false);
    CHECK_EQ(step(&p, a + 199u).throttle, 4100u);
    node_srv_pol_answer(&p, a + 200u);
    CHECK_EQ(step(&p, a + 200u).throttle, 0u);   /* 150ms from the last taken */
}

TEST_CASE(a_stop_sets_0_at_once_and_the_keepalive_ends_armed_at_300ms)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    uint32_t a = armed_at(&p, 0u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 6000u, S3).take);
    node_srv_pol_ctl_sent(&p, LINK_ARM_THROTTLE, 6000u);
    node_srv_pol_ctl_done(&p, LINK_ARM_THROTTLE, 6000u);
    node_srv_pol_stop(&p, a + 1u);
    node_srv_out_t o = step(&p, a + 1u);
    CHECK_EQ(o.throttle, 0u);
    CHECK_EQ(o.arm, 0u);
    CHECK(o.off);
    CHECK(!node_srv_pol_keep(&p, &o, NODE_SRV_X_CONTROL, LINK_ARM_THROTTLE, 6000u));
    /* The keep-alive: ARMED at 299ms, SAFE and latched at 300ms. */
    a = armed_at(&p, 1000u, LINK_ARM_THROTTLE);
    nthr_init(&t);
    CHECK(feed(&t, &p, &v, a, 1u, 6000u, S3).take);
    node_srv_pol_answer(&p, a + 299u);
    o = step(&p, a + 299u);
    CHECK_EQ(o.arm, LINK_ARM_THROTTLE);
    node_srv_pol_answer(&p, a + 300u);
    o = step(&p, a + 300u);
    CHECK_EQ(o.arm, 0u);
    CHECK_EQ(p.panel, NODE_SRV_PANEL_LOST);
}

/* ------------------------------------------- the CMD and the dispatch */

TEST_CASE(a_channel_command_never_writes_a_throttle_whatever_its_source)
{
    node_srv_view_t v;
    view_s3(&v);
    /* S3 DShot, S5 a PWM slot whose ROLE is the throttle, S1 a surface. */
    bind(&v, 2u, 4u, LINK_DRIVER_PWM, 2u, LINK_CC_ROLE_THROTTLE);
    CHECK_EQ(nsw_cmd_channels(&v, NULL), 0x0001u);
    /* Every source: BENCH, PASS-THROUGH, OFF. */
    static const uint16_t srcs[3] = { LINK_PA_SRC_BENCH, LINK_PA_SRC_PASS, LINK_PA_SRC_OFF };
    for (unsigned s = 0; s < 3u; ++s) {
        v.pass[LINK_PA_SOURCE(2u)] = srcs[s];
        v.pass[LINK_PA_SOURCE(4u)] = srcs[s];
        CHECK_EQ(nsw_cmd_channels(&v, NULL) & (S3 | S5), 0u);
    }
    uint16_t cmd[RCNODE_SRV_CH];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = 1000u;
    }
    uint16_t mask = 0xFFFFu;
    CHECK_EQ(nsw_judge_cmd(&v, NODE_SRV_PW_OK, cmd, 0u, &mask), RCNODE_SOY_OK);
    CHECK_EQ(mask & (S3 | S5), 0u);
}

/** @brief A recorder for the dispatch. */
static struct {
    unsigned       thr;
    unsigned       sub;
    rcnode_ctl_t   last;
} s_rec;

static void rec_ka(bool stop) { (void)stop; }
static void rec_none(void) {}
static void rec_arm(uint16_t r, const uint8_t a[6]) { (void)r; (void)a; }
static void rec_thr(const rcnode_ctl_t *c) { ++s_rec.thr; s_rec.last = *c; }
static void rec_sub(const rcnode_ctl_t *c) { ++s_rec.sub; s_rec.last = *c; }

TEST_CASE(thr_and_sub_reach_their_posts_and_a_sink_without_them_declines)
{
    node_srv_sink_t sink;
    memset(&sink, 0, sizeof sink);
    sink.keepalive = rec_ka;
    sink.stop = rec_none;
    sink.arm = rec_arm;
    sink.safe = rec_none;
    memset(&s_rec, 0, sizeof s_rec);
    rcnode_ctl_t c = thr(5u, 1234u, S3);
    CHECK(!node_srv_frame_control(&c, NULL, &sink));
    sink.thr = rec_thr;
    sink.sub = rec_sub;
    CHECK(node_srv_frame_control(&c, NULL, &sink));
    CHECK_EQ(s_rec.thr, 1u);
    CHECK_EQ(s_rec.last.thr, 1234u);
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_SUB;
    c.sub_slot = 2u;
    c.sub_period = 1u;
    c.sub_count = 13u;
    CHECK(node_srv_frame_control(&c, NULL, &sink));
    CHECK_EQ(s_rec.sub, 1u);
    CHECK_EQ(s_rec.last.sub_slot, 2u);
    CHECK(!node_srv_frame_wants_addr(RCNODE_OP_SRV_THR));
}

/* The link's grant ended before its run did (nsg_thr_ok()): refused by its
 * own reason, once for a row of them, until it is open again. */
TEST_CASE(a_throttle_after_a_grant_cut_short_is_refused)
{
    node_srv_pol_t p;
    node_srv_view_t v;
    nthr_t t;
    view_s3(&v);
    nthr_init(&t);
    const uint32_t a = armed_at(&p, 1000u, LINK_ARM_THROTTLE);
    CHECK(feed(&t, &p, &v, a, 1u, 8000u, S3).take);
    for (uint8_t seq = 2u; seq < 5u; ++seq) {
        const rcnode_ctl_t c = thr(seq, 9000u, S3);
        const nthr_verdict_t r = nthr_judge(&t, &p, &v, &c, false);
        CHECK(!r.take);
        CHECK_EQ(r.why, RCNODE_SOY_GRANT);
        CHECK_EQ(r.report, seq == 2u);
    }
    CHECK(feed(&t, &p, &v, a, 5u, 9000u, S3).take);
}

int main(void)
{
    RUN(a_throttle_after_a_grant_cut_short_is_refused);
    RUN(a_throttle_is_kept_at_149ms_and_written_as_0_at_150ms);
    RUN(the_age_and_the_latch_hold_across_the_wrap);
    RUN(a_gap_of_150_to_299ms_never_restores_the_old_throttle_in_one_step);
    RUN(the_flag_rises_once_shows_in_the_frame_and_ends_with_a_throttle_of_0);
    RUN(the_flag_stays_through_a_safe_and_ends_at_the_next_arm_and_the_link_end);
    RUN(a_value_arriving_at_149ms_is_taken_and_at_150ms_meets_the_latch);
    RUN(a_dshot_programming_port_is_a_throttle_output);
    RUN(a_throttle_while_safe_or_armed_for_surfaces_only_is_refused);
    RUN(the_first_throttle_after_an_arm_is_taken_only_when_it_is_0);
    RUN(a_refusal_of_the_last_run_is_named_again_in_the_next);
    RUN(a_throttle_for_channels_that_are_not_exactly_the_throttles_is_refused);
    RUN(an_arm_kept_across_a_disconnect_is_not_the_next_centrals);
    RUN(a_tunnel_write_to_a_binding_page_refuses_throttle_until_read_again);
    RUN(a_ppm_slot_with_a_throttle_past_its_first_channel_is_a_throttle);
    RUN(seq_wraps_255_to_0_and_a_repeat_keeps_nothing_alive);
    RUN(a_stop_sets_0_at_once_and_the_keepalive_ends_armed_at_300ms);
    RUN(a_channel_command_never_writes_a_throttle_whatever_its_source);
    RUN(thr_and_sub_reach_their_posts_and_a_sink_without_them_declines);
    return test_summary("node_srv_thr");
}
