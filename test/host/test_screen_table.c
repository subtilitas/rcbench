/**
 * @file
 * @brief What each screen says of itself in its table (ui_screen_t), read
 *         through the router: its picture drawn anew when the router asks,
 *         where its home tag leads, whether it opens under the logic analyser
 *         image, that every screen but the menu has a table of its own, and
 *         that a press ends with the screen it began on.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"
#include "ui_footer.h"

#include "board_ask.h"
#include "fw_carrier.h"
#include "iomcu_screen.h"
#include "link_pages_identity.h"
#include "wifi_screen.h"

/** @brief A colour neither theme has. */
#define SCRIBBLE GFX_RGB(255, 0, 255)

static gfx_color_t   two[2][W * H];
static gfx_canvas_t  bufs[2];

/* The pixels of a buffer that still hold the scribble. */
static int scribbled(int b)
{
    int n = 0;
    for (int i = 0; i < W * H; ++i) {
        n += two[b][i] == SCRIBBLE;
    }
    return n;
}

/* Two frames, one into each buffer. */
static void both(void)
{
    for (int b = 0; b < 2; ++b) {
        ui_router_render(&bufs[b], b);
    }
}

static void bufs_init(void)
{
    for (int b = 0; b < 2; ++b) {
        gfx_canvas_init(&bufs[b], two[b], W, H, W);
    }
}

/* The IOmcu answers with its normal image or the logic analyser's. */
static void link(bool la)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.capabilities = la ? (uint16_t)LINK_CAP_LA_IMAGE : 0u;
    ui_router_set_status(&st);
}

/* A change of theme or language, an alert that goes: the router asks every
 * screen, and nothing of what was in the buffers stays. */
TEST_CASE(every_screen_draws_itself_whole_when_the_router_asks)
{
    bufs_init();
    for (int id = 0; id < SCREEN_COUNT; ++id) {
        fresh();
        link(false);
        ui_router_goto((ui_screen_id_t)id);
        CHECK_EQ(ui_router_current(), (ui_screen_id_t)id);
        both();
        both();
        for (int b = 0; b < 2; ++b) {
            CHECK_EQ(scribbled(b), 0);
            gfx_clear(&bufs[b], SCRIBBLE);
        }
        ui_router_invalidate();
        both();
        for (int b = 0; b < 2; ++b) {
            if (scribbled(b) != 0) {
                T_FAIL("screen %d, buffer %d: %d pixels kept", id, b,
                       scribbled(b));
            }
        }
    }
}

/** @brief The screens of cards that draw their parts apart. */
static const ui_screen_id_t k_parts[] = {
    SCREEN_SERVO_LIVE, SCREEN_SERVO_TEST, SCREEN_SERVO_LIMRUN,
    SCREEN_SERVO_RUDDER, SCREEN_SERVO_RAUTO, SCREEN_SERVO_KST,
    SCREEN_SERVO_HITEC, SCREEN_ANALYSER, SCREEN_SUPPLY, SCREEN_MOTOR,
};
/** @brief How many rounds of two fingers each takes. */
#define ROUNDS 16

/** @brief The next number of a fixed series, 0 to @p n - 1. */
static int next(int n)
{
    static uint32_t x = 2463534242u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return (int)(x % (uint32_t)n);
}

/** @brief The two buffers as their parts left them against a whole redraw of
 *         the same moment.
 *  @param id the screen it began on  @param round the round */
static void whole_or_fail(ui_screen_id_t id, int round)
{
    static gfx_color_t was[2][W * H];
    both();
    memcpy(was, two, sizeof(was));
    ui_router_invalidate();
    both();
    for (int b = 0; b < 2; ++b) {
        int n = 0, at = 0, from = 0;
        for (int i = 0; i < W * H; ++i) {
            if (was[b][i] != two[b][i]) {
                from = n == 0 ? i : from;
                at = i;
                ++n;
            }
        }
        if (n != 0) {
            T_FAIL("screen %d, round %d, buffer %d: %d pixels, %d,%d to "
                   "%d,%d", (int)id, round, b, n, from % W, from / W, at % W,
                   at / W);
        }
    }
}

/* Two fingers down, dragged and lifted anywhere on the screen, frames in
 * between into one buffer after the other: what the parts drew is what a
 * whole redraw draws, the cards' cut corners with it. */
