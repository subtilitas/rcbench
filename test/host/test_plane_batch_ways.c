/**
 * @file test_plane_batch_ways.c
 * @brief The ways of a batch beside the straight one, on the simulated plane
 *        of plane_batch_run_rig.h: a servo that is not there, the wrong one
 *        and the wrong surface, a maker nobody knows, a servo left out, the
 *        card pulled out, and the power gone at every step.
 *
 * The failures this is about: a value written to a servo that is not the
 * one expected; a GO without the last result on the card; a result lost, or
 * one invented, after a power loss.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"
#include "rbmod_told.h"

#include <stdlib.h>

static plane_t g_p;
static plane_batch_data_t g_d;

/* A new batch up to the first READY. */
static void to_ready(plane_run_t run, bool writes)
{
    bp_up();
    bp_open();
    bp_start(run, writes);
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
}

/* GO on the surface shown, to its PASS. */
static void pass(void)
{
    bp_go();
    CHECK(bp_run_out());
    if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
        T_FAIL("ended %u: %s", pb.b.ended, pb.res.why);
    }
    bp_ms(300u);
}

TEST_CASE(a_hold_let_go_early_or_slid_off_starts_nothing)
{
    bp_up();
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bp_ready());
    const unsigned rises = g_p5_rises;
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    bp_ms(1900u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
    bp_ms(3000u);
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    bp_ms(500u);
    ev(20, 20, TOUCH_EVENT_MOVE, 1);
    bp_ms(3000u);
    ev(20, 20, TOUCH_EVENT_UP, 1);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK_EQ(g_p5_rises, rises);
    CHECK_EQ(ra.arms, 0u);
    /* The release of the hold that started it stops nothing. */
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTERING);
    bp_down();
}

TEST_CASE(a_servo_that_is_not_there_waits_for_a_look)
{
    bp_up();
    bp.servo[PLANE_K_AILERON_R1].dead = true;
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_LOOK);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(pb.res.code, SERVO_RUN_C_NOT_SEEN);
    CHECK(pb.b.centered[PLANE_K_AILERON_L1]);
    bp_all_off("not seen");
    CHECK(!bp_shows(PLANE_C_HOLD, 0));
    /* Again with the plug in: the rest of the row on one hold. */
    bp.servo[PLANE_K_AILERON_R1].dead = false;
    ra.fixed = false;
    bp_tap(PLANE_C_REPEAT, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_all_off("asked again");
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_down();
    /* Skipped: it is on the card, and the row goes on by a new hold. */
    bp_up();
    bp.servo[PLANE_K_AILERON_R1].dead = true;
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_center();
    bp_tap(PLANE_C_SKIP, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK_EQ(pb.b.key, PLANE_K_RUDDER_1);
    bp_all_off("skipped");
    CHECK(bp_plane(&g_p));
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_R1].state, PLANE_SKIPPED);
    bp_down();
}

/* One tap on its dot, and the servo gets no pulse. */
TEST_CASE(a_servo_left_out_is_not_driven)
{
    bp_up();
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK_STR_EQ(pb.row[0].value, "P1 P2 P3");
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    CHECK_STR_EQ(pb.row[0].value, "P1 P3");
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    CHECK_STR_EQ(pb.row[0].value, "P1 P2 P3");
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    CHECK(bp_ready());
    bp_hold();
    bool p2 = false;
    for (int i = 0; i < 2000 && pb_driven(); ++i) {
        bp_ms(20u);
        p2 = p2 || (bp_port == 1u && g_p5_page.drive);
    }
    CHECK(!p2);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(!pb.b.centered[PLANE_K_AILERON_R1]);
    CHECK(bp_plane(&g_p));
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_R1].state, PLANE_SKIPPED);
    bp_down();
}

/* The node on another surface, or turned round, in a later run: it ends
 * before a write. */
TEST_CASE(a_later_run_on_the_wrong_surface_writes_nothing)
{
    to_ready(PLANE_RUN_RUDDER_AUTO, true);
    pass();
    for (int way = 0; way < 3; ++way) {
        bp_tap(PLANE_C_REPEAT, 0);
        if (pb.b.step == PLANE_STEP_CENTER) {
            bp_clip(PLANE_K_NONE);
            bp_center();
        }
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        bp_servo_t *s = &bp.servo[PLANE_K_AILERON_L1];
        s->neg = way == 1;
        s->axis = way == 2 ? 1u : 0u;
        bp_clip(way == 0 ? PLANE_K_ELEVATOR_1 : PLANE_K_AILERON_L1);
        CHECK(bp_ready());
        const unsigned writes = g_rig.sim.n_writes;
        bp_hold();
        CHECK(bp_run_out());
        CHECK_EQ(pb.b.ended, PLANE_ENDED_MOVE);
        CHECK_EQ(g_rig.sim.n_writes, writes);
        CHECK_EQ(pb_row_now()->code, way == 0   ? PLANE_WHY_MOVE_SMALL
                                     : way == 1 ? PLANE_WHY_MOVE_WAY
                                                : PLANE_WHY_MOVE_AXIS);
        bp_all_off("the wrong surface");
        CHECK(pb.b.node_off);
        bp_ms(300u);
        CHECK(bp_plane(&g_p));
        CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_OPEN);
    }
    /* Asked anew: the node as it is now is the one that counts. */
    bp_tap(PLANE_C_FORGET, 0);
    CHECK(!plane_ctl_plane()->pos[PLANE_K_AILERON_L1].learned.known);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_down();
}

