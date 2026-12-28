/**
 * @file
 * @brief The display node's graph screen without hardware
 *         (firmware/node/main/screen/node_gview.c).
 *
 * The failures this is about: a value or a total written past its box or
 * with a space before its unit, -0.0A, a name that runs into the LIGHT
 * chip, a frame that redraws what did not change or a change that redraws
 * more than its part, a tile whose digits reach its foot, a PEAK mark off its column, and a grid that skips
 * the axis' top.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "f5b_replay.h"
#include "gfx_damage.h"
#include "nui.h"
#include "ui_theme.h"
#include "node_gview.h"
#include "node_store.h"

/** @brief The frame the render cases draw into. */
static gfx_color_t s_fb[320 * 240];
/** @brief The graph model and the screen's model. */
static ng_t s_g;
static ngv_model_t s_m;

/**
 * @brief A card's text.
 * @param q NV_Q_*.  @param v The value.
 * @return The text, in a static buffer.
 */
static const char *card(int q, int32_t v)
{
    static char b[12];
    if (ngv_fmt_card(q, v, b, sizeof b) == 0u) {
        (void)strcpy(b, "?");
    }
    return b;
}

/**
 * @brief The F5B replay into s_g and s_m: 5s rest, then @p run_ms.
 * @param run_ms The last window's end after the throttle, ms.
 */
static void replay(int run_ms)
{
    ng_init(&s_g);
    rcnode_pwr_win_t w;
    for (int t = -4980; t <= run_ms; t += 20) {
        f5b_window((int64_t)t * 1000, (uint32_t)(10000000 + t * 1000), &w);
        ng_window(&s_g, &w);
    }
    memset(&s_m, 0, sizeof s_m);
    ngv_fill(&s_m, &s_g);
    s_m.f.ok = true;
    s_m.f.val[NV_Q_V] = 34450;
    s_m.f.val[NV_Q_A] = 172000;
    s_m.f.val[NV_Q_W] = 5923000;
}

TEST_CASE(cards_write_their_values_rounded_and_clamped)
{
    CHECK_STR_EQ(card(NV_Q_V, 34450), "34.45");
    CHECK_STR_EQ(card(NV_Q_V, 40255), "40.26");
    CHECK_STR_EQ(card(NV_Q_V, -10), "0.00");
    CHECK_STR_EQ(card(NV_Q_V, 200000), "99.99");
    CHECK_STR_EQ(card(NV_Q_A, 700), "0.7");
    CHECK_STR_EQ(card(NV_Q_A, -49), "0.0");
    CHECK_STR_EQ(card(NV_Q_A, -24900), "-24.9");
    CHECK_STR_EQ(card(NV_Q_A, 99949), "99.9");
    CHECK_STR_EQ(card(NV_Q_A, 99950), "100");
    CHECK_STR_EQ(card(NV_Q_A, 195700), "196");
    CHECK_STR_EQ(card(NV_Q_A, -150000), "-150");
    CHECK_STR_EQ(card(NV_Q_A, INT32_MIN), "-9999");
    CHECK_STR_EQ(card(NV_Q_A, INT32_MAX), "9999");
    CHECK_STR_EQ(card(NV_Q_W, 6367400), "6367");
    CHECK_STR_EQ(card(NV_Q_W, 499), "0");
    CHECK_STR_EQ(card(NV_Q_W, INT32_MAX), "99999");
    CHECK_STR_EQ(card(NV_Q_W, INT32_MIN), "-9999");
    char b[12];
    CHECK_EQ(ngv_fmt_card(NV_Q_N, 0, b, sizeof b), 0u);
    CHECK_EQ(ngv_fmt_card(NV_Q_V, 0, b, 7u), 0u);
}

TEST_CASE(totals_write_wh_and_ah_without_a_space)
{
    char b[16];
    CHECK_EQ(ngv_fmt_wh(0, b, sizeof b), 6u);
    CHECK_STR_EQ(b, "0.00Wh");
    (void)ngv_fmt_wh(1224, b, sizeof b);
    CHECK_STR_EQ(b, "1.22Wh");
    (void)ngv_fmt_wh(-5, b, sizeof b);
    CHECK_STR_EQ(b, "0.00Wh");
    (void)ngv_fmt_wh(INT64_MAX, b, sizeof b);
    CHECK_STR_EQ(b, "9999.99Wh");
    (void)ngv_fmt_ah(35, b, sizeof b);
    CHECK_STR_EQ(b, "0.035Ah");
    (void)ngv_fmt_ah(-5, b, sizeof b);
    CHECK_STR_EQ(b, "-0.005Ah");
    (void)ngv_fmt_ah(INT64_MIN, b, sizeof b);
    CHECK_STR_EQ(b, "-999.999Ah");
    CHECK_EQ(ngv_fmt_ah(0, b, 11u), 0u);
}

