/**
 * @file
 * @brief MOTOR & ESC's THROTTLE card under the limit while balancing
 *        (rpm_limit.h): what it shows, what it posts, and BALANCE's pane
 *        with it.
 *
 * Cases:
 * - the_figure_is_the_output_and_the_bar_stays
 * - the_mark_and_the_line_show_while_a_limit_is_in_force
 * - the_bar_over_the_limit_posts_the_bars_value
 * - a_partial_repaint_draws_what_a_full_one_does
 * - the_line_fits_the_card_in_both_languages
 * - the_dial_shows_the_output
 * - the_pane_of_a_trial_names_the_limit
 *
 * SPDX-License-Identifier: MIT
 */
#include "motor_rig.h"

#include "dial_panel.h"
#include "mbal_guide.h"
#include "motor_balance.h"
#include "node_balance.h"

/** @brief The track's length, px. */
#define TRACK_LEN MO_TRACK_W
/** @brief The hint line under the track. */
#define LINE_Y    MO_HINT_Y

/** @brief The control task's word: @p ceiling in force, 0 none. */
static void limit(uint16_t ceiling)
{
    const rpm_limit_out_t l = { .out = ceiling, .ceiling = ceiling,
                                .rpm = 6380u };
    motor_screen_set_limit(&l);
}

/** @brief An ARMED bench with the bar at @p pct. */
static void running(float pct)
{
    fresh();
    motor_screen_set_armed(true);
    motor_screen_set_throttle(pct);
    (void)last_cmd();
}

/** @brief A pixel of the last picture. */
static gfx_color_t px(int x, int y) { return fb[(size_t)y * W + x]; }

/** @brief The column of the limit's mark for @p hundredths. */
static int mark_x(int hundredths)
{
    return TRACK_X + (int)((float)hundredths * (float)TRACK_LEN / 10000.0f);
}

/** @brief Pixels of @p col in the line under the track. */
static int line_px(ui_color_id_t col)
{
    int n = 0;
    for (int y = LINE_Y; y < LINE_Y + 16; ++y) {
        for (int x = 12; x < 560; ++x) {
            n += px(x, y) == ui_theme_color(col);
        }
    }
    return n;
}

TEST_CASE(the_figure_is_the_output_and_the_bar_stays)
{
    static const struct {
        float    bar;
        uint16_t ceiling;
        float    shown;
    } k[] = {
        { 64.0f, 0u, 64.0f }, { 64.0f, 5200u, 52.0f }, { 52.0f, 5200u, 52.0f },
        { 52.01f, 5200u, 52.0f }, { 51.9f, 5200u, 51.9f },
        { 100.0f, 1u, 0.01f }, { 0.0f, 5200u, 0.0f },
        { 100.0f, 10000u, 100.0f },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        running(k[i].bar);
        limit(k[i].ceiling);
        CHECK_NEAR(motor_screen_output(), k[i].shown, 1e-4);
        CHECK_NEAR(motor_screen_throttle(), k[i].bar, 1e-4);
        CHECK_EQ(last_cmd().kind, MOTOR_CMD_NONE);  /* it posts nothing */
    }
    motor_screen_set_limit(NULL);
    CHECK_NEAR(motor_screen_output(), 100.0f, 1e-4);
}

