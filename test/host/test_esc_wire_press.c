/**
 * @file
 * @brief The ESC signal-wire session's presses: every button shows the pressed
 *         colour from press to release and only its own pixels change, every
 *         hold fills and only its own pixels change, and a move redraws
 *         nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_wire_int.h"

#include "ew_id.h"
#include "link_pages_esc.h"

#include "esc_wire_rig.h"
#include "hold_flash.h"
#include "rbmod_told.h"

/** @brief The canvas's width. */
#define W 1024
/** @brief The canvas's height. */
#define H 600

static gfx_color_t *g_fb;
static gfx_color_t *g_was;
static gfx_canvas_t g_cv;

/** @brief The session drawn on the canvas. */
static void draw(void)
{
    if (g_fb == NULL) {
        g_fb = calloc((size_t)W * H, sizeof(*g_fb));
        REQUIRE_ALLOC(g_fb);
        g_was = calloc((size_t)W * H, sizeof(*g_was));
        REQUIRE_ALLOC(g_was);
        gfx_canvas_init(&g_cv, g_fb, W, H, W);
    }
    gfx_fill_rect(&g_cv, 0, 0, W, H, 0u);
    esc_wire_pages.render(&g_cv);
}

/** @brief What is drawn now kept to compare with. */
static void keep(void)
{
    draw();
    memcpy(g_was, g_fb, (size_t)W * H * sizeof(*g_fb));
}

/**
 * @brief The pixels that differ from what was kept.
 * @param r      A rectangle.
 * @param inside Count those inside it, or those outside it.
 * @return Their count.
 */
static int changed(gfx_rect_t r, bool inside)
{
    int n = 0;

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (gfx_rect_contains(r, x, y) == inside
                && g_fb[(size_t)y * W + (size_t)x] != g_was[(size_t)y * W + (size_t)x]) {
                ++n;
            }
        }
    }
    return n;
}

/**
 * @brief The page's revision, through the page set.
 * @return The count.
 */
static uint32_t page_rev(void)
{
    return prog_ps_revision(&esc_wire_pages);
}

/**
 * @brief The press's and the hold's revision, through the page set.
 * @return The count.
 */
static uint32_t press_rev(void)
{
    return prog_ps_hold_revision(&esc_wire_pages);
}

/**
 * @brief A finger's event at the middle of a control.
 * @param type  The event.
 * @param r     The control.
 * @param flags Its flags.
 */
static void touch(touch_event_type_t type, gfx_rect_t r, uint8_t flags)
{
    const touch_event_t e = { .type = type, .flags = flags,
                              .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                         .y = (int16_t)(r.y + r.h / 2), .strength = 40 } };

    esc_wire_pages.event(&e);
}

/**
 * @brief A button: pressed, it alone changes and only the press's revision moves; a
 *        press cut there leaves the page as it was.
 * @param r The button.
 */
static void button_shows_its_press(gfx_rect_t r)
{
    CHECK(r.w > 0);
    ewp_words_clear();
    keep();
    const uint32_t rev = page_rev();
    const uint32_t hold = press_rev();

    touch(TOUCH_EVENT_DOWN, r, 0u);
    CHECK_EQ(page_rev(), rev);
    CHECK(press_rev() != hold);
    CHECK(esc_wire_pages.hold_rect().x == r.x && esc_wire_pages.hold_rect().y == r.y);
    draw();
    CHECK(changed(r, true) > 0);
    CHECK_EQ(changed(r, false), 0);
    /* A move changes nothing shown. */
    touch(TOUCH_EVENT_MOVE, r, 0u);
    CHECK_EQ(page_rev(), rev);
    touch(TOUCH_EVENT_UP, r, TOUCH_FLAG_NO_TAP);
    CHECK(page_rev() != rev);
    draw();
    CHECK_EQ(changed(r, true), 0);
    CHECK_EQ(changed(r, false), 0);
}

/**
 * @brief A hold: its button alone fills, in hold_revision.
 */
