/**
 * @file
 * @brief PLANE and the card under it (plane_screen.h, plane_ctl.h): the list
 *         page by page past empty folders, a list read anew under the finger,
 *         the card pulled out while a plane is edited, a full card, a file
 *         changed by another hand, one that does not read, answers that come
 *         late, and what a save leaves out.
 *
 * The card is plane_card_rig.h's; its requests run between frames.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_screen_rig.h"

#include "../../shared/ui/plane/plane_art.h"
#include "../../shared/ui/plane/plane_int.h"

#include "port_view.h"
#include "scan_flow.h"
#include "servo_active.h"
#include "servo_screen.h"
#include "settings_screen.h"
#include "ui_focus.h"
#include "help_check.h"
#include "ui_help.h"
#include "wireless_pane.h"
#include "../../shared/ui/plane/plane_screen_test.h"
#include "../../shared/ui/setup/scan_flow_test.h"


/* The plane on a row of the page. */
static const char *row_name(int row)
{
    uint8_t n = 0u;
    const plane_entry_t *e = plane_ctl_planes(&n);
    return (row < (int)n) ? e[row].name : "";
}

/* The hold on OVERWRITE for @p s seconds. */
static void hold_overwrite(float s)
{
    const gfx_rect_t r = plane_screen_part(PLANE_C_KEEP, 0);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    for (float t = 0.0f; t < s; t += 0.05f) {
        ui_router_tick(0.05f);
        draw();
    }
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
    frames(3);
}

/* The next request out and its answer held back, as a slow card does it. */
static plane_done_t g_late;
static void ask_only(void)
{
    const plane_feed_t feed = { g_card.mounted, g_card.mount };
    plane_req_t req;
    CHECK(plane_ctl_tick(&feed, &req));
    plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                    plane_ctl_buffer_size(), &g_late);
}

/* A press and a release without a frame between or after. */
static void tap_now(plane_ctl_id_t id, int arg)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    CHECK(!gfx_rect_empty(r));
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
}

/* A surface taken away with a servo on it: SAVE says what goes and asks; the
 * file and the memory agree after it, and BACK changes nothing. */
TEST_CASE(a_save_asks_before_a_removed_surfaces_servo_goes)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_DOT, PLANE_K_FLAP_L1);
    tap(PLANE_C_TYPE_ID, 0);
    type_text("KST_X10-00001");
    key(UI_TK_OK);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    tap(PLANE_C_ANGLES, 0);
    tap(PLANE_C_GOAL, plane_goal_arg(PLANE_G_FLAPS, PLANE_CELL_UP));
    pad(UI_KEY_9);
    pad(UI_KEY_OK);
    tap(PLANE_C_DONE, 0);
    tap(PLANE_C_SAVE, 0);
    CHECK(!plane_ctl_dirty());
    tap(PLANE_C_SURFACES, 0);
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_FLAPS, 0u));
    tap(PLANE_C_CREATE, 0);                     /* DONE */
    unsigned places = 0u, groups = 0u;
    CHECK(plane_hidden(plane_ctl_plane(), &places, &groups));
    CHECK_EQ(places, 1);
    CHECK_EQ(groups, 1);
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_LOSE);
    CHECK(!shows(PLANE_C_DISCARD, 0));
    draw();
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(p.count[PLANE_ASK_FLAPS], 1);
    tap(PLANE_C_STAY, 0);
    CHECK(plane_ctl_dirty());
    /* Back on the drawing with the flaps again: the servo is there. */
    tap(PLANE_C_SURFACES, 0);
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_FLAPS, 1u));
    CHECK_STR_EQ(pos_at(PLANE_K_FLAP_L1)->servo, "KST_X10-00001");
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_FLAPS, 0u));
    tap(PLANE_C_CREATE, 0);
    /* The question of the way out leads to the same one, and SAVE WITHOUT
     * THEM leaves then. */
    CHECK(ui_router_home());
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_LOSE);
    CHECK(ui_router_home());                    /* closed: no way out */
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    tap(PLANE_C_SAVE, 0);
    g_card.room = 1u;                           /* a save that fails */
    tap(PLANE_C_KEEP, 0);
    CHECK_STR_EQ(band_text(), "NOT SAVED, THE CARD IS FULL: DELETE FILES IN FILES");
    CHECK(plane_hidden(plane_ctl_plane(), NULL, NULL));
    g_card.room = 1u << 20;
    tap(PLANE_C_SAVE, 0);
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(!plane_ctl_dirty());
    CHECK(!plane_hidden(plane_ctl_plane(), NULL, NULL));
    CHECK(on_card("Discus", &p));
    CHECK_EQ(p.count[PLANE_ASK_FLAPS], 0);
}