TEST_CASE(the_mark_and_the_line_show_while_a_limit_is_in_force)
{
    const gfx_color_t amber = ui_theme_color(UI_C_WARN);
    running(64.0f);
    scr->render(&cv, 0);
    CHECK(px(mark_x(5200), TRACK_Y) != amber);
    CHECK_EQ(line_px(UI_C_WARN), 0);
    limit(5200u);
    scr->render(&cv, 0);
    CHECK_EQ(px(mark_x(5200), TRACK_Y), amber);
    CHECK_EQ(px(mark_x(5200), TRACK_Y - 20), amber);
    CHECK(line_px(UI_C_WARN) > 200);
    /* Under the limit: the mark stands, the line is no warning. */
    motor_screen_set_throttle(40.0f);
    scr->render(&cv, 0);
    CHECK_EQ(px(mark_x(5200), TRACK_Y), amber);
    CHECK_EQ(line_px(UI_C_WARN), 0);
    CHECK(line_px(UI_C_TEXT_DIM) > 200);
    /* At both ends the mark stays on the track. */
    limit(1u);
    scr->render(&cv, 0);
    CHECK_EQ(px(TRACK_X + 1, TRACK_Y), amber);
    CHECK(px(TRACK_X - 1, TRACK_Y) != amber);
    limit(10000u);
    scr->render(&cv, 0);
    CHECK_EQ(px(TRACK_X + TRACK_LEN - 1, TRACK_Y), amber);
    CHECK(px(TRACK_X + TRACK_LEN, TRACK_Y) != amber);
    /* Gone with it: the hint is back. */
    limit(0u);
    scr->render(&cv, 0);
    CHECK_EQ(line_px(UI_C_TEXT_DIM), 0);
    CHECK(line_px(UI_C_TEXT_FAINT) > 200);
    /* SAFE: the mark stands for the next run, the line asks for ARM. */
    limit(5200u);
    motor_screen_set_armed(false);
    scr->render(&cv, 0);
    CHECK_EQ(px(mark_x(5200), TRACK_Y), amber);
    CHECK_EQ(line_px(UI_C_TEXT_DIM), 0);
}

TEST_CASE(the_bar_over_the_limit_posts_the_bars_value)
{
    running(52.0f);
    limit(5200u);
    tap(UP_X, TRACK_Y);
    const motor_cmd_t c = last_cmd();
    CHECK_EQ(c.kind, MOTOR_CMD_THROTTLE);
    CHECK_NEAR(c.value, 53.0f, 1e-4);
    CHECK(!c.whole);                    /* the control task holds it */
    CHECK_NEAR(motor_screen_output(), 52.0f, 1e-4);
    tap(DOWN_X, TRACK_Y);
    tap(DOWN_X, TRACK_Y);
    CHECK_NEAR(last_cmd().value, 51.0f, 1e-4);
    CHECK_NEAR(motor_screen_output(), 51.0f, 1e-4);
}

/* A drag repaints the figure, the track and the line alone. */
TEST_CASE(a_partial_repaint_draws_what_a_full_one_does)
{
    static const float k_to[] = { 70.0f, 30.0f, 52.0f, 99.5f, 0.0f };
    gfx_color_t *part = malloc((size_t)W * H * sizeof(gfx_color_t));
    REQUIRE_ALLOC(part);
    running(64.0f);
    limit(5200u);
    scr->render(&cv, 0);
    for (size_t i = 0; i < sizeof k_to / sizeof k_to[0]; ++i) {
        motor_screen_set_throttle(k_to[i]);
        scr->render(&cv, 0);
        memcpy(part, fb, (size_t)W * H * sizeof(gfx_color_t));
        motor_invalidate();
        scr->render(&cv, 0);
        CHECK_EQ(memcmp(part, fb, (size_t)W * UI_BODY_H
                                      * sizeof(gfx_color_t)), 0);
    }
    free(part);
}

