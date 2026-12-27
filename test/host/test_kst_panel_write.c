/**
 * @file test_kst_panel_write.c
 * @brief The programmer overlay's write: WRITE n VALUES' 2s hold, the card,
 * the working line, an abort, a lost link, the record of an interrupted
 * write and LEAVE with unwritten edits.
 *
 * Cases:
 * - a_write_takes_a_2s_hold_and_a_tap_shows_the_hint
 * - a_write_the_session_refuses_says_why_at_the_press
 * - writes_hold_fills_through_its_own_revision
 * - writes_hold_flashes_as_it_fires
 * - with_a_card_the_values_before_the_write_go_to_it_first
 * - a_card_that_takes_no_file_stops_the_write
 * - the_gate_shut_while_the_journal_is_written_stops_the_write
 * - a_write_the_servo_does_not_take_names_the_register
 * - the_working_line_says_planning_while_the_port_plans
 * - the_working_line_counts_the_frames
 * - port_is_abort_while_an_operation_runs
 * - stop_aborts_a_write_and_the_servo_must_be_read
 * - a_link_lost_in_a_write_leaves_a_servo_nobody_should_use
 * - the_record_of_an_interrupted_write_is_discarded_only_by_its_entry
 * - a_restore_from_the_record_that_is_cancelled_leaves_no_value_pending
 * - a_coprocessor_that_restarts_ends_the_session_and_says_so
 * - an_open_page_goes_when_the_link_goes
 * - a_servo_that_fails_the_fingerprint_is_shown_and_never_written
 * - leave_with_edits_lists_them_and_back_keeps_them
 * - leave_with_edits_held_drops_them_unwritten
 * - leave_without_edits_is_the_page_it_was
 * - one_press_at_a_time_and_a_lost_touch_stream_drops_it
 * - leaving_the_screen_closes_the_pages_and_keeps_the_port
 * - the_revision_moves_with_what_is_shown_and_rests_with_it
 * - a_warning_pages_hold_flashes_as_it_fires
 *
 * SPDX-License-Identifier: MIT
 */

#include "kst_panel_screen_rig.h"
#include "hold_flash.h"
#include "splash_screen.h"
#include "link_pages_kst.h"

/* ------------------------------------------------------------ the write */

/* The band live, so a hold's hint shows (ui_hold_end()). */
static void band_live(void)
{
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_SUPPLY);
    ui_router_set_alert(NULL);
}

/* The text the band shows, "" for none. */
static const char *band(void)
{
    return ui_router_alert() != NULL ? ui_router_alert() : "";
}

/* WRITE n VALUES has no switch before it and no page after it: a tap
 * shows the hold's hint and writes nothing, a release before 2s writes
 * nothing, and 2s of contact writes. */
TEST_CASE(a_write_takes_a_2s_hold_and_a_tap_shows_the_hint)
{
    band_live();
    fresh();
    connected();
    /* No changes: the button takes no press. */
    CHECK(!kst_panel_row_live(PG_SERVO, 3, 1));
    hold_write();
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_EQ(msg(), KST_PROG_MSG_READ);
    rig_frames(50);
    CHECK_EQ(g_rig.sim.n_writes, 0);
    edits();
    CHECK(kst_panel_row_live(PG_SERVO, 3, 1));
    CHECK_STR_EQ(kst_panel_label(PG_SERVO, 3, 0), TR(KP_RESTORE));
    /* A tap: the hint, no page, no write, the gate shut. */
    tap(val(PG_SERVO, 3, 1));
    ticks(0.1f);
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_STR_EQ(band(), TR(HOLD_HINT_WRITE));
    rig_frames(50);
    CHECK_EQ(g_rig.sim.n_writes, 0);
    CHECK(!kst_prog_write_enabled(M));
    /* 1.9s and let go: the same. */
    ui_router_set_alert(NULL);
    press_write(1.9f);
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_STR_EQ(band(), TR(HOLD_HINT_WRITE));
    rig_frames(50);
    CHECK_EQ(g_rig.starts, 2);
    CHECK_EQ(g_rig.sim.n_writes, 0);
    CHECK_EQ(kst_prog_changes(M), 3);
    /* 1s, then the finger slides off: nothing, and no hint. */
    ui_router_set_alert(NULL);
    {
        const gfx_rect_t r = val(PG_SERVO, 3, 1);

        ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
        ticks(1.0f);
        ev(r.x - 20, cy(r), TOUCH_EVENT_MOVE, 1);
        ticks(1.5f);
        ev(r.x - 20, cy(r), TOUCH_EVENT_UP, 1);
    }
    rig_frames(50);
    CHECK_EQ(g_rig.sim.n_writes, 0);
    CHECK_STR_EQ(band(), "");
    /* 2s: the write, with no page between. */
    hold_write();
    CHECK_EQ(kst_panel_editor(), 0);
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
    CHECK_EQ(kst_prog_message(M)->arg, 3);
    CHECK_EQ(kst_prog_changes(M), 0);
    CHECK_EQ(servo(KST_F_DEAD_BAND), draft(KST_F_DEAD_BAND));
    CHECK_EQ(servo(KST_F_BOOST), draft(KST_F_BOOST));
    CHECK_EQ(servo(KST_F_SOFT_START), draft(KST_F_SOFT_START));
    CHECK_EQ(g_rig.sim.n_bad_writes, 0);
    /* The gate the hold opened shuts as the write ends. */
    CHECK(!kst_prog_write_enabled(M));
    /* The second write of the session takes the same hold. */
    edit(KST_F_BOOST, (uint16_t)(servo(KST_F_BOOST) - 1u));
    hold_write();
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
    CHECK_EQ(kst_prog_changes(M), 0);
    CHECK(!kst_prog_write_enabled(M));
}

