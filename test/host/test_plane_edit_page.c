/**
 * @file
 * @brief EDIT PLANE of a saved plane (plane_screen.h): RENAME by the keyboard
 *         and DELETE by the card that asks, through the glass; the names
 *         refused, a bench that is ARMED or has an output on, changes that are
 *         not on the card, another card's plane of the same name, a card pulled
 *         out, and an answer that comes late.
 *
 * The card is plane_card_rig.h's.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_screen_rig.h"

#include "../../shared/ui/plane/plane_batch_int.h"
#include "../../shared/ui/plane/plane_int.h"

#include "help_check.h"
#include "ui_focus.h"
#include "ui_help.h"
#include "../../shared/ui/plane/plane_screen_test.h"

/* "Discus" with a batch and "Other" on the card, EDIT PLANE of "Discus". */
static void on_edit(void)
{
    pcard_fresh();
    plane_t p = fresh(PLANE_GLIDER);
    pcard_plane("Discus", &p);
    pcard_put("Planes/Discus/batch_001.csv", "rows", 4u);
    p = fresh(PLANE_DELTA);
    pcard_plane("Other", &p);
    on_plane();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SURFACES, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    CHECK_STR_EQ(plane_ctl_name(), "Discus");
}

/* DELETE's hold for @p s seconds. */
static void hold_delete(float s)
{
    const gfx_rect_t r = plane_screen_part(PLANE_C_KEEP, 0);
    CHECK(!gfx_rect_empty(r));
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    for (float t = 0.0f; t < s; t += 0.05f) {
        ui_router_tick(0.05f);
        draw();
    }
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
}

static void rename_to(const char *name)
{
    tap(PLANE_C_RENAME, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_KEYS);
    type_text(name);
    key(UI_TK_OK);
}

/* The next request out and its answer held back, as a slow card does it. */
static plane_done_t g_late;
static void ask_only(plane_req_op_t op)
{
    const plane_feed_t feed = { g_card.mounted, g_card.mount };
    plane_req_t req;
    CHECK(plane_ctl_tick(&feed, &req));
    CHECK_EQ(req.op, op);
    plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                    plane_ctl_buffer_size(), &g_late);
}

/* A press and a release without a frame between or after. */
static void tap_now(plane_ctl_id_t id)
{
    const gfx_rect_t r = plane_screen_part(id, 0);
    CHECK(!gfx_rect_empty(r));
    touch_at(r.x + 9, r.y + 9, TOUCH_EVENT_DOWN);
    touch_at(r.x + 9, r.y + 9, TOUCH_EVENT_UP);
}

/* The bench's words with @p armed, or the PROG 5V on or not known. */
static void bench_is(bool armed, band_supply_state_t prog5v)
{
    ui_bench_status_t st = *ui_router_status();
    st.armed = armed;
    st.supply[BAND_SUPPLY_PROG5V].state = (uint8_t)prog5v;
    ui_router_set_status(&st);
}

static void bench(bool armed, bool prog5v)
{
    bench_is(armed, prog5v ? BAND_SUPPLY_ON : BAND_SUPPLY_OFF);
}

TEST_CASE(rename_takes_the_plane_and_its_batch_along)
{
    on_edit();
    draw();
    CHECK(!shows(PLANE_C_NAME, 0));
    CHECK(!shows(PLANE_C_CANCEL, 0));
    tap(PLANE_C_RENAME, 0);
    CHECK_STR_EQ(pl_v.tk.text, "Discus");       /* the name it has */
    key(UI_TK_CANCEL);
    CHECK_STR_EQ(plane_ctl_name(), "Discus");
    rename_to("Discus 2b");
    CHECK_STR_EQ(band_text(), "THE PLANE'S NAME IS Discus 2b NOW");
    CHECK_STR_EQ(plane_ctl_name(), "Discus 2b");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    CHECK(pcard_find("Planes/Discus 2b/batch_001.csv") != NULL);
    CHECK(pcard_find("Planes/Discus") == NULL);
    /* The plane goes on under its new name: a save, and the list. */
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_AILERONS, 2u));
    tap(PLANE_C_CREATE, 0);
    tap(PLANE_C_SAVE, 0);
    static plane_t p;
    CHECK(on_card("Discus 2b", &p));
    CHECK_EQ(p.count[PLANE_ASK_AILERONS], 2);
    CHECK(pcard_find("Planes/Discus") == NULL);
    CHECK(ui_router_home());
    frames(3);
    uint8_t n = 0u;
    CHECK_STR_EQ(plane_ctl_planes(&n)[0].name, "Discus 2b");
    CHECK_EQ(n, 2);
}

