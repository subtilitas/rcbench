/**
 * @file test_plane_batch_sum.c
 * @brief SUMMARY of a batch on the PLANE screen (plane_sum_int.h), on the
 *        simulated plane of plane_batch_run_rig.h: the END opens on it, what
 *        a tap on it does, the figures of simulated runs, a batch read off the
 *        card after the plane changed, and a plane or a batch opened out of
 *        LOGS.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

#include "../../shared/ui/plane/plane_sum_int.h"

#include "log_select.h"
#include "log_viewer_screen.h"
#include "servo_orig_keep.h"
#include "servo_run.h"

static plane_batch_data_t g_d;

/* A batch run to its END: every servo passes, the 2 ailerons and the rudder
 * at their ports, the elevator skipped. */
static void to_end(plane_run_t run)
{
    bp_up();
    bp_open();
    bp_start(run, true);
    bp_center();
    for (int i = 0; i < 8 && pb.b.step != PLANE_STEP_END; ++i) {
        if (pb.b.step == PLANE_STEP_PLUG) {
            bp_tap(PLANE_C_SKIP, 0);
            continue;
        }
        if (pb.b.step == PLANE_STEP_SIDE) {
            bp_tap(PLANE_C_GO_ON, 0);
        }
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        bp_go();
        CHECK(bp_run_out());
        CHECK(pb.b.ended == PLANE_ENDED_PASS);
        bp_ms(500u);
        bp_clip(PLANE_K_NONE);
        bp_tap(PLANE_C_GO_ON, 0);
        bp_ms(300u);
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
}

/* The power off and on, RUNS shown. */
static void again(void)
{
    scr->leave();
    bp_ms(500u);
    bp_open();
}

TEST_CASE(the_end_opens_on_the_summary)
{
    to_end(PLANE_RUN_RUDDER_AUTO);
    CHECK(ps_shows() && ps_live() && ps_last());
    const plane_sum_t *s = ps_sum();
    CHECK_EQ(s->total, 4u);
    CHECK_EQ(s->count[PLANE_PASSED], 3u);
    CHECK_EQ(s->count[PLANE_SKIPPED], 1u);
    CHECK_EQ(s->next, PLANE_NEXT_SKIPPED);
    CHECK_EQ(s->next_key, PLANE_K_ELEVATOR_1);
    CHECK(!s->changed);
    /* The throws of the runs, up against up: 20.0° and 18.0° asked. */
    const plane_sum_row_t *w = &s->row[0];
    CHECK_EQ(w->side[0].key, PLANE_K_AILERON_L1);
    for (unsigned i = 0u; i < 2u; ++i) {
        CHECK(!w->side[i].axis);
        CHECK_NEAR(w->side[i].fig[0].v / 10.0, 20.0, 0.6);
        CHECK_NEAR(w->side[i].fig[1].v / 10.0, 18.0, 0.6);
        CHECK(!w->side[i].fig[0].out && !w->side[i].fig[1].out);
    }
    CHECK_EQ(w->diff[0].why, PLANE_CMP_OK);
    CHECK(w->diff[0].v <= 10);
    bp_page();
    /* Not one control of it drives: a row, its page, back, the list. */
    CHECK(!bp_shows(PLANE_C_HOLD, 0) && !bp_shows(PLANE_C_AGAIN, 0));
    bp_tap(PLANE_C_SUM_ROW, 0);
    CHECK_EQ(ps.view, PS_VIEW_ONE);
    CHECK(bp_shows(PLANE_C_AGAIN, PLANE_K_AILERON_L1));
    CHECK(bp_shows(PLANE_C_AGAIN, PLANE_K_AILERON_R1));
    CHECK(bp_shows(PLANE_C_OPEN_RUN, PLANE_K_AILERON_R1));
    CHECK(!bp_shows(PLANE_C_DONE, 0));
    bp_page();
    bp_tap(PLANE_C_SUM_BACK, 0);
    CHECK_EQ(ps.view, PS_VIEW_ALL);
    bp_tap(PLANE_C_SUM_ROW, 0);
    CHECK(scr->back());             /* the home tag, one level */
    CHECK_EQ(ps.view, PS_VIEW_ALL);
    CHECK_EQ(pl_v.page, PLANE_PAGE_BATCH);
    bp_tap(PLANE_C_VIEW, 1);
    CHECK(!ps_shows());
    CHECK(bp_shows(PLANE_C_AGAIN, PLANE_K_RUDDER_1));
    bp_page();
    bp_tap(PLANE_C_VIEW, 0);
    CHECK(ps_shows());
    bp_all_off("SUMMARY");
    /* REPEAT of a row's page goes to the steps with their own hold; the next
     * END opens on SUMMARY again. */
    bp_tap(PLANE_C_SUM_ROW, 0);
    bp_tap(PLANE_C_AGAIN, PLANE_K_AILERON_R1);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(pb.b.step, PLANE_STEP_SIDE);   /* it lay for the rudder */
    bp_all_off("REPEAT out of SUMMARY");
    CHECK_EQ(ps.view, PS_VIEW_ALL);
    bp_down();
}

/* Every row says that a tap opens it, by a ">" at its right end, and takes the
 * tap over its whole height and the gap to the next. */
TEST_CASE(a_row_looks_like_what_it_does)
{
    to_end(PLANE_RUN_LIMIT_RUN);
    const plane_sum_t *s = ps_sum();
    scr->render(&cv, 0);
    for (int i = 0; i < (int)s->rows; ++i) {
        const gfx_rect_t r = ps_row_rect(s, i);
        const gfx_rect_t hit = pl_rect(PLANE_C_SUM_ROW, i);
        CHECK_EQ(hit.h, PS_ROW_H);
        CHECK(hit.y < r.y && hit.y + hit.h > r.y + r.h);
        int ink = 0;
        for (int y = r.y + 4; y < r.y + r.h - 4; ++y) {
            for (int x = r.x + r.w - PS_SIGN_W; x < r.x + r.w - 4; ++x) {
                ink += gfx_pixel_get(&cv, x, y) == UI_ACCENT ? 1 : 0;
            }
        }
        CHECK(ink > 8);
    }
    const gfx_rect_t a = pl_rect(PLANE_C_SUM_ROW, 0);
    for (int edge = 0; edge < 2; ++edge) {
        const int y = edge == 0 ? a.y : a.y + a.h - 1;
        CHECK_EQ(ps.view, PS_VIEW_ALL);
        ev(a.x + a.w - 3, y, TOUCH_EVENT_DOWN, 1);
        ev(a.x + a.w - 3, y, TOUCH_EVENT_UP, 1);
        CHECK_EQ(ps.view, PS_VIEW_ONE);
        CHECK(scr->back());
    }
    bp_down();
}

/* TEST's travel and currents reach the card and the summary, and the supply
 * is the servo's own. */
TEST_CASE(a_test_fills_its_figures)
{
    bp_up_on(true);
    bp_open();
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1, 60u),
             PLANE_OK);
    bp_start(PLANE_RUN_TEST, false);
    /* The rig's meter watches PORT 1 alone. */
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    bp_center();
    /* Values of a failed run before: a TEST sets nothing in the servo. */
    plane_ctl_batch()->row[PLANE_K_AILERON_L1].restore[0] = 91u;
    plane_ctl_batch()->row[PLANE_K_AILERON_L1].restore[1] = 92u;
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_ms(500u);
    CHECK(bp_batch(1u, &g_d));
    const plane_row_t *r = &g_d.row[PLANE_K_AILERON_L1];
    CHECK_EQ(r->restore[0], 91u);
    CHECK_EQ(r->restore[1], 92u);
    CHECK(r->travel_ms > 0u && r->travel_ms < 5000u);
    CHECK(r->hold_ma > 0u && r->peak_ma >= r->hold_ma);
    CHECK_EQ(r->supply_dv, 60u);
    CHECK(!r->own && !r->line);
    CHECK_EQ(r->free_ma[0], 0u);
    CHECK(g_d.shape.known);
    CHECK_EQ(g_d.shape.type, PLANE_MOTOR);
    CHECK_EQ(plane_ctl_batch()->shape.type, PLANE_MOTOR);
    static plane_t then;
    static plane_sum_t s;
    plane_batch_then(&g_d, plane_ctl_plane(), &then);
    plane_sum_make(&s, &g_d, &then, plane_ctl_plane());
    CHECK_EQ(s.row[0].side[0].fig[0].v, r->travel_ms);
    CHECK_EQ(s.row[0].side[0].fig[1].v,
             r->hold_ma);                   /* this supply reads no rest */
    CHECK_EQ(s.row[0].side[0].amps, PLANE_AMPS_RAIL);
    bp_down();
}

