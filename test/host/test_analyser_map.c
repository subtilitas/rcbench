/**
 * @file
 * @brief RECEIVER's MAPPING tab (analyser_map.c): every servo PWM output of the
 *         binding has a face on every board, whichever view OUTPUTS has; a tap
 *         opens the receiver list, which maps the output; the list covers no
 *         OFF, closes with the screen and with its output, and writes nothing
 *         on an ARMED bench.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "analyser_map_int.h"
#include "analyser_pass.h"
#include "analyser_screen.h"
#include "analyser_supply_int.h"
#include "instruments_spots.h"
#include "link_pages_rx.h"
#include "out_bind.h"
#include "outputs_screen.h"
#include "rx_pass_cmd.h"
#include "rx_pass_map.h"
#include "rx_pick.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_board.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/receiver/analyser_pass_test.h"
#include "../../shared/ui/receiver/rx_pick_test.h"

static const ui_screen_t *scr;
static gfx_color_t *fb;
static gfx_canvas_t cv;

/** @brief The protocol entry named @p name. */
static uint8_t proto(const char *name)
{
    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (strcmp(outbind_protos()[p].name, name) == 0) {
            return p;
        }
    }
    return 0u;
}

/** @brief Reads a binding of up to @p want SERVO PWM outputs on @p board.
 *  @return How many it holds. */
static unsigned bind_servos(uint16_t board, unsigned want)
{
    bind_reading_t r;
    unsigned n = 0u;

    memset(&r, 0, sizeof(r));
    outbind_init(&r.bind);
    outbind_set_board(&r.bind, board);
    outbind_set_proto(&r.bind, proto("SERVO PWM"));
    for (uint8_t i = 0u; i < outbind_pin_count(board) && n < want; ++i) {
        n += outbind_toggle(&r.bind, i) ? 1u : 0u;
    }
    r.state = BIND_READ_OK;
    outputs_screen_set_reading(&r);
    return n;
}

static void feed(bool armed)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = true;
    f.armed = armed;
    rxp_ui_feed(&f);
}

static void touch(touch_event_type_t t, int x, int y, uint8_t id)
{
    const touch_event_t e = { t, { id, (int16_t)x, (int16_t)y, 40 }, 0u };

    scr->event(&e);
}

static void tap(int x, int y)
{
    touch(TOUCH_EVENT_DOWN, x, y, 1u);
    touch(TOUCH_EVENT_UP, x, y, 1u);
}

static void tap_rect(gfx_rect_t r) { tap(r.x + r.w / 2, r.y + r.h / 2); }