TEST_CASE(rename_refuses_a_name_in_use_and_none_at_all)
{
    on_edit();
    rename_to("OTHER");
    CHECK_STR_EQ(band_text(), "A PLANE OF THIS NAME IS ON THE CARD");
    rename_to("a~1");
    CHECK_STR_EQ(band_text(), "A PLANE'S NAME DOES NOT TAKE THIS CHARACTER: USE ANOTHER");
    CHECK_STR_EQ(plane_ctl_name(), "Discus");
    CHECK(pcard_find("Planes/Discus/plane.csv") != NULL);
    const unsigned writes = g_card.writes;
    rename_to("Discus");                        /* the same: nothing to do */
    CHECK_EQ(g_card.writes, writes);
    CHECK(!plane_ctl_moving());
    rename_to("DISCUS");
    CHECK_STR_EQ(pcard_find("Planes/Discus")->path, "Planes/DISCUS");
}

/* The fill of a control, left of its words. */
static gfx_color_t fill_of(plane_ctl_id_t id)
{
    const gfx_rect_t r = plane_screen_part(id, 0);
    return g_fb[(size_t)(UI_BAND_H + r.y + r.h / 2) * UI_PANEL_W
                + (size_t)r.x + 12u];
}

/* The key to the next step switches nothing on: cyan, not an output's
 * green. */
TEST_CASE(the_next_step_is_cyan)
{
    on_edit();
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_AILERONS, 2u));
    tap(PLANE_C_CREATE, 0);                     /* DONE */
    draw();
    CHECK_EQ(fill_of(PLANE_C_SAVE), UI_ACCENT);
}

/* No filled red button on EDIT PLANE, where BATCH has STOP RUN; the hold on
 * the card is the red one, and it changes while it is held. */
TEST_CASE(delete_is_neutral_until_its_hold_runs)
{
    on_edit();
    draw();
    CHECK_EQ(fill_of(PLANE_C_DELETE), UI_PANEL_HI);
    const gfx_rect_t r = plane_screen_part(PLANE_C_DELETE, 0);
    unsigned ink = 0u;
    for (int i = 0; i < r.w * r.h; ++i) {
        ink += g_fb[(size_t)(UI_BAND_H + r.y + i / r.w) * UI_PANEL_W
                    + (size_t)(r.x + i % r.w)] == UI_DANGER ? 1u : 0u;
    }
    CHECK(ink > 100u);
    tap(PLANE_C_DELETE, 0);
    draw();
    CHECK_EQ(fill_of(PLANE_C_KEEP), UI_PANEL_HI);
    CHECK_EQ(fill_of(PLANE_C_STAY), UI_PANEL_HI);
    const gfx_rect_t k = plane_screen_part(PLANE_C_KEEP, 0);
    touch_at(k.x + 40, k.y + 9, TOUCH_EVENT_DOWN);
    ui_router_tick(1.0f);
    draw();
    CHECK(fill_of(PLANE_C_KEEP) != UI_PANEL_HI);
    CHECK(fill_of(PLANE_C_KEEP) != UI_DANGER_FILL);
    touch_at(k.x + 40, k.y + 9, TOUCH_EVENT_UP);
}