TEST_CASE(a_card_pulled_out_leaves_the_plane_and_a_later_save_works)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 3);
    g_card.mounted = false;
    frames(3);
    draw();
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 3);
    tap(PLANE_C_SELECT, 0);
    CHECK_STR_EQ(band_text(), "No SD card: insert one.");
    tap(PLANE_C_SAVE, 0);
    CHECK_STR_EQ(band_text(),
                 "NO SD CARD, THE PLANE IS NOT SAVED: INSERT ONE, SAVE AGAIN");
    CHECK(plane_ctl_dirty());
    g_card.mounted = true;
    ++g_card.mount;
    frames(3);
    tap(PLANE_C_SAVE, 0);
    CHECK_STR_EQ(band_text(), "Discus SAVED");
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->port, 3);
    /* On LIST the rows go with the card and come with the next one. */
    CHECK(ui_router_home());
    frames(3);
    CHECK(shows(PLANE_C_ROW, 0));
    g_card.mounted = false;
    frames(3);
    draw();
    CHECK(!shows(PLANE_C_ROW, 0));
    pcard_fresh();
    g_card.mount = 9u;
    const plane_t q = fresh(PLANE_DELTA);
    pcard_plane("A", &q);
    pcard_plane("B", &q);
    frames(3);
    CHECK(shows(PLANE_C_ROW, 1));
    /* The list of servos goes with its card. */
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SELECT, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_SERVOS);
    ++g_card.mount;
    frames(2);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
}

TEST_CASE(a_full_card_is_said_and_the_changes_stay)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    g_card.room = pcard_used();
    tap(PLANE_C_SAVE, 0);
    CHECK_STR_EQ(band_text(), "NOT SAVED, THE CARD IS FULL: DELETE FILES IN FILES");
    CHECK(plane_ctl_dirty());
    CHECK(ui_router_home());
    draw();
    tap(PLANE_C_KEEP, 0);           /* a save that fails does not leave */
    CHECK_STR_EQ(band_text(), "NOT SAVED, THE CARD IS FULL: DELETE FILES IN FILES");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    g_card.room = 1u << 20;
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(!plane_ctl_dirty());
    g_card.deny = true;
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    tap(PLANE_C_SAVE, 0);
    CHECK_STR_EQ(band_text(), "NOT SAVED, THE CARD IS LOCKED: MOVE ITS SLIDER, INSERT IT AGAIN");
}

/* The refusal of a save goes when the next one works, and does not hold
 * its word back; another cause's alert stays before it. */
TEST_CASE(a_save_that_works_takes_back_the_refusal_before_it)
{
    for (int other = 0; other < 2; ++other) {
        with_glider();
        tap(PLANE_C_ROW, 0);
        tap(PLANE_C_PORT, 0);
        tap(PLANE_C_POP_ROW, 1);
        g_card.room = pcard_used();
        tap(PLANE_C_SAVE, 0);
        CHECK_STR_EQ(ui_router_alert(), "NOT SAVED, THE CARD IS FULL: DELETE FILES IN FILES");
        if (other != 0) {
            ui_router_set_alert("another alert");
        }
        g_card.room = 1u << 20;
        tap(PLANE_C_SAVE, 0);
        CHECK(!plane_ctl_dirty());
        CHECK_EQ(ui_router_alert_is_success(), other == 0);
        CHECK_STR_EQ(ui_router_alert(),
                     other == 0 ? "Discus SAVED" : "another alert");
    }
}

