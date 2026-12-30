/**
 * @file
 * @brief What stands on each page of a batch, in English and in German: the
 *        words, their colour, the buttons and what a tap on them does, on the
 *        bench and on a servo node (plane_page_rig.h).
 *
 * The failures this is about: a result in the colour of another one, a reason
 * that is missing on the card, a throw named UP that was DOWN, a list that
 * calls an open position done, and a button that acts while it must not.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_page_rig.h"
#include "port_picks.h"
#include "ready_sign_at.h"
#include "../../shared/ui/plane/plane_sum_int.h"

#define AIL PLANE_K_AILERON_L1
#define RUD PLANE_K_RUDDER_1

/* ------------------------------------------------------------- RESULT */

/* The banner over its colour, for every end there is. */
TEST_CASE(every_end_has_its_word_and_its_colour)
{
    static const struct {
        plane_ended_t end;
        ui_text_id_t  word;
        gfx_color_t   fill;
    } k[] = {
        { PLANE_ENDED_PASS, TX_PB_PASS, 0u },
        { PLANE_ENDED_FREE, TX_PB_FREE_END, 0u },
        { PLANE_ENDED_FAIL, TX_PB_FAIL, 1u },
        { PLANE_ENDED_ERROR, TX_PB_ERROR, 1u },
        { PLANE_ENDED_STOP, TX_PB_STOPPED, 2u },
        { PLANE_ENDED_MOVE, TX_PB_KEPT, 2u },
        { PLANE_ENDED_BINDS, TX_PB_BINDS, 2u },
    };
    pg_place(false);
    EACH_LANGUAGE {
        for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
            const gfx_color_t fill = k[i].fill == 0u   ? UI_OK
                                     : k[i].fill == 1u ? UI_DANGER_FILL
                                                       : UI_WARN_FILL;
            const gfx_color_t ink = ui_fill_ink(fill);
            pg_pose(PLANE_STEP_RESULT, PLANE_RUN_LIMIT_RUN, AIL);
            pb.b.ended = (uint8_t)k[i].end;
            pg_draw();
            const char *t = ui_tr(k[i].word);
            if (!pg_says(PG_CARD, t, UI_FONT_HEAD, ink)
                && !pg_says(PG_CARD, t, UI_FONT_BODY, ink)) {
                T_FAIL("%s: no banner %s", pg_what, t);
            }
            const int y = PL_Y + 70, x = PL_RX + 13;
            CHECK_EQ(g_cv.pixels[y * g_cv.stride + x], fill);
            PG_LINE(TR(PB_FREE_WHY), UI_TEXT, k[i].end == PLANE_ENDED_FREE);
            PG_LINE(name_of(AIL), UI_TEXT, false);
            CHECK(pg_says(PG_CARD, name_of(AIL), UI_FONT_BODY, UI_TEXT));
        }
    }
}

/* What went wrong and what to check then, for a number of the file. */
TEST_CASE(a_result_names_its_reason_and_what_to_check)
{
    static const uint16_t k_code[] = { SERVO_RUN_C_NO_ANSWER,
                                       SERVO_RUN_C_AT_CENTER,
                                       PLANE_WHY_MOVE_SMALL,
                                       PLANE_WHY_NO_PROG };
    pg_place(true);
    EACH_LANGUAGE {
        for (size_t i = 0u; i < sizeof(k_code) / sizeof(k_code[0]); ++i) {
            for (int lost = 0; lost < 2; ++lost) {
                pg_pose(PLANE_STEP_RESULT, PLANE_RUN_RUDDER_AUTO, AIL);
                pb.b.ended = (uint8_t)PLANE_ENDED_FAIL;
                pb.b.node_off = true;
                pb_row_now()->code = k_code[i];
                pb.have = true;
                pb.res.off = lost != 0 ? SERVO_RUN_OFF_LOST
                                       : SERVO_RUN_OFF_READ;
                pg_draw();
                CHECK(pb_why_what(k_code[i])[0] != '\0');
                PG_PARA(pb_why_what(k_code[i]), 2, UI_TEXT);
                PG_PARA(pb_why_check(k_code[i]), 3, UI_TEXT_DIM);
                CHECK_EQ(pg_para(TR(PB_NODE_UNSEEN), 3, UI_WARN), lost != 0);
                /* The node comes off before the servo is centered again. */
                CHECK(pg_says(PG_CARD, TR(PB_OFF), UI_FONT_BODY, UI_WARN));
            }
        }
    }
    CHECK_STR_EQ(pb_why_what(0u), "");
    CHECK_STR_EQ(pb_why_check(0u), "");
}

/* An error's site stands under the reason, with values left in the servo
 * too; without a site, and after a restart, it does not. */
TEST_CASE(a_result_names_the_errors_site)
{
    pg_place(true);
    EACH_LANGUAGE {
        for (int i = 0; i < 4; ++i) {
            pg_pose(PLANE_STEP_RESULT, PLANE_RUN_RUDDER_AUTO, AIL);
            pb.b.ended = (uint8_t)PLANE_ENDED_ERROR;
            pb_row_now()->code = (uint16_t)SERVO_RUN_C_LINK;
            pb.have = i != 3;
            pb.res.site = i != 0;
            (void)snprintf(pb.res.why, sizeof(pb.res.why), "ERROR LINK");
            if (i == 2) {
                pb.res.held.on = true;
                (void)snprintf(pb.res.held.record,
                               sizeof(pb.res.held.record), "KST0001.TXT");
            }
            pg_draw();
            PG_PARA(pb_why_what((uint16_t)SERVO_RUN_C_LINK), 2, UI_TEXT);
            if (i != 2) {
                PG_PARA(pb_why_check((uint16_t)SERVO_RUN_C_LINK), 3,
                        UI_TEXT_DIM);
            }
            CHECK_EQ(pg_para("ERROR LINK", 1, UI_TEXT), i == 1 || i == 2);
        }
    }
}

/* Where the node goes: to the next surface that is plugged in and centered,
 * else off.  Without a next one the way on is the list. */
TEST_CASE(a_result_says_where_the_node_goes)
{
    char want[96], buf[96];
    pg_place(false);
    EACH_LANGUAGE {
        pg_pose(PLANE_STEP_RESULT, PLANE_RUN_RUDDER_AUTO, AIL);
        pb.b.at[1] = PLANE_K_AILERON_R1;
        const plane_key_t next = plane_batch_after(&pb.b);
        CHECK(next < PLANE_KEYS && next != AIL);
        pb.b.at[1] = next;
        pb.b.centered[next] = true;
        pg_draw();
        (void)snprintf(want, sizeof(want), TR(PB_NODE_TO), name_of(next));
        PG_PARA(want, 2, UI_WARN);
        CHECK(!pg_says(PG_CARD, TR(PB_OFF), UI_FONT_BODY, UI_WARN));
        (void)snprintf(want, sizeof(want), TR(PL_NEXT_OPEN), name_of(next));
        CHECK_STR_EQ(pb_label(PLANE_C_GO_ON, 0, buf, sizeof(buf)), want);
        pb.b.centered[next] = false;    /* it goes to the center first */
        pg_draw();
        CHECK(pg_says(PG_CARD, TR(PB_OFF), UI_FONT_BODY, UI_WARN));
        for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
            plane_ctl_edit()->pos[k].state = (uint8_t)PLANE_PASSED;
        }
        CHECK_STR_EQ(pb_label(PLANE_C_GO_ON, 0, buf, sizeof(buf)),
                     TR(PB_TO_LIST));
        /* A run without the node says nothing of it. */
        pg_pose(PLANE_STEP_RESULT, PLANE_RUN_LIMIT_RUN, AIL);
        pg_draw();
        CHECK(!pg_says(PG_CARD, TR(PB_OFF), UI_FONT_BODY, UI_WARN));
    }
}