/* A servo the session does not write to: the press says why and starts no
 * hold. */
TEST_CASE(a_write_the_session_refuses_says_why_at_the_press)
{
    fresh();
    connected();
    edits();
    rig_stop(true);
    settle();
    {
        const gfx_rect_t r = val(PG_SERVO, 3, 1);

        ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
        CHECK(!kst_panel_pressed());
        CHECK_EQ(msg(), KST_PROG_MSG_STOPPED);
        ticks(2.5f);
        ev(cx(r), cy(r), TOUCH_EVENT_UP, 1);
    }
    rig_frames(50);
    CHECK_EQ(g_rig.sim.n_writes, 0);
    CHECK(!kst_prog_write_enabled(M));
    rig_stop(false);
    settle();
}

/* The hold's fill moves hold_revision alone, and hold_rect names WRITE. */
TEST_CASE(writes_hold_fills_through_its_own_revision)
{
    fresh();
    connected();
    edits();
    const gfx_rect_t w = val(PG_SERVO, 3, 1);
    const uint32_t hold_rev = kst_panel_hold_revision();

    ev(cx(w), cy(w), TOUCH_EVENT_DOWN, 1);
    const uint32_t rev = kst_panel_revision();
    tick(0.1f);
    tick(0.1f);
    CHECK(kst_panel_hold_revision() != hold_rev);
    CHECK_EQ(kst_panel_revision(), rev);
    const gfx_rect_t h = kst_panel_pages.hold_rect();
    CHECK(h.x == w.x && h.y == w.y && h.w == w.w && h.h == w.h);
    ev(cx(w), cy(w), TOUCH_EVENT_UP, 1);
    rig_frames(50);
    CHECK_EQ(g_rig.sim.n_writes, 0);
}

/* The hold flash walk's cases: WRITE flashes as its hold fires, and a
 * warning page, LEAVE's, closes as its hold fires and its button flashes
 * where it was. */
static void kp_frame(float dt_s) { tick(dt_s); }

TEST_CASE(writes_hold_flashes_as_it_fires)
{
    fresh();
    connected();
    edits();
    const gfx_rect_t b = val(PG_SERVO, 3, 1);
    const gfx_rect_t r = { (int16_t)(b.x + 12), (int16_t)(b.y + 4),
                           (int16_t)(b.w - 24), 6 };
    const hold_flash_rig_t rig = { kp_frame, show, fb, W };
    char seen[64];
    ev(cx(b), cy(b), TOUCH_EVENT_DOWN, 1);
    if (!hold_flash_walk(&rig, r, 2.6f, seen, sizeof(seen))) {
        T_FAIL("WRITE's hold drew %s, no flash", seen);
    }
    ev(cx(b), cy(b), TOUCH_EVENT_UP, 1);
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
    show();
    CHECK_EQ(hold_flash_body(&rig, r), '.');
}

