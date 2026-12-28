/**
 * @file
 * @brief IOMCU (iomcu_screen.h) and the router's gate of the logic
 *        analyser image: SETUP's tile, the install's and the way back's 2s
 *        holds and what greys them, PIN, MODE, ARM, STOP on the touch,
 *        SAVE TO CARD, the screens the LA image keeps shut, and the band's
 *        LA mode.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include "board_ask.h"
#include "iomcu_screen.h"
#include "link_pages_identity.h"
#include "link_pages_la.h"
#include "settings_screen.h"
#include "ui_band.h"
#include "ui_text.h"
#include "../../shared/ui/update/iomcu_screen_test.h"

/** @brief A condition the rest of the case stands on: fail and return. */
#define REQUIRE(c)                                                            \
    do {                                                                      \
        if (!(c)) {                                                           \
            T_FAIL("required %s", #c);                                        \
            return;                                                           \
        }                                                                     \
    } while (0)

/** @brief The band's status: the link up, SAFE, @p la the LA image. */
static void status(bool la, bool armed)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.armed = armed;
    st.mode = la ? ui_band_mode_la() : ui_band_mode(true);
    st.capabilities = la ? (uint16_t)LINK_CAP_LA_IMAGE
                         : (uint16_t)LINK_CAP_SERVO_PWM;
    ui_router_set_status(&st);
}

/** @brief A view of the normal image on the rbmod carrier. */
static iomcu_view_t normal_view(void)
{
    iomcu_view_t v;
    memset(&v, 0, sizeof(v));
    v.link_up = true;
    v.la_carried = true;
    v.normal_carried = true;
    return v;
}

/** @brief A view of the LA image with pins 13, 14, 15 and 22. */
static iomcu_view_t la_view(uint8_t state)
{
    iomcu_view_t v = normal_view();
    v.la_image = true;
    v.state = state;
    v.pins[0] = 13u;
    v.pins[1] = 14u;
    v.pins[2] = 15u;
    v.pins[3] = 22u;
    v.pin_count = 4u;
    v.trig = LINK_LA_NO_TRIG;
    return v;
}

/** @brief IOMCU on top, opened from its SETUP tile, with view @p v. */
static void open(const iomcu_view_t *v, bool la)
{
    fresh();
    to_overview();
    ui_router_set_alert(NULL);
    status(la, false);
    iomcu_screen_set_view(v);
    ui_router_goto(SCREEN_SETUP);
    int x = 0, y = 0;
    hub_point(7, &x, &y);
    tap(x, y);
    ui_router_tick(1.0f / 60.0f);
    (void)iomcu_screen_take(NULL);
}

/** @brief The centre of part @p p, panel coordinates. */
static void centre(iomcu_part_t p, int *x, int *y)
{
    const gfx_rect_t r = iomcu_screen_part(p);
    *x = r.x + r.w / 2;
    *y = UI_BAND_H + r.y + r.h / 2;
}

/** @brief A tap on part @p p. */
static void tap_part(iomcu_part_t p)
{
    int x = 0, y = 0;
    centre(p, &x, &y);
    tap(x, y);
    ui_router_tick(1.0f / 60.0f);
}

