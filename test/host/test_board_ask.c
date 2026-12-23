/*
 * The question IS THE MODULE ON THE RBMOD CARRIER? (board_ask.h).
 *
 * Under test: the first link to a board-1 IOmcu on its normal image opens
 * it on OVERVIEW after BOARD_ASK_SETTLE_MS, and each condition alone keeps
 * it shut or takes it down unanswered: the link, the board, the logic
 * analyser image, the build check, the carried image, an update run, every
 * fact of the bench's idle gate, an alert, another screen, the guide.
 * FAULT 01 (LINK SILENT) alone does not.  NO, YES, X and the home tag; the
 * next start; ASK AGAIN from IOMCU; the band and STOP under it; the offer
 * that waits for it.  And the rule YES adds to fw_carrier.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include "board_ask.h"
#include "coproc_update_screen.h"
#include "fw_carrier.h"
#include "iomcu_screen.h"
#include "link_pages.h"
#include "screen_dim.h"
#include "settings.h"
#include "ui_text.h"

/** @brief A condition the rest of the case stands on: fail and return. */
#define REQUIRE(c)                                                            \
    do {                                                                      \
        if (!(c)) {                                                           \
            T_FAIL("required %s", #c);                                        \
            return;                                                           \
        }                                                                     \
    } while (0)

static board_ask_feed_t g_f;

/** @brief A bench whose every fact is idle. */
static shot_facts_t idle_facts(void)
{
    return (shot_facts_t){
        .link_known = true, .safe = true, .stop_served = true,
        .supply_off = true, .prog5v_off = true, .port_free = true,
        .no_session = true, .no_program_io = true, .no_motion = true,
        .no_test = true, .no_stick_run = true, .no_update = true,
        .no_fault = true, .no_lit_fault = true, .no_card_fault = true,
        .no_recording = true,
    };
}

/** @brief A start of the panel on OVERVIEW, the settings as stored; the
 *         generic board linked and checked, the bench idle. */
static void start(void)
{
    ui_router_init();
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_set_alert(NULL);
    const ui_bench_status_t st = { .link_up = true };
    ui_router_set_status(&st);
    const shot_facts_t idle = idle_facts();
    g_f = (board_ask_feed_t){
        .now_ms = 0xFFFFF000u,         /* the clock wraps on the way */
        .link_up = true, .board = FW_CARRIER_GENERIC_BOARD,
        .check = CU_CHECK_SAME, .carried = true,
        .idle = screen_dim_idle(&idle),
    };
}

/** @brief The first start: nothing stored. */
static void first_start(void)
{
    fresh();
    settings_set(SET_RBMOD_NONE, 0.0f);
    start();
}

/** @brief @p ms pass and one frame runs. */
static void after(uint32_t ms)
{
    g_f.now_ms += ms;
    board_ask_drive(&g_f);
}

/** @brief The link stands long enough for the question. */
static void settle(void)
{
    after(0u);
    after(BOARD_ASK_SETTLE_MS);
}

static bool asked(void) { return ui_router_current() == SCREEN_BOARD_ASK; }

static void press(board_ask_part_t part)
{
    const gfx_rect_t r = board_ask_part(part);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
}

/* ------------------------------------------------------------ it opens */

TEST_CASE(the_first_link_to_a_generic_board_asks_after_the_settle_time)
{
    first_start();
    after(0u);
    after(BOARD_ASK_SETTLE_MS - 1u);
    CHECK(!asked());
    after(1u);
    CHECK(asked());

    /* A build that differs is asked about as well. */
    first_start();
    g_f.check = CU_CHECK_DIFFERENT;
    settle();
    CHECK(asked());
}

TEST_CASE(another_iomcu_or_no_image_to_send_is_never_asked_about)
{
    static const uint16_t k_boards[] = { 0u, 2u, 3u, 4u, 0xFFFFu };
    for (size_t i = 0u; i < sizeof(k_boards) / sizeof(k_boards[0]); ++i) {
        first_start();
        g_f.board = k_boards[i];
        settle();
        CHECK(!asked());
        CHECK_EQ(board_ask_row(), BOARD_ASK_ROW_NONE);
        CHECK(!board_ask_holds_offer());
    }
    for (int i = 0; i < 4; ++i) {
        first_start();
        switch (i) {
        case 0: g_f.link_up = false; break;
        case 1: g_f.la_image = true; break;
        case 2: g_f.carried = false; break;
        default: g_f.update_run = true; break;
        }
        settle();
        CHECK(!asked());
        CHECK_EQ(board_ask_row(), BOARD_ASK_ROW_NONE);
        CHECK(!board_ask_holds_offer());
    }
    static const cu_check_t k_checks[] = {
        CU_CHECK_NONE, CU_CHECK_RUNNING, CU_CHECK_USB, CU_CHECK_FAILED,
        CU_CHECK_UPDATING, CU_CHECK_NO_BOARD, CU_CHECK_RBMOD,
    };
    for (size_t i = 0u; i < sizeof(k_checks) / sizeof(k_checks[0]); ++i) {
        first_start();
        g_f.check = k_checks[i];
        settle();
        CHECK(!asked());
    }
}

/** @brief Fact @p i of the gate turned off; false past the last one. */
static bool busy_fact(int i, shot_facts_t *f)
{
    bool *const k[] = {
        &f->link_known, &f->safe, &f->stop_served, &f->supply_off,
        &f->prog5v_off, &f->port_free, &f->no_session, &f->no_program_io,
        &f->no_motion, &f->no_test, &f->no_stick_run, &f->no_update,
        &f->no_lit_fault, &f->no_recording,
    };
    if (i >= (int)(sizeof(k) / sizeof(k[0]))) {
        return false;
    }
    *k[i] = false;
    if (k[i] == &f->no_lit_fault) {
        f->no_fault = false;       /* a FAULT bit other than 01 */
    }
    return true;
}

TEST_CASE(a_bench_that_is_not_idle_keeps_it_shut_and_takes_it_down)
{
    int n = 0;
    for (shot_facts_t f = idle_facts(); busy_fact(n, &f);
         f = idle_facts(), ++n) {
        first_start();
        g_f.idle = screen_dim_idle(&f);
        settle();
        CHECK(!asked());
        CHECK(!board_ask_ready());
        CHECK(!board_ask_holds_offer());
        g_f.idle = true;
        after(16u);
        CHECK(asked());
        g_f.idle = screen_dim_idle(&f);
        after(16u);
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        CHECK(!settings_get_bool(SET_RBMOD_NONE));
        g_f.idle = true;
        after(16u);
        CHECK(asked());                    /* it was not answered */
    }
    CHECK_EQ(n, 14);
    /* FAULT 01, which stands after a restart of the panel until the next
     * ARM, and a fault log line on its way keep nothing shut. */
    shot_facts_t f = idle_facts();
    f.no_fault = false;
    f.no_card_fault = false;
    CHECK(screen_dim_idle(&f));
}

TEST_CASE(a_link_lost_takes_it_down_and_the_next_one_asks_again)
{
    first_start();
    settle();
    REQUIRE(asked());
    g_f.link_up = false;
    after(16u);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    g_f.link_up = true;
    after(16u);
    CHECK(!asked());                       /* the settle time anew */
    after(BOARD_ASK_SETTLE_MS);
    CHECK(asked());
}

TEST_CASE(it_never_stands_over_an_alert)
{
    first_start();
    ui_router_set_alert("SOMETHING");
    settle();
    CHECK(!asked());
    CHECK(board_ask_holds_offer());        /* the alert passes: it waits */
    ui_router_set_alert(NULL);
    after(16u);
    REQUIRE(asked());
    ui_router_set_alert("SOMETHING ELSE");
    after(16u);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    CHECK_STR_EQ(ui_router_alert(), "SOMETHING ELSE");

    /* A notice and a success are no alert. */
    first_start();
    ui_router_set_notice("A HINT");
    settle();
    CHECK(asked());
    first_start();
    ui_router_set_success("DONE");
    settle();
    CHECK(asked());

    /* One that no time clears keeps the question shut and the offer free. */
    first_start();
    ui_router_hold_alert("NO TOUCH");
    settle();
    CHECK(!asked());
    CHECK(!board_ask_holds_offer());
    ui_router_hold_alert(NULL);
}

TEST_CASE(it_opens_on_overview_only_and_not_over_the_guide)
{
    first_start();
    ui_router_goto(SCREEN_MOTOR);
    settle();
    CHECK_EQ(ui_router_current(), SCREEN_MOTOR);
    ui_router_goto(SCREEN_IOMCU);          /* not asked for there */
    after(16u);
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
    ui_router_goto(SCREEN_OVERVIEW);
    const gfx_rect_t g = ui_band_guide_rect();
    tap(g.x + g.w / 2, g.y + g.h / 2);
    REQUIRE(ui_router_guide_open());
    after(16u);
    CHECK(!asked());
    tap(g.x + g.w / 2, g.y + g.h / 2);
    REQUIRE(!ui_router_guide_open());
    after(16u);
    CHECK(asked());
}

/* --------------------------------------------------------- the answers */

TEST_CASE(no_is_stored_and_ends_the_question_for_every_generic_board)
{
    first_start();
    settle();
    REQUIRE(asked());
    press(BOARD_ASK_NO);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    CHECK(settings_get_bool(SET_RBMOD_NONE));
    CHECK(settings_save_asked());
    CHECK(!board_ask_take_yes());
    CHECK_STR_EQ(ui_router_alert(), TR(BA_SAID_NO));
    CHECK(ui_router_alert_is_success());
    after(BOARD_ASK_SETTLE_MS);
    CHECK(!asked());
    CHECK_EQ(board_ask_row(), BOARD_ASK_ROW_NO);
    CHECK(!board_ask_holds_offer());

    /* The next start, and another module on it: board 1 is all the panel
     * reads of either. */
    start();
    settle();
    CHECK(!asked());
    g_f.link_up = false;
    after(16u);
    g_f.link_up = true;
    settle();
    CHECK(!asked());
    /* A carrier the panel sees by itself is offered its image all the
     * same. */
    g_f.check = CU_CHECK_RBMOD;
    after(16u);
    CHECK_EQ(board_ask_row(), BOARD_ASK_ROW_OFFERED);
}

TEST_CASE(yes_opens_updates_and_is_not_stored)
{
    first_start();
    settle();
    REQUIRE(asked());
    press(BOARD_ASK_YES);
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    CHECK(board_ask_take_yes());
    CHECK(!board_ask_take_yes());          /* once */
    CHECK(!settings_get_bool(SET_RBMOD_NONE));
    ui_router_goto(SCREEN_OVERVIEW);
    after(BOARD_ASK_SETTLE_MS);
    CHECK(!asked());                       /* answered in this session */
    CHECK_EQ(board_ask_row(), BOARD_ASK_ROW_OFFERED);
    CHECK(!board_ask_ready());

    /* Not installed: the next start asks again. */
    start();
    settle();
    CHECK(asked());
}

TEST_CASE(x_and_the_home_tag_close_it_until_the_next_start)
{
    for (int way = 0; way < 2; ++way) {
        first_start();
        settle();
        REQUIRE(asked());
        if (way == 0) {
            press(BOARD_ASK_CLOSE);
        } else {
            const gfx_rect_t h =
                ui_home_tag_rect(ui_router_title(SCREEN_BOARD_ASK));
            tap(h.x + h.w / 2, h.y + h.h / 2);
        }
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        CHECK(!settings_get_bool(SET_RBMOD_NONE));
        CHECK(!board_ask_take_yes());
        settle();
        CHECK(!asked());
        CHECK_EQ(board_ask_row(), BOARD_ASK_ROW_OPEN);
        start();
        settle();
        CHECK(asked());
    }
}

/* A press that slides off its control answers nothing; nor does a second
 * finger's release. */
TEST_CASE(only_a_tap_on_a_control_answers)
{
    first_start();
    settle();
    REQUIRE(asked());
    const gfx_rect_t no = board_ask_part(BOARD_ASK_NO);
    const gfx_rect_t yes = board_ask_part(BOARD_ASK_YES);
    const int y = UI_BAND_H + no.y + no.h / 2;
    touch(no.x + 20, y, TOUCH_EVENT_DOWN, 1);
    touch(yes.x + 20, y, TOUCH_EVENT_DOWN, 2);
    touch(yes.x + 20, y, TOUCH_EVENT_UP, 2);
    CHECK(asked());
    touch(no.x + 20, y - 100, TOUCH_EVENT_UP, 1);
    CHECK(asked());
    CHECK(!settings_get_bool(SET_RBMOD_NONE));
    tap(512, UI_BAND_H + 300);             /* between the controls */
    CHECK(asked());
}

TEST_CASE(stop_and_the_band_stay_live_under_it)
{
    first_start();
    settle();
    REQUIRE(asked());
    CHECK(ui_router_stop_live());
    CHECK(!ui_router_take_stop());
    touch(ui_band_stop_rect().x + 10, 30, TOUCH_EVENT_DOWN, 1);
    CHECK(ui_router_take_stop());          /* on the touch */
    touch(ui_band_stop_rect().x + 10, 30, TOUCH_EVENT_UP, 1);
    CHECK(!settings_get_bool(SET_RBMOD_NONE));
}

/* ------------------------------------------------------- SETUP > IOMCU */

/** @brief IOMCU with the row as panel_la_frame() hands it over. */
static void iomcu_row(void)
{
    iomcu_view_t v;
    memset(&v, 0, sizeof(v));
    v.link_up = true;
    v.carrier = (uint8_t)board_ask_row();
    v.carrier_ready = board_ask_ready();
    iomcu_screen_set_view(&v);
}

/** @brief ASK AGAIN tapped on IOMCU, its command served. */
static bool ask_again(void)
{
    ui_router_goto(SCREEN_IOMCU);
    after(16u);
    iomcu_row();
    const gfx_rect_t r = iomcu_screen_part(IOMCU_PART_CARRIER);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
    iomcu_cmd_t c;
    if (!iomcu_screen_take(&c) || c.op != IOMCU_CMD_CARRIER) {
        return false;
    }
    board_ask_again();
    after(16u);
    return true;
}

TEST_CASE(ask_again_opens_it_over_iomcu_and_returns_there)
{
    first_start();
    settings_set(SET_RBMOD_NONE, 1.0f);
    settle();
    REQUIRE(ask_again());
    REQUIRE(asked());
    press(BOARD_ASK_CLOSE);                /* the stored NO stays */
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
    CHECK(settings_get_bool(SET_RBMOD_NONE));
    after(16u);
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);

    REQUIRE(ask_again());
    REQUIRE(asked());
    press(BOARD_ASK_YES);
    CHECK(!settings_get_bool(SET_RBMOD_NONE));
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
}