TEST_CASE(parts_drawn_under_two_fingers_end_as_the_whole_screen)
{
    bufs_init();
    for (size_t k = 0u; k < sizeof(k_parts) / sizeof(k_parts[0]); ++k) {
        fresh();
        link(false);
        ui_router_goto(k_parts[k]);
        CHECK_EQ(ui_router_current(), k_parts[k]);
        both();
        int frame = 0;
        for (int round = 0; round < ROUNDS; ++round) {
            int x[2], y[2];
            for (int f = 0; f < 2; ++f) {
                x[f] = 10 + next(W - 20);
                y[f] = UI_BAND_H + 4 + next(UI_FOOTER_FLOOR - 8);
                touch(x[f], y[f], TOUCH_EVENT_DOWN, (uint8_t)(1 + f));
                ui_router_tick(0.016f);
                ui_router_render(&bufs[frame & 1], frame & 1);
                ++frame;
            }
            for (int m = 0; m < 3; ++m) {
                x[m & 1] += next(41) - 20;
                x[m & 1] = x[m & 1] < 0 ? 0 : x[m & 1] >= W ? W - 1 : x[m & 1];
                touch(x[m & 1], y[m & 1], TOUCH_EVENT_MOVE,
                      (uint8_t)(1 + (m & 1)));
                ui_router_tick(0.016f);
                ui_router_render(&bufs[frame & 1], frame & 1);
                ++frame;
            }
            whole_or_fail(k_parts[k], round);
            for (int f = 0; f < 2; ++f) {
                touch(x[f], y[f], TOUCH_EVENT_UP, (uint8_t)(1 + f));
                ui_router_render(&bufs[frame & 1], frame & 1);
                ++frame;
            }
            ui_router_tick(0.4f);
            whole_or_fail(k_parts[k], round);
        }
    }
}

/* The left card's top corner and the right card's bottom one are cut: the
 * page's ground shows, after a part was drawn anew as well. */
TEST_CASE(the_cards_that_draw_in_parts_keep_their_cut_corners)
{
    bufs_init();
    for (int t = 0; t < 2; ++t) {
        for (size_t k = 0u; k + 2u < sizeof(k_parts) / sizeof(k_parts[0]);
             ++k) {
            fresh();
            ui_theme_set(t == 0 ? UI_THEME_DARK : UI_THEME_LIGHT);
            link(false);
            ui_router_goto(k_parts[k]);
            both();
            for (int i = 0; i < 6; ++i) {
                ui_router_tick(0.05f);
                ui_router_render(&bufs[i & 1], i & 1);
            }
            const int right = UI_PANEL_W - UI_MARGIN - 1;
            const int foot = UI_BAND_H + UI_FOOTER_FLOOR - 1;
            for (int b = 0; b < 2; ++b) {
                for (int i = 0; i < 4; ++i) {
                    if (two[b][(foot - i) * W + right - i] != UI_BG) {
                        T_FAIL("screen %d, theme %d: the right card's corner",
                               (int)k_parts[k], t);
                    }
                }
                CHECK_EQ(two[b][(foot - 40) * W + right], UI_EDGE);
            }
        }
    }
    ui_theme_set(UI_THEME_DARK);
}

/* The screens that read or drive the IOmcu's outputs, sensors or supply stay
 * shut while it runs the logic analyser image; every other opens. */
TEST_CASE(the_la_image_shuts_the_screens_of_the_outputs)
{
    static const ui_screen_id_t k_shut[] = {
        SCREEN_MOTOR, SCREEN_SERVO, SCREEN_ANALYSER, SCREEN_BALANCE,
        SCREEN_OUTPUTS, SCREEN_SUPPLY, SCREEN_SERVO_LIVE, SCREEN_SERVO_SWEEP,
        SCREEN_SERVO_TEST, SCREEN_SERVO_LIMRUN, SCREEN_SERVO_RUDDER,
        SCREEN_SERVO_RAUTO, SCREEN_SERVO_KST, SCREEN_SERVO_HITEC,
    };
    for (int id = 0; id < SCREEN_COUNT; ++id) {
        bool shut = false;
        for (size_t i = 0u; i < sizeof(k_shut) / sizeof(k_shut[0]); ++i) {
            shut = shut || k_shut[i] == (ui_screen_id_t)id;
        }
        fresh();
        to_overview();
        link(true);
        ui_router_goto((ui_screen_id_t)id);
        if ((ui_router_current() == (ui_screen_id_t)id) == shut) {
            T_FAIL("screen %d: shut is %d", id, (int)!shut);
        }
    }
}

/** @brief ui_router_int.h's: the table a screen id gives. */
const ui_screen_t *ui_router_screen(ui_screen_id_t id);

/* The router's switch answers the menu's table for an id it has no case for:
 * a screen left out shows the menu, and nothing else fails. Every id but the
 * menu's own gives a table of its own; the table of an id shared on purpose
 * would be named here, and none is. */