static void hold_fills(void)
{
    const gfx_rect_t r = esc_wire_panel_hold_rect();

    CHECK(r.w > 0);
    ewp_words_clear();
    keep();
    const uint32_t rev = page_rev();

    touch(TOUCH_EVENT_DOWN, r, 0u);
    const uint32_t hold = press_rev();

    CHECK(esc_wire_pages.hold_rect().x == r.x && esc_wire_pages.hold_rect().w == r.w);
    esc_wire_pages.tick(1.0f);
    CHECK_EQ(page_rev(), rev);
    CHECK(press_rev() != hold);
    draw();
    CHECK(changed(r, true) > 0);
    CHECK_EQ(changed(r, false), 0);
    touch(TOUCH_EVENT_UP, r, TOUCH_FLAG_NO_TAP);
    draw();
    CHECK_EQ(changed(r, true), 0);
    ewp_s.t.page = EF_PAGE_NONE;
    ++ewp_s.t.rev;
}

TEST_CASE(every_button_of_connect_and_a_session_shows_its_press)
{
    session_up(up_am_rig);
    button_shows_its_press(esc_wire_panel_back_rect());
    button_shows_its_press(esc_wire_panel_value_rect(2));
    connected();
    button_shows_its_press(esc_wire_panel_back_rect());
    button_shows_its_press(esc_wire_panel_action_rect(0));
    button_shows_its_press(esc_wire_panel_action_rect(1));
    ew_tap(esc_wire_panel_tab_rect(1));
    button_shows_its_press(esc_wire_panel_value_rect(0));
}

TEST_CASE(a_dimmed_button_takes_the_press_and_does_not_light)
{
    session_up(up_am_rig);
    connected();
    ewp_words_clear();
    keep();
    /* WRITE 0 VALUES. */
    touch(TOUCH_EVENT_DOWN, esc_wire_panel_action_rect(2), 0u);
    draw();
    CHECK_EQ(changed(esc_wire_panel_action_rect(2), true), 0);
}

TEST_CASE(every_button_of_a_stage_shows_its_press)
{
    session_up(up_am_rig);
    connected();
    page_req_stop(&g_l.req);
    bench_run(200u);
    CHECK_EQ(esc_wire_panel_stage(), ESC_STAGE_STOPPED);
    button_shows_its_press(esc_wire_panel_action_rect(0));
    button_shows_its_press(esc_wire_panel_action_rect(1));
    button_shows_its_press(esc_wire_panel_back_rect());
    g_f.rd.flags = 0u;
    g_f.rd.state = LINK_ESC_OPEN;
    g_f.rd.held = true;
    g_f.rd.ours = true;
    g_hand = true;
    bench_run(20u);
    CHECK_EQ(esc_wire_panel_stage(), ESC_STAGE_PIN_HELD);
    button_shows_its_press(esc_wire_panel_action_rect(2));
    g_f.rd.state = LINK_ESC_HAND_WAIT;
    bench_run(20u);
    CHECK_EQ(esc_wire_panel_stage(), ESC_STAGE_HAND);
    button_shows_its_press(esc_wire_panel_action_rect(1));
    g_f.rd.state = LINK_ESC_NOT_BACK;
    bench_run(20u);
    CHECK_EQ(esc_wire_panel_stage(), ESC_STAGE_NOT_BACK);
    button_shows_its_press(esc_wire_panel_action_rect(0));
    g_f.rd.state = LINK_ESC_OPEN;
    g_f.rd.ours = false;
    bench_run(20u);
    CHECK_EQ(esc_wire_panel_stage(), ESC_STAGE_OTHER);
    button_shows_its_press(esc_wire_panel_action_rect(0));
}

