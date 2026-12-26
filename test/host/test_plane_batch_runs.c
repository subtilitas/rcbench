/**
 * @file test_plane_batch_runs.c
 * @brief RUNS, the choice of a batch's run, in English and in German, and
 *        what a plane on a servo node adds to a batch's pages: the words,
 *        their colour, the buttons and what a tap on them does
 *        (plane_page_rig.h).
 *
 * The failures this is about: a last batch shown as another one, a run that
 * starts while something is missing, and a node whose state is not named.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_page_rig.h"

#define AIL PLANE_K_AILERON_L1

/* ----------------------------------------------------------------- RUNS */

/* Whether each row of a text broken at RUNS' width of the last batch
 * stands on the page, in the dim ink. */
static bool says_rows(const char *text, int rows)
{
    const int w = UI_PANEL_W - PL_SET_W - 30
                  - (gfx_rect_empty(pl_rect(PLANE_C_SUMMARY, 0)) ? 28 : 184);
    for (int i = 0; i < rows && *text != '\0'; ++i) {
        char row[128];
        const size_t n = ui_wrap_len(text, w / 10);
        (void)snprintf(row, sizeof(row), "%.*s", (int)n, text);
        if (!pg_says(PG_ALL, row, UI_FONT_BAND, UI_TEXT_DIM)) {
            return false;
        }
        text += n;
        text += (*text == ' ') ? 1 : 0;
    }
    return *text == '\0';
}

/* What the last batch is: read, gone, not to be read, or its open ones. */
TEST_CASE(runs_says_what_the_last_batch_is)
{
    char want[128], us[32];
    pg_place(false);
    EACH_LANGUAGE {
        for (int i = 0; i < 6; ++i) {
            pg_pose(PLANE_STEP_NONE, PLANE_RUN_LIMIT_RUN, AIL);
            pb.on = false;
            pl_go(PLANE_PAGE_RUNS);
            pb.file = (uint8_t)(i == 0   ? PB_FILE_READING
                                : i == 1 ? PB_FILE_MISSING
                                : i <= 3 ? PB_FILE_BAD : PB_FILE_READY);
            pb.bad.err = i == 2 ? PLANE_FILE_ERR_CHECKSUM : PLANE_FILE_OK;
            pb.bad.line = 12u;
            pb.bad_st = (uint8_t)PLANE_ST_READ;
            plane_ctl_batch()->pulses = (uint8_t)(i == 5
                                                      ? PLANE_PULSES_WIDE
                                                      : PLANE_PULSES_STANDARD);
            plane_ctl_edit()->pos[AIL].state = (uint8_t)PLANE_FREE;
            pg_draw();
            CHECK_EQ(pg_says(PG_ALL, TR(PL_READING), UI_FONT_BAND,
                             UI_TEXT_DIM), i == 0);
            const char *fault =
                i == 2 ? pl_fault_line(pb.bad.err, 12u, us, sizeof(us))
                       : pl_store_text(PLANE_ST_READ);
            CHECK_EQ(says_rows(fault, 4),
                     i == 2 || i == 3);
            plane_key_t keys[PLANE_SHOWN_MAX];
            const unsigned n = (unsigned)plane_list(plane_ctl_plane(), keys);
            (void)snprintf(want, sizeof(want), TR(PB_BATCH_LINE), 7u, n - 1u,
                           n);
            CHECK_EQ(pg_says(PG_ALL, want, UI_FONT_BAND, UI_TEXT), i >= 4);
            (void)snprintf(want, sizeof(want), "LIMIT RUN  %s",
                           pb_pulse_text(plane_ctl_batch()->pulses, us,
                                         sizeof(us)));
            CHECK_EQ(pg_says(PG_ALL, want, UI_FONT_BAND,
                             i == 5 ? UI_WARN : UI_TEXT_DIM), i >= 4);
            CHECK_EQ(shows(PLANE_C_CONTINUE, 0), i == 1 || i >= 4);
        }
    }
}

/* RUDDER AUTO names the servos without a surface; the others say nothing. */
TEST_CASE(runs_names_the_servos_rudder_auto_leaves_out)
{
    char a[48], want[128];
    pg_place(false);
    EACH_LANGUAGE {
        for (int run = 1; run <= 3; ++run) {
            pg_pose(PLANE_STEP_NONE, (plane_run_t)run, AIL);
            pb.on = false;
            pl_go(PLANE_PAGE_RUNS);
            pg_draw();
            (void)snprintf(a, sizeof(a), "%s", name_of(PLANE_K_OTHER_1));
            (void)snprintf(want, sizeof(want), TR(PB_SKIPS), a);
            char row[64];
            const size_t n = ui_wrap_len(want, (PL_SET_W - 8) / 10);
            (void)snprintf(row, sizeof(row), "%.*s", (int)n, want);
            row[strlen(row) - 1u] = '\0';       /* a comma may follow */
            CHECK_EQ(pg_says(PG_ALL, row, UI_FONT_BAND, UI_WARN), run == 1);
            CHECK_EQ(shows(PLANE_C_WRITES, 0), run == 2);
        }
    }
}

