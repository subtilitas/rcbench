/**
 * @file
 * @brief What the analyser decides: which state word it shows, and that a
 *         failsafe frame is never presented as if it were live.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"
#include "tick_wrap.h"

#include "analyser_screen.h"
#include "out_bind.h"
#include "port_view.h"
#include "rx_link.h"
#include "rxbus.h"
#include "settings.h"
#include "prog5v_box.h"
#include "prog_supply_link.h"
#include "instruments_spots.h"
#include "ui_board.h"
#include "ui_screen.h"
#include "ui_theme.h"
#include "link_pages_rx.h"
#include "link_pages_status.h"

#include "port_picks.h"
#include "../../shared/ui/receiver/analyser_help_int.h"
#include "../../shared/ui/receiver/analyser_screen_test.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

#define W UI_PANEL_W
#define H UI_PANEL_H

static gfx_color_t *fb;
static gfx_canvas_t cv;
static const ui_screen_t *scr;

static void fresh(void)
{
    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    scr = analyser_screen();
    scr->reset();
}

static int count_of(gfx_color_t c)
{
    int n = 0;
    for (int i = 0; i < W * H; ++i) {
        if (fb[i] == c) { ++n; }
    }
    return n;
}

static void push_at(uint32_t now, uint16_t all, int ch, uint16_t value,
                    bool failsafe, bool frame_lost)
{
    sbus_frame_t f;
    memset(&f, 0, sizeof(f));
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = all;
    }
    if (ch >= 0) {
        f.channel[ch] = value;
    }
    f.failsafe   = failsafe;
    f.frame_lost = frame_lost;
    sbus_decoder_t d;
    sbus_decoder_reset(&d);
    d.frames = 100;
    uint8_t raw[SBUS_FRAME_BYTES];
    memset(raw, 0, sizeof(raw));
    raw[0] = SBUS_HEADER;
    analyser_screen_push(&f, &d, raw, SBUS_FRAME_BYTES, now);
}

static void push(bool failsafe, bool frame_lost)
{
    push_at(10, 1024, -1, 0, failsafe, frame_lost);
}

/*
 * Pins: a receiver in failsafe sends sixteen well-formed values it generates
 * itself, and the screen draws them in the danger colour, not the live one.
 */
TEST_CASE(a_failsafe_frame_is_not_drawn_like_a_live_one)
{
    fresh();
    push(false, false);
    scr->render(&cv, 0);
    const int live_accent = count_of(ui_theme_color(UI_C_ACCENT));
    const int live_danger = count_of(ui_theme_color(UI_C_DANGER));

    fresh();
    push(true, false);
    scr->render(&cv, 0);
    const int fs_danger = count_of(ui_theme_color(UI_C_DANGER));

    CHECK(live_accent > 0);
    CHECK(fs_danger > live_danger);
    /* The bars themselves change colour, not only a badge. */
    if (fs_danger < 400) {
        T_FAIL("failsafe painted only %d danger pixels; the channels are "
               "still drawn as though they meant something", fs_danger);
    }
}

/* Nothing pushed is not the same as zeros pushed. */
TEST_CASE(silence_is_its_own_state)
{
    fresh();
    scr->render(&cv, 0);
    const int quiet = count_of(ui_theme_color(UI_C_OK));
    CHECK_EQ(quiet, 0);

    push(false, false);
    scr->render(&cv, 0);
    CHECK(count_of(ui_theme_color(UI_C_OK)) > 0);

    analyser_screen_silent(500);
    scr->render(&cv, 0);
    CHECK_EQ(count_of(ui_theme_color(UI_C_OK)), 0);
}

/* Frame-lost is a third state, and warns rather than alarms: the frame did
 * not arrive whole, which is not the same as the transmitter being gone. */
TEST_CASE(frame_lost_warns_without_claiming_failsafe)
{
    fresh();
    push(false, true);
    scr->render(&cv, 0);
    CHECK(count_of(ui_theme_color(UI_C_WARN)) > 0);
    CHECK_EQ(count_of(ui_theme_color(UI_C_OK)), 0);
}

/*
 * A cancel abandons a tab press: the panel's record of the glass is stale,
 * and the track id the press owned is one the controller reuses, so a later
 * contact lifting over the tab must not switch the pane.
 */
TEST_CASE(a_cancelled_tab_press_does_not_switch_the_pane)
{
    fresh();
    push(false, false);
    scr->render(&cv, 0);
    gfx_color_t *chan = malloc((size_t)W * H * sizeof(gfx_color_t));
    REQUIRE_ALLOC(chan);
    memcpy(chan, fb, (size_t)W * H * sizeof(gfx_color_t));

    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
        .point = { .id = 1, .x = AN_TAB_X(1), .y = IN_TAB_Y, .strength = 40 } };
    scr->event(&e);
    scr->cancel();
    e.type = TOUCH_EVENT_UP;
    scr->event(&e);
    scr->render(&cv, 0);
    CHECK_EQ(memcmp(chan, fb, (size_t)W * H * sizeof(gfx_color_t)), 0);

    /* And the row is not stuck. */
    e.type = TOUCH_EVENT_DOWN;
    scr->event(&e);
    e.type = TOUCH_EVENT_UP;
    scr->event(&e);
    scr->render(&cv, 0);
    CHECK(memcmp(chan, fb, (size_t)W * H * sizeof(gfx_color_t)) != 0);
    free(chan);
}

/*
 * A press already drawn is drawn released once it is cancelled.  The screen
 * caches its frame per buffer by revision, so a cancel that cleared the
 * press without moving the revision would leave the tab painted held.
 */
