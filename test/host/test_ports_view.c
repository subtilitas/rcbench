/**
 * @file
 * @brief The rbmod carrier's ports as the bench case shows them
 *        (ports_view.h): the positions in wall order, what is lit, and
 *        nothing off the carrier.
 *
 * Cases:
 * - nothing_is_drawn_off_the_carrier
 * - a_gpio_lights_its_connector_position
 * - a_connector_runs_positions_1_to_4_left_to_right
 * - the_card_and_the_band_stay_inside_their_canvas
 * - v1_has_gnd_on_top_and_v2_the_signal
 * - the_band_scales_with_its_px_per_mm
 * - a_rail_frames_its_two_j2_positions
 * - a_jst_row_frames_its_pin_and_refuses_a_narrow_box
 * - a_row_draws_the_connector_it_names
 * - a_refusal_fits_the_half_width_entry
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "greatest.h"
#include "guard_canvas.h"

#include "out_bind.h"
#include "ports_view.h"
#include "settings.h"
#include "settings_sensors.h"
#include "ui_board.h"
#include "ui_text.h"
#include "ui_theme.h"

#include "rbmod_told.h"
#include "../../shared/ui/outputs/ports_view_test.h"

#define W 600
#define H 420

static gfx_color_t s_px[GUARD_CANVAS_PIXELS(W, H)];
static guard_canvas_t s_g;
static gfx_canvas_t s_c;

/* A clear canvas with guards, the dark theme. */
static void canvas(void)
{
    ui_theme_set(UI_THEME_DARK);
    guard_canvas_init(&s_g, &s_c, s_px, W, H);
    gfx_fill_rect(&s_c, 0, 0, W, H, 0u);
}

/* The canvas's pixels other than 0: what a call drew. */
static unsigned drawn(void)
{
    unsigned n = 0u;
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            n += gfx_pixel_get(&s_c, x, y) != 0u ? 1u : 0u;
        }
    }
    return n;
}

/* The board recorded and its pins held, as the link does. */
static void board(uint16_t b)
{
    settings_init();
    ui_board_set(b);
    rbmod_told();
    (void)ui_board_apply_pins(NULL);
}

/* The S pin of compact position @p pos drawn at (0, 0), pitch 64. */
static gfx_color_t conn_s_pin(int pos)
{
    const int cx = 18 + (pos - 1) * 64 + 32;
    return gfx_pixel_get(&s_c, cx, 24 + 10);
}

TEST_CASE(nothing_is_drawn_off_the_carrier)
{
    board((uint16_t)OUTBIND_BOARD_UNKNOWN);
    CHECK(!ports_view_on());
    CHECK_EQ(ports_view_lit_gpios(~(uint64_t)0u), 0u);
    canvas();
    ports_view_card(&s_c, gfx_rect_make(0, 0, W, H), 0xFFu);
    CHECK_EQ(ports_view_conn(&s_c, 0, 7, true, 64, 0xFFu), 7);
    ports_view_band(&s_c, 0, 0, 275, true, 0xFFu);
    CHECK(!ports_view_rail(&s_c, gfx_rect_make(0, 0, W, 40), 'A'));
    static const char *const pins[2] = { "TX", "RX" };
    CHECK(!ports_view_jst(&s_c, gfx_rect_make(0, 0, W, 40), "J6", pins, 2,
                          0));
    ports_view_decor(&s_c, SET_PDMINI_TX, gfx_rect_make(0, 0, W, 40));
    CHECK_EQ(drawn(), 0u);
    CHECK_EQ(guard_canvas_touched(&s_g), 0u);
}

