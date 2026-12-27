/**
 * @file
 * @brief Programming for YGE ESCs on what the operator meets beside the
 *         straight way, on the bench of yge_panel_rig.h: a card that answers
 *         late, under an open keypad, under a write or after the write was
 *         given up; a file list with pages; settings that were not read, and a
 *         table that is read-only, as IDENTITY says them; the current limit
 *         typed; more changes than LEAVE's page has lines; ENTER AGAIN,
 *         SWITCHED and BY HAND, and a STOP that comes and goes under its hold;
 *         a button or a row that goes while a finger is on it; and what BACK
 *         says where it cannot leave.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>

#include "yge_panel_rig.h"

#include "link_pages_yge.h"
#include "openyge_file.h"
#include "ui_theme.h"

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
    yge_pages.render(&g_cv);
}

/**
 * @brief Whether the canvas has a line of text: its cells cleared to what is
 *        beside them and written anew, they change no pixel.
 * @param x   Its left.
 * @param y   Its top.
 * @param s   The text.
 * @param col Its colour.
 * @return true when it stands there.
 */
static bool stands(int x, int y, const char *s, ui_color_id_t col)
{
    memcpy(g_was, g_fb, (size_t)W * H * sizeof(*g_fb));
    gfx_fill_rect(&g_cv, x, y, gfx_text_cells(s) * 10, 20,
                  g_fb[(size_t)y * W + (size_t)x - 1u]);
    ef_line(&g_cv, x, y, s, col);
    const bool same = memcmp(g_was, g_fb, (size_t)W * H * sizeof(*g_fb)) == 0;

    memcpy(g_fb, g_was, (size_t)W * H * sizeof(*g_fb));
    return same;
}

/** @brief Line @p i of IDENTITY reads @p s. */
static bool identity_says(int i, const char *s, ui_color_id_t col)
{
    return stands(k_yg_area.x + 20, k_yg_area.y + EF_ROW_DY + 6 + i * EF_LINE_H, s, col);
}

/** @brief The bench run until no flow is out. */
static void settle(void)
{
    for (int i = 0; i < 8000 && prog_slot_busy(&yge_panel_model()->s); ++i) {
        bench_run(5u);
    }
    bench_run(300u);
}

/** @brief A finger's event at the middle of @p r. */
static void touch(touch_event_type_t type, gfx_rect_t r)
{
    const touch_event_t e = { .type = type,
                              .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                         .y = (int16_t)(r.y + r.h / 2), .strength = 40 } };

    yge_pages.event(&e);
}

/** @brief The BEC row on MODE & BEC set to 8.0V. */
static void bec_to_8v(void)
{
    yg_tap(yge_panel_value_rect(row_named(1, "BEC VOLTAGE")));
    kp_type("8");
}

/** @brief Every request but the ones waiting answered: the card is quick again. */
static void card_answers(void)
{
    g_card_wait = false;
    bench_run(20u);
}

/**
 * @brief A settings file on the card, of the ESC as read.
 * @param at   Its place on the card.
 * @param name Its name.
 * @param bec  Its BEC voltage, in 0.1V.
 */
static void file_put(int at, const char *name, uint16_t bec)
{
    uint16_t t[OPENYGE_MAX_PARAMS];

    memcpy(t, sim.table, sizeof(t));
    t[OY_I_BEC] = bec;
    const size_t n = oy_file_format(t, 32u, g_texts[at], sizeof(g_texts[at]) - 1u);

    CHECK(n > 0u);
    g_texts[at][n] = '\0';
    snprintf(g_names[at], sizeof(g_names[at]), "%s", name);
}

/* A write with the card silent, given up by ABORT or by its 10s: the card's
 * answer then says the backup is there, and not that a write goes on. */
TEST_CASE(a_backup_saved_after_its_write_was_given_up_says_no_writing)
{
    for (int by_abort = 0; by_abort < 2; ++by_abort) {
        session_up();
        connected();
        bec_to_8v();
        g_card_wait = true;
        yg_hold_ms(2100u);
        CHECK(yge_panel_card_take(&g_req));      /* the card's task has it */
        CHECK_EQ(yge_panel_stage(), ESC_STAGE_RUNNING);
        if (by_abort != 0) {
            touch(TOUCH_EVENT_DOWN, yge_panel_action_rect(0));
            touch(TOUCH_EVENT_UP, yge_panel_action_rect(0));
        } else {
            bench_run(YGE_PROG_CARD_WAIT_MS);
        }
        settle();
        CHECK(!yge_prog_card_waits(yge_panel_model()));
        yge_card_run(&k_yg_io, &g_req, &g_done);
        yge_panel_card_done(&g_done);
        CHECK_STR_EQ(yge_panel_message(), "Backup saved as YGE001-5712.");
        settle();
        CHECK_EQ(commands_of(LINK_YGE_OP_WRITE), 0);
        CHECK_EQ(sim.table[OY_I_BEC], 74u);
    }
}

