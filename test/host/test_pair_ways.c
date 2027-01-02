/**
 * @file
 * @brief The way out of a servo node error, held to what the bench accepts
 *         next: every error of the pair (bench_pair.c), taken as the panel's
 *         control task takes it (error_sites_remote(), arming_stop()), refuses
 *         ARM until STOP is pressed and then held for 2s.
 *
 * follow() reads the steps out of the error's text, in English and in German,
 * and does them in the order they stand there: the presses on STOP through
 * stop_hold.c and stop_latch.c, ARM through bench_pair.c.  A text is right
 * when its last step is accepted.  A refusal without an error latches nothing,
 * and its text asks for ARM again. The band's lines for the errors that are
 * not the pair's, TEST's ends that latch and a stop of the panel's own IOmcu
 * are followed the same way.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "arming.h"
#include "bench_pair_rig.h"
#include "error_sites.h"
#include "link_pages_control.h"
#include "rcnode.h"
#include "srv_pair.h"
#include "stop_hold.h"
#include "stop_latch.h"
#include "ui_text.h"

/** @brief Both languages of the table. */
static const ui_lang_t k_langs[] = { UI_LANG_EN, UI_LANG_DE };

static arming_t a;           /**< the panel's arming policy */
static error_watch_t watch;  /**< the errors the control task has taken */
static stop_latch_t latch;   /**< the reset of an operator's STOP */
static uint32_t clk;         /**< the time after T0, ms */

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
    stop_latch_init(&latch, NULL);
    stop_hold_reset();
    clk = 6000u;
}

/** @brief stop_latch_io_t.resume, as panel_stop.c has it. */
static void io_resume(void *ctx)
{
    (void)ctx;
    arming_stop_release(&a);
}

/**
 * @brief One contact on STOP: applied at the press, then held.
 * @param ms How long it stays on the button.
 */
static void on_stop(uint32_t ms)
{
    static const stop_latch_io_t k_io = { .resume = io_resume };
    const bool latched = arming_held(&a);   /* TOUCH_FLAG_STOP_LATCHED */
    const uint32_t down = T0 + clk;
    arming_stop_pressed(&a);
    stop_hold_press(latched);
    for (uint32_t t = 0u; t < ms + 1000u; t += 20u) {
        clk += 20u;
        if (t < ms) {
            (void)stop_hold_tick(0.02f, arming_held(&a), true);
        } else if (t < ms + 20u) {
            (void)stop_hold_release(NULL);
        }
        stop_latch_in_t in = {
            .now_ms = T0 + clk, .pressed = arming_pressed_count(&a),
            .press_ms = down, .held = arming_held(&a),
            .hold_done = stop_hold_take_reset(), .hold_ms = T0 + clk };
        (void)stop_latch_run(&latch, &in, &k_io);
    }
    local_from_policy();
}

/** @brief A step of a way out. */
typedef enum { WAY_PRESS, WAY_HOLD, WAY_ARM } way_t;

/** @brief The words of each step. */
static const struct {
    const char *words;
    way_t way;
} k_way[] = {
    { "PRESS STOP", WAY_PRESS },    { "Press STOP", WAY_PRESS },
    { "DRÜCKE STOP", WAY_PRESS },   { "DRÜCKE HIER STOP", WAY_PRESS },
    { "Drücke STOP", WAY_PRESS },
    { "HOLD IT 2s", WAY_HOLD },     { "hold it 2s", WAY_HOLD },
    { "HOLD STOP 2s", WAY_HOLD },   { "HALTE IHN 2s", WAY_HOLD },
    { "halte ihn 2s", WAY_HOLD },   { "HALTE STOP 2s", WAY_HOLD },
    { "THEN ARM", WAY_ARM },        { "then ARM", WAY_ARM },
    { "HOLD ARM", WAY_ARM },        { "Hold ARM", WAY_ARM },
    /* German: "SCHALTE NEU EIN" holds the first, "STOP, 2s HALTEN" the press
     * and the hold. */
    { "NEU EIN", WAY_ARM },         { "neu ein", WAY_ARM },
    { "MODULSIGNAL EIN", WAY_ARM },
    { "SCHALTE EIN", WAY_ARM },     { "NOCH EINMAL EIN", WAY_ARM },
    { "STOP, 2s", WAY_PRESS },      { "2s HALTEN", WAY_HOLD },
};