/* The throws up and down whichever end gives them, a rudder's left and
 * right, and which pulse goes which way. */
TEST_CASE(the_throws_are_named_by_the_surfaces_way)
{
    char want[96], a[16], b[16];
    pg_place(false);
    EACH_LANGUAGE {
        for (int i = 0; i < 4; ++i) {
            const plane_key_t at = (i & 1) != 0 ? RUD : AIL;
            const bool turned = (i & 2) != 0;
            pg_pose(PLANE_STEP_RESULT, PLANE_RUN_RUDDER_AUTO, at);
            plane_row_t *r = pb_row_now();
            r->throws = true;
            r->throw_ddeg[turned ? 1 : 0] = -181;
            r->throw_ddeg[turned ? 0 : 1] = 203;
            plane_ctl_edit()->pos[at].learned = (plane_learned_t){
                .known = true,
                .at_1000us = turned ? PLANE_THROW_UP : PLANE_THROW_DOWN };
            pg_draw();
            PG_LINE(TR(PB_REACHED), UI_TEXT_DIM, true);
            (void)snprintf(want, sizeof(want), "%s 20.3° %s 18.1°",
                           at == RUD ? TR(PL_LEFT) : TR(PL_UP),
                           at == RUD ? TR(PL_RIGHT) : TR(PL_DOWN));
            PG_LINE(want, UI_TEXT, true);
            const int low = turned ? PLANE_THROW_UP : PLANE_THROW_DOWN;
            (void)snprintf(want, sizeof(want), TR(PB_ENDS_GO), 1000u,
                           pb_label(PLANE_C_WAY, low, a, sizeof(a)), 2000u,
                           pb_label(PLANE_C_WAY, 1 - low, b, sizeof(b)));
            PG_LINE(want, UI_TEXT, true);
            /* Not known: only what was reached. */
            plane_ctl_edit()->pos[at].learned.known = false;
            pg_draw();
            PG_LINE(want, UI_TEXT, false);
            PG_LINE(TR(PB_REACHED), UI_TEXT_DIM, true);
        }
    }
}

/* Where a search bound, or the ends it wrote; the current at rest, amber
 * past 200mA. */
TEST_CASE(a_searchs_figures_are_on_the_card)
{
    static const struct { uint8_t bound; const char *at; } k[] = {
        { 1u, NULL }, { 2u, "1120us" }, { 3u, "1890us" },
        { 4u, "1120us / 1890us" },
    };
    char want[96];
    pg_place(false);
    EACH_LANGUAGE {
        for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
            pg_pose(PLANE_STEP_RESULT, PLANE_RUN_LIMIT_RUN, AIL);
            plane_ctl_edit()->pos[AIL].state = (uint8_t)PLANE_BINDS;
            plane_row_t *r = pb_row_now();
            r->ends = true;
            r->end_us[0] = 1130u;
            r->end_us[1] = 1880u;
            r->state = (uint8_t)PLANE_BINDS;
            r->bound = k[i].bound;
            r->bind_us[0] = 1120u;
            r->bind_us[1] = 1890u;
            r->idle = true;
            r->idle_ma = (i & 1u) != 0u ? 201u : 200u;
            pg_draw();
            PG_LINE(with(TR(PB_ENDS), 1130u, 1880u), UI_TEXT,
                    k[i].at == NULL);
            if (k[i].at != NULL) {
                (void)snprintf(want, sizeof(want), TR(PB_BINDS_AT), k[i].at);
                PG_PARA(want, 2, UI_TEXT);
            }
            PG_LINE(with(TR(PB_IDLE), 200u, 0u), UI_TEXT_DIM, (i & 1u) == 0u);
            CHECK_EQ(pg_para(with(TR(PB_IDLE_HIGH), 201u, 0u), 2, UI_WARN),
                     (i & 1u) != 0u);
            /* A plain result without figures says none of it. */
            r->ends = r->idle = false;
            r->bound = 0u;
            pg_draw();
            PG_LINE(with(TR(PB_ENDS), 1130u, 1880u), UI_TEXT, false);
            PG_LINE(with(TR(PB_IDLE), 200u, 0u), UI_TEXT_DIM, false);
        }
    }
}

/* -------------------------------------------------------------- the runs */

/* The first move's question: UP and DOWN, a rudder's LEFT and RIGHT seen from
 * behind, the seconds left. */
TEST_CASE(the_first_moves_question_names_both_ways)
{
    pg_place(false);
    EACH_LANGUAGE {
        for (int i = 0; i < 2; ++i) {
            const plane_key_t at = i == 0 ? AIL : RUD;
            pg_pose(PLANE_STEP_RUNNING, PLANE_RUN_RUDDER_AUTO, at);
            pb.ask = true;
            pb.asked.kind = SERVO_ASK_MOVE;
            pb.asked.left_ms = 17900u;
            pg_draw();
            PG_LINE(TR(PB_HOLDS), UI_DANGER, true);
            PG_PARA(TR(PB_WHICH_WAY), 2, UI_WARN);
            PG_LINE(TR(PB_FROM_BEHIND), UI_TEXT_DIM, i == 1);
            PG_LINE(with(TR(PB_ENDS_IN), 17u, 0u), UI_TEXT_DIM, true);
            char a[24], b[24];
            CHECK_STR_EQ(pb_label(PLANE_C_WAY, PLANE_THROW_UP, a, sizeof(a)),
                         i == 0 ? TR(PL_UP) : TR(PL_LEFT));
            CHECK_STR_EQ(pb_label(PLANE_C_WAY, PLANE_THROW_DOWN, b,
                                  sizeof(b)),
                         i == 0 ? TR(PL_DOWN) : TR(PL_RIGHT));
            CHECK(shows(PLANE_C_WAY, PLANE_THROW_UP));
            CHECK(shows(PLANE_C_WAY, PLANE_THROW_DOWN));
            CHECK(!shows(PLANE_C_TAKE, 0));
            /* The hold's place stops the run. */
            CHECK_STR_EQ(pb_label(PLANE_C_HOLD, 0, a, sizeof(a)),
                         TR(PB_STOP_RUN));
        }
    }
}

/* Another servo than expected: what differs and nothing else, and TAKE IT or
 * END THE RUN.  A tap on a way answers nothing here. */
