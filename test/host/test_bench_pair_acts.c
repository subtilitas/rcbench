/**
 * @file
 * @brief What the bench's one state across two IOmcus does and forgets at each
 *         end (shared/safety/bench_pair.c): the SRV_SAFE and the OFF of the
 *         ARM's power on every way out, what a STOP, an error or a lost node
 *         leaves behind for the next ARM, which frame is the first to judge,
 *         and how the actions merge.
 *
 * The failures this is about: a role change or a refused local arm that
 * leaves the node's rail on, a card left open on a node, an error in the
 * middle of an ARM's sequence that is not taken, a power ON that is
 * skipped because an older run's is remembered, a bit that stood before
 * the ARM read as a new error, and one that is new read as an old one.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"
#include "link_pages_control.h"

#include "bench_pair_rig.h"

/** @brief The rail and S3, as a run's need asks them. */
#define RAIL_S3 ((uint16_t)(PAIR_PW_RAIL | 0x0004u))

/** @brief Surfaces on board 4 with the rail and S3. */
static const pair_need_t k_rail = { .node_roles = LINK_ARM_SURFACE,
                                    .board4 = true, .rail_mv = 6000u,
                                    .ports = 0x0004u };
/** @brief Surfaces on the node and a local arm. */
static const pair_need_t k_both = { .local_roles = 0x02u,
                                    .node_roles = LINK_ARM_SURFACE };
/** @brief The node's throttle: other roles than the two above. */
static const pair_need_t k_thr = { .node_roles = LINK_ARM_THROTTLE };

/**
 * @brief ARM a run through the node's card, to the pass that reads the
 *        node ARMED 200ms later.
 * @param need The run.
 * @param ms   The ARM's time after T0.
 */
static void arm_run(const pair_need_t *need, uint32_t ms)
{
    CHECK_EQ(bench_pair_arm(&p, need, &L, &N, T0 + ms, &A), PAIR_OK);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    frame(PAIR_NARM_ASK, ms + 100u);
    frame(PAIR_NARM_ARMED, ms + 200u);
}

/**
 * @brief ARM the rail and S3 and read them on, ARMED 300ms later.
 * @param ms The ARM's time after T0.
 */