/** @brief ARM as the screen's hold ends: on the node, or on this bench.
 *  @param node On the node.  @return true when it is accepted. */
static bool arm_taken(bool node)
{
    clk += 2000u;
    if (!node) {
        arming_touch_seen(&a, T0 + clk);
        arming_request_arm(&a, T0 + clk);
        return a.arming;
    }
    local_from_policy();
    frame(PAIR_NARM_SAFE, clk);
    return bench_pair_arm(&p, &k_node, &L, &N, T0 + clk + 10u, &A) == PAIR_OK;
}

/**
 * @brief Does what a text says, step by step in its order.
 * @param t    The text.
 * @param node ARM is the node's, else this bench's.
 * @param arm  The text ends with ARM; else nothing may stand in ARM's way
 *             after its last step.
 * @return true when it names a step, every ARM in it is accepted, and it
 *         ends as @p arm says.
 */
static bool follow(const char *t, bool node, bool arm)
{
    unsigned steps = 0u;
    way_t last = WAY_PRESS;
    for (const char *at = t; *at != '\0'; ++at) {
        for (size_t i = 0u; i < sizeof(k_way) / sizeof(k_way[0]); ++i) {
            if (strncmp(at, k_way[i].words, strlen(k_way[i].words)) != 0) {
                continue;
            }
            ++steps;
            last = k_way[i].way;
            if (last == WAY_PRESS) {
                on_stop(100u);
            } else if (last == WAY_HOLD) {
                on_stop(2100u);
            } else if (!arm_taken(node)) {
                return false;
            }
        }
    }
    return steps > 0u && (last == WAY_ARM) == arm
           && (arm || arm_taken(node));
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

/**
 * @brief One error of the pair, taken, and the node well again.
 * @param e The error.  @param w ARM failed's reason, else 0.
 */
static void error_stands(unsigned e, unsigned w)
{
    fresh();
    raise_err((pair_err_t)e, (uint8_t)w);
    CHECK_EQ(p.err, (pair_err_t)e);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    taken();
    node_well(clk);
}

TEST_CASE(the_steps_of_every_errors_text_lead_to_an_accepted_arm)
{
    for (unsigned e = PAIR_ERR_NODE_STOP; e <= PAIR_ERR_THR_AGED; ++e) {
        const unsigned whys = e == PAIR_ERR_ARM_FAILED ? RCNODE_ARMWHY_MAX : 0u;
        for (unsigned w = 0u; w <= whys; ++w) {
            const ui_text_id_t t = srv_pair_err_text_why((pair_err_t)e,
                                                         (uint8_t)w);
            for (size_t l = 0u; l < 2u; ++l) {
                ui_text_set_language(k_langs[l]);
                error_stands(e, w);
                if (!follow(ui_tr(t), true, true)) {
                    T_FAIL("error %u, reason %u: \"%s\"", e, w, ui_tr(t));
                }
            }
            ui_text_set_language(UI_LANG_EN);
        }
    }
}

TEST_CASE(a_text_with_a_step_missing_or_out_of_order_does_not)
{
    static const char *const k_wrong[] = {
        "ALL OUTPUTS OFF. HOLD IT 2s, THEN ARM",
        "ALL OUTPUTS OFF. HOLD STOP 2s, THEN ARM",
        "ALL OUTPUTS OFF. PRESS STOP, THEN ARM, THEN HOLD IT 2s",
        "ALL OUTPUTS OFF. PRESS STOP, THEN ARM",
        "ALL OUTPUTS OFF. HOLD ARM AGAIN",
        "ALL OUTPUTS OFF. SWITCH ON AGAIN AND GO ON",
        "ALLES AUS. HALTE IHN 2s, DANN NEU EIN",
        "ALLES AUS. 2s HALTEN, DANN SCHALTE NEU EIN",
        "ALLES AUS. DRÜCKE STOP, DANN NEU EIN, DANN HALTE IHN 2s",
        "ALLES AUS. DRÜCKE STOP, DANN SCHALTE NEU EIN",
        "ALLES AUS. SCHALTE WIEDER EIN UND MACHE WEITER",
    };
    for (unsigned e = PAIR_ERR_NODE_STOP; e <= PAIR_ERR_THR_AGED; ++e) {
        for (size_t i = 0u; i < sizeof(k_wrong) / sizeof(k_wrong[0]); ++i) {
            error_stands(e, 0u);
            CHECK(!follow(k_wrong[i], true, true));
        }
    }
}

/* The panel's own IOmcu refused the ARM write (arming_stop_from_far_end()):
 * the next ARM of this bench lifts that latch, one of the node does not. */
TEST_CASE(a_stop_of_the_panels_own_iomcu_names_the_way_of_the_bench_and_of_the_node)
{
    for (size_t l = 0u; l < 2u; ++l) {
        ui_text_set_language(k_langs[l]);
        for (int node = 0; node < 2; ++node) {
            fresh();
            arm_node(0u);
            CHECK(srv_pair_node_live(&N, (uint8_t)bench_pair_state(&p)));
            arming_stop_from_far_end(&a);
            CHECK(arming_stopped(&a) && !arming_held(&a));
            local_from_policy();
            step(3000u);
            node_well(clk);
            CHECK(follow(ui_tr(srv_pair_far_stop_text(node != 0)), node != 0,
                         true));
        }
        /* The bench's words do not do for the node. */
        fresh();
        arming_stop_from_far_end(&a);
        node_well(clk);
        CHECK(!follow(ui_tr(srv_pair_far_stop_text(false)), true, true));
    }
    ui_text_set_language(UI_LANG_EN);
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
        /* A refused ARM asks for another: the node asks again, or after 1s. */
        CHECK(says(t, "HOLD ARM", "SCHALTE "));
        CHECK(says(t, "HOLD ARM", " EIN"));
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
    CHECK(says(TX_PAIR_LOCAL_REFUSED, "HOLD ARM", "SCHALTE NOCH EINMAL EIN"));
}

/**
 * @brief A STOP latched by an error, then a text's steps.
 * @param id  The text.  @param arm As in follow().
 * @return follow()'s answer.
 */
static bool latched_follow(ui_text_id_t id, bool arm)
{
    fresh();
    arming_stop(&a);
    node_well(clk);
    return follow(ui_tr(id), true, arm);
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
    static const ui_text_id_t k_ends[] = {
        TX_SNT_END_STOP, TX_SNT_END_NSTOP, TX_SNT_END_NERR, TX_SNT_END_LATE,
        TX_SNT_END_CMD, TX_SNT_END_LEFT, TX_SNT_END_TRIP, TX_SNT_END_STALL,
        TX_SNT_END_STALL_P, TX_SNT_END_RAIL, TX_SNB_END_STOP, TX_SNB_END_LINK,
        TX_ALERT_SRV_TUN_CUT, TX_NMOT_ERR_BOND,
    };
    for (size_t l = 0u; l < 2u; ++l) {
        ui_text_set_language(k_langs[l]);
        for (size_t i = 0; i < sizeof(k_arm) / sizeof(k_arm[0]); ++i) {
            if (!latched_follow(k_arm[i], true)) {
                T_FAIL("\"%s\"", ui_tr(k_arm[i]));
            }
        }
        for (size_t i = 0; i < sizeof(k_ends) / sizeof(k_ends[0]); ++i) {
            if (!latched_follow(k_ends[i], false)) {
                T_FAIL("\"%s\"", ui_tr(k_ends[i]));
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK(says(TX_ALERT_SRV_TUN_CUT, "THEN CONNECT", "DANN VERBINDEN"));
}

int main(void)
{
    RUN(the_steps_of_every_errors_text_lead_to_an_accepted_arm);
    RUN(a_text_with_a_step_missing_or_out_of_order_does_not);
    RUN(a_stop_of_the_panels_own_iomcu_names_the_way_of_the_bench_and_of_the_node);
    RUN(a_refusal_latches_nothing_and_its_text_asks_for_arm_again);
    RUN(the_other_errors_of_the_node_ask_for_the_reset_first);
    return test_summary("pair_ways");
}