TEST_CASE(a_cancelled_tab_press_already_drawn_is_redrawn_released)
{
    fresh();
    push(false, false);
    scr->render(&cv, 0);
    gfx_color_t *idle = malloc((size_t)W * H * sizeof(gfx_color_t));
    REQUIRE_ALLOC(idle);
    memcpy(idle, fb, (size_t)W * H * sizeof(gfx_color_t));

    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
        .point = { .id = 1, .x = AN_TAB_X(1), .y = IN_TAB_Y, .strength = 40 } };
    scr->event(&e);
    /* A tab press alone does not repaint; telemetry arriving under the
     * finger does, which is what paints the press.  Forced here. */
    analyser_invalidate();
    scr->render(&cv, 0);
    /* The press is visible, or this case proves nothing. */
    CHECK(memcmp(idle, fb, (size_t)W * H * sizeof(gfx_color_t)) != 0);

    scr->cancel();
    scr->render(&cv, 0);
    CHECK_EQ(memcmp(idle, fb, (size_t)W * H * sizeof(gfx_color_t)), 0);
    free(idle);
}

/* Both panes draw, and they draw different things. */
TEST_CASE(both_panes_render_and_differ)
{
    fresh();
    push(false, false);
    scr->render(&cv, 0);
    gfx_color_t *chan = malloc((size_t)W * H * sizeof(gfx_color_t));
    REQUIRE_ALLOC(chan);
    memcpy(chan, fb, (size_t)W * H * sizeof(gfx_color_t));

    const touch_event_t down = { .type = TOUCH_EVENT_DOWN,
        .point = { .id = 1, .x = AN_TAB_X(1), .y = IN_TAB_Y, .strength = 40 } };
    const touch_event_t up = { .type = TOUCH_EVENT_UP,
        .point = { .id = 1, .x = AN_TAB_X(1), .y = IN_TAB_Y, .strength = 40 } };
    scr->event(&down);
    scr->event(&up);
    scr->render(&cv, 0);

    int differ = 0;
    for (int i = 0; i < W * H; ++i) {
        if (fb[i] != chan[i]) { ++differ; }
    }
    if (differ < 3000) {
        T_FAIL("the two panes differ by only %d pixels", differ);
    }
    free(chan);
}

/*
 * Pins: the history trace changes when one channel steps.  A run of flat
 * frames, then frames with channel 5 stepped, and the rendered trace differs.
 */
TEST_CASE(a_moved_channel_changes_the_trace)
{
    fresh();
    uint32_t t = 10;
    for (int i = 0; i < 40; ++i) {
        push_at(t, 1024, -1, 0, false, false);
        t += 20;
    }
    scr->render(&cv, 0);
    gfx_color_t *flat = malloc((size_t)W * H * sizeof(gfx_color_t));
    REQUIRE_ALLOC(flat);
    memcpy(flat, fb, (size_t)W * H * sizeof(gfx_color_t));

    for (int i = 0; i < 40; ++i) {
        push_at(t, 1024, 5, 1800, false, false);   /* channel 5 steps up */
        t += 20;
    }
    scr->render(&cv, 0);

    int differ = 0;
    for (int i = 0; i < W * H; ++i) {
        if (fb[i] != flat[i]) { ++differ; }
    }
    free(flat);
    if (differ < 200) {
        T_FAIL("a stepped channel moved only %d pixels of trace", differ);
    }
}

/* A live frame after silence returns the state to live: the state is
 * current, not sticky. */
TEST_CASE(a_frame_after_silence_is_live_again)
{
    fresh();
    push(false, false);
    scr->render(&cv, 0);
    const int live = count_of(ui_theme_color(UI_C_OK));
    CHECK(live > 0);

    analyser_screen_silent(2000);
    scr->render(&cv, 0);
    CHECK_EQ(count_of(ui_theme_color(UI_C_OK)), 0);

    push_at(3000, 1024, -1, 0, false, false);
    scr->render(&cv, 0);
    CHECK(count_of(ui_theme_color(UI_C_OK)) > 0);
}

/* A sum of the frame buffer: two renders with the same sum are taken as
 * the same picture. */
static uint32_t picture(void)
{
    uint32_t sum = 2166136261u;
    for (int i = 0; i < W * H; ++i) {
        sum = (sum ^ fb[i]) * 16777619u;
    }
    return sum;
}

/* Frames @p every ms apart, the first one that long after @p t0, for
 * @p ms; the picture then. */
static uint32_t stream(uint32_t t0, uint32_t every, uint32_t ms)
{
    fresh();
    for (uint32_t t = every; t <= ms; t += every) {
        push_at(t0 + t, 1024, -1, 0, false, false);
    }
    scr->render(&cv, 0);
    return picture();
}

/*
 * RATE is the frames of a whole second.  A stream of 100 frames a second
 * shows the same picture 1250ms and 2500ms after its start whether it
 * began at tick 0 or 500ms or 1500ms before the 2^32ms wrap, and a
 * stream of 50 frames a second shows another: the trace is as long as the
 * screen keeps it in all of them, so the pictures differ in the rate alone.
 */
static uint32_t g_rate_100[2];

static void a_stream_shows_its_rate(uint32_t t0)
{
    static const uint32_t k_at[2] = { 1250u, 2500u };
    for (unsigned i = 0; i < 2u; ++i) {
        const uint32_t at_100 = stream(t0, 10u, k_at[i]);
        const uint32_t at_50  = stream(t0, 20u, 2u * k_at[i]);
        CHECK(at_100 != at_50);
        if (t0 == 0u) {
            g_rate_100[i] = at_100;
        } else {
            CHECK_EQ(at_100, g_rate_100[i]);
        }
    }
}

TEST_CASE(the_rate_is_counted_per_second_across_the_tick_wrap)
{
    at_tick_0_and_before_the_wrap(a_stream_shows_its_rate, 500u);
    at_tick_0_and_before_the_wrap(a_stream_shows_its_rate, 1500u);
}

/*
 * RATE is the frames of a window divided by the window's length.  The window
 * starts at the first frame, so no rate shows for the first second, and a
 * count from before a silence closes no window after it.
 */
