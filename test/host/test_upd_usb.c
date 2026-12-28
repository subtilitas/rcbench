/**
 * @file
 * @brief UPDATES' rows for the servo node and the angle node (upd_usb.c): a
 *        node that is not bound has no row; a bound and linked node has its
 *        row with the version it reported, as MAJOR.MINOR.PATCH; a bound node
 *        that is silent, or whose version is not known, has a row with "-"; the
 *        servo node(9x) is named by its own name once its board is read, the
 *        servo node by the plain name before; the rows stand in the order servo
 *        node, angle node; the tag and the address line are the same for
 *        both; the texts of both languages; a view of NULL, an id out of range
 *        and a reset change nothing they should not; a node that changes while
 *        UPDATES is open is drawn anew in both framebuffers, and the same
 *        view again draws nothing; a version text that does
 *        not fit its buffer stays terminated; a bound node adds a row to
 *        UPDATES' list and the rows stand 50px apart with one, 44px with two,
 *        the last over the footer; a tap and a 3s press on any row change
 *        nothing; the list draws inside its canvas in both languages; a node's name, tag and address line fit
 *        their columns in both languages.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "upd_rig.h"

#include "ui_footer.h"
#include "ui_text.h"
#include "upd_usb.h"
#include "upd_wiz_view.h"
#include "../../shared/ui/update/upd_usb_test.h"

/** @brief Every row empty, the language English. */
static void clear(void)
{
    upd_usb_reset();
    ui_text_set_language(UI_LANG_EN);
}

/** @brief The servo node's and the angle node's views: bound or not,
 *         linked with a version or silent. */
static void usb_set(bool servo, bool angle, bool known)
{
    upd_usb_view_t s = { .bound = servo, .known = known && servo,
                         .board = known ? UPD_USB_BOARD_9X : 0u,
                         .running = { 0u, 24u, 1u, 0u } };
    upd_usb_view_t a = { .bound = angle, .known = known && angle,
                         .running = { 0u, 24u, 0u, 0u } };
    upd_usb_set(UPD_USB_SERVO, &s);
    upd_usb_set(UPD_USB_ANGLE, &a);
}

TEST_CASE(a_node_that_is_not_bound_has_no_row)
{
    clear();
    CHECK_EQ(upd_usb_shown(NULL), 0u);
    const upd_usb_view_t linked_unbound = {
        .bound = false, .known = true, .running = { 0u, 24u, 1u, 0u } };
    upd_usb_set(UPD_USB_SERVO, &linked_unbound);
    upd_usb_set(UPD_USB_ANGLE, &linked_unbound);
    CHECK_EQ(upd_usb_shown(NULL), 0u);
}

TEST_CASE(a_bound_and_linked_node_shows_the_version_it_reported)
{
    clear();
    const upd_usb_view_t s = { .bound = true, .known = true,
                               .board = UPD_USB_BOARD_9X,
                               .running = { 0u, 24u, 1u, 0u } };
    const upd_usb_view_t a = { .bound = true, .known = true,
                               .running = { 1u, 2u, 3u, 0u } };
    upd_usb_set(UPD_USB_SERVO, &s);
    upd_usb_set(UPD_USB_ANGLE, &a);
    upd_usb_id_t rows[UPD_USB_COUNT];
    CHECK_EQ(upd_usb_shown(rows), 2u);
    CHECK_EQ((int)rows[0], (int)UPD_USB_SERVO);
    CHECK_EQ((int)rows[1], (int)UPD_USB_ANGLE);
    char v[UPD_USB_VER_MAX];
    upd_usb_ver(UPD_USB_SERVO, v, sizeof(v));
    CHECK_STR_EQ(v, "0.24.1");
    upd_usb_ver(UPD_USB_ANGLE, v, sizeof(v));
    CHECK_STR_EQ(v, "1.2.3");
}

TEST_CASE(a_bound_node_that_is_silent_shows_a_dash)
{
    clear();
    const upd_usb_view_t silent = { .bound = true, .known = false,
                                    .running = { 0u, 24u, 1u, 0u } };
    upd_usb_set(UPD_USB_SERVO, &silent);
    upd_usb_id_t rows[UPD_USB_COUNT];
    CHECK_EQ(upd_usb_shown(rows), 1u);
    CHECK_EQ((int)rows[0], (int)UPD_USB_SERVO);
    char v[UPD_USB_VER_MAX];
    upd_usb_ver(UPD_USB_SERVO, v, sizeof(v));
    CHECK_STR_EQ(v, "-");
}