TEST_CASE(a_gpio_lights_its_connector_position)
{
    board((uint16_t)OUTBIND_BOARD_RBMOD);
    CHECK(ports_view_on());
    /* From the left: GPIO 1, 2, 4, 5, then 15, 14, 13, 0. */
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 5), PORTS_J2(4));
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 4), PORTS_J2(3));
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 2), PORTS_J2(2));
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 1), PORTS_J2(1));
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 0), PORTS_J1(4));
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 13), PORTS_J1(3));
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 14), PORTS_J1(2));
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 15), PORTS_J1(1));
    /* A pin on no connector lights nothing. */
    CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << 16), 0u);
    CHECK_EQ(ports_view_lit_gpios(0u), 0u);
}

TEST_CASE(a_connector_runs_positions_1_to_4_left_to_right)
{
    board((uint16_t)OUTBIND_BOARD_RBMOD);
    canvas();
    CHECK_EQ(ports_view_conn(&s_c, 0, 0, true, 64, PORTS_J1(1)),
             PORTS_CONN_H);
    /* Position 1 at the left, lit; 4 at the right, not. */
    CHECK_EQ(conn_s_pin(1), UI_ACCENT);
    CHECK_EQ(conn_s_pin(4), UI_TEXT);
    CHECK_EQ(conn_s_pin(2), UI_TEXT);
    canvas();
    (void)ports_view_conn(&s_c, 0, 0, false, 64, PORTS_J2_ALL);
    for (int pos = 1; pos <= 4; ++pos) {
        CHECK_EQ(conn_s_pin(pos), UI_ACCENT);
    }
    /* Too narrow a position draws nothing. */
    canvas();
    CHECK_EQ(ports_view_conn(&s_c, 0, 9, false, 40, 0u), 9);
    CHECK_EQ(drawn(), 0u);
    CHECK_EQ(guard_canvas_touched(&s_g), 0u);
}

TEST_CASE(the_card_and_the_band_stay_inside_their_canvas)
{
    board((uint16_t)OUTBIND_BOARD_RBMOD);
    canvas();
    ports_view_card(&s_c, gfx_rect_make(0, 0, 512, PORTS_CARD_H),
                    PORTS_J2(3) | PORTS_J1(1));
    CHECK(drawn() > 0u);
    CHECK_EQ(guard_canvas_touched(&s_g), 0u);
    /* The band with its notes, the case's 171.28mm at 3.4px/mm. */
    canvas();
    ports_view_band(&s_c, 4, 4, 340, true, PORTS_J1_ALL);
    CHECK(drawn() > 0u);
    CHECK_EQ(guard_canvas_touched(&s_g), 0u);
    /* No scale draws nothing. */
    canvas();
    ports_view_band(&s_c, 0, 0, 0, true, 0u);
    CHECK_EQ(drawn(), 0u);
}

/* The colour of row @p row, 0 on top, of J1's position 1 in the pair's
 * drawing: the first pin of the second connector. */
static gfx_color_t row_at(int row)
{
    /* ports_view_card(): 6px in, the tags' 22px, J2's 4 x 58px, 12px, half a
     * position; 8px down, the heading's 32px, 9px and 30px a row. */
    return gfx_pixel_get(&s_c, 6 + 22 + 4 * 58 + 12 + 29,
                         8 + 32 + 9 + 30 * row + 7);
}

TEST_CASE(v1_has_gnd_on_top_and_v2_the_signal)
{
    board((uint16_t)OUTBIND_BOARD_RBMOD);
    canvas();
    ports_view_card(&s_c, gfx_rect_make(0, 0, 512, PORTS_CARD_H), 0u);
    CHECK_EQ(row_at(0), UI_TEXT);
    CHECK_EQ(row_at(1), UI_DANGER);
    CHECK_EQ(row_at(2), UI_TEXT_FAINT);
    CHECK_EQ(ports_view_lit_gpios(1ull << 15), PORTS_J1(1));
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V1);
    canvas();
    ports_view_card(&s_c, gfx_rect_make(0, 0, 512, PORTS_CARD_H), 0u);
    CHECK_EQ(row_at(0), UI_TEXT_FAINT);
    CHECK_EQ(row_at(1), UI_DANGER);
    CHECK_EQ(row_at(2), UI_TEXT);
    /* Lit, the signal is the bottom one, on GPIO 14's position 1. */
    CHECK_EQ(ports_view_lit_gpios(1ull << 15), PORTS_J1(4));
    CHECK_EQ(ports_view_lit_gpios(1ull << 14), PORTS_J1(1));
    canvas();
    ports_view_card(&s_c, gfx_rect_make(0, 0, 512, PORTS_CARD_H),
                    PORTS_J1(1));
    CHECK_EQ(row_at(0), UI_TEXT_FAINT);
    CHECK_EQ(row_at(2), UI_ACCENT);
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
}