/** @brief RECEIVER on @p tab with nothing mapped and a SAFE bench. */
static void fresh(int tab)
{
    if (fb == NULL) {
        fb = calloc((size_t)UI_PANEL_W * UI_PANEL_H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    gfx_canvas_init(&cv, fb, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    settings_set_armed(NULL);
    feed(false);
    for (unsigned k = 0u; k < 16u; ++k) {
        (void)rxp_map_set(k, 0u);
    }
    (void)rx_pass_cmd_poll(NULL, NULL);
    outputs_screen()->reset();
    scr = analyser_screen();
    scr->reset();
    analyser_pass_reset();
    scr->enter();
    tap(AN_TAB_X(tab), IN_TAB_Y);
}

TEST_CASE(every_board_maps_an_output_on_receiver_whichever_view_outputs_has)
{
    unsigned views = 0u;

    for (unsigned id = OUTBIND_BOARD_PICO_HEADER;
         id <= (unsigned)OUTBIND_BOARD_RSN9; ++id) {
        const uint16_t board = (uint16_t)id;
        char text[40], name[8], want[40];

        fresh(2);
        ui_board_set(board);
        const unsigned n = bind_servos(board, RXP_UI_CHANNELS);

        outputs_view_screen()->enter();
        outputs_view_screen()->tick(0.016f);
        views |= outputs_view_is_board() ? 1u : 2u;
        outputs_view_screen()->leave();
        CHECK(n > 0u);
        CHECK_EQ(analyser_map_count(), n);
        const gfx_rect_t f = analyser_map_face(n - 1u);

        CHECK(f.w >= UI_TAP_MIN && f.h >= UI_TAP_MIN);
        tap_rect(f);
        CHECK(rx_pick_is_open());
        CHECK(scr->covered());
        tap_rect(rx_pick_row(4u));
        CHECK(!rx_pick_is_open());
        /* The last face: the last channel, on the rbmod carrier the one on
         * J2-4, GPIO 5, the first. */
        const unsigned ch = (id == (unsigned)OUTBIND_BOARD_RBMOD) ? 0u : n - 1u;
        CHECK_EQ(rxp_map_get(ch), 5u);
        rxp_out_name(ch, name, sizeof(name));
        snprintf(want, sizeof(want), "%s <- CH5", name);
        analyser_map_text(n - 1u, text, sizeof(text));
        CHECK_STR_EQ(text, want);
        scr->leave();
    }
    CHECK_EQ(views, 3u);                       /* the board view and the grid */
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
}

TEST_CASE(the_faces_stand_apart_and_inside_the_card)
{
    fresh(2);
    const unsigned n = bind_servos(OUTBIND_BOARD_PICO_HEADER, RXP_UI_CHANNELS);

    CHECK_EQ(n, RXP_UI_CHANNELS);
    for (unsigned i = 0u; i < n; ++i) {
        const gfx_rect_t a = analyser_map_face(i);

        CHECK(a.x >= UI_MARGIN && a.x + a.w <= UI_MARGIN + ANL_LCARD_W);
        CHECK(a.y >= ANL_LCARD_Y && a.y + a.h <= ANR_P5_Y);
        for (unsigned j = i + 1u; j < n; ++j) {
            const gfx_rect_t b = analyser_map_face(j);

            CHECK(a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y
                  || b.y + b.h <= a.y);
        }
    }
    CHECK_EQ(analyser_map_face(n).w, 0);
}

TEST_CASE(the_list_covers_no_off_and_off_acts_while_it_is_open)
{
    fresh(2);
    const unsigned n = bind_servos(OUTBIND_BOARD_PICO_HEADER, RXP_UI_CHANNELS);
    rx_pass_feed_t f;

    for (unsigned i = 0u; i < n; ++i) {
        tap_rect(analyser_map_face(i));
        CHECK(rx_pick_is_open());
        const gfx_rect_t r = rx_pick_rect();

        /* With its shadow of 4px. */
        CHECK(r.x > UI_MARGIN && r.x + r.w + 4 < UI_MARGIN + ANL_LCARD_W);
        /* The faces of the other column stay beside it. */
        for (unsigned j = 0u; j < n; ++j) {
            CHECK_EQ(gfx_rect_intersect(r, analyser_map_face(j), NULL),
                     (j - i) % 2u == 0u && r.y + r.h > analyser_map_face(j).y);
        }
        CHECK(r.y > ANL_LCARD_Y && r.y + r.h + 4 <= ANR_P5_Y);
        rx_pick_reset();
    }
    memset(&f, 0, sizeof(f));
    f.up = f.has_page = f.known = f.enabled = f.want_on = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    rxp_ui_feed(&f);
    tap_rect(analyser_map_face(0u));
    CHECK(rx_pick_is_open());
    const gfx_rect_t sw = analyser_pass_switch_rect();

    touch(TOUCH_EVENT_DOWN, sw.x + 20, sw.y + 20, 2u);
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);        /* OFF, on the press */
    touch(TOUCH_EVENT_UP, sw.x + 20, sw.y + 20, 2u);
}

TEST_CASE(an_open_list_takes_every_other_press_and_closes_off_it)
{
    fresh(2);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    const gfx_rect_t sw = analyser_pass_switch_rect();

    tap_rect(analyser_map_face(0u));
    CHECK(rx_pick_is_open());
    tap_rect(sw);                              /* ON is no stop: it closes */
    CHECK(!rx_pick_is_open());
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);
    /* A second tap in the list's former box is spent for 400ms. */
    tap_rect(analyser_map_face(0u));
    CHECK(!rx_pick_is_open());
    scr->tick(0.5f);
    tap_rect(analyser_map_face(0u));
    CHECK(rx_pick_is_open());
}

TEST_CASE(a_press_opens_the_list_on_the_lift_of_its_own_face_only)
{
    fresh(2);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    const gfx_rect_t a = analyser_map_face(0u), b = analyser_map_face(1u);

    touch(TOUCH_EVENT_DOWN, a.x + 20, a.y + 20, 1u);
    CHECK(!rx_pick_is_open());
    touch(TOUCH_EVENT_UP, b.x + 20, b.y + 20, 1u);
    CHECK(!rx_pick_is_open());
    touch(TOUCH_EVENT_DOWN, a.x + 20, a.y + 20, 1u);
    scr->cancel();
    touch(TOUCH_EVENT_UP, a.x + 20, a.y + 20, 1u);
    CHECK(!rx_pick_is_open());
    /* On the other tabs no face is there. */
    fresh(0);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    tap_rect(a);
    CHECK(!rx_pick_is_open());
    fresh(1);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    tap_rect(a);
    CHECK(!rx_pick_is_open());
}

TEST_CASE(an_armed_bench_changes_no_map)
{
    fresh(2);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    CHECK(rxp_map_set(0u, (uint16_t)(3u | LINK_RP_MAP_REVERSE)));
    feed(true);
    tap_rect(analyser_map_face(0u));
    CHECK(rx_pick_is_open());
    tap_rect(rx_pick_row(7u));
    CHECK_EQ(rxp_map_get(0u), 3u | LINK_RP_MAP_REVERSE);
}

TEST_CASE(the_list_closes_with_the_screen_and_with_its_output)
{
    fresh(2);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    tap_rect(analyser_map_face(1u));
    CHECK(rx_pick_is_open());
    scr->leave();
    CHECK(!rx_pick_is_open());
    scr->enter();
    tap_rect(analyser_map_face(1u));
    CHECK(rx_pick_is_open());
    scr->tick(0.016f);
    CHECK(rx_pick_is_open());
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 1u);
    scr->tick(0.016f);
    CHECK(!rx_pick_is_open());
}