TEST_CASE(another_servo_is_named_by_what_differs)
{
    static const struct { uint8_t bit; ui_text_id_t text; } k[] = {
        { SERVO_DIFF_MODEL, TX_PB_D_MODEL }, { SERVO_DIFF_ID, TX_PB_D_ID },
        { SERVO_DIFF_RANGE, TX_PB_D_RANGE },
    };
    char buf[32];
    pg_place(false);
    EACH_LANGUAGE {
        for (unsigned diff = 1u; diff < 8u; ++diff) {
            pg_pose(PLANE_STEP_RUNNING, PLANE_RUN_RUDDER_AUTO, AIL);
            pb.ask = true;
            pb.asked.kind = SERVO_ASK_SERVO;
            pb.asked.left_ms = 29999u;
            for (unsigned i = 0u; i < 3u; ++i) {
                pb.asked.diff |= (diff & (1u << i)) != 0u ? k[i].bit : 0u;
            }
            pg_draw();
            PG_LINE(TR(PB_WAITS), UI_WARN, true);
            PG_PARA(TR(PB_OTHER), 2, UI_WARN);
            PG_PARA(TR(PB_OTHER_HOW), 3, UI_TEXT);
            for (unsigned i = 0u; i < 3u; ++i) {
                PG_LINE(ui_tr(k[i].text), UI_DANGER,
                        (diff & (1u << i)) != 0u);
            }
            PG_LINE(with(TR(PB_ENDS_IN), 29u, 0u), UI_TEXT_DIM, true);
            CHECK(!shows(PLANE_C_WAY, 0));
            CHECK_STR_EQ(pb_label(PLANE_C_TAKE, 0, buf, sizeof(buf)),
                         TR(PB_TAKE));
            CHECK_STR_EQ(pb_label(PLANE_C_END_RUN, 0, buf, sizeof(buf)),
                         TR(PB_END_RUN));
            pb_way((unsigned)PLANE_THROW_UP);
            CHECK(pb.ask && !pb.way_new);
            pg_tap((diff & 1u) != 0u ? PLANE_C_TAKE : PLANE_C_END_RUN, 0);
            CHECK(!pb.ask);
            pb_other(true);             /* nothing is asked now */
            CHECK(!pb.ask);
        }
    }
}

/* What runs: the phase, how far, the angle where there is one; CENTERING
 * counts the row of its one hold. */
TEST_CASE(a_run_shows_its_phase_and_its_angle)
{
    char want[64];
    pg_place(false);
    EACH_LANGUAGE {
        for (int angle = 0; angle < 2; ++angle) {
            pg_pose(PLANE_STEP_RUNNING, PLANE_RUN_RUDDER_AUTO, AIL);
            (void)snprintf(pb.st.phase, sizeof(pb.st.phase), "SEARCH");
            pb.st.step = 3u;
            pb.st.steps = 11u;
            pb.st.angle = angle != 0;
            pb.st.angle_deg = -7.4f;
            pg_draw();
            PG_LINE(TR(PB_RUNS), UI_DANGER, true);
            PG_LINE("SEARCH", UI_TEXT, true);
            PG_LINE(with(TR(PB_STEP_OF), 3u, 11u), UI_TEXT_DIM, true);
            (void)snprintf(want, sizeof(want), TR(PB_ANGLE_NOW), -7.4);
            CHECK_EQ(pg_says(PG_CARD, want, UI_FONT_BODY, UI_ACCENT),
                     angle != 0);
            pb.st.steps = 0u;
            pg_draw();
            PG_LINE(with(TR(PB_STEP_OF), 3u, 11u), UI_TEXT_DIM, false);
        }
        pg_pose(PLANE_STEP_CENTERING, PLANE_RUN_LIMIT_RUN, AIL);
        (void)snprintf(pb.st.phase, sizeof(pb.st.phase), "SEARCH");
        pb.b.all = true;
        pb.row_n = 4u;
        pb.b.waits[AIL] = pb.b.waits[RUD] = true;
        pg_draw();
        PG_LINE(TR(PB_RUNS), UI_DANGER, true);
        PG_PARA(TR(PB_CENTERING), 2, UI_TEXT);
        PG_LINE(with(TR(PB_STEP_OF), 3u, 4u), UI_TEXT_DIM, true);
        PG_LINE("SEARCH", UI_TEXT, false);
        /* A dot tapped while a servo moves: refused, the step stays. */
        pg_tap(PLANE_C_DOT, RUD);
        CHECK_STR_EQ(band_text(), TR(PB_BUSY));
        CHECK_EQ(pb.b.step, PLANE_STEP_CENTERING);
        CHECK_EQ(pb.b.key, AIL);
    }
}

/* ------------------------------------------------------ CENTER and READY */

/* Before a hold: what it moves and where the node is, for all or for one. */
TEST_CASE(center_says_what_it_moves)
{
    pg_place(false);
    EACH_LANGUAGE {
        for (int i = 0; i < 8; ++i) {
            const bool all = (i & 1) != 0, node = (i & 2) != 0;
            const bool off = (i & 4) != 0;
            pg_pose(PLANE_STEP_CENTER, node ? PLANE_RUN_RUDDER_AUTO
                                            : PLANE_RUN_LIMIT_RUN, AIL);
            pb.b.all = all;
            pb.b.waits[AIL] = true;
            pb.b.waits[PLANE_K_AILERON_R1] = all;
            pb.b.node_off = off;
            pb_rows_tick();
            pg_draw();
            const char *t = all ? (node ? TR(PB_CENTER_ALL)
                                        : TR(PB_CENTER_ALL_FREE))
                            : !node ? TR(PB_CENTER_ONE_FREE)
                            : off   ? TR(PB_CENTER_ONE_OFF)
                                    : TR(PB_CENTER_ONE);
            PG_PARA(t, all ? 4 : 3, !all && node && off ? UI_WARN : UI_TEXT);
            CHECK_EQ(pg_tag(TR(PB_BEFORE)), all);
            /* Beside the hold: hands off, at the servo's own speed. */
            char row[64];
            const char *w = all ? TR(PB_FULL_SPEED) : TR(PB_FULL_SPEED_ONE);
            (void)snprintf(row, sizeof(row), "%.*s",
                           (int)ui_wrap_len(w, 31), w);
            CHECK(pg_says(ui_footer_rect(UI_FOOTER_SETTINGS), row,
                          UI_FONT_BAND, UI_WARN));
            CHECK_EQ(pg_says(PG_CARD, name_of(AIL), UI_FONT_BODY, UI_TEXT),
                     !all);
            CHECK_EQ(shows(PLANE_C_ONLY, 0), all);
            CHECK_EQ(shows(PLANE_C_SKIP, 0), !all);
            char buf[48];
            CHECK_STR_EQ(pb_label(PLANE_C_HOLD, 0, buf, sizeof(buf)),
                         all ? TR(PB_HOLD_CENTER) : TR(PB_HOLD_ONE));
        }
    }
}

/* One servo left in the row before the first one, by ONLY ONE SERVO or by the
 * others left out: the page is about that servo, on the bench and on a node,
 * and its place in the batch is the one its later pages have. */