/* While a new batch is written nothing of RUNS acts, and START says so. */
TEST_CASE(runs_waits_for_the_card)
{
    char buf[48];
    pg_place(false);
    EACH_LANGUAGE {
        pg_pose(PLANE_STEP_NONE, PLANE_RUN_LIMIT_RUN, AIL);
        pb.on = false;
        pl_go(PLANE_PAGE_RUNS);
        pb.file = (uint8_t)PB_FILE_READING;
        pg_tap(PLANE_C_START, 0);
        CHECK_STR_EQ(band_text(), TR(PL_READING));
        pb.file = (uint8_t)PB_FILE_READY;
        CHECK_STR_EQ(pb_label(PLANE_C_START, 0, buf, sizeof(buf)),
                     TR(PB_START));
        pb.starting = true;
        CHECK_STR_EQ(pb_label(PLANE_C_START, 0, buf, sizeof(buf)),
                     TR(PB_WRITING));
        pg_draw();
        pg_tap(PLANE_C_START, 0);
        CHECK_STR_EQ(band_text(), TR(PB_WRITING));
        pg_tap(PLANE_C_RUN, PLANE_RUN_RUDDER_AUTO);
        CHECK_STR_EQ(band_text(), TR(PB_WRITING));
        CHECK_EQ(pb.run, PLANE_RUN_LIMIT_RUN);
        pb_start();
        CHECK_STR_EQ(band_text(), TR(PB_WRITING));
        pb_continue();
        CHECK_STR_EQ(band_text(), TR(PB_WRITING));
        CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
        CHECK_EQ(plane_ctl_plane()->batch, 7u);
    }
}

/* START without a servo that takes part, or past batch 999, and CONTINUE
 * without a servo: refused with the reason, the plane as it was. */
TEST_CASE(runs_refuses_what_cannot_start)
{
    pg_place(false);
    plane_t full = *plane_ctl_plane(), bare = full;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(&full, keys);
    for (size_t i = 0u; i < n; ++i) {
        CHECK_EQ(plane_set_servo(&bare, keys[i], "", NULL), PLANE_OK);
    }
    EACH_LANGUAGE {
        for (int i = 0; i < 3; ++i) {
            *plane_ctl_edit() = i == 1 ? full : bare;
            pg_pose(PLANE_STEP_NONE, PLANE_RUN_LIMIT_RUN, AIL);
            pb.on = false;
            pl_go(PLANE_PAGE_RUNS);
            pb.file = (uint8_t)PB_FILE_READY;
            plane_ctl_edit()->batch = i == 1 ? PLANE_BATCH_LAST : 7u;
            const plane_t was = *plane_ctl_plane();
            (void)band_text();
            pg_tap(i == 2 ? PLANE_C_CONTINUE : PLANE_C_START, 0);
            CHECK_STR_EQ(band_text(), i == 1 ? TR(PB_NO_NUMBER)
                                             : TR(PB_NO_ONE));
            CHECK(!pb.starting && !pb.owed);
            CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
            CHECK(memcmp(plane_ctl_plane(), &was, sizeof(was)) == 0);
        }
    }
}

/* A dot that cannot be chosen now says why; the step and the servo stay. */
TEST_CASE(a_dot_that_cannot_be_chosen_says_why)
{
    pg_place(false);
    EACH_LANGUAGE {
        for (int i = 0; i < 4; ++i) {
            pg_pose(i == 3   ? PLANE_STEP_WIRE
                    : i == 2 ? PLANE_STEP_READY : PLANE_STEP_CENTER,
                    PLANE_RUN_RUDDER_AUTO, AIL);
            pb.b.all = i < 2;
            pb.only = i == 1;
            const uint8_t step = pb.b.step;
            (void)band_text();
            pg_tap(PLANE_C_DOT, PLANE_K_OTHER_1);   /* it has no surface */
            CHECK_STR_EQ(band_text(), i == 0   ? TR(PB_CENTER_FIRST)
                                      : i == 3 ? TR(PB_WIRE_FIRST)
                                               : TR(PB_NOT_IN));
            CHECK_EQ(pb.b.step, step);
            CHECK_EQ(pb.b.key, AIL);
            CHECK(!pb.owed);
        }
    }
}

