/**
 * @file
 * @brief LAYOUT on the rbmod carrier and on a board without
 *        soldered pins.
 *
 * Cases:
 * - j1_and_j2_follow_the_connectors_position_order
 * - a_servo_output_shows_the_protocol_bound_on_it
 * - an_output_reads_not_read_until_the_binding_is_read
 * - a_board_without_soldered_pins_has_no_positions
 * - the_picture_repaints_when_the_binding_moves
 * - a_binding_of_this_board_after_one_of_another_repaints
 * - the_servo_nodes_keep_their_columns
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_screen_rig.h"

#include "layout_screen.h"
#include "ui_board.h"
#include "../../shared/ui/outputs/layout_screen_test.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)

/* OUTPUTS holding the carrier's binding with nothing bound, read. */
static void fresh_carrier(void)
{
    fresh();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    outputs_screen_set_binding(&b);
    ui_board_set(RBMOD);
    layout_screen()->reset();
}

/* The screen drawn into framebuffer @p fb of a canvas with guards: every
 * pixel painted, none outside it.  Returns whether it painted at all. */
static bool draw_guarded(int fb)
{
    static gfx_color_t px[GUARD_CANVAS_PIXELS(RIG_W, UI_BODY_H)];
    guard_canvas_t g;
    gfx_canvas_t c;
    guard_canvas_init(&g, &c, px, RIG_W, UI_BODY_H);
    layout_screen()->render(&c, fb);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    return guard_canvas_unpainted(&g) == 0u;
}

TEST_CASE(j1_and_j2_follow_the_connectors_position_order)
{
    fresh_carrier();
    /* Each name is its position. */
    static const char *const j1[4] = { "J1-1", "J1-2", "J1-3",
                                       "J1-4" };
    static const uint8_t j1_gpio[4] = { 0u, 13u, 14u, 15u };
    static const char *const j2[4] = { "J2-1", "J2-2", "J2-3", "J2-4" };
    static const uint8_t j2_gpio[4] = { 5u, 4u, 2u, 1u };
    static const char *const j2_rail[4] = {
        "VCC_SERVOPORT_B", "VCC_SERVOPORT_B", "VCC_SERVOPORT_A",
        "VCC_SERVOPORT_A" };
    layout_pos_t p;
    for (int n = 0; n < 4; ++n) {
        CHECK(layout_screen_pos(0, n, &p));
        CHECK_STR_EQ(p.role, j1[n]);
        CHECK_EQ(p.gpio, j1_gpio[n]);
        CHECK_STR_EQ(p.rail, "VCC_PROGPORT");
        CHECK_STR_EQ(p.state, "PROGRAMMING");
        CHECK(layout_screen_pos(1, n, &p));
        CHECK_STR_EQ(p.role, j2[n]);
        CHECK_EQ(p.gpio, j2_gpio[n]);
        CHECK_STR_EQ(p.rail, j2_rail[n]);
        CHECK_STR_EQ(p.state, "OFF");
    }
    /* Past the last position and the last connector: nothing. */
    CHECK(!layout_screen_pos(0, 4, &p));
    CHECK(!layout_screen_pos(0, -1, &p));
    CHECK(!layout_screen_pos(2, 0, &p));
    CHECK(!layout_screen_pos(-1, 0, &p));
    CHECK(!layout_screen_pos(0, 0, NULL));
    CHECK(draw_guarded(-1));
    ui_text_set_language(UI_LANG_DE);
    CHECK(layout_screen_pos(0, 0, &p));
    CHECK_STR_EQ(p.state, "PROGRAMMIERUNG");
    layout_screen_invalidate();
    CHECK(draw_guarded(-1));
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(a_servo_output_shows_the_protocol_bound_on_it)
{
    fresh_carrier();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    outbind_set_proto(&b, (uint8_t)proto_row("SERVO PWM"));
    CHECK(outbind_toggle(&b, outbind_index_of(RBMOD, 2u)));
    outbind_set_proto(&b, (uint8_t)proto_row("DSHOT600 BIDIR"));
    CHECK(outbind_toggle(&b, outbind_index_of(RBMOD, 1u)));
    outputs_screen_set_binding(&b);
    layout_pos_t p;
    CHECK(layout_screen_pos(1, 2, &p));          /* J2 3: J2-1, GPIO 2 */
    CHECK_STR_EQ(p.state, "SERVO PWM");
    CHECK(layout_screen_pos(1, 3, &p));          /* J2 4: J2-4, GPIO 1 */
    CHECK_STR_EQ(p.state, "DSHOT600 BIDIR");
    CHECK(layout_screen_pos(1, 0, &p));
    CHECK_STR_EQ(p.state, "OFF");
    CHECK(draw_guarded(-1));
}

TEST_CASE(an_output_reads_not_read_until_the_binding_is_read)
{
    fresh_carrier();
    bind_reading_t r;
    memset(&r, 0, sizeof(r));
    r.state = BIND_READ_NONE;
    outbind_init(&r.bind);
    outbind_set_board(&r.bind, RBMOD);
    outputs_screen_set_reading(&r);
    layout_pos_t p;
    CHECK(layout_screen_pos(1, 0, &p));
    CHECK_STR_EQ(p.state, "NOT READ");
    /* A binding of another board is not this board's either. */
    fresh();
    ui_board_set(RBMOD);
    CHECK(layout_screen_pos(1, 0, &p));
    CHECK_STR_EQ(p.state, "NOT READ");
    CHECK(draw_guarded(-1));
}

TEST_CASE(a_board_without_soldered_pins_has_no_positions)
{
    fresh();
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    layout_screen()->reset();
    layout_pos_t p;
    CHECK(!layout_screen_pos(0, 0, &p));
    CHECK(draw_guarded(-1));
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
    CHECK(!layout_screen_pos(1, 0, &p));
    layout_screen_invalidate();
    CHECK(draw_guarded(-1));
    CHECK_STR_EQ(layout_screen()->title, "LAYOUT");
}

TEST_CASE(the_picture_repaints_when_the_binding_moves)
{
    fresh_carrier();
    layout_screen()->enter();
    CHECK(draw_guarded(0));
    /* Framebuffer 0 holds the picture: the next frame leaves it. */
    CHECK(!draw_guarded(0));
    /* Framebuffer 1 does not. */
    CHECK(draw_guarded(1));
    /* A protocol bound on J2-2 moves it, in every framebuffer. */
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    outbind_set_proto(&b, (uint8_t)proto_row("SERVO PWM"));
    CHECK(outbind_toggle(&b, outbind_index_of(RBMOD, 4u)));
    outputs_screen_set_binding(&b);
    CHECK(draw_guarded(0));
    CHECK(draw_guarded(1));
    CHECK(!draw_guarded(1));
    /* As does a change of board. */
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    CHECK(draw_guarded(0));
    /* And an invalidation, as a change of language or theme makes. */
    layout_screen_invalidate();
    CHECK(draw_guarded(0));
    /* A framebuffer index out of range is drawn and never cached. */
    CHECK(draw_guarded(3));
    CHECK(draw_guarded(3));
}

TEST_CASE(a_binding_of_this_board_after_one_of_another_repaints)
{
    /* OUTPUTS holds another board's binding, read: NOT READ. */
    fresh();
    ui_board_set(RBMOD);
    layout_screen()->reset();
    layout_screen()->enter();
    layout_pos_t p;
    CHECK(layout_screen_pos(1, 0, &p));
    CHECK_STR_EQ(p.state, "NOT READ");
    CHECK(draw_guarded(0));
    CHECK(!draw_guarded(0));
    /* The carrier's binding with every output OFF: the reading's state and
     * every position's protocol stay, the rows read OFF, and it repaints. */
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    outputs_screen_set_binding(&b);
    CHECK(layout_screen_pos(1, 0, &p));
    CHECK(strcmp(p.state, "NOT READ") != 0);
    CHECK(draw_guarded(0));
}

/* A canvas the screen was last drawn into by draw_on(). */
static gfx_color_t s_px[GUARD_CANVAS_PIXELS(RIG_W, UI_BODY_H)];
static gfx_canvas_t s_c;

/* The screen drawn for @p board, nothing bound, read. */
static void draw_on(uint16_t board)
{
    fresh();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, board);
    outputs_screen_set_binding(&b);
    ui_board_set(board);
    layout_screen()->reset();
    guard_canvas_t g;
    guard_canvas_init(&g, &s_c, s_px, RIG_W, UI_BODY_H);
    layout_screen()->render(&s_c, -1);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
}