TEST_CASE(every_text_fits_its_box)
{
    /* The cards' widest values between the card's edge and the unit. */
    static const int32_t wide[][2] = {
        { NV_Q_V, 99999 }, { NV_Q_A, -99900 }, { NV_Q_A, -9999000 },
        { NV_Q_W, 99999000 }, { NV_Q_W, -9999000 },
    };
    for (size_t k = 0; k < sizeof wide / sizeof wide[0]; ++k) {
        CHECK(gfx_text_width(&gfx_font_16x28, card((int)wide[k][0], wide[k][1]), 1)
              <= NGV_VAL_R - NGV_CARD_X - 2);
    }
    CHECK(NGV_VAL_R + 2 + 12 <= NGV_CARD_X + NGV_CARD_W);
    /* The top bar: a name of 16 at 6 x 12, the clock, the cells. */
    CHECK(gfx_text_width(&gfx_font_6x12, "0123456789ABCDEF", 1) <= NGV_NAME_W);
    CHECK(gfx_text_width(&gfx_font_8x16, "RPN", 1) <= NGV_NAME_W);
    CHECK(NGV_NAME_X + NGV_NAME_W <= NGV_CHIP_X);
    CHECK(gfx_text_width(&gfx_font_8x16, "99:59.9", 1) <= NGV_LINK_X - NGV_CLOCK_X);
    CHECK(gfx_text_width(&gfx_font_8x16, "99S", 1) <= NGV_CELLS_R - NGV_LINK_X - 12);
    CHECK(gfx_text_width(&gfx_font_6x12, "LIGHT:TMP", 1) <= NGV_CHIP_W);
    /* The totals line. */
    char b[16];
    (void)ngv_fmt_wh(INT64_MAX, b, sizeof b);
    CHECK(gfx_text_width(&gfx_font_10x20, b, 1) <= NGV_AH_X - NGV_WH_X - 4);
    (void)ngv_fmt_ah(INT64_MIN, b, sizeof b);
    CHECK(gfx_text_width(&gfx_font_10x20, b, 1) <= nv_reset_rect().x - NGV_AH_X - 4);
    CHECK(gfx_text_width(&gfx_font_10x20, "MAX 150C", 1) <= NGV_TOT_W - NGV_MAX_X - 4);
    /* RESET: the foot row's slot 2, 96 x 48px, right of the totals. */
    CHECK(NGV_TOT_W <= nv_reset_rect().x);
    CHECK_EQ(nv_reset_rect().h, 48);
    CHECK_EQ(NGV_TOT_Y, nv_reset_rect().y);
    CHECK(nv_reset_rect().y + nv_reset_rect().h <= 240);
    /* The tiles' names and "--"; the PEAK text in the graph. */
    CHECK(gfx_text_width(&gfx_font_6x12, "SHUNT", 1) <= NGV_TILE_W - 4);
    CHECK(gfx_text_width(&gfx_font_10x20, "--", 1) <= NGV_TILE_W - 4);
    CHECK(gfx_text_width(&gfx_font_6x12, "PEAK 9999A", 1) <= NGV_GW - 48);
    /* The screen's parts inside the screen and clear of each other. */
    CHECK(NGV_CARD_X + NGV_CARD_W <= NGV_GX);
    CHECK(NGV_GX + NGV_GW <= 320);
    CHECK(NGV_GY + NGV_GH <= NGV_TILE_Y);
    CHECK(NGV_TILE_X + 7 * NGV_TILE_P + NGV_TILE_W <= 320);
    CHECK(NGV_TILE_Y + NGV_TILE_H <= NGV_TOT_Y);
    CHECK(NGV_CARD_Y + 2 * NGV_CARD_P + NGV_CARD_H <= NGV_TILE_Y);
    CHECK(NGV_PX0 + NGV_COLS <= NGV_GX + NGV_GW - 1);
}