/* With the write still waiting the same answer says that it goes on. */
TEST_CASE(a_backup_saved_for_a_write_says_it_goes_on)
{
    session_up();
    connected();
    bec_to_8v();
    g_card_wait = true;
    yg_hold_ms(2100u);
    CHECK(yge_panel_card_take(&g_req));
    yge_card_run(&k_yg_io, &g_req, &g_done);
    yge_panel_card_done(&g_done);
    CHECK_STR_EQ(yge_panel_message(), "Backup saved as YGE001-5712. Writing.");
    settle();
    CHECK_EQ(sim.table[OY_I_BEC], 80u);
}

/* 13 files: 11 and NEXT FILES, then the other 2; the one tapped there is the
 * one loaded. */
TEST_CASE(the_file_list_has_pages_and_loads_from_the_second)
{
    char name[24];

    session_up();
    connected();
    for (int i = 0; i < 13; ++i) {
        snprintf(name, sizeof(name), "YGE%03d-5712.TXT", i + 1);
        file_put(i, name, (uint16_t)(60 + i));
    }
    g_card_files = 13;
    yg_tap(yge_panel_action_rect(1));
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_FILES);
    CHECK(yge_panel_choice_label(11) != NULL);
    CHECK_STR_EQ(yge_panel_choice_label(11), "NEXT FILES");
    CHECK(yge_panel_choice_label(12) == NULL);
    snprintf(name, sizeof(name), "%s", yge_panel_choice_label(0));
    choose("NEXT FILES");
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_FILES);
    CHECK(yge_panel_choice_label(1) != NULL);
    CHECK(yge_panel_choice_label(2) == NULL);
    CHECK(strcmp(yge_panel_choice_label(1), name) != 0);
    /* The voltage in the file names it: 60 and its number from 0. */
    const int number = atoi(yge_panel_choice_label(1) + 3);

    yg_tap(yge_panel_choice_rect(1));
    bench_run(10u);
    CHECK_EQ(ygp_s.draft[OY_I_BEC], 59 + number);
    CHECK_EQ(yge_panel_changed(), 1);
    /* FILES starts at the first page again. */
    yg_tap(yge_panel_action_rect(1));
    CHECK_STR_EQ(yge_panel_choice_label(0), name);
}

/* The list comes while a number is typed: the keypad stays, and the note says
 * to try again.  Until it comes a second FILES asks nothing. */
TEST_CASE(a_list_that_comes_under_the_keypad_stays_out)
{
    session_up();
    connected();
    file_put(0, "YGE001-5712.TXT", 80u);
    g_card_files = 1;
    g_card_wait = true;
    yg_tap(yge_panel_action_rect(1));
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_NONE);
    yg_tap(yge_panel_action_rect(1));
    CHECK_STR_EQ(yge_panel_message(), "The card is busy. Try again.");
    yg_tap(yge_panel_value_rect(row_named(1, "BEC VOLTAGE")));
    CHECK(yge_panel_keypad()->open);
    card_answers();
    CHECK(yge_panel_keypad()->open);
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_NONE);
    CHECK_EQ(g_card_requests, 1);
    CHECK_STR_EQ(yge_panel_message(),
                 "The card answered too late, nothing was loaded. Try again.");
}