/* The run cannot be set up: its own row, red, with the number. */
TEST_CASE(a_run_that_is_not_set_up_has_its_row)
{
    static const servo_run_cfg_err_t k_err[] = { SERVO_RUN_CFG_ARMED,
                                                 SERVO_RUN_CFG_BUSY,
                                                 SERVO_RUN_CFG_PORT };
    pg_place(false);
    EACH_LANGUAGE {
        for (int i = 0; i < 3; ++i) {
            pg_pose(PLANE_STEP_READY, PLANE_RUN_LIMIT_RUN, AIL);
            pb.set_err = (uint8_t)k_err[i];
            pb_rows_tick();
            const pb_check_t *r = &pb.row[pb.rows - 1u];
            CHECK_STR_EQ(r->label, "RUN");
            CHECK_STR_EQ(r->why, i < 2 ? TR(PB_BUSY) : TR(PB_HELD));
            CHECK_STR_EQ(r->value, with(TR(PB_T_REFUSED), (unsigned)k_err[i],
                                        0u));
            CHECK(r->bad && !pb_ready());
            pg_draw();
            PG_PARA(r->why, 6, UI_DANGER);
        }
        /* A setting another part holds: the row names it. */
        pg_pose(PLANE_STEP_READY, PLANE_RUN_LIMIT_RUN, AIL);
        pb.set_err = (uint8_t)SERVO_RUN_CFG_HELD;
        pb_rows_tick();
        const pb_check_t *h = &pb.row[pb.rows - 1u];
        char want[PB_WHY_SIZE];
        snprintf(want, sizeof(want), TR(PB_SET_HELD),
                 ui_setting_label(servo_run_cfg_held()));
        CHECK_STR_EQ(h->why, want);
        CHECK(h->bad && !pb_ready());
        pg_draw();
        PG_PARA(h->why, 6, UI_DANGER);
    }
}

/* The pressed card is lit, on RUNS as on every page. */
TEST_CASE(a_pressed_kind_of_run_is_lit)
{
    pg_place(false);
    pg_pose(PLANE_STEP_NONE, PLANE_RUN_LIMIT_RUN, AIL);
    pb.on = false;
    pl_go(PLANE_PAGE_RUNS);
    const gfx_rect_t r = plane_screen_part(PLANE_C_RUN, PLANE_RUN_TEST);
    const int at = (r.y + r.h - 8) * g_cv.stride + r.x + r.w - 12;
    pg_draw();
    CHECK_EQ(g_cv.pixels[at], UI_PANEL);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    pg_draw();
    CHECK_EQ(g_cv.pixels[at], UI_PANEL_HI);
    touch_at(5, 480, TOUCH_EVENT_UP);
}

/* ------------------------------------------------------------- the node */

/* Why the plane's node keeps every start back, on RUNS and at the taps. */
TEST_CASE(runs_names_what_is_wrong_with_the_node)
{
    char want[128];
    pg_place(true);
    EACH_LANGUAGE {
        for (int i = 0; i < 5; ++i) {
            const char *why = NULL;
            bind_node();
            pg_node(true, i == 1, true);
            CHECK_EQ(plane_set_node(plane_ctl_edit(), ADDR,
                                    i == 3 ? "" : "rcbench-srv-3A10"), PLANE_OK);
            if (i == 0) {
                settings_set(SET_SNODE_EN, 0.0f);
                why = TR(PB_NODE_OFF);
            } else if (i == 1) {
                why = TR(PB_NODE_OLD);
            } else if (i <= 3) {
                settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:77 P");
                settings_set_text(SET_TEXT_SNODE_NAME, "OTHER");
                (void)snprintf(want, sizeof(want), TR(PB_NODE_OTHER),
                               i == 3 ? ADDR : "rcbench-srv-3A10", "OTHER");
                why = want;
            }
            pg_pose(PLANE_STEP_NONE, PLANE_RUN_LIMIT_RUN, AIL);
            pb.on = false;
            pb.file = (uint8_t)PB_FILE_READY;
            pl_go(PLANE_PAGE_RUNS);
            pg_draw();
            CHECK_EQ(pb_node_why() != NULL, why != NULL);
            CHECK_EQ(shows(PLANE_C_USE_NODE, 0), i == 2 || i == 3);
            if (why == NULL) {
                pb_node_use();              /* nothing to go over to */
                CHECK_STR_EQ(plane_ctl_plane()->node_addr, ADDR);
                continue;
            }
            CHECK_STR_EQ(pb_node_why(), why);
            const int w = UI_PANEL_W - PL_SET_W - 30 - 28;
            char row[64];
            (void)snprintf(row, sizeof(row), "%.*s",
                           (int)ui_wrap_len(why, w / 10), why);
            CHECK(pg_says(PG_ALL, row, UI_FONT_BAND, UI_DANGER));
            pg_tap(PLANE_C_START, 0);
            CHECK_EQ(strncmp(band_text(), why, 20), 0);
            pg_tap(PLANE_C_CONTINUE, 0);
            CHECK_EQ(strncmp(band_text(), why, 20), 0);
            CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
        }
    }
}