TEST_CASE(the_rate_divides_by_its_window_and_starts_again_after_a_silence)
{
    unsigned hz = 99u;
    uint32_t t = 60000u;

    fresh();
    CHECK(!analyser_screen_rate(&hz));
    CHECK_EQ(hz, 0u);
    /* The first frame, and half a second of a 100Hz stream: no window yet. */
    for (int i = 0; i < 50; ++i, t += 10u) {
        push_at(t, 1024, -1, 0, false, false);
        CHECK(!analyser_screen_rate(NULL));
    }
    for (int i = 0; i < 200; ++i, t += 10u) {
        push_at(t, 1024, -1, 0, false, false);
    }
    CHECK(analyser_screen_rate(&hz));
    CHECK_EQ(hz, 100u);
    /* 30 frames into the next window, then silence. */
    analyser_screen_silent(t);
    CHECK(!analyser_screen_rate(&hz));
    CHECK_EQ(hz, 0u);
    t += 5000u;
    push_at(t, 1024, -1, 0, false, false);
    CHECK(!analyser_screen_rate(NULL));
    /* Frames 700ms apart are 1.43 a second: 1Hz, not the 3 frames counted. */
    t += 700u;
    push_at(t, 1024, -1, 0, false, false);
    CHECK(!analyser_screen_rate(NULL));
    t += 700u;
    push_at(t, 1024, -1, 0, false, false);
    CHECK(analyser_screen_rate(&hz));
    CHECK_EQ(hz, 1u);
}

/* The trace's column @p back samples before the newest, in lane @p ch, 10px
 * above the neutral line. */
static gfx_color_t trace_px(int ch, int back, int dy)
{
    const int x = AN_COL_X(ch / 8) + 48 + 200 - 1 - back;
    const int y = AN_LANE_TOP + (ch % 8) * AN_LANE_H + AN_LANE_H / 2 + dy;

    return fb[y * W + x];
}

/*
 * A dropout leaves a mark: one column over the trough's height in all
 * sixteen lanes, at the sample where the receiver fell silent.  A second
 * call in the same silence adds none.
 */
TEST_CASE(a_dropout_marks_every_lane_at_the_same_sample)
{
    const gfx_color_t mark = ui_theme_color(UI_C_TEXT_DIM);
    uint32_t t = 10u;

    fresh();
    for (int i = 0; i < 20; ++i, t += 14u) {
        push_at(t, 1024, -1, 0, false, false);
    }
    scr->render(&cv, 0);
    for (int ch = 0; ch < 16; ++ch) {
        for (int back = 0; back < 8; ++back) {
            CHECK(trace_px(ch, back, -10) != mark);
        }
    }
    analyser_screen_silent(t + 3000u);
    analyser_screen_silent(t + 3100u);
    t += 4000u;
    for (int i = 0; i < 3; ++i, t += 14u) {
        push_at(t, 1024, -1, 0, false, false);
    }
    scr->render(&cv, 0);
    for (int ch = 0; ch < 16; ++ch) {
        CHECK_EQ(trace_px(ch, 3, -10), mark);
        CHECK_EQ(trace_px(ch, 3, 10), mark);
        CHECK(trace_px(ch, 2, -10) != mark);
        CHECK(trace_px(ch, 4, -10) != mark);
    }
}

/* NO SIGNAL keeps the last values readable and takes them out of the live
 * colour: trace, bar and number are faint. */
TEST_CASE(no_signal_dims_the_last_values)
{
    const gfx_color_t accent = ui_theme_color(UI_C_ACCENT);
    const gfx_color_t faint = ui_theme_color(UI_C_TEXT_FAINT);
    uint32_t t = 10u;

    fresh();
    for (int i = 0; i < 20; ++i, t += 14u) {
        push_at(t, 1024, 3, 1800, false, false);
    }
    scr->render(&cv, 0);
    CHECK_EQ(trace_px(0, 0, 0), accent);
    const int text = count_of(ui_theme_color(UI_C_TEXT));
    const int was_faint = count_of(faint);

    analyser_screen_silent(t + 3000u);
    scr->render(&cv, 0);
    /* The newest sample is the mark; the one before it is the trace. */
    CHECK_EQ(trace_px(0, 1, 0), faint);
    for (int ch = 0; ch < 16; ++ch) {
        for (int back = 1; back < 20; ++back) {
            CHECK(trace_px(ch, back, 0) != accent);
        }
    }
    CHECK(count_of(ui_theme_color(UI_C_TEXT)) < text);
    CHECK(count_of(faint) > was_faint);
}

/** @brief A feed of a listening S.BUS line with a frame, and these counters. */
static rx_link_feed_t line_feed(uint32_t parity, uint32_t framing,
                                uint32_t lost, uint32_t dropped,
                                uint32_t bytes, uint32_t bursts)
{
    rx_link_feed_t f;

    memset(&f, 0, sizeof(f));
    f.status = (uint8_t)RX_LINK_S_RUN;
    f.bus = (uint8_t)RXBUS_SBUS;
    f.parity = parity;
    f.framing = framing;
    f.lost = lost;
    f.dropped = dropped;
    f.bytes = bytes;
    f.bursts = bursts;
    f.now_ms = 1000u;
    return f;
}

/** @brief Selects RAW DATA and draws it. */
static void raw_pane(void)
{
    const touch_event_t down = { .type = TOUCH_EVENT_DOWN,
        .point = { .id = 1, .x = AN_TAB_X(1), .y = IN_TAB_Y, .strength = 40 } };
    const touch_event_t up = { .type = TOUCH_EVENT_UP,
        .point = { .id = 1, .x = AN_TAB_X(1), .y = IN_TAB_Y, .strength = 40 } };

    scr->event(&down);
    scr->event(&up);
    scr->render(&cv, 0);
}

