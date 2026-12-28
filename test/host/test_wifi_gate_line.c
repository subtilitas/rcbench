/**
 * @file
 * @brief WI-FI's waiting line names the supplies that are on
 *        (supply_refusal_gate()) and is drawn anew when one of them changes.
 *
 * The failure under test: both supplies on, one goes off, and the page goes
 * on asking for both, as no view of its own changed.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "prog5v_box.h"
#include "supply_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "wifi_screen.h"
#include "../../shared/ui/setup/wifi_screen_test.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

#define SCREEN_W UI_PANEL_W
#define BODY_H   (UI_PANEL_H - UI_BAND_H)

static gfx_color_t  *s_px;
static gfx_canvas_t  s_c;
static wifi_view_t v;

static const ui_screen_t *scr(void) { return wifi_screen(); }

/** @brief The body drawn anew.  @return a hash of it */
static uint32_t render_hash(void)
{
    uint32_t h = 2166136261u;

    memset(s_px, 0, (size_t)SCREEN_W * BODY_H * sizeof(*s_px));
    wifi_screen_invalidate();
    scr()->render(&s_c, 0);
    for (int i = 0; i < SCREEN_W * BODY_H; ++i) {
        h = (h ^ (uint32_t)s_px[i]) * 16777619u;
    }
    return h;
}

/** @brief Whether the next frame draws the body: a corner pixel painted over
 *         after the last one is drawn again.  @return true then */
static bool draws_again(void)
{
    s_px[0] = (gfx_color_t)~ui_theme_color(UI_C_BG);
    scr()->tick(0.02f);
    scr()->render(&s_c, 0);
    return s_px[0] == ui_theme_color(UI_C_BG);
}

/* The gate's line names what is on; PROG 5V coming on beside the output,
 * and the output going off alone, draw it again with the gate still shut,
 * and a frame without a change draws nothing. */
TEST_CASE(the_gate_line_follows_a_supply_that_changes)
{
    enum { P5_OFF_ = 2, P5_ON_ = 3 };
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    s_px = calloc((size_t)SCREEN_W * BODY_H, sizeof(*s_px));
    REQUIRE_ALLOC(s_px);
    gfx_canvas_init(&s_c, s_px, SCREEN_W, BODY_H, SCREEN_W);
    scr()->reset();
    scr()->enter();
    prog5v_box_reset();
    prog5v_box_publish(P5_OFF_, 21u, (uint8_t)PROG5V_HELD_NONE);
    supply_screen_set_output(true);
    v.block = WIFI_WHY_SUPPLY;
    wifi_screen_set(&v);
    scr()->tick(0.02f);
    const uint32_t out = render_hash();
    CHECK(!draws_again());
    prog5v_box_publish(P5_ON_, 21u, (uint8_t)PROG5V_HELD_NONE);
    CHECK(draws_again());
    const uint32_t both = render_hash();
    CHECK(both != out);
    supply_screen_set_output(false);
    CHECK(draws_again());
    CHECK(render_hash() != both);
    CHECK(!draws_again());
    prog5v_box_reset();
    free(s_px);
}

int main(void)
{
    RUN(the_gate_line_follows_a_supply_that_changes);
    return test_summary("wifi_gate_line");
}