TEST_CASE(ask_again_is_grey_while_the_bench_is_not_idle_and_gone_for_others)
{
    first_start();
    settings_set(SET_RBMOD_NONE, 1.0f);
    g_f.idle = false;
    settle();
    CHECK(!ask_again());
    CHECK(!asked());
    g_f.idle = true;
    g_f.board = 2u;
    after(16u);
    iomcu_row();
    CHECK(!iomcu_screen_ready(IOMCU_PART_CARRIER));
    CHECK(!ask_again());
}

/* ------------------------------------------------- the offer and the rule */

TEST_CASE(the_generic_offer_waits_for_the_answer)
{
    first_start();
    g_f.check = CU_CHECK_DIFFERENT;
    cu_driver_t d;
    memset(&d, 0, sizeof(d));
    cu_feed_t cu;
    memset(&cu, 0, sizeof(cu));
    cu.offered = true;
    cu.offer_gen = 1u;
    cu.have_image = true;
    cu.reachable = true;
    cu.check = CU_CHECK_DIFFERENT;
    cu_hand_t h;
    after(0u);
    cu.run_waits = board_ask_holds_offer();
    CHECK(cu.run_waits);
    coproc_update_drive(&d, &cu, false, &h);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    after(BOARD_ASK_SETTLE_MS);
    REQUIRE(asked());
    press(BOARD_ASK_NO);
    after(16u);
    cu.run_waits = board_ask_holds_offer();
    CHECK(!cu.run_waits);
    coproc_update_drive(&d, &cu, false, &h);
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    CHECK_EQ(h.starts, 0u);
}