TEST_CASE(without_an_output_the_tab_has_no_face)
{
    char text[8] = "x";

    fresh(2);
    CHECK_EQ(analyser_map_count(), 0u);        /* no binding read */
    analyser_map_text(0u, text, sizeof(text));
    CHECK_STR_EQ(text, "");
    CHECK_EQ(bind_servos(OUTBIND_BOARD_PICO_HEADER, 0u), 0u);
    CHECK_EQ(analyser_map_count(), 0u);
    tap(ANM_X + 20, ANM_Y + 20);
    CHECK(!rx_pick_is_open());
    scr->render(&cv, 0);
}

TEST_CASE(a_change_of_the_map_repaints_the_tab)
{
    size_t diff = 0u;

    fresh(2);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    scr->tick(0.016f);
    scr->render(&cv, 0);
    gfx_color_t *was = malloc((size_t)UI_PANEL_W * UI_PANEL_H * sizeof(*was));

    REQUIRE_ALLOC(was);
    memcpy(was, fb, (size_t)UI_PANEL_W * UI_PANEL_H * sizeof(*was));
    CHECK(rxp_map_set(1u, 9u));
    scr->tick(0.016f);
    scr->render(&cv, 0);
    const gfx_rect_t r = analyser_map_face(1u);

    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            const size_t i = (size_t)y * UI_PANEL_W + (size_t)x;

            diff += was[i] != fb[i] ? 1u : 0u;
        }
    }
    CHECK(diff > 0u);
    free(was);
}

/** @brief Feeds the pass-through LIVE, the bench SAFE or ARMED from here. */
static void feed_live(bool armed)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = f.has_page = f.known = f.enabled = f.want_on = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    f.armed = f.armed_own = armed;
    rxp_ui_feed(&f);
}

/** @brief Runs the screen for @p s seconds in frames of 0.1s. */
static void run(float s)
{
    for (float t = 0.0f; t < s - 0.001f; t += 0.1f) {
        scr->tick(0.1f);
    }
}

/** @brief Whether the map is locked with the reason @p why. */
static bool locked_by(const char *why)
{
    const char *now = rxp_map_locked();

    return now != NULL && strcmp(now, why) == 0;
}