/* RUNS shows the last batch without going on with it. */
TEST_CASE(runs_shows_the_last_batch)
{
    to_end(PLANE_RUN_LIMIT_RUN);
    again();
    CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
    bp_page();
    const unsigned arms = ra.arms;
    bp_tap(PLANE_C_SUMMARY, 0);
    bp_ms(300u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_SUMMARY);
    CHECK_EQ(ps.file, PB_FILE_READY);
    CHECK(ps_shows() && !ps_live() && ps_last());
    CHECK_EQ(ps_sum()->count[PLANE_PASSED], 3u);
    CHECK(ps_sum()->row[0].side[0].by_pulse);       /* no RUDDER AUTO yet */
    CHECK_EQ(ps_sum()->row[0].diff[0].why, PLANE_CMP_WAY);
    bp_page();
    CHECK(!bp_shows(PLANE_C_VIEW, 1));
    bp_tap(PLANE_C_SUM_ROW, 0);
    CHECK(!bp_shows(PLANE_C_AGAIN, PLANE_K_AILERON_L1));    /* read only */
    CHECK(bp_shows(PLANE_C_OPEN_RUN, PLANE_K_AILERON_L1));
    bp_page();
    CHECK(scr->back());
    CHECK_EQ(pl_v.page, PLANE_PAGE_SUMMARY);
    CHECK(scr->back());
    CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
    CHECK_EQ(ra.arms, arms);
    /* The plane changed since: a servo less, then another type of tail. */
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_R1, "", NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_count(plane_ctl_edit(), PLANE_ASK_TAIL, PLANE_TAIL_V),
             PLANE_OK);
    ps_open(1u);
    bp_ms(300u);
    CHECK_EQ(ps.file, PB_FILE_READY);
    CHECK(ps_sum()->changed);
    CHECK_EQ(ps_sum()->rows, 3u);
    CHECK_EQ(ps_sum()->row[0].side[1].mark, PLANE_MARK_OTHER_SERVO);
    CHECK_EQ(ps_sum()->row[1].side[0].key, PLANE_K_ELEVATOR_1);
    CHECK_EQ(ps_sum()->row[1].side[0].mark, PLANE_MARK_OTHER_SERVO);
    bp_page();
    for (int i = 0; i < 3; ++i) {
        bp_tap(PLANE_C_SUM_ROW, i);
        bp_page();
        bp_tap(PLANE_C_SUM_BACK, 0);
    }
    bp_tap(PLANE_C_DONE, 0);
    CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
    bp_down();
}