TEST_CASE(the_band_scales_with_its_px_per_mm)
{
    int w = 0, h = 0;
    ports_view_band_size(100, &w, &h);
    CHECK_EQ(w, 171);       /* 171.28mm */
    CHECK_EQ(h, 19);        /* 4mm to 23mm */
    ports_view_band_size(560, &w, &h);
    CHECK_EQ(w, 959);
    CHECK_EQ(h, 106);
    ports_view_band_size(560, NULL, NULL);
}

TEST_CASE(a_rail_frames_its_two_j2_positions)
{
    board((uint16_t)OUTBIND_BOARD_RBMOD);
    /* Rail A is positions 1 and 2, the left two cells; B 3 and 4. */
    canvas();
    CHECK(ports_view_rail(&s_c, gfx_rect_make(0, 0, 200, 30), 'A'));
    CHECK_EQ(gfx_pixel_get(&s_c, 28 + 2, 10), UI_ACCENT);
    CHECK(gfx_pixel_get(&s_c, 28 + 3 * 30 + 2, 10) != UI_ACCENT);
    canvas();
    CHECK(ports_view_rail(&s_c, gfx_rect_make(0, 0, 200, 30), 'B'));
    CHECK(gfx_pixel_get(&s_c, 28 + 2, 10) != UI_ACCENT);
    CHECK_EQ(gfx_pixel_get(&s_c, 28 + 3 * 30 + 2, 10), UI_ACCENT);
    /* Too small a box: nothing. */
    CHECK(!ports_view_rail(&s_c, gfx_rect_make(0, 0, 100, 30), 'A'));
    CHECK(!ports_view_rail(&s_c, gfx_rect_make(0, 0, 200, 20), 'A'));
    CHECK_EQ(guard_canvas_touched(&s_g), 0u);
}

TEST_CASE(a_jst_row_frames_its_pin_and_refuses_a_narrow_box)
{
    board((uint16_t)OUTBIND_BOARD_RBMOD);
    static const char *const pins[4] = { "+15V", "TX", NULL, "GND" };
    canvas();
    CHECK(ports_view_jst(&s_c, gfx_rect_make(0, 0, 300, 30), "J6", pins, 4,
                         1));
    const int x0 = gfx_text_width(&gfx_font_10x20, "J6", 1) + 8;
    /* Pin 2 framed in the accent, its dot too; pin 1's dot is +. */
    CHECK_EQ(gfx_pixel_get(&s_c, x0 + 44 + 2, 15), UI_ACCENT);
    CHECK_EQ(gfx_pixel_get(&s_c, x0 + 44 + 8, 14), UI_ACCENT);
    CHECK_EQ(gfx_pixel_get(&s_c, x0 + 8, 14), UI_DANGER);
    CHECK(!ports_view_jst(&s_c, gfx_rect_make(0, 0, 100, 30), "J6", pins, 4,
                          1));
    CHECK(!ports_view_jst(&s_c, gfx_rect_make(0, 0, 300, 20), "J6", pins, 4,
                          1));
    CHECK(!ports_view_jst(&s_c, gfx_rect_make(0, 0, 300, 30), "J6", pins, 5,
                          1));
    CHECK(!ports_view_jst(&s_c, gfx_rect_make(0, 0, 300, 30), NULL, pins, 4,
                          1));
    CHECK(!ports_view_jst(&s_c, gfx_rect_make(0, 0, 300, 30), "J6", NULL, 4,
                          1));
    CHECK_EQ(guard_canvas_touched(&s_g), 0u);
}