/** @brief Pixels of the left card that differ from @p ref. */
static int left_card_diff(const gfx_color_t *ref)
{
    int n = 0;

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < 740; ++x) {
            if (fb[y * W + x] != ref[y * W + x]) {
                ++n;
            }
        }
    }
    return n;
}

/* Pins: the screen keeps each counter the feed carries, apart. */
TEST_CASE(the_feed_gives_each_line_counter_its_own_value)
{
    analyser_line_t l;
    rx_link_feed_t f = line_feed(1u, 2u, 3u, 4u, 100000u, 7u);

    fresh();
    analyser_screen_feed(&f);
    analyser_screen_line(&l);
    CHECK_EQ(l.parity, 1u);
    CHECK_EQ(l.framing, 2u);
    CHECK_EQ(l.lost, 3u);
    CHECK_EQ(l.dropped, 4u);
    CHECK_EQ(l.bytes, 100000u);
    CHECK_EQ(l.bursts, 7u);
    analyser_screen_line(NULL);
}

/* Pins: each of the six counters alone changes what RAW DATA draws, with
 * a frame held and with none. */
TEST_CASE(each_line_counter_alone_changes_the_raw_pane)
{
    for (int have = 0; have < 2; ++have) {
        for (int k = 0; k < 6; ++k) {
            uint32_t v[6] = { 0u, 0u, 0u, 0u, 5u, 1u };
            gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
            rx_link_feed_t f = line_feed(v[0], v[1], v[2], v[3], v[4], v[5]);

            REQUIRE_ALLOC(ref);
            fresh();
            if (have) {
                push(false, false);
            }
            analyser_screen_feed(&f);
            raw_pane();
            memcpy(ref, fb, (size_t)W * H * sizeof(gfx_color_t));
            v[k] += 1u;
            f = line_feed(v[0], v[1], v[2], v[3], v[4], v[5]);
            analyser_screen_feed(&f);
            scr->render(&cv, 0);
            if (left_card_diff(ref) < 8) {
                T_FAIL("counter %d (frame %d) leaves the pane as it was", k,
                       have);
            }
            free(ref);
        }
    }
}

/* Pins: LINE ERR on the state card is the sum of the four parts, whatever
 * their split. */
TEST_CASE(line_err_is_the_sum_of_parity_framing_lost_and_dropped)
{
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
    rx_link_feed_t f = line_feed(1u, 2u, 3u, 4u, 100u, 7u);
    int right = 0;

    REQUIRE_ALLOC(ref);
    fresh();
    push(false, false);
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    memcpy(ref, fb, (size_t)W * H * sizeof(gfx_color_t));
    f = line_feed(10u, 0u, 0u, 0u, 100u, 7u);
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    for (int y = 0; y < H; ++y) {
        for (int x = 756; x < W; ++x) {
            right += fb[y * W + x] != ref[y * W + x];
        }
    }
    CHECK_EQ(right, 0);
    CHECK(left_card_diff(ref) == 0);   /* RAW DATA is not shown here */
    f = line_feed(10u, 0u, 0u, 1u, 100u, 7u);
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    for (int y = 0; y < H; ++y) {
        for (int x = 756; x < W; ++x) {
            right += fb[y * W + x] != ref[y * W + x];
        }
    }
    CHECK(right > 0);
    free(ref);
}

/** @brief Whether two rectangles share a pixel; an empty one shares none. */
static bool rects_meet(gfx_rect_t a, gfx_rect_t b)
{
    return a.w > 0 && a.h > 0 && b.w > 0 && b.h > 0
           && a.x < b.x + b.w && b.x < a.x + a.w
           && a.y < b.y + b.h && b.y < a.y + a.h;
}

/** @brief Whether @p r lies inside @p in; an empty one always does. */
static bool rect_inside(gfx_rect_t r, gfx_rect_t in)
{
    return r.w <= 0 || r.h <= 0
           || (r.x >= in.x && r.y >= in.y && r.x + r.w <= in.x + in.w
               && r.y + r.h <= in.y + in.h);
}

/* Pins: for every bus, frame length from 0 to 80 bytes, count of mapped
 * outputs from 0 to 16, with and without a frame, in both languages, the
 * blocks RAW DATA draws are inside the card and share no pixel. */