TEST_CASE(center_of_one_servo_names_that_servo)
{
    for (int node = 0; node < 2; ++node) {
        pg_place(node != 0);
        EACH_LANGUAGE {
            char buf[48], port[8];
            unsigned at = 0u;
            pg_pose(PLANE_STEP_CENTER, PLANE_RUN_LIMIT_RUN, AIL);
            pb.b.all = true;
            pb.b.waits[AIL] = true;
            pb_rows_tick();
            pg_draw();
            PG_PARA(TR(PB_CENTER_ONE_FREE), 3, UI_TEXT);
            PG_LINE(TR(PB_BEFORE), UI_ACCENT, false);
            CHECK(pg_says(PG_CARD, name_of(AIL), UI_FONT_BODY, UI_TEXT));
            CHECK_STR_EQ(pb_label(PLANE_C_HOLD, 0, buf, sizeof(buf)),
                         TR(PB_HOLD_ONE));
            /* Nothing to choose from, and no "each servo". */
            CHECK(!shows(PLANE_C_ONLY, 0));
            CHECK(!pg_para(TR(PB_LEAVE_OUT), 2, UI_TEXT));
            const char *w = TR(PB_FULL_SPEED_ONE);
            char row[64];
            (void)snprintf(row, sizeof(row), "%.*s",
                           (int)ui_wrap_len(w, 31), w);
            CHECK(pg_says(ui_footer_rect(UI_FOOTER_SETTINGS), row,
                          UI_FONT_BAND, UI_WARN));
            (void)pl_port_text(plane_ctl_plane(), 1u, port, sizeof(port));
            for (unsigned i = 0u; i < pb.rows; ++i) {
                if (strcmp(pb.row[i].label, TR(PB_L_GOES_ON)) == 0) {
                    CHECK(strstr(pb.row[i].value, port) != NULL);
                }
            }
            /* While it runs the count is the batch's, not 1 of 1. */
            pb.b.step = (uint8_t)PLANE_STEP_CENTERING;
            pb.row_n = 1u;
            const unsigned n = plane_batch_count(&pb.b, &at, NULL);
            pg_draw();
            CHECK(n > 1u);
            PG_LINE(with(TR(PB_STEP_OF), at, n), UI_TEXT_DIM, true);
            /* A second servo in the row: it is about all of them. */
            pg_pose(PLANE_STEP_CENTER, PLANE_RUN_LIMIT_RUN, AIL);
            pb.b.all = true;
            pb.b.waits[AIL] = pb.b.waits[PLANE_K_AILERON_R1] = true;
            CHECK_STR_EQ(pb_label(PLANE_C_HOLD, 0, buf, sizeof(buf)),
                         TR(PB_HOLD_CENTER));
        }
    }
}

/* A run that is over and not back: how far the outputs are, no HANDS OFF and
 * no STOP RUN.  In CENTER's row another servo comes without a hold, so both
 * stay. */
TEST_CASE(a_run_that_is_over_says_how_far_the_outputs_are)
{
    static const struct {
        servo_run_power_t power;    /**< as they read */
        ui_text_id_t      head;     /**< the title    */
    } k[] = {
        { SERVO_RUN_PW_GOING, TX_PF_GOES_OFF },
        { SERVO_RUN_PW_OFF, TX_PF_OFF },
        { SERVO_RUN_PW_ON, TX_PF_IS_ON },
        { SERVO_RUN_PW_UNREAD, TX_PF_NOT_READ },
    };
    pg_place(false);
    EACH_LANGUAGE {
        for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
            for (int row = 0; row < 3; ++row) {     /* run, one, two */
                pg_pose(row == 0 ? PLANE_STEP_RUNNING : PLANE_STEP_CENTERING,
                        PLANE_RUN_LIMIT_RUN, AIL);
                pb.b.all = row != 0;
                pb.b.waits[AIL] = true;
                pb.b.waits[PLANE_K_AILERON_R1] = row == 2;
                pb.row_n = (uint8_t)row;
                pb.over = true;
                pb.fine.power = (uint8_t)k[i].power;
                pg_draw();
                PG_LINE(ui_tr(k[i].head),
                        k[i].power == SERVO_RUN_PW_OFF  ? UI_OK
                        : k[i].power == SERVO_RUN_PW_ON ? UI_DANGER
                                                        : UI_WARN,
                        true);
                PG_LINE(TR(PB_RUNS), UI_DANGER, false);
                CHECK_EQ(pg_para(TR(PB_FULL_SPEED), 3, UI_DANGER), row == 2);
                CHECK_EQ(shows(PLANE_C_HOLD, 0), row == 2);
            }
        }
    }
}

/* The set-up with one position left to fill, and that one shown: the button
 * offers no other servo. */
TEST_CASE(the_last_open_servo_is_not_named_as_the_next)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    pg_place(false);
    pl_go(PLANE_PAGE_PLANE);
    const size_t n = plane_list(plane_ctl_plane(), keys);
    for (size_t i = 0u; i < n; ++i) {
        plane_ctl_edit()->pos[keys[i]].port = (uint8_t)(1u + i);
    }
    plane_ctl_edit()->pos[AIL].port = PLANE_PORT_NONE;
    EACH_LANGUAGE {
        char want[96];
        (void)snprintf(pg_what, sizeof(pg_what), "set-up, lang %d", lang);
        pl_v.chosen = AIL;
        pg_draw();
        CHECK(pg_says(PG_CARD, TR(PL_ONLY_THIS), UI_FONT_BODY, UI_TEXT_OFF)
              || pg_says(PG_CARD, TR(PL_ONLY_THIS), UI_FONT_BAND,
                         UI_TEXT_OFF));
        pl_v.chosen = keys[0] == AIL ? keys[1] : keys[0];
        pg_draw();
        (void)snprintf(want, sizeof(want), TR(PL_NEXT_OPEN), name_of(AIL));
        CHECK(pg_says(PG_CARD, want, UI_FONT_BODY, UI_TEXT)
              || pg_says(PG_CARD, want, UI_FONT_BAND, UI_TEXT));
    }
}

/* A row that ended before its last servo says why, until the next hold. */
TEST_CASE(center_names_the_end_before)
{
    pg_place(false);
    EACH_LANGUAGE {
        for (int said = 0; said < 2; ++said) {
            pg_pose(PLANE_STEP_CENTER, PLANE_RUN_LIMIT_RUN, AIL);
            pb.b.all = true;
            pb.b.said = said != 0;
            pb.have = true;
            pb.res.code = SERVO_RUN_C_STOP;
            pg_draw();
            const char *what = pb_why_what((uint16_t)SERVO_RUN_C_STOP);
            CHECK(what[0] != '\0');
            CHECK_EQ(pg_para(what, 2, UI_DANGER), said != 0);
            CHECK_EQ(pg_para(pb_why_check((uint16_t)SERVO_RUN_C_STOP), 3,
                             UI_TEXT), said != 0);
        }
    }
}