/* A file that is not there, one that does not read, and no card. */
TEST_CASE(a_batch_that_does_not_read)
{
    bp_up();
    bp_open();
    ps_open(7u);
    CHECK_EQ(ps.file, PB_FILE_READING);
    scr->render(&cv, 0);
    bp_ms(300u);
    CHECK_EQ(ps.file, PB_FILE_MISSING);
    CHECK_EQ(ps_sum()->rows, 0u);
    bp_page();
    char path[PLANE_BATCH_PATH_SIZE];
    (void)plane_batch_path(path, sizeof(path), "Bixler", 8u);
    pcard_put(path, "rcbench batch, format 2\n", 24u);
    ps_open(8u);
    bp_ms(300u);
    CHECK_EQ(ps.file, PB_FILE_BAD);
    CHECK_EQ(ps.bad.err, PLANE_FILE_ERR_TRUNCATED);
    bp_page();
    g_card.mounted = false;
    bp_ms(100u);
    ps_open(8u);
    bp_ms(300u);
    CHECK_EQ(ps.file, PB_FILE_BAD);
    CHECK_EQ(ps.bad_st, PLANE_ST_NO_CARD);
    bp_page();
    bp_tap(PLANE_C_DONE, 0);
    bp_down();
}

/* Out of LOGS: the plane held, another one, and one held with changes. */
TEST_CASE(logs_open_a_plane_and_a_batch)
{
    static plane_t other;
    to_end(PLANE_RUN_LIMIT_RUN);
    again();
    CHECK(scr->back());
    CHECK_EQ(plane_init(&other, PLANE_DELTA), PLANE_OK);
    pcard_plane("Zagi", &other);
    plane_screen_show(NULL, 1);
    plane_screen_show("", 1);
    CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
    plane_screen_show("Bixler", 1);
    bp_ms(300u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_SUMMARY);
    CHECK_EQ(ps_sum()->count[PLANE_PASSED], 3u);
    plane_screen_show("Bixler", -1);
    bp_ms(300u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
    plane_screen_show("Zagi", -1);
    bp_ms(300u);
    CHECK_STR_EQ(plane_ctl_name(), "Zagi");
    CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
    plane_screen_show("Bixler", 1);
    bp_ms(300u);
    CHECK_STR_EQ(plane_ctl_name(), "Bixler");
    CHECK_EQ(pl_v.page, PLANE_PAGE_SUMMARY);
    /* Changes: asked first; STAY keeps them and drops the wish. */
    for (int way = 0; way < 3; ++way) {
        CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_ELEVATOR_1,
                                 way == 0 ? "KST_X10-0000E" : "KST_X10-0000F",
                                 NULL), PLANE_OK);
        plane_ctl_edited();
        plane_screen_show("Zagi", -1);
        CHECK_EQ(pl_v.pop, PLANE_POP_LEAVE);
        CHECK_STR_EQ(plane_ctl_name(), "Bixler");
        if (way == 0) {
            bp_tap(PLANE_C_STAY, 0);
            CHECK(plane_ctl_dirty());
            CHECK_EQ(pl_v.want[0], '\0');
            continue;
        }
        bp_tap(way == 1 ? PLANE_C_KEEP : PLANE_C_DISCARD, 0);
        bp_ms(500u);
        CHECK_STR_EQ(plane_ctl_name(), "Zagi");
        plane_screen_show("Bixler", -1);
        bp_ms(300u);
        CHECK_STR_EQ(plane_ctl_plane()->pos[PLANE_K_ELEVATOR_1].servo,
                     "KST_X10-0000F");
    }
    /* A plane that is not on the card: LIST, and no wish left. */
    plane_screen_show("Gone", 1);
    bp_ms(300u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_LIST);
    CHECK_EQ(pl_v.want[0], '\0');
    bp_down();
}