TEST_CASE(a_row_draws_the_connector_it_names)
{
    board((uint16_t)OUTBIND_BOARD_RBMOD);
    const gfx_rect_t box = gfx_rect_make(0, 0, 300, 30);
    static const setting_id_t named[] = { SET_PDMINI_TX, SET_PDMINI_RX,
                                          SET_SENSE_SDA, SET_SENSE_SCL };
    for (size_t i = 0; i < sizeof(named) / sizeof(named[0]); ++i) {
        canvas();
        ports_view_decor(&s_c, named[i], box);
        CHECK(drawn() > 0u);
    }
    /* 0x40's channels at a rail: J2.  The ui_board_apply_pins() above put
     * CH1 on rail B and CH2 on rail A; CH3 watches the PROG 5V. */
    canvas();
    ports_view_decor(&s_c, SET_INA_W(0), box);
    CHECK(drawn() > 0u);
    canvas();
    ports_view_decor(&s_c, SET_INA_W(1), box);
    CHECK(drawn() > 0u);
    canvas();
    ports_view_decor(&s_c, SET_INA_W(2), box);
    CHECK_EQ(drawn(), 0u);
    /* A row that names no connector: nothing. */
    canvas();
    ports_view_decor(&s_c, SET_SERVO_TARGET, box);
    CHECK_EQ(drawn(), 0u);
    CHECK_EQ(guard_canvas_touched(&s_g), 0u);
}

TEST_CASE(a_refusal_fits_the_half_width_entry)
{
    /* The entries beside J1 and J2: SERVO's PORT list (OV_COL_W, 295px)
     * and KST's and HITEC's ((620 - 30) / 2), 48px tall. */
    const gfx_rect_t r = gfx_rect_make(10, 10, 295, 48);
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        char why[64];
        (void)snprintf(why, sizeof(why), TR(PC_SLICE), "J1-4", 0u,
                       "J2-1", 1u);
        const int lines = ports_view_entry(NULL, r, why, 0u, 0xFFFFu, false);
        CHECK(lines >= 2);
        CHECK(lines * 18 - 2 <= r.h - 8);
        /* The port's name opens the first line, whole. */
        CHECK(gfx_text_width(&gfx_font_8x16, "J1-4", 1) <= r.w - 20);
        canvas();
        CHECK_EQ(ports_view_entry(&s_c, r, why, UI_PANEL_SUNK, UI_WARN,
                                  false), lines);
        unsigned warn = 0u;
        for (int x = r.x + 10; x < r.x + 10 + 7 * 8; ++x) {
            for (int y = r.y; y < r.y + r.h / 2; ++y) {
                warn += gfx_pixel_get(&s_c, x, y) == UI_WARN ? 1u : 0u;
            }
        }
        CHECK(warn > 0u);
        CHECK_EQ(guard_canvas_touched(&s_g), 0u);
    }
    ui_text_set_language(UI_LANG_EN);
    /* An entry that fits keeps the 10 x 20 face on one line. */
    CHECK_EQ(ports_view_entry(NULL, r, "J1-2 PROG PORT", 0u, 0u, false), 1);
    CHECK_EQ(ports_view_entry(NULL, r, NULL, 0u, 0u, false), 1);
}

/** @brief The canvas's pixels of colour @p col in columns @p x0 to @p x1. */
static unsigned inked(gfx_color_t col, int x0, int x1)
{
    unsigned n = 0u;
    for (int y = 0; y < H; ++y) {
        for (int x = x0; x < x1; ++x) {
            n += gfx_pixel_get(&s_c, x, y) == col ? 1u : 0u;
        }
    }
    return n;
}

/* The version not read: J1 lights nothing, names no pin and no S, + or GND,
 * and says so; J2 lights its positions, in no order of the rows either.  What
 * is drawn does not depend on the version kept nor on the port asked for. */