/* A node on its other axis: found by the first run, and the next surface
 * starts from it. */
TEST_CASE(a_first_run_on_the_other_axis_learns_it)
{
    bp_up();
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        bp.servo[k].axis = 1u;
    }
    bp_open();
    bp_start(PLANE_RUN_RUDDER_AUTO, true);
    bp_center();
    pass();
    CHECK_EQ(plane_ctl_plane()->pos[PLANE_K_AILERON_L1].learned.axis, 1u);
    /* The next surface starts from the axis learned. */
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK(bp_ready());
    CHECK_EQ(pb.set_axis, 1u);
    pass();
    bp_down();
}

/* Another servo than the last batch left at this position: asked before the
 * first write, every output off meanwhile. */
TEST_CASE(another_servo_is_asked_about_before_a_write)
{
    for (int take = 0; take < 3; ++take) {
        to_ready(PLANE_RUN_LIMIT_RUN, true);
        pass();
        bp_tap(PLANE_C_REPEAT, 0);
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        /* Its pulses changed since. */
        kst_image_t img = rig_servo();
        uint16_t raw = 0u;
        CHECK(kst_field_raw_from_display(KST_F_PULSE_LOWER, 10500, &raw));
        CHECK(kst_field_set(&img, KST_F_PULSE_LOWER, raw));
        memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
        const unsigned writes = g_rig.sim.n_writes;
        CHECK(bp_ready());
        bp_hold();
        for (int i = 0; i < 6000 && pb_driven() && !pb.ask; ++i) {
            bp_ms(50u);
        }
        CHECK(pb.ask);
        CHECK_EQ(pb.asked.kind, SERVO_ASK_SERVO);
        CHECK((pb.asked.diff & SERVO_DIFF_RANGE) != 0u);
        CHECK_EQ(g_rig.sim.n_writes, writes);
        bp_ms(500u);
        CHECK(!ra.armed);
        if (take == 0) {
            bp_tap(PLANE_C_TAKE, 0);
            CHECK(bp_run_out());
            CHECK(pb.b.ended == PLANE_ENDED_PASS
                  || pb.b.ended == PLANE_ENDED_FAIL);
        } else {
            if (take == 1) {
                bp_tap(PLANE_C_END_RUN, 0);
            }
            CHECK(bp_run_out());        /* or 30s without an answer */
            CHECK_EQ(pb.b.ended, PLANE_ENDED_STOP);
            CHECK_EQ(pb_row_now()->code, take == 1 ? SERVO_RUN_C_DECLINED
                                                   : SERVO_RUN_C_NO_ANSWER);
            CHECK_EQ(g_rig.sim.n_writes, writes);
        }
        bp_all_off("another servo");
        bp_down();
    }
}

/* READY's rows end over every button of the card. */
static void rows_clear(void)
{
    static const struct { plane_ctl_id_t id; int arg; } k_under[] = {
        { PLANE_C_MAKER, 1 }, { PLANE_C_SKIP, 0 }, { PLANE_C_SAVE_AGAIN, 0 },
    };
    CHECK(pb.rows > 0u);
    const gfx_rect_t last = pb_check_rect((int)pb.rows - 1);
    for (size_t i = 0u; i < sizeof(k_under) / sizeof(k_under[0]); ++i) {
        const gfx_rect_t b = plane_screen_part(k_under[i].id, k_under[i].arg);
        CHECK(gfx_rect_empty(b) || last.y + last.h <= b.y);
    }
}

/* RUDDER AUTO's rows and the maker's question: the row that waits for the
 * answer stays, over the buttons. */
TEST_CASE(the_makers_question_covers_no_row)
{
    bp_up();
    bp_open();
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1,
                             "ACME-00001", NULL), PLANE_OK);
    bp_start(PLANE_RUN_RUDDER_AUTO, true);
    bp_center();
    bp_ms(500u);
    CHECK(bp_shows(PLANE_C_MAKER, PLANE_MAKER_KST));
    rows_clear();
    bool asked = false, pulse = false;
    for (unsigned i = 0u; i < pb.rows; ++i) {
        asked = asked || strcmp(pb.row[i].label, TR(PB_L_MAKER)) == 0;
        pulse = pulse || strcmp(pb.row[i].label, TR(PB_L_PULSE)) == 0;
    }
    CHECK(asked && pulse);
    bp_down();
}

/* A label that names no maker: asked before the first GO of a run that
 * writes; the answer stays, in the next batch too. */
