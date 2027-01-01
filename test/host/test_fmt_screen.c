/**
 * @file
 * @brief FORMAT CARD through the glass (fmt_screen.h): the row on SETUP > SD
 *        CARD, the counts, the 2s hold at 1999 and 2000ms, each reason that
 *        keeps it shut also part way through it, a card swapped under it, the
 *        bar behind which neither BACK nor the home tag leaves, each way a
 *        format ends, and the way to WI-FI and back.
 *
 * The card and its task are fmt_host_io.h's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "settings_rig.h"

#include "fmt_host_io.h"
#include "fmt_int.h"
#include "sbk_ctl.h"
#include "settings_rows_int.h"

static fmth_t g_h;

static void frame(float dt_s) { ui_router_tick(dt_s); }

static void draw(void)
{
    ui_router_render(&s_c, 0);
    ui_router_render(&s_c, 1);
}

/* The panel on SETUP > SD CARD, a 64GB card with files in. */
static void start(ui_lang_t lang)
{
    if (!s_fb) {
        s_fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(s_fb);
    }
    gfx_canvas_init(&s_c, s_fb, W, H, W);
    s_has_saved = false;
    s_has_text = false;
    settings_set_store(&s_text_store);
    settings_init();
    sbk_init();
    fk_free(&g_h.own);
    const fmt_io_t io = fmth_init(&g_h, "UNITEST", NULL);
    fmt_screen_set_io(&io);
    fk_dir(g_h.card, "Servos/KST_X10-0000A");
    fk_dir(g_h.card, "Planes/DISCUS");
    fk_file(g_h.card, "USER/LOGS/A.CSV", NULL, 5000u);
    fk_file(g_h.card, "BENCH/PRINTER/CONF/P12.TXT", NULL, 10u);
    ui_router_init();
    ui_text_set_language(lang);
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    ui_router_set_status(&st);
    ui_router_goto(SCREEN_SETUP);
    settings_screen_open_on(SET_CAT_CARD, 0);
}

static void touch(touch_event_type_t type, int id, int x, int y)
{
    const touch_event_t e = { .type = type,
                              .point = { .id = (uint8_t)id, .x = (int16_t)x,
                                         .y = (int16_t)(y + UI_BAND_H) } };
    ui_router_event(&e);
}

static void at_part(fmt_part_t p, int *x, int *y)
{
    const gfx_rect_t r = fmt_screen_part(p);
    *x = r.x + r.w / 2;
    *y = r.y + r.h / 2;
}

static void down(fmt_part_t p)
{
    int x, y;
    at_part(p, &x, &y);
    touch(TOUCH_EVENT_DOWN, 1, x, y);
}

static void up(fmt_part_t p)
{
    int x, y;
    at_part(p, &x, &y);
    touch(TOUCH_EVENT_UP, 1, x, y);
}

static void tap_part(fmt_part_t p)
{
    down(p);
    up(p);
}

static void home(void)
{
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 2, .x = 60, .y = 30 } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

/* The screen open, the card counted. */
static void open_screen(ui_lang_t lang)
{
    start(lang);
    ui_router_goto(SCREEN_SET_FMT);
    frame(0.016f);
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_READY);
}

/* The hold to its end. */
static void hold_2s(void)
{
    down(FMT_PART_HOLD);
    for (int i = 0; i < 21; ++i) {
        frame(0.1f);
    }
    up(FMT_PART_HOLD);
}

TEST_CASE(the_last_row_of_sd_card_opens_the_screen)
{
    start(UI_LANG_EN);
    const int n = settings_screen_rows(SET_CAT_CARD);
    const settings_row_t r = settings_rows_entry(SET_CAT_CARD, n - 1);
    CHECK(r.custom == fmt_setup_row());
    CHECK_EQ(r.custom->label, TX_FMT_ROW);
    r.custom->tap();
    CHECK_EQ(ui_router_current(), SCREEN_SET_FMT);
    CHECK_STR_EQ(ui_router_title(SCREEN_SET_FMT), "FORMAT CARD");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(ui_router_title(SCREEN_SET_FMT), "KARTE FORMATIEREN");
    frame(0.016f);
    home();
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
}

TEST_CASE(the_card_is_counted_before_the_hold_opens)
{
    start(UI_LANG_EN);
    g_h.defer = true;
    ui_router_goto(SCREEN_SET_FMT);
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_COUNTING);
    CHECK(!fmt_hold_ready());
    draw();
    hold_2s();
    tap_part(FMT_PART_AUX);
    CHECK_EQ(fmt_v.at, FMT_COUNTING);
    CHECK_EQ(g_h.formats, 0u);
    CHECK(fmth_run(&g_h));
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_READY);
    CHECK_EQ(fmt_v.count.servos, 1u);
    CHECK_EQ(fmt_v.count.planes, 1u);
    CHECK_EQ(fmt_v.count.logs, 1u);
    CHECK_EQ(fmt_v.count.printers, 1u);
    CHECK_EQ(fmt_v.count.files, 2u);
    CHECK(fmt_hold_ready());
    draw();
}