/* A file loaded late, under the keypad, or not at all: the draft stays. */
TEST_CASE(a_file_that_comes_late_or_not_at_all_leaves_the_draft)
{
    session_up();
    connected();
    file_put(0, "YGE001-5712.TXT", 80u);
    g_card_files = 1;
    yg_tap(yge_panel_action_rect(1));
    g_card_wait = true;
    yg_tap(yge_panel_choice_rect(0));
    yg_tap(yge_panel_value_rect(row_named(1, "BEC VOLTAGE")));
    card_answers();
    CHECK_EQ(yge_panel_changed(), 0);
    CHECK(yge_panel_keypad()->open);
    CHECK_STR_EQ(yge_panel_message(),
                 "The card answered too late, nothing was loaded. Try again.");
    yg_tap(ui_keypad_key_rect(yge_panel_keypad(), UI_KEY_CANCEL));
    /* The card pulled between the list and the tap. */
    yg_tap(yge_panel_action_rect(1));
    g_card_in = false;
    yg_tap(yge_panel_choice_rect(0));
    bench_run(10u);
    CHECK_EQ(yge_panel_changed(), 0);
    CHECK_STR_EQ(yge_panel_message(), "No card: insert one.");
    /* A file that is none of the bench's. */
    g_card_in = true;
    snprintf(g_texts[0], sizeof(g_texts[0]), "holiday photos\n");
    yg_tap(yge_panel_action_rect(1));
    yg_tap(yge_panel_choice_rect(0));
    bench_run(10u);
    CHECK_EQ(yge_panel_changed(), 0);
    CHECK(strstr(yge_panel_message(), "This is no YGE file") != NULL);
}

/* FILES with a slow card, then WRITE held: the backup waits for the list's
 * answer and nothing is written before it is saved. */
TEST_CASE(a_write_held_while_the_list_is_out_saves_its_backup_after_it)
{
    session_up();
    connected();
    bec_to_8v();
    g_card_wait = true;
    yg_tap(yge_panel_action_rect(1));
    yg_hold_ms(2100u);
    bench_run(200u);
    CHECK_EQ(commands_of(LINK_YGE_OP_WRITE), 0);
    CHECK_EQ(ygp_s.card.op, (uint8_t)YGE_CARD_LIST);
    card_answers();
    settle();
    CHECK_EQ(g_card_requests, 2);
    CHECK_EQ(g_card_files, 1);
    CHECK_EQ(sim.table[OY_I_BEC], 80u);
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_NONE);
    CHECK_STR_EQ(yge_panel_message(), "Written and read back.");
}

/* The ESC taken over and its READ not taken: IDENTITY says so, no field and no
 * WRITE stand there, a file is refused, and READ AGAIN reads. */
TEST_CASE(settings_that_were_not_read_say_so_and_read_again_reads)
{
    session_up();
    file_put(0, "YGE001-5712.TXT", 80u);
    g_card_files = 1;
    yg_hold_ms(2100u);
    for (int i = 0; i < 6000 && commands_of(LINK_YGE_OP_ENTER) == 0; ++i) {
        bench_run(5u);
    }
    g_nack_cmd = 1000;
    settle();
    g_nack_cmd = 0;
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_SESSION);
    tab(0);
    draw();
    CHECK(identity_says(0, "No settings read: tap READ AGAIN.", UI_C_WARN));
    CHECK_EQ(yge_panel_hold_rect().w, 0);
    tab(1);
    CHECK(yge_panel_row_name(0) == NULL);
    yg_tap(yge_panel_action_rect(1));
    yg_tap(yge_panel_choice_rect(0));
    bench_run(10u);
    CHECK_STR_EQ(yge_panel_message(),
                 "The settings were not read completely: tap READ AGAIN first.");
    CHECK_EQ(yge_panel_changed(), 0);
    yg_tap(yge_panel_action_rect(0));
    settle();
    CHECK_STR_EQ(yge_panel_row_name(0), "ESC MODE");
    tab(0);
    draw();
    CHECK(identity_says(0, "ESC TYPE 165 HVT (5712)", UI_C_TEXT));
    CHECK(identity_says(3, "PARAMETERS 32", UI_C_TEXT));
    CHECK(!identity_says(0, "No settings read: tap READ AGAIN.", UI_C_WARN));
}