TEST_CASE(a_damaged_file_is_shown_and_not_opened)
{
    with_glider();
    pcard_put("Planes/Discus/plane.csv", "rcbench plane, format 1\nend\n",
              28u);
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
    draw();
    CHECK(shows(PLANE_C_ROW, 0));
    tap(PLANE_C_ROW, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK_STR_EQ(band_text(), "DAMAGED: REPAIR OR DELETE plane.csv IN FILES");
    /* Damaged between the list and the tap: the read says so. */
    with_glider();
    pcard_put("Planes/Discus/plane.csv", "x", 1u);
    tap(PLANE_C_ROW, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK_STR_EQ(band_text(), "plane.csv, line 1: not a plane's file");
    with_glider();
    pcard_find("Planes/Discus/plane.csv")->used = false;
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(band_text(), "THE PLANE IS NOT ON THIS CARD: INSERT ITS CARD");
}

/* Every reason a file is refused for has words, in both languages. */
TEST_CASE(every_reason_has_its_words)
{
    char buf[96];
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int e = PLANE_FILE_ERR_ARG; e <= (int)PLANE_FILE_ERR_RULE; ++e) {
            (void)pl_file_text((plane_file_err_t)e, 1234u, buf, sizeof(buf));
            CHECK(gfx_text_cells(buf) <= 62);
            CHECK(strlen(buf) > 20u);
            /* A batch's file is not plane.csv. */
            const char *t = pl_fault_line((plane_file_err_t)e, 1234u, buf,
                                          sizeof(buf));
            CHECK(gfx_text_cells(t) <= 53);
            CHECK(strstr(t, "1234") != NULL);
            CHECK(strstr(t, "plane.csv") == NULL);
        }
        for (int st = PLANE_ST_ARG; st <= (int)PLANE_ST_CHANGED; ++st) {
            CHECK(pl_store_text((plane_st_t)st)[0] != '\0');
        }
        for (int r = PLANE_ERR_ARG; r <= (int)PLANE_ERR_GROUP; ++r) {
            CHECK(gfx_text_cells(pl_rule_text((plane_err_t)r)) <= 60);
        }
        for (int n = FM_NAME_EMPTY; n <= (int)FM_NAME_RESERVED; ++n) {
            CHECK(pl_name_text((fm_name_t)n)[0] != '\0');
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(unsaved_changes_are_asked_about_and_kept)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_pop(), PLANE_POP_LEAVE);
    draw();
    tap(PLANE_C_STAY, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(ui_router_home());
    CHECK(ui_router_home());                    /* closes the question */
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    /* Off the screen another way and back: the plane and its changes. */
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_PLANE);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 1);
    CHECK(plane_ctl_dirty());
    CHECK(ui_router_home());
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->port, 1);
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 4);
    CHECK(ui_router_home());
    tap(PLANE_C_DISCARD, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(on_card("Discus", &p));
    CHECK_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->port, 1);
    tap(PLANE_C_ROW, 0);
    CHECK(ui_router_home());                    /* nothing changed: at once */
    frames(3);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
}

TEST_CASE(a_file_changed_by_another_hand_is_asked_about)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    plane_t other = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_count(&other, PLANE_ASK_FLAPS, 2u), PLANE_OK);
    pcard_plane("Discus", &other);
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    draw();
    hold_overwrite(1.0f);
    CHECK_STR_EQ(band_text(), "HOLD OVERWRITE FOR 2s");
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    hold_overwrite(2.2f);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(p.count[PLANE_ASK_FLAPS], 1);
    /* READ AGAIN takes the card's. */
    pcard_plane("Discus", &other);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    tap(PLANE_C_SAVE, 0);
    tap(PLANE_C_DISCARD, 0);
    CHECK_EQ(plane_ctl_plane()->count[PLANE_ASK_FLAPS], 2);
    CHECK(!plane_ctl_dirty());
}

/* READ AGAIN on a file that does not read, and without a card: the plane and
 * its changes stay, and can still be saved. */
TEST_CASE(read_again_that_fails_keeps_the_plane)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    pcard_put("Planes/Discus/plane.csv", "x", 1u);
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    tap(PLANE_C_DISCARD, 0);                    /* READ AGAIN */
    CHECK_STR_EQ(band_text(), "plane.csv, line 1: not a plane's file");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 1);
    CHECK(plane_ctl_dirty());
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    g_card.mounted = false;
    tap(PLANE_C_DISCARD, 0);
    CHECK_STR_EQ(band_text(), "No SD card: insert one.");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(plane_ctl_dirty());
    g_card.mounted = true;
    ++g_card.mount;
    frames(3);
    tap(PLANE_C_SAVE, 0);
    hold_overwrite(2.2f);
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->port, 1);
}

/* CREATE while its save is under way: name, counts, target, CANCEL and the
 * home tag stand still, a second CREATE asks for nothing, and the plane is
 * the file that was written. */
