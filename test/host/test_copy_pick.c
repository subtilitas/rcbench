/**
 * @file
 * @brief The channel list of a COPY S.BUS pin (copy_pick.c) on its own, without
 *         a screen: where it stands, when it closes, what a press on a row does
 *         and does not, the guard after it closes and the rows it draws.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "guard_canvas.h"

#include "copy_pick.h"
#include "out_bind.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/outputs/copy_pick_test.h"

#define BOARD ((uint16_t)OUTBIND_BOARD_PICO_HEADER)
#define W 1024
#define H 480

static uint8_t idx(uint8_t gpio) { return outbind_index_of(BOARD, gpio); }

/* An S.BUS line on GP0 and copies of channels 2, 3 and 5 on GP1, GP2, GP4. */
static outbind_t bench(void)
{
    outbind_t b;
    outbind_set_sbus(true);
    outbind_init(&b);
    outbind_set_board(&b, BOARD);
    outbind_set_proto(&b, OUTBIND_PROTO_SBUS);
    (void)outbind_toggle(&b, idx(0));
    outbind_set_proto(&b, OUTBIND_PROTO_COPY);
    (void)outbind_toggle(&b, idx(1));
    (void)outbind_toggle(&b, idx(2));
    (void)outbind_toggle(&b, idx(4));
    b.copy_ch[idx(1)] = 2u;
    b.copy_ch[idx(2)] = 3u;
    b.copy_ch[idx(4)] = 5u;
    return b;
}

static const gfx_rect_t k_anchor = { 400, 100, 160, 64 };
static const gfx_rect_t k_bounds = { 0, 0, W, H };

static void open_for(const outbind_t *b, uint8_t gpio)
{
    copy_pick_reset();
    CHECK(copy_pick_open(COPY_PICK_GRID, b, idx(gpio), k_anchor, k_bounds));
}

static touch_event_t ev(touch_event_type_t t, int x, int y, uint8_t id,
                        uint8_t flags)
{
    touch_event_t e = { t, { id, (int16_t)x, (int16_t)y, 40 }, flags };
    return e;
}

static gfx_rect_t row(unsigned k) { return copy_pick_row(k); }

static void press_row(unsigned k, uint8_t id, outbind_t *out,
                      const outbind_t *b, copy_pick_act_t *down_act,
                      copy_pick_act_t *up_act)
{
    const gfx_rect_t r = row(k);
    touch_event_t d = ev(TOUCH_EVENT_DOWN, r.x + r.w / 2, r.y + r.h / 2, id, 0u);
    touch_event_t u = ev(TOUCH_EVENT_UP, r.x + r.w / 2, r.y + r.h / 2, id, 0u);
    *down_act = copy_pick_event(&d, b, out);
    *up_act = copy_pick_event(&u, b, out);
}

TEST_CASE(a_closed_list_is_empty_and_passes_every_event)
{
    const outbind_t b = bench();
    outbind_t out;
    copy_pick_reset();
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(copy_pick_index(), -1);
    CHECK_EQ(copy_pick_rect().w, 0);
    CHECK_EQ(row(0u).w, 0);
    touch_event_t d = ev(TOUCH_EVENT_DOWN, 10, 10, 0u, 0u);
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_PASS);
    CHECK_EQ((int)copy_pick_event(NULL, &b, &out), (int)COPY_PICK_PASS);
    CHECK(!copy_pick_spends(COPY_PICK_GRID, &d));
    CHECK(!copy_pick_spends(COPY_PICK_GRID, NULL));
    ui_focus_list_t f;
    memset(&f, 0, sizeof(f));
    CHECK(!copy_pick_focus(&f, &b));
    guard_canvas_t g;
    static gfx_color_t px[GUARD_CANVAS_PIXELS(W, H)];
    gfx_canvas_t c;
    guard_canvas_init(&g, &c, px, W, H);
    copy_pick_draw(&c, &b);                     /* nothing drawn */
    copy_pick_close();
    copy_pick_cancel();
    copy_pick_follow(COPY_PICK_GRID, &b, true);
    copy_pick_follow(COPY_PICK_GRID, NULL, true);
}

TEST_CASE(it_opens_for_a_copy_pin_only)
{
    const outbind_t b = bench();
    copy_pick_reset();
    CHECK(!copy_pick_open(COPY_PICK_GRID, NULL, idx(1), k_anchor, k_bounds));
    CHECK(!copy_pick_open(COPY_PICK_GRID, &b, idx(0), k_anchor, k_bounds));
    CHECK(!copy_pick_open(COPY_PICK_GRID, &b, idx(7), k_anchor, k_bounds));
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK(copy_pick_open(COPY_PICK_BOARD, &b, idx(1), k_anchor, k_bounds));
    CHECK(copy_pick_open_in(COPY_PICK_BOARD));
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(copy_pick_index(), (int)idx(1));
    CHECK_EQ(row(COPY_PICK_ROWS).w, 0);          /* past the rows */
    CHECK(row(0u).w > 0);
}

