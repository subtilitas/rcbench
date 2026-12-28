/**
 * @file
 * @brief BACKUP's picture in each state of its list and of a load
 *         (sbk_draw.c), and its 2s hold that a finger slides off.
 *
 * Cases:
 * - each_state_of_the_list_has_a_picture_of_its_own
 * - each_answer_of_a_load_has_a_picture_of_its_own
 * - a_finger_that_slides_off_the_hold_loads_nothing
 *
 * SPDX-License-Identifier: MIT
 */
#include "settings_rig.h"

#include "sbk_card_rig.h"
#include "sbk_ctl.h"
#include "sbk_screen.h"
#include "settings_backup.h"
#include "settings_file.h"
#include "../../shared/ui/setup/sbk_screen_test.h"

/** @brief How many pictures a case compares, at most. */
#define PICTURES 8

/** @brief What the panel feeds the driver. */
static sbk_feed_t g_feed;
/** @brief The pictures seen, a hash each. */
static uint32_t g_seen[PICTURES];
/** @brief How many of them. */
static int g_n;

/** @brief Frames in which the card task answers at once, 20 of them. */
static void settle(void)
{
    for (int i = 0; i < 20; ++i) {
        sb_req_t q;
        sb_done_t done;
        if (sbk_tick(&g_feed, &q)) {
            sb_run(&k_io, &q, sbk_buffer(), sbk_buffer_size(), &done);
            sbk_done(&done, g_feed.armed);
        }
        ui_router_tick(0.016f);
    }
}

/** @brief The panel with settings of its own, and BACKUP opened on the card
 *         as it is, its list not read. */
static void open(void)
{
    if (s_fb == NULL) {
        s_fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(s_fb);
    }
    gfx_canvas_init(&s_c, s_fb, W, H, W);
    s_has_saved = false;
    s_has_text = false;
    settings_set_store(&s_text_store);
    settings_init();
    settings_set(SET_BRIGHTNESS, 60.0f);
    CHECK(settings_save());
    settings_init();
    sbk_init();
    memset(&g_feed, 0, sizeof(g_feed));
    g_feed.mounted = g_fake.mounted;
    ui_text_set_language(UI_LANG_EN);
    ui_router_init();
    ui_router_goto(SCREEN_SETUP);
    settle();
    (void)sbk_screen_open(false);
    CHECK_EQ(ui_router_current(), SCREEN_SET_LOAD);
}

/** @brief Draws the screen and checks that no state before looked the same. */
static void another(const char *state)
{
    ui_router_invalidate();
    ui_router_render(&s_c, 0);
    uint32_t h = 2166136261u;
    for (int i = UI_BAND_H * W; i < W * H; ++i) {
        h = (h ^ (uint32_t)s_fb[i]) * 16777619u;
    }
    for (int i = 0; i < g_n; ++i) {
        if (g_seen[i] == h) {
            T_FAIL("%s looks like state %d", state, i);
        }
    }
    CHECK(g_n < PICTURES);
    g_seen[g_n++] = h;
}

/** @brief A settings file as @p name; "" for @p written leaves its date out. */
static void put(const char *name, const char *written, const char *lines)
{
    static char text[SF_FILE_MAX + 1u];
    const int n = snprintf(text, sizeof(text),
                           "rcbench settings, format 1\nPanel: 0.23.15\n"
                           "Written: %s\n%send\n", written, lines);
    CHECK_EQ(f_write(NULL, name, text, (size_t)n), SB_IO_OK);
}

/** @brief A finger @p id at a place of the panel. */
static void one(int x, int y, touch_event_type_t type, uint8_t id)
{
    const touch_event_t e = { .type = type,
                              .point = { .id = id, .x = (int16_t)x,
                                         .y = (int16_t)y } };
    ui_router_event(&e);
}