TEST_CASE(a_warning_pages_hold_flashes_as_it_fires)
{
    fresh();
    connected();
    tap(val(PG_SERVO, 0, 0));
    CHECK_EQ(kst_panel_editor(), 3);
    const gfx_rect_t b = kst_panel_apply_rect();
    const gfx_rect_t r = { (int16_t)(b.x + 12), (int16_t)(b.y + 4),
                           (int16_t)(b.w - 24), 6 };
    const hold_flash_rig_t rig = { kp_frame, show, fb, W };
    char seen[64];
    ev(cx(b), cy(b), TOUCH_EVENT_DOWN, 1);
    if (!hold_flash_walk(&rig, r, 2.6f, seen, sizeof(seen))) {
        T_FAIL("LEAVE's hold drew %s, no flash", seen);
    }
    ev(cx(b), cy(b), TOUCH_EVENT_UP, 1);
    CHECK_EQ(kst_panel_editor(), 0);
    /* Over, the page under it drawn whole: no white left there. */
    show();
    CHECK_EQ(hold_flash_body(&rig, r), '.');
}

TEST_CASE(with_a_card_the_values_before_the_write_go_to_it_first)
{
    fresh();
    g_rig.card = true;
    connected();
    edits();
    hold_write();
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
    CHECK(g_rig.file_writes >= 1u);
}

TEST_CASE(a_card_that_takes_no_file_stops_the_write)
{
    fresh();
    g_rig.card = true;
    g_rig.card_fails = true;
    connected();
    edits();
    hold_write();
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_STORE_FAILED);
    CHECK_STR_EQ(said(), TR(KP_M_STORE_FAILED));
    CHECK_EQ(g_rig.sim.n_writes, 0);
    CHECK_EQ(kst_prog_changes(M), 3);
}

TEST_CASE(the_gate_shut_while_the_journal_is_written_stops_the_write)
{
    fresh();
    g_rig.card = true;
    connected();
    edits();
    const unsigned starts = g_rig.starts;

    g_rig.card_silent = true;
    hold_write();
    for (unsigned i = 0; i < 2000u && strstr(g_rig.file, "journal=") == NULL;
         ++i) {
        rig_frame();
    }
    CHECK(strstr(g_rig.file, "journal=") != NULL);
    CHECK_EQ(kst_prog_state(M), KST_PROG_WORKING);
    /* The hold opened the write gate; an entry of the screen shuts it
     * while the journal is written. */
    CHECK(kst_prog_write_enabled(M));
    kst_panel_screen_entry();
    CHECK(!kst_prog_write_enabled(M));
    /* The card's answer then sends nothing. */
    g_rig.card_silent = false;
    kst_panel_file_done(true);
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_NEED_ENABLE);
    CHECK_STR_EQ(said(), TR(KP_M_NEED_ENABLE));
    CHECK_EQ(g_rig.starts, starts);
    CHECK_EQ(g_rig.sim.n_writes, 0);
    CHECK(!kst_prog_journal(M));
    CHECK(strstr(g_rig.file, "journal") == NULL);
    CHECK_EQ(kst_prog_changes(M), 3);
}