TEST_CASE(every_screen_but_the_menu_has_a_table_of_its_own)
{
    const ui_screen_t *menu = ui_router_screen(SCREEN_OVERVIEW);
    for (int id = 0; id < SCREEN_COUNT; ++id) {
        const ui_screen_t *t = ui_router_screen((ui_screen_id_t)id);
        CHECK(t != NULL);
        if (id != SCREEN_OVERVIEW && t == menu) {
            T_FAIL("screen %d has no case in ui_router_screen()", id);
        }
        for (int other = 0; other < id; ++other) {
            if (ui_router_screen((ui_screen_id_t)other) == t) {
                T_FAIL("screens %d and %d share one table", other, id);
            }
        }
    }
}

/* A screen a tile of SETUP opens names SETUP as its parent, and no other
 * does but LAYOUT, whose tile a board with soldered pins adds. */
TEST_CASE(the_screens_of_setups_tiles_name_it_as_their_parent)
{
    fresh();
    for (int id = 0; id < SCREEN_COUNT; ++id) {
        bool tile = id == SCREEN_LAYOUT;
        for (int i = 0; i < settings_hub_tiles(); ++i) {
            tile = tile || (id != SCREEN_SETUP
                            && settings_hub_tile_screen(i)
                                   == (ui_screen_id_t)id);
        }
        if ((ui_router_parent((ui_screen_id_t)id) == SCREEN_SETUP) != tile) {
            T_FAIL("screen %d: a tile opens it: %d", id, (int)tile);
        }
    }
}

/* ---------------------------------------- a press over a change of screen */

/** @brief The contact that is held over the change. */
#define HELD 3
/** @brief The one that comes afterwards. */
#define LATER 5
/** @brief How many of a screen's controls the probe holds, at most. */
#define PROBES 4

/** @brief The screens with a press of ui_press.h. */
static const ui_screen_id_t k_pressed[] = {
    SCREEN_OVERVIEW, SCREEN_OUTPUTS, SCREEN_WIFI, SCREEN_UPDATE,
    SCREEN_UPDATES, SCREEN_UPD_REMIND, SCREEN_WL_SEARCH, SCREEN_SET_LOAD,
    SCREEN_SET_FMT, SCREEN_SCAN_CODE, SCREEN_ABOUT, SCREEN_IOMCU, SCREEN_BOARD_ASK,
};

/* PANEL UPDATE asks whether an unsigned image is to be written: CANCEL, and
 * INSTALL ANYWAY's hold. */
static void unsigned_image(void)
{
    update_view_t v;
    memset(&v, 0, sizeof(v));
    v.state = UPDATE_UNSIGNED;
    update_screen_set(&v);
}

/* The question about the carrier, from the menu: it opens on an idle bench
 * whose link stands, and its buttons are open once its guard is over. */
static void carrier_question(void)
{
    board_ask_feed_t f = {
        .link_up = true, .board = FW_CARRIER_GENERIC_BOARD,
        .check = CU_CHECK_SAME, .carried = true, .idle = true,
    };
    settings_set(SET_RBMOD_SAID, (float)BOARD_ASK_SAID_NONE);
    board_ask_drive(&f);
    f.now_ms = BOARD_ASK_SETTLE_MS;
    board_ask_drive(&f);
    ui_router_tick(0.016f);
    ui_router_tick((float)UI_GUARD_MS / 1000.0f + 0.001f);
    board_ask_drive(&f);
}

/* Screen @p id on top, from a start of the router, with controls on it: the
 * logic analyser image runs for IOMCU's way back to the normal one. */
static void opened(ui_screen_id_t id)
{
    fresh();
    to_overview();
    link(id == SCREEN_IOMCU);
    unsigned_image();
    if (id == SCREEN_BOARD_ASK) {
        carrier_question();
    }
    if (id == SCREEN_IOMCU) {
        const iomcu_view_t v = { .link_up = true, .la_image = true,
                                 .normal_carried = true };
        iomcu_screen_set_view(&v);
    }
    ui_router_goto(id);
    CHECK_EQ(ui_router_current(), id);
}

/* The link goes: the application opens the bus fault's screen, whatever is
 * on the glass.  The finger lifts there, and the way back is another. */
static void away_and_back(ui_screen_id_t id, bool held, int x, int y)
{
    ui_router_goto(SCREEN_BUSFAULT);
    ui_router_tick(0.016f);
    if (held) {
        touch(x, y, TOUCH_EVENT_UP, HELD);
    }
    ui_router_goto(id);
    ui_router_tick(0.016f);
}

/* A picture of what is on top now, into buffer @p b. */
static void picture(int b)
{
    ui_router_invalidate();
    ui_router_render(&bufs[b], 0);
}

static bool same(void) { return memcmp(two[0], two[1], sizeof(two[0])) == 0; }

/* Up to PROBES places of screen @p id where a finger draws something
 * pressed: how many. */