TEST_CASE(the_angle_node_alone_is_the_one_row)
{
    clear();
    const upd_usb_view_t a = { .bound = true, .known = false };
    upd_usb_set(UPD_USB_ANGLE, &a);
    upd_usb_id_t rows[UPD_USB_COUNT];
    CHECK_EQ(upd_usb_shown(rows), 1u);
    CHECK_EQ((int)rows[0], (int)UPD_USB_ANGLE);
}

TEST_CASE(the_servo_node_9x_has_its_own_name_once_its_board_is_read)
{
    clear();
    upd_usb_view_t s = { .bound = true, .known = true, .board = 0u,
                         .running = { 0u, 24u, 1u, 0u } };
    upd_usb_set(UPD_USB_SERVO, &s);
    CHECK_STR_EQ(upd_usb_name(UPD_USB_SERVO), "SERVO NODE");
    s.board = 2u;                       /* the 2.8" servo node */
    upd_usb_set(UPD_USB_SERVO, &s);
    CHECK_STR_EQ(upd_usb_name(UPD_USB_SERVO), "SERVO NODE");
    s.board = UPD_USB_BOARD_9X;
    upd_usb_set(UPD_USB_SERVO, &s);
    CHECK_STR_EQ(upd_usb_name(UPD_USB_SERVO), "SERVO NODE(9x)");
    CHECK_STR_EQ(upd_usb_name(UPD_USB_ANGLE), "ANGLE NODE");
}

