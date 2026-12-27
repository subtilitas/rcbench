/**
 * @file test_ready_sign.c
 * @brief The signs of a READY card's rows (ready_sign.c): the state each
 *        stands for, its colours, and its shape, which alone tells it from
 *        the others.
 *
 * Cases:
 * - each_state_has_its_sign_and_its_colours
 * - only_a_row_that_refuses_has_a_cross
 * - each_sign_is_told_from_the_others_without_its_colour
 * - a_sign_stays_inside_its_square_in_its_own_colour
 * - the_cross_has_two_strokes_and_the_triangle_its_mark
 * - a_state_past_the_last_is_to_be_looked_at
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "../../shared/ui/servo_run/ready_sign.h"
#include "ready_sign_at.h"
#include "ui_theme.h"

/** @brief The canvas of one sign, its center in the middle. */
#define SIDE 41
static gfx_color_t s_px[READY_SIGNS][SIDE * SIDE];

/** @brief A state of each sign. */
static const uint8_t k_of[READY_SIGNS] = {
    [READY_SIGN_CHECK] = RDY_OK,   [READY_SIGN_CROSS] = RDY_BAD,
    [READY_SIGN_ARROW] = RDY_SEQ,  [READY_SIGN_BOLT] = RDY_LIVE,
    [READY_SIGN_DASH]  = RDY_IDLE, [READY_SIGN_LOOK] = RDY_WARN,
};

/** @brief Sign @p i drawn on the card's ground.  @param i a ready_sign_t */
static void draw(int i)
{
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_px[i], SIDE, SIDE, SIDE);
    gfx_fill_rect(&c, 0, 0, SIDE, SIDE, ui_theme_color(UI_C_PANEL));
    ready_sign_draw(&c, SIDE / 2, SIDE / 2, k_of[i]);
}

/** @brief Whether pixel @p p of sign @p i is not the ground.
 *  @param i the sign @param p the pixel @return true then */
static bool inked(int i, int p)
{
    return s_px[i][p] != ui_theme_color(UI_C_PANEL);
}

TEST_CASE(each_state_has_its_sign_and_its_colours)
{
    static const struct {
        uint8_t st, sign, ink, value;
    } k[] = {
        { RDY_OK, READY_SIGN_CHECK, UI_C_OK, UI_C_TEXT },
        { RDY_LIVE, READY_SIGN_BOLT, UI_C_DANGER, UI_C_DANGER },
        { RDY_SEQ, READY_SIGN_ARROW, UI_C_OK, UI_C_OK },
        { RDY_BAD, READY_SIGN_CROSS, UI_C_DANGER, UI_C_DANGER },
        { RDY_IDLE, READY_SIGN_DASH, UI_C_TEXT_DIM, UI_C_TEXT_DIM },
        { RDY_WARN, READY_SIGN_LOOK, UI_C_WARN, UI_C_WARN },
        { RDY_OPT, READY_SIGN_DASH, UI_C_TEXT_DIM, UI_C_TEXT_DIM },
        { RDY_HELD, READY_SIGN_LOOK, UI_C_WARN, UI_C_TEXT },
    };
    CHECK_EQ(sizeof(k) / sizeof(k[0]), (size_t)RDY_STATES);
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        const ready_look_t *l = ready_look(k[i].st);
        CHECK_EQ(k[i].st, i);
        CHECK_EQ(l->sign, k[i].sign);
        CHECK_EQ(l->ink, k[i].ink);
        CHECK_EQ(l->value, k[i].value);
    }
}

/* Red is two things, told apart by the sign: the cross of a reason and the
 * bolt of an output that is on.  A port that is only held has neither. */
TEST_CASE(red_is_a_cross_or_a_bolt)
{
    for (int st = 0; st < (int)RDY_STATES; ++st) {
        const ready_look_t *l = ready_look((uint8_t)st);
        CHECK_EQ(l->sign == READY_SIGN_CROSS, st == (int)RDY_BAD);
        CHECK_EQ(l->sign == READY_SIGN_BOLT, st == (int)RDY_LIVE);
        const bool red = st == (int)RDY_BAD || st == (int)RDY_LIVE;
        CHECK_EQ(l->ink == UI_C_DANGER, red);
        CHECK_EQ(l->value == UI_C_DANGER, red);
    }
}

/* Two signs differ in 20 pixels or more by which are inked at all. */
TEST_CASE(each_sign_is_told_from_the_others_without_its_colour)
{
    for (int i = 0; i < (int)READY_SIGNS; ++i) {
        CHECK_EQ(ready_look(k_of[i])->sign, i);
        draw(i);
    }
    for (int a = 0; a < (int)READY_SIGNS; ++a) {
        for (int b = 0; b < a; ++b) {
            int apart = 0;
            for (int p = 0; p < SIDE * SIDE; ++p) {
                apart += (inked(a, p) != inked(b, p)) ? 1 : 0;
            }
            CHECK(apart >= 20);
        }
    }
}

TEST_CASE(a_sign_stays_inside_its_square_in_its_own_colour)
{
    for (int i = 0; i < (int)READY_SIGNS; ++i) {
        const gfx_color_t ink =
            ui_theme_color((ui_color_id_t)ready_look(k_of[i])->ink);
        int own = 0;
        draw(i);
        for (int p = 0; p < SIDE * SIDE; ++p) {
            const int dx = p % SIDE - SIDE / 2, dy = p / SIDE - SIDE / 2;
            if (dx < -READY_SIGN_R || dx > READY_SIGN_R || dy < -READY_SIGN_R
                || dy > READY_SIGN_R) {
                CHECK(!inked(i, p));
            }
            own += (s_px[i][p] == ink) ? 1 : 0;
        }
        CHECK(own >= 15);
    }
}

/* Both strokes of the cross reach its four corners, and the triangle has its
 * stroke and its dot. */
TEST_CASE(the_cross_has_two_strokes_and_the_triangle_its_mark)
{
    const int mid = (SIDE / 2) * SIDE + SIDE / 2;
    draw(READY_SIGN_CROSS);
    for (int k = 0; k < 4; ++k) {
        const int dx = (k & 1) != 0 ? 3 : -3, dy = (k & 2) != 0 ? 3 : -3;
        CHECK_EQ(s_px[READY_SIGN_CROSS][mid + dy * SIDE + dx],
                 ui_theme_color(UI_C_TEXT_ON_FILL));
    }
    draw(READY_SIGN_LOOK);
    CHECK_EQ(s_px[READY_SIGN_LOOK][mid], ui_theme_color(UI_C_BG));
    CHECK_EQ(s_px[READY_SIGN_LOOK][mid + 3 * SIDE], ui_theme_color(UI_C_WARN));
    CHECK_EQ(s_px[READY_SIGN_LOOK][mid + 4 * SIDE], ui_theme_color(UI_C_BG));
}

TEST_CASE(a_state_past_the_last_is_to_be_looked_at)
{
    CHECK(ready_look((uint8_t)RDY_STATES) == ready_look(RDY_WARN));
    CHECK(ready_look(255u) == ready_look(RDY_WARN));
}

int main(void)
{
    RUN(each_state_has_its_sign_and_its_colours);
    RUN(red_is_a_cross_or_a_bolt);
    RUN(each_sign_is_told_from_the_others_without_its_colour);
    RUN(a_sign_stays_inside_its_square_in_its_own_colour);
    RUN(the_cross_has_two_strokes_and_the_triangle_its_mark);
    RUN(a_state_past_the_last_is_to_be_looked_at);
    return test_summary("ready_sign");
}