TEST_CASE(each_state_of_the_list_has_a_picture_of_its_own)
{
    g_n = 0;
    fake_fresh();
    open();
    another("the list being read");
    settle();
    CHECK_EQ(sbk_list_code(), SB_OK);
    another("a card without a settings file");
    fake_fresh();
    g_fake.mounted = false;
    open();
    settle();
    CHECK_EQ(sbk_list_code(), SB_NO_CARD);
    another("no card");
    fake_fresh();
    put("AUTO1.TXT", "2026-11-20 10:00:00 UTC", "brightness = 80\n");
    CHECK_EQ(f_write(NULL, "AUTO2.TXT", "hello\n", 6u), SB_IO_OK);
    open();
    settle();
    another("a file, and one that is none");
    const gfx_rect_t good = sbk_screen_row(0), bad = sbk_screen_row(1);
    tap(good.x + good.w / 2, UI_BAND_H + good.y + good.h / 2);
    CHECK(sbk_screen_hold_ready());
    another("the file chosen");
    tap(bad.x + bad.w / 2, UI_BAND_H + bad.y + bad.h / 2);
    CHECK_EQ(sbk_screen_chosen(), 1);
    CHECK(!sbk_screen_hold_ready());
    another("the other one chosen");
}

TEST_CASE(each_answer_of_a_load_has_a_picture_of_its_own)
{
    g_n = 0;
    fake_fresh();
    put("AUTO1.TXT", "x", "brightness = 80\n");
    put("AUTO2.TXT", "x",
        "k1 = 1\nk2 = 1\nk3 = 1\nk4 = 1\nk5 = 1\nk6 = 1\nk7 = 1\nk8 = 1\n"
        "k9 = 1\nk10 = 1\nk11 = 1\nk12 = 1\nk13 = 1\nk14 = 1\nk15 = 1\n"
        "k16 = 1\nk17 = 1\nk18 = 1\nk19 = 1\nk20 = 1\n");
    open();
    settle();
    sbk_ask_load(0);
    another("the file being read");
    settle();
    CHECK_EQ(sbk_load_state(), SBK_LOAD_DONE);
    another("loaded");
    sbk_load_clear();
    sbk_ask_load(1);
    settle();
    CHECK_EQ(sbk_load_result(NULL)->refused_n, 20);
    another("more refused lines than the list has rows");
    sbk_load_clear();
    sbk_ask_load(0);
    g_feed.armed = true;
    settle();
    CHECK_EQ(sbk_load_why(NULL, NULL), SBK_WHY_ARMED);
    another("ARMED");
    g_feed.armed = false;
    sbk_load_clear();
    sbk_ask_load(0);
    g_fake.fail_read = true;
    settle();
    CHECK_EQ(sbk_load_why(NULL, NULL), SBK_WHY_CARD);
    another("a card that reads nothing");
}

/* The hold needs the finger on it: 3s after it slid off nothing is loaded,
 * and the next finger's 2s load the file. */
TEST_CASE(a_finger_that_slides_off_the_hold_loads_nothing)
{
    fake_fresh();
    put("AUTO1.TXT", "x", "brightness = 80\n");
    open();
    settle();
    const gfx_rect_t row = sbk_screen_row(0);
    tap(row.x + row.w / 2, UI_BAND_H + row.y + row.h / 2);
    const gfx_rect_t h = sbk_screen_part(SBK_PART_HOLD);
    const int x = h.x + h.w / 2, y = UI_BAND_H + h.y + h.h / 2;
    one(x, y, TOUCH_EVENT_DOWN, 1);
    ui_router_tick(1.0f);
    one(x + 4, y, TOUCH_EVENT_MOVE, 1);
    ui_router_tick(0.5f);
    one(x, y - h.h, TOUCH_EVENT_MOVE, 1);
    for (int i = 0; i < 12; ++i) {
        ui_router_tick(0.25f);
    }
    CHECK_EQ(sbk_load_state(), SBK_LOAD_IDLE);
    one(x, y, TOUCH_EVENT_DOWN, 2);
    for (int i = 0; i < 9; ++i) {
        ui_router_tick(0.25f);
    }
    CHECK(sbk_load_state() != SBK_LOAD_IDLE);
    one(x, y, TOUCH_EVENT_UP, 2);
    one(x, y - h.h, TOUCH_EVENT_UP, 1);
    settle();
    CHECK_FEQ(settings_get(SET_BRIGHTNESS), 80.0f);
}

int main(void)
{
    RUN(each_state_of_the_list_has_a_picture_of_its_own);
    RUN(each_answer_of_a_load_has_a_picture_of_its_own);
    RUN(a_finger_that_slides_off_the_hold_loads_nothing);
    return test_summary("sbk_states");
}