static void arm_rail(uint32_t ms)
{
    arm_run(&k_rail, ms);
    CHECK(A.power_on);
    CHECK_EQ(A.pw_on, RAIL_S3);
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    ++N.pw_acks;
    N.rail = true;
    N.pw_state = PAIR_PW_STATE_RUN;
    N.port_on = 0x0004u;
    frame(PAIR_NARM_ARMED, ms + 300u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
}

/**
 * @brief The node SAFE with its rail and ports off, in a frame.
 * @param ms The frame's time after T0.
 */
static void node_off(uint32_t ms)
{
    N.rail = false;
    N.port_on = 0u;
    N.events = 0u;
    N.pw_state = PAIR_PW_STATE_NONE;
    frame(PAIR_NARM_SAFE, ms);
}

/* ---- The power the ARM switched on goes off, and is forgotten ---- */

TEST_CASE(a_role_change_switches_off_the_power_the_last_arm_switched_on)
{
    setup(1000u);
    arm_rail(0u);
    CHECK_EQ(bench_pair_arm(&p, &k_thr, &L, &N, T0 + 1000u, &A), PAIR_OK);
    CHECK(A.srv_safe && A.power_off && A.srv_arm && !A.power_on);
    CHECK_EQ(A.pw_off, RAIL_S3);
    /* Once: a DISARM of the card has no OFF left to send. */
    bench_pair_disarm(&p, &L, &N, T0 + 1100u, &A);
    CHECK(A.srv_safe && !A.power_off);
    /* S1 alone, the lowest bit. */
    const pair_need_t s1 = { .node_roles = LINK_ARM_SURFACE, .board4 = true,
                             .ports = 0x0001u };
    setup(1000u);
    arm_run(&s1, 0u);
    CHECK_EQ(A.pw_on, 0x0001u);
    ++N.pw_acks;
    N.port_on = 0x0001u;
    frame(PAIR_NARM_ARMED, 300u);
    CHECK_EQ(bench_pair_arm(&p, &k_thr, &L, &N, T0 + 1000u, &A), PAIR_OK);
    CHECK(A.power_off);
    CHECK_EQ(A.pw_off, 0x0001u);
    /* An ARM that switched nothing on: no OFF, the node's own rail stays. */
    setup(1000u);
    const pair_need_t surf = { .node_roles = LINK_ARM_SURFACE };
    arm_run(&surf, 0u);
    CHECK_EQ(bench_pair_arm(&p, &k_thr, &L, &N, T0 + 1000u, &A), PAIR_OK);
    CHECK(A.srv_safe && !A.power_off);
    CHECK_EQ(A.pw_off, 0u);
}

TEST_CASE(a_local_arm_refused_switches_off_the_power_of_the_run_before)
{
    /* The node held ARMED with the rail and S3 on; a run of both takes no
     * card and asks the local arm, which is refused. */
    setup(1000u);
    arm_rail(0u);
    CHECK_EQ(bench_pair_arm(&p, &k_both, &L, &N, T0 + 1000u, &A), PAIR_OK);
    CHECK(A.local_arm && !A.srv_arm);
    CHECK_EQ(bench_pair_state(&p), PAIR_LOCAL);
    step(1005u);
    CHECK(A.srv_safe && A.refused);
    CHECK_EQ(p.why, PAIR_LOCAL_REFUSED);
    /* SRV_SAFE writes ARM 0 and leaves the rail: the OFF goes with it. */
    CHECK(A.power_off);
    CHECK_EQ(A.pw_off, RAIL_S3);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    bench_pair_disarm(&p, &L, &N, T0 + 1010u, &A);
    CHECK(!A.power_off);
    /* Nothing switched on: SRV_SAFE alone. */
    setup(1000u);
    arm_run(&k_both, 0u);
    step(205u);
    CHECK(A.srv_safe && A.refused && !A.power_off);
}

TEST_CASE(a_disarm_sends_its_off_once)
{
    setup(1000u);
    arm_rail(0u);
    bench_pair_disarm(&p, &L, &N, T0 + 1000u, &A);
    CHECK(A.srv_safe && A.power_off);
    CHECK_EQ(A.pw_off, RAIL_S3);
    bench_pair_disarm(&p, &L, &N, T0 + 1005u, &A);
    CHECK(!A.power_off);
}

TEST_CASE(the_next_arm_switches_its_power_on_after_every_end)
{
    /* After each end the node has switched its power off: an ARM that
     * remembers the old ON would skip its own. */
    enum { END_DISARM, END_ERROR, END_LOST, END_DOWN, END_COUNT };
    for (int k = 0; k < END_COUNT; ++k) {
        setup(1000u);
        arm_rail(0u);
        switch (k) {
        case END_DISARM:
            bench_pair_disarm(&p, &L, &N, T0 + 1000u, &A);
            break;
        case END_ERROR:
            N.events = PAIR_EV_IOMCU_LOST;
            frame(PAIR_NARM_ARMED, 1000u);
            CHECK_EQ(p.err, PAIR_ERR_IOMCU);
            break;
        case END_LOST:
            bench_pair_lost(&p, T0 + 1000u);
            break;
        default:
            N.up = false;
            step(1000u);
            N.up = true;
            break;
        }
        CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
        node_off(1100u);
        arm_rail(3000u);
        CHECK(!A.error);
    }
}

TEST_CASE(a_second_on_waits_for_its_own_acknowledge)
{
    setup(1000u);
    arm_rail(0u);
    /* The same roles with S4 too: no card, one more ON. */
    pair_need_t more = k_rail;
    more.ports = 0x000Cu;
    CHECK_EQ(bench_pair_arm(&p, &more, &L, &N, T0 + 9000u, &A), PAIR_OK);
    CHECK(A.power_on && !A.srv_arm);
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    step(9999u);
    CHECK(!A.error);
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    step(10000u);                    /* 1000ms with no acknowledge */
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_RUN_LATE);
}

