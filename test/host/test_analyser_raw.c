/**
 * @file
 * @brief RAW DATA of the RECEIVER screen on the PPM bus (analyser_raw.c): the
 *         widths of the newest frame in place of the bytes.
 *
 * Cases:
 * - only_ppm_has_a_raw_view_of_widths
 * - the_blocks_of_the_ppm_view_never_overlap_for_4_to_16_channels
 * - the_ppm_view_takes_the_rows_its_slots_need
 * - a_ppm_frame_of_under_5_bytes_is_drawn_as_none
 * - a_slot_width_changes_the_pixels_of_its_own_entry_only
 * - the_sync_mark_and_polarity_have_their_own_rows
 * - the_frame_line_follows_the_channel_count_and_the_sum
 * - the_decoders_last_counter_is_named_bad_slot_on_ppm
 * - the_two_languages_draw_the_ppm_view_differently
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "analyser_raw_int.h"
#include "instruments_spots.h"
#include "rx_link.h"
#include "settings.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/receiver/analyser_screen_test.h"

#define W UI_PANEL_W
#define H UI_PANEL_H

static gfx_color_t *fb;
static gfx_canvas_t cv;
static const ui_screen_t *scr;

/** @brief A cleared canvas and a screen in its first state. */
static void fresh(void)
{
    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    scr = analyser_screen();
    scr->reset();
}

/** @brief Writes a 16-bit value, low byte first. */
static void put16(uint8_t *at, unsigned v)
{
    at[0] = (uint8_t)(v & 0xFFu);
    at[1] = (uint8_t)(v >> 8);
}

/**
 * @brief A feed of a PPM line with a frame of @p n slots of 1000us + 10us
 *        * the channel, a sync slot of 9000us, a mark of 300us and a
 *        polarity.
 * @param n   The slots, 0 to 16.
 * @param neg 1 when the mark is the low level.
 * @return The feed.
 */
static rx_link_feed_t ppm_feed(unsigned n, unsigned neg)
{
    rx_link_feed_t f;

    memset(&f, 0, sizeof(f));
    f.status = (uint8_t)RX_LINK_S_RUN;
    f.ppm = true;
    f.bus = (uint8_t)RXBUS_PPM;
    f.have = true;
    f.gen = 1u;
    f.now_ms = 1000u;
    f.frame.n = (uint8_t)n;
    for (unsigned i = 0; i < n; ++i) {
        put16(&f.raw[2u * i], 1000u + 10u * i);
    }
    put16(&f.raw[2u * n], 9000u);
    put16(&f.raw[2u * n + 2u], 300u);
    f.raw[2u * n + 4u] = (uint8_t)neg;
    f.raw_len = (uint8_t)(5u + 2u * n);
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

/** @brief Draws the view of a feed on a fresh screen into @p out. */
static void view_of(const rx_link_feed_t *f, gfx_color_t *out)
{
    fresh();
    analyser_screen_feed(f);
    raw_pane();
    memcpy(out, fb, (size_t)W * H * sizeof(gfx_color_t));
}

/** @brief The pixels of the left card (x under 740) that differ, and how many
 *         of them lie outside @p in. */
static int diff_outside(const gfx_color_t *a, const gfx_color_t *b,
                        gfx_rect_t in, int *total)
{
    int outside = 0;

    *total = 0;
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < 740; ++x) {
            if (a[y * W + x] != b[y * W + x]) {
                ++*total;
                if (x < in.x || x >= in.x + in.w || y < in.y
                    || y >= in.y + in.h) {
                    ++outside;
                }
            }
        }
    }
    return outside;
}

/** @brief The pixels inside @p r that differ. */
static int diff_in(const gfx_color_t *a, const gfx_color_t *b, gfx_rect_t r)
{
    int n = 0;

    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += a[y * W + x] != b[y * W + x];
        }
    }
    return n;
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

/** @brief The rectangle of slot @p i's entry in a view of @p n slots. */
static gfx_rect_t entry_of(unsigned n, unsigned i)
{
    analyser_raw_layout_t l;
    const int rows = RAW_PPM_HEAD_ROWS
                     + (int)(n < RAW_PPM_COL_ROWS ? n : RAW_PPM_COL_ROWS);
    const int pitch = rows <= RAW_ROWS_ROOMY ? RAW_PITCH_Y : RAW_PITCH_TIGHT;

    analyser_screen_raw_layout(RXBUS_PPM, 5u + 2u * n, true, 0u, &l);
    return (gfx_rect_t){
        (int16_t)(l.grid.x + (int)(i / RAW_PPM_COL_ROWS) * RAW_PPM_COL_X),
        (int16_t)(l.grid.y
                  + (RAW_PPM_HEAD_ROWS + (int)(i % RAW_PPM_COL_ROWS)) * pitch),
        96, 16 };
}