TEST_CASE(a_new_plane_stands_still_while_it_is_created)
{
    pcard_fresh();
    const plane_t other = fresh(PLANE_DELTA);
    pcard_plane("Other", &other);
    on_plane();
    tap(PLANE_C_NEW, 0);
    tap(PLANE_C_TYPE, PLANE_GLIDER);
    plane_ctl_set_name("Wing");
    tap_now(PLANE_C_CREATE, 0);
    ask_only();
    draw();
    tap_now(PLANE_C_CREATE, 0);
    static const struct {
        plane_ctl_id_t id;
        int            arg;
    } k_still[] = {
        { PLANE_C_NAME, 0 }, { PLANE_C_TARGET, 0 }, { PLANE_C_CANCEL, 0 },
        { PLANE_C_COUNT, (int)PLANE_ASK_FLAPS * 8 + 2 },
    };
    for (size_t i = 0u; i < sizeof(k_still) / sizeof(k_still[0]); ++i) {
        (void)band_text();
        tap_now(k_still[i].id, k_still[i].arg);
        CHECK_STR_EQ(band_text(), "SAVING");
        CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
        CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    }
    CHECK_EQ(plane_ctl_plane()->count[PLANE_ASK_FLAPS], 1);
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    plane_ctl_set_name("Other");                /* past the screen */
    plane_ctl_done(&g_late);
    CHECK_STR_EQ(plane_ctl_name(), "Wing");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    const plane_feed_t feed = { true, g_card.mount };
    plane_req_t req;
    CHECK(!plane_ctl_tick(&feed, &req));        /* one save, not two */
}

/* The rows show once the page is whole: more folders than one request looks
 * into stand between the two planes. */
TEST_CASE(a_page_read_in_parts_shows_no_row_before_its_end)
{
    pcard_fresh();
    const plane_t p = fresh(PLANE_DELTA);
    pcard_plane("A", &p);
    char path[24];
    for (unsigned i = 0u; i < 8u; ++i) {
        (void)snprintf(path, sizeof(path), "Planes/B%u", i);
        pcard_dir(path);
    }
    pcard_plane("C", &p);
    on_plane();
    plane_ctl_ask_list();
    ask_only();
    plane_ctl_done(&g_late);
    CHECK_EQ(g_late.count, 1);
    CHECK(!shows(PLANE_C_ROW, 0));
    ask_only();
    plane_ctl_done(&g_late);
    CHECK_STR_EQ(row_name(0), "A");
    CHECK_STR_EQ(row_name(1), "C");
}

/* A save asked on the drawing answers on EDIT PLANE: the page stays. */
TEST_CASE(a_saves_answer_leaves_edit_plane_open)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    tap_now(PLANE_C_SAVE, 0);
    ask_only();
    tap_now(PLANE_C_SURFACES, 0);
    plane_ctl_done(&g_late);
    CHECK(!plane_ctl_dirty());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
}

/* SAVE in the question on the way out, and a change made before its answer:
 * the plane stays with that change. */
TEST_CASE(a_change_during_the_last_save_keeps_the_plane)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    CHECK(ui_router_home());
    tap_now(PLANE_C_KEEP, 0);
    ask_only();
    pl_set_port(3u);
    plane_ctl_done(&g_late);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 3);
    CHECK(plane_ctl_dirty());
}

/* A plane read for a row, and a new one begun before the answer: the new
 * one stays. */
TEST_CASE(a_read_answered_late_takes_no_other_planes_place)
{
    with_glider();
    tap_now(PLANE_C_ROW, 0);
    ask_only();
    tap_now(PLANE_C_NEW, 0);
    tap_now(PLANE_C_TYPE, PLANE_DELTA);
    plane_ctl_done(&g_late);
    CHECK_EQ(plane_ctl_plane()->type, PLANE_DELTA);
    CHECK(plane_ctl_fresh());
    CHECK_STR_EQ(plane_ctl_name(), "");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
}

/* A file of a newer format is not damaged, and neither is one the card does
 * not read: the advice differs. */
TEST_CASE(each_file_that_does_not_open_has_its_own_advice)
{
    static const char k_newer[] = "rcbench plane, format 2\nend\n";
    with_glider();
    pcard_put("Planes/Discus/plane.csv", k_newer, sizeof(k_newer) - 1u);
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(band_text(), "THIS PLANE IS FROM A NEWER FIRMWARE: UPDATE THE "
                              "PANEL TO OPEN IT");
    g_card.fail_read = true;
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(band_text(), "THE CARD DOES NOT READ plane.csv: TAKE IT OUT "
                              "AND PUT IT IN AGAIN");
    /* Newer since the list was read. */
    with_glider();
    pcard_put("Planes/Discus/plane.csv", k_newer, sizeof(k_newer) - 1u);
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(band_text(), "THIS PLANE IS FROM A NEWER FIRMWARE: UPDATE THE "
                              "PANEL TO OPEN IT");
}