TEST_CASE(the_title_is_the_name_else_rpn)
{
    ngv_model_t m;
    memset(&m, 0, sizeof m);
    CHECK_STR_EQ(ngv_title(&m), "RPN");
    CHECK_STR_EQ(ngv_title(NULL), "RPN");
    (void)strcpy(m.name, "F5B BENCH");
    CHECK_STR_EQ(ngv_title(&m), "F5B BENCH");
}

TEST_CASE(the_grid_steps_with_the_axis_top)
{
    CHECK_EQ(ngv_grid_step(50000), 10000);
    CHECK_EQ(ngv_grid_step(100000), 25000);
    CHECK_EQ(ngv_grid_step(200000), 50000);
    CHECK_EQ(ngv_grid_step(300000), 100000);
    CHECK_EQ(ngv_grid_step(500000), 100000);
    /* Each step divides its top: a gridline at the top. */
    static const int32_t tops[] = { 50000, 100000, 200000, 300000, 500000 };
    for (size_t k = 0; k < sizeof tops / sizeof tops[0]; ++k) {
        CHECK_EQ(tops[k] % ngv_grid_step(tops[k]), 0);
    }
}

TEST_CASE(a_render_draws_all_once_then_nothing_for_the_same_model)
{
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, 320, 240, 0);
    replay(1000);
    ngv_view_t v;
    ngv_view_init(&v);
    CHECK(ngv_render(&v, &c, &s_m) >= 9);
    CHECK_EQ(ngv_render(&v, &c, &s_m), 0);
    CHECK_EQ(ngv_render(NULL, &c, &s_m), 0);
    /* The fill, the current line and the PEAK mark are on the screen. */
    CHECK(s_m.peak);
    const int x = NGV_PX0 + s_m.peak_col;
    bool amp = false;
    for (int y = NGV_PY0; y <= NGV_PY1; ++y) {
        amp = amp || gfx_pixel_get(&c, x, y) == nui_color(UI_C_CURR);
    }
    CHECK(amp);
    /* The triangle's tip sits above the peak's row. */
    const int span = s_m.ax.a_top - s_m.ax.a_bot;
    const int y_pk = NGV_PY1 - (int)(((int64_t)s_m.peak_ma - s_m.ax.a_bot)
                                     * (NGV_PY1 - NGV_PY0) / span);
    CHECK_EQ(gfx_pixel_get(&c, x, y_pk - 3), NUI_C_TEXT);
}

TEST_CASE(a_changed_value_draws_its_card_only)
{
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, 320, 240, 0);
    replay(1000);
    ngv_view_t v;
    ngv_view_init(&v);
    (void)ngv_render(&v, &c, &s_m);
    s_m.f.val[NV_Q_A] = 171000;
    gfx_damage_t d;
    gfx_damage_init(&d, &c);
    gfx_damage_reset(&d);
    gfx_damage_attach(&d);
    CHECK_EQ(ngv_render(&v, &c, &s_m), 1);
    gfx_damage_attach(NULL);
    gfx_rect_t r[GFX_DAMAGE_MAX_RECTS];
    const int n = gfx_damage_rects(&d, r, GFX_DAMAGE_MAX_RECTS);
    CHECK(n >= 1);
    for (int i = 0; i < n; ++i) {
        CHECK(r[i].x >= NGV_CARD_X && r[i].x + r[i].w <= NGV_CARD_X + NGV_CARD_W);
    }
    /* A new window moves the graph: the graph alone. */
    rcnode_pwr_win_t w;
    f5b_window(1020000, 10000000 + 1020000, &w);
    ng_window(&s_g, &w);
    ngv_fill(&s_m, &s_g);
    CHECK_EQ(ngv_render(&v, &c, &s_m), 1);
    /* The clock moves the clock alone; the link's language RESET's label
     * alone. */
    s_m.clock_ds += 1u;
    CHECK_EQ(ngv_render(&v, &c, &s_m), 1);
    s_m.lang = RCNODE_LANG_DE;
    s_m.linked = true;
    CHECK_EQ(ngv_render(&v, &c, &s_m), 2);   /* the link mark, RESET */
    CHECK_STR_EQ(v.reset, "LÖSCHEN");
    /* The LIGHT chip's slot draws when the chip changes. */
    s_m.chip.show = true;
    s_m.chip.face = GFX_RGB(26, 217, 242);
    (void)strcpy(s_m.chip.text, "LIGHT:PWR");
    CHECK_EQ(ngv_render(&v, &c, &s_m), 1);
    CHECK_EQ(gfx_pixel_get(&c, NGV_CHIP_X + 2, NGV_CHIP_Y + 1), GFX_RGB(26, 217, 242));
}