static int controls_of(ui_screen_id_t id, int xs[], int ys[])
{
    int n = 0;
    opened(id);
    picture(0);
    for (int y = UI_BAND_H + 20; y < H && n < PROBES; y += 40) {
        for (int x = 24; x < W && n < PROBES; x += 100) {
            touch(x, y, TOUCH_EVENT_DOWN, HELD);
            picture(1);
            if (!same()) {
                xs[n] = x;
                ys[n++] = y;
                opened(id);
                y += 40;           /* the next one from another row */
                x = 24;
                if (y >= H) {
                    break;
                }
            }
            ui_router_cancel_gestures();
        }
    }
    return n;
}

/* A finger holds a tile of the menu, the screen changes under it and the
 * finger lifts there.  Back on the menu no tile is drawn pressed, and a
 * finger the controller numbers otherwise opens the tile it taps. */
TEST_CASE(the_menu_takes_a_tap_after_a_change_of_screen_under_a_finger)
{
    bufs_init();
    int xs[PROBES] = { 0 }, ys[PROBES] = { 0 };
    CHECK(controls_of(SCREEN_OVERVIEW, xs, ys) > 1);
    opened(SCREEN_OVERVIEW);
    picture(0);
    touch(xs[0], ys[0], TOUCH_EVENT_DOWN, HELD);
    away_and_back(SCREEN_OVERVIEW, true, xs[0], ys[0]);
    picture(1);
    CHECK(same());
    touch(xs[1], ys[1], TOUCH_EVENT_DOWN, LATER);
    touch(xs[1], ys[1], TOUCH_EVENT_UP, LATER);
    CHECK(ui_router_current() != SCREEN_OVERVIEW);
}

/* The same over each screen with such a press: it comes back as it does with
 * no finger on it, and the next finger is taken as there. */
TEST_CASE(a_press_ends_with_the_screen_it_began_on)
{
    static gfx_color_t rest[W * H];
    bufs_init();
    for (size_t i = 0u; i < sizeof(k_pressed) / sizeof(k_pressed[0]); ++i) {
        const ui_screen_id_t id = k_pressed[i];
        int xs[PROBES] = { 0 }, ys[PROBES] = { 0 };
        const int n = controls_of(id, xs, ys);
        if (n == 0) {
            T_FAIL("screen %d: no control to press", (int)id);
        }
        for (int k = 0; k < n; ++k) {
            opened(id);
            away_and_back(id, false, 0, 0);
            picture(0);
            memcpy(rest, two[0], sizeof(rest));
            touch(xs[k], ys[k], TOUCH_EVENT_DOWN, LATER);
            picture(0);
            opened(id);
            touch(xs[k], ys[k], TOUCH_EVENT_DOWN, HELD);
            away_and_back(id, true, xs[k], ys[k]);
            picture(1);
            if (memcmp(rest, two[1], sizeof(rest)) != 0) {
                T_FAIL("screen %d: %d, %d stays pressed", (int)id, xs[k],
                       ys[k]);
            }
            touch(xs[k], ys[k], TOUCH_EVENT_DOWN, LATER);
            picture(1);
            if (!same()) {
                T_FAIL("screen %d: %d, %d takes no other finger", (int)id,
                       xs[k], ys[k]);
            }
        }
    }
}

/* INSTALL ANYWAY is a 2s hold.  One that a change of screen interrupts does
 * not run on when the screen comes back with no finger on the glass. */
TEST_CASE(a_hold_on_an_unsigned_image_ends_with_the_screen)
{
    const int x = W - 24 - 240, y = H - 18 - 28;
    opened(SCREEN_UPDATE);
    touch(x, y, TOUCH_EVENT_DOWN, HELD);
    for (int i = 0; i < 10; ++i) { ui_router_tick(0.1f); }
    away_and_back(SCREEN_UPDATE, true, x, y);
    for (int i = 0; i < 30; ++i) { ui_router_tick(0.1f); }
    CHECK(!update_screen_take_go());
    touch(x, y, TOUCH_EVENT_DOWN, LATER);
    for (int i = 0; i < 21; ++i) { ui_router_tick(0.1f); }
    CHECK(update_screen_take_go());
}

int main(void)
{
    RUN(every_screen_draws_itself_whole_when_the_router_asks);
    RUN(parts_drawn_under_two_fingers_end_as_the_whole_screen);
    RUN(the_cards_that_draw_in_parts_keep_their_cut_corners);
    RUN(the_la_image_shuts_the_screens_of_the_outputs);
    RUN(every_screen_but_the_menu_has_a_table_of_its_own);
    RUN(the_screens_of_setups_tiles_name_it_as_their_parent);
    RUN(the_menu_takes_a_tap_after_a_change_of_screen_under_a_finger);
    RUN(a_press_ends_with_the_screen_it_began_on);
    RUN(a_hold_on_an_unsigned_image_ends_with_the_screen);
    return test_summary("screen_table");
}