TEST_CASE(a_write_the_servo_does_not_take_names_the_register)
{
    char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
    int n;

    fresh();
    connected();
    edit(KST_F_BOOST, (uint16_t)(servo(KST_F_BOOST) - 3u));
    sim_add_fault(&g_rig.sim, SIM_WRITE, 0x03, 0, 100, SIM_F_WRITE_IGNORE, 0);
    hold_write();
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_SES + KST_SES_ERR_WRITE_FAILED);
    n = kst_panel_message_lines(kst_prog_message(M), t);
    CHECK_EQ(n, 2);
    CHECK_STR_EQ(t[0], TR(KP_S_WRITE_FAILED));
    CHECK(strstr(t[1], "03") != NULL);
    CHECK_EQ(kst_prog_changes(M), 1);

    /* The count of writes done, in both languages: 0, 1 and 2. */
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        kst_prog_msg_t m = *kst_prog_message(M);
        char want[KST_PANEL_LINE];

        ui_text_set_language((ui_lang_t)lang);
        for (unsigned done = 0u; done <= 2u; ++done) {
            m.arg = (uint16_t)done;
            CHECK_EQ(kst_panel_message_lines(&m, t), 2);
            /* With writes before it on the servo the line says so. */
            CHECK_STR_EQ(t[0], done == 0u ? TR(KP_S_WRITE_FAILED)
                                          : TR(KP_S_WRITE_PART));
            if (done == 1u) {
                snprintf(want, sizeof(want), TR(KP_AT_REG_ONE), 3u);
            } else {
                snprintf(want, sizeof(want), TR(KP_AT_REG), 3u, done);
            }
            CHECK_STR_EQ(t[1], want);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_working_line_says_planning_while_the_port_plans)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        kst_prog_feed_t f;

        fresh();
        ui_text_set_language((ui_lang_t)lang);
        connected();
        CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
        CHECK(!kst_prog_planning(M));
        /* The page as a port that plans shows it: busy, 0 frames. */
        f = M->f;
        f.rd.phase = KST_LINK_PLANNING;
        f.rd.flags |= LINK_KS_F_BUSY;
        f.rd.frames = 0u;
        kst_panel_feed(&f);
        show();
        CHECK_EQ(kst_prog_state(M), KST_PROG_WORKING);
        CHECK(kst_prog_planning(M));
        CHECK_STR_EQ(status(0), TR(KP_STATE_PLANNING));
        /* The first frame: the count is back. */
        f.rd.phase = KST_LINK_RUNNING;
        f.rd.frames = 1u;
        kst_panel_feed(&f);
        show();
        CHECK(!kst_prog_planning(M));
        CHECK_STR_EQ(status(0), TR(KP_STATE_WORKING_ONE));
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_working_line_counts_the_frames)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        bool one = false, more = false;

        fresh();
        ui_text_set_language((ui_lang_t)lang);
        link_up();
        press_port();
        for (int i = 0; i < 4000 && kst_panel_holds_port()
                        && kst_prog_state(M) != KST_PROG_PROGRAMMING; ++i) {
            char want[KST_PANEL_LINE];
            unsigned n = 0u;

            rig_frames(1);
            show();
            if (kst_prog_state(M) != KST_PROG_WORKING) {
                continue;
            }
            if (strcmp(status(0), TR(KP_STATE_WORKING_ONE)) == 0) {
                one = true;
                continue;
            }
            CHECK_EQ(sscanf(status(0), TR(KP_STATE_WORKING), &n), 1);
            CHECK(n != 1u);
            snprintf(want, sizeof(want), TR(KP_STATE_WORKING), n);
            CHECK_STR_EQ(status(0), want);
            more = more || n > 1u;
        }
        CHECK(one);
        CHECK(more);
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(port_is_abort_while_an_operation_runs)
{
    fresh();
    link_up();
    press_port();
    rig_frames(40);
    show();
    CHECK(kst_prog_state(M) == KST_PROG_ENTERING
          || kst_prog_state(M) == KST_PROG_WORKING);
    CHECK(kst_panel_holds_port());
    /* CLOSE does nothing while the port moves. */
    kst_panel_back();
    show();
    CHECK(kst_panel_is_open());
    CHECK_EQ(kst_panel_editor(), 0);
    /* READ ALL takes no tap; PORT aborts. */
    tap(val(PG_SERVO, 1, 0));
    press_port();
    settle();
    CHECK(g_rig.aborts >= 1u);
    CHECK(msg() != KST_PROG_MSG_NONE);
    CHECK(said()[0] != '\0');
    CHECK(!kst_prog_have_servo(M) || kst_prog_in_doubt(M));
}

TEST_CASE(stop_aborts_a_write_and_the_servo_must_be_read)
{
    fresh();
    connected();
    edits();
    hold_write();
    for (unsigned i = 0; i < 30000u && g_rig.sim.n_writes == 0u; ++i) {
        rig_frame();
    }
    rig_stop(true);
    settle();
    CHECK(!kst_prog_write_enabled(M));
    CHECK(kst_prog_in_doubt(M) || kst_prog_state(M) != KST_PROG_PROGRAMMING);
    CHECK(said()[0] != '\0');
    /* While STOP is latched a write is not offered. */
    {
        const unsigned writes = g_rig.sim.n_writes;

        press_write(2.5f);
        CHECK_EQ(kst_panel_editor(), 0);
        rig_frames(50);
        CHECK_EQ(g_rig.sim.n_writes, writes);
    }
    rig_stop(false);
    settle();
    CHECK_EQ(g_rig.sim.n_bad_writes, 0);
}

/* ------------------------------------------------- link loss and the journal */