/** @brief The map is locked by an ARM on its way: no write, no list. */
static void check_locked(void)
{
    CHECK(!rxp_map_set(0u, 9u));
    CHECK(locked_by(TR(RXP_PICK_ARMING)));
    touch(TOUCH_EVENT_DOWN, ANM_X + 20, ANM_Y + 20, 5u);
    touch(TOUCH_EVENT_UP, ANM_X + 20, ANM_Y + 20, 5u);
    CHECK(!rx_pick_is_open());
}

/** @brief A fresh MAPPING tab, LIVE, output 1 mapped to channel 3. */
static void fresh_live(void)
{
    servo_cmd_t c;

    fresh(2);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    CHECK(rxp_map_set(0u, 3u));
    feed_live(false);
    while (servo_screen_rx_take(&c)) {
    }
}

TEST_CASE(an_arm_locks_the_map_from_its_press_until_the_bench_is_safe_again)
{
    const gfx_rect_t arm = ui_footer_rect(UI_FOOTER_HOLD);
    const int x = arm.x + arm.w / 2, y = arm.y + arm.h / 2;
    servo_cmd_t c;

    fresh_live();
    touch(TOUCH_EVENT_DOWN, x, y, 1u);
    check_locked();                            /* the hold runs */
    run(1.0f);
    check_locked();
    touch(TOUCH_EVENT_UP, x, y, 1u);           /* dropped at 1s */
    CHECK(rxp_map_locked() == NULL);
    touch(TOUCH_EVENT_DOWN, x, y, 1u);
    run(2.1f);
    touch(TOUCH_EVENT_UP, x, y, 1u);
    CHECK(servo_screen_rx_take(&c));           /* collected */
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
    run(1.0f);
    check_locked();                            /* posted, no answer yet */
    feed_live(true);
    run(0.1f);
    CHECK(!rxp_map_set(0u, 9u));
    CHECK(locked_by(TR(RXP_PICK_LOCKED)));
    feed_live(false);
    run(0.1f);
    CHECK(rxp_map_locked() == NULL);
    CHECK(rxp_map_set(0u, 9u));
}

TEST_CASE(a_refused_and_an_unanswered_arm_give_the_map_back)
{
    const gfx_rect_t arm = ui_footer_rect(UI_FOOTER_HOLD);
    const int x = arm.x + arm.w / 2, y = arm.y + arm.h / 2;
    servo_cmd_t c;

    for (int refused = 0; refused < 2; ++refused) {
        fresh_live();
        touch(TOUCH_EVENT_DOWN, x, y, 1u);
        run(2.1f);
        touch(TOUCH_EVENT_UP, x, y, 1u);
        CHECK(servo_screen_rx_take(&c));
        check_locked();
        if (refused != 0) {
            analyser_pass_arm_refused(c.ask);
        } else {
            run(5.0f);                         /* past the 3s wait */
            check_locked();
            scr->leave();                      /* and off the screen */
            for (int i = 0; i < 40; ++i) {
                analyser_pass_watch_idle(0.1f);
            }
        }
        CHECK(rxp_map_locked() == NULL);
        CHECK(rxp_map_set(0u, 9u));
    }
}

TEST_CASE(an_arm_closes_an_open_list_and_prune_still_drops_an_entry)
{
    const gfx_rect_t arm = ui_footer_rect(UI_FOOTER_HOLD);
    outbind_t b;

    fresh_live();
    /* The hold's press comes to the pass-through past the list. */
    tap_rect(analyser_map_face(0u));
    CHECK(rx_pick_is_open());
    const touch_event_t d = { TOUCH_EVENT_DOWN,
                              { 1u, (int16_t)(arm.x + 20),
                                (int16_t)(arm.y + 20), 40 }, 0u };
    CHECK(analyser_pass_event(&d, 0u, 0u));
    scr->tick(0.016f);
    CHECK(!rx_pick_is_open());
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    CHECK_EQ(rxp_map_rekey(&b, true), 1u);
    CHECK_EQ(rxp_map_get(0u), 0u);
    scr->cancel();
}