/* USE THIS NODE waits for the card, then every port is to be looked at. */
TEST_CASE(use_this_node_waits_for_the_card)
{
    char buf[48];
    EACH_LANGUAGE {
        pg_place(true);
        ui_text_set_language((ui_lang_t)lang);
        settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:77 P");
        settings_set_text(SET_TEXT_SNODE_NAME, "OTHER");
        pg_pose(PLANE_STEP_NONE, PLANE_RUN_LIMIT_RUN, AIL);
        pb.on = false;
        pl_go(PLANE_PAGE_RUNS);
        CHECK_STR_EQ(pb_label(PLANE_C_USE_NODE, 0, buf, sizeof(buf)),
                     TR(PB_NODE_USE));
        pb.file = (uint8_t)PB_FILE_READING;
        pg_tap(PLANE_C_USE_NODE, 0);
        CHECK_STR_EQ(band_text(), TR(PL_READING));
        pb.file = (uint8_t)PB_FILE_READY;
        pb.saving = (uint8_t)PB_SAVE_ROWS;
        CHECK(pb_node_saving());
        pg_tap(PLANE_C_USE_NODE, 0);
        CHECK_STR_EQ(band_text(), TR(PB_WRITING));
        CHECK_STR_EQ(plane_ctl_plane()->node_addr, ADDR);
        pb.saving = (uint8_t)PB_SAVE_NONE;
        pg_tap(PLANE_C_USE_NODE, 0);
        CHECK_STR_EQ(plane_ctl_plane()->node_addr, "A0:B1:C2:7F:3A:77 P");
        CHECK_EQ(plane_ctl_batch()->check, 0x1FFu);
        CHECK(pb.owed);
        CHECK(!shows(PLANE_C_USE_NODE, 0));
    }
}

/* ACCEPT stands alone until the node's own hold: what the node shows, and no
 * hold beside it. */
TEST_CASE(accept_stands_alone_until_the_node_is_held)
{
    char buf[48];
    pg_place(true);
    EACH_LANGUAGE {
        for (int step = 0; step < 2; ++step) {
            for (int accepted = 0; accepted < 2; ++accepted) {
                pg_node(true, false, accepted != 0);
                pg_pose(step == 0 ? PLANE_STEP_CENTER : PLANE_STEP_READY,
                        PLANE_RUN_LIMIT_RUN, AIL);
                pg_draw();
                const bool alone = accepted == 0;
                CHECK_EQ(pb_node_accept(), alone);
                CHECK_EQ(shows(PLANE_C_ACCEPT, 0), alone);
                CHECK_EQ(shows(PLANE_C_HOLD, 0), !alone);
                PG_LINE(TR(PB_ACC_HEAD), UI_ACCENT, alone);
                PG_LINE(TR(PB_ACC_TITLE), UI_WARN, alone);
                PG_LINE(TR(PB_ACC_WHAT), UI_TEXT, alone);
                PG_LINE(TR(PB_ACC_HOLD), UI_WARN, alone);
                if (alone) {
                    PG_PARA(TR(PB_ACC_HOW), 4, UI_TEXT);
                    PG_PARA(TR(PB_ACC_WHY), 3, UI_TEXT_DIM);
                    CHECK(!pb_ready());
                    CHECK_STR_EQ(pb_label(PLANE_C_ACCEPT, 0, buf,
                                          sizeof(buf)), TR(PB_ACC_AGAIN));
                }
            }
        }
        /* STOPPED and LOST ask for it again, a run does not. */
        for (int st = 0; st < 2; ++st) {
            srv_view_t v = *srvn_screen_view();
            v.f.panel = st == 0 ? RCNODE_SRV_STOPPED : RCNODE_SRV_LOST;
            srvn_screen_set_view(&v, 1000u);
            pg_pose(PLANE_STEP_READY, PLANE_RUN_LIMIT_RUN, AIL);
            CHECK(pb_node_accept());
            pb.b.step = (uint8_t)PLANE_STEP_RUNNING;
            CHECK(!pb_node_accept());
        }
        pg_node(true, false, true);
    }
}