TEST_CASE(the_box_stands_under_the_anchor_else_above_else_inside_the_bounds)
{
    const outbind_t b = bench();
    /* Under it, centered on it. */
    copy_pick_reset();
    CHECK(copy_pick_open(COPY_PICK_GRID, &b, idx(1), k_anchor, k_bounds));
    gfx_rect_t r = copy_pick_rect();
    CHECK_EQ(r.y, k_anchor.y + k_anchor.h + 6);
    CHECK_EQ(r.x, k_anchor.x + k_anchor.w / 2 - r.w / 2);
    /* No room under it: above it. */
    const gfx_rect_t low = { 400, 400, 160, 64 };
    CHECK(copy_pick_open(COPY_PICK_GRID, &b, idx(1), low, k_bounds));
    r = copy_pick_rect();
    CHECK_EQ(r.y, low.y - 6 - r.h);
    /* Against the right edge, and against the left one. */
    const gfx_rect_t right = { W - 100, 100, 100, 64 };
    CHECK(copy_pick_open(COPY_PICK_GRID, &b, idx(1), right, k_bounds));
    r = copy_pick_rect();
    CHECK_EQ(r.x + r.w, W);
    const gfx_rect_t left = { 0, 100, 40, 64 };
    CHECK(copy_pick_open(COPY_PICK_GRID, &b, idx(1), left, k_bounds));
    CHECK_EQ(copy_pick_rect().x, 0);
    /* Bounds too short for the box above and under: kept inside them. */
    const gfx_rect_t short_b = { 0, 0, W, 200 };
    const gfx_rect_t mid = { 400, 60, 160, 64 };
    CHECK(copy_pick_open(COPY_PICK_GRID, &b, idx(1), mid, short_b));
    r = copy_pick_rect();
    CHECK(r.y >= 0);
    CHECK(r.y + r.h <= 200 || r.y == 0);
    /* An anchor above the top of the bounds, and one far below them. */
    const gfx_rect_t above = { 400, -300, 160, 64 };
    CHECK(copy_pick_open(COPY_PICK_GRID, &b, idx(1), above, k_bounds));
    CHECK(copy_pick_rect().y >= 0);
    const gfx_rect_t below = { 400, 900, 160, 64 };
    CHECK(copy_pick_open(COPY_PICK_GRID, &b, idx(1), below, k_bounds));
    CHECK(copy_pick_rect().y + copy_pick_rect().h <= H);
}

TEST_CASE(the_list_follows_the_binding_and_closes_when_it_changes)
{
    outbind_t b = bench();
    open_for(&b, 1u);
    const uint32_t rev = copy_pick_revision();
    copy_pick_follow(COPY_PICK_BOARD, &b, true);   /* another view's */
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    copy_pick_follow(COPY_PICK_GRID, &b, true);    /* unchanged */
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    copy_pick_follow(COPY_PICK_GRID, &b, false);   /* not read */
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK(copy_pick_revision() != rev);

    open_for(&b, 1u);
    outbind_t other = b;
    other.board = (uint16_t)OUTBIND_BOARD_RBMOD;
    copy_pick_follow(COPY_PICK_GRID, &other, true);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));

    open_for(&b, 1u);
    other = b;
    other.proto = OUTBIND_PROTO_SBUS;
    copy_pick_follow(COPY_PICK_GRID, &other, true);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));

    open_for(&b, 1u);
    other = b;
    CHECK(outbind_set_copy_ch(&other, idx(1), 7u));
    copy_pick_follow(COPY_PICK_GRID, &other, true);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
}

TEST_CASE(a_free_row_writes_its_channel_and_the_list_closes)
{
    const outbind_t b = bench();
    outbind_t out;
    copy_pick_act_t d, u;
    open_for(&b, 1u);                              /* on channel 2 */
    press_row(5u, 3u, &out, &b, &d, &u);           /* CH 6 */
    CHECK_EQ((int)d, (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)u, (int)COPY_PICK_WRITE);
    CHECK_EQ(outbind_copy_ch(&out, idx(1)), 6u);
    CHECK_EQ(outbind_copy_ch(&out, idx(2)), 3u);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
}