TEST_CASE(a_maker_nobody_knows_is_asked_once)
{
    bp_up();
    bp_open();
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1,
                             "ACME-00001", NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_R1,
                             "ACME-00002", NULL), PLANE_OK);
    bp_start(PLANE_RUN_LIMIT_RUN, true);
    bp_center();
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    CHECK(bp_shows(PLANE_C_MAKER, PLANE_MAKER_KST));
    bp_ms(500u);
    rows_clear();
    CHECK(!pb_ready());
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    bp_ms(2500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    scr->cancel();
    bp_tap(PLANE_C_MAKER, PLANE_MAKER_KST);
    CHECK(!bp_shows(PLANE_C_MAKER, PLANE_MAKER_KST));
    pass();
    bp_tap(PLANE_C_GO_ON, 0);
    /* NONE OF THEM: skipped with its reason, no servo touched. */
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    bp_tap(PLANE_C_MAKER, PLANE_MAKER_OTHER);
    CHECK_EQ(pb.b.key, PLANE_K_RUDDER_1);
    bp_ms(500u);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].maker, PLANE_MAKER_KST);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_R1].maker, PLANE_MAKER_OTHER);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_R1].state, PLANE_SKIPPED);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_R1].code, PLANE_WHY_NO_PROG);
    /* The next batch asks neither again. */
    CHECK(scr->back());
    bp_ms(500u);
    bp_tap(PLANE_C_BATCH, 0);
    bp_ms(500u);
    bp_tap(PLANE_C_WRITES, 1);
    bp_tap(PLANE_C_START, 0);
    bp_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK_STR_EQ(pb.row[0].value, "P1 P3");
    CHECK(bp_batch(2u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_R1].code, PLANE_WHY_NO_PROG);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].maker, PLANE_MAKER_KST);
    bp_down();
}

/* The other servos on the same 5V: measured before the pulse, and kept. */
TEST_CASE(the_current_at_rest_is_measured_before_the_pulse)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    bp_others_a = 0.25f;
    bp_go();
    CHECK(bp_run_out());
    bp_ms(300u);
    CHECK(bp_batch(1u, &g_d));
    const plane_row_t *r = &g_d.row[PLANE_K_AILERON_L1];
    CHECK(r->idle);
    /* The model's servo at rest draws 120mA itself. */
    CHECK(r->idle_ma >= 350u && r->idle_ma < 390u);
    CHECK(r->idle_ma > PB_IDLE_MA);
    bp_down();
}

/* The card pulled out in a run: the run goes to its end, its result is
 * kept here, and no GO before it is on the card again. */
TEST_CASE(a_card_pulled_out_keeps_the_next_go_back)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    bp_go();
    bp_ms(5000u);
    g_card.mounted = false;
    CHECK(bp_run_out());
    bp_ms(500u);
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FREE);
    CHECK(pb.failed != PLANE_ST_OK);
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_ms(1000u);
    CHECK(!pb_ready());
    CHECK_STR_EQ(pb.row[1].why, TR(PB_LOST));
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    bp_ms(2500u);
    scr->cancel();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_STR_EQ(ui_router_alert(), TR(PB_LOST));
    g_card.mounted = true;
    ++g_card.mount;
    bp_ms(500u);
    if (bp_shows(PLANE_C_SAVE_AGAIN, 0)) {
        bp_tap(PLANE_C_SAVE_AGAIN, 0);
    }
    bp_ms(500u);
    CHECK(bp_plane(&g_p));
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_FREE);
    CHECK(bp_ready());
    bp_down();
}

/* No card, or a full one: no batch starts, and the plane has none. */
TEST_CASE(no_batch_starts_without_its_file)
{
    for (int full = 0; full < 2; ++full) {
        bp_up();
        bp_open();
        if (full != 0) {
            g_card.room = 1u;
        } else {
            g_card.mounted = false;
            bp_ms(100u);
        }
        bp_tap(PLANE_C_START, 0);
        bp_ms(1000u);
        CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
        CHECK_EQ(pb.b.step, PLANE_STEP_NONE);
        CHECK_EQ(plane_ctl_plane()->run, PLANE_RUN_NONE);
        CHECK(!pb.starting);
        CHECK(ui_router_alert() != NULL);
        bp_down();
    }
}

/* ------------------------------------------------------- the power is gone */

/** @brief The card at a moment, and what had a result on the screen. */
typedef struct {
    pcard_t card;                  /**< as it was                        */
    uint8_t state[PLANE_KEYS];     /**< the results the person had seen
                                        more than 200ms before           */
    uint8_t shown[PLANE_KEYS];     /**< and those of this moment         */
} moment_t;

#define MOMENTS 160
static moment_t *g_m;
static int g_n;

/* The panel starts with the card of moment @p m: the plane reads, its batch
 * goes on, no result is lost but the one of that moment, none is new, and
 * nothing is driven before a hold. */
static void restart(int m)
{
    const moment_t *w = &g_m[m];
    bp_up();
    g_card = w->card;
    g_card.mounted = true;
    bp_open();
    g_p = *plane_ctl_plane();
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        const uint8_t is = g_p.pos[k].state;
        if (is != w->state[k] && is != w->shown[k]) {
            T_FAIL("moment %d: %s reads %u, was %u, %u", m,
                   plane_key_text((plane_key_t)k), is, w->state[k],
                   w->shown[k]);
        }
    }
    if (g_p.run == (uint8_t)PLANE_RUN_NONE) {
        bp_down();
        return;
    }
    if (pb.file == (uint8_t)PB_FILE_BAD) {
        T_FAIL("moment %d: the batch does not read", m);
    }
    bp_tap(PLANE_C_CONTINUE, 0);
    bp_ms(500u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_BATCH);
    CHECK(pb.b.step == PLANE_STEP_CENTER || pb.b.step == PLANE_STEP_PLUG
          || pb.b.step == PLANE_STEP_SIDE || pb.b.step == PLANE_STEP_END);
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        const uint8_t is = plane_ctl_plane()->pos[k].state;
        if (is != w->shown[k] && is != w->state[k]) {
            T_FAIL("moment %d: %s goes on with %u", m,
                   plane_key_text((plane_key_t)k), is);
        }
    }
    bp_all_off("after a restart");
    bp_down();
}