TEST_CASE(the_blocks_of_raw_data_never_overlap_and_stay_in_the_card)
{
    static const ui_lang_t langs[] = { UI_LANG_EN, UI_LANG_DE };
    int bad = 0;

    for (unsigned lg = 0; lg < 2u; ++lg) {
        ui_text_set_language(langs[lg]);
        for (unsigned bus = 0; bus < (unsigned)RXBUS_COUNT; ++bus) {
            for (unsigned have = 0; have < 2u; ++have) {
                for (unsigned len = 0; len <= 80u; ++len) {
                    for (unsigned n = 0; n <= 16u; ++n) {
                        analyser_raw_layout_t l;
                        const gfx_rect_t *r[8];
                        unsigned k = 0;

                        analyser_screen_raw_layout((rxbus_id_t)bus, len,
                                                   have != 0u, n, &l);
                        r[k++] = &l.label;
                        r[k++] = &l.grid;
                        r[k++] = &l.list;
                        r[k++] = &l.lines[0];
                        r[k++] = &l.lines[1];
                        r[k++] = &l.lines[2];
                        r[k++] = &l.lines[3];
                        r[k++] = &l.box;
                        for (unsigned a = 0; a < k; ++a) {
                            bad += !rect_inside(*r[a], l.card)
                                   && r[a] != &l.box;
                            for (unsigned b = a + 1u; b < k; ++b) {
                                bad += rects_meet(*r[a], *r[b]);
                            }
                        }
                        /* The box clears the card's foot, inside it. */
                        bad += l.box.y + l.box.h > l.card.y + l.card.h;
                    }
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK_EQ(bad, 0);
}

/* Pins: the row pitch of the byte grid and the lines' places. */
TEST_CASE(the_byte_grid_closes_up_past_eight_rows)
{
    analyser_raw_layout_t l;

    analyser_screen_raw_layout(RXBUS_SBUS, 25u, true, 0u, &l);
    CHECK_EQ(l.grid.y, 112);
    CHECK_EQ(l.grid.h, 3 * 24 + 16);
    CHECK_EQ(l.lines[0].y, 300);
    CHECK_EQ(l.lines[3].y, 360);
    analyser_screen_raw_layout(RXBUS_SUMD, 64u, true, 0u, &l);
    CHECK_EQ(l.grid.h, 7 * 24 + 16);
    analyser_screen_raw_layout(RXBUS_SUMD, 65u, true, 0u, &l);
    CHECK_EQ(l.grid.h, 8 * 18 + 16);
    analyser_screen_raw_layout(RXBUS_SUMD, 500u, true, 0u, &l);
    CHECK_EQ(l.grid.h, 8 * 18 + 16);
    analyser_screen_raw_layout(RXBUS_SBUS, 25u, false, 3u, NULL);
    /* No frame: no byte count and no decoder line. */
    analyser_screen_raw_layout(RXBUS_SBUS, 25u, false, 3u, &l);
    CHECK_EQ(l.lines[0].w, 0);
    CHECK_EQ(l.lines[1].w, 0);
    CHECK(l.lines[2].w > 0);
    CHECK_EQ(l.list.h, 28 + 2 * 24 + 16);
}

/* Pins: with no frame decoded and 16 outputs mapped, the counters and the
 * list both show: a change of LOST changes the card below the list and the
 * list stays as it was. */
TEST_CASE(counters_and_the_output_list_both_show_with_no_frame)
{
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
    rx_link_feed_t f = line_feed(0u, 0u, 0u, 0u, 14400u, 200u);
    analyser_raw_layout_t l;
    int in_counts = 0;
    int in_list = 0;

    REQUIRE_ALLOC(ref);
    prog5v_box_publish((uint8_t)PROG_SUPPLY_OFF, 21u,
                       (uint8_t)PROG5V_HELD_NONE);
    fresh();
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), (float)(k + 1u));
    }
    analyser_screen_feed(&f);
    raw_pane();
    memcpy(ref, fb, (size_t)W * H * sizeof(gfx_color_t));
    f.lost = 12345u;
    f.dropped = 54321u;
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    analyser_screen_raw_layout(RXBUS_SBUS, 0u, false, 16u, &l);
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < 740; ++x) {
            const bool d = fb[y * W + x] != ref[y * W + x];
            const gfx_rect_t c = l.lines[2];

            if (d && x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) {
                ++in_counts;
            } else if (d && y < l.list.y + l.list.h && x >= l.list.x) {
                ++in_list;
            }
        }
    }
    CHECK(in_counts >= 8);
    CHECK_EQ(in_list, 0);
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    prog5v_box_reset();
    free(ref);
}

/* Pins: with the box shown and the longest frame held, the counters are
 * drawn and stay on the card: a change of PARITY changes the card above the
 * box's top. */
TEST_CASE(a_72_byte_frame_leaves_the_counters_visible_over_the_box)
{
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
    rx_link_feed_t f = line_feed(0u, 0u, 0u, 0u, 14400u, 200u);
    analyser_raw_layout_t l;
    int above = 0;

    REQUIRE_ALLOC(ref);
    prog5v_box_publish((uint8_t)PROG_SUPPLY_OFF, 21u,
                       (uint8_t)PROG5V_HELD_NONE);
    f.bus = (uint8_t)RXBUS_SUMD;
    f.have = true;
    f.gen = 1u;
    f.raw_len = RXBUS_RAW_MAX;
    memset(f.raw, 0x55, sizeof(f.raw));
    f.frame.n = 16u;
    fresh();
    analyser_screen_feed(&f);
    raw_pane();
    memcpy(ref, fb, (size_t)W * H * sizeof(gfx_color_t));
    f.gen = 2u;
    f.parity = 77u;
    f.lost = 5u;
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    analyser_screen_raw_layout(RXBUS_SUMD, RXBUS_RAW_MAX, true, 0u, &l);
    for (int y = 0; y < l.box.y; ++y) {
        for (int x = 0; x < 740; ++x) {
            above += fb[y * W + x] != ref[y * W + x];
        }
    }
    CHECK(above >= 8);
    prog5v_box_reset();
    free(ref);
}

/* Pins: a line that does not listen shows `---`, not 0. */
TEST_CASE(a_line_that_does_not_listen_shows_no_counts)
{
    gfx_color_t *zero = malloc((size_t)W * H * sizeof(gfx_color_t));
    rx_link_feed_t f = line_feed(0u, 0u, 0u, 0u, 0u, 0u);

    REQUIRE_ALLOC(zero);
    fresh();
    push(false, false);
    analyser_screen_feed(&f);
    raw_pane();
    memcpy(zero, fb, (size_t)W * H * sizeof(gfx_color_t));
    f.status = (uint8_t)RX_LINK_S_STOPPED;
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    CHECK(left_card_diff(zero) >= 8);
    free(zero);
}

/* UNSAFE has two causes and two ways out: no heartbeat, in the band's
 * faults, and a failsafe latched before. */
TEST_CASE(an_unsafe_refusal_says_which_of_its_two_causes_it_is)
{
    gfx_color_t *latched = malloc((size_t)W * H * sizeof(gfx_color_t));
    rx_link_feed_t f = line_feed(0u, 0u, 0u, 0u, 0u, 0u);

    REQUIRE_ALLOC(latched);
    fresh();
    push(false, false);
    f.status = (uint8_t)RX_LINK_S_REFUSED;
    f.refusal = (uint8_t)LINK_RX_REF_UNSAFE;
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    memcpy(latched, fb, (size_t)W * H * sizeof(gfx_color_t));
    scr->render(&cv, 0);
    CHECK(memcmp(latched, fb, (size_t)W * H * sizeof(gfx_color_t)) == 0);
    ui_bench_status_t b = *ui_router_status();
    const uint16_t was = b.faults;
    b.faults = (uint16_t)(LINK_FAULT_HEARTBEAT | LINK_FAULT_LINK_SILENT);
    ui_router_set_status(&b);
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    CHECK(memcmp(latched, fb, (size_t)W * H * sizeof(gfx_color_t)) != 0);
    b.faults = was;
    ui_router_set_status(&b);
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    CHECK(memcmp(latched, fb, (size_t)W * H * sizeof(gfx_color_t)) == 0);
    free(latched);
}