TEST_CASE(delete_asks_once_and_wants_the_hold)
{
    on_edit();
    tap(PLANE_C_DELETE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_DELETE);
    CHECK(pl_question());
    draw();
    tap(PLANE_C_STAY, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    tap(PLANE_C_DELETE, 0);
    CHECK(ui_router_home());                    /* the home tag is BACK */
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    tap(PLANE_C_DELETE, 0);
    hold_delete(1.5f);                          /* let go too early */
    frames(3);
    CHECK_STR_EQ(band_text(), "HOLD DELETE FOR 2s");
    CHECK_EQ(plane_screen_pop(), PLANE_POP_DELETE);
    CHECK(pcard_find("Planes/Discus/plane.csv") != NULL);
    hold_delete(2.2f);
    frames(4);
    CHECK_STR_EQ(band_text(), "Discus DELETED");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(pcard_find("Planes/Discus") == NULL);
    CHECK_STR_EQ(plane_ctl_name(), "");
    uint8_t n = 0u;
    CHECK_STR_EQ(plane_ctl_planes(&n)[0].name, "Other");
    CHECK_EQ(n, 1);
}

/* More files than one request takes: the panel asks until none is left, with
 * the plane off the list from the first answer on. */
TEST_CASE(a_long_deletion_goes_on_behind_the_list)
{
    on_edit();
    for (unsigned i = 2u; i < 60u; ++i) {
        char path[PLANE_BATCH_PATH_SIZE];
        (void)plane_batch_path(path, sizeof(path), "Discus", i);
        pcard_put(path, "rows", 4u);
    }
    tap(PLANE_C_DELETE, 0);
    hold_delete(2.2f);
    pcard_frame();
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(pcard_find("Planes/Discus") != NULL);
    frames(12);
    CHECK(pcard_find("Planes/Discus") == NULL);
    CHECK(shows(PLANE_C_ROW, 0));
    CHECK(!shows(PLANE_C_ROW, 1));
}

TEST_CASE(neither_goes_with_an_output_on_or_a_change_unsaved)
{
    static const plane_ctl_id_t k_both[] = { PLANE_C_RENAME, PLANE_C_DELETE };
    on_edit();
    for (size_t i = 0u; i < 2u; ++i) {
        for (int k = 0; k < 2; ++k) {
            bench(k == 0, k == 1);
            tap(k_both[i], 0);
            CHECK_STR_EQ(band_text(), "SWITCH EVERY OUTPUT OFF FIRST");
            CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
        }
        bench_is(false, BAND_SUPPLY_UNKNOWN);   /* not known is not off */
        tap(k_both[i], 0);
        CHECK_STR_EQ(band_text(), "SWITCH EVERY OUTPUT OFF FIRST");
        bench(false, false);
    }
    /* It comes on while the keyboard or the question is open. */
    tap(PLANE_C_RENAME, 0);
    type_text("New");
    bench(true, false);
    key(UI_TK_OK);
    CHECK_STR_EQ(band_text(), "SWITCH EVERY OUTPUT OFF FIRST");
    bench(false, false);
    tap(PLANE_C_DELETE, 0);
    bench(false, true);
    hold_delete(2.2f);
    frames(3);
    CHECK_STR_EQ(band_text(), "SWITCH EVERY OUTPUT OFF FIRST");
    CHECK(pcard_find("Planes/Discus/plane.csv") != NULL);
    bench(false, false);
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_AILERONS, 2u));
    tap(PLANE_C_RENAME, 0);
    CHECK_STR_EQ(band_text(), "SAVE THE PLANE FIRST");
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    tap(PLANE_C_DELETE, 0);                 /* the changes go with it */
    CHECK_EQ(plane_screen_pop(), PLANE_POP_DELETE);
}

/* A save under way would make the plane again behind its deletion; a batch
 * that runs or has a result not on the card would write into the folder. */