TEST_CASE(a_list_past_a_page_turns_round)
{
    pcard_fresh();
    const plane_t p = fresh(PLANE_DELTA);
    char name[8];
    for (int i = 0; i < 12; ++i) {
        (void)snprintf(name, sizeof(name), "P%02d", i);
        pcard_plane(name, &p);
    }
    for (unsigned i = 0u; i < 20u; ++i) {
        char path[48];
        (void)snprintf(path, sizeof(path), "Servos/%s", id_of(i + 1u));
        pcard_dir(path);
    }
    on_plane();
    CHECK_STR_EQ(row_name(0), "P00");
    tap(PLANE_C_PREV, 0);                       /* round: the last five */
    CHECK_STR_EQ(row_name(0), "P07");
    CHECK_STR_EQ(row_name(4), "P11");
    draw();
    tap(PLANE_C_PREV, 0);
    CHECK_STR_EQ(row_name(0), "P02");
    tap(PLANE_C_PREV, 0);                       /* cut at the top: whole */
    CHECK_STR_EQ(row_name(0), "P00");
    CHECK_STR_EQ(row_name(4), "P04");
    tap(PLANE_C_NEXT, 0);
    CHECK_STR_EQ(row_name(0), "P05");
    tap(PLANE_C_NEXT, 0);
    CHECK_STR_EQ(row_name(1), "P11");
    CHECK(!shows(PLANE_C_ROW, 2));
    /* The page's planes go while another screen is up: the top again. */
    pcard_find("Planes/P10")->used = false;
    pcard_find("Planes/P10/plane.csv")->used = false;
    pcard_find("Planes/P11")->used = false;
    pcard_find("Planes/P11/plane.csv")->used = false;
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(6);
    CHECK_STR_EQ(row_name(0), "P00");
    tap(PLANE_C_NEXT, 0);
    CHECK_STR_EQ(row_name(0), "P05");
    CHECK_STR_EQ(row_name(4), "P09");
    tap(PLANE_C_NEXT, 0);                       /* round to the top */
    CHECK_STR_EQ(row_name(0), "P00");
    tap(PLANE_C_NEXT, 0);
    ++g_card.mount;                             /* another card: the top */
    frames(6);
    CHECK_STR_EQ(row_name(0), "P00");
    tap(PLANE_C_NEXT, 0);
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(plane_ctl_name(), "P05");
    tap(PLANE_C_SELECT, 0);
    tap(PLANE_C_POP_NEXT, 0);                   /* 22 rows, 6 a page */
    draw();
    CHECK(shows(PLANE_C_POP_ROW, 5));
    CHECK(!shows(PLANE_C_POP_ROW, 6));
    tap(PLANE_C_POP_PREV, 0);
    tap(PLANE_C_POP_NEXT, 0);
    tap(PLANE_C_POP_NEXT, 0);
    tap(PLANE_C_POP_NEXT, 0);
    draw();
    CHECK(shows(PLANE_C_POP_ROW, 3));
    CHECK(!shows(PLANE_C_POP_ROW, 4));
    tap(PLANE_C_POP_ROW, 3);
    CHECK_STR_EQ(pos_at(PLANE_K_ELEVON_L1)->servo, id_of(1u));
}

/* 48 empty folders before the only plane: it is on the first page. */
TEST_CASE(empty_folders_hide_no_plane)
{
    pcard_fresh();
    char path[32];
    for (unsigned i = 0u; i < 48u; ++i) {
        (void)snprintf(path, sizeof(path), "Planes/A%02u", i);
        pcard_dir(path);
    }
    const plane_t p = fresh(PLANE_DELTA);
    pcard_plane("Bee", &p);
    on_plane();
    frames(12);
    CHECK_STR_EQ(row_name(0), "Bee");
    CHECK(!shows(PLANE_C_NEXT, 0));
    /* None at all is an end too. */
    pcard_find("Planes/Bee/plane.csv")->used = false;
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(30);
    CHECK_EQ(plane_ctl_list_state(), PLANE_LIST_READY);
    CHECK_STR_EQ(row_name(0), "");
}