/* A table that is not written: READ ONLY and why, for each reason. */
TEST_CASE(identity_names_why_a_table_is_read_only)
{
    for (int k = 0; k < 2; ++k) {
        session_up();
        if (k == 0) {
            sim.table[OY_I_FW_LO] = (uint16_t)(103546u & 0xFFFFu);
            sim.table[OY_I_FW_HI] = (uint16_t)(103546u >> 16);
        } else {
            sim.table[0] = 30u;
            sim.cycle = 30u;
            sim.table[OY_I_TYPE] = 1234u;
        }
        connected();
        CHECK_EQ(ygp_s.t.tabs.selected, 0);
        draw();
        /* Under four lines and 12px, below its title: 34px. */
        CHECK(stands(k_yg_area.x + 20,
                     k_yg_area.y + EF_ROW_DY + 6 + 4 * EF_LINE_H + 12 + 34,
                     k == 0 ? "firmware below V1.03547." : "the parameter count is not 32.",
                     UI_C_WARN));
        /* A type the bench has no name for stands by its number. */
        CHECK(identity_says(0, k == 0 ? "ESC TYPE 165 HVT (5712)" : "ESC TYPE 1234",
                            UI_C_TEXT));
        CHECK_EQ(yge_panel_hold_rect().w, 0);
    }
}

/* The limit typed on CONNECT is the one the supply takes; one above SUPPLY's
 * own stays on the keypad. */
TEST_CASE(the_current_limit_typed_is_the_one_sent)
{
    session_up();
    yg_tap(yge_panel_value_rect(YGP_C_AMP));
    CHECK(yge_panel_keypad()->open);
    kp_type("99");
    CHECK(yge_panel_keypad()->open);
    yg_tap(ui_keypad_key_rect(yge_panel_keypad(), UI_KEY_CANCEL));
    CHECK_EQ(ygp_s.t.ma, 1000u);
    yg_tap(yge_panel_value_rect(YGP_C_AMP));
    kp_type("1.5");
    CHECK(!yge_panel_keypad()->open);
    /* SUPPLY moving after it changes neither value of the page. */
    supply_screen_put(5.0f, 0.5f);
    bench_run(5u);
    connected();
    CHECK_EQ(g.on_ma, 1500u);
    CHECK_EQ(g.on_mv, 7400u);
}

/* 13 fields changed and LEAVE: the count says 13, the page lists as many as
 * it has lines, and STAY keeps every edit. */
TEST_CASE(leave_counts_more_changes_than_its_page_lists)
{
    static const struct {
        int tab;
        const char *row;
        const char *to;
    } k_list[] = {
        { 1, "ESC MODE", "AIRPLANE" },        { 1, "DIRECTION", "REVERSED" },
        { 2, "CUT-OFF HANDLING", "OFF" },     { 2, "CUT-OFF VOLTAGE", "3.4V" },
        { 3, "MOTOR TIMING", "18°" },         { 3, "THROTTLE RESPONSE", "FAST" },
        { 3, "ACTIVE FREEWHEEL", "ALWAYS" },
    }, k_type[] = {
        { 1, "BEC VOLTAGE", "8" },            { 3, "START POWER MIN", "7" },
        { 3, "START POWER MAX", "21" },       { 4, "GOV P GAIN", "6" },
        { 4, "GOV I GAIN", "6" },             { 5, "STICK ZERO", "1000" },
    };
    int lines = 0;

    session_up();
    connected();
    for (size_t i = 0u; i < sizeof(k_list) / sizeof(k_list[0]); ++i) {
        yg_tap(yge_panel_value_rect(row_named(k_list[i].tab, k_list[i].row)));
        choose(k_list[i].to);
    }
    for (size_t i = 0u; i < sizeof(k_type) / sizeof(k_type[0]); ++i) {
        yg_tap(yge_panel_value_rect(row_named(k_type[i].tab, k_type[i].row)));
        kp_type(k_type[i].to);
    }
    CHECK_EQ(yge_panel_changed(), 13);
    yg_tap(yge_panel_action_rect(3));
    CHECK_STR_EQ(yge_panel_page_line(0), "13 edits are not written and are lost:");
    CHECK_STR_EQ(yge_panel_page_line(1), "ESC MODE: HELI GOV -> AIRPLANE");
    while (yge_panel_page_line(lines) != NULL) {
        ++lines;
    }
    CHECK_EQ(lines, YGP_PAGE_LINES);
    yg_tap(yge_panel_cancel_rect());
    CHECK_EQ(yge_panel_changed(), 13);
}

/* A STOP that comes and goes between two frames of the hold on ENTER AGAIN:
 * the button is gone, and the finger still on it switches nothing on. */