/* Remember this moment. */
static void keep(void)
{
    static uint8_t last[PLANE_KEYS], old[PLANE_KEYS];
    static uint32_t since;
    if (g_n >= MOMENTS) {
        return;
    }
    moment_t *w = &g_m[g_n];
    w->card = g_card;
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        w->shown[k] = plane_ctl_plane()->pos[k].state;
    }
    if (g_n++ == 0) {
        memcpy(last, w->shown, sizeof(last));
        memcpy(old, w->shown, sizeof(old));
    }
    if (memcmp(last, w->shown, sizeof(last)) != 0) {
        memcpy(old, last, sizeof(old));
        memcpy(last, w->shown, sizeof(last));
        since = g_rig.ms;
    } else if (g_rig.ms - since > 200u) {
        memcpy(old, last, sizeof(old));     /* on the card by now */
    }
    memcpy(w->state, old, sizeof(old));
}

TEST_CASE(a_power_loss_costs_at_most_the_run_under_way)
{
    g_m = calloc(MOMENTS, sizeof(*g_m));
    REQUIRE_ALLOC(g_m);
    g_n = 0;
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    keep();
    for (int s = 0; s < 3; ++s) {
        if (pb.b.step == PLANE_STEP_READY) {
            bp_go();
            keep();
            bp_ms(8000u);
            keep();
            CHECK(bp_run_out());
            for (int i = 0; i < 12; ++i) {  /* both files on their way */
                keep();
                bp_ms(20u);
            }
            bp_ms(500u);
            keep();
        }
        bp_tap(PLANE_C_GO_ON, 0);
        keep();
        bp_ms(500u);
        keep();
    }
    bp_down();
    const int n = g_n;
    CHECK(n > 40);
    for (int m = 0; m < n; ++m) {
        restart(m);
    }
    free(g_m);
}

/* The power gone inside a save, after each call on the card. */
TEST_CASE(a_power_loss_inside_a_save_leaves_one_whole_batch)
{
    g_m = calloc(1u, sizeof(*g_m));
    REQUIRE_ALLOC(g_m);
    int whole = 0;
    for (int calls = 1; calls < 24 && whole < 2; ++calls) {
        to_ready(PLANE_RUN_LIMIT_RUN, false);
        bp_go();
        while (pb_driven() && servo_screen_limit_running()) {
            bp_ms(20u);
        }
        g_card.pull_after = calls;
        CHECK(bp_run_out());
        bp_ms(1000u);
        CHECK_EQ(pb.b.ended, PLANE_ENDED_FREE);
        whole += g_card.mounted ? 1 : 0;
        memset(g_m, 0, sizeof(*g_m));
        g_m->card = g_card;
        g_m->card.pull_after = 0;
        g_m->shown[PLANE_K_AILERON_L1] = PLANE_FREE;
        if (g_card.mounted) {
            g_m->state[PLANE_K_AILERON_L1] = PLANE_FREE;
        }
        bp_down();
        restart(0);
    }
    CHECK(whole > 0);
    free(g_m);
}

/* AUTOMATIC TEST on a bench whose supply takes a voltage: a position past
 * 6.0V says so before the hold, and the run steps to its voltage. */
TEST_CASE(a_test_names_a_voltage_past_a_standard_servos)
{
    bp_up_on(true);
    bp_open();
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1, 74u),
             PLANE_OK);
    bp_start(PLANE_RUN_TEST, false);
    /* The rig's meter watches PORT 1 alone. */
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(!bp_shows(PLANE_C_MAKER, PLANE_MAKER_KST));
    CHECK(bp_ready());
    bool named = false;
    for (unsigned i = 0u; i < pb.rows; ++i) {
        named = named || (pb.row[i].warn
                          && strcmp(pb.row[i].value, "7.4V") == 0);
    }
    CHECK(named);
    /* The press stood on 6.0V: the hold ends where the voltage changes, and
     * starts nothing past it. */
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1, 60u),
             PLANE_OK);
    pb_drop_cfg();
    CHECK(bp_ready());
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    bp_ms(1000u);
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1, 74u),
             PLANE_OK);
    pb_drop_cfg();
    bp_ms(4000u);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(!pb_driven());
    scr->cancel();
    CHECK(bp_ready());
    bp_go();
    float top = 0.0f;
    for (int i = 0; i < 12000 && pb_driven(); ++i) {
        bp_ms(50u);
        top = fmaxf(top, g_rig.sup_on ? supply_screen_set_v() : 0.0f);
    }
    CHECK(top > 7.3f && top < 7.5f);
    if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS
        && pb.b.ended != (uint8_t)PLANE_ENDED_FAIL) {
        T_FAIL("a test ended %u: %s", pb.b.ended, pb.res.why);
    }
    bp_all_off("a test");
    CHECK(!g_rig.sup_on);
    bp_down();
}

/** @brief READY's row SUPPLY. @return NULL without one. */
static const pb_check_t *supply_row(void)
{
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].label, TR(PB_L_SUPPLY)) == 0) {
            return &pb.row[i];
        }
    }
    return NULL;
}

/** @brief Drive the step to its end. @param b Receives each set point the
 *         supply was on at, as the row writes them. */
