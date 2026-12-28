/**
 * @file
 * @brief A batch of LIMIT RUN that finds an end near the center: the question
 *         at the panel over the plane's drawing
 *         (shared/ui/servo_run/servo_end_ask.c), the 5V of the ports while it
 *         stands, and the row of an end that was left as it is.
 *
 * The bench is plane_batch_run_rig.h.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

#include "servo_end_ask.h"
#include "servo_limit_state.h"
#include "../../shared/ui/servo_run/servo_end_ask_test.h"

static plane_batch_data_t g_d;
static plane_t g_p;

/** @brief A batch at its first servo's question, its stops @p lo and @p hi
 *         from the center, us of horn. */
static void to_question(uint16_t lo, uint16_t hi)
{
    bp_up();
    ra.sv.cfg.stop_lo_us = (uint16_t)(1500u - lo);
    ra.sv.cfg.stop_hi_us = (uint16_t)(1500u + hi);
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, true);
    bp_center();
    bp_go();
    for (int i = 0; i < 6000 && pb_driven() && !ea_shown(); ++i) {
        bp_ms(50u);
    }
    CHECK(ea_shown());
    bp_ms(1500u);
    CHECK(pb.ask && pb.asked.kind == SERVO_ASK_END);
}

/** @brief A button of the question. */
static gfx_rect_t at(ea_part_t part, unsigned side)
{
    return ea_rect(pb_ask_area(), part, side);
}

/** @brief A press on it for @p ms. */
static void press(ea_part_t part, unsigned side, uint32_t ms)
{
    const gfx_rect_t r = at(part, side);
    CHECK(r.w > 0);
    ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
    bp_ms(ms);
    ev(cx(r), cy(r), TOUCH_EVENT_UP, 1);
    bp_ms(40u);
}

/** @brief A failed run before told the sides: LEFT ANGLE limits the low one. */
static void know_sides(void)
{
    servo_limrun_servo_t *sv = &limit_state()->servo;
    sv->base[0] = sv->base[1] = 150u;
    sv->base_side[0] = (int8_t)SERVO_LIMRUN_LO;
    sv->base_side[1] = (int8_t)SERVO_LIMRUN_HI;
}

/* One end left, the other written: nothing comes on before the 2s of GO ON,
 * the row is failed with reason 322, says the end and its share in both
 * languages, and the card's file has the share. */
TEST_CASE(a_row_says_which_end_was_not_written)
{
    to_question(100u, 300u);
    know_sides();
    CHECK(!g_p5_page.drive && !ra.armed);
    CHECK_EQ(g_rig.sim.n_writes, 0u);
    CHECK(!bp_shows(PLANE_C_TAKE, 0) && !bp_shows(PLANE_C_END_RUN, 0));
    CHECK(bp_shows(PLANE_C_HOLD, 0));       /* STOP RUN */
    bp_page();
    const unsigned rises = g_p5_rises;
    press(EA_WRITE, SERVO_LIMRUN_LO, 1500u);
    CHECK(ea_shown());
    press(EA_LEAVE, SERVO_LIMRUN_LO, 60u);
    bp_ms(3000u);
    CHECK(ea_shown() && at(EA_GO, 0u).w > 0);
    CHECK_EQ(g_p5_rises, rises);
    press(EA_GO, 0u, 2100u);
    CHECK(!ea_shown());
    CHECK(bp_run_out());
    CHECK(g_p5_rises > rises);
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FAIL);
    bp_all_off("an end left");
    bp_ms(500u);
    CHECK(bp_batch(1u, &g_d));
    const plane_row_t *r = &g_d.row[PLANE_K_AILERON_L1];
    CHECK_EQ(r->state, PLANE_FAILED);
    CHECK_EQ(r->code, SERVO_RUN_C_END_NEAR);
    CHECK(r->left_pct[0] > 1u && r->left_pct[0] <= 40u);
    CHECK_EQ(r->left_pct[1], 0u);
    CHECK_EQ(memcmp(r->left_pct,
                    plane_ctl_batch()->row[PLANE_K_AILERON_L1].left_pct,
                    sizeof(r->left_pct)), 0);
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        char want[96], buf[96];
        ui_text_set_language((ui_lang_t)l);
        snprintf(want, sizeof(want), TR(PBW_ONE_LEFT), TR(LR_LOW_END),
                 (unsigned)r->left_pct[0] - 1u);
        CHECK_STR_EQ(pb_why_row(r, buf, sizeof(buf)), want);
    }
    ui_text_set_language(UI_LANG_EN);
    bp_down();
}