TEST_CASE(a_link_lost_in_a_write_leaves_a_servo_nobody_should_use)
{
    const kst_image_t before = sim_bench_image();
    kst_image_t now;
    int at;

    fresh();
    g_rig.card = true;
    cut_write();
    CHECK_EQ(kst_prog_state(M), KST_PROG_DOWN);
    CHECK_EQ(msg(), KST_PROG_MSG_JOURNAL);
    CHECK_STR_EQ(said(), TR(KP_M_JOURNAL));
    CHECK(kst_prog_journal(M));
    CHECK(!kst_prog_write_enabled(M));
    CHECK_EQ(kst_panel_editor(), 0);
    /* The values before the write are on the card. */
    CHECK(g_rig.file_len > 0u);

    come_back();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    CHECK(kst_prog_in_doubt(M));
    CHECK(kst_panel_holds_port());
    /* Nothing is edited and nothing stored until the servo is read. */
    tap(kst_panel_tab_rect(PG_TUNE));
    tap(val(PG_TUNE, 1, 0));
    CHECK_EQ(kst_panel_editor(), 0);
    tap(kst_panel_tab_rect(PG_SERVO));
    /* FILES takes no tap, and the tab says what stands.  RESTORE does:
     * it mends the servo. */
    CHECK(!kst_panel_row_live(PG_SERVO, 2, 0));
    CHECK(kst_panel_row_live(PG_SERVO, 3, 0));
    CHECK(kst_panel_row_live(PG_SERVO, 1, 0));
    tap(val(PG_SERVO, 2, 0));
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_STR_EQ(kst_panel_standing_line(0), TR(KP_M_JOURNAL));
    rig_frames(5);
    CHECK_EQ(g_rig.fc.lists, 0);
    /* LEAVE says what leaving costs. */
    press_port();
    CHECK_EQ(kst_panel_editor(), 3);
    CHECK(warns(TR(KP_LEAVE_DOUBT_1)));
    tap(kst_panel_cancel_rect());

    /* READ ALL compares the servo with the values before the write. */
    tap(val(PG_SERVO, 1, 0));
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_JOURNAL_DIFF);
    CHECK_STR_EQ(said(), TR(KP_M_INCONSISTENT));
    now = rig_servo();
    CHECK(memcmp(now.r, before.r, sizeof(now.r)) != 0);

    /* RESTORE: its page, and the page's hold. */
    tap(val(PG_SERVO, 3, 0));
    CHECK_EQ(kst_panel_editor(), 2);
    at = choice(TR(KP_FROM_SESSION));
    CHECK(at >= 0);
    CHECK(choice(TR(KP_FORGET)) >= 0);
    tap(kst_panel_choice_rect(at));
    CHECK_EQ(kst_panel_editor(), 3);
    CHECK(warns(TR(KP_FROM_SESSION)));
    hold(2.1f);
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_RESTORED);
    CHECK_STR_EQ(said(), TR(KP_M_RESTORED));
    now = rig_servo();
    CHECK(memcmp(now.r, before.r, sizeof(now.r)) == 0);
    CHECK(!kst_prog_in_doubt(M));
    CHECK_EQ(g_rig.sim.n_bad_writes, 0);
}

TEST_CASE(the_record_of_an_interrupted_write_is_discarded_only_by_its_entry)
{
    int at;

    fresh();
    cut_write();
    come_back();
    tap(val(PG_SERVO, 1, 0));
    settle();
    CHECK(M->journal);
    tap(val(PG_SERVO, 3, 0));
    CHECK_EQ(kst_panel_editor(), 2);
    tap(kst_panel_choice_cancel_rect());
    CHECK(M->journal);
    tap(val(PG_SERVO, 3, 0));
    at = choice(TR(KP_FORGET));
    CHECK(at >= 0);
    tap(kst_panel_choice_rect(at));
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK(!M->journal);
    CHECK_EQ(msg(), KST_PROG_MSG_FORGOTTEN);
    CHECK_STR_EQ(said(), TR(KP_M_FORGOTTEN));
}

TEST_CASE(a_restore_from_the_record_that_is_cancelled_leaves_no_value_pending)
{
    int at;
    int sent;

    /* A later session on the servo the cut write left: the session's
     * backup is gone, the record's is offered. */
    fresh();
    cut_write();
    come_back();
    press_port();                       /* LEAVE */
    CHECK_EQ(kst_panel_editor(), 3);
    hold(2.1f);
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    CHECK(M->journal);
    press_port();                       /* CONNECT */
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    CHECK_EQ(kst_prog_changes(M), 0);
    sent = (int)g_rig.sim.n_writes;

    tap(val(PG_SERVO, 3, 0));
    at = choice(TR(KP_FROM_JOURNAL));
    CHECK(at >= 0);
    tap(kst_panel_choice_rect(at));
    CHECK_EQ(kst_panel_editor(), 3);
    CHECK(warns(TR(KP_FROM_JOURNAL)));
    /* The page is a question: nothing of the record is pending on it. */
    CHECK_EQ(kst_prog_changes(M), 0);
    hold(1.9f);
    tap(kst_panel_cancel_rect());
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_EQ(kst_prog_changes(M), 0);
    rig_frames(50);
    CHECK_EQ((int)g_rig.sim.n_writes, sent);
    CHECK(M->journal);
}