TEST_CASE(a_hold_of_1999ms_erases_nothing_and_2000ms_does)
{
    open_screen(UI_LANG_EN);
    down(FMT_PART_HOLD);
    for (int i = 0; i < 1999; ++i) {
        frame(0.001f);
    }
    up(FMT_PART_HOLD);
    CHECK_EQ(g_h.formats, 0u);
    CHECK_STR_EQ(ui_router_alert(), "Hold 2s to erase and format the card.");
    CHECK_EQ(fmt_v.at, FMT_READY);
    down(FMT_PART_HOLD);
    for (int i = 0; i < 2002; ++i) {
        frame(0.001f);
    }
    CHECK_EQ(g_h.formats, 1u);
    CHECK_EQ(fmt_v.at, FMT_RESULT);
    CHECK_EQ(fmt_v.req.code, CARD_FMT_OK);
    /* Held on and let go: once is once. */
    for (int i = 0; i < 30; ++i) {
        frame(0.1f);
    }
    up(FMT_PART_HOLD);
    CHECK_EQ(g_h.formats, 1u);
    /* Asked for the card that was shown. */
    CHECK_EQ(g_h.last.key, 0x64u);
    CHECK_STR_EQ(g_h.last.user_logs, CARD_USER_LOGS);
    CHECK_STR_EQ(g_h.last.auto_logs, CARD_AUTO_LOGS);
    CHECK_STR_EQ(fmt_v.req.keep, "KST_X10-0000A");
    /* The panel's settings go onto the new card. */
    CHECK_EQ(sbk_save_state(), SBK_SAVE_WRITING);
    draw();
}

TEST_CASE(a_finger_that_slides_off_or_is_lost_erases_nothing)
{
    open_screen(UI_LANG_EN);
    down(FMT_PART_HOLD);
    frame(1.0f);
    touch(TOUCH_EVENT_MOVE, 1, 100, 200);
    frame(1.5f);
    CHECK_EQ(g_h.formats, 0u);
    touch(TOUCH_EVENT_UP, 1, 100, 200);
    down(FMT_PART_HOLD);
    frame(1.0f);
    ui_router_cancel_gestures();
    frame(1.5f);
    CHECK_EQ(g_h.formats, 0u);
    /* A tap on nothing, and an event that is none. */
    touch(TOUCH_EVENT_DOWN, 1, 100, 500);
    touch(TOUCH_EVENT_UP, 1, 100, 500);
    fmt_screen()->event(NULL);
    CHECK_EQ(fmt_v.at, FMT_READY);
}

/* The bench's seven reasons, one at a time. */
#define REASONS 7
static void reason(int i, bool on)
{
    // cppcheck-suppress constVariablePointer
    card_fmt_busy_t *b = &g_h.now.busy;
    bool *const flag[REASONS] = { &b->armed, &b->supply, &b->run,
                                  &b->programmer, &b->update, &b->job,
                                  &b->held };
    *flag[i] = on;
}

TEST_CASE(each_reason_shuts_the_hold_and_ends_one_under_way)
{
    for (int lang = 0; lang < 2; ++lang) {
        open_screen(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (int i = 0; i < REASONS; ++i) {
            frame(0.016f);
            CHECK(fmt_hold_ready());
            /* Before the press, and 1s into it. */
            reason(i, true);
            frame(0.016f);
            draw();
            hold_2s();
            CHECK_EQ(g_h.formats, 0u);
            reason(i, false);
            frame(0.016f);
            down(FMT_PART_HOLD);
            frame(1.0f);
            reason(i, true);
            frame(0.016f);
            reason(i, false);
            frame(1.5f);
            CHECK_EQ(g_h.formats, 0u);
            up(FMT_PART_HOLD);
        }
    }
}

TEST_CASE(another_card_is_counted_and_never_erased_by_the_old_hold)
{
    open_screen(UI_LANG_EN);
    down(FMT_PART_HOLD);
    frame(1.0f);
    const unsigned counts = g_h.counts;
    g_h.slot.key = g_h.now.key = 0x65u;     /* swapped, and found */
    g_h.slot.mount = ++g_h.now.mount;
    frame(1.5f);
    frame(1.5f);
    CHECK_EQ(g_h.formats, 0u);
    CHECK_EQ(g_h.counts, counts + 1u);
    CHECK_EQ(fmt_v.at, FMT_READY);
    CHECK_EQ(fmt_v.shown.key, 0x65u);
    /* Pulled. */
    g_h.slot = (fmt_now_t){ .mount = g_h.now.mount };
    g_h.now.state = CARD_STATE_NONE;
    g_h.now.key = 0u;
    frame(0.016f);
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_READY);
    CHECK(!fmt_hold_ready());
    CHECK(!fmt_aux_wifi());
    draw();
    hold_2s();
    CHECK_EQ(g_h.formats, 0u);
}