TEST_CASE(a_node_that_reports_no_rail_state_is_judged_by_its_rail_bit)
{
    setup(1000u);
    arm_run(&k_rail, 0u);
    ++N.pw_acks;
    N.port_on = 0x0004u;
    frame(PAIR_NARM_ARMED, 300u);
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    N.rail = true;                   /* pw_state PAIR_PW_STATE_NONE */
    frame(PAIR_NARM_ARMED, 400u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
}

/* ---- SRV_SAFE closes what is open on the node ---- */

TEST_CASE(a_lost_node_or_a_stop_closes_the_accept_card)
{
    for (int stop = 0; stop < 2; ++stop) {
        setup(1000u);
        N.accepted = false;
        CHECK_EQ(bench_pair_accept(&p, &L, &N, T0, &A), PAIR_OK);
        CHECK_EQ(bench_pair_state(&p), PAIR_ACCEPT);
        if (stop != 0) {
            L.stops = 1u;
            L.stopped = true;
        } else {
            N.up = false;
        }
        step(500u);
        CHECK(A.srv_safe);
        CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
        CHECK_EQ(p.why, stop != 0 ? PAIR_CARD_STOP : PAIR_CARD_LOST);
        CHECK(A.refused == (stop == 0));
    }
    /* A STOP with no card open: the SRV_STOP is the controller's. */
    setup(1000u);
    L.stops = 1u;
    step(100u);
    CHECK(!A.srv_safe);
}

TEST_CASE(a_disarm_sends_srv_safe_for_a_card_the_pair_did_not_open)
{
    const struct { uint8_t arm; bool accept; bool safe; } k[] = {
        { PAIR_NARM_SAFE, false, false },
        { PAIR_NARM_ASK, false, true },
        { PAIR_NARM_SWITCHING, false, true },
        { PAIR_NARM_ARMED, false, true },
        { PAIR_NARM_SAFE, true, true },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        setup(1000u);
        N.arm = k[i].arm;
        N.accept_ask = k[i].accept;
        bench_pair_disarm(&p, &L, &N, T0 + 100u, &A);
        CHECK(A.srv_safe == k[i].safe);
        /* The band shows a card on the node, whoever opened it. */
        const bool card = k[i].accept || k[i].arm == PAIR_NARM_ASK;
        CHECK((bench_pair_chip(&p, &L, &N) == PAIR_CHIP_CONFIRM) == card);
    }
}

TEST_CASE(the_chip_asks_for_the_accept_before_the_node_shows_its_card)
{
    setup(1000u);
    N.accepted = false;
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0, &A), PAIR_OK);
    CHECK(!N.accept_ask);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_CONFIRM);
}

TEST_CASE(a_local_safe_takes_the_node_during_the_whole_sequence)
{
    setup(1000u);
    CHECK(!bench_pair_local_safe(&p, &L));          /* IDLE */
    CHECK_EQ(bench_pair_arm(&p, &k_both, &L, &N, T0, &A), PAIR_OK);
    CHECK(bench_pair_local_safe(&p, &L));           /* CARD */
    frame(PAIR_NARM_ARMED, 200u);
    CHECK_EQ(bench_pair_state(&p), PAIR_LOCAL);
    CHECK(bench_pair_local_safe(&p, &L));
    L.armed = true;
    step(300u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    /* A run that armed both holds the node for it, the local bench SAFE. */
    L.armed = false;
    CHECK(bench_pair_local_safe(&p, &L));
    setup(1000u);
    arm_run(&k_rail, 0u);
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    CHECK(bench_pair_local_safe(&p, &L));
    /* The accept card arms nothing. */
    setup(1000u);
    N.accepted = false;
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0, &A), PAIR_OK);
    CHECK(!bench_pair_local_safe(&p, &L));
}