TEST_CASE(the_line_fits_the_card_in_both_languages)
{
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (int m = NB_TWO_RUNS; m < NB_METHOD_COUNT; ++m) {
            char run[24], line[96];
            (void)mbg_slot_label((uint8_t)m, 0, run, sizeof run);
            snprintf(line, sizeof line, TR(MO_LIMIT), "100.0", run, 65535u,
                     "100.0", "100.0");
            CHECK(gfx_text_width(&gfx_font_8x16, line, 1) <= 592);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_dial_shows_the_output)
{
    running(64.0f);
    limit(5200u);
    dial_model_in_t in;
    memset(&in, 0, sizeof in);
    in.route = SCREEN_MOTOR;
    in.motor_armed = true;
    in.thr_tenths = 10u;
    dial_builder_t b;
    dial_model_t m;
    memset(&b, 0, sizeof b);
    dial_model_build(&b, &in, &m);
    CHECK_EQ(m.motor.thr_cpct, 5200);
    CHECK_EQ(m.value.value, 640);           /* a turn moves the bar */
}

/** @brief @p n new reports of a bound node. */
static void reports(rcnode_bal_report_t *r, unsigned n)
{
    for (unsigned k = 0; k < n; ++k) {
        ++r->hdr.seq;
        r->hdr.t_node += 250000u;
        node_balance_feed(true, r, 10u);
    }
}

/** @brief The step line's pixels, a sum that moves with its text. */
static uint32_t step_sum(void)
{
    scr->render(&cv, 0);
    uint32_t h = 2166136261u;
    for (int y = MO_BAL_Y; y < MO_BAL_Y + 20; ++y) {
        for (int x = MO_BAL_X; x < MO_BAL_X + MO_BAL_W; ++x) {
            h = (h ^ px(x, y)) * 16777619u;
        }
    }
    return h;
}

/* The whole way on the render side: the BASELINE run at 52%, the reference
 * it hands over, and the step line before and after the limit holds. */
TEST_CASE(the_pane_of_a_trial_names_the_limit)
{
    settings_reset_all();
    node_balance_reset();
    running(52.0f);
    tap(MO_BAL_TAB_X, MO_PANE_Y);
    rcnode_bal_report_t r;
    memset(&r, 0, sizeof r);
    r.hdr.type = RCNODE_T_BAL_REPORT;
    r.flags = RCNODE_BF_VALID | RCNODE_BF_INDEX_SEEN | RCNODE_BF_DC_OK
              | RCNODE_BF_QUALITY;
    r.quality = 94u;
    r.rpm = 6380u;
    r.mag_1x = 420u;
    node_balance_output(5200u);
    reports(&r, 1u);
    nb_session_t *s = node_balance_session();
    CHECK_EQ(nb_take(s, 0u, true), NB_TAKE_STARTED);
    reports(&r, NB_CAP_REPORTS);
    rpm_limit_ref_t ref;
    node_balance_reference(&ref);
    CHECK_EQ(ref.seq, 1u);
    CHECK_EQ(ref.throttle, 5200);
    CHECK_EQ(ref.rpm, 6380);
    const uint32_t same = step_sum();
    limit(ref.throttle);
    const uint32_t to_limit = step_sum();
    CHECK(same != to_limit);
    /* The trial at 20% off the baseline's rpm: under it with the throttle
     * short of the limit, under it at the limit, and over it: three lines. */
    static const struct {
        uint16_t out, rpm;
    } k_run[3] = { { 4000u, 5104u }, { 5200u, 5104u }, { 5200u, 7656u } };
    uint32_t sums[3];
    for (int i = 0; i < 3; ++i) {
        r.rpm = k_run[i].rpm;
        node_balance_output(k_run[i].out);
        reports(&r, 1u);
        CHECK_EQ(nb_take(s, 1u, true), NB_TAKE_STARTED);
        reports(&r, NB_CAP_REPORTS);
        CHECK_EQ(s->cap[1].fail, NB_FAIL_RPM_BASE);
        sums[i] = step_sum();
    }
    CHECK(sums[0] != sums[1]);
    CHECK(sums[1] != sums[2]);
    CHECK(sums[0] != sums[2]);
    limit(0u);
    CHECK(step_sum() != sums[2]);
    nb_clear(s);
    node_balance_reference(&ref);
    CHECK_EQ(ref.seq, 0u);
    node_balance_reset();
}

int main(void)
{
    settings_init();
    RUN(the_figure_is_the_output_and_the_bar_stays);
    RUN(the_mark_and_the_line_show_while_a_limit_is_in_force);
    RUN(the_bar_over_the_limit_posts_the_bars_value);
    RUN(a_partial_repaint_draws_what_a_full_one_does);
    RUN(the_line_fits_the_card_in_both_languages);
    RUN(the_dial_shows_the_output);
    RUN(the_pane_of_a_trial_names_the_limit);
    free(fb);
    return test_summary("motor_limit");
}