TEST_CASE(yes_stands_for_both_signals_on_the_generic_image_alone)
{
    fw_carrier_facts_t f = { .board = FW_CARRIER_GENERIC_BOARD,
                             .sda = -1, .scl = -1, .pd_tx = -1,
                             .pd_rx = -1 };
    CHECK(!fw_carrier_generic_on_rbmod(&f));
    f.said = true;
    CHECK(fw_carrier_generic_on_rbmod(&f));
    f.la_image = true;
    CHECK(!fw_carrier_generic_on_rbmod(&f));
    f.la_image = false;
    for (uint16_t b = 2u; b <= 4u; ++b) {
        f.board = b;
        CHECK(!fw_carrier_generic_on_rbmod(&f));
    }
}

/* Every text inside its line, in both languages, drawn once a buffer. */
TEST_CASE(it_draws_in_both_languages)
{
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        first_start();
        ui_text_set_language((ui_lang_t)l);
        settle();
        CHECK(asked());
        CHECK(gfx_text_width(UI_FONT_HEAD, TR(BA_QUESTION), 1) <= 744);
        static const ui_text_id_t k_lines[] = {
            TX_BA_WHAT_1, TX_BA_WHAT_2, TX_BA_YES_DOES, TX_BA_NO_DOES,
            TX_BA_X_DOES,
        };
        for (size_t i = 0u; i < sizeof(k_lines) / sizeof(k_lines[0]); ++i) {
            CHECK(gfx_text_width(UI_FONT_BODY, ui_tr(k_lines[i]), 1) <= 812);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(the_first_link_to_a_generic_board_asks_after_the_settle_time);
    RUN(another_iomcu_or_no_image_to_send_is_never_asked_about);
    RUN(a_bench_that_is_not_idle_keeps_it_shut_and_takes_it_down);
    RUN(a_link_lost_takes_it_down_and_the_next_one_asks_again);
    RUN(it_never_stands_over_an_alert);
    RUN(it_opens_on_overview_only_and_not_over_the_guide);
    RUN(no_is_stored_and_ends_the_question_for_every_generic_board);
    RUN(yes_opens_updates_and_is_not_stored);
    RUN(x_and_the_home_tag_close_it_until_the_next_start);
    RUN(only_a_tap_on_a_control_answers);
    RUN(stop_and_the_band_stay_live_under_it);
    RUN(ask_again_opens_it_over_iomcu_and_returns_there);
    RUN(ask_again_is_grey_while_the_bench_is_not_idle_and_gone_for_others);
    RUN(the_generic_offer_waits_for_the_answer);
    RUN(yes_stands_for_both_signals_on_the_generic_image_alone);
    RUN(it_draws_in_both_languages);
    return test_summary("board_ask");
}