TEST_CASE(neither_goes_while_the_plane_is_in_use)
{
    static const plane_ctl_id_t k_both[] = { PLANE_C_RENAME, PLANE_C_DELETE };
    for (size_t i = 0u; i < 2u; ++i) {
        on_edit();
        plane_ctl_edited();
        plane_ctl_ask_save(false);
        ask_only(PLANE_REQ_SAVE);
        tap_now(k_both[i]);
        CHECK_STR_EQ(band_text(), "SAVING");
        CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
        plane_ctl_done(&g_late);
        (void)band_text();
        CHECK(!plane_ctl_dirty());
        pb.b.step = (uint8_t)PLANE_STEP_RUNNING;
        CHECK(pb_driven());
        tap_now(k_both[i]);
        CHECK_STR_EQ(band_text(), "SWITCH EVERY OUTPUT OFF FIRST");
        CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
        memset(&pb, 0, sizeof(pb));
        pb.owed_for = plane_ctl_held();
        pb.failed = (uint8_t)PLANE_ST_FULL;
        CHECK(pb_unsaved());
        tap_now(k_both[i]);
        CHECK_STR_EQ(band_text(), "SAVE THE PLANE FIRST");
        CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
        memset(&pb, 0, sizeof(pb));
    }
}

/* The card fails in the step that counts and is gone: the plane is held no
 * longer, so no SAVE goes to a name the card may not have. */
TEST_CASE(a_rename_the_card_does_not_confirm_goes_back_to_the_list)
{
    on_edit();
    g_card.cut_rename = "Planes/DISCUS~1";
    rename_to("New");
    CHECK_STR_EQ(band_text(), "THE CARD FAILED IN THE MIDDLE: CHECK IN THE "
                              "LIST WHAT IT HOLDS");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK_STR_EQ(plane_ctl_name(), "");
    g_card.cut_rename = NULL;
    g_card.mounted = true;
    ++g_card.mount;
    frames(4);
    uint8_t n = 0u;
    CHECK_STR_EQ(plane_ctl_planes(&n)[0].name, "New");
    CHECK_EQ(n, 2);
    CHECK_EQ(plane_ctl_list_odd(), 0);
}

/* A file that does not go: the plane is deleted, and the band says so. */
TEST_CASE(a_file_left_is_said)
{
    for (int late = 0; late < 2; ++late) {
        on_edit();
        for (unsigned i = 2u; late != 0 && i < 40u; ++i) {
            char path[PLANE_BATCH_PATH_SIZE];
            (void)plane_batch_path(path, sizeof(path), "Discus", i);
            pcard_put(path, "rows", 4u);
        }
        pcard_find("Planes/Discus/batch_001.csv")->locked = true;
        tap(PLANE_C_DELETE, 0);
        hold_delete(2.2f);
        frames(8);
        CHECK_STR_EQ(band_text(), "THE PLANE IS DELETED, BUT A FILE OF IT DOES NOT "
                             "GO: SEE ITS FOLDER IN FILES");
        CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
        CHECK(!shows(PLANE_C_ROW, 1));
    }
}

/* A new plane and a new name where a deleted plane's files still are: the
 * request goes out until they are gone. */
TEST_CASE(a_name_with_remains_is_taken_in_steps)
{
    for (int kind = 0; kind < 2; ++kind) {
        on_edit();
        pcard_dir("Planes/New");
        pcard_put("Planes/New/plane.del", "", 0u);
        for (unsigned i = 1u; i < 60u; ++i) {
            char path[PLANE_BATCH_PATH_SIZE];
            (void)plane_batch_path(path, sizeof(path), "New", i);
            pcard_put(path, "rows", 4u);
        }
        if (kind == 0) {
            rename_to("New");
            frames(6);
            CHECK_STR_EQ(band_text(), "THE PLANE'S NAME IS New NOW");
            CHECK(pcard_find("Planes/New/batch_001.csv") != NULL);
        } else {
            plane_ctl_new(PLANE_DELTA);
            plane_ctl_set_name("New");
            plane_ctl_ask_save(false);
            frames(6);
            CHECK(!plane_ctl_dirty());
            CHECK(pcard_find("Planes/New/batch_001.csv") == NULL);
        }
        CHECK(pcard_find("Planes/New/plane.csv") != NULL);
        CHECK(pcard_find("Planes/New/batch_002.csv") == NULL);
        CHECK(!pl_locked());
    }
}