TEST_CASE(without_the_version_the_drawing_claims_nothing)
{
    static gfx_color_t was[W * H];
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        for (unsigned k = 0u; k < 3u; ++k) {    /* J1, the card, the band */
            for (unsigned v = 0u; v < 4u; ++v) {
                board((uint16_t)OUTBIND_BOARD_RBMOD);
                ui_text_set_language((ui_lang_t)lang);
                outbind_rbmod_rev_set((v & 1u) != 0u ? OUTBIND_RBMOD_V1
                                                     : OUTBIND_RBMOD_V2);
                rbmod_untold((v & 1u) != 0u ? BOARD_REV_NONE : BOARD_REV_OLD);
                const uint8_t lit = (v & 2u) != 0u ? PORTS_J1(2) : 0u;
                canvas();
                if (k == 0u) {
                    CHECK_EQ(ports_view_conn(&s_c, 0, 0, true, 64, lit),
                             PORTS_CONN_H);
                    CHECK(inked(UI_WARN, 0, W) > 0u);   /* the line */
                    CHECK_EQ(conn_s_pin(3), UI_TEXT_DIM);
                } else if (k == 1u) {
                    ports_view_card(&s_c,
                                    gfx_rect_make(0, 0, 512, PORTS_CARD_H),
                                    lit);
                    CHECK(inked(UI_WARN, 0, W) > 0u);
                    for (int row = 0; row < 3; ++row) {
                        CHECK_EQ(row_at(row), UI_TEXT_DIM);
                    }
                } else {
                    ports_view_band(&s_c, 0, 0, 275, false, lit);
                }
                CHECK_EQ(guard_canvas_touched(&s_g), 0u);
                for (int y = 0; y < H; ++y) {
                    for (int x = 0; x < W; ++x) {
                        const gfx_color_t p = gfx_pixel_get(&s_c, x, y);
                        if (v == 0u) {
                            was[y * W + x] = p;
                        } else if (p != was[y * W + x]) {
                            T_FAIL("drawing %u version %u: %d,%d differs", k,
                                   v, x, y);
                            y = H;
                            break;
                        }
                    }
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    /* J2's positions are the same on both versions and light. */
    canvas();
    (void)ports_view_conn(&s_c, 0, 0, false, 64, PORTS_J2(3));
    CHECK_EQ(conn_s_pin(3), UI_ACCENT);
    CHECK_EQ(conn_s_pin(1), UI_TEXT_DIM);
    /* LAYOUT's wall shows the version chosen there. */
    canvas();
    ports_view_band(&s_c, 0, 0, 340, true, 0u);
    const unsigned plus = inked(UI_DANGER, 0, W);
    CHECK(plus > 0u);
    rbmod_told();
    canvas();
    ports_view_band(&s_c, 0, 0, 340, true, 0u);
    CHECK_EQ(inked(UI_DANGER, 0, W), plus);
    canvas();
    (void)ports_view_conn(&s_c, 0, 0, true, 64, 0u);
    CHECK_EQ(inked(UI_WARN, 0, W), 0u);
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
}

int main(void)
{
    RUN(nothing_is_drawn_off_the_carrier);
    RUN(a_gpio_lights_its_connector_position);
    RUN(a_connector_runs_positions_1_to_4_left_to_right);
    RUN(the_card_and_the_band_stay_inside_their_canvas);
    RUN(v1_has_gnd_on_top_and_v2_the_signal);
    RUN(the_band_scales_with_its_px_per_mm);
    RUN(a_rail_frames_its_two_j2_positions);
    RUN(a_jst_row_frames_its_pin_and_refuses_a_narrow_box);
    RUN(a_row_draws_the_connector_it_names);
    RUN(a_refusal_fits_the_half_width_entry);
    RUN(without_the_version_the_drawing_claims_nothing);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
    return test_summary("ports_view");
}