/* A row's dot, tag and reason: red keeps the hold back, amber does not. */
TEST_CASE(the_first_row_that_holds_back_gives_the_reason)
{
    char value[32];
    pg_place(false);
    EACH_LANGUAGE {
        for (int step = 0; step < 2; ++step) {
            for (int i = 0; i < 4; ++i) {
                pg_pose(step == 0 ? PLANE_STEP_CENTER : PLANE_STEP_READY,
                        PLANE_RUN_LIMIT_RUN, AIL);
                pb.b.all = step == 0;
                pb.b.waits[AIL] = true;
                pb.rows = 0u;
                pb.set = true;
                pb_check_t *r = pb_check("ALPHA", "THE FIRST REASON", false);
                r->warn = (i & 1) != 0;
                (void)snprintf(r->value, sizeof(r->value), "ONE");
                r = pb_check("BETA", "THE SECOND REASON", (i & 2) != 0);
                (void)snprintf(r->value, sizeof(r->value), "TWO");
                r = pb_check("GAMMA", NULL, false);
                (void)snprintf(r->value, sizeof(r->value), "THREE");
                pg_draw();
                const gfx_color_t one = (i & 1) != 0 ? UI_WARN : UI_TEXT;
                const gfx_color_t two = (i & 2) != 0 ? UI_DANGER : UI_TEXT;
                PG_LINE("ALPHA", UI_TEXT_DIM, true);
                PG_LINE("ONE", one, true);
                PG_LINE("TWO", two, true);
                PG_LINE("THREE", UI_TEXT, true);
                /* Red before amber, whichever comes first. */
                PG_LINE("THE FIRST REASON", UI_WARN, i == 1);
                PG_LINE("THE SECOND REASON", UI_DANGER, (i & 2) != 0);
                CHECK_EQ(pb_ready(), (i & 2) == 0);
                /* The sign is the row's state's, in the state's colour. */
                const gfx_rect_t a = pb_check_rect(1);
                CHECK(ready_sign_at(&g_cv, a.x + 6, a.y + a.h / 2,
                                    (i & 2) != 0 ? RDY_BAD : RDY_OK));
                const gfx_rect_t f = pb_check_rect(0);
                CHECK(ready_sign_at(&g_cv, f.x + 6, f.y + f.h / 2,
                                    (i & 1) != 0 ? RDY_WARN : RDY_OK));
                /* An output that is on: the bolt, but a cross stays. */
                pb.row[0].live = pb.row[1].live = true;
                pg_draw();
                CHECK(ready_sign_at(&g_cv, f.x + 6, f.y + f.h / 2, RDY_LIVE));
                CHECK(ready_sign_at(&g_cv, a.x + 6, a.y + a.h / 2,
                                    (i & 2) != 0 ? RDY_BAD : RDY_LIVE));
                pb.row[0].live = pb.row[1].live = false;
                pg_draw();
                /* A tap gives the whole reason to the band, and none for a
                 * row without one. */
                (void)band_text();
                pg_tap(PLANE_C_CHECK, 1);
                CHECK_STR_EQ(band_text(), "THE SECOND REASON");
                pg_tap(PLANE_C_CHECK, 2);
                CHECK_STR_EQ(band_text(), "");
                /* Its label is the Dial's. */
                CHECK_STR_EQ(pb_label(PLANE_C_CHECK, 1, value, sizeof(value)),
                             "BETA");
                CHECK_STR_EQ(pb_label(PLANE_C_CHECK, 3, value, sizeof(value)),
                             "");
            }
        }
    }
}

/* A row is drawn lit while the finger is on it. */
TEST_CASE(a_pressed_row_is_lit)
{
    pg_place(false);
    pg_pose(PLANE_STEP_READY, PLANE_RUN_LIMIT_RUN, AIL);
    const gfx_rect_t a = pb_check_rect(0);
    const int at = (a.y + 2) * g_cv.stride + a.x + 40;
    pg_draw();
    CHECK(g_cv.pixels[at] != UI_PANEL_HI);
    touch_at(a.x + a.w / 2, a.y + a.h / 2, TOUCH_EVENT_DOWN);
    pg_draw();
    CHECK_EQ(g_cv.pixels[at], UI_PANEL_HI);
    touch_at(a.x + a.w / 2, a.y + a.h / 2, TOUCH_EVENT_UP);
    pg_draw();
    CHECK(g_cv.pixels[at] != UI_PANEL_HI);
}

/* A servo of no known maker: the four choices, the hold grey, and none of it
 * once one is chosen.  A direction that is kept has no button meanwhile. */
TEST_CASE(the_makers_choices_stand_on_ready)
{
    static const ui_text_id_t k_mk[] = { TX_PB_MK_KST, TX_PB_MK_HITEC_D,
                                         TX_PB_MK_HITEC, TX_PB_MK_NONE };
    char buf[48];
    pg_place(false);
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), AIL, "ACME-00001", NULL),
             PLANE_OK);
    EACH_LANGUAGE {
        for (int failed = 0; failed < 2; ++failed) {
            pg_pose(PLANE_STEP_READY, PLANE_RUN_RUDDER_AUTO, AIL);
            plane_ctl_edit()->pos[AIL].learned.known = true;
            pb.failed = (uint8_t)(failed != 0 ? PLANE_ST_FULL : PLANE_ST_OK);
            pb_rows_tick();
            pg_draw();
            PG_LINE(TR(PB_WHICH_MAKER), UI_ACCENT, true);
            CHECK_EQ(pg_para(TR(PB_MK_NONE_HOW), 2, UI_TEXT_DIM),
                     failed == 0);
            for (int i = 0; i < 4; ++i) {
                CHECK(shows(PLANE_C_MAKER, i + 1));
                CHECK_STR_EQ(pb_label(PLANE_C_MAKER, i + 1, buf, sizeof(buf)),
                             ui_tr(k_mk[i]));
            }
            CHECK(!shows(PLANE_C_FORGET, 0));
            CHECK(!pb_ready());
        }
        pb.failed = (uint8_t)PLANE_ST_OK;
        pg_tap(PLANE_C_MAKER, PLANE_MAKER_KST);
        CHECK_EQ(pb_row_now()->maker, PLANE_MAKER_KST);
        CHECK(!shows(PLANE_C_MAKER, 1));
        CHECK(shows(PLANE_C_FORGET, 0));
        pg_draw();
        PG_LINE(TR(PB_WHICH_MAKER), UI_ACCENT, false);
        PG_LINE(TR(PB_CLIP), UI_ACCENT, true);
        pb_maker((uint8_t)PLANE_MAKERS);        /* there is no such maker */
        CHECK_EQ(pb_row_now()->maker, PLANE_MAKER_KST);
    }
}

/* The card's row: what it is about, by how the last save went. */
TEST_CASE(the_cards_row_says_what_is_not_saved)
{
    pg_place(false);
    EACH_LANGUAGE {
        for (int i = 0; i < 6; ++i) {
            pg_pose(PLANE_STEP_READY, PLANE_RUN_LIMIT_RUN, AIL);
            pb.failed = (uint8_t)(i == 1   ? PLANE_ST_FULL
                                  : i == 2 ? PLANE_ST_NO_CARD : PLANE_ST_OK);
            pb.owed = i == 3;
            const char *want = i == 1   ? pl_store_text(PLANE_ST_FULL)
                               : i == 2 ? TR(PB_NOT_KEPT)
                               : i == 3 ? TR(PB_WRITING) : "";
            pb_rows_tick();
            CHECK_STR_EQ(pb.row[1].label, TR(PB_L_CARD));
            CHECK_STR_EQ(pb.row[1].why, want);
            CHECK_EQ(pb.row[1].bad, want[0] != '\0');
            CHECK_STR_EQ(pb.row[1].value, i == 1 || i == 2
                                              ? TR(PB_T_NOT_SAVED)
                                          : i == 3 ? TR(PB_T_WRITING)
                                                   : TR(SET_SAVED));
            CHECK_EQ(shows(PLANE_C_SAVE_AGAIN, 0), i == 1 || i == 2);
        }
    }
}

