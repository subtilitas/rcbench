/*
 * The way out of a servo node error, held to what the bench accepts next:
 * every error of the pair (bench_pair.c), taken as the panel's control task
 * takes it (error_sites_remote(), arming_stop()), refuses ARM until STOP is
 * pressed and then held for 2s, and the error's text says that, in English
 * and in German.  A refusal without an error latches nothing, and its text
 * asks for ARM again.  The band's lines for the errors that are not the
 * pair's, and TEST's ends that latch, are held to the same words.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "arming.h"
#include "bench_pair_rig.h"
#include "error_sites.h"
#include "rcnode.h"
#include "srv_pair.h"
#include "ui_text.h"

/** @brief Both languages of the table. */
static const ui_lang_t k_langs[] = { UI_LANG_EN, UI_LANG_DE };

static arming_t a;           /**< the panel's arming policy */
static error_watch_t watch;  /**< the errors the control task has taken */

/**
 * @brief Whether a text has every one of up to 2 words.
 * @param id The text.  @param en The words in English.
 * @param de The words in German.
 * @return true when both languages do.
 */
static bool says(ui_text_id_t id, const char *en, const char *de)
{
    bool ok = true;
    for (size_t i = 0; i < 2u; ++i) {
        ui_text_set_language(k_langs[i]);
        ok = ok && strstr(ui_tr(id), i == 0u ? en : de) != NULL;
    }
    ui_text_set_language(UI_LANG_EN);
    return ok;
}

/**
 * @brief Whether a text sends to STOP, pressed and then held, before what
 *        it asks last.
 * @param id The text.  @return true when it does in both languages.
 */
static bool asks_reset(ui_text_id_t id)
{
    return (says(id, "PRESS STOP, ", "DRÜCKE STOP, ")
            || says(id, "PRESS STOP HERE, ", "DRÜCKE HIER STOP, "))
           && says(id, "HOLD ", "HALTE IHN 2s") && says(id, " 2s", " 2s");
}

/** @brief The local bench as panel_pair.c reads it from the policy. */
static void local_from_policy(void)
{
    L.stopped = arming_stopped(&a);
    L.latched = arming_stopped(&a);
    L.stops = arming_stop_count(&a);
}

/** @brief A pair and a policy that have seen nothing yet. */
static void fresh(void)
{
    setup(1000u);
    arming_init(&a, T0, 0u);
    memset(&watch, 0, sizeof watch);
}

/** @brief A run on the node with the rail and S3, or a measuring one, to
 *         ARMED. */