/* ---- Errors in the middle of the sequence ---- */

TEST_CASE(a_node_that_leaves_armed_in_local_or_power_is_an_error)
{
    setup(1000u);
    arm_run(&k_both, 0u);
    CHECK_EQ(bench_pair_state(&p), PAIR_LOCAL);
    L.arming = true;
    frame(PAIR_NARM_SAFE, 300u);
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_LEFT);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    setup(1000u);
    arm_run(&k_rail, 0u);
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    frame(PAIR_NARM_SAFE, 300u);
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_LEFT);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
}

TEST_CASE(a_node_down_in_local_or_power_ends_the_sequence)
{
    for (int k = 0; k < 2; ++k) {
        setup(1000u);
        arm_run(k == 0 ? &k_both : &k_rail, 0u);
        CHECK_EQ(bench_pair_state(&p), k == 0 ? PAIR_LOCAL : PAIR_POWER);
        L.arming = k == 0;
        N.up = false;
        step(700u);
        CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
        /* The local arm that ends now asks no power. */
        L.arming = false;
        L.armed = k == 0;
        step(705u);
        CHECK(!A.power_on);
    }
}

TEST_CASE(an_error_names_its_own_kind_and_a_loss_shows_node_lost)
{
    const struct { uint8_t ev; pair_err_t err; bool lost; } k[] = {
        { PAIR_EV_STOP, PAIR_ERR_NODE_STOP, false },
        { PAIR_EV_KA_LOST, PAIR_ERR_NODE_LOST, true },
        { PAIR_EV_IOMCU_LOST, PAIR_ERR_IOMCU, false },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        setup(1000u);
        /* An error with a reason first: the next one carries none. */
        arm_node(0u);
        N.events = PAIR_EV_ARM_FAILED;
        N.arm_why = 8u;
        frame(PAIR_NARM_ARMED, 3000u);
        CHECK_EQ(p.err_why, 8u);
        node_off(4500u);
        arm_node(5000u);
        N.events = k[i].ev;
        frame(PAIR_NARM_ARMED, 8000u);
        CHECK_EQ(bench_pair_errors(&p), 2u);
        CHECK_EQ(p.err, k[i].err);
        CHECK_EQ(p.err_why, 0u);
        node_off(8100u);
        L.stopped = true;
        CHECK_EQ(bench_pair_chip(&p, &L, &N),
                 k[i].lost ? PAIR_CHIP_LOST : PAIR_CHIP_NONE);
    }
}

TEST_CASE(node_lost_ends_1000ms_after_the_loss_with_the_stop_reset)
{
    setup(1000u);
    bench_pair_lost(&p, T0 + 100u);
    step(1099u);
    CHECK(p.lost);
    step(1100u);
    CHECK(!p.lost);
}

/* ---- One episode, one error ---- */