TEST_CASE(another_cards_plane_of_the_name_is_kept)
{
    on_edit();
    const plane_t p = fresh(PLANE_MOTOR);
    pcard_plane("Discus", &p);
    ++g_card.mount;
    tap(PLANE_C_DELETE, 0);
    hold_delete(2.2f);
    frames(3);
    CHECK_STR_EQ(band_text(), "THE CARD'S PLANE OF THIS NAME IS NOT THIS ONE: OPEN "
                         "IT FROM THE LIST");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    rename_to("New");
    CHECK(strstr(band_text(), "IS NOT THIS ONE") != NULL);
    static plane_t q;
    CHECK(on_card("Discus", &q));
    CHECK_EQ(q.type, PLANE_MOTOR);
}

TEST_CASE(a_card_pulled_out_leaves_the_plane_held)
{
    on_edit();
    tap(PLANE_C_DELETE, 0);
    hold_delete(1.0f);
    g_card.mounted = false;
    frames(2);
    hold_delete(2.2f);
    frames(3);
    CHECK_STR_EQ(band_text(), TR(PL_NO_CARD));
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    CHECK_STR_EQ(plane_ctl_name(), "Discus");
    CHECK(!plane_ctl_moving());
    /* Asked, and the card gone before the request went out. */
    plane_ctl_ask_rename("New");
    CHECK(plane_ctl_moving());
    frames(2);
    CHECK_STR_EQ(band_text(), pl_store_text(PLANE_ST_NO_CARD));
    CHECK(!plane_ctl_moving());
    g_card.mounted = true;
    ++g_card.mount;
    frames(3);
    CHECK(pcard_find("Planes/Discus/plane.csv") != NULL);
    g_card.deny = true;
    rename_to("New");
    CHECK_STR_EQ(band_text(), TR(PL_E_KEPT_LOCKED));
    CHECK_STR_EQ(plane_ctl_name(), "Discus");
}

/* Why the plane stays, in words that fit a RENAME and a DELETE. */
TEST_CASE(a_refusal_says_what_became_of_the_plane)
{
    on_edit();
    pcard_find("Planes/Discus/plane.csv")->locked = true;
    tap(PLANE_C_DELETE, 0);
    hold_delete(2.2f);
    frames(3);
    CHECK_STR_EQ(band_text(), "THE CARD OR A FILE IS WRITE-PROTECTED, THE "
                              "PLANE IS AS BEFORE: MOVE THE CARD'S SLIDER");
    pcard_find("Planes/Discus/plane.csv")->locked = false;
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    const size_t room = g_card.room;
    g_card.room = pcard_used();
    rename_to("New");
    CHECK_STR_EQ(band_text(), "THE CARD IS FULL, THE PLANE IS AS BEFORE: DELETE FILES IN FILES");
    g_card.room = room;
    g_card.fail_read = true;
    rename_to("New");
    CHECK_STR_EQ(band_text(), "A FOLDER IN PLANES DOES NOT READ: CHECK THE "
                         "CARD ON A COMPUTER");
    g_card.fail_read = false;
    g_card.fail_rename = 1;
    rename_to("New");
    CHECK_STR_EQ(band_text(), "THE CARD DOES NOT WRITE, THE PLANE IS AS "
                              "BEFORE: INSERT IT AGAIN");
    (void)snprintf(g_card.twin[0], sizeof(g_card.twin[0]), "Planes/Discus");
    (void)snprintf(g_card.twin[1], sizeof(g_card.twin[1]), "Planes/DISCUS~1");
    pcard_put("Planes/Discus/plane.ren", "Old\nDiscus\n", 11u);
    rename_to("New");
    CHECK_STR_EQ(band_text(), "TWO FOLDERS SHARE THIS PLANE'S FILES: SAVE "
                         "THEM ON A COMPUTER, SEE THE GUIDE");
    g_card.twin[1][0] = '\0';
    pcard_dir("Planes/New");
    pcard_dir("Planes/New/Planes");     /* the card's root under that name */
    rename_to("New");
    CHECK_STR_EQ(band_text(), "THE CARD'S FOLDER OF THIS NAME IS DAMAGED: "
                         "CHECK THE CARD ON A COMPUTER");
    CHECK_STR_EQ(plane_ctl_name(), "Discus");
    CHECK(pcard_find("Planes/Discus/plane.csv") != NULL);
}