TEST_CASE(the_channel_the_pin_has_and_a_taken_channel_write_nothing)
{
    const outbind_t b = bench();
    outbind_t out;
    copy_pick_act_t d, u;
    open_for(&b, 1u);
    press_row(1u, 0u, &out, &b, &d, &u);           /* its own CH 2 */
    CHECK_EQ((int)u, (int)COPY_PICK_TAKEN);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    open_for(&b, 1u);
    press_row(2u, 0u, &out, &b, &d, &u);           /* CH 3 is GP2's */
    CHECK_EQ((int)d, (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)u, (int)COPY_PICK_TAKEN);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));      /* still open */
}

TEST_CASE(remove_unbinds_the_pin_and_its_channel_is_free_again)
{
    const outbind_t b = bench();
    outbind_t out;
    copy_pick_act_t d, u;
    open_for(&b, 2u);
    press_row(COPY_PICK_REMOVE, 0u, &out, &b, &d, &u);
    CHECK_EQ((int)u, (int)COPY_PICK_WRITE);
    CHECK_EQ(outbind_copy_ch(&out, idx(2)), 0u);
    CHECK_EQ(outbind_copy_ch(&out, idx(1)), 2u);
    CHECK_EQ(out.pins[OUTBIND_PROTO_COPY] & (1u << idx(2)), 0u);
}

TEST_CASE(a_press_off_the_list_closes_it_and_spends_the_next_ones_in_its_box)
{
    const outbind_t b = bench();
    outbind_t out;
    open_for(&b, 1u);
    const gfx_rect_t box = copy_pick_rect();
    touch_event_t off = ev(TOUCH_EVENT_DOWN, 2, 2, 0u, 0u);
    CHECK_EQ((int)copy_pick_event(&off, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    touch_event_t in = ev(TOUCH_EVENT_DOWN, box.x + 5, box.y + 5, 0u, 0u);
    CHECK(copy_pick_spends(COPY_PICK_GRID, &in));
    CHECK(!copy_pick_spends(COPY_PICK_BOARD, &in));        /* another view */
    touch_event_t move = ev(TOUCH_EVENT_MOVE, box.x + 5, box.y + 5, 0u, 0u);
    CHECK(!copy_pick_spends(COPY_PICK_GRID, &move));       /* only a DOWN */
    touch_event_t outside = ev(TOUCH_EVENT_DOWN, 2, 2, 0u, 0u);
    CHECK(!copy_pick_spends(COPY_PICK_GRID, &outside));    /* not in the box */
    copy_pick_tick(0.2f);
    CHECK(copy_pick_spends(COPY_PICK_GRID, &in));
    copy_pick_tick(0.5f);                                  /* run out */
    CHECK(!copy_pick_spends(COPY_PICK_GRID, &in));
    copy_pick_tick(0.5f);                                  /* at 0 stays 0 */
    CHECK(!copy_pick_spends(COPY_PICK_GRID, &in));
}

TEST_CASE(presses_on_the_title_a_lost_contact_and_a_slide_write_nothing)
{
    const outbind_t b = bench();
    outbind_t out;
    open_for(&b, 1u);
    const gfx_rect_t box = copy_pick_rect();
    /* On the title: no row, no press. */
    touch_event_t t = ev(TOUCH_EVENT_DOWN, box.x + 20, box.y + 10, 0u, 0u);
    CHECK_EQ((int)copy_pick_event(&t, &b, &out), (int)COPY_PICK_TAKEN);
    touch_event_t tu = ev(TOUCH_EVENT_UP, box.x + 20, box.y + 10, 0u, 0u);
    CHECK_EQ((int)copy_pick_event(&tu, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    /* A press with no binding to check it against. */
    const gfx_rect_t r = row(5u);
    touch_event_t d = ev(TOUCH_EVENT_DOWN, r.x + 5, r.y + 5, 0u, 0u);
    touch_event_t u = ev(TOUCH_EVENT_UP, r.x + 5, r.y + 5, 0u, 0u);
    CHECK_EQ((int)copy_pick_event(&d, NULL, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&u, &b, &out), (int)COPY_PICK_TAKEN);
    /* Another contact's release. */
    d.point.id = 1u;
    u.point.id = 2u;
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&u, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    /* A release the tracker made (no tap), and one on another row. */
    u.point.id = 1u;
    u.flags = TOUCH_FLAG_NO_TAP;
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&u, &b, &out), (int)COPY_PICK_TAKEN);
    u.flags = 0u;
    u.point.x = (int16_t)(row(6u).x + 5);
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&u, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    /* A lost contact: the press is dropped and its release does nothing. */
    u.point.x = d.point.x;
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_TAKEN);
    copy_pick_cancel();
    CHECK_EQ((int)copy_pick_event(&u, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    copy_pick_cancel();                               /* no press: no change */
    /* A slide inside the list and a release with no binding to write. */
    touch_event_t mv = ev(TOUCH_EVENT_MOVE, r.x + 5, r.y + 5, 0u, 0u);
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&mv, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&u, NULL, &out), (int)COPY_PICK_TAKEN);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    open_for(&b, 1u);
    CHECK_EQ((int)copy_pick_event(NULL, &b, &out), (int)COPY_PICK_PASS);
    /* The release writes nothing when the binding is another board's, has
     * no such pin or no place to write to. */
    outbind_t other = b;
    other.board = (uint16_t)OUTBIND_BOARD_RBMOD;
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&u, &other, &out), (int)COPY_PICK_TAKEN);
    open_for(&b, 1u);
    other = b;
    other.pins[OUTBIND_PROTO_COPY] &= ~(1u << idx(1));
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&u, &other, &out), (int)COPY_PICK_TAKEN);
    open_for(&b, 1u);
    CHECK_EQ((int)copy_pick_event(&d, &b, &out), (int)COPY_PICK_TAKEN);
    CHECK_EQ((int)copy_pick_event(&u, &b, NULL), (int)COPY_PICK_TAKEN);
}