/* A run whose file is gone, and one while the result is not on the card. */
TEST_CASE(a_run_that_does_not_open)
{
    to_end(PLANE_RUN_LIMIT_RUN);
    bp_ms(500u);
    bp_tap(PLANE_C_SUM_ROW, 0);
    band_clear();
    bp_tap(PLANE_C_OPEN_RUN, PLANE_K_AILERON_L1);
    CHECK_STR_EQ(ui_router_alert(), TR(PS_RUN_GONE));
    CHECK_EQ(ui_router_current(), SCREEN_PLANE);
    band_clear();
    pb.failed = (uint8_t)PLANE_ST_FULL;
    bp_tap(PLANE_C_OPEN_RUN, PLANE_K_AILERON_L1);
    CHECK_STR_EQ(ui_router_alert(), TR(PB_SAVE_FIRST));
    pb.failed = (uint8_t)PLANE_ST_OK;
    bp_down();
}

/* LIMIT RUN on a servo that binds: SEARCH ONLY leaves the values to restore,
 * SEARCH+PROG sets the ends, and its pass takes them off. */
TEST_CASE(only_a_run_that_sets_the_servo_ends_a_restore)
{
    /* SEARCH ONLY, SEARCH+PROG, and SEARCH+PROG of a servo whose both ends
     * are free: it passes and writes nothing. */
    for (int i = 0; i < 3; ++i) {
        const int writes = i > 0, sets = i == 1;
        bp_up();
        if (i < 2) {
            bp.servo[PLANE_K_AILERON_R1].sv.cfg.stop_lo_us = 1120.0f;
            bp.servo[PLANE_K_AILERON_R1].sv.cfg.stop_hi_us = 1890.0f;
        }
        bp_open();
        bp_start(PLANE_RUN_LIMIT_RUN, writes != 0);
        bp_center();
        bp_go();
        CHECK(bp_run_out());
        bp_tap(PLANE_C_GO_ON, 0);
        CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
        pb_row_now()->restore[0] = 91u;
        pb_row_now()->restore[1] = 92u;
        bp_go();
        CHECK(bp_run_out());
        CHECK_EQ(pb.b.ended, writes != 0 ? PLANE_ENDED_PASS
                                         : PLANE_ENDED_BINDS);
        CHECK_EQ(pb.res.verdict == SERVO_RUN_V_FREE, i == 2);
        bp_ms(500u);
        CHECK(bp_batch(1u, &g_d));
        const plane_row_t *r = &g_d.row[PLANE_K_AILERON_R1];
        CHECK_EQ(r->restore[0], sets ? 0u : 91u);
        CHECK_EQ(r->restore[1], sets ? 0u : 92u);
        bp_down();
    }
}