/* Both left: nothing was written, and nothing came on again. */
TEST_CASE(both_ends_left_write_nothing)
{
    to_question(100u, 110u);
    const unsigned rises = g_p5_rises;
    press(EA_LEAVE, SERVO_LIMRUN_HI, 60u);
    CHECK(ea_shown());
    press(EA_LEAVE, SERVO_LIMRUN_LO, 60u);
    CHECK(!ea_shown());
    CHECK(bp_run_out());
    CHECK_EQ(g_p5_rises, rises);
    CHECK_EQ(g_rig.sim.n_writes, 0u);
    const plane_row_t *r = pb_row_now();
    char want[96], buf[96];
    snprintf(want, sizeof(want), TR(PBW_BOTH_LEFT),
             (unsigned)r->left_pct[0] - 1u, (unsigned)r->left_pct[1] - 1u);
    CHECK_STR_EQ(pb_why_row(r, buf, sizeof(buf)), want);
    CHECK_EQ(r->restore[0], 0u);
    bp_down();
}

/* Written by its hold: the row passes and no share stands in it. */
TEST_CASE(an_end_written_passes)
{
    to_question(100u, 300u);
    press(EA_WRITE, SERVO_LIMRUN_LO, 2100u);
    CHECK(!ea_shown());
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    CHECK_EQ(pb_row_now()->code, 0u);
    CHECK_EQ(pb_row_now()->left_pct[0], 0u);
    CHECK(g_rig.sim.n_writes > 0u);
    bp_down();
}

/* The high end alone, and a row whose shares its file does not have: the
 * reason's own words. */
TEST_CASE(a_row_names_the_high_end_or_its_reason)
{
    plane_row_t r = { .code = SERVO_RUN_C_END_NEAR, .left_pct = { 0u, 22u } };
    char want[96], buf[96];
    snprintf(want, sizeof(want), TR(PBW_ONE_LEFT), TR(LR_HIGH_END), 21u);
    CHECK_STR_EQ(pb_why_row(&r, buf, sizeof(buf)), want);
    r.left_pct[1] = 0u;
    CHECK_STR_EQ(pb_why_row(&r, buf, sizeof(buf)),
                 pb_why_what(SERVO_RUN_C_END_NEAR));
    r.left_pct[1] = 22u;
    r.code = SERVO_RUN_C_STOP;
    CHECK_STR_EQ(pb_why_row(&r, buf, sizeof(buf)),
                 pb_why_what(SERVO_RUN_C_STOP));
}

/* Nobody answers, or STOP RUN is pressed: the row is open, not failed. */
TEST_CASE(no_answer_leaves_the_row_open)
{
    for (int stop = 0; stop < 2; ++stop) {
        to_question(100u, 300u);
        const unsigned rises = g_p5_rises;
        if (stop != 0) {
            bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
            CHECK(!ea_shown());             /* on the press */
            bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
        } else {
            bp_ms(SERVO_ASK_END_MS);
        }
        CHECK(bp_run_out());
        CHECK(!ea_shown());
        CHECK_EQ(pb.b.ended, PLANE_ENDED_STOP);
        bp_all_off("no answer");
        CHECK_EQ(g_p5_rises, rises);
        CHECK_EQ(g_rig.sim.n_writes, 0u);
        bp_ms(500u);
        CHECK(bp_batch(1u, &g_d));
        CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].state, PLANE_OPEN);
        CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].code,
                 stop != 0 ? SERVO_RUN_C_STOP : SERVO_RUN_C_NO_ANSWER);
        CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].left_pct[0], 0u);
        CHECK(bp_plane(&g_p));
        CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_OPEN);
        bp_down();
    }
}

int main(void)
{
    RUN(a_row_says_which_end_was_not_written);
    RUN(both_ends_left_write_nothing);
    RUN(an_end_written_passes);
    RUN(a_row_names_the_high_end_or_its_reason);
    RUN(no_answer_leaves_the_row_open);
    return test_summary("plane_batch_end");
}