TEST_CASE(the_servo_nodes_keep_their_columns)
{
    /* Boards 3 and 4: J1 and J2 in two columns of 320px from x 16, a row
     * of 72px for each of their positions from y 56 at 80px apart, as
     * before the carrier's wall order; only the carrier draws the wall. */
    static const uint16_t k_boards[2] = { (uint16_t)OUTBIND_BOARD_RSN,
                                          (uint16_t)OUTBIND_BOARD_RSN9 };
    for (unsigned n = 0; n < 2u; ++n) {
        draw_on(k_boards[n]);
        const outbind_roles_t *r = outbind_roles(k_boards[n]);
        CHECK(r != NULL);
        for (int k = 0; r != NULL && k < (int)r->conn_count && k < 2; ++k) {
            const int x = 16 + k * (320 + 16);
            for (int p = 0; p < (int)r->conns[k].count && p < 4; ++p) {
                CHECK_EQ(gfx_pixel_get(&s_c, x + 290, 56 + p * 80 + 66),
                         UI_PANEL);
            }
            /* No row past the connector's positions. */
            const int past = (int)r->conns[k].count;
            if (past < 4) {
                CHECK(gfx_pixel_get(&s_c, x + 290, 56 + past * 80 + 66)
                      != UI_PANEL);
            }
        }
        /* The other connectors' column from x 688. */
        CHECK_EQ(gfx_pixel_get(&s_c, 688 + 290, 56 + 40), UI_PANEL);
    }
    /* The carrier: its cards, 115px wide from x 16, at y 44. */
    draw_on(RBMOD);
    CHECK_EQ(gfx_pixel_get(&s_c, 16 + 100, 44 + 114), UI_PANEL);
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
}

int main(void)
{
    RUN(j1_and_j2_follow_the_connectors_position_order);
    RUN(a_servo_output_shows_the_protocol_bound_on_it);
    RUN(an_output_reads_not_read_until_the_binding_is_read);
    RUN(a_board_without_soldered_pins_has_no_positions);
    RUN(the_picture_repaints_when_the_binding_moves);
    RUN(a_binding_of_this_board_after_one_of_another_repaints);
    RUN(the_servo_nodes_keep_their_columns);
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
    return test_summary("layout_screen");
}