/* A list that arrives under the finger: the press on a row is off. */
TEST_CASE(a_press_on_a_row_takes_no_row_of_the_next_list)
{
    static plane_done_t done;
    with_glider();
    pcard_dir("Servos/KST_X10-00003");
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SELECT, 0);
    const gfx_rect_t r = plane_screen_part(PLANE_C_POP_ROW, 2);
    CHECK(!gfx_rect_empty(r));
    touch_at(r.x + 20, r.y + 20, TOUCH_EVENT_DOWN);
    memset(&done, 0, sizeof(done));
    done.op = (uint8_t)PLANE_REQ_SERVOS;
    done.count = 2u;
    done.total = 2u;
    (void)snprintf(done.servo[0], sizeof(done.servo[0]), "%s", id_of(9u));
    (void)snprintf(done.servo[1], sizeof(done.servo[1]), "%s", id_of(8u));
    plane_ctl_done(&done);
    touch_at(r.x + 20, r.y + 20, TOUCH_EVENT_UP);
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_L1)->servo, "");
    CHECK_EQ(plane_screen_pop(), PLANE_POP_SERVOS);
    /* While one is read only NO SERVO can be tapped. */
    plane_ctl_ask_servos();
    CHECK(shows(PLANE_C_POP_ROW, 0));
    CHECK(!shows(PLANE_C_POP_ROW, 1));
    tap(PLANE_C_POP_CLOSE, 0);
    /* LIST the same. */
    CHECK(ui_router_home());
    frames(3);
    const gfx_rect_t q = plane_screen_part(PLANE_C_ROW, 0);
    CHECK(!gfx_rect_empty(q));
    touch_at(q.x + 20, q.y + 20, TOUCH_EVENT_DOWN);
    plane_ctl_ask_list();
    CHECK(!shows(PLANE_C_ROW, 0));
    frames(3);
    touch_at(q.x + 20, q.y + 20, TOUCH_EVENT_UP);
    frames(3);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
}

/* An edit made while the save is on the card's task stays unsaved, and an
 * answer for a plane dropped since changes nothing. */
TEST_CASE(an_answer_is_for_the_plane_it_was_asked_for)
{
    static plane_done_t done;
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    plane_feed_t feed = { true, g_card.mount };
    plane_req_t req;
    plane_ctl_ask_save(false);
    CHECK(plane_ctl_tick(&feed, &req));
    CHECK(!plane_ctl_tick(&feed, &req));        /* one at a time */
    pl_set_port(2u);
    plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                    plane_ctl_buffer_size(), &done);
    plane_ctl_done(&done);
    CHECK(plane_ctl_dirty());
    CHECK(!plane_ctl_saving());
    plane_ctl_ask_save(false);
    CHECK(plane_ctl_tick(&feed, &req));
    plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                    plane_ctl_buffer_size(), &done);
    plane_ctl_new(PLANE_DELTA);
    plane_ctl_done(&done);
    CHECK(plane_ctl_fresh());
    CHECK(plane_ctl_dirty());
    CHECK(!plane_ctl_tick(NULL, &req));
    plane_ctl_done(NULL);
}

/* What was asked for goes with the card: neither a read nor a list waits
 * for the next card and lands on another page then. */
TEST_CASE(a_request_not_sent_ends_with_its_card)
{
    with_glider();
    plane_ctl_ask_open("Discus");
    CHECK(plane_ctl_opening());
    g_card.mounted = false;
    frames(3);
    CHECK(!plane_ctl_opening());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK_STR_EQ(band_text(), "No SD card: insert one.");
    g_card.mounted = true;
    ++g_card.mount;
    frames(5);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(shows(PLANE_C_ROW, 0));
}

/** @brief A tap on row @p row of SELECT's list for the chosen servo. */
static void select_row(int row)
{
    tap(PLANE_C_SELECT, 0);
    frames(3);
    draw();
    tap(PLANE_C_POP_ROW, row);
}

/* A card without a servo's folder: NEW ID makes the ids of a plane one after
 * the other, each with its folder, and the list has them. */
TEST_CASE(select_on_an_empty_card_makes_the_ids)
{
    with_glider();
    settings_set_text(SET_TEXT_SERVO_PREFIX, "KST_X10");
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_DOT, PLANE_K_AILERON_L1);
    tap(PLANE_C_SELECT, 0);
    frames(3);
    draw();
    CHECK(shows(PLANE_C_POP_ROW, 1));
    CHECK(!shows(PLANE_C_POP_ROW, 2));
    tap(PLANE_C_POP_ROW, 1);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    tap(PLANE_C_DOT, PLANE_K_AILERON_R1);   /* another is chosen meanwhile */
    frames(3);
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_L1)->servo, "KST_X10-00000");
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_R1)->servo, "");
    CHECK_STR_EQ(band_text(), "KST_X10-00000 is new and belongs to AILERON "
                              "LEFT. SAVE keeps it in the plane.");
    CHECK(pcard_find("Servos/KST_X10-00000") != NULL);
    CHECK(plane_ctl_dirty());
    select_row(1);
    frames(3);
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_R1)->servo, "KST_X10-00001");
    tap(PLANE_C_SELECT, 0);
    frames(3);
    CHECK(shows(PLANE_C_POP_ROW, 3));
}