TEST_CASE(the_texts_are_those_of_the_language_shown)
{
    clear();
    upd_usb_view_t s = { .bound = true, .board = UPD_USB_BOARD_9X };
    upd_usb_set(UPD_USB_SERVO, &s);
    CHECK_STR_EQ(upd_usb_tag(), "BY USB");
    CHECK_STR_EQ(upd_usb_where(),
                 "Web flasher: subtilitas.github.io/rcbench/flash/");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(upd_usb_name(UPD_USB_SERVO), "SERVO MODUL(9x)");
    CHECK_STR_EQ(upd_usb_name(UPD_USB_ANGLE), "WINKELMODUL");
    CHECK_STR_EQ(upd_usb_tag(), "PER USB");
    CHECK_STR_EQ(upd_usb_where(),
                 "Web-Flasher: subtilitas.github.io/rcbench/flash/");
    s.board = 0u;
    upd_usb_set(UPD_USB_SERVO, &s);
    CHECK_STR_EQ(upd_usb_name(UPD_USB_SERVO), "SERVO MODUL");
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(a_null_view_an_id_out_of_range_and_a_reset)
{
    clear();
    const upd_usb_view_t a = { .bound = true };
    upd_usb_set(UPD_USB_ANGLE, &a);
    upd_usb_set(UPD_USB_ANGLE, NULL);
    CHECK_EQ(upd_usb_shown(NULL), 1u);
    upd_usb_set((upd_usb_id_t)UPD_USB_COUNT, &a);
    upd_usb_set((upd_usb_id_t)99, &a);
    CHECK_EQ(upd_usb_shown(NULL), 1u);
    CHECK(!upd_usb_view((upd_usb_id_t)99)->bound);  /* the servo node's */
    upd_usb_reset();
    CHECK_EQ(upd_usb_shown(NULL), 0u);
}

TEST_CASE(a_version_text_that_does_not_fit_stays_terminated)
{
    clear();
    const upd_usb_view_t s = { .bound = true, .known = true,
                               .running = { 255u, 255u, 255u, 0u } };
    upd_usb_set(UPD_USB_SERVO, &s);
    char v[4] = { 'x', 'x', 'x', 'x' };
    upd_usb_ver(UPD_USB_SERVO, v, 4u);
    CHECK_STR_EQ(v, "-");
    char one[1] = { 'x' };
    upd_usb_ver(UPD_USB_SERVO, one, 1u);
    CHECK_EQ((int)one[0], 0);
    upd_usb_ver(UPD_USB_SERVO, NULL, 0u);
    char w[UPD_USB_VER_MAX];
    upd_usb_ver(UPD_USB_SERVO, w, sizeof(w));
    CHECK_STR_EQ(w, "255.255.255");
}

/* No node bound: six rows 56px apart as before.  One bound: seven rows
 * 50px apart; two: eight rows 44px apart, 36px tall; the last ends over the
 * footer and no two rows touch. */
TEST_CASE(a_bound_node_adds_a_row_and_the_rows_stand_closer)
{
    static const struct { bool s, a; unsigned rows; int pitch; } k[] = {
        { false, false, 6u, 56 }, { true, false, 7u, 50 },
        { false, true, 7u, 50 },  { true, true, 8u, 44 },
    };
    for (size_t j = 0; j < sizeof(k) / sizeof(k[0]); ++j) {
        usb_set(k[j].s, k[j].a, true);
        CHECK_EQ(upd_wiz_rows(), k[j].rows);
        CHECK_EQ(upd_wiz_row_pitch(), k[j].pitch);
        CHECK_EQ(upd_wiz_row_h(), k[j].pitch - 8);
        for (unsigned i = 0u; i < k[j].rows; ++i) {
            const gfx_rect_t r = upd_wiz_row_rect(i);
            CHECK_EQ(r.x, 16);
            CHECK_EQ(r.w, 460);
            CHECK_EQ(r.y, 88 + (int)i * k[j].pitch);
            CHECK_EQ(r.h, k[j].pitch - 8);
        }
        const gfx_rect_t last = upd_wiz_row_rect(k[j].rows - 1u);
        CHECK(last.y + last.h <= UI_FOOTER_FLOOR);
    }
    usb_set(false, false, false);
    CHECK_EQ(upd_wiz_row_rect(0).h, 48);
}

/* A node's name and its tag fit their columns, its address line fits under
 * the name, in both languages and for both boards of the servo node. */
TEST_CASE(the_nodes_rows_fit_their_columns_in_both_languages)
{
    const int line_w = 16 + UPD_WIZ_ROW_W - 8 - UPD_WIZ_NAME_X;
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        for (int nine = 0; nine < 2; ++nine) {
            usb_set(true, true, nine == 1);
            for (unsigned id = 0u; id < UPD_USB_COUNT; ++id) {
                CHECK(gfx_text_width(&gfx_font_10x20,
                                     upd_usb_name((upd_usb_id_t)id), 1)
                      <= UPD_WIZ_NAME_W);
            }
        }
        CHECK(gfx_text_width(&gfx_font_10x20, upd_usb_tag(), 1)
              <= UPD_WIZ_TAG_W);
        CHECK(gfx_text_width(&gfx_font_6x12, upd_usb_where(), 1) <= line_w);
    }
    ui_text_set_language(UI_LANG_EN);
    usb_set(false, false, false);
}

/* A tap and a 3s press on every row, the nodes' rows among them, change
 * nothing: the row is information. */
TEST_CASE(the_nodes_rows_take_no_press)
{
    fresh();
    ui_router_goto(SCREEN_UPDATES);
    ui_router_set_alert(NULL);
    usb_set(true, true, true);
    for (unsigned r = 0u; r < upd_wiz_rows(); ++r) {
        const gfx_rect_t row = upd_wiz_row_rect(r);
        tap(upd(), row.x + row.w / 2, row.y + row.h / 2);
        ev(upd(), TOUCH_EVENT_DOWN, 1, row.x + 4, row.y + 4, 0);
        upd()->tick(UI_HOLD_MAX_CREDIT_S);
        upd()->tick(UI_HOLD_MAX_CREDIT_S);
        upd()->tick(UI_HOLD_MAX_CREDIT_S);
        ev(upd(), TOUCH_EVENT_UP, 1, row.x + 4, row.y + 4, 0);
        CHECK_EQ(upd_screen_take(), 0u);
        CHECK(ui_router_alert() == NULL);
        CHECK(!upd()->covered());
    }
    usb_set(false, false, false);
}

/* Bound and linked, bound and silent, one node, the board not read: the
 * list draws inside its canvas with every pixel painted, in both languages. */