TEST_CASE(a_coprocessor_that_restarts_ends_the_session_and_says_so)
{
    fresh();
    connected();
    tap(kst_panel_tab_rect(PG_TUNE));
    tap(val(PG_TUNE, 1, 0));
    CHECK_EQ(kst_panel_editor(), 1);
    /* The IOmcu starts again: the port is back in PWM. */
    rig_link_lost();
    CHECK_EQ(kst_panel_editor(), 0);
    rig_port_fresh();
    come_back();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    CHECK(!kst_prog_write_enabled(M));
    CHECK(!kst_prog_have_servo(M));
    CHECK(!kst_panel_holds_port());
    kst_panel_back();
    show();
    CHECK(!kst_panel_is_open());
}

TEST_CASE(an_open_page_goes_when_the_link_goes)
{
    fresh();
    connected();
    edits();
    tap(val(PG_SERVO, 0, 0));           /* LEAVE's page */
    CHECK_EQ(kst_panel_editor(), 3);
    rig_link_lost();
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_EQ(g_rig.sim.n_writes, 0);
    /* A list too. */
    come_back();
    if (kst_prog_state(M) == KST_PROG_PROGRAMMING) {
        tap(val(PG_SERVO, 1, 0));
        settle();
        tap(val(PG_SERVO, 2, 1));
        CHECK_EQ(kst_panel_editor(), 2);
        rig_link_lost();
        CHECK_EQ(kst_panel_editor(), 0);
    }
}

/* ---------------------------------------------------------------- read only */

TEST_CASE(a_servo_that_fails_the_fingerprint_is_shown_and_never_written)
{
    fresh();
    g_rig.sim.reg[0x06] = 0x05u;
    link_up();
    press_port();
    settle();
    CHECK(kst_prog_have_servo(M));
    CHECK(!kst_prog_editable(M));
    CHECK_EQ(msg(), KST_PROG_MSG_READ_ONLY);
    CHECK_STR_EQ(said(), TR(KP_M_READ_ONLY));
    /* WRITE takes no press, and the tab says why. */
    CHECK(!kst_panel_row_live(PG_SERVO, 3, 1));
    CHECK_STR_EQ(kst_panel_standing_line(0), TR(KP_M_READ_ONLY));
    press_write(2.5f);
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK(!kst_prog_write_enabled(M));
    /* No field takes a tap. */
    tap(kst_panel_tab_rect(PG_TUNE));
    tap(val(PG_TUNE, 1, 0));
    CHECK_EQ(kst_panel_editor(), 0);
    tap(kst_panel_step_rect(PG_TUNE, 0, true));
    tap(val(PG_TUNE, 2, 1));
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_EQ(kst_prog_changes(M), 0);
    /* Reading and the backup stay. */
    tap(kst_panel_tab_rect(PG_SERVO));
    save_entry();
    tkey(UI_TK_OK);
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_SAVED);
    CHECK_EQ(g_rig.fc.n, 1);
    tap(val(PG_SERVO, 1, 0));
    settle();
    CHECK_EQ(g_rig.sim.n_writes, 0);
}

/* -------------------------------------------------------------------- leave */

/* The line of the open warning page that begins with @p head, -1 for
 * none. */
static int warn_at(const char *head)
{
    for (int i = 0; kst_panel_warning_line(i) != NULL; ++i) {
        if (strncmp(kst_panel_warning_line(i), head, strlen(head)) == 0) {
            return i;
        }
    }
    return -1;
}

/* LEAVE with unwritten edits: the page names each, the servo's value to
 * the edit's, under the line that says they are lost; its hold leaves
 * without writing, and BACK goes back to the session with every edit. */