TEST_CASE(pages_that_describe_no_binding_say_so_and_offer_outputs)
{
    bind_reading_t r;

    fresh(2);
    (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
    scr->tick(0.016f);
    CHECK_EQ(analyser_map_open_rect().w, 0);
    memset(&r, 0, sizeof(r));
    r.bind = *outputs_screen_binding();
    r.state = BIND_READ_NONE;
    outputs_screen_set_reading(&r);
    CHECK_EQ(analyser_map_open_rect().w, 0);
    CHECK(analyser_map_tick(0.016f));
    r.state = BIND_READ_ODD;
    outputs_screen_set_reading(&r);
    CHECK(analyser_map_tick(0.016f));          /* another line: a repaint */
    CHECK_EQ(analyser_map_count(), 0u);
    CHECK_EQ(analyser_map_open_rect().w, ANM_OPEN_W);
}

/** @brief The switch's pixels, hashed. */
static uint32_t switch_px(void)
{
    const gfx_rect_t r = analyser_pass_switch_rect();
    uint32_t h = 2166136261u;

    scr->tick(0.016f);
    scr->render(&cv, 0);
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            h = (h ^ fb[(size_t)y * UI_PANEL_W + (size_t)x]) * 16777619u;
        }
    }
    return h;
}

TEST_CASE(a_list_opened_by_a_second_finger_ends_the_press_on_pass_through)
{
    const gfx_rect_t sw = analyser_pass_switch_rect();

    for (int k = 0; k < 3; ++k) {
        fresh(2);
        (void)bind_servos(OUTBIND_BOARD_PICO_HEADER, 4u);
        settings_set(SET_RX_BUS, (float)(RXBUS_SBUS + 1)); /* ON is live */
        for (unsigned ch = 0u; ch < 16u; ++ch) {
            (void)rxp_map_set(ch, 1u);
        }
        const uint32_t rest = switch_px();
        const gfx_rect_t a = analyser_map_face(0u);
        /* The bus list, the port list, the receiver list. */
        const int x = k == 0 ? 390 : k == 1 ? 600 : a.x + 20;
        const int y = k == 2 ? a.y + 20 : 32;

        touch(TOUCH_EVENT_DOWN, sw.x + 20, sw.y + 20, 1u);
        CHECK(switch_px() != rest);
        touch(TOUCH_EVENT_DOWN, x, y, 2u);
        touch(TOUCH_EVENT_UP, x, y, 2u);
        CHECK(k != 2 || rx_pick_is_open());
        touch(TOUCH_EVENT_UP, sw.x + 20, sw.y + 20, 1u);
        CHECK_EQ(switch_px(), rest);
        CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);
    }
    /* A control held by the second finger, no list: the lift is the
     * switch's. */
    fresh(2);
    const uint32_t rest = switch_px();

    touch(TOUCH_EVENT_DOWN, sw.x + 20, sw.y + 20, 1u);
    touch(TOUCH_EVENT_DOWN, 600, 32, 2u);
    touch(TOUCH_EVENT_UP, 0, 300, 1u);
    CHECK_EQ(switch_px(), rest);
    scr->cancel();
}

int main(void)
{
    RUN(every_board_maps_an_output_on_receiver_whichever_view_outputs_has);
    RUN(the_faces_stand_apart_and_inside_the_card);
    RUN(the_list_covers_no_off_and_off_acts_while_it_is_open);
    RUN(an_open_list_takes_every_other_press_and_closes_off_it);
    RUN(a_press_opens_the_list_on_the_lift_of_its_own_face_only);
    RUN(an_armed_bench_changes_no_map);
    RUN(the_list_closes_with_the_screen_and_with_its_output);
    RUN(without_an_output_the_tab_has_no_face);
    RUN(a_change_of_the_map_repaints_the_tab);
    RUN(an_arm_locks_the_map_from_its_press_until_the_bench_is_safe_again);
    RUN(a_refused_and_an_unanswered_arm_give_the_map_back);
    RUN(an_arm_closes_an_open_list_and_prune_still_drops_an_entry);
    RUN(pages_that_describe_no_binding_say_so_and_offer_outputs);
    RUN(a_list_opened_by_a_second_finger_ends_the_press_on_pass_through);
    return test_summary("analyser_map");
}