static void run_to(const pair_need_t *need)
{
    CHECK_EQ(bench_pair_arm(&p, need, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2200u);
    ++N.pw_acks;
    step(2300u);
}

/**
 * @brief Raises one error of the pair the way the node reports it.
 * @param err The error.  @param why ARM failed's reason, else 0.
 */
static void raise_err(pair_err_t err, uint8_t why)
{
    static const pair_need_t k_power = { .node_roles = LINK_ARM_SURFACE,
                                         .board4 = true, .rail_mv = 6000u,
                                         .ports = 0x0004u };
    static const pair_need_t k_gaps = { .node_roles = LINK_ARM_SURFACE,
                                        .measure = true };
    uint8_t arm = PAIR_NARM_ARMED;
    switch (err) {
    case PAIR_ERR_UNASKED:
        frame(PAIR_NARM_ARMED, 5000u);
        return;
    case PAIR_ERR_RUN_LATE:
        run_to(&k_power);
        step(2300u + 3000u);
        return;
    case PAIR_ERR_POWER_OFF:
        run_to(&k_power);
        N.rail = true;
        N.port_on = 0x0004u;
        frame(PAIR_NARM_ARMED, 2400u);
        CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
        N.port_on = 0u;
        frame(PAIR_NARM_ARMED, 3000u);
        return;
    case PAIR_ERR_WIN_LATE:
        run_to(&k_gaps);
        for (uint32_t i = 0; i < 2u; ++i) {
            N.win_age_ms = 200u;
            step(3000u + 100u * i);
            N.win_age_ms = 10u;
            step(3050u + 100u * i);
        }
        return;
    default:
        break;
    }
    arm_node(0u);
    switch (err) {
    case PAIR_ERR_NODE_STOP:
        N.events = PAIR_EV_STOP;
        arm = PAIR_NARM_SAFE;
        break;
    case PAIR_ERR_NODE_LOST:
        N.events = PAIR_EV_KA_LOST;
        arm = PAIR_NARM_SAFE;
        break;
    case PAIR_ERR_IOMCU:
        N.events = PAIR_EV_IOMCU_LOST;
        break;
    case PAIR_ERR_ARM_FAILED:
        N.events = PAIR_EV_ARM_FAILED;
        N.arm_why = why;
        break;
    case PAIR_ERR_LEFT:
        arm = PAIR_NARM_SAFE;
        break;
    case PAIR_ERR_TRIP:
        N.tripped = 0x0001u;
        break;
    case PAIR_ERR_FAULT:
        N.faults = 0x0001u;
        break;
    case PAIR_ERR_STALL:
        N.events = PAIR_EV_STALL;
        arm = PAIR_NARM_SAFE;
        break;
    case PAIR_ERR_THR_AGED:
        N.thr_aged = true;
        break;
    default:
        break;
    }
    frame(arm, 3000u);
    N.events = 0u;
}

/**
 * @brief The node well again and SAFE, as its next frame shows it.
 * @param ms The frame's time after T0.
 */
static void node_well(uint32_t ms)
{
    N.tripped = 0u;
    N.faults = 0u;
    N.thr_aged = false;
    N.arm_why = 0u;
    N.rail = false;
    N.port_on = 0u;
    N.win_age_ms = 10u;
    frame(PAIR_NARM_SAFE, ms);
}

/** @brief The control task takes the error: srv_faults_follow()'s rule. */
static void taken(void)
{
    const error_bench_t bench = { 0 };
    const error_remote_t r = error_sites_remote(&watch, bench_pair_errors(&p),
                                                &bench);
    CHECK(r.stop);
    if (r.stop) {
        arming_stop(&a);
    }
    local_from_policy();
}

TEST_CASE(after_every_error_arm_needs_stop_pressed_and_held_and_the_text_says_so)
{
    for (unsigned e = PAIR_ERR_NODE_STOP; e <= PAIR_ERR_THR_AGED; ++e) {
        const bool failed = e == PAIR_ERR_ARM_FAILED;
        for (unsigned w = 0u; w <= (failed ? RCNODE_ARMWHY_MAX : 0u); ++w) {
            fresh();
            raise_err((pair_err_t)e, (uint8_t)w);
            CHECK_EQ(p.err, (pair_err_t)e);
            CHECK_EQ(bench_pair_errors(&p), 1u);
            taken();
            node_well(6000u);
            /* The hold the text could ask for by itself is refused, and
             * STOP's reset takes a hold only over a pressed STOP. */
            CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 7000u, &A),
                     PAIR_STOPPED);
            CHECK(!arming_held(&a));
            arming_stop_pressed(&a);
            CHECK(arming_held(&a));
            local_from_policy();
            step(7100u);
            CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 7200u, &A),
                     PAIR_STOPPED);
            arming_stop_release(&a);
            local_from_policy();
            step(7300u);
            node_well(9000u);
            CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 9100u, &A),
                     PAIR_OK);

            const ui_text_id_t t = srv_pair_err_text_why((pair_err_t)e,
                                                         (uint8_t)w);
            CHECK(!says(t, "HOLD ARM", "HALTE ARM"));
            /* These send to the node or to its faults first. */
            const bool node_first = e == PAIR_ERR_IOMCU || e == PAIR_ERR_FAULT
                                    || (failed
                                        && (w == RCNODE_ARMWHY_NO_IOMCU
                                            || w == RCNODE_ARMWHY_ROLES
                                            || w == RCNODE_ARMWHY_NACK));
            if (!node_first) {
                CHECK(asks_reset(t));
                CHECK(says(t, "THEN ARM", "DANN ARM"));
            }
        }
    }
}