/** @brief A tap at a point of the body: down and up. */
static void tap_body(int x, int y)
{
    const touch_event_t down = { .type = TOUCH_EVENT_DOWN,
        .point = { .id = 1, .x = (int16_t)x, .y = (int16_t)y, .strength = 40 } };
    const touch_event_t up = { .type = TOUCH_EVENT_UP,
        .point = { .id = 1, .x = (int16_t)x, .y = (int16_t)y, .strength = 40 } };

    scr->event(&down);
    scr->event(&up);
}

#define BUS_FACE_X 390                 /**< The bus face's middle, px. */
#define BUS_FACE_Y 32                  /**< Its middle row, px. */
#define SCALE_X 540                    /**< The scale column's middle, px. */
/** @brief Row @p k of the scale column: its middle, px. */
#define SCALE_ROW_Y(k) (64 + (k) * 48 + 24)

/** @brief The pixels of the lane value cell of channel 0 that are @p c. */
static int lane0_value_ink(gfx_color_t c, int y0, int y1)
{
    int n = 0;

    for (int y = y0; y < y1; ++y) {
        for (int x = 334; x < 368; ++x) {
            n += fb[y * W + x] == c;
        }
    }
    return n;
}

/* Pins: while the bus is S.BUS the bus list ends with the three scales, and
 * a tap on one sets the setting and closes the list. */
TEST_CASE(the_sbus_bus_list_ends_with_the_scale_rows_and_a_tap_sets_one)
{
    fresh();
    settings_set(SET_RX_BUS, 1.0f);
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
    push(false, false);
    scr->render(&cv, 0);
    tap_body(BUS_FACE_X, BUS_FACE_Y);
    scr->render(&cv, 0);
    tap_body(SCALE_X, SCALE_ROW_Y(2));
    CHECK_EQ(settings_get_int(SET_SBUS_IN_SCALE), 2);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 1);
    scr->render(&cv, 0);
    /* The list is closed: the same tap lands on a lane, not a row. */
    tap_body(SCALE_X, SCALE_ROW_Y(0));
    CHECK_EQ(settings_get_int(SET_SBUS_IN_SCALE), 2);
    /* Open again, the first scale row. */
    tap_body(BUS_FACE_X, BUS_FACE_Y);
    scr->render(&cv, 0);
    tap_body(SCALE_X, SCALE_ROW_Y(0));
    CHECK_EQ(settings_get_int(SET_SBUS_IN_SCALE), 0);
    tap_body(BUS_FACE_X, BUS_FACE_Y);
    scr->render(&cv, 0);
    tap_body(SCALE_X, SCALE_ROW_Y(1));
    CHECK_EQ(settings_get_int(SET_SBUS_IN_SCALE), 1);
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
}

/** @brief Whether one of the screen's lists is open. */
static bool list_shows(void)
{
    analyser_help_view_t v;
    analyser_help_view(&v);
    return v.list;
}

/** @brief Whether the text @p t stands in the port list's row @p row. */
static bool row_says(int row, const char *t)
{
    static gfx_color_t want[W * 24];
    gfx_canvas_t m;
    analyser_help_view_t v;
    analyser_help_view(&v);
    const gfx_rect_t r = { v.port.x, (int16_t)(64 + row * 48), v.port.w, 48 };
    const gfx_font_t *f = ui_choice_text_font(48, r.w - 8 - 24, t);
    const int w = gfx_text_width(f, t, 1), h = gfx_text_height(f, 1);
    gfx_canvas_init(&m, want, w, h, w);
    memset(want, 0, sizeof(want));
    gfx_text(&m, 0, 0, t, f, 0xFFFFu, 1);
    for (int y = r.y; y + h <= r.y + r.h; ++y) {
        for (int x = r.x; x + w <= r.x + r.w; ++x) {
            bool same = true, any = false;
            gfx_color_t on = 0u;
            for (int i = 0; same && i < w * h; ++i) {
                const gfx_color_t p = fb[(y + i / w) * W + x + i % w];
                if (want[i] == 0xFFFFu) {
                    same = !any || p == on;
                    on = p;
                    any = true;
                }
            }
            for (int i = 0; same && i < w * h; ++i) {
                same = want[i] != 0u
                       || fb[(y + i / w) * W + x + i % w] != on;
            }
            if (same && any) {
                return true;
            }
        }
    }
    return false;
}

/* Row n of the port list is J1-n, in its words and in what it chooses. */
TEST_CASE(a_row_of_the_port_list_is_its_plug)
{
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        fresh();
        pick_carrier(rev);
        push(false, false);
        scr->tick(0.016f);
        for (int row = 0; row < 4; ++row) {
            char name[24];
            tap_body(600, 30);
            scr->render(&cv, 0);
            (void)snprintf(name, sizeof(name), "J1-%d PROG PORT", row + 1);
            for (int at = 0; at < 4; ++at) {
                CHECK_EQ(row_says(at, name), at == row);
            }
            tap_body(600, 64 + row * 48 + 24);
            const unsigned port = (unsigned)settings_get_int(SET_RX_PORT) + 1u;
            CHECK_EQ(pick_gpio(port), k_pick_j1[rev - 1u][row]);
        }
    }
    settings_set(SET_RX_PORT, 0.0f);
    settings_cancel_save();
    pick_done();
}