/* The node's row on READY: away, not paired, or what the hold switches on. */
TEST_CASE(ready_names_how_the_node_stands)
{
    pg_place(true);
    EACH_LANGUAGE {
        for (int i = 0; i < 4; ++i) {       /* 3: another panel has it */
            pg_node(i == 1 || i == 2, false, true);
            if (i == 3) {
                srv_view_t v = *srvn_screen_view();
                v.link = (uint8_t)SRV_LINK_TAKEN;
                srvn_screen_set_view(&v, 1000u);
            }
            if (i == 1) {
                srv_view_t v = *srvn_screen_view();
                v.bond = (uint8_t)SRVB_NONE;
                srvn_screen_set_view(&v, 1000u);
            }
            pg_pose(PLANE_STEP_READY, PLANE_RUN_LIMIT_RUN, AIL);
            const pb_check_t *r = NULL;
            for (unsigned k = 0u; k < pb.rows; ++k) {
                if (strcmp(pb.row[k].label, i != 2 ? TR(PL_NODE)
                                                  : TR(PB_L_GOES_ON)) == 0) {
                    r = &pb.row[k];
                }
            }
            CHECK(r != NULL);
            if (r == NULL) {
                continue;
            }
            CHECK_EQ(r->bad, i != 2);
            if (i != 2) {
                CHECK_STR_EQ(r->why, i == 0 ? TR(PB_NODE_AWAY)
                                     : i == 1 ? TR(PB_NODE_BOND)
                                              : TR(PB_NODE_TAKEN));
                CHECK_STR_EQ(r->value, i != 1 ? TR(PB_T_AWAY)
                                              : TR(PB_T_REFUSED_N));
                pg_draw();
                PG_PARA(r->why, 6, UI_DANGER);
            } else {
                CHECK(strstr(r->value, "5.00V") != NULL);
                CHECK(strstr(r->value, "S1") != NULL);
            }
        }
        pg_node(true, false, true);
    }
}

/* TEST on a node goes 1000 to 2000us: the other pulses are refused with it,
 * and it with them. */
TEST_CASE(the_nodes_test_takes_the_standard_pulses)
{
    pg_place(true);
    EACH_LANGUAGE {
        pg_pose(PLANE_STEP_NONE, PLANE_RUN_TEST, AIL);
        pb.on = false;
        pl_go(PLANE_PAGE_RUNS);
        for (int i = 1; i < (int)PLANE_PULSES_COUNT; ++i) {
            CHECK_STR_EQ(pb_pulse_why((uint8_t)PLANE_RUN_TEST, (uint8_t)i),
                         TR(PB_PULSE_TEST_N));
            pg_tap(PLANE_C_PULSES, i);
            CHECK_EQ(strncmp(band_text(), TR(PB_PULSE_TEST_N), 20), 0);
            CHECK_EQ(pb.pulses, PLANE_PULSES_STANDARD);
        }
        pb.run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        pg_tap(PLANE_C_PULSES, PLANE_PULSES_WIDE);
        CHECK_EQ(pb.pulses, PLANE_PULSES_WIDE);
        pg_tap(PLANE_C_RUN, PLANE_RUN_TEST);
        CHECK_EQ(strncmp(band_text(), TR(PB_PULSE_TEST_N), 20), 0);
        CHECK_EQ(pb.run, PLANE_RUN_LIMIT_RUN);
        CHECK(pb_pulse_why((uint8_t)PLANE_RUN_TEST,
                           (uint8_t)PLANE_PULSES_COUNT) == NULL);
    }
}

int main(void)
{
    RUN(runs_says_what_the_last_batch_is);
    RUN(runs_names_the_servos_rudder_auto_leaves_out);
    RUN(runs_waits_for_the_card);
    RUN(runs_refuses_what_cannot_start);
    RUN(a_dot_that_cannot_be_chosen_says_why);
    RUN(a_run_that_is_not_set_up_has_its_row);
    RUN(a_pressed_kind_of_run_is_lit);
    RUN(runs_names_what_is_wrong_with_the_node);
    RUN(use_this_node_waits_for_the_card);
    RUN(accept_stands_alone_until_the_node_is_held);
    RUN(ready_names_how_the_node_stands);
    RUN(the_nodes_test_takes_the_standard_pulses);
    return test_summary("plane_batch_runs");
}