/* The answer held back: nothing on the page acts, and the page stays. */
TEST_CASE(the_page_stands_still_until_the_answer)
{
    on_edit();
    plane_ctl_ask_rename("New");
    ask_only(PLANE_REQ_RENAME);
    draw();
    static const plane_ctl_id_t k_still[] = {
        PLANE_C_RENAME, PLANE_C_DELETE, PLANE_C_TARGET, PLANE_C_CREATE,
    };
    for (size_t i = 0u; i < sizeof(k_still) / sizeof(k_still[0]); ++i) {
        tap_now(k_still[i]);
        CHECK_STR_EQ(band_text(), "SAVING");
        CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
        CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    }
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    plane_ctl_done(&g_late);
    CHECK_STR_EQ(plane_ctl_name(), "New");
    CHECK(!pl_locked());
}

/* The words of the buttons for the Dial, and the guide's two pages. */
TEST_CASE(the_dial_and_the_guide_name_both)
{
    on_edit();
    ui_focus_list_t f;
    memset(&f, 0, sizeof(f));
    CHECK(plane_screen_focus(&f));
    unsigned n = 0u;
    for (int i = 0; i < f.count; ++i) {
        n += (strcmp(f.item[i].label, "RENAME") == 0
              || strcmp(f.item[i].label, "DELETE PLANE") == 0) ? 1u : 0u;
    }
    CHECK_EQ(n, 2);
    CHECK_EQ(pl_help_count(), 2);
    for (int i = 0; i < 2; ++i) {
        ui_help_page_t h;
        CHECK(pl_help_page(i, &h));
        CHECK(h.count > 0);
    }
    check_pages(plane_screen(), "plane");
    tap(PLANE_C_DELETE, 0);
    memset(&f, 0, sizeof(f));
    CHECK(plane_screen_focus(&f));
    CHECK_EQ(f.count, 2);
    CHECK_STR_EQ(f.item[0].label, "CANCEL");
    CHECK_STR_EQ(f.item[1].label, "DELETE PLANE");
}

int main(void)
{
    RUN(rename_takes_the_plane_and_its_batch_along);
    RUN(rename_refuses_a_name_in_use_and_none_at_all);
    RUN(the_next_step_is_cyan);
    RUN(delete_is_neutral_until_its_hold_runs);
    RUN(delete_asks_once_and_wants_the_hold);
    RUN(a_long_deletion_goes_on_behind_the_list);
    RUN(neither_goes_with_an_output_on_or_a_change_unsaved);
    RUN(neither_goes_while_the_plane_is_in_use);
    RUN(a_rename_the_card_does_not_confirm_goes_back_to_the_list);
    RUN(a_file_left_is_said);
    RUN(a_name_with_remains_is_taken_in_steps);
    RUN(another_cards_plane_of_the_name_is_kept);
    RUN(a_card_pulled_out_leaves_the_plane_held);
    RUN(a_refusal_says_what_became_of_the_plane);
    RUN(the_page_stands_still_until_the_answer);
    RUN(the_dial_and_the_guide_name_both);
    return test_summary("plane_edit_page");
}