/* The names move under the open port list: it closes, and the finger on it
 * chooses nothing.  The bus list stays. */
TEST_CASE(the_port_list_closes_when_a_name_moves)
{
    fresh();
    settings_set(SET_RX_PORT, 2.0f);
    settings_set(SET_SBUS_IN_SCALE, 2.0f);
    pick_carrier(OUTBIND_RBMOD_V2);
    push(false, false);
    scr->tick(0.016f);
    tap_body(600, 30);
    CHECK(list_shows());
    scr->tick(0.016f);
    CHECK(list_shows());
    /* Where the bus list has its first scale. */
    touch_event_t e = { TOUCH_EVENT_DOWN,
                        { 1u, SCALE_X, SCALE_ROW_Y(0), 40 }, 0u };
    scr->event(&e);
    rbmod_untold(BOARD_REV_NONE);
    scr->tick(0.016f);
    CHECK(!list_shows());
    e.type = TOUCH_EVENT_MOVE;
    scr->event(&e);
    e.type = TOUCH_EVENT_UP;
    scr->event(&e);
    CHECK_EQ(settings_get_int(SET_RX_PORT), 2);
    CHECK_EQ(settings_get_int(SET_SBUS_IN_SCALE), 2);
    tap_body(BUS_FACE_X, BUS_FACE_Y);
    CHECK(list_shows());
    rbmod_told();
    scr->tick(0.016f);
    CHECK(list_shows());
    settings_set(SET_RX_PORT, 0.0f);
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
    settings_cancel_save();
    pick_done();
}

/* Pins: each setting a tap on RECEIVER writes asks for a save, so a restart
 * keeps it: the port list, a bus row, AUTO and the three scale rows.  A tap
 * that writes nothing (outside a list) asks for nothing. */
TEST_CASE(every_pick_on_receiver_asks_for_a_save)
{
    fresh();
    settings_set(SET_RX_BUS, 1.0f);
    settings_set(SET_RX_PORT, 0.0f);
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
    push(false, false);
    scr->render(&cv, 0);

    /* The scale rows, one at a time. */
    for (int k = 0; k < 3; ++k) {
        settings_cancel_save();
        tap_body(BUS_FACE_X, BUS_FACE_Y);
        scr->render(&cv, 0);
        CHECK(!settings_save_asked());           /* opening a list writes nothing */
        tap_body(SCALE_X, SCALE_ROW_Y(k));
        CHECK_EQ(settings_get_int(SET_SBUS_IN_SCALE), k);
        CHECK(settings_save_asked());
    }
    /* A bus row: SUMD is the third row (AUTO, S.BUS, SUMD). */
    settings_cancel_save();
    tap_body(BUS_FACE_X, BUS_FACE_Y);
    scr->render(&cv, 0);
    tap_body(BUS_FACE_X, 64 + 2 * 48 + 24);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 3);
    CHECK(settings_save_asked());
    /* AUTO. */
    settings_cancel_save();
    tap_body(BUS_FACE_X, BUS_FACE_Y);
    scr->render(&cv, 0);
    tap_body(BUS_FACE_X, 64 + 24);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 0);
    CHECK(settings_save_asked());
    /* The port list: its fourth row. */
    settings_cancel_save();
    tap_body(600, 30);
    scr->render(&cv, 0);
    CHECK(!settings_save_asked());
    tap_body(600, 64 + 3 * 48 + 24);
    CHECK_EQ(settings_get_int(SET_RX_PORT), 3);
    CHECK(settings_save_asked());
    settings_cancel_save();
    settings_set(SET_RX_BUS, 1.0f);
    settings_set(SET_RX_PORT, 0.0f);
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
    settings_cancel_save();
}

/* Pins: a bus row still chooses the bus, and a bus other than S.BUS has no
 * scale rows: the row where the first would be is past the list. */
TEST_CASE(a_bus_with_no_scale_has_a_shorter_list)
{
    fresh();
    settings_set(SET_RX_BUS, 3.0f);        /* SUMD */
    rx_link_feed_t f = line_feed(0u, 0u, 0u, 0u, 0u, 0u);
    f.bus = (uint8_t)RXBUS_SUMD;
    f.have = false;
    analyser_screen_feed(&f);
    scr->render(&cv, 0);
    tap_body(BUS_FACE_X, BUS_FACE_Y);
    scr->render(&cv, 0);
    tap_body(SCALE_X, SCALE_ROW_Y(0));               /* right of the list */
    CHECK_EQ(settings_get_int(SET_SBUS_IN_SCALE), 0);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 3);
    settings_set(SET_RX_BUS, 1.0f);
}

/* Pins: the scale changes the pulse a lane shows, and the count under it is
 * the receiver's own. */
TEST_CASE(a_lane_shows_the_pulse_in_the_scale_and_the_count_under_it)
{
    const gfx_color_t dim = ui_theme_color(UI_C_TEXT_DIM);
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));

    REQUIRE_ALLOC(ref);
    fresh();
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
    push_at(10, 205, -1, 0, false, false);
    scr->render(&cv, 0);
    memcpy(ref, fb, (size_t)W * H * sizeof(gfx_color_t));
    /* The count in the 8 x 16 face under the pulse: dim ink there. */
    CHECK(lane0_value_ink(dim, 92, 108) > 10);
    settings_set(SET_SBUS_IN_SCALE, 1.0f);
    push_at(30, 205, -1, 0, false, false);
    scr->render(&cv, 0);
    /* 205 is 988us in FUTABA and 1008us in FRSKY. */
    CHECK(left_card_diff(ref) > 20);
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
    free(ref);
}