/* ---------------------------------------------------------- by hand */

/* LOOK, PLUG and SIDE: what to do, and the button that says it is done. */
TEST_CASE(what_a_person_does_by_hand_is_on_the_card)
{
    char buf[48], want[96];
    pg_place(false);
    EACH_LANGUAGE {
        for (int have = 0; have < 2; ++have) {
            pg_pose(PLANE_STEP_LOOK, PLANE_RUN_LIMIT_RUN, AIL);
            pb.have = have != 0;
            pb.res.code = SERVO_RUN_C_NOT_SEEN;
            pg_draw();
            PG_PARA(TR(PB_LOOK), 2, UI_ACCENT);
            PG_PARA(TR(PB_LOOK_HOW), 5, UI_TEXT);
            CHECK_EQ(pg_para(pb_why_what((uint16_t)SERVO_RUN_C_NOT_SEEN), 2,
                             UI_DANGER), have != 0);
            CHECK_STR_EQ(pb_label(PLANE_C_GO_ON, 0, buf, sizeof(buf)),
                         TR(PB_LOOKED));
            CHECK(!shows(PLANE_C_HOLD, 0));
        }
        /* The port chosen names the servo that comes off it. */
        for (int port = 1; port <= 2; ++port) {
            pg_pose(PLANE_STEP_PLUG, PLANE_RUN_LIMIT_RUN, RUD);
            pb.b.at[0] = AIL;
            pb.plug = (uint8_t)port;
            pg_draw();
            PG_PARA(TR(PB_PLUG), 2, UI_ACCENT);
            PG_PARA(TR(PB_PLUG_HOW), 5, UI_TEXT);
            (void)snprintf(want, sizeof(want), "P1: %s", name_of(AIL));
            PG_LINE(want, UI_TEXT_DIM, port == 1);
            CHECK_STR_EQ(pb_label(PLANE_C_GO_ON, 0, buf, sizeof(buf)),
                         TR(PB_PLUGGED));
            pg_tap(PLANE_C_PLUG, 3);
            CHECK_EQ(pb.plug, 3u);
        }
        for (int side = 0; side < 2; ++side) {
            pg_pose(PLANE_STEP_SIDE, PLANE_RUN_RUDDER_AUTO, RUD);
            pb.b.side = side != 0;
            pg_draw();
            PG_PARA(side != 0 ? TR(PB_UP_AGAIN) : TR(PB_SIDE), 2, UI_ACCENT);
            CHECK_EQ(pg_para(TR(PB_SIDE_HOW), 5, UI_TEXT), side == 0);
            CHECK_STR_EQ(pb_label(PLANE_C_GO_ON, 0, buf, sizeof(buf)),
                         side != 0 ? TR(PB_UPRIGHT) : TR(PB_LIES));
        }
    }
}

/* WIRE lists the ports to look at and no other: with the servo's number up
 * to 4 of them, a line each on a node's 9. */
TEST_CASE(wire_lists_the_ports_to_look_at)
{
    static const uint16_t k_due[] = { 0x5u, 0xFu, 0x1Fu, 0x1FFu };
    for (int node = 0; node < 2; ++node) {
        pg_place(node != 0);
        plane_key_t keys[PLANE_SHOWN_MAX];
        CHECK(plane_list(plane_ctl_plane(), keys) >= 9u);
        EACH_LANGUAGE {
            for (int d = 0; d < (node != 0 ? 4 : 2); ++d) {
                pg_pose(PLANE_STEP_WIRE, PLANE_RUN_LIMIT_RUN, keys[0]);
                for (unsigned i = 0u; i < pb.b.ports; ++i) {
                    pb.b.at[i] = keys[i];
                }
                pb.b.due = k_due[d];
                pg_draw();
                PG_PARA(TR(PB_WIRE), 3, UI_WARN);
                for (unsigned i = 0u; i < pb.b.ports; ++i) {
                    char line[64];
                    (void)snprintf(line, sizeof(line), "%c%u: %s",
                                   node != 0 ? 'S' : 'P', i + 1u,
                                   name_of(keys[i]));
                    const bool due = (k_due[d] & (1u << i)) != 0u;
                    const bool tight = d >= 2;
                    if (pg_says(PG_CARD, line, tight ? UI_FONT_BAND
                                                     : UI_FONT_BODY,
                                UI_TEXT) != due) {
                        T_FAIL("%s: %s, due %d", pg_what, line, due);
                    }
                    PG_LINE(plane_ctl_plane()->pos[keys[i]].servo,
                            UI_TEXT_DIM, due && !tight);
                }
                char buf[48];
                CHECK_STR_EQ(pb_label(PLANE_C_GO_ON, 0, buf, sizeof(buf)),
                             TR(PB_WIRED));
                CHECK(!shows(PLANE_C_HOLD, 0));
            }
        }
    }
}

/** @brief The line of the panel a text stands on.  @return -1 for none */
static int line_of(const char *text)
{
    const int h = gfx_text_height(UI_FONT_BODY, 1);
    for (int y = PG_CARD.y; y + h <= PG_CARD.y + PG_CARD.h; ++y) {
        if (pg_says(gfx_rect_make(PG_CARD.x, y, PG_CARD.w, h), text,
                    UI_FONT_BODY, UI_TEXT)) {
            return y;
        }
    }
    return -1;
}

/* On the carrier button n from the left is J1-n and plugs in at that plug's
 * GPIO, and WIRE lists the plugs from J1-1 down, each with the position the
 * plane has at its port. */
TEST_CASE(the_plug_buttons_and_wire_stand_as_the_plugs)
{
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        pick_carrier(rev);
        pg_place(false);
        ui_text_set_language(UI_LANG_EN);
        plane_key_t keys[PLANE_SHOWN_MAX];
        (void)plane_list(plane_ctl_plane(), keys);
        pg_pose(PLANE_STEP_PLUG, PLANE_RUN_LIMIT_RUN, AIL);
        pg_draw();
        int x = PG_CARD.x;
        for (unsigned n = 0u; n < 4u; ++n) {
            int port = 0;       /* the next button to the right */
            for (int p = 1; p <= 4; ++p) {
                const gfx_rect_t r = plane_screen_part(PLANE_C_PLUG, p);
                if (r.x >= x && (port == 0
                    || r.x < plane_screen_part(PLANE_C_PLUG, port).x)) {
                    port = p;
                }
            }
            CHECK(port != 0);
            char want[8], buf[16];
            (void)snprintf(want, sizeof(want), "J1-%u", n + 1u);
            CHECK_STR_EQ(pb_label(PLANE_C_PLUG, port, buf, sizeof(buf)), want);
            pg_tap(PLANE_C_PLUG, port);
            CHECK_EQ(pick_gpio(pb.plug), k_pick_j1[rev - 1u][n]);
            x = plane_screen_part(PLANE_C_PLUG, port).x + 1;
        }
        pg_pose(PLANE_STEP_WIRE, PLANE_RUN_LIMIT_RUN, keys[0]);
        for (unsigned i = 0u; i < 4u; ++i) {
            pb.b.at[i] = keys[i];
        }
        pb.b.due = 0xFu;
        pg_draw();
        int last = -1;
        for (unsigned n = 0u; n < 4u; ++n) {
            unsigned port = 1u;
            while (port < 4u && pick_gpio(port) != k_pick_j1[rev - 1u][n]) {
                ++port;
            }
            char line[64];
            (void)snprintf(line, sizeof(line), "J1-%u: %s", n + 1u,
                           name_of(keys[port - 1u]));
            const int y = line_of(line);
            if (y <= last) {
                T_FAIL("V%u: %s at %d, the one before at %d", rev, line, y,
                       last);
            }
            last = y;
        }
    }
    pick_done();
}

