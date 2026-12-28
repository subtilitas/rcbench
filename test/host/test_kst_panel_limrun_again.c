/**
 * @file
 * @brief LIMIT RUN started again after a run that failed with values written
 *         (shared/servo/include/servo_orig.h): the card and the report of the failed
 *         one, and the 40% of the new one on the values before it.
 *
 * The bench is kst_limrun_rig.h.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_limrun_rig.h"
#include "servo_active.h"
#include "servo_end_ask.h"
#include "servo_run.h"

#include "../../shared/ui/plane/plane_batch_int.h"
#include "../../shared/ui/servo_run/servo_end_ask_test.h"

/* LIMIT RUN's card reads @p text above every other line that names a value or
 * RESTORE: directly under the verdict. */
static bool lr_under_verdict(const char *text)
{
    char want[96], b[96];
    snprintf(want, sizeof(want), TR(SV_LIM_VERDICT),
             ui_servo_str(SERVO_STR_FAIL));
    for (int i = 0; i < 7; ++i) {
        if (strcmp(servo_screen_limit_line(i, b, sizeof(b)), want) == 0) {
            return strcmp(servo_screen_limit_line(i + 1, b, sizeof(b)), text)
                   == 0;
        }
    }
    return false;
}

/** @brief DO NOT WRITE for each end the run asks about. */
static void leave_ends(void)
{
    for (unsigned k = 0u; k < 2u; ++k) {
        const gfx_rect_t r = ea_rect(AREA, EA_LEAVE, k);
        if (r.w > 0) {
            ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1u);
            ev(cx(r), cy(r), TOUCH_EVENT_UP, 1u);
        }
    }
}

/* A load that sets in at 110us of horn on the high side once both sides hold
 * their first value: the run asks, and with that end left it ends with both
 * sides changed.  Card and report say what the servo holds against before
 * and RESTORE before a new run, first.  START again without RESTORE is not
 * blocked: its 40% count on the 150 before the first run, so it asks again
 * and writes nothing; and once more the same.  RESTORE and the load gone, a
 * run passes. */
TEST_CASE(a_new_run_without_restore_cannot_creep_down)
{
    static const uint16_t k_was[2] = { 150u, 150u };
    lr_fresh(false);
    CHECK(servo_active_set("KST_X10-0000A", SERVO_ACTIVE_SCAN, false));
    lr.sv.cfg.stop_hi_us = 1800u;
    lr_start();
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 400000 && servo_screen_limit_running(); ++i) {
        lr_ms(1u);
        lr.load = servo(KST_F_RIGHT_ANGLE) < 150u;
        leave_ends();
    }
    lr_ms(2000u);
    CHECK(!servo_run_put_back("KST_X10-0000A", k_was));
    const uint16_t left = servo(KST_F_LEFT_ANGLE);
    const uint16_t right = servo(KST_F_RIGHT_ANGLE);
    CHECK(left < 150u && right < 150u);
    char want[96];
    for (int run = 0; run < 3; ++run) {
        if (run > 0) {
            lr.len = 0u;
            lr_run_list();              /* MODE and SERVO PULSES stay */
            CHECK(scr->back());
            lr_hold_start();
            CHECK(servo_screen_limit_running());
            for (int i = 0; i < 6000 && servo_screen_limit_running(); ++i) {
                lr_ms(100u);
                leave_ends();
            }
            lr_ms(2000u);
            CHECK_EQ(servo(KST_F_LEFT_ANGLE), left);
            CHECK_EQ(servo(KST_F_RIGHT_ANGLE), right);
            CHECK(strstr(lr.report, "writes sent 0,") != NULL);
        }
        go(SERVO_FN_LIMRUN);
        CHECK(strstr(lr.report, "FAIL - end left as it was, as chosen\n")
              != NULL);
        CHECK(strstr(lr.report, "asked: not written") != NULL);
        snprintf(want, sizeof(want), "as chosen\nServo holds:    LEFT ANGLE "
                 "150 -> %u, RIGHT ANGLE 150 -> %u\n", left, right);
        CHECK(strstr(lr.report, want) != NULL);
        CHECK(strstr(lr.report, "\n                RESTORE before a new run\n")
              != NULL);
        for (int l = 0; l < 2; ++l) {
            ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
            snprintf(want, sizeof(want), TR(SV_LIM_SET), 150u, left, 150u,
                     right);
            CHECK(lr_under_verdict(want));
            snprintf(want, sizeof(want), TR(SV_LIM_HELD_RESTORE),
                     TR(SVH_KST));
            CHECK(lr_card_line(want));
            snprintf(want, sizeof(want), TR(SV_LIM_RESTORE), TR(SVH_KST));
            CHECK(!lr_card_line(want));
            CHECK(lr_card_line(TR(SV_LIM_NEAR_CHECK)));
        }
        ui_text_set_language(UI_LANG_EN);
    }
    /* RESTORE, as the KST page writes it, and the load gone. */
    lr.load = false;
    lr.armed = false;
    lr_ms(40u);
    program_open();
    press_port();
    settle();
    lr_ms(100u);                /* frames of the panel, which follow the page */
    CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    tap(val(PG_SERVO, 3, 0));
    tap(kst_panel_choice_rect(choice(TR(KP_FROM_RUN))));
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    settle();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 150u);
    /* Whoever keeps that the servo has to be restored learns it here. */
    CHECK(!servo_run_put_back("KST_X10-0000A", k_was));
    lr_ms(100u);
    CHECK(servo_run_put_back("KST_X10-0000A", k_was));
    /* A batch's row of this servo, of another one, and of more travel. */
    static const struct { const char *id; uint16_t left; bool goes; } k_row[] = {
        { "KST_X10-0000A", 150u, true }, { "KST_X10-0000B", 150u, false },
        { "KST_X10-0000A", 151u, false }, { "KST_X10-0000A", 0u, false },
    };
    for (size_t i = 0u; i < sizeof(k_row) / sizeof(k_row[0]); ++i) {
        plane_row_t *r = &plane_ctl_batch()->row[PLANE_K_RUDDER_1];
        memset(plane_ctl_batch(), 0, sizeof(*plane_ctl_batch()));
        (void)snprintf(r->servo, sizeof(r->servo), "%s", k_row[i].id);
        r->restore[0] = k_row[i].left;
        r->restore[1] = k_row[i].left != 0u ? 150u : 0u;
        CHECK_EQ(pb_put_back(), k_row[i].goes);
        CHECK_EQ(r->restore[0], k_row[i].goes ? 0u : k_row[i].left);
    }
    press_port();
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    settle();
    lr_ms(2000u);
    lr.len = 0u;
    lr_run_list();
    CHECK(scr->back());
    lr_hold_start();
    CHECK(servo_screen_limit_running());
    lr_run_out();
    CHECK(strstr(lr.report, "Result:         PASS\n") != NULL);
}

int main(void)
{
    RUN(a_new_run_without_restore_cannot_creep_down);
    return test_summary("kst_panel_limrun_again");
}
