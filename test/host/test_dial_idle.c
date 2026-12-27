/**
 * @file
 * @brief The switch-off of a Dial without a panel (shared/dial/dial_idle.c),
 *        stepped every 50ms as the face task does, its clock near the wrap.
 *
 * The failures this is about: a Dial that switches off with a panel, under
 * an update, a finger or a USB host; one that never does; and one that goes
 * without its face saying so.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "dial_idle.h"
#include "dialknob.h"

/** @brief The face task's period, ms. */
#define STEP 50u

/** @brief A Dial's clock and what it sees. */
typedef struct {
    dial_idle_t    s;    /**< the clock */
    dial_idle_in_t in;   /**< the step's inputs */
    uint32_t       now;  /**< the time, ms */
    int            off;  /**< switch-offs */
    uint8_t        secs; /**< the face's seconds */
} rig_t;

/** @brief Steps for @p ms.  @param r the rig @param ms how long */
static void run(rig_t *r, uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += STEP) {
        r->now += STEP;
        r->off += dial_idle_step(&r->s, &r->in, r->now, &r->secs);
    }
}

/** @brief The start, @p before ms before the clock wraps.  @param r the rig
 *  @param before that */
static void start(rig_t *r, uint32_t before)
{
    memset(r, 0, sizeof *r);
    r->now = 0u - before - STEP;
    run(r, STEP);
}

TEST_CASE(without_a_panel_it_goes_at_120s_and_counts_from_10)
{
    static const uint32_t wrap[] = { 0u, 1000u, 60000u, 119950u, 120000u,
                                     500000u };
    for (unsigned i = 0u; i < sizeof wrap / sizeof wrap[0]; ++i) {
        rig_t r;
        start(&r, wrap[i]);
        run(&r, 109950u);
        CHECK_EQ(r.secs, 0);
        run(&r, STEP);
        CHECK_EQ(r.secs, 10);
        run(&r, 1000u);
        CHECK_EQ(r.secs, 9);
        run(&r, 8000u);             /* 119s */
        CHECK_EQ(r.secs, 1);
        run(&r, 950u);
        CHECK_EQ(r.secs, 1);
        CHECK_EQ(r.off, 0);
        run(&r, STEP);              /* 120s */
        CHECK_EQ(r.off, 1);
    }
}

TEST_CASE(a_link_at_119s_keeps_it_on_and_its_end_starts_anew)
{
    rig_t r;
    start(&r, 60000u);
    run(&r, 119000u);
    CHECK_EQ(r.secs, 1);
    ++r.in.links;                   /* connected, not yet subscribed */
    run(&r, STEP);
    CHECK_EQ(r.secs, 0);
    run(&r, 2000u);
    r.in.ready = true;
    run(&r, 600000u);
    CHECK_EQ(r.off, 0);
    r.in.ready = false;             /* lost, ARMED or not */
    CHECK(DK_LOST_MS < DIAL_IDLE_MS);
    run(&r, 119950u);
    CHECK_EQ(r.off, 0);
    run(&r, STEP);
    CHECK_EQ(r.off, 1);
}

/* A connection that never becomes a panel's holds the Dial once. */
TEST_CASE(a_connection_without_a_panel_gives_120s_more_and_no_more)
{
    rig_t r;
    start(&r, 60000u);
    run(&r, 100000u);
    ++r.in.links;
    run(&r, 119950u);
    CHECK_EQ(r.off, 0);
    run(&r, 2u * STEP);
    CHECK_EQ(r.off, 1);
}

TEST_CASE(a_turn_or_a_touch_starts_anew)
{
    rig_t r;
    start(&r, 60000u);
    run(&r, 119000u);
    ++r.in.acts;
    run(&r, STEP);
    CHECK_EQ(r.secs, 0);
    run(&r, 119950u);
    CHECK_EQ(r.off, 0);
    for (int i = 0; i < 4000; ++i) {    /* a finger rests for 200s */
        ++r.in.acts;
        run(&r, STEP);
    }
    CHECK_EQ(r.off, 0);
    run(&r, DIAL_IDLE_MS);
    CHECK_EQ(r.off, 1);
}

TEST_CASE(an_update_or_the_choice_or_a_usb_host_holds_it)
{
    for (int k = 0; k < 2; ++k) {
        rig_t r;
        start(&r, 60000u);
        bool *hold = k == 0 ? &r.in.busy : &r.in.host;
        run(&r, 119950u);
        *hold = true;
        run(&r, 600000u);
        CHECK_EQ(r.off, 0);
        CHECK_EQ(r.secs, 0);
        *hold = false;              /* ended, or unplugged */
        run(&r, 119950u);
        CHECK_EQ(r.off, 0);
        run(&r, STEP);
        CHECK_EQ(r.off, 1);
    }
}

/* An update's new image, no panel near: awake until its first connection
 * confirms it, 120s after that link's end off. */
TEST_CASE(an_image_on_trial_never_sleeps_until_it_is_confirmed)
{
    rig_t r;
    memset(&r, 0, sizeof r);
    r.now = 0u - 60000u;
    r.in.trial = true;
    for (int i = 0; i < 72; ++i) {      /* 24h */
        run(&r, 1200000u);
        CHECK_EQ(r.off, 0);
        CHECK_EQ(r.secs, 0);
    }
    ++r.in.links;
    r.in.trial = false;
    r.in.ready = true;
    run(&r, 1000u);
    r.in.ready = false;
    run(&r, 119950u);
    CHECK_EQ(r.off, 0);
    run(&r, STEP);
    CHECK_EQ(r.off, 1);
}

int main(void)
{
    RUN(without_a_panel_it_goes_at_120s_and_counts_from_10);
    RUN(a_link_at_119s_keeps_it_on_and_its_end_starts_anew);
    RUN(a_connection_without_a_panel_gives_120s_more_and_no_more);
    RUN(a_turn_or_a_touch_starts_anew);
    RUN(an_update_or_the_choice_or_a_usb_host_holds_it);
    RUN(an_image_on_trial_never_sleeps_until_it_is_confirmed);
    return test_summary("dial_idle");
}