/* The carrier's version not read: the widest port and the widest name stand
 * whole on PLUG and on WIRE. */
TEST_CASE(a_gpio_and_the_widest_name_stand_whole)
{
    static const char k_line[] = "GPIO 15: QUERRUDER RECHTS AUSSEN";
    pick_carrier(OUTBIND_RBMOD_V2);
    rbmod_untold(BOARD_REV_NONE);
    pg_place(false);
    ui_text_set_language(UI_LANG_DE);
    CHECK_EQ(plane_set_count(plane_ctl_edit(), PLANE_ASK_AILERONS, 2u),
             PLANE_OK);
    pg_pose(PLANE_STEP_PLUG, PLANE_RUN_LIMIT_RUN, AIL);
    pb.b.at[3] = PLANE_K_AILERON_R1;
    pg_tap(PLANE_C_PLUG, 4);
    pg_draw();
    CHECK(pg_says(PG_CARD, k_line, UI_FONT_LABEL, UI_TEXT_DIM));
    char buf[16];
    for (int p = 1; p <= 4; ++p) {
        CHECK(pg_says(plane_screen_part(PLANE_C_PLUG, p),
                      pb_label(PLANE_C_PLUG, p, buf, sizeof(buf)),
                      p == 1 ? UI_FONT_BODY : UI_FONT_BAND,
                      p == 4 ? UI_ACCENT : UI_TEXT_DIM));
    }
    pg_pose(PLANE_STEP_WIRE, PLANE_RUN_LIMIT_RUN, AIL);
    pb.b.at[3] = PLANE_K_AILERON_R1;
    pb.b.due = 0x8u;
    pg_draw();
    CHECK(pg_says(PG_CARD, k_line, UI_FONT_LABEL, UI_TEXT));
    ui_text_set_language(UI_LANG_EN);
    pick_done();
}

/* ------------------------------------------------------------------ END */

/** @brief The END step on LIST: it opens on SUMMARY.  @param run its run */
static void pose_list(plane_run_t run)
{
    pg_pose(PLANE_STEP_END, run, PLANE_K_NONE);
    ps.view = (uint8_t)PS_VIEW_LIST;
}

/* The list's word, colour and second line for each state of a position. */
TEST_CASE(the_list_tells_the_states_apart)
{
    static const struct {
        plane_state_t st;
        ui_text_id_t  word;
        uint16_t      code;
    } k[] = {
        { PLANE_PASSED, TX_PB_V_PASSED, 0u },
        { PLANE_FAILED, TX_PB_V_FAILED, PLANE_WHY_MOVE_SMALL },
        { PLANE_SKIPPED, TX_PB_V_SKIPPED, 0u },
        { PLANE_SKIPPED, TX_PB_V_SKIPPED, PLANE_WHY_NO_PROG },
        { PLANE_FREE, TX_PB_FREE_END, 0u },
        { PLANE_BINDS, TX_PB_BINDS, 0u },
        { PLANE_OPEN, TX_PB_V_OPEN, 0u },
    };
    char want[96], buf[32];
    pg_place(false);
    EACH_LANGUAGE {
        for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
            pose_list(PLANE_RUN_LIMIT_RUN);
            plane_ctl_edit()->pos[AIL].state = (uint8_t)k[i].st;
            plane_row_t *r = &plane_ctl_batch()->row[AIL];
            r->state = (uint8_t)k[i].st;
            r->code = k[i].code;
            r->ends = true;
            r->end_us[0] = 1005u;
            r->end_us[1] = 1995u;
            r->bound = k[i].st == PLANE_BINDS ? 2u : 1u;
            r->bind_us[0] = 1120u;
            pg_draw();
            const gfx_rect_t row = pb_end_row(0);
            gfx_color_t ink = UI_WARN;
            (void)pl_state_ink((uint8_t)k[i].st, &ink);
            ink = k[i].st == PLANE_SKIPPED ? UI_TEXT_DIM : ink;
            if (!pg_says(row, ui_tr(k[i].word), UI_FONT_BAND, ink)) {
                T_FAIL("%s: state %d has not its word", pg_what,
                       (int)k[i].st);
            }
            (void)snprintf(want, sizeof(want), TR(PB_BINDS_AT), "1120us");
            const char *line =
                k[i].code != 0u           ? pb_why_what(k[i].code)
                : k[i].st == PLANE_BINDS  ? want
                : k[i].st == PLANE_PASSED || k[i].st == PLANE_FREE
                    ? with(TR(PB_ENDS), 1005u, 1995u) : NULL;
            if (line != NULL) {
                CHECK(pg_says(row, line, UI_FONT_BAND, UI_TEXT_DIM));
            } else {
                CHECK(!pg_says(row, with(TR(PB_ENDS), 1005u, 1995u),
                               UI_FONT_BAND, UI_TEXT_DIM));
            }
            /* RUN where there is no result, REPEAT where there is one. */
            const bool none = k[i].st == PLANE_OPEN || k[i].st == PLANE_SKIPPED;
            CHECK_STR_EQ(pb_label(PLANE_C_AGAIN, AIL, buf, sizeof(buf)),
                         none ? TR(PB_RUN_IT) : TR(PB_REPEAT));
        }
    }
    CHECK_STR_EQ(pb_label(PLANE_C_AGAIN, PLANE_K_NONE, buf, sizeof(buf)),
                 TR(PB_RUN_IT));
}

/* A position without a servo, and one RUDDER AUTO has no surface at: no
 * button, and said so.  The throws of the others are in the list. */