static void fed_text(char *b, size_t n)
{
    float last = 0.0f;
    size_t at = 0u;
    b[0] = '\0';
    for (int i = 0; i < 60000 && pb_driven(); ++i) {
        bp_ms(10u);
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            bp_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        }
        const float v = supply_screen_set_v();
        if (g_rig.sup_on && fabsf(v - last) > 0.01f) {
            at += (size_t)snprintf(b + at, n - at, "%s%.1fV",
                                   at > 0u ? " " : "", (double)v);
            CHECK(at < n);
            last = v;
        }
    }
    CHECK(!pb_driven());
}

/* SUPPLY names what the hold puts on the servos, and the supply gets that and
 * nothing else: 5.0V at CENTER, a TEST's steps as they are set. */
TEST_CASE(supply_names_what_the_hold_switches_on)
{
    static const struct {
        bool        s60, bo;
        uint8_t     own;
        const char *want, *fed;
        plane_run_t run;            /* PLANE_RUN_NONE a TEST */
        bool        writes;
    } k_v[] = {
        { true, true, 0u, "5.0V", "5.0V", PLANE_RUN_LIMIT_RUN, false },
        { true, true, 74u, "5.0V", "5.0V", PLANE_RUN_LIMIT_RUN, true },
        { true, true, 0u, "5.0V", "5.0V", PLANE_RUN_RUDDER_AUTO, true },
        { true, false, 0u, "4.8/6.0V", "4.8V 6.0V", PLANE_RUN_NONE, false },
        { false, false, 0u, "4.8V", "4.8V", PLANE_RUN_NONE, false },
        { true, true, 60u, "6.0V", "6.0V", PLANE_RUN_NONE, false },
        { true, true, 0u, "4.8/6.0/5.0-3.3V",
          "4.8V 6.0V 5.0V 4.8V 4.6V 4.4V 4.2V 4.0V 3.8V 3.6V 3.4V 3.3V",
          PLANE_RUN_NONE, false },
    };
    for (size_t i = 0u; i < sizeof(k_v) / sizeof(k_v[0]); ++i) {
        char row[32], fed[80];
        bp_up_on(true);
        settings_set(SET_SERVO_STEP_60, k_v[i].s60 ? 1.0f : 0.0f);
        settings_set(SET_SERVO_BROWNOUT, k_v[i].bo ? 1.0f : 0.0f);
        bp_open();
        CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1,
                                  k_v[i].own), PLANE_OK);
        bp_start(k_v[i].run == PLANE_RUN_NONE ? PLANE_RUN_TEST : k_v[i].run,
                 k_v[i].writes);
        bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
        bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
        CHECK(bp_ready());
        CHECK(supply_row() != NULL && !supply_row()->bad);
        CHECK(strcmp(supply_row()->value, "5.0V") == 0);
        bp_hold();
        fed_text(fed, sizeof(fed));
        CHECK(strcmp(fed, "5.0V") == 0);
        if (k_v[i].run == PLANE_RUN_RUDDER_AUTO) {
            bp_clip(pb.b.key);
        }
        CHECK(bp_ready());
        CHECK(supply_row() != NULL);
        (void)snprintf(row, sizeof(row), "%s", supply_row()->value);
        bp_hold();
        fed_text(fed, sizeof(fed));
        if (strcmp(row, k_v[i].want) != 0 || strcmp(fed, k_v[i].fed) != 0) {
            T_FAIL("case %d: row %s, fed %s", (int)i, row, fed);
        }
        settings_set(SET_SERVO_STEP_60, 1.0f);
        bp_down();
    }
    /* The carrier's ports have one voltage; a rail fed from elsewhere is
     * named as it is measured. */
    bp_up();
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bp_ready());
    CHECK(supply_row() != NULL && strcmp(supply_row()->value, "5.0V") == 0);
    bp_down();
    bp_up_on(true);
    ra.rail_fed = true;
    ra_ms(500u);
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_ms(500u);
    CHECK(supply_row() != NULL && strcmp(supply_row()->value, "6.00V") == 0);
    CHECK(!supply_row()->warn);
    ra.rail_mv = 7400u;             /* and over 6.0V it warns as well */
    bp_ms(500u);
    CHECK(supply_row() != NULL && strcmp(supply_row()->value, "7.40V") == 0);
    CHECK(supply_row()->warn && !supply_row()->bad);
    CHECK(strstr(supply_row()->why, "P1 P2 P3") != NULL);
    ra.rail_mv = 0u;
    ra.rail_fed = false;
    bp_down();
}

/* The supply is on at another voltage: the row says so before the hold
 * changes it. */
TEST_CASE(a_supply_that_is_on_is_named_with_what_comes)
{
    bp_up_on(true);
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bp_ready());
    supply_screen_put(7.4f, supply_screen_set_i());
    g_rig.sup_on = true;
    bp_ms(500u);
    CHECK(supply_row() != NULL && supply_row()->warn && !supply_row()->bad);
    CHECK(strstr(supply_row()->value, "5.0V (7.4V") != NULL);
    CHECK(strstr(supply_row()->why, "7.4V") != NULL);
    CHECK(supply_row()->live);          /* its bolt, over the look */
    /* On at the run's own voltage: it says that it is on, in both
     * languages; off, the voltage alone. */
    supply_screen_put(5.0f, supply_screen_set_i());
    bp_ms(500u);
    CHECK_STR_EQ(supply_row()->value, "ON 5.0V");
    CHECK(supply_row()->live && !supply_row()->warn && !supply_row()->bad);
    ui_text_set_language(UI_LANG_DE);
    bp_ms(500u);
    CHECK_STR_EQ(supply_row()->value, "EIN 5.0V");
    ui_text_set_language(UI_LANG_EN);
    g_rig.sup_on = false;
    bp_ms(500u);
    CHECK_STR_EQ(supply_row()->value, "5.0V");
    CHECK(!supply_row()->live);
    bp_down();
}