/* The card with the runs on it, as LOGS reads it. */
static char g_in[64], g_from[64], g_opened[64], g_there[48];
static log_mem_ctx_t g_mem;

static void card_folder(const char *dir, void *ctx)
{
    (void)ctx;
    (void)snprintf(g_in, sizeof(g_in), "%s", dir);
}

static int card_list(log_viewer_file_t *out, int max_entries,
                     log_viewer_page_t *page, void *ctx)
{
    (void)ctx;
    log_select_page_t sel;
    log_select_page_begin(&sel, out, max_entries, page);
    log_viewer_file_t f = { .size = 14u };
    (void)snprintf(f.name, sizeof(f.name), "%s", g_there);
    log_select_page_offer(&sel, &f);
    (void)log_select_page_end(&sel, page);
    return 1;
}

static bool card_open(const char *name, log_source_t *src, void *ctx)
{
    static const char k_text[] = "a,b\n1,2\n2,3\n";
    (void)ctx;
    (void)snprintf(g_opened, sizeof(g_opened), "%s", name);
    memcpy(g_from, g_in, sizeof(g_from));
    log_source_memory(src, &g_mem, k_text, sizeof(k_text) - 1u);
    return true;
}

/* OPEN THE RUN: the run's own file in LOGS, and back to the same page. */
TEST_CASE(a_run_opens_in_logs)
{
    static const log_viewer_io_t k_io = { .list = card_list,
                                          .open = card_open,
                                          .folder = card_folder };
    static const log_viewer_io_t k_none = { 0 };
    to_end(PLANE_RUN_LIMIT_RUN);
    bp_ms(500u);
    log_viewer_set_io(&k_io);
    /* In the servo's own folder, or in the User log folder. */
    static const char *const k_name[] = { "limit run_003.csv",
                                          "LIMIT007.CSV" };
    plane_row_t *r = &plane_ctl_batch()->row[PLANE_K_AILERON_R1];
    bp_tap(PLANE_C_SUM_ROW, 0);
    for (int i = 0; i < 2; ++i) {
        (void)snprintf(r->run, sizeof(r->run), "%s", k_name[i]);
        (void)snprintf(g_there, sizeof(g_there), "%s", k_name[i]);
        bp_tap(PLANE_C_OPEN_RUN, PLANE_K_AILERON_R1);
        CHECK_EQ(ui_router_current(), SCREEN_LOGS);
        CHECK_STR_EQ(g_opened, k_name[i]);
        CHECK_EQ(strncmp(g_from, CARD_SERVOS, sizeof(CARD_SERVOS) - 1u) == 0,
                 i == 0);
        ui_router_goto(SCREEN_PLANE);
        bp_ms(300u);
        CHECK_EQ(pl_v.page, PLANE_PAGE_SUMMARY);
        CHECK_EQ(ps.file, PB_FILE_READY);
        CHECK_EQ(ps.view, PS_VIEW_ONE);
        CHECK_EQ(ps.row, 0u);
        CHECK_STR_EQ(plane_ctl_look()->row[PLANE_K_AILERON_R1].run, k_name[1]);
    }
    log_viewer_set_io(&k_none);
    bp_down();
}