TEST_CASE(every_button_of_a_page_and_a_list_shows_its_press)
{
    session_up(up_am_rig);
    connected();
    /* A long WRITE list: NEXT, and on its next page PREV. */
    memset(ewp_s.draft, 0x01, sizeof(ewp_s.draft));
    ewp_s.t.page = EF_PAGE_WRITE;
    ewp_s.w_page = 0;
    ++ewp_s.t.rev;
    CHECK(ewp_write_pages() > 1);
    button_shows_its_press(esc_wire_panel_next_rect());
    button_shows_its_press(esc_wire_panel_cancel_rect());
    ewp_s.w_page = 1;
    ++ewp_s.t.rev;
    button_shows_its_press(esc_wire_panel_prev_rect());
    ewp_s.t.page = EF_PAGE_NONE;
    /* A list. */
    session_up(up_am_rig);
    ew_tap(esc_wire_panel_value_rect(1));
    CHECK(ewp_s.t.ch_what != EF_CH_NONE);
    button_shows_its_press(esc_wire_panel_choice_rect(0));
    button_shows_its_press(esc_wire_panel_cancel_rect());
}

TEST_CASE(every_hold_fills_its_button_and_nothing_else)
{
    static const int k_pages[] = { EF_PAGE_LEAVE, EF_PAGE_RELEASE, EF_PAGE_RESTORE,
                                   EF_PAGE_NO_BACKUP, EF_PAGE_WRITE };

    session_up(up_am_rig);
    hold_fills();
    connected();
    for (size_t i = 0u; i < sizeof(k_pages) / sizeof(k_pages[0]); ++i) {
        ewp_s.t.page = k_pages[i];
        ewp_s.t.page_lines = 0;
        ewp_s.w_seen_last = true;
        ++ewp_s.t.rev;
        hold_fills();
    }
    /* ENTER AGAIN. */
    g_f.rd.flags = 0u;
    g_f.rd.state = LINK_ESC_OPEN;
    g_f.rd.held = true;
    g_f.rd.ours = true;
    g_hand = true;
    bench_run(20u);
    CHECK_EQ(esc_wire_panel_stage(), ESC_STAGE_PIN_HELD);
    hold_fills();
}

/* The hold flash walk's case for the session's hold: CONNECT fires, the
 * stage moves on and the button goes, and its flash shows where it was. */
static void ew_frame(float dt_s)
{
    (void)dt_s;
    bench_run(15u);
}

TEST_CASE(the_connect_hold_flashes_as_it_fires)
{
    session_up(up_am_rig);
    draw();
    const gfx_rect_t b = esc_wire_panel_hold_rect();
    const gfx_rect_t r = { (int16_t)(b.x + 12), (int16_t)(b.y + 4),
                           (int16_t)(b.w - 24), 6 };
    const hold_flash_rig_t rig = { ew_frame, draw, g_fb, W };
    char seen[64];
    touch(TOUCH_EVENT_DOWN, b, 0u);
    if (!hold_flash_walk(&rig, r, 2.6f, seen, sizeof(seen))) {
        T_FAIL("CONNECT's hold drew %s, no flash", seen);
    }
    touch(TOUCH_EVENT_UP, b, 0u);
}

/* CONNECT's TARGET row with no throttle slot and no DShot port bound is drawn
 * dimmed and takes no tap: no empty list opens over the page. */
TEST_CASE(the_target_row_with_no_target_takes_no_tap)
{
    static const esc_wire_target_t k_t[1] = { { 2u, 5u } };

    session_up(up_am_rig);
    esc_wire_panel_set_targets(NULL, 0u, true);
    bench_run(10u);
    CHECK_EQ(esc_wire_panel_stage(), ESC_STAGE_CONNECT);
    keep();
    const gfx_rect_t r = ef_value_rect(&ewp_s.t, EWP_ROWS, 0);
    const touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                              .point = { .id = 1,
                                         .x = (int16_t)(r.x + 20),
                                         .y = (int16_t)(r.y + 20),
                                         .strength = 40 } };

    esc_wire_pages.event(&e);
    CHECK(!ewp_s.t.have);
    draw();
    CHECK_EQ(changed(ef_value_rect(&ewp_s.t, EWP_ROWS, 0), true), 0);
    ew_tap(ef_value_rect(&ewp_s.t, EWP_ROWS, 0));
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_NONE);
    /* POWER below it still opens its list. */
    ew_tap(ef_value_rect(&ewp_s.t, EWP_ROWS, 1));
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_POWER);
    esc_wire_pages.back();
    /* With a target the row opens the list of them. */
    esc_wire_panel_set_targets(k_t, 1u, true);
    bench_run(10u);
    ew_tap(ef_value_rect(&ewp_s.t, EWP_ROWS, 0));
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_TARGET);
    CHECK_EQ(ewp_s.t.ch_count, 1);
}