TEST_CASE(a_stop_that_came_and_went_under_enter_again_sends_nothing)
{
    session_up();
    ygp_s.boot_ms = 20000u;
    yg_hold_ms(2100u);
    bench_run(500u);
    touch(TOUCH_EVENT_DOWN, yge_panel_action_rect(0));
    touch(TOUCH_EVENT_UP, yge_panel_action_rect(0));
    settle();
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_PIN_HELD);
    const gfx_rect_t hold = yge_panel_hold_rect();
    const int before = g_commands;
    const int ons = g.ons;

    CHECK(hold.w > 0);
    touch(TOUCH_EVENT_DOWN, hold);
    yge_pages.tick(1.0f);
    g_stopped = true;
    feed_now();
    g_stopped = false;
    feed_now();
    CHECK_EQ(yge_panel_hold_rect().w, 0);
    for (int i = 0; i < 6; ++i) {
        yge_pages.tick(0.25f);
    }
    touch(TOUCH_EVENT_UP, hold);
    settle();
    CHECK_EQ(g_commands, before);
    CHECK_EQ(g.ons, ons);
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_PIN_HELD);
    /* What is left says why, and PIN BACK is the way on. */
    draw();
    CHECK(stands(k_yg_area.x + 40, k_yg_area.y + 90 + 50 + EF_LINE_H,
                 ef_held_line(&ygp_s.t), UI_C_WARN));
    yg_tap(yge_panel_action_rect(2));
    settle();
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_CONNECT);
    CHECK(yge_panel_hold_rect().w > 0);
}

/* A finger that slides off CONNECT, or off a button, lets go of it: what it
 * was on does nothing. */
TEST_CASE(a_finger_that_slides_off_does_nothing)
{
    session_up();
    const gfx_rect_t hold = yge_panel_hold_rect();
    const gfx_rect_t beside = { hold.x, (int16_t)(hold.y - 80), 20, 20 };

    touch(TOUCH_EVENT_DOWN, hold);
    yge_pages.tick(1.0f);
    touch(TOUCH_EVENT_MOVE, hold);
    CHECK(yge_pages.has_press(1u));
    touch(TOUCH_EVENT_MOVE, beside);
    CHECK(!yge_pages.has_press(1u));
    bench_run(2500u);
    touch(TOUCH_EVENT_UP, beside);
    CHECK_EQ(g_commands, 0);
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_CONNECT);
    /* POWER's row pressed, let go beside it: no list. */
    touch(TOUCH_EVENT_DOWN, yge_panel_value_rect(YGP_C_POWER));
    touch(TOUCH_EVENT_MOVE, beside);
    touch(TOUCH_EVENT_UP, beside);
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_NONE);
    CHECK(!yge_pages.has_press(1u));
}

/* BACK while the pin is held names the button that lets it go; on CONNECT it
 * leaves; the host's leave keeps a held session open. */
TEST_CASE(back_names_the_way_out_of_each_stage)
{
    session_up();
    CHECK_EQ(yge_pages.pin(), (uint8_t)PROG_REG_NO_PIN);
    ygp_s.boot_ms = 20000u;
    yg_hold_ms(2100u);
    bench_run(500u);
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_ENTERING);
    yge_pages.back();
    CHECK_STR_EQ(yge_panel_message(), "The session holds the pin. First: ABORT.");
    CHECK(yge_pages.is_open());
    touch(TOUCH_EVENT_DOWN, yge_panel_action_rect(0));
    touch(TOUCH_EVENT_UP, yge_panel_action_rect(0));
    settle();
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_PIN_HELD);
    yg_tap(yge_panel_back_rect());
    CHECK_STR_EQ(yge_panel_message(), "The session holds the pin. First: PIN BACK.");
    yge_pages.leave();
    CHECK(yge_pages.is_open());
    CHECK(yge_pages.holds_port());
    yg_tap(yge_panel_action_rect(2));
    settle();
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_CONNECT);
    yg_tap(yge_panel_back_rect());
    CHECK(!yge_pages.is_open());
    /* Closed, it takes no press. */
    touch(TOUCH_EVENT_DOWN, yge_panel_hold_rect());
    CHECK(!yge_pages.has_press(1u));
}

/** @brief The page's flags changed by a feed the bench does not make. */
static void flags_become(uint16_t flags)
{
    g_f.rd.flags = flags;
    yge_panel_feed(&g_f);
}

/* CLEAR STOP under a finger as the panel's STOP comes, and a row as the table
 * turns read-only: the release does nothing. */