/* A rail fed from elsewhere and a meter gone silent: the row has no reading
 * and is to be looked at, as the rail may be live; the hold's voltages are
 * told apart as before. */
TEST_CASE(a_silent_meter_is_to_be_looked_at)
{
    bp_up_on(true);
    ra.rail_fed = true;
    ra_ms(500u);
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_ms(500u);
    CHECK(supply_row() != NULL);
    CHECK_STR_EQ(supply_row()->value, "6.00V");
    CHECK_STR_EQ(pb.feed, "RAIL");
    bp_ms(3000u);                       /* past the channel's set-up */
    servo_screen_source_why(SERVO_SOURCE_WHY_SILENT);
    servo_screen_source(SERVO_SOURCE_PDMINI, 3u);
    pb_rows_tick();
    CHECK_STR_EQ(supply_row()->value, "NO READING");
    CHECK_STR_EQ(supply_row()->why, TR(SV_LIM_INA_OFFLINE));
    CHECK(supply_row()->warn && !supply_row()->bad && !supply_row()->live);
    CHECK_STR_EQ(pb.feed, "RAIL");
    servo_screen_source_why(SERVO_SOURCE_WHY_NONE);
    ra.rail_fed = false;
    bp_down();
}

/* A hold is for the voltages the row named as it began. */
TEST_CASE(other_voltages_end_the_hold)
{
    for (int change = 0; change < 2; ++change) {
        bp_up_on(true);
        bp_open();
        bp_start(PLANE_RUN_TEST, false);
        bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
        bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
        bp_center();
        CHECK(bp_ready());
        bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
        bp_ms(1000u);
        CHECK(pb.hold.down);
        settings_set(SET_SERVO_STEP_60, change != 0 ? 0.0f : 1.0f);
        bp_ms(1500u);
        CHECK_EQ(pb.b.step, change != 0 ? PLANE_STEP_READY : PLANE_STEP_RUNNING);
        CHECK_EQ(pb_driven(), change == 0);
        settings_set(SET_SERVO_STEP_60, 1.0f);
        bp_down();
    }
}

/* The run gets the voltages its hold was given for: a step switched on while
 * the start's steps are under way is not in it. */
TEST_CASE(a_step_switched_on_after_the_hold_is_not_run)
{
    char fed[80];
    bp_up_on(true);
    settings_set(SET_SERVO_STEP_60, 0.0f);
    settings_set(SET_SERVO_BROWNOUT, 0.0f);
    bp_open();
    bp_start(PLANE_RUN_TEST, false);
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    bp_center();
    CHECK(bp_ready());
    CHECK_STR_EQ(supply_row()->value, "4.8V");
    bp_hold();
    CHECK(pb_driven());
    settings_set(SET_SERVO_STEP_60, 1.0f);
    fed_text(fed, sizeof(fed));
    CHECK_STR_EQ(fed, "4.8V");
    settings_set(SET_SERVO_BROWNOUT, 1.0f);
    bp_down();
}

/* Past 6.0V every servo plugged in gets the voltage: the row names their
 * ports, and one with a lower voltage of its own keeps GO back. */
TEST_CASE(a_high_voltage_names_every_servo_plugged_in)
{
    bp_up_on(true);
    bp_open();
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1, 74u),
             PLANE_OK);
    bp_start(PLANE_RUN_TEST, false);
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    bp_center();
    CHECK(bp_ready());
    CHECK(supply_row() != NULL && supply_row()->warn && !supply_row()->bad);
    CHECK(strstr(supply_row()->why, "P1 P2 P3") != NULL);
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_RUDDER_1, 60u),
             PLANE_OK);
    bp_ms(100u);
    CHECK(supply_row() != NULL && supply_row()->bad);
    CHECK(strstr(supply_row()->why, "P3") != NULL
          && strstr(supply_row()->why, "P1") == NULL
          && strstr(supply_row()->why, "6.0V") != NULL);
    CHECK(!pb_ready());
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(!pb_driven() && !g_rig.sup_on);
    /* One that is not plugged in gets nothing. */
    pb.b.at[2] = PLANE_K_NONE;
    CHECK(bp_ready());
    pb.b.at[2] = PLANE_K_RUDDER_1;
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_RUDDER_1, 84u),
             PLANE_OK);
    CHECK(bp_ready());
    bp_down();
}

/* A servo with a voltage of its own gets no higher one from a test of its
 * neighbour, once that is over the 5.0V of every run. */