/** @brief The row of the left aileron has these two values to restore. */
static void owes(uint16_t left, uint16_t right)
{
    const plane_row_t *r = &plane_ctl_batch()->row[PLANE_K_AILERON_L1];
    CHECK_EQ(r->restore[0], left);
    CHECK_EQ(r->restore[1], right);
}

/* A servo with a failed run, off the plane for a batch and back: the next batch,
 * or the one under way, has its values to restore out of the panel's record.
 * A row that had them back asks for nothing again. */
TEST_CASE(a_servo_put_back_on_the_plane_still_owes_its_values)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    static servo_orig_list_t l;
    for (int under_way = 0; under_way < 2; ++under_way) {
        bp_up();
        bp_open();
        char id[SERVO_ID_SIZE];
        memcpy(id, plane_ctl_plane()->pos[PLANE_K_AILERON_L1].servo, sizeof(id));
        CHECK(id[0] != '\0');
        servo_orig_read_t r = { .now = { 120u, 110u, 0x465u, 0xA41u } };
        (void)snprintf(r.who.id, sizeof(r.who.id), "%s", id);
        const uint16_t want[SERVO_ORIG_FIELDS] = { 96u, 104u, 0x465u, 0xA41u };
        const int8_t side[2] = { -1, -1 };
        memset(&l, 0, sizeof(l));
        servo_orig_write(&l, &r, want, 0u);
        servo_orig_landed(&l, want);
        servo_orig_end(&l, false, true, side);
        memset(mem, 0, sizeof(mem));
        CHECK(servo_orig_put(&l, mem[0]) != 0u);
        servo_orig_keep_start(mem, NULL, 0u);
        bp_start(PLANE_RUN_LIMIT_RUN, true);
        owes(120u, 110u);               /* in no batch yet */
        /* Back in it, as a run of the position reads: 0 stays 0. */
        memset(plane_ctl_batch()->row[PLANE_K_AILERON_L1].restore, 0,
               sizeof(plane_ctl_batch()->row[0].restore));
        pb_owe_save();
        again();
        bp_start(PLANE_RUN_LIMIT_RUN, true);
        owes(0u, 0u);
        again();
        CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1, "", NULL),
                 PLANE_OK);
        bp_start(PLANE_RUN_LIMIT_RUN, true);
        owes(0u, 0u);
        if (under_way == 0) {
            again();
        }
        CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1, id, NULL),
                 PLANE_OK);
        if (under_way == 0) {
            bp_start(PLANE_RUN_LIMIT_RUN, true);
        } else {
            pb_owe_save();
            bp_ms(500u);
        }
        owes(120u, 110u);
        servo_orig_keep_start(NULL, NULL, 0u);
        bp_down();
    }
}

int main(void)
{
    RUN(the_end_opens_on_the_summary);
    RUN(a_row_looks_like_what_it_does);
    RUN(a_test_fills_its_figures);
    RUN(runs_shows_the_last_batch);
    RUN(a_batch_that_does_not_read);
    RUN(logs_open_a_plane_and_a_batch);
    RUN(a_run_that_does_not_open);
    RUN(only_a_run_that_sets_the_servo_ends_a_restore);
    RUN(a_run_opens_in_logs);
    RUN(a_servo_put_back_on_the_plane_still_owes_its_values);
    return test_summary("plane_batch_sum");
}