TEST_CASE(the_nodes_rows_render_inside_their_canvas_in_both_languages)
{
    static gfx_color_t px[GUARD_CANVAS_PIXELS(UI_PANEL_W, UI_BODY_H)];
    gfx_canvas_t c;
    guard_canvas_t g;
    static const struct { bool s, a, known; } k[] = {
        { true, true, true }, { true, true, false }, { true, false, true },
        { false, true, false },
    };
    fresh();
    for (int lang = 0; lang < 2; ++lang) {
        for (size_t j = 0; j < sizeof(k) / sizeof(k[0]); ++j) {
            usb_set(k[j].s, k[j].a, k[j].known);
            ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
            guard_canvas_init(&g, &c, px, UI_PANEL_W, UI_BODY_H);
            upd_screen_invalidate();
            upd()->render(&c, 0);
            CHECK_EQ(guard_canvas_touched(&g), 0u);
            CHECK_EQ(guard_canvas_unpainted(&g), 0u);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    usb_set(false, false, false);
}

/* UPDATES stands open while the node connects, reports another version, goes
 * silent and is unbound: each change is drawn into both framebuffers without
 * a tap, and the same view again draws nothing. */
TEST_CASE(a_node_that_changes_while_updates_is_open_is_drawn_anew)
{
    static gfx_color_t px[2][UI_PANEL_W * UI_BODY_H];
    static gfx_color_t want[UI_PANEL_W * UI_BODY_H];
    gfx_canvas_t c[2], w;
    static const upd_usb_view_t k[] = {
        { .bound = true },
        { .bound = true, .known = true, .running = { 0u, 24u, 0u, 0u } },
        { .bound = true, .known = true, .board = UPD_USB_BOARD_9X,
          .running = { 0u, 24u, 0u, 0u } },
        { .bound = true, .known = true, .board = UPD_USB_BOARD_9X,
          .running = { 0u, 24u, 1u, 0u } },
        { .bound = true, .board = UPD_USB_BOARD_9X },
        { .bound = false },
    };
    fresh();
    clear();
    gfx_canvas_init(&w, want, UI_PANEL_W, UI_BODY_H,
                    UI_PANEL_W);
    for (int b = 0; b < 2; ++b) {
        gfx_canvas_init(&c[b], px[b], UI_PANEL_W, UI_BODY_H,
                        UI_PANEL_W);
        upd()->render(&c[b], b);
    }
    for (size_t j = 0; j < sizeof(k) / sizeof(k[0]); ++j) {
        upd_usb_set(UPD_USB_SERVO, &k[j]);
        for (int b = 0; b < 2; ++b) {
            upd()->render(&c[b], b);
        }
        upd_screen_invalidate();
        upd()->render(&w, 0);
        upd()->render(&w, 1);
        CHECK(memcmp(px[0], want, sizeof(want)) == 0);
        CHECK(memcmp(px[1], want, sizeof(want)) == 0);
        /* The same view again: the picture is not touched. */
        memset(px[0], 0, sizeof(px[0]));
        upd_usb_set(UPD_USB_SERVO, &k[j]);
        upd()->render(&c[0], 0);
        CHECK_EQ(px[0][0], (gfx_color_t)0);
        CHECK(memcmp(px[0], want, sizeof(want)) != 0);
        memcpy(px[0], want, sizeof(want));
    }
}

int main(void)
{
    RUN(a_node_that_changes_while_updates_is_open_is_drawn_anew);
    RUN(the_nodes_rows_take_no_press);
    RUN(the_nodes_rows_render_inside_their_canvas_in_both_languages);
    RUN(a_bound_node_adds_a_row_and_the_rows_stand_closer);
    RUN(the_nodes_rows_fit_their_columns_in_both_languages);
    RUN(a_node_that_is_not_bound_has_no_row);
    RUN(a_bound_and_linked_node_shows_the_version_it_reported);
    RUN(a_bound_node_that_is_silent_shows_a_dash);
    RUN(the_angle_node_alone_is_the_one_row);
    RUN(the_servo_node_9x_has_its_own_name_once_its_board_is_read);
    RUN(the_texts_are_those_of_the_language_shown);
    RUN(a_null_view_an_id_out_of_range_and_a_reset);
    RUN(a_version_text_that_does_not_fit_stays_terminated);
    return test_summary("upd_usb");
}