TEST_CASE(a_servo_set_to_a_lower_voltage_keeps_the_test_back)
{
    static const struct { uint8_t test, own; bool s60, ok; } k_v[] = {
        { 0u, 48u, true, false },   /* the steps go to 6.0V */
        { 0u, 48u, false, true },   /* 4.8V, the brown-out from 5.0V */
        { 0u, 60u, true, true },    { 60u, 48u, true, false },
        { 48u, 48u, true, true },   { 60u, 0u, true, true },
        { 84u, 74u, true, false },
    };
    for (size_t i = 0u; i < sizeof(k_v) / sizeof(k_v[0]); ++i) {
        bp_up_on(true);
        settings_set(SET_SERVO_STEP_60, k_v[i].s60 ? 1.0f : 0.0f);
        bp_open();
        CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1,
                                  k_v[i].test), PLANE_OK);
        CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_RUDDER_1,
                                  k_v[i].own), PLANE_OK);
        bp_start(PLANE_RUN_TEST, false);
        bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
        bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
        CHECK(bp_ready() && !supply_row()->bad);    /* 5.0V never does */
        bp_center();
        bp_ms(1000u);
        CHECK(supply_row() != NULL);
        if (supply_row()->bad == k_v[i].ok || pb_ready() != k_v[i].ok) {
            T_FAIL("case %d: %s, %s", (int)i, supply_row()->value,
                   supply_row()->why);
        }
        if (!k_v[i].ok) {
            CHECK(strstr(supply_row()->why, "P3") != NULL);
            /* The steps are the settings' own only without a value. */
            CHECK_EQ(strstr(supply_row()->why, "6.0V OFF") != NULL
                         || strstr(supply_row()->why, "6.0V AUS") != NULL,
                     k_v[i].test == 0u);
            bp_hold();
            CHECK(!pb_driven() && !g_rig.sup_on);
        }
        settings_set(SET_SERVO_STEP_60, 1.0f);
        bp_down();
    }
}

/* The way out the row names: the servo unplugged and its port cleared. */
TEST_CASE(a_cleared_port_lets_the_test_go)
{
    bp_up_on(true);
    bp_open();
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_RUDDER_1, 48u),
             PLANE_OK);
    bp_start(PLANE_RUN_TEST, false);
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    bp_center();
    bp_ms(1000u);
    CHECK(supply_row() != NULL && supply_row()->bad);
    CHECK(scr->back());
    bp_ms(500u);
    CHECK_EQ(plane_set_port(plane_ctl_edit(), PLANE_K_RUDDER_1,
                            PLANE_PORT_NONE, NULL), PLANE_OK);
    bp_tap(PLANE_C_BATCH, 0);
    bp_ms(500u);
    bp_tap(PLANE_C_CONTINUE, 0);
    bp_ms(500u);
    if (pb.b.step == (uint8_t)PLANE_STEP_CENTER) {
        bp_center();
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    CHECK(bp_ready());
    CHECK(supply_row() != NULL && !supply_row()->bad);
    bp_down();
}

/* Each run asks for what it needs and for nothing else: no throws are set
 * and no angle node answers. */
static void without_angles(plane_run_t run, bool writes, bool pd)
{
    bp_up_on(pd);
    bp.node_ok = false;
    bp_open();
    CHECK_EQ(plane_set_goals(plane_ctl_edit(), PLANE_G_AILERONS, NULL),
             PLANE_OK);
    bp_start(run, writes);
    if (pd) {                       /* its meter watches PORT 1 alone */
        bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
        bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    }
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
}

/* Whether READY names something by a label. */
static bool names(const char *label)
{
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].label, label) == 0) {
            return true;
        }
    }
    return false;
}

TEST_CASE(limit_run_and_test_ask_for_no_throws_and_no_node)
{
    static const struct {
        plane_run_t run;
        bool        writes, pd;
    } k_run[] = {
        { PLANE_RUN_LIMIT_RUN, false, false },
        { PLANE_RUN_LIMIT_RUN, true, false },
        { PLANE_RUN_TEST, false, true },
    };
    for (size_t i = 0u; i < sizeof(k_run) / sizeof(k_run[0]); ++i) {
        without_angles(k_run[i].run, k_run[i].writes, k_run[i].pd);
        CHECK(bp_ready());
        CHECK(!names(TR(PL_ANGLES_ONE)));
        CHECK(!names(TR(RDY_ANGLE)));
        bp_go();
        CHECK_EQ(pb.b.step, PLANE_STEP_RUNNING);
        CHECK(pb_driven());
        bp_down();
    }
}

TEST_CASE(rudder_auto_needs_the_throws_and_the_node)
{
    static const plane_goals_t g = { { 200u, 180u }, 5u, 5u, 0u };
    without_angles(PLANE_RUN_RUDDER_AUTO, true, false);
    bp_ms(3000u);
    CHECK(!pb_ready());
    rows_clear();
    CHECK(names(TR(PL_ANGLES_ONE)));
    CHECK_EQ(plane_set_goals(plane_ctl_edit(), PLANE_G_AILERONS, &g),
             PLANE_OK);
    bp_ms(3000u);
    CHECK(!pb_ready());             /* no node */
    bp.node_ok = true;
    bp_clip(PLANE_K_AILERON_L1);
    CHECK(bp_ready());
    bp_down();
}

/* The banner of a result, as drawn. */
static gfx_color_t banner(plane_ended_t e)
{
    pb.b.ended = (uint8_t)e;
    ++pl_v.rev;                     /* a page is drawn once a change */
    scr->render(&cv, 0);
    return cv.pixels[(PL_Y + 70) * cv.stride + PL_RX + 13];
}