/* Pins: the raw view holds widths on PPM and bytes on every other bus. */
TEST_CASE(only_ppm_has_a_raw_view_of_widths)
{
    for (unsigned b = 0; b < (unsigned)RXBUS_COUNT; ++b) {
        CHECK_EQ(rxbus_raw_widths((rxbus_id_t)b), b == (unsigned)RXBUS_PPM);
    }
    CHECK(!rxbus_raw_widths(RXBUS_COUNT));
    CHECK(!rxbus_raw_widths((rxbus_id_t)200));
}

/* Pins: for every channel count from 4 to 16 and the counts the layout can
 * be asked past them, with and without a frame, in both languages and with
 * 0 to 16 outputs mapped, the blocks of RAW DATA on PPM are inside the card
 * and share no pixel; the grid stays left of the list. */
TEST_CASE(the_blocks_of_the_ppm_view_never_overlap_for_4_to_16_channels)
{
    static const ui_lang_t langs[] = { UI_LANG_EN, UI_LANG_DE };
    int bad = 0;

    for (unsigned lg = 0; lg < 2u; ++lg) {
        ui_text_set_language(langs[lg]);
        for (unsigned n = 4; n <= 17u; ++n) {
            for (unsigned have = 0; have < 2u; ++have) {
                for (unsigned out = 0; out <= 16u; ++out) {
                    analyser_raw_layout_t l;
                    const gfx_rect_t *r[7];
                    unsigned k = 0;

                    analyser_screen_raw_layout(RXBUS_PPM, 5u + 2u * n,
                                               have != 0u, out, &l);
                    r[k++] = &l.label;
                    r[k++] = &l.grid;
                    r[k++] = &l.list;
                    r[k++] = &l.lines[0];
                    r[k++] = &l.lines[1];
                    r[k++] = &l.lines[2];
                    r[k++] = &l.lines[3];
                    for (unsigned a = 0; a < k; ++a) {
                        bad += !rect_inside(*r[a], l.card);
                        for (unsigned b = a + 1u; b < k; ++b) {
                            bad += rects_meet(*r[a], *r[b]);
                        }
                        bad += rects_meet(*r[a], l.box);
                    }
                    bad += l.box.y + l.box.h > l.card.y + l.card.h;
                    bad += l.grid.x + l.grid.w > l.list.x && out > 0u;
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK_EQ(bad, 0);
}

/* Pins: 2 header rows and a column of up to 8 slots at the pitch of the
 * byte grid: 4 slots take 6 rows of 24px, 7 to 16 take 9 or 10 rows of
 * 18px; the first column holds slots 1 to 8, the second 9 to 16. */
TEST_CASE(the_ppm_view_takes_the_rows_its_slots_need)
{
    analyser_raw_layout_t l;

    analyser_screen_raw_layout(RXBUS_PPM, 5u + 2u * 4u, true, 0u, &l);
    CHECK_EQ(l.grid.h, 5 * 24 + 16);
    analyser_screen_raw_layout(RXBUS_PPM, 5u + 2u * 6u, true, 0u, &l);
    CHECK_EQ(l.grid.h, 7 * 24 + 16);
    analyser_screen_raw_layout(RXBUS_PPM, 5u + 2u * 7u, true, 0u, &l);
    CHECK_EQ(l.grid.h, 8 * 18 + 16);
    analyser_screen_raw_layout(RXBUS_PPM, 5u + 2u * 8u, true, 0u, &l);
    CHECK_EQ(l.grid.h, 9 * 18 + 16);
    analyser_screen_raw_layout(RXBUS_PPM, 5u + 2u * 16u, true, 0u, &l);
    CHECK_EQ(l.grid.h, 9 * 18 + 16);
    /* More slots than 16 are not drawn: the same rectangle. */
    analyser_screen_raw_layout(RXBUS_PPM, RXBUS_RAW_MAX, true, 0u, &l);
    CHECK_EQ(l.grid.h, 9 * 18 + 16);
    CHECK_EQ(l.grid.w, 8 * RAW_PITCH_X - 16);
    CHECK(l.lines[0].w > 0);
    CHECK(l.lines[1].w > 0);
    CHECK_EQ(entry_of(16u, 8u).x, entry_of(16u, 0u).x + RAW_PPM_COL_X);
    CHECK_EQ(entry_of(16u, 8u).y, entry_of(16u, 0u).y);
    CHECK_EQ(entry_of(16u, 9u).y, entry_of(16u, 0u).y + RAW_PITCH_TIGHT);
}

/* Pins: a frame of under 5 bytes cannot hold the sync, mark and polarity; on
 * PPM it is drawn as no frame, as a bus of bytes draws none for have false. */
TEST_CASE(a_ppm_frame_of_under_5_bytes_is_drawn_as_none)
{
    analyser_raw_layout_t a;
    analyser_raw_layout_t b;
    gfx_color_t *none = malloc((size_t)W * H * sizeof(gfx_color_t));
    gfx_color_t *four = malloc((size_t)W * H * sizeof(gfx_color_t));
    rx_link_feed_t f = ppm_feed(8u, 0u);
    int total;

    REQUIRE_ALLOC(none);
    REQUIRE_ALLOC(four);
    analyser_screen_raw_layout(RXBUS_PPM, 4u, true, 0u, &a);
    analyser_screen_raw_layout(RXBUS_PPM, 4u, false, 0u, &b);
    CHECK_EQ(memcmp(&a, &b, sizeof(a)), 0);
    f.raw_len = 4u;
    view_of(&f, four);
    f.have = false;
    f.gen = 0u;
    view_of(&f, none);
    CHECK_EQ(diff_outside(none, four, (gfx_rect_t){ 0, 0, 0, 0 }, &total), 0);
    CHECK_EQ(total, 0);
    free(none);
    free(four);
}

/* Pins: a change of one slot's width, for every slot of a 16-channel frame,
 * changes pixels, and every one of them lies in that slot's entry or in the
 * frame line under the grid. */
TEST_CASE(a_slot_width_changes_the_pixels_of_its_own_entry_only)
{
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
    gfx_color_t *img = malloc((size_t)W * H * sizeof(gfx_color_t));
    int bad = 0;
    int silent = 0;

    REQUIRE_ALLOC(ref);
    REQUIRE_ALLOC(img);
    for (unsigned n = 4; n <= 16u; n += 4u) {
        rx_link_feed_t f = ppm_feed(n, 0u);
        analyser_raw_layout_t l;

        analyser_screen_raw_layout(RXBUS_PPM, f.raw_len, true, 0u, &l);
        view_of(&f, ref);
        for (unsigned i = 0; i < n; ++i) {
            int total;
            const unsigned was = f.raw[2u * i];

            /* 1005us to 1006us: the last digit only. */
            f.raw[2u * i] = (uint8_t)(was ^ 0x0Fu);
            view_of(&f, img);
            /* The frame line under the grid holds the sum of the slots. */
            bad += diff_outside(ref, img, entry_of(n, i), &total)
                   - diff_in(ref, img, l.lines[0]);
            silent += total == 0;
            f.raw[2u * i] = (uint8_t)was;
        }
    }
    CHECK_EQ(bad, 0);
    CHECK_EQ(silent, 0);
    free(ref);
    free(img);
}

/* Pins: the sync slot's width changes the pixels of the first row, the mark's
 * width and its polarity those of the second, and nothing else of the card
 * but the frame line under the grid, which holds the sync slot's length. */
TEST_CASE(the_sync_mark_and_polarity_have_their_own_rows)
{
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
    gfx_color_t *img = malloc((size_t)W * H * sizeof(gfx_color_t));
    analyser_raw_layout_t l;
    rx_link_feed_t f = ppm_feed(8u, 0u);
    const unsigned at = 2u * 8u;
    gfx_rect_t head;
    gfx_rect_t mark;
    int outside;
    int total;

    REQUIRE_ALLOC(ref);
    REQUIRE_ALLOC(img);
    analyser_screen_raw_layout(RXBUS_PPM, f.raw_len, true, 0u, &l);
    /* 8 slots: 10 rows of 18px. */
    head = (gfx_rect_t){ l.grid.x, l.grid.y, l.grid.w, 16 };
    mark = (gfx_rect_t){ l.grid.x, l.grid.y + 18, l.grid.w, 16 };
    view_of(&f, ref);

    put16(&f.raw[at], 9100u);
    view_of(&f, img);
    outside = diff_outside(ref, img, head, &total);
    CHECK_EQ(outside, diff_in(ref, img, l.lines[0]));
    CHECK(total - outside > 0);

    f = ppm_feed(8u, 0u);
    put16(&f.raw[at + 2u], 500u);
    view_of(&f, img);
    CHECK_EQ(diff_outside(ref, img, mark, &total), 0);
    CHECK(total > 0);

    f = ppm_feed(8u, 1u);
    view_of(&f, img);
    CHECK_EQ(diff_outside(ref, img, mark, &total), 0);
    CHECK(total > 0);
    free(ref);
    free(img);
}

/* Pins: the line under the grid reads the channel count and the frame's
 * length, the slots and the sync slot summed: a change of the sync slot
 * changes that line, and so does a frame of other length. */
TEST_CASE(the_frame_line_follows_the_channel_count_and_the_sum)
{
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
    gfx_color_t *img = malloc((size_t)W * H * sizeof(gfx_color_t));
    analyser_raw_layout_t l;
    rx_link_feed_t f = ppm_feed(8u, 0u);

    REQUIRE_ALLOC(ref);
    REQUIRE_ALLOC(img);
    view_of(&f, ref);
    f = ppm_feed(9u, 0u);
    view_of(&f, img);
    analyser_screen_raw_layout(RXBUS_PPM, f.raw_len, true, 0u, &l);
    CHECK(diff_in(ref, img, l.lines[0]) > 0);
    /* The same count with a sync slot of 100us more: the sum moves. */
    f = ppm_feed(9u, 0u);
    view_of(&f, ref);
    put16(&f.raw[2u * 9u], 9100u);
    view_of(&f, img);
    CHECK(diff_in(ref, img, l.lines[0]) > 0);
    free(ref);
    free(img);
}

/* Pins: the decoder's second counter on PPM reads BAD SLOT, as the bus's
 * state card does: a change of that count changes only the decoder line, and
 * the line differs from that of a bus that counts wrong footers. */
TEST_CASE(the_decoders_last_counter_is_named_bad_slot_on_ppm)
{
    gfx_color_t *ref = malloc((size_t)W * H * sizeof(gfx_color_t));
    gfx_color_t *img = malloc((size_t)W * H * sizeof(gfx_color_t));
    analyser_raw_layout_t l;
    rx_link_feed_t f = ppm_feed(8u, 0u);
    int total;

    REQUIRE_ALLOC(ref);
    REQUIRE_ALLOC(img);
    view_of(&f, ref);
    f.gen = 2u;
    f.stats.bad_tail = 12u;
    f.stats.resyncs = 3u;
    view_of(&f, img);
    analyser_screen_raw_layout(RXBUS_PPM, f.raw_len, true, 0u, &l);
    CHECK_EQ(diff_outside(ref, img, l.lines[1], &total), 0);
    CHECK(total > 0);
    /* The same counts on S.BUS draw another label: another picture. */
    f = ppm_feed(8u, 0u);
    f.stats.bad_tail = 12u;
    f.stats.resyncs = 3u;
    view_of(&f, ref);
    f.bus = (uint8_t)RXBUS_SBUS;
    f.ppm = false;
    view_of(&f, img);
    CHECK(diff_in(ref, img, l.lines[1]) > 0);
    free(ref);
    free(img);
}

/* Pins: the German view differs from the English one, and each draws inside
 * the grid's rectangle and the lines' rectangles. */
TEST_CASE(the_two_languages_draw_the_ppm_view_differently)
{
    gfx_color_t *en = malloc((size_t)W * H * sizeof(gfx_color_t));
    gfx_color_t *de = malloc((size_t)W * H * sizeof(gfx_color_t));
    rx_link_feed_t f = ppm_feed(16u, 1u);
    int total;

    REQUIRE_ALLOC(en);
    REQUIRE_ALLOC(de);
    view_of(&f, en);
    fresh();
    ui_text_set_language(UI_LANG_DE);
    analyser_screen_feed(&f);
    raw_pane();
    memcpy(de, fb, (size_t)W * H * sizeof(gfx_color_t));
    ui_text_set_language(UI_LANG_EN);
    (void)diff_outside(en, de, (gfx_rect_t){ 0, 0, 0, 0 }, &total);
    CHECK(total > 0);
    free(en);
    free(de);
}

int main(void)
{
    RUN(only_ppm_has_a_raw_view_of_widths);
    RUN(the_blocks_of_the_ppm_view_never_overlap_for_4_to_16_channels);
    RUN(the_ppm_view_takes_the_rows_its_slots_need);
    RUN(a_ppm_frame_of_under_5_bytes_is_drawn_as_none);
    RUN(a_slot_width_changes_the_pixels_of_its_own_entry_only);
    RUN(the_sync_mark_and_polarity_have_their_own_rows);
    RUN(the_frame_line_follows_the_channel_count_and_the_sum);
    RUN(the_decoders_last_counter_is_named_bad_slot_on_ppm);
    RUN(the_two_languages_draw_the_ppm_view_differently);
    return test_summary("analyser_raw");
}