TEST_CASE(the_list_names_what_takes_no_part)
{
    pg_place(false);
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_R1, "", NULL),
             PLANE_OK);
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(plane_ctl_plane(), keys);
    EACH_LANGUAGE {
        pose_list(PLANE_RUN_RUDDER_AUTO);
        plane_ctl_edit()->pos[AIL].state = (uint8_t)PLANE_PASSED;
        plane_row_t *r = &plane_ctl_batch()->row[AIL];
        r->throws = true;
        r->throw_ddeg[0] = -120;
        r->throw_ddeg[1] = 199;
        plane_ctl_edit()->pos[PLANE_K_OTHER_1].state = (uint8_t)PLANE_SKIPPED;
        pg_draw();
        char want[64];
        for (size_t i = 0u; i < n; ++i) {
            const gfx_rect_t row = pb_end_row((int)i);
            if (keys[i] == AIL) {
                (void)snprintf(want, sizeof(want), "%s 19.9° %s 12.0°",
                               TR(PL_UP), TR(PL_DOWN));
                CHECK(pg_says(row, want, UI_FONT_BAND, UI_TEXT_DIM));
            } else if (keys[i] == PLANE_K_AILERON_R1) {
                CHECK(pg_says(row, TR(PB_V_NONE), UI_FONT_BAND,
                              UI_TEXT_FAINT));
                CHECK(!shows(PLANE_C_AGAIN, (int)keys[i]));
            } else if (keys[i] == PLANE_K_OTHER_1) {
                CHECK(pg_says(row, TR(PB_NO_SURFACE), UI_FONT_BAND,
                              UI_TEXT_DIM));
                CHECK(!shows(PLANE_C_AGAIN, (int)keys[i]));
            }
        }
    }
}

/* The head counts, and says whether something is open; CONTINUE with it.  Up
 * to 8 positions leave room for the drawing. */
TEST_CASE(the_lists_head_counts_and_names_what_is_open)
{
    char want[96], buf[48];
    for (int few = 0; few < 2; ++few) {
        pg_place(false);
        if (few != 0) {
            CHECK_EQ(plane_set_count(plane_ctl_edit(), PLANE_ASK_OTHERS, 0u),
                     PLANE_OK);
            CHECK_EQ(plane_set_count(plane_ctl_edit(), PLANE_ASK_AIRBRAKES,
                                     0u), PLANE_OK);
        }
        plane_key_t keys[PLANE_SHOWN_MAX];
        const unsigned n = (unsigned)plane_list(plane_ctl_plane(), keys);
        CHECK_EQ(n <= PB_END_ROWS, few != 0);
        EACH_LANGUAGE {
            for (int i = 0; i < 4; ++i) {
                const bool open = (i & 1) != 0, writes = (i & 2) != 0;
                pose_list(PLANE_RUN_LIMIT_RUN);
                plane_ctl_batch()->writes = pb.writes = writes;
                for (unsigned k = 0u; k < n; ++k) {
                    plane_ctl_edit()->pos[keys[k]].state =
                        (uint8_t)(writes ? PLANE_PASSED : PLANE_FREE);
                }
                plane_ctl_edit()->pos[keys[1]].state = (uint8_t)PLANE_FAILED;
                if (open) {
                    plane_ctl_edit()->pos[keys[0]].state = (uint8_t)PLANE_OPEN;
                }
                pg_draw();
                const unsigned o = open ? 1u : 0u, good = n - 1u - o;
                if (writes) {
                    (void)snprintf(want, sizeof(want), TR(PB_COUNTS_RUN),
                                   good, 1u, 0u, o);
                } else {
                    (void)snprintf(want, sizeof(want), TR(PB_COUNTS_SEARCH),
                                   good, 0u, 1u, 0u, o);
                }
                CHECK(pg_says(PG_ALL, want, UI_FONT_BAND, UI_TEXT));
                CHECK_EQ(pg_says(PG_ALL, TR(PB_DONE), UI_FONT_BODY,
                                 UI_ACCENT), !open);
                CHECK_EQ(shows(PLANE_C_GO_ON, 0), open);
                CHECK_STR_EQ(pb_label(PLANE_C_GO_ON, 0, buf, sizeof(buf)),
                             TR(PB_CONTINUE_ON));
                CHECK(shows(PLANE_C_DONE, 0));
            }
            /* A result that is not on the card: SAVE AGAIN, no CONTINUE. */
            pb.failed = (uint8_t)PLANE_ST_FULL;
            CHECK(shows(PLANE_C_SAVE_AGAIN, 0));
            CHECK(!shows(PLANE_C_GO_ON, 0));
            pg_tap(PLANE_C_DONE, 0);
            CHECK_EQ(pl_v.pop, PLANE_POP_UNSAVED);
            CHECK_EQ(pl_v.page, PLANE_PAGE_BATCH);
            pl_v.pop = (uint8_t)PLANE_POP_NONE;
            pb.failed = (uint8_t)PLANE_ST_OK;
            pg_tap(PLANE_C_DONE, 0);
            CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
        }
    }
}

/* The footer: the plane, its batch and its run; without a card that. */
TEST_CASE(the_foot_names_the_batch_or_the_missing_card)
{
    char want[64];
    pg_place(false);
    EACH_LANGUAGE {
        g_card.mounted = true;
        frames(2);
        pg_pose(PLANE_STEP_END, PLANE_RUN_LIMIT_RUN, PLANE_K_NONE);
        pg_draw();
        (void)snprintf(want, sizeof(want), TR(PB_FOOT), 7u, "LIMIT RUN");
        CHECK(pg_says(PG_ALL, want, UI_FONT_BAND, UI_TEXT_DIM)
              || pg_says(PG_ALL, want, UI_FONT_LABEL, UI_TEXT_DIM));
        g_card.mounted = false;
        pb.on = false;
        frames(3);
        CHECK(!plane_ctl_mounted());
        pg_pose(PLANE_STEP_END, PLANE_RUN_LIMIT_RUN, PLANE_K_NONE);
        pg_draw();
        CHECK(!pg_says(PG_ALL, want, UI_FONT_BAND, UI_TEXT_DIM)
              && !pg_says(PG_ALL, want, UI_FONT_LABEL, UI_TEXT_DIM));
    }
    memset(&pb, 0, sizeof(pb));
}

int main(void)
{
    RUN(every_end_has_its_word_and_its_colour);
    RUN(a_result_names_its_reason_and_what_to_check);
    RUN(a_result_names_the_errors_site);
    RUN(a_result_says_where_the_node_goes);
    RUN(the_throws_are_named_by_the_surfaces_way);
    RUN(a_searchs_figures_are_on_the_card);
    RUN(the_first_moves_question_names_both_ways);
    RUN(another_servo_is_named_by_what_differs);
    RUN(a_run_shows_its_phase_and_its_angle);
    RUN(center_says_what_it_moves);
    RUN(center_of_one_servo_names_that_servo);
    RUN(a_run_that_is_over_says_how_far_the_outputs_are);
    RUN(the_last_open_servo_is_not_named_as_the_next);
    RUN(center_names_the_end_before);
    RUN(the_first_row_that_holds_back_gives_the_reason);
    RUN(a_pressed_row_is_lit);
    RUN(the_makers_choices_stand_on_ready);
    RUN(the_cards_row_says_what_is_not_saved);
    RUN(what_a_person_does_by_hand_is_on_the_card);
    RUN(wire_lists_the_ports_to_look_at);
    RUN(a_gpio_and_the_widest_name_stand_whole);
    RUN(the_plug_buttons_and_wire_stand_as_the_plugs);
    RUN(the_list_tells_the_states_apart);
    RUN(the_list_names_what_takes_no_part);
    RUN(the_lists_head_counts_and_names_what_is_open);
    RUN(the_foot_names_the_batch_or_the_missing_card);
    return test_summary("plane_batch_pages");
}