/* TARGET's list names the ports of the board; a name that moves under it, as
 * the carrier's version is read, closes it.  POWER's list names none. */
TEST_CASE(the_target_list_closes_as_a_ports_name_moves)
{
    static const esc_wire_target_t k_t[1] = { { LINK_EW_TARGET_PORT, 13u } };

    ui_board_set(OUTBIND_BOARD_RBMOD);
    rbmod_told();
    session_up(up_am_rig);
    esc_wire_panel_set_targets(k_t, 1u, true);
    bench_run(10u);
    ew_tap(ef_value_rect(&ewp_s.t, EWP_ROWS, 0));
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_TARGET);
    bench_run(100u);
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_TARGET);     /* it stays while none does */
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V1);
    rbmod_told();
    bench_run(20u);
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_NONE);
    ew_tap(ef_value_rect(&ewp_s.t, EWP_ROWS, 1));
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_POWER);
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
    rbmod_told();
    bench_run(20u);
    CHECK_EQ(ewp_s.t.ch_what, EF_CH_POWER);
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
}

/* A finger holds CONNECT while another taps POWER: the second neither takes the
 * press over nor ends it, and the hold goes through at 2s. */
TEST_CASE(a_second_finger_does_not_take_over_a_press)
{
    static const esc_wire_target_t k_t[] = { { .target = 2u, .gpio = 5u } };
    const touch_event_type_t k_tap[] = { TOUCH_EVENT_DOWN, TOUCH_EVENT_MOVE,
                                         TOUCH_EVENT_UP };

    session_up(up_am_rig);
    esc_wire_panel_set_targets(k_t, 1u, true);
    bench_run(10u);
    const gfx_rect_t hold = esc_wire_panel_hold_rect();
    const gfx_rect_t power = esc_wire_panel_value_rect(1);
    const touch_event_t first = {
        .type = TOUCH_EVENT_DOWN,
        .point = { .id = 1, .x = (int16_t)(hold.x + 20), .y = (int16_t)(hold.y + 20),
                   .strength = 40 },
    };

    esc_wire_pages.event(&first);
    CHECK(ewp_s.t.hold_down);
    bench_run(1000u);
    for (size_t i = 0u; i < sizeof(k_tap) / sizeof(k_tap[0]); ++i) {
        const touch_event_t second = {
            .type = k_tap[i],
            .point = { .id = 2, .x = (int16_t)(power.x + 20),
                       .y = (int16_t)(power.y + 20), .strength = 40 },
        };

        esc_wire_pages.event(&second);
        CHECK(esc_wire_pages.has_press(1u));
        CHECK(ewp_s.t.hold_down);
        CHECK_EQ(ewp_s.t.pressed, EF_P_HOLD);
        CHECK_EQ(ewp_s.t.ch_what, EF_CH_NONE);
    }
    CHECK_EQ(esc_wire_panel_stage(), ESC_STAGE_CONNECT);
    bench_run(1100u);
    CHECK(esc_wire_panel_stage() != ESC_STAGE_CONNECT);
}

int main(void)
{
    RUN(a_second_finger_does_not_take_over_a_press);
    RUN(every_button_of_connect_and_a_session_shows_its_press);
    RUN(a_dimmed_button_takes_the_press_and_does_not_light);
    RUN(every_button_of_a_stage_shows_its_press);
    RUN(every_button_of_a_page_and_a_list_shows_its_press);
    RUN(every_hold_fills_its_button_and_nothing_else);
    RUN(the_connect_hold_flashes_as_it_fires);
    RUN(the_target_row_with_no_target_takes_no_tap);
    RUN(the_target_list_closes_as_a_ports_name_moves);
    return test_summary("esc_wire_press");
}