TEST_CASE(what_goes_under_the_finger_does_nothing)
{
    session_up();
    connected();
    page_req_stop(&g_l.req);
    settle();
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_STOPPED);
    const int before = g_commands;

    touch(TOUCH_EVENT_DOWN, yge_panel_action_rect(0));
    CHECK(yge_pages.has_press(1u));
    g_stopped = true;
    bench_run(5u);
    touch(TOUCH_EVENT_UP, yge_panel_action_rect(0));
    settle();
    CHECK_EQ(g_commands, before);
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_STOPPED);

    session_up();
    connected();
    const gfx_rect_t row = yge_panel_value_rect(row_named(1, "BEC VOLTAGE"));

    touch(TOUCH_EVENT_DOWN, row);
    CHECK(yge_pages.has_press(1u));
    flags_become((uint16_t)(g_f.rd.flags & (uint16_t)~LINK_YP_F_WRITABLE));
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_SESSION);
    touch(TOUCH_EVENT_UP, row);
    CHECK(!yge_panel_keypad()->open);
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_NONE);
}

/* A press beside what a list, a page or a stage offers changes nothing. */
TEST_CASE(a_press_beside_what_is_offered_changes_nothing)
{
    const gfx_rect_t lines = { 200, (int16_t)(k_yg_area.y + 200), 20, 20 };

    session_up();
    yg_tap(yge_panel_value_rect(YGP_C_POWER));
    const gfx_rect_t last = yge_panel_choice_rect(1);
    const gfx_rect_t under = { last.x, (int16_t)(last.y + 2 * last.h), 20, 20 };

    yg_tap(under);
    CHECK_EQ(ygp_s.t.ch_what, EF_CH_POWER);
    CHECK(!yge_panel_by_hand());
    yg_tap(yge_panel_cancel_rect());
    connected();
    bec_to_8v();
    yg_tap(yge_panel_action_rect(3));
    CHECK_EQ(yge_panel_page(), EF_PAGE_LEAVE);
    yg_tap(lines);
    CHECK_EQ(yge_panel_page(), EF_PAGE_LEAVE);
    /* BACK closes the page and keeps the session and its edit. */
    yge_pages.back();
    CHECK_EQ(yge_panel_page(), EF_PAGE_NONE);
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_SESSION);
    CHECK_EQ(yge_panel_changed(), 1);
}

/* An ESC whose BEC goes to 12V takes 12.0V, and no more. */
TEST_CASE(a_bec_up_to_12v_takes_12v)
{
    session_up();
    sim.table[OY_I_FLAGS] = OY_FLAG_BEC12V;
    connected();
    const int b = row_named(1, "BEC VOLTAGE");

    yg_tap(yge_panel_value_rect(b));
    kp_type("12.1");
    CHECK(yge_panel_keypad()->open);
    yg_tap(ui_keypad_key_rect(yge_panel_keypad(), UI_KEY_CANCEL));
    yg_tap(yge_panel_value_rect(b));
    kp_type("12");
    CHECK_STR_EQ(yge_panel_row_value(b), "12.0V");
    yg_hold_ms(2100u);
    settle();
    CHECK_EQ(sim.table[OY_I_BEC], 120u);
}

/* The console holds the pin of port 3: the page names that port, not the one
 * chosen on it, and the host is told its GPIO. */
TEST_CASE(another_writers_port_is_the_one_named)
{
    char s[40];

    session_up();
    open_port(2u);
    bench_run(600u);
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_OTHER);
    CHECK(!yge_panel_target_text(s, sizeof(s)));
    CHECK_STR_EQ(s, "GPIO 15 PROG PORT 3");
    CHECK_EQ(yge_pages.pin(), 15u);
    yge_pages.back();
    CHECK_STR_EQ(yge_panel_message(), "The session holds the pin. First: RELEASE PIN.");
}

/** @brief An entry given up by ABORT: the pin held, nothing latched. */
static void aborted(void)
{
    for (int i = 0; i < 400 && !ef_stage_aborts(yge_panel_stage()); ++i) {
        bench_run(5u);
    }
    bench_run(300u);
    touch(TOUCH_EVENT_DOWN, yge_panel_action_rect(0));
    touch(TOUCH_EVENT_UP, yge_panel_action_rect(0));
    settle();
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_PIN_HELD);
}

/* ENTER AGAIN after an ABORT: let go early it sends nothing, held 2s it goes on
 * to a session on the pin held, with the values the page shows. */