/** @brief Hold part @p p for @p s seconds in frames of 1/60s, release. */
static void hold(iomcu_part_t p, float s)
{
    int x = 0, y = 0;
    centre(p, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    const int frames = (int)(s * 60.0f + 0.5f);
    for (int i = 0; i < frames; ++i) {
        ui_router_tick(1.0f / 60.0f);
    }
    touch(x, y, TOUCH_EVENT_UP, 1);
    ui_router_tick(1.0f / 60.0f);
}

TEST_CASE(the_setup_tile_opens_iomcu_and_home_returns)
{
    const iomcu_view_t v = normal_view();
    open(&v, false);
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
    CHECK_STR_EQ(ui_router_title(SCREEN_IOMCU), "IOMCU");
    CHECK_EQ(ui_router_parent(SCREEN_IOMCU), SCREEN_SETUP);
    const gfx_rect_t home = ui_home_tag_rect("IOMCU");
    tap(home.x + home.w / 2, home.y + home.h / 2);
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
}

TEST_CASE(install_is_a_2s_hold_and_a_short_press_is_a_hint)
{
    const iomcu_view_t v = normal_view();
    open(&v, false);
    REQUIRE(ui_router_current() == SCREEN_IOMCU);
    CHECK(iomcu_screen_ready(IOMCU_PART_INSTALL));
    iomcu_cmd_t c;
    hold(IOMCU_PART_INSTALL, 1.9f);
    CHECK(!iomcu_screen_take(&c));
    CHECK(ui_router_alert() != NULL
          && strcmp(ui_router_alert(), TR(HOLD_HINT_LA_INSTALL)) == 0);
    hold(IOMCU_PART_INSTALL, 2.1f);
    CHECK(iomcu_screen_take(&c));
    CHECK_EQ(c.op, IOMCU_CMD_INSTALL);
    CHECK(!iomcu_screen_take(&c));
    /* The LA image's controls take no press under the normal image. */
    tap_part(IOMCU_PART_ARM);
    tap_part(IOMCU_PART_SAVE);
    CHECK(!iomcu_screen_take(&c));
}

TEST_CASE(install_is_grey_without_link_image_or_safe)
{
    iomcu_view_t v = normal_view();
    open(&v, false);
    REQUIRE(ui_router_current() == SCREEN_IOMCU);
    iomcu_cmd_t c;
    v.la_carried = false;
    iomcu_screen_set_view(&v);
    CHECK(!iomcu_screen_ready(IOMCU_PART_INSTALL));
    hold(IOMCU_PART_INSTALL, 2.5f);
    CHECK(!iomcu_screen_take(&c));
    v = normal_view();
    v.switching = true;
    iomcu_screen_set_view(&v);
    CHECK(!iomcu_screen_ready(IOMCU_PART_INSTALL));
    v = normal_view();
    v.link_up = false;
    iomcu_screen_set_view(&v);
    CHECK(!iomcu_screen_ready(IOMCU_PART_INSTALL));
    v = normal_view();
    iomcu_screen_set_view(&v);
    status(false, true);
    CHECK(!iomcu_screen_ready(IOMCU_PART_INSTALL));
    status(false, false);
    CHECK(iomcu_screen_ready(IOMCU_PART_INSTALL));
    /* SAFE still, but an ARM is on its way. */
    v.arming = true;
    iomcu_screen_set_view(&v);
    CHECK(!iomcu_screen_ready(IOMCU_PART_INSTALL));
    hold(IOMCU_PART_INSTALL, 2.5f);
    CHECK(!iomcu_screen_take(&c));
    v.arming = false;
    iomcu_screen_set_view(&v);
    CHECK(iomcu_screen_ready(IOMCU_PART_INSTALL));
    /* A hold that goes grey under the finger fires nothing. */
    int x = 0, y = 0;
    centre(IOMCU_PART_INSTALL, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 60; ++i) {
        ui_router_tick(1.0f / 60.0f);
    }
    v.switching = true;
    iomcu_screen_set_view(&v);
    for (int i = 0; i < 90; ++i) {
        ui_router_tick(1.0f / 60.0f);
    }
    touch(x, y, TOUCH_EVENT_UP, 1);
    CHECK(!iomcu_screen_take(&c));
}

TEST_CASE(pin_mode_and_arm_under_the_la_image)
{
    const iomcu_view_t v = la_view(LINK_LA_IDLE);
    open(&v, true);
    REQUIRE(ui_router_current() == SCREEN_IOMCU);
    CHECK_EQ(iomcu_screen_pin(), 13u);
    CHECK(!iomcu_screen_ready(IOMCU_PART_PIN_DOWN));
    tap_part(IOMCU_PART_PIN_UP);
    tap_part(IOMCU_PART_PIN_UP);
    tap_part(IOMCU_PART_PIN_UP);
    CHECK_EQ(iomcu_screen_pin(), 22u);
    CHECK(!iomcu_screen_ready(IOMCU_PART_PIN_UP));
    tap_part(IOMCU_PART_PIN_DOWN);
    CHECK_EQ(iomcu_screen_pin(), 15u);
    CHECK(!iomcu_screen_raw());
    tap_part(IOMCU_PART_RAW);
    CHECK(iomcu_screen_raw());
    iomcu_cmd_t c;
    tap_part(IOMCU_PART_ARM);
    REQUIRE(iomcu_screen_take(&c));
    CHECK_EQ(c.op, IOMCU_CMD_ARM);
    CHECK_EQ(c.pin, 15u);
    CHECK(c.raw);
    tap_part(IOMCU_PART_EDGE);
    tap_part(IOMCU_PART_ARM);
    REQUIRE(iomcu_screen_take(&c));
    CHECK(!c.raw);
    /* Nothing held: no STOP, no SAVE. */
    CHECK(!iomcu_screen_ready(IOMCU_PART_STOP));
    CHECK(!iomcu_screen_ready(IOMCU_PART_SAVE));
    /* The install's hold is not shown under the LA image. */
    CHECK(!iomcu_screen_ready(IOMCU_PART_INSTALL));
    /* A view whose pins change keeps a pin it still has. */
    iomcu_view_t w = v;
    w.pins[0] = 15u;
    w.pin_count = 1u;
    iomcu_screen_set_view(&w);
    CHECK_EQ(iomcu_screen_pin(), 15u);
    w.pins[0] = 2u;
    iomcu_screen_set_view(&w);
    CHECK_EQ(iomcu_screen_pin(), 2u);
}

TEST_CASE(stop_acts_on_the_touch)
{
    const iomcu_view_t v = la_view(LINK_LA_WAIT);
    open(&v, true);
    REQUIRE(ui_router_current() == SCREEN_IOMCU);
    CHECK(iomcu_screen_ready(IOMCU_PART_STOP));
    CHECK(!iomcu_screen_ready(IOMCU_PART_ARM));
    CHECK(!iomcu_screen_ready(IOMCU_PART_PIN_UP));
    int x = 0, y = 0;
    centre(IOMCU_PART_STOP, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    iomcu_cmd_t c;
    REQUIRE(iomcu_screen_take(&c));
    CHECK_EQ(c.op, IOMCU_CMD_STOP);
    /* The release asks nothing more. */
    touch(x, y, TOUCH_EVENT_UP, 1);
    CHECK(!iomcu_screen_take(&c));
    /* STOP's press goes through the alert band. */
    ui_router_set_alert("an alert over the controls");
    const ui_screen_t *s = iomcu_screen();
    REQUIRE(s->safe_at != NULL);
    CHECK(s->safe_at(x, y - UI_BAND_H));
    int ax = 0, ay = 0;
    centre(IOMCU_PART_ARM, &ax, &ay);
    CHECK(!s->safe_at(ax, ay - UI_BAND_H));
}

/* STOP counts under a finger that holds another control. */
TEST_CASE(stop_answers_a_second_finger)
{
    const iomcu_view_t v = la_view(LINK_LA_WAIT);
    open(&v, true);
    REQUIRE(ui_router_current() == SCREEN_IOMCU);
    int x = 0, y = 0;
    centre(IOMCU_PART_NORMAL, &x, &y);
    REQUIRE(iomcu_screen_ready(IOMCU_PART_NORMAL));
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    iomcu_cmd_t c;
    CHECK(!iomcu_screen_take(&c));
    int sx = 0, sy = 0;
    centre(IOMCU_PART_STOP, &sx, &sy);
    touch(sx, sy, TOUCH_EVENT_DOWN, 2);
    REQUIRE(iomcu_screen_take(&c));
    CHECK_EQ(c.op, IOMCU_CMD_STOP);
    touch(sx, sy, TOUCH_EVENT_UP, 2);
    touch(x, y, TOUCH_EVENT_UP, 1);
    CHECK(!iomcu_screen_take(&c));
}

TEST_CASE(save_takes_a_held_capture_and_back_is_a_hold)
{
    iomcu_view_t v = la_view(LINK_LA_DONE);
    v.format = LINK_LA_FMT_EDGE;
    v.count = 19660u;
    v.trig = 1811u;
    v.end = LINK_LA_END_FULL;
    open(&v, true);
    REQUIRE(ui_router_current() == SCREEN_IOMCU);
    iomcu_cmd_t c;
    tap_part(IOMCU_PART_SAVE);
    REQUIRE(iomcu_screen_take(&c));
    CHECK_EQ(c.op, IOMCU_CMD_SAVE);
    /* While it fetches: no second SAVE, no way back, ARM still takes. */
    v.save = IOMCU_SAVE_FETCH;
    v.blocks = 800u;
    v.blocks_total = 1586u;
    iomcu_screen_set_view(&v);
    CHECK(!iomcu_screen_ready(IOMCU_PART_SAVE));
    CHECK(!iomcu_screen_ready(IOMCU_PART_NORMAL));
    CHECK(iomcu_screen_ready(IOMCU_PART_ARM));
    v.save = IOMCU_SAVE_WRITE;
    iomcu_screen_set_view(&v);
    CHECK(!iomcu_screen_ready(IOMCU_PART_ARM));
    v.save = IOMCU_SAVE_DONE;
    v.number = 7u;
    iomcu_screen_set_view(&v);
    CHECK(iomcu_screen_ready(IOMCU_PART_SAVE));
    CHECK(iomcu_screen_ready(IOMCU_PART_NORMAL));
    hold(IOMCU_PART_NORMAL, 1.0f);
    CHECK(!iomcu_screen_take(&c));
    CHECK(ui_router_alert() != NULL
          && strcmp(ui_router_alert(), TR(HOLD_HINT_LA_NORMAL)) == 0);
    hold(IOMCU_PART_NORMAL, 2.2f);
    REQUIRE(iomcu_screen_take(&c));
    CHECK_EQ(c.op, IOMCU_CMD_NORMAL);
    /* Nor while an ARM is on its way. */
    CHECK(iomcu_screen_ready(IOMCU_PART_NORMAL));
    v.arming = true;
    iomcu_screen_set_view(&v);
    CHECK(!iomcu_screen_ready(IOMCU_PART_NORMAL));
    hold(IOMCU_PART_NORMAL, 2.2f);
    CHECK(!iomcu_screen_take(&c));
    v.arming = false;
    /* No normal image carried: no way back. */
    v.normal_carried = false;
    iomcu_screen_set_view(&v);
    CHECK(!iomcu_screen_ready(IOMCU_PART_NORMAL));
}

TEST_CASE(every_state_and_save_draws)
{
    static const uint8_t k_saves[] = {
        IOMCU_SAVE_IDLE, IOMCU_SAVE_FETCH, IOMCU_SAVE_WAIT, IOMCU_SAVE_WRITE,
        IOMCU_SAVE_DONE, IOMCU_SAVE_FAILED,
    };
    iomcu_view_t v = la_view(LINK_LA_DONE);
    open(&v, true);
    REQUIRE(ui_router_current() == SCREEN_IOMCU);
    for (uint8_t st = 0u; st < (uint8_t)LINK_LA_STATE_COUNT; ++st) {
        for (size_t k = 0u; k < sizeof(k_saves); ++k) {
            v.state = st;
            v.save = k_saves[k];
            v.why = (uint8_t)(k + 1u);
            v.end = (uint8_t)(k % 6u);
            v.format = (k & 1u) ? LINK_LA_FMT_RAW4 : LINK_LA_FMT_EDGE;
            v.trig = (k & 2u) ? 5u : LINK_LA_NO_TRIG;
            iomcu_screen_set_view(&v);
            ui_router_render(&cv, 0);
        }
    }
    /* The normal image and no link draw too. */
    v = normal_view();
    v.link_up = false;
    iomcu_screen_set_view(&v);
    ui_router_render(&cv, 0);
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
}

TEST_CASE(the_la_image_keeps_the_output_screens_shut)
{
    const iomcu_view_t v = la_view(LINK_LA_IDLE);
    open(&v, true);
    static const ui_screen_id_t k_shut[] = {
        SCREEN_MOTOR, SCREEN_SERVO, SCREEN_ANALYSER, SCREEN_BALANCE,
        SCREEN_OUTPUTS, SCREEN_SUPPLY, SCREEN_SERVO_LIVE, SCREEN_SERVO_KST,
        SCREEN_SERVO_HITEC,
    };
    ui_router_goto(SCREEN_OVERVIEW);
    for (size_t i = 0u; i < sizeof(k_shut) / sizeof(k_shut[0]); ++i) {
        ui_router_set_alert(NULL);
        ui_router_goto(k_shut[i]);
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        CHECK(ui_router_alert() != NULL
              && strcmp(ui_router_alert(), TR(IOM_SHUT)) == 0);
    }
    /* LOGS, SETUP and FILES stay open. */
    ui_router_goto(SCREEN_LOGS);
    CHECK_EQ(ui_router_current(), SCREEN_LOGS);
    ui_router_goto(SCREEN_SETUP);
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    /* The normal image opens them again. */
    status(false, false);
    ui_router_goto(SCREEN_MOTOR);
    CHECK_EQ(ui_router_current(), SCREEN_MOTOR);
    /* The LA image coming up under MOTOR & ESC puts IOMCU on top. */
    status(true, false);
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
    /* The bit without a link gates nothing: the menu's last word. */
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.capabilities = (uint16_t)LINK_CAP_LA_IMAGE;
    ui_router_set_status(&st);
    ui_router_goto(SCREEN_SUPPLY);
    CHECK_EQ(ui_router_current(), SCREEN_SUPPLY);
}

TEST_CASE(the_band_names_the_la_mode)
{
    CHECK_STR_EQ(ui_band_mode_la(), "LA");
    const iomcu_view_t v = la_view(LINK_LA_IDLE);
    open(&v, true);
    CHECK(ui_router_status()->mode != NULL
          && strcmp(ui_router_status()->mode, "LA") == 0);
}

/* RBMOD CARRIER's ASK AGAIN: under the normal image alone, and a change of
 * its row or of its readiness draws the screen again. */
TEST_CASE(ask_again_shows_under_the_normal_image_alone)
{
    iomcu_view_t v = la_view(LINK_LA_IDLE);
    v.carrier = (uint8_t)BOARD_ASK_ROW_NO;
    v.carrier_ready = true;
    open(&v, true);
    REQUIRE(ui_router_current() == SCREEN_IOMCU);
    iomcu_cmd_t c;
    tap_part(IOMCU_PART_CARRIER);
    CHECK(!iomcu_screen_take(&c));

    v = normal_view();
    v.carrier = (uint8_t)BOARD_ASK_ROW_NO;
    v.carrier_ready = true;
    open(&v, false);
    tap_part(IOMCU_PART_CARRIER);
    CHECK(iomcu_screen_take(&c));
    CHECK_EQ(c.op, IOMCU_CMD_CARRIER);

    const size_t n = (size_t)W * H * sizeof(gfx_color_t);
    gfx_color_t *was = malloc(n);
    REQUIRE_ALLOC(was);
    for (int i = 0; i < 2; ++i) {
        ui_router_render(&cv, 0);
        memcpy(was, fb, n);
        if (i == 0) {
            v.carrier = (uint8_t)BOARD_ASK_ROW_YES;
        } else {
            v.carrier_ready = false;
        }
        iomcu_screen_set_view(&v);
        ui_router_render(&cv, 0);
        CHECK(memcmp(was, fb, n) != 0);
    }
    free(was);
}

int main(void)
{
    RUN(the_setup_tile_opens_iomcu_and_home_returns);
    RUN(install_is_a_2s_hold_and_a_short_press_is_a_hint);
    RUN(install_is_grey_without_link_image_or_safe);
    RUN(pin_mode_and_arm_under_the_la_image);
    RUN(stop_acts_on_the_touch);
    RUN(stop_answers_a_second_finger);
    RUN(save_takes_a_held_capture_and_back_is_a_hold);
    RUN(every_state_and_save_draws);
    RUN(the_la_image_keeps_the_output_screens_shut);
    RUN(the_band_names_the_la_mode);
    RUN(ask_again_shows_under_the_normal_image_alone);
    return test_summary("iomcu_screen");
}