TEST_CASE(the_list_draws_its_rows_dim_where_another_copy_has_the_channel)
{
    static gfx_color_t px[GUARD_CANVAS_PIXELS(W, H)];
    guard_canvas_t g;
    gfx_canvas_t c;
    const outbind_t b = bench();
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        open_for(&b, 1u);
        guard_canvas_init(&g, &c, px, W, H);
        copy_pick_draw(&c, &b);
        CHECK_EQ(guard_canvas_touched(&g), 0u);
        const uint32_t plain = guard_canvas_sum(&g);
        /* A press on a free row is drawn pressed. */
        const gfx_rect_t r = row(6u);
        touch_event_t d = ev(TOUCH_EVENT_DOWN, r.x + 5, r.y + 5, 0u, 0u);
        outbind_t out;
        (void)copy_pick_event(&d, &b, &out);
        guard_canvas_init(&g, &c, px, W, H);
        copy_pick_draw(&c, &b);
        CHECK(guard_canvas_sum(&g) != plain);
        copy_pick_draw(&c, NULL);
    }
    ui_text_set_language(UI_LANG_EN);
    /* Drawn for a board whose catalogue is unknown: the title names GPIO 0. */
    outbind_t odd = b;
    odd.board = (uint16_t)OUTBIND_BOARD_UNKNOWN;
    open_for(&b, 1u);
    guard_canvas_init(&g, &c, px, W, H);
    copy_pick_draw(&c, &odd);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
}

TEST_CASE(the_dials_list_leaves_out_taken_channels_and_starts_on_the_pins_own)
{
    const outbind_t b = bench();
    ui_focus_list_t f;
    open_for(&b, 4u);                               /* on channel 5 */
    memset(&f, 0, sizeof(f));
    CHECK(copy_pick_focus(&f, &b));
    CHECK_EQ(f.count, 7);                           /* 8 channels - 2 taken + REMOVE */
    CHECK_STR_EQ(f.item[f.start].label, "CH 5");
    CHECK_STR_EQ(f.item[f.count - 1].label, "REMOVE");
    CHECK(!copy_pick_focus(NULL, &b));
    CHECK(!copy_pick_focus(&f, NULL));
}

int main(void)
{
    RUN(a_closed_list_is_empty_and_passes_every_event);
    RUN(it_opens_for_a_copy_pin_only);
    RUN(the_box_stands_under_the_anchor_else_above_else_inside_the_bounds);
    RUN(the_list_follows_the_binding_and_closes_when_it_changes);
    RUN(a_free_row_writes_its_channel_and_the_list_closes);
    RUN(the_channel_the_pin_has_and_a_taken_channel_write_nothing);
    RUN(remove_unbinds_the_pin_and_its_channel_is_free_again);
    RUN(a_press_off_the_list_closes_it_and_spends_the_next_ones_in_its_box);
    RUN(presses_on_the_title_a_lost_contact_and_a_slide_write_nothing);
    RUN(the_list_draws_its_rows_dim_where_another_copy_has_the_channel);
    RUN(the_dials_list_leaves_out_taken_channels_and_starts_on_the_pins_own);
    outbind_set_sbus(false);
    return test_summary("copy_pick");
}