/* The END with positions open: it says so, goes on with them, and an open
 * one is run, not repeated.  Nothing starts by it. */
TEST_CASE(an_end_with_open_positions_goes_on_with_them)
{
    char a[48], b[48];
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(banner(PLANE_ENDED_FAIL), UI_DANGER);
    CHECK_EQ(banner(PLANE_ENDED_ERROR), UI_DANGER);
    CHECK_EQ(banner(PLANE_ENDED_STOP), UI_WARN);
    CHECK_EQ(banner(PLANE_ENDED_FREE), UI_OK);
    bp_tap(PLANE_C_GO_ON, 0);
    for (int i = 0; i < 6 && pb.b.step != (uint8_t)PLANE_STEP_END; ++i) {
        bp_tap(PLANE_C_SKIP, 0);
        bp_ms(500u);
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
    CHECK_EQ(pb_still_open(), 0u);
    CHECK(bp_shows(PLANE_C_DONE, 0));
    CHECK(!bp_shows(PLANE_C_GO_ON, 0));
    bp_page();
    CHECK_EQ(plane_set_result(plane_ctl_edit(), PLANE_K_AILERON_R1,
                              PLANE_OPEN, ""), PLANE_OK);
    CHECK_EQ(pb_still_open(), 1u);
    CHECK(bp_shows(PLANE_C_DONE, 0));
    CHECK(bp_shows(PLANE_C_GO_ON, 0));
    bp_page();
    CHECK(strcmp(pb_label(PLANE_C_AGAIN, PLANE_K_AILERON_L1, a, sizeof(a)),
                 TR(PB_REPEAT)) == 0);
    CHECK(strcmp(pb_label(PLANE_C_AGAIN, PLANE_K_AILERON_R1, b, sizeof(b)),
                 TR(PB_RUN_IT)) == 0);
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_all_off("CONTINUE");
    bp_down();
}

/* ONLY ONE SERVO: no hold while it asks which, then that servo alone. */
TEST_CASE(one_servo_is_chosen_by_two_taps)
{
    bp_up();
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bp_ready());
    bp_tap(PLANE_C_ONLY, 0);
    bp_page();
    band_clear();
    bp_hold();
    CHECK_STR_EQ(ui_router_alert(), TR(PB_ONLY_WHICH));
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_tap(PLANE_C_ONLY, 0);                    /* all again */
    CHECK_EQ(plane_batch_waiting(&pb.b), 3u);
    bp_tap(PLANE_C_ONLY, 0);
    bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    CHECK_EQ(plane_batch_waiting(&pb.b), 1u);
    CHECK_EQ(pb.b.key, PLANE_K_RUDDER_1);
    /* A hold let go early names that servo, not a row of them. */
    CHECK(bp_ready());
    band_clear();
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    bp_ms(500u);
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
    CHECK_STR_EQ(ui_router_alert(), TR(PF_HINT_ON));
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_RUDDER_1);
    bp_go();
    CHECK(bp_run_out());
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
    bp_down();
}

/* CENTER of a whole row on the carrier: the ports of one connector in one
 * word, so the values keep the size they have on every other card. */
TEST_CASE(the_ports_of_a_connector_are_one_word)
{
    bp_up();
    rbmod_told();
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bp_ready());
    const char *ports = NULL;
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].label, TR(PL_PORT)) == 0) {
            ports = pb.row[i].value;
        }
    }
    CHECK(ports != NULL);
    CHECK_STR_EQ(ports != NULL ? ports : "", "J1-1/2/3");
    bp_down();
}

int main(void)
{
    RUN(a_hold_let_go_early_or_slid_off_starts_nothing);
    RUN(a_servo_that_is_not_there_waits_for_a_look);
    RUN(a_servo_left_out_is_not_driven);
    RUN(a_later_run_on_the_wrong_surface_writes_nothing);
    RUN(a_first_run_on_the_other_axis_learns_it);
    RUN(another_servo_is_asked_about_before_a_write);
    RUN(a_maker_nobody_knows_is_asked_once);
    RUN(the_makers_question_covers_no_row);
    RUN(the_current_at_rest_is_measured_before_the_pulse);
    RUN(a_card_pulled_out_keeps_the_next_go_back);
    RUN(no_batch_starts_without_its_file);
    RUN(a_power_loss_costs_at_most_the_run_under_way);
    RUN(a_power_loss_inside_a_save_leaves_one_whole_batch);
    RUN(a_test_names_a_voltage_past_a_standard_servos);
    RUN(supply_names_what_the_hold_switches_on);
    RUN(a_supply_that_is_on_is_named_with_what_comes);
    RUN(a_silent_meter_is_to_be_looked_at);
    RUN(other_voltages_end_the_hold);
    RUN(a_step_switched_on_after_the_hold_is_not_run);
    RUN(a_high_voltage_names_every_servo_plugged_in);
    RUN(a_servo_set_to_a_lower_voltage_keeps_the_test_back);
    RUN(a_cleared_port_lets_the_test_go);
    RUN(limit_run_and_test_ask_for_no_throws_and_no_node);
    RUN(rudder_auto_needs_the_throws_and_the_node);
    RUN(an_end_with_open_positions_goes_on_with_them);
    RUN(one_servo_is_chosen_by_two_taps);
    RUN(the_ports_of_a_connector_are_one_word);
    return test_summary("plane_batch_ways");
}