/* Pins: the BUS row of the state card names the scale of S.BUS. */
TEST_CASE(the_bus_row_names_the_scale_for_sbus)
{
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
    int right = 0;

    REQUIRE_ALLOC(ref);
    fresh();
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
    push(false, false);
    scr->render(&cv, 0);
    memcpy(ref, fb, (size_t)W * H * sizeof(gfx_color_t));
    settings_set(SET_SBUS_IN_SCALE, 2.0f);
    push(false, false);
    scr->render(&cv, 0);
    for (int y = 170; y < 200; ++y) {
        for (int x = 756; x < W; ++x) {
            right += fb[y * W + x] != ref[y * W + x];
        }
    }
    CHECK(right > 20);
    settings_set(SET_SBUS_IN_SCALE, 0.0f);
    free(ref);
}

/* The port face names a module's port with its pin, and a pin read while
 * RECEIVER shows is drawn on the next frame. */
TEST_CASE(a_pin_read_while_receiver_shows_is_in_the_port_face)
{
    static gfx_color_t was[W * H];
    port_view_t v;
    fresh();
    ui_board_set((uint16_t)OUTBIND_BOARD_PICO_HEADER);
    port_view_unknown(&v);
    port_view_set(&v);
    scr->tick(0.025f);
    scr->render(&cv, 0);
    memcpy(was, fb, sizeof(was));
    scr->tick(0.025f);
    scr->render(&cv, 0);
    CHECK_EQ(memcmp(was, fb, sizeof(was)), 0);
    v.count = 4u;
    v.pin[0] = 13u;
    port_view_set(&v);
    scr->tick(0.025f);
    scr->render(&cv, 0);
    int moved = 0;
    for (int i = 0; i < W * H; ++i) {
        moved += (was[i] != fb[i]) ? 1 : 0;
    }
    CHECK(moved > 0);
    /* And the version of the carrier, read while RECEIVER shows. */
    ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
    rbmod_untold(BOARD_REV_NONE);
    scr->tick(0.025f);
    scr->render(&cv, 0);
    memcpy(was, fb, sizeof(was));
    rbmod_told();
    scr->tick(0.025f);
    scr->render(&cv, 0);
    CHECK(memcmp(was, fb, sizeof(was)) != 0);
    port_view_unknown(&v);
    port_view_set(&v);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

/* The port, the bus and the scale set from elsewhere show in both buffers,
 * with one repaint each. */
TEST_CASE(a_port_or_bus_set_from_elsewhere_shows)
{
    const size_t n = (size_t)UI_PANEL_W * UI_PANEL_H * sizeof(gfx_color_t);
    gfx_color_t *px = calloc(3u, n);
    REQUIRE_ALLOC(px);
    gfx_color_t *b[3];
    gfx_canvas_t c[3];
    for (int i = 0; i < 3; ++i) {
        b[i] = px + (size_t)i * UI_PANEL_W * UI_PANEL_H;
        gfx_canvas_init(&c[i], b[i], UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    }
    static const setting_id_t k_ids[] = { SET_RX_PORT, SET_RX_BUS,
                                          SET_SBUS_IN_SCALE };
    for (size_t k = 0; k < sizeof(k_ids) / sizeof(k_ids[0]); ++k) {
        settings_init();
        settings_set(SET_RX_BUS, 1.0f);
        fresh();
        for (int i = 0; i < 4; ++i) {
            scr->tick(0.02f);
            scr->render(&c[i & 1], i & 1);
        }
        settings_set(k_ids[k], settings_get(k_ids[k]) + 1.0f);
        for (int i = 0; i < 2; ++i) {
            scr->tick(0.02f);
            scr->render(&c[i], i);
        }
        analyser_invalidate();
        scr->render(&c[2], 0);
        CHECK_EQ(memcmp(b[0], b[2], n), 0);
        CHECK_EQ(memcmp(b[1], b[2], n), 0);
    }
    settings_init();
    fresh();
    free(px);
}

int main(void)
{
    RUN(a_failsafe_frame_is_not_drawn_like_a_live_one);
    RUN(silence_is_its_own_state);
    RUN(frame_lost_warns_without_claiming_failsafe);
    RUN(both_panes_render_and_differ);
    RUN(a_moved_channel_changes_the_trace);
    RUN(a_frame_after_silence_is_live_again);
    RUN(a_cancelled_tab_press_does_not_switch_the_pane);
    RUN(a_cancelled_tab_press_already_drawn_is_redrawn_released);
    RUN(the_rate_is_counted_per_second_across_the_tick_wrap);
    RUN(the_rate_divides_by_its_window_and_starts_again_after_a_silence);
    RUN(a_dropout_marks_every_lane_at_the_same_sample);
    RUN(no_signal_dims_the_last_values);
    RUN(the_feed_gives_each_line_counter_its_own_value);
    RUN(each_line_counter_alone_changes_the_raw_pane);
    RUN(line_err_is_the_sum_of_parity_framing_lost_and_dropped);
    RUN(the_blocks_of_raw_data_never_overlap_and_stay_in_the_card);
    RUN(the_byte_grid_closes_up_past_eight_rows);
    RUN(counters_and_the_output_list_both_show_with_no_frame);
    RUN(a_72_byte_frame_leaves_the_counters_visible_over_the_box);
    RUN(a_line_that_does_not_listen_shows_no_counts);
    RUN(an_unsafe_refusal_says_which_of_its_two_causes_it_is);
    RUN(the_sbus_bus_list_ends_with_the_scale_rows_and_a_tap_sets_one);
    RUN(a_row_of_the_port_list_is_its_plug);
    RUN(the_port_list_closes_when_a_name_moves);
    RUN(every_pick_on_receiver_asks_for_a_save);
    RUN(a_bus_with_no_scale_has_a_shorter_list);
    RUN(a_lane_shows_the_pulse_in_the_scale_and_the_count_under_it);
    RUN(the_bus_row_names_the_scale_for_sbus);
    RUN(a_pin_read_while_receiver_shows_is_in_the_port_face);
    RUN(a_port_or_bus_set_from_elsewhere_shows);
    return test_summary("analyser");
}