TEST_CASE(a_card_swapped_while_it_is_counted_is_counted_again)
{
    start(UI_LANG_EN);
    g_h.defer = true;
    ui_router_goto(SCREEN_SET_FMT);
    frame(0.016f);
    CHECK(fmth_run(&g_h));
    g_h.now.key = g_h.slot.key = 0x66u;
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_COUNTING);
    CHECK(fmth_run(&g_h));
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_READY);
    CHECK_EQ(fmt_v.shown.key, 0x66u);
}

TEST_CASE(a_card_the_panel_cannot_read_has_the_hold_and_no_download)
{
    for (int lang = 0; lang < 2; ++lang) {
        start(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        g_h.slot.state = CARD_STATE_NO_FAT;
        g_h.slot.fs_type = 0u;
        ui_router_goto(SCREEN_SET_FMT);
        frame(0.016f);
        frame(0.016f);
        CHECK_EQ(fmt_v.at, FMT_READY);
        CHECK(!fmt_aux_wifi());
        CHECK(fmt_hold_ready());
        draw();
        hold_2s();
        CHECK_EQ(g_h.formats, 1u);
        CHECK_EQ(fmt_v.req.code, CARD_FMT_OK);
        draw();
        /* One that does not start has none. */
        g_h.slot = (fmt_now_t){ .state = CARD_STATE_UNREADABLE };
        tap_part(FMT_PART_AUX);
        frame(0.016f);
        frame(0.016f);
        CHECK_EQ(fmt_v.at, FMT_READY);
        CHECK(!fmt_hold_ready());
        draw();
    }
}

TEST_CASE(nothing_leaves_the_screen_while_it_formats)
{
    open_screen(UI_LANG_EN);
    g_h.defer = true;
    hold_2s();
    CHECK_EQ(fmt_v.at, FMT_RUNNING);
    draw();
    g_h.total = 200u;
    g_h.done = 99u;
    frame(0.016f);
    CHECK_EQ(fmt_v.percent, 49u);
    draw();
    tap_part(FMT_PART_BACK);
    tap_part(FMT_PART_AUX);
    home();
    (void)ui_router_home();
    CHECK_EQ(ui_router_current(), SCREEN_SET_FMT);
    CHECK_EQ(fmt_v.at, FMT_RUNNING);
    CHECK(fmt_screen()->covered());
    hold_2s();
    /* A screen the panel opens itself: the format goes on, and shows when
     * the screen is back. */
    ui_router_goto(SCREEN_BUSFAULT);
    CHECK_EQ(g_h.cancels, 0u);
    ui_router_goto(SCREEN_SET_FMT);
    CHECK_EQ(fmt_v.at, FMT_RUNNING);
    g_h.done = 200u;
    frame(0.016f);
    CHECK_EQ(fmt_v.percent, 100u);
    CHECK(fmth_run(&g_h));
    frame(0.016f);
    CHECK_EQ(g_h.formats, 1u);
    CHECK_EQ(fmt_v.at, FMT_RESULT);
    CHECK(!fmt_screen()->covered());
    tap_part(FMT_PART_BACK);
    CHECK(ui_router_current() != SCREEN_SET_FMT);
}

TEST_CASE(each_way_it_ends_is_said_and_rescan_counts)
{
    for (int lang = 0; lang < 2; ++lang) {
        /* One past the last code is said too. */
        for (int code = CARD_FMT_IN_USE; code <= CARD_FMT_FOLDERS + 1;
             ++code) {
            open_screen(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
            g_h.answer = (card_fmt_code_t)code;
            hold_2s();
            CHECK_EQ(fmt_v.at, FMT_RESULT);
            CHECK_EQ(fmt_v.req.code, code);
            CHECK(!fmt_hold_ready());
            CHECK_EQ(sbk_save_state(), SBK_SAVE_IDLE);
            draw();
            tap_part(FMT_PART_AUX);
            frame(0.016f);
            frame(0.016f);
            CHECK_EQ(fmt_v.at, FMT_READY);
            CHECK_EQ(ui_router_current(), SCREEN_SET_FMT);
        }
    }
}

TEST_CASE(the_servo_count_outlives_a_format_that_failed)
{
    open_screen(UI_LANG_EN);
    g_h.answer = CARD_FMT_WRITE;
    hold_2s();
    CHECK_EQ(fmt_v.req.code, CARD_FMT_WRITE);
    tap_part(FMT_PART_AUX);
    frame(0.016f);
    frame(0.016f);
    CHECK_EQ(fmt_v.shown.state, CARD_STATE_NO_FAT);
    draw();
    g_h.answer = CARD_FMT_OK;
    hold_2s();
    CHECK_EQ(fmt_v.req.code, CARD_FMT_OK);
    CHECK_STR_EQ(g_h.last.keep, "KST_X10-0000A");
    fm_stat_t st;
    CHECK_EQ(g_h.io.stat(g_h.io.ctx, "Servos/KST_X10-0000A", &st), FM_OK);
    /* Another card does not get it. */
    g_h.slot.state = CARD_STATE_NO_FAT;
    g_h.slot.key = 0x70u;
    tap_part(FMT_PART_AUX);
    frame(0.016f);
    frame(0.016f);
    draw();
    hold_2s();
    CHECK_STR_EQ(g_h.last.keep, "");
}

TEST_CASE(a_folder_that_did_not_read_is_said_on_the_screen)
{
    for (int lang = 0; lang < 2; ++lang) {
        start(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        g_h.card->fail_call = FK_WALK;
        g_h.card->fail_nth = 2;
        g_h.card->fail_err = FM_ERR_IO;
        ui_router_goto(SCREEN_SET_FMT);
        frame(0.016f);
        frame(0.016f);
        CHECK_EQ(fmt_v.at, FMT_READY);
        CHECK(fmt_v.count.partial);
        draw();
    }
}

TEST_CASE(wifi_opens_and_returns_here)
{
    open_screen(UI_LANG_EN);
    CHECK(fmt_aux_wifi());
    tap_part(FMT_PART_AUX);
    CHECK_EQ(ui_router_current(), SCREEN_WIFI);
    CHECK_EQ(ui_router_parent(SCREEN_WIFI), SCREEN_SET_FMT);
    const unsigned counts = g_h.counts;
    ui_router_goto(ui_router_parent(SCREEN_WIFI));
    frame(0.016f);
    frame(0.016f);
    CHECK_EQ(g_h.counts, counts + 1u);
    CHECK_EQ(fmt_v.at, FMT_READY);
}

TEST_CASE(leaving_ends_a_count_and_coming_back_starts_one)
{
    start(UI_LANG_EN);
    g_h.defer = true;
    ui_router_goto(SCREEN_SET_FMT);
    frame(0.016f);
    ui_router_goto(SCREEN_SETUP);
    CHECK_EQ(g_h.cancels, 1u);
    /* Back before the old one has ended. */
    ui_router_goto(SCREEN_SET_FMT);
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_COUNTING);
    /* The old one's answer is not shown: the card is counted again. */
    CHECK(fmth_run(&g_h));
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_COUNTING);
    CHECK_EQ(g_h.counts, 1u);
    CHECK(fmth_run(&g_h));
    frame(0.016f);
    CHECK_EQ(fmt_v.at, FMT_READY);
    CHECK_EQ(g_h.counts, 2u);
}

TEST_CASE(a_task_that_takes_no_request_erases_nothing)
{
    open_screen(UI_LANG_EN);
    g_h.refuse = true;
    hold_2s();
    CHECK_EQ(fmt_v.at, FMT_READY);
    CHECK_EQ(g_h.formats, 0u);
    /* And a screen without a task shows no hold. */
    fmt_screen_set_io(NULL);
    ui_router_goto(SCREEN_SETUP);
    ui_router_goto(SCREEN_SET_FMT);
    frame(0.016f);
    draw();
    CHECK(!fmt_hold_ready());
    CHECK_EQ(fmt_screen_part((fmt_part_t)9).w, 0);
}

int main(void)
{
    fk_init(&g_h.own);
    RUN(the_last_row_of_sd_card_opens_the_screen);
    RUN(the_card_is_counted_before_the_hold_opens);
    RUN(a_hold_of_1999ms_erases_nothing_and_2000ms_does);
    RUN(a_finger_that_slides_off_or_is_lost_erases_nothing);
    RUN(each_reason_shuts_the_hold_and_ends_one_under_way);
    RUN(another_card_is_counted_and_never_erased_by_the_old_hold);
    RUN(a_card_swapped_while_it_is_counted_is_counted_again);
    RUN(a_card_the_panel_cannot_read_has_the_hold_and_no_download);
    RUN(nothing_leaves_the_screen_while_it_formats);
    RUN(each_way_it_ends_is_said_and_rescan_counts);
    RUN(the_servo_count_outlives_a_format_that_failed);
    RUN(a_folder_that_did_not_read_is_said_on_the_screen);
    RUN(wifi_opens_and_returns_here);
    RUN(leaving_ends_a_count_and_coming_back_starts_one);
    RUN(a_task_that_takes_no_request_erases_nothing);
    fk_free(&g_h.own);
    free(s_fb);
    return test_summary("fmt_screen");
}