TEST_CASE(no_values_show_dashes_and_no_run_shows_zero_totals)
{
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, 320, 240, 0);
    ngv_model_t m;
    memset(&m, 0, sizeof m);
    ng_init(&s_g);
    ngv_fill(&m, &s_g);
    CHECK(!m.peak);
    CHECK(!m.totals);
    CHECK_EQ(m.cells, 0);
    CHECK_EQ(m.col[0].a, NG_NONE);
    ngv_view_t v;
    ngv_view_init(&v);
    CHECK(ngv_render(&v, &c, &m) > 0);
    CHECK_STR_EQ(v.card[NV_Q_V], "--");
    CHECK_STR_EQ(v.name, "RPN");
    m.unread = NST_CH_I228;
    for (uint8_t l = 0u; l < 2u; ++l) {
        m.lang = l;
        CHECK(ngv_render(&v, &c, &m) > 0);
        CHECK_STR_EQ(v.name, l == RCNODE_LANG_DE ? "ADRESSE UNLESBAR"
                                                 : "ADDRESS UNREADABLE");
        CHECK(gfx_text_width(&gfx_font_6x12, v.name, 1) <= NGV_NAME_W);
    }
    m.lang = RCNODE_LANG_EN;
    m.unread = 0u;
    CHECK(ngv_render(&v, &c, &m) > 0);
    CHECK_STR_EQ(v.name, "RPN");
    CHECK_STR_EQ(v.tot[0], "0.00Wh");
    CHECK_STR_EQ(v.tot[1], "0.000Ah");
    CHECK_STR_EQ(v.clock, "00:00.0");
    CHECK_STR_EQ(v.cells, "");
}

TEST_CASE(tiles_take_the_panels_colour_stops_and_write_whole_degrees)
{
    CHECK_EQ(ngv_heat(-40000), nui_color(UI_C_POWER));
    CHECK_EQ(ngv_heat(24000), nui_color(UI_C_POWER));
    CHECK_EQ(ngv_heat(35000), nui_color(UI_C_OK));
    CHECK_EQ(ngv_heat(50000), nui_color(UI_C_WARN));
    CHECK_EQ(ngv_heat(70000), nui_color(UI_C_DANGER));
    CHECK_EQ(ngv_heat(150000), nui_color(UI_C_DANGER));
    /* Halfway from 50C to 70C: (255, 121, 45), truncated. */
    CHECK_EQ(ngv_heat(60000), GFX_RGB(255, 121, 45));
    char b[12];
    CHECK_EQ(ngv_fmt_temp(24499, b, sizeof b), 3u);
    CHECK_STR_EQ(b, "24C");
    (void)ngv_fmt_temp(24500, b, sizeof b);
    CHECK_STR_EQ(b, "25C");
    (void)ngv_fmt_temp(-499, b, sizeof b);
    CHECK_STR_EQ(b, "0C");
    (void)ngv_fmt_temp(-500, b, sizeof b);
    CHECK_STR_EQ(b, "-1C");
    (void)ngv_fmt_temp(127938, b, sizeof b);
    CHECK_STR_EQ(b, "128C");
    (void)ngv_fmt_temp(-128000, b, sizeof b);
    CHECK_STR_EQ(b, "-128C");
    CHECK_EQ(ngv_fmt_temp(0, b, 7u), 0u);
    /* Each reading fits its tile at the face it gets. */
    static const char *const t[] = { "24C", "-9C", "99C", "-40C", "128C",
                                     "-128C", "--" };
    for (size_t k = 0; k < sizeof t / sizeof t[0]; ++k) {
        CHECK(gfx_text_width(ngv_tile_font(t[k]), t[k], 1) <= NGV_TILE_W - 4);
    }
    CHECK(ngv_tile_font("24C") == &gfx_font_10x20);
    CHECK(ngv_tile_font("128C") == &gfx_font_8x16);
    CHECK(ngv_tile_font("-128C") == &gfx_font_6x12);
}