TEST_CASE(leave_with_edits_lists_them_and_back_keeps_them)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        fresh();
        ui_text_set_language((ui_lang_t)lang);
        connected();
        edits();
        press_port();
        CHECK_EQ(kst_panel_editor(), 3);
        CHECK_STR_EQ(kst_panel_warning_line(0), TR(KP_LEAVE_CHANGES));
        CHECK_EQ(kst_panel_warning_level(0), KST_PROG_WARN);
        /* The three edits in the order of the tabs. */
        CHECK_EQ(warn_at("DEAD BAND: "), 1);
        CHECK_EQ(warn_at("BOOST: "), 2);
        CHECK_EQ(warn_at("SOFT START: "), 3);
        /* The servo's value to the edit's, as the rows show them. */
        CHECK_STR_EQ(kst_panel_warning_line(2), "BOOST: 300.0 -> 262.5us");
        CHECK(warns(TR(KP_LEAVE_1)));
        CHECK(warns(TR(KP_LEAVE_2)));
        CHECK_STR_EQ(kst_panel_apply_label(), TR(KP_HOLD_LEAVE_DROP));
        CHECK_STR_EQ(kst_panel_cancel_label(), TR(SET_STAY));
        /* The hold button reaches 20px left of BACK; both fit. */
        CHECK_EQ(kst_panel_apply_rect().x + kst_panel_apply_rect().w + 20,
                 kst_panel_cancel_rect().x);
        /* Short of the hold nothing happens. */
        hold(1.9f);
        CHECK_EQ(kst_panel_editor(), 3);
        CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
        /* BACK: the session with every edit, nothing sent. */
        tap(kst_panel_cancel_rect());
        CHECK_EQ(kst_panel_editor(), 0);
        rig_frames(50);
        CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
        CHECK_EQ(kst_prog_changes(M), 3);
        CHECK(draft(KST_F_BOOST) != servo(KST_F_BOOST));
        CHECK_EQ(g_rig.sim.n_writes, 0);
        /* The home tag asks the same. */
        kst_panel_back();
        CHECK_EQ(kst_panel_editor(), 3);
        CHECK_STR_EQ(kst_panel_cancel_label(), TR(SET_STAY));
        tap(kst_panel_cancel_rect());
        CHECK_EQ(kst_prog_changes(M), 3);
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(leave_with_edits_held_drops_them_unwritten)
{
    fresh();
    connected();
    edits();
    press_port();
    CHECK_STR_EQ(kst_panel_apply_label(), TR(KP_HOLD_LEAVE_DROP));
    hold(2.1f);
    /* Dropped as the hold fires, the LEAVE on its way. */
    CHECK_EQ(kst_prog_changes(M), 0);
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    CHECK_EQ(msg(), KST_PROG_MSG_LEFT);
    CHECK_STR_EQ(said(), TR(KP_M_LEFT));
    CHECK(!kst_panel_holds_port());
    CHECK(!kst_prog_have_servo(M));
    CHECK_EQ(g_rig.sim.n_writes, 0);
    CHECK(!kst_prog_write_enabled(M));
    kst_panel_back();
    show();
    CHECK(!kst_panel_is_open());
}

/* Without edits LEAVE's page is the one it was: no list, HOLD 2s TO
 * LEAVE, STAY, the button 300px wide. */
TEST_CASE(leave_without_edits_is_the_page_it_was)
{
    fresh();
    connected();
    press_port();
    CHECK_EQ(kst_panel_editor(), 3);
    CHECK(!warns(TR(KP_LEAVE_CHANGES)));
    CHECK_STR_EQ(kst_panel_warning_line(0), TR(KP_LEAVE_1));
    CHECK(warns(TR(KP_LEAVE_2)));
    CHECK_STR_EQ(kst_panel_apply_label(), TR(KP_HOLD_LEAVE));
    CHECK_STR_EQ(kst_panel_cancel_label(), TR(SET_STAY));
    CHECK_EQ(kst_panel_apply_rect().w, 300);
    tap(kst_panel_cancel_rect());
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    press_port();
    hold(2.1f);
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    CHECK_EQ(g_rig.sim.n_writes, 0);
}

/* ----------------------------------------------------------------- presses */

TEST_CASE(one_press_at_a_time_and_a_lost_touch_stream_drops_it)
{
    const gfx_rect_t port = (fresh(), val(PG_SERVO, 0, 0));
    const gfx_rect_t ch = val(PG_SERVO, 1, 0);

    link_up();
    /* A second finger is not a press. */
    ev(cx(port), cy(port), TOUCH_EVENT_DOWN, 1);
    CHECK(kst_panel_has_press(1));
    ev(cx(ch), cy(ch), TOUCH_EVENT_DOWN, 2);
    ev(cx(ch), cy(ch), TOUCH_EVENT_UP, 2);
    CHECK(!kst_panel_has_press(2));
    CHECK_EQ(kst_panel_editor(), 0);
    /* The stream lost events: the press is dropped and its release acts on
     * nothing. */
    kst_panel_cancel();
    CHECK(!kst_panel_has_press(1));
    ev(cx(port), cy(port), TOUCH_EVENT_UP, 1);
    rig_frames(20);
    CHECK_EQ(g_rig.starts, 0);
    /* A release off the control is no tap. */
    ev(cx(port), cy(port), TOUCH_EVENT_DOWN, 1);
    ev(cx(port), cy(port) + 60, TOUCH_EVENT_UP, 1);
    rig_frames(20);
    CHECK_EQ(g_rig.starts, 0);
    /* A press beside every control is none. */
    ev(AREA.x + 4, AREA.y + AREA.h - 4, TOUCH_EVENT_DOWN, 1);
    CHECK(!kst_panel_has_press(1));
    /* A closed overlay takes nothing. */
    kst_panel_back();
    show();
    CHECK(!kst_panel_is_open());
    tap(port);
    rig_frames(20);
    CHECK_EQ(g_rig.starts, 0);
    kst_panel_event(NULL);
}