TEST_CASE(a_new_id_that_is_not_made_says_why)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    settings_set_text(SET_TEXT_SERVO_PREFIX, "KST_X10");
    g_card.deny = true;
    select_row(1);
    frames(3);
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_L1)->servo, "");
    CHECK_STR_EQ(band_text(), "NO NEW ID, THE CARD DOES NOT WRITE: MOVE ITS "
                              "SLIDER OR INSERT IT AGAIN");
    plane_screen_new_id(PLANE_ST_FULL, "");
    CHECK_STR_EQ(band_text(),
                 "NO NEW ID, THE CARD IS FULL: DELETE FILES IN FILES");
    plane_screen_new_id(PLANE_ST_NO_ID, "");
    CHECK_STR_EQ(band_text(), TR(SVL_NO_FREE_ID));
    settings_set_text(SET_TEXT_SERVO_PREFIX, ".A");
    pl_new_id();
    CHECK_STR_EQ(band_text(), TR(SVL_PREFIX_DOT));
    settings_set_text(SET_TEXT_SERVO_PREFIX, "");
    pl_new_id();
    CHECK_STR_EQ(band_text(), TR(SVL_PREFIX_BAD));
    CHECK(!plane_ctl_new_id_busy());
    /* One at a time; the card out before it is made. */
    settings_set_text(SET_TEXT_SERVO_PREFIX, "KST_X10");
    pl_new_id();
    CHECK(plane_ctl_new_id_busy());
    pl_new_id();
    CHECK_STR_EQ(band_text(), TR(SVL_NEW_BUSY));
    g_card.mounted = false;
    frames(3);
    CHECK_STR_EQ(band_text(), TR(PL_NO_CARD));
    CHECK(!plane_ctl_new_id_busy());
}

/* A typed id has its folder at once, so SELECT lists it for the next plane. */
TEST_CASE(a_typed_id_is_in_the_list)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_TYPE_ID, 0);
    type_text("HV-0000A");
    key(UI_TK_OK);
    frames(3);
    CHECK(pcard_find("Servos/HV-0000A") != NULL);
    tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    tap(PLANE_C_SELECT, 0);
    frames(3);
    bool chosen = false, taken = false;
    char buf[96];
    CHECK_STR_EQ(pl_row_text(2, buf, sizeof(buf), &chosen, &taken),
                 "HV-0000A");
    CHECK(taken);
}

/* A scanned id has its folder at once: NEW ID of another plane, whose servos
 * do not have it, passes it over. */
TEST_CASE(a_scanned_id_is_not_given_again)
{
    with_glider();
    settings_set_text(SET_TEXT_SERVO_PREFIX, "KST_X10");
    scan_flow_reset();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SCAN, 0);
    char line[SERVO_ID_SIZE];
    size_t n = 0u;
    for (; n < PLANE_SHOWN_MAX && plane_screen_scanning(); ++n) {
        /* Faster than the card takes them. */
        (void)snprintf(line, sizeof(line), "%s", id_of(10u + (unsigned)n));
        CHECK(scan_flow_line(line, false, (uint32_t)n * 100u));
    }
    CHECK(n > 4u);
    frames((int)n + 4);
    for (size_t i = 0u; i < n; ++i) {
        char dir[40];
        (void)snprintf(dir, sizeof(dir), "Servos/%s", id_of(10u + (unsigned)i));
        CHECK(pcard_find(dir) != NULL);
    }
    plane_ctl_new(PLANE_DELTA);
    pl_v.chosen = PLANE_K_ELEVON_L1;
    pl_new_id();
    frames(3);
    CHECK_STR_EQ(pos_at(PLANE_K_ELEVON_L1)->servo, id_of(10u + (unsigned)n));
}

/* BATCH waits for NEW ID: its answer changes a servo. */
TEST_CASE(a_batch_does_not_open_before_the_new_id_is_there)
{
    with_glider();
    settings_set_text(SET_TEXT_SERVO_PREFIX, "KST_X10");
    tap(PLANE_C_ROW, 0);
    pl_set_port(1u);
    plane_ctl_ask_save(false);
    frames(4);
    CHECK(!plane_ctl_dirty());
    const gfx_rect_t b = plane_screen_part(PLANE_C_BATCH, 0);
    pl_new_id();
    CHECK(plane_ctl_new_id_busy());
    touch_at(b.x + 20, b.y + 20, TOUCH_EVENT_DOWN);
    touch_at(b.x + 20, b.y + 20, TOUCH_EVENT_UP);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_STR_EQ(band_text(), TR(SVL_NEW_BUSY));
    frames(3);
    CHECK(!plane_ctl_new_id_busy());
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_L1)->servo, "KST_X10-00000");
}