TEST_CASE(a_reading_draws_its_tile_on_its_colour_and_max_the_hottest)
{
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, 320, 240, 0);
    replay(1000);
    s_m.temp[4].ok = true;
    s_m.temp[4].mdeg = 50000;
    s_m.temp[5].ok = true;
    s_m.temp[5].mdeg = 24000;
    ngv_view_t v;
    ngv_view_init(&v);
    (void)ngv_render(&v, &c, &s_m);
    CHECK_STR_EQ(v.tile[4], "50C");
    CHECK_STR_EQ(v.tile[0], "--");
    CHECK_STR_EQ(v.tot[2], "MAX 50C");
    CHECK_EQ(gfx_pixel_get(&c, NGV_TILE_X + 4 * NGV_TILE_P + 1, NGV_TILE_Y + 1),
             nui_color(UI_C_WARN));
    /* A colour that moves within the degree redraws the tiles alone. */
    s_m.temp[4].mdeg = 50490;
    CHECK_EQ(ngv_render(&v, &c, &s_m), 1);
    CHECK_STR_EQ(v.tile[4], "50C");
    /* A sensor lost: "--", MAX the next. */
    s_m.temp[4].ok = false;
    CHECK_EQ(ngv_render(&v, &c, &s_m), 2);
    CHECK_STR_EQ(v.tot[2], "MAX 24C");
}

/**
 * @brief The rows and columns of tile @p k, from its top left corner, that
 *        differ from its face at or under row @p from.
 * @param k    The tile.
 * @param from The first row looked at.
 * @param to   One past the last.
 * @param box  Receives the box of what differs.
 * @return Whether anything does.
 */
static bool tile_ink(int k, int from, int to, gfx_rect_t *box)
{
    const int x0 = NGV_TILE_X + k * NGV_TILE_P;
    const gfx_color_t face = s_fb[(size_t)NGV_TILE_Y * 320u + (size_t)x0];
    int l = NGV_TILE_W, r = -1, t = to, b = -1;
    for (int y = from; y < to; ++y) {
        for (int x = 0; x < NGV_TILE_W; ++x) {
            if (s_fb[(size_t)(NGV_TILE_Y + y) * 320u + (size_t)(x0 + x)] != face) {
                l = x < l ? x : l;
                r = x > r ? x : r;
                t = y < t ? y : t;
                b = y;
            }
        }
    }
    *box = gfx_rect_make(l, t, r - l + 1, b - t + 1);
    return b >= 0;
}

/*
 * The digits and the screen's ground are both dark, so digits that reach
 * the tile's last row read as cut.  Every reading the format can write, in
 * each tile and language: 2px of the tile's face above and below the
 * digits and 1px or more beside them.
 */
TEST_CASE(every_reading_stands_whole_inside_its_tile)
{
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, 320, 240, 0);
    replay(1000);
    for (int lang = 0; lang <= (int)RCNODE_LANG_DE; ++lang) {
        s_m.lang = (uint8_t)lang;
        ngv_view_t v;
        ngv_view_init(&v);
        for (int deg = -1000; deg <= 1000; ++deg) {
            for (int k = 0; k < NGV_TILES; ++k) {
                s_m.temp[k].ok = true;
                s_m.temp[k].mdeg = deg * 1000;
            }
            (void)ngv_render(&v, &c, &s_m);
            for (int k = 0; k < NGV_TILES; ++k) {
                gfx_rect_t name, val;
                if (!tile_ink(k, 0, 12, &name) || !tile_ink(k, 12, NGV_TILE_H, &val)
                    || val.y - (name.y + name.h) < 2
                    || val.y + val.h > NGV_TILE_H - 2
                    || val.x < 1 || val.x + val.w > NGV_TILE_W - 1
                    || name.x < 1 || name.x + name.w > NGV_TILE_W - 1) {
                    T_FAIL("tile %d, language %d, %s: y %d to %d, x %d to %d", k,
                           lang, v.tile[k], val.y, val.y + val.h, val.x, val.x + val.w);
                    return;
                }
            }
        }
    }
}

int main(void)
{
    RUN(cards_write_their_values_rounded_and_clamped);
    RUN(totals_write_wh_and_ah_without_a_space);
    RUN(every_text_fits_its_box);
    RUN(the_title_is_the_name_else_rpn);
    RUN(the_grid_steps_with_the_axis_top);
    RUN(a_render_draws_all_once_then_nothing_for_the_same_model);
    RUN(a_changed_value_draws_its_card_only);
    RUN(no_values_show_dashes_and_no_run_shows_zero_totals);
    RUN(tiles_take_the_panels_colour_stops_and_write_whole_degrees);
    RUN(a_reading_draws_its_tile_on_its_colour_and_max_the_hottest);
    RUN(every_reading_stands_whole_inside_its_tile);
    return test_summary("node_gview");
}