TEST_CASE(leaving_the_screen_closes_the_pages_and_keeps_the_port)
{
    fresh();
    connected();
    tap(val(PG_SERVO, 0, 0));           /* LEAVE's page */
    CHECK_EQ(kst_panel_editor(), 3);
    kst_panel_leave();
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK(!kst_panel_is_open());
    CHECK(kst_panel_holds_port());
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    /* A soft limit left open is a value not taken. */
    kst_panel_open();
    tap(kst_panel_tab_rect(PG_TUNE));
    tap(val(PG_TUNE, 2, 1));
    CHECK_EQ(kst_panel_editor(), 3);
    kst_panel_leave();
    kst_panel_open();
    CHECK_EQ(kst_prog_changes(M), 0);
    tap(val(PG_TUNE, 2, 1));
    CHECK_EQ(kst_panel_editor(), 3);
    tap(kst_panel_cancel_rect());
}

TEST_CASE(the_revision_moves_with_what_is_shown_and_rests_with_it)
{
    uint32_t rev;

    fresh();
    connected();
    rig_frames(20);
    rev = kst_panel_revision();
    /* Nothing happens: nothing to draw. */
    rig_frames(500);
    kst_panel_tick(0.02f);
    CHECK_EQ(kst_panel_revision(), rev);
    edit(KST_F_BOOST, (uint16_t)(servo(KST_F_BOOST) - 1u));
    rig_frame();
    CHECK(kst_panel_revision() != rev);
    rev = kst_panel_revision();
    tap(kst_panel_tab_rect(PG_TUNE));
    CHECK(kst_panel_revision() != rev);
    rev = kst_panel_revision();
    kst_panel_open();
    CHECK_EQ(kst_panel_revision(), rev);
}

int main(void)
{
    RUN(a_write_takes_a_2s_hold_and_a_tap_shows_the_hint);
    RUN(a_write_the_session_refuses_says_why_at_the_press);
    RUN(writes_hold_fills_through_its_own_revision);
    RUN(writes_hold_flashes_as_it_fires);
    RUN(with_a_card_the_values_before_the_write_go_to_it_first);
    RUN(a_card_that_takes_no_file_stops_the_write);
    RUN(the_gate_shut_while_the_journal_is_written_stops_the_write);
    RUN(a_write_the_servo_does_not_take_names_the_register);
    RUN(the_working_line_says_planning_while_the_port_plans);
    RUN(the_working_line_counts_the_frames);
    RUN(port_is_abort_while_an_operation_runs);
    RUN(stop_aborts_a_write_and_the_servo_must_be_read);
    RUN(a_link_lost_in_a_write_leaves_a_servo_nobody_should_use);
    RUN(the_record_of_an_interrupted_write_is_discarded_only_by_its_entry);
    RUN(a_restore_from_the_record_that_is_cancelled_leaves_no_value_pending);
    RUN(a_coprocessor_that_restarts_ends_the_session_and_says_so);
    RUN(an_open_page_goes_when_the_link_goes);
    RUN(a_servo_that_fails_the_fingerprint_is_shown_and_never_written);
    RUN(leave_with_edits_lists_them_and_back_keeps_them);
    RUN(leave_with_edits_held_drops_them_unwritten);
    RUN(leave_without_edits_is_the_page_it_was);
    RUN(one_press_at_a_time_and_a_lost_touch_stream_drops_it);
    RUN(leaving_the_screen_closes_the_pages_and_keeps_the_port);
    RUN(the_revision_moves_with_what_is_shown_and_rests_with_it);
    RUN(a_warning_pages_hold_flashes_as_it_fires);
    return test_summary("kst_panel_write");
}