TEST_CASE(enter_again_is_a_hold_and_goes_on_to_a_session)
{
    session_up();
    ygp_s.boot_ms = 20000u;
    yg_hold_ms(2100u);
    aborted();
    ygp_s.boot_ms = (uint16_t)OY_BOOT_MS_MIN;
    const int enters = commands_of(LINK_YGE_OP_ENTER);
    const int ons = g.ons;

    yg_hold_ms(1900u);
    settle();
    CHECK_EQ(commands_of(LINK_YGE_OP_ENTER), enters);
    CHECK_EQ(g.ons, ons);
    connected();
    CHECK_EQ(commands_of(LINK_YGE_OP_ENTER), enters + 1);
    CHECK_EQ(commands_of(LINK_YGE_OP_OPEN), 1);
    CHECK_EQ(g.on_mv, 7400u);
    CHECK_STR_EQ(yge_panel_message(), "Read complete.");
}

/* BY HAND given up and entered again: it waits for the battery anew, and this
 * bench switches nothing on. */
TEST_CASE(enter_again_by_hand_waits_for_the_battery_anew)
{
    session_up();
    yg_tap(yge_panel_value_rect(YGP_C_POWER));
    choose("BY HAND");
    yg_hold_ms(2100u);
    aborted();
    CHECK(yge_panel_by_hand());
    yg_hold_ms(2100u);
    for (int i = 0; i < 400 && yge_panel_stage() != ESC_STAGE_HAND; ++i) {
        bench_run(5u);
    }
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_HAND);
    CHECK(yge_panel_by_hand());
    CHECK_EQ(g.ons, 0);
}

/* A supply latched off refuses the ENTER: no second ENTER is offered, PIN BACK
 * is the way on. */
TEST_CASE(a_latched_supply_offers_pin_back_only)
{
    session_up();
    g.v.latched = true;
    yg_hold_ms(2100u);
    settle();
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_PIN_HELD);
    CHECK_EQ(prog_slot_message(&yge_panel_model()->s, NULL), PROG_MSG_REFUSED);
    CHECK_EQ(yge_panel_hold_rect().w, 0);
    CHECK_EQ(g.ons, 0);
    yg_tap(yge_panel_action_rect(2));
    settle();
    CHECK_EQ(yge_panel_stage(), ESC_STAGE_CONNECT);
}

/* The bench is ARMED as CONNECT's hold ends, with no frame between: the reason
 * stands there and no port is asked for. */
TEST_CASE(a_reason_at_the_end_of_connects_hold_sends_nothing)
{
    session_up();
    ygp_s.prog.f.armed = true;
    ygp_hold_apply();
    CHECK_STR_EQ(yge_panel_message(), "The bench is ARMED: DISARM first.");
    ygp_s.prog.f.armed = false;
    bench_run(500u);
    CHECK_EQ(g_commands, 0);
    CHECK_EQ(g.ons, 0);
}

int main(void)
{
    RUN(a_backup_saved_after_its_write_was_given_up_says_no_writing);
    RUN(a_backup_saved_for_a_write_says_it_goes_on);
    RUN(the_file_list_has_pages_and_loads_from_the_second);
    RUN(a_list_that_comes_under_the_keypad_stays_out);
    RUN(a_file_that_comes_late_or_not_at_all_leaves_the_draft);
    RUN(a_write_held_while_the_list_is_out_saves_its_backup_after_it);
    RUN(settings_that_were_not_read_say_so_and_read_again_reads);
    RUN(identity_names_why_a_table_is_read_only);
    RUN(the_current_limit_typed_is_the_one_sent);
    RUN(leave_counts_more_changes_than_its_page_lists);
    RUN(a_stop_that_came_and_went_under_enter_again_sends_nothing);
    RUN(a_finger_that_slides_off_does_nothing);
    RUN(back_names_the_way_out_of_each_stage);
    RUN(what_goes_under_the_finger_does_nothing);
    RUN(a_press_beside_what_is_offered_changes_nothing);
    RUN(a_bec_up_to_12v_takes_12v);
    RUN(another_writers_port_is_the_one_named);
    RUN(enter_again_is_a_hold_and_goes_on_to_a_session);
    RUN(enter_again_by_hand_waits_for_the_battery_anew);
    RUN(a_latched_supply_offers_pin_back_only);
    RUN(a_reason_at_the_end_of_connects_hold_sends_nothing);
    free(g_fb);
    free(g_was);
    return test_summary("yge_panel_walk");
}