/* NEW ID asked for one plane sets no servo of the next one, owed or with the
 * card at work on it. */
TEST_CASE(a_new_id_of_the_plane_before_changes_nothing)
{
    static plane_done_t done;
    for (int running = 0; running < 2; ++running) {
        with_glider();
        settings_set_text(SET_TEXT_SERVO_PREFIX, "KST_X10");
        tap(PLANE_C_ROW, 0);
        plane_feed_t feed = { true, g_card.mount };
        plane_req_t req = { 0 };
        pl_new_id();
        if (running == 1) {
            CHECK(plane_ctl_tick(&feed, &req));
            CHECK_EQ(req.op, PLANE_REQ_SERVO_NEW);
            plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                            plane_ctl_buffer_size(), &done);
        }
        plane_ctl_new(PLANE_DELTA);
        pl_v.chosen = PLANE_K_ELEVON_L1;
        pl_v.new_for = PLANE_K_ELEVON_L1;
        CHECK(!plane_ctl_new_id_busy());
        if (running == 1) {
            plane_ctl_done(&done);
        }
        frames(4);
        CHECK_STR_EQ(pos_at(PLANE_K_ELEVON_L1)->servo, "");
        CHECK_EQ(pcard_find("Servos/KST_X10-00000") != NULL, running == 1);
    }
}

/* The next id is over the plane's own servos too, and over the card's. */
TEST_CASE(a_new_id_is_over_the_planes_servos)
{
    with_glider();
    settings_set_text(SET_TEXT_SERVO_PREFIX, "KST_X10");
    tap(PLANE_C_ROW, 0);
    pl_v.chosen = PLANE_K_FLAP_R1;
    CHECK(pl_set_servo("HV-00020"));
    pl_v.chosen = PLANE_K_FLAP_L1;
    CHECK(pl_set_servo("HV-0000A"));
    CHECK(pcard_find("Servos/HV-00020") == NULL);
    pl_v.chosen = PLANE_K_AILERON_L1;
    pl_new_id();
    frames(3);
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_L1)->servo, "KST_X10-00021");
}

/* An id typed with no card in makes no folder on the card put in next. */
TEST_CASE(a_typed_id_without_a_card_owes_no_folder)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    g_card.mounted = false;
    frames(2);
    plane_ctl_add_id("HV-0000A");
    frames(2);
    g_card.mounted = true;
    ++g_card.mount;
    frames(6);
    CHECK(pcard_find("Servos/HV-0000A") == NULL);
}

int main(void)
{
    RUN(a_save_asks_before_a_removed_surfaces_servo_goes);
    RUN(a_card_pulled_out_leaves_the_plane_and_a_later_save_works);
    RUN(a_full_card_is_said_and_the_changes_stay);
    RUN(a_save_that_works_takes_back_the_refusal_before_it);
    RUN(a_damaged_file_is_shown_and_not_opened);
    RUN(every_reason_has_its_words);
    RUN(unsaved_changes_are_asked_about_and_kept);
    RUN(a_file_changed_by_another_hand_is_asked_about);
    RUN(read_again_that_fails_keeps_the_plane);
    RUN(a_new_plane_stands_still_while_it_is_created);
    RUN(a_page_read_in_parts_shows_no_row_before_its_end);
    RUN(a_saves_answer_leaves_edit_plane_open);
    RUN(a_change_during_the_last_save_keeps_the_plane);
    RUN(a_read_answered_late_takes_no_other_planes_place);
    RUN(each_file_that_does_not_open_has_its_own_advice);
    RUN(a_list_past_a_page_turns_round);
    RUN(empty_folders_hide_no_plane);
    RUN(a_press_on_a_row_takes_no_row_of_the_next_list);
    RUN(an_answer_is_for_the_plane_it_was_asked_for);
    RUN(a_request_not_sent_ends_with_its_card);
    RUN(select_on_an_empty_card_makes_the_ids);
    RUN(a_new_id_that_is_not_made_says_why);
    RUN(a_typed_id_is_in_the_list);
    RUN(a_scanned_id_is_not_given_again);
    RUN(a_batch_does_not_open_before_the_new_id_is_there);
    RUN(a_new_id_of_the_plane_before_changes_nothing);
    RUN(a_new_id_is_over_the_planes_servos);
    RUN(a_typed_id_without_a_card_owes_no_folder);
    return test_summary("plane_card");
}