TEST_CASE(a_new_error_counts_once_the_node_was_uninvolved)
{
    /* No STOP of the panel in between: the node's own SAFE ends it. */
    setup(1000u);
    frame(PAIR_NARM_ARMED, 100u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    frame(PAIR_NARM_ARMED, 1200u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    frame(PAIR_NARM_SAFE, 1300u);
    frame(PAIR_NARM_ARMED, 1400u);
    CHECK_EQ(bench_pair_errors(&p), 2u);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
}

TEST_CASE(an_arm_after_an_error_with_the_rail_still_on_takes_the_next_error)
{
    /* The rail keeps the node involved, so only the ARM ends the episode. */
    setup(1000u);
    N.rail = true;
    N.events = PAIR_EV_IOMCU_LOST;
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    N.events = 0u;
    frame(PAIR_NARM_SAFE, 200u);
    arm_node(300u);
    frame(PAIR_NARM_SAFE, 3000u);
    CHECK(A.error);
    CHECK_EQ(bench_pair_errors(&p), 2u);
    CHECK_EQ(p.err, PAIR_ERR_LEFT);
}

TEST_CASE(a_loss_the_controller_counted_is_not_counted_again)
{
    setup(1000u);
    arm_node(0u);
    bench_pair_lost(&p, T0 + 3000u);
    N.events = PAIR_EV_IOMCU_LOST;
    frame(PAIR_NARM_ARMED, 3100u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
}

/* ---- The panel's own STOP and what settles ---- */

TEST_CASE(a_stop_on_the_node_is_the_panel_s_own_for_999ms)
{
    for (uint32_t late = 0u; late < 2u; ++late) {
        setup(1000u);
        N.rail = true;                    /* involved */
        frame(PAIR_NARM_SAFE, 50u);
        L.stops = 1u;
        step(100u);
        N.events = PAIR_EV_STOP;
        frame(PAIR_NARM_SAFE, 1099u + late);
        CHECK_EQ(bench_pair_errors(&p), late);
        CHECK_EQ(p.err, late != 0u ? PAIR_ERR_NODE_STOP : PAIR_ERR_NONE);
    }
}

TEST_CASE(an_arm_ends_the_settle_of_the_stop_before_it)
{
    setup(1000u);
    L.stops = 1u;
    step(100u);
    arm_run(&k_node, 200u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    /* 500ms after the panel's STOP, on an ARM taken since: the node's. */
    N.events = PAIR_EV_STOP;
    frame(PAIR_NARM_ARMED, 600u);
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_NODE_STOP);
}

/* ---- The first look at the node ---- */

/**
 * @brief A pair that takes its first look at N and L as they stand.
 * @param ms The pass's time after T0.
 */
static void first_look(uint32_t ms)
{
    bench_pair_init(&p);
    step(ms);
}

TEST_CASE(the_first_look_takes_the_counts_and_judges_nothing)
{
    /* The panel's stops before the pair ran are no stop now: an unasked
     * ARMED is not excused as settling. */
    setup(1000u);
    L.stops = 7u;
    first_look(0u);
    frame(PAIR_NARM_ARMED, 100u);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
    /* A frame that came before the first look is not a new one. */
    setup(1000u);
    N.arm = PAIR_NARM_ARMED;
    first_look(0u);
    CHECK(!A.error && !A.srv_safe);
    frame(PAIR_NARM_ARMED, 100u);
    CHECK(A.error && A.srv_safe);
}

TEST_CASE(what_stood_at_the_first_look_is_no_new_error)
{
    setup(1000u);
    N.rail = true;
    N.tripped = 0x0004u;
    first_look(0u);
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
    N.tripped = 0x000Cu;                 /* S4 trips beside S3 */
    frame(PAIR_NARM_SAFE, 200u);
    CHECK_EQ(p.err, PAIR_ERR_TRIP);
    setup(1000u);
    N.rail = true;
    N.pw_state = PAIR_PW_STATE_FAULT;
    first_look(0u);
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
}

TEST_CASE(what_the_first_look_saw_live_or_linked_counts_for_the_next_frame)
{
    /* The rail on at the first look, off in the frame that names the loss:
     * the node was involved. */
    setup(1000u);
    N.rail = true;
    first_look(0u);
    N.rail = false;
    N.events = PAIR_EV_IOMCU_LOST;
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(p.err, PAIR_ERR_IOMCU);
    /* LINKED at the first look, STOPPED by its field alone. */
    setup(1000u);
    N.rail = true;
    N.panel = PAIR_NPANEL_STOPPED;
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(p.err, PAIR_ERR_NODE_STOP);
}

/* ---- What the last frame showed ---- */

TEST_CASE(a_latch_after_the_link_came_up_is_an_error)
{
    setup(1000u);
    N.panel = PAIR_NPANEL_NONE;
    first_look(0u);
    N.rail = true;
    N.panel = PAIR_NPANEL_LINKED;
    frame(PAIR_NARM_SAFE, 100u);
    N.panel = PAIR_NPANEL_STOPPED;
    frame(PAIR_NARM_SAFE, 200u);
    CHECK_EQ(p.err, PAIR_ERR_NODE_STOP);
}

TEST_CASE(a_bit_seen_while_the_node_was_idle_is_no_error_once_it_is_live)
{
    /* TRIPPED, STATE FAULT and the throttle's age-out, seen SAFE with
     * every output off, then the rail on. */
    for (int k = 0; k < 3; ++k) {
        setup(1000u);
        N.tripped = k == 0 ? 0x0004u : 0u;
        N.pw_state = k == 1 ? PAIR_PW_STATE_FAULT : PAIR_PW_STATE_NONE;
        N.thr_aged = k == 2;
        frame(PAIR_NARM_SAFE, 100u);
        N.rail = true;
        frame(PAIR_NARM_SAFE, 200u);
        CHECK_EQ(bench_pair_errors(&p), 0u);
    }
    /* A FAULTS bit of the SAFE node, still set while it is ARMED. */
    setup(1000u);
    N.faults = 0x0001u;
    arm_node(100u);
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
    N.faults = 0x0003u;
    frame(PAIR_NARM_ARMED, 3100u);
    CHECK_EQ(p.err, PAIR_ERR_FAULT);
}

TEST_CASE(a_node_that_was_down_is_judged_afresh)
{
    /* The rail was on before the loss; the node is back SAFE and off. */
    setup(1000u);
    N.rail = true;
    frame(PAIR_NARM_SAFE, 100u);
    N.up = false;
    step(700u);
    N.up = true;
    N.rail = false;
    N.events = PAIR_EV_IOMCU_LOST;
    frame(PAIR_NARM_SAFE, 900u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
    /* A latch the node comes back with was taken while it was away. */
    setup(1000u);
    N.up = false;
    step(700u);
    N.up = true;
    N.rail = true;
    N.panel = PAIR_NPANEL_STOPPED;
    frame(PAIR_NARM_SAFE, 900u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
}

TEST_CASE(a_frame_is_judged_once)
{
    setup(1000u);
    arm_node(0u);
    bench_pair_disarm(&p, &L, &N, T0 + 3000u, &A);
    frame(PAIR_NARM_ARMED, 3100u);
    /* The settle ends with no newer frame: nothing says it still drives. */
    step(4100u);
    CHECK(!A.error && !A.srv_safe);
    frame(PAIR_NARM_ARMED, 4110u);
    CHECK(A.error && A.srv_safe);
}

/* ---- The card counts from a SAFE of its own ---- */

TEST_CASE(the_card_takes_a_safe_or_a_waiting_card_as_its_start)
{
    /* The frame the ARM was judged on: SAFE or ASK, not SWITCHING. */
    const struct { uint8_t arm; pair_state_t st; } k[] = {
        { PAIR_NARM_SAFE, PAIR_ARMED },
        { PAIR_NARM_ASK, PAIR_ARMED },
        { PAIR_NARM_SWITCHING, PAIR_CARD },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        setup(1000u);
        N.arm = k[i].arm;
        CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
        frame(PAIR_NARM_ARMED, 100u);
        CHECK_EQ(bench_pair_state(&p), k[i].st);
        /* A frame of the wait, after a role change. */
        setup(1000u);
        arm_run(&k_both, 0u);
        L.armed = true;
        step(300u);
        L.armed = false;
        CHECK_EQ(bench_pair_arm(&p, &k_thr, &L, &N, T0 + 400u, &A), PAIR_OK);
        frame(k[i].arm, 500u);
        frame(PAIR_NARM_ARMED, 600u);
        CHECK_EQ(bench_pair_state(&p), k[i].st);
    }
}

TEST_CASE(a_role_change_takes_no_safe_read_before_its_srv_safe)
{
    setup(1000u);
    arm_run(&(const pair_need_t){ .node_roles = LINK_ARM_SURFACE }, 0u);
    /* A SAFE the pair has not judged yet when the ARM comes. */
    N.arm = PAIR_NARM_SAFE;
    CHECK_EQ(bench_pair_arm(&p, &k_thr, &L, &N, T0 + 1000u, &A), PAIR_OK);
    CHECK(A.srv_safe && A.srv_arm);
    frame(PAIR_NARM_ARMED, 1100u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
}

TEST_CASE(a_latch_ends_the_card_only_after_the_card_saw_the_link)
{
    /* STOPPED by its field alone, the event's frame lost. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    N.panel = PAIR_NPANEL_STOPPED;
    frame(PAIR_NARM_ASK, 200u);
    CHECK(A.srv_safe && A.refused);
    CHECK_EQ(p.why, PAIR_CARD_END);
    /* The next card opens on the latched node, which its hold ends. */
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 1000u, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 1100u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    CHECK(!A.srv_safe && !A.refused);
}

/* ---- The channel stream's gaps ---- */

/** @brief A measuring run on the node, no power. */
static const pair_need_t k_measure = { .node_roles = LINK_ARM_SURFACE,
                                       .measure = true };

/**
 * @brief One pass with the channel packet at an age.
 * @param age The packet's age, ms.
 * @param ms  The pass's time after T0.
 */
static void gap(uint32_t age, uint32_t ms)
{
    N.win_age_ms = age;
    step(ms);
}

TEST_CASE(one_gap_is_one_gap_however_many_passes_see_it)
{
    setup(1000u);
    arm_run(&k_measure, 0u);
    gap(150u, 1000u);
    gap(155u, 1005u);
    gap(299u, 1149u);
    CHECK_EQ(bench_pair_lates(&p), 1u);
    CHECK(!A.error);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
}

TEST_CASE(a_stream_stale_at_300ms_is_the_controller_s_error_not_a_late_gap)
{
    setup(1000u);
    arm_run(&k_measure, 0u);
    gap(299u, 1000u);
    CHECK_EQ(bench_pair_lates(&p), 1u);
    setup(1000u);
    arm_run(&k_measure, 0u);
    gap(300u, 1000u);
    CHECK_EQ(bench_pair_lates(&p), 0u);
    /* Still late when a packet came: the same gap. */
    gap(200u, 1005u);
    CHECK_EQ(bench_pair_lates(&p), 0u);
}

TEST_CASE(a_stream_switched_off_and_on_ends_the_gap)
{
    setup(1000u);
    arm_run(&k_measure, 0u);
    gap(150u, 1000u);
    N.win_on = false;
    step(1005u);
    N.win_on = true;
    gap(150u, 1010u);
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_WIN_LATE);
}

TEST_CASE(a_new_run_on_the_held_node_has_its_own_need_and_its_own_gap)
{
    /* ARM NODE does not measure; the run taken on it does. */
    setup(1000u);
    arm_node(0u);
    CHECK_EQ(bench_pair_arm(&p, &k_measure, &L, &N, T0 + 3000u, &A), PAIR_OK);
    CHECK(!A.srv_arm);
    gap(150u, 3100u);
    CHECK_EQ(bench_pair_lates(&p), 1u);
    /* A run after it, within 10000ms and in the same gap: one rides. */
    CHECK_EQ(bench_pair_arm(&p, &k_measure, &L, &N, T0 + 3200u, &A), PAIR_OK);
    gap(160u, 3205u);
    CHECK(!A.error);
    CHECK_EQ(bench_pair_lates(&p), 2u);
}

/* ---- The batch ---- */

TEST_CASE(a_batch_keeps_accept_and_on_and_drops_both_at_a_safe)
{
    pair_act_t b = { 0 };
    const pair_act_t accept = { .srv_accept = true };
    const pair_act_t on = { .power_on = true, .pw_on = 0x0003u };
    const pair_act_t off2 = { .power_off = true, .pw_off = 0x0002u };
    const pair_act_t off1 = { .power_off = true, .pw_off = 0x0001u };
    const pair_act_t safe = { .srv_safe = true };
    bench_pair_merge(&b, &accept);
    CHECK(b.srv_accept);
    bench_pair_merge(&b, &on);
    CHECK(b.srv_accept && b.power_on);
    /* S2 off: S1's ON stays.  S1 off too: no ON is left. */
    bench_pair_merge(&b, &off2);
    CHECK(b.power_on);
    CHECK_EQ(b.pw_on, 0x0001u);
    bench_pair_merge(&b, &off1);
    CHECK(!b.power_on && b.power_off);
    CHECK_EQ(b.pw_on, 0u);
    CHECK_EQ(b.pw_off, 0x0003u);
    bench_pair_merge(&b, &safe);
    CHECK(b.srv_safe && !b.srv_accept && b.power_off);
}

int main(void)
{
    RUN(a_role_change_switches_off_the_power_the_last_arm_switched_on);
    RUN(a_local_arm_refused_switches_off_the_power_of_the_run_before);
    RUN(a_disarm_sends_its_off_once);
    RUN(the_next_arm_switches_its_power_on_after_every_end);
    RUN(a_second_on_waits_for_its_own_acknowledge);
    RUN(a_node_that_reports_no_rail_state_is_judged_by_its_rail_bit);
    RUN(a_lost_node_or_a_stop_closes_the_accept_card);
    RUN(a_disarm_sends_srv_safe_for_a_card_the_pair_did_not_open);
    RUN(the_chip_asks_for_the_accept_before_the_node_shows_its_card);
    RUN(a_local_safe_takes_the_node_during_the_whole_sequence);
    RUN(a_node_that_leaves_armed_in_local_or_power_is_an_error);
    RUN(a_node_down_in_local_or_power_ends_the_sequence);
    RUN(an_error_names_its_own_kind_and_a_loss_shows_node_lost);
    RUN(node_lost_ends_1000ms_after_the_loss_with_the_stop_reset);
    RUN(a_new_error_counts_once_the_node_was_uninvolved);
    RUN(an_arm_after_an_error_with_the_rail_still_on_takes_the_next_error);
    RUN(a_loss_the_controller_counted_is_not_counted_again);
    RUN(a_stop_on_the_node_is_the_panel_s_own_for_999ms);
    RUN(an_arm_ends_the_settle_of_the_stop_before_it);
    RUN(the_first_look_takes_the_counts_and_judges_nothing);
    RUN(what_stood_at_the_first_look_is_no_new_error);
    RUN(what_the_first_look_saw_live_or_linked_counts_for_the_next_frame);
    RUN(a_latch_after_the_link_came_up_is_an_error);
    RUN(a_bit_seen_while_the_node_was_idle_is_no_error_once_it_is_live);
    RUN(a_node_that_was_down_is_judged_afresh);
    RUN(a_frame_is_judged_once);
    RUN(the_card_takes_a_safe_or_a_waiting_card_as_its_start);
    RUN(a_role_change_takes_no_safe_read_before_its_srv_safe);
    RUN(a_latch_ends_the_card_only_after_the_card_saw_the_link);
    RUN(one_gap_is_one_gap_however_many_passes_see_it);
    RUN(a_stream_stale_at_300ms_is_the_controller_s_error_not_a_late_gap);
    RUN(a_stream_switched_off_and_on_ends_the_gap);
    RUN(a_new_run_on_the_held_node_has_its_own_need_and_its_own_gap);
    RUN(a_batch_keeps_accept_and_on_and_drops_both_at_a_safe);
    return test_summary("bench_pair_acts");
}