TEST_CASE(a_refusal_latches_nothing_and_its_text_asks_for_arm_again)
{
    /* The node ended its card with ARM failed: no error, no STOP. */
    static const uint8_t k_again[] = { RCNODE_ARMWHY_NO_PANEL,
                                       RCNODE_ARMWHY_OFF_OWED,
                                       RCNODE_ARMWHY_BUSY,
                                       RCNODE_ARMWHY_WAIT };
    for (size_t i = 0; i < sizeof(k_again); ++i) {
        fresh();
        CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
        N.events = PAIR_EV_ARM_FAILED;
        N.arm_why = k_again[i];
        frame(PAIR_NARM_SAFE, 400u);
        N.events = 0u;
        CHECK_EQ(p.why, PAIR_CARD_END);
        CHECK_EQ(bench_pair_errors(&p), 0u);
        CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 500u, &A), PAIR_OK);
        const ui_text_id_t t = srv_pair_why_text_arm(PAIR_CARD_END,
                                                     k_again[i]);
        CHECK(says(t, "HOLD ARM", "HALTE ARM"));
        CHECK(!says(t, "STOP", "STOP"));
    }
    /* The local arm refused after the node's ARMED. */
    static const pair_need_t k_both = { .node_roles = LINK_ARM_SURFACE,
                                        .local_roles = 1u };
    fresh();
    CHECK_EQ(bench_pair_arm(&p, &k_both, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2200u);
    CHECK(A.local_arm);
    arming_request_arm(&a, T0 + 2200u);
    L.arming = true;
    step(2210u);
    arming_refused(&a);
    L.arming = false;
    local_from_policy();
    step(2300u);
    CHECK_EQ(p.why, PAIR_LOCAL_REFUSED);
    node_well(4000u);
    CHECK_EQ(bench_pair_arm(&p, &k_both, &L, &N, T0 + 4100u, &A), PAIR_OK);
    CHECK(says(TX_PAIR_LOCAL_REFUSED, "HOLD ARM", "HALTE ARM"));
}

TEST_CASE(the_other_errors_of_the_node_ask_for_the_reset_first)
{
    /* Counted by panel_srv_errors(): each new one is error_sites_remote()'s
     * stop. */
    static const ui_text_id_t k_arm[] = {
        TX_ALERT_SRV_LOST, TX_ALERT_SRV_CMD_GAP, TX_NMOT_ERR_STALE,
        TX_NMOT_ERR_GONE, TX_NMOT_ERR_REFUSED, TX_SVN_OFF_ALL,
        TX_SNODE_ARM_STOPPED,
    };
    for (size_t i = 0; i < sizeof(k_arm) / sizeof(k_arm[0]); ++i) {
        CHECK(asks_reset(k_arm[i]));
        CHECK(says(k_arm[i], "THEN ARM", "DANN ARM"));
    }
    CHECK(asks_reset(TX_ALERT_SRV_TUN_CUT));
    CHECK(says(TX_ALERT_SRV_TUN_CUT, "THEN CONNECT", "DANN VERBINDEN"));
    CHECK(asks_reset(TX_NMOT_ERR_BOND));
    static const ui_text_id_t k_ends[] = {
        TX_SNT_END_STOP, TX_SNT_END_NSTOP, TX_SNT_END_NERR, TX_SNT_END_LATE,
        TX_SNT_END_CMD, TX_SNT_END_LEFT, TX_SNT_END_TRIP, TX_SNT_END_STALL,
        TX_SNT_END_STALL_P, TX_SNT_END_RAIL, TX_SNB_END_STOP, TX_SNB_END_LINK,
    };
    for (size_t i = 0; i < sizeof(k_ends) / sizeof(k_ends[0]); ++i) {
        CHECK(asks_reset(k_ends[i]));
    }
}

int main(void)
{
    RUN(after_every_error_arm_needs_stop_pressed_and_held_and_the_text_says_so);
    RUN(a_refusal_latches_nothing_and_its_text_asks_for_arm_again);
    RUN(the_other_errors_of_the_node_ask_for_the_reset_first);
    return test_summary("pair_ways");
}
