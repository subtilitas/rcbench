/**
 * @file
 * @brief The SERVO screen's limit run on a Hitec servo
 *         (shared/ui/servo_run/servo_limit_seam.c, servo_limit_panel.c, the
 *         Hitec run seam hitec_panel_run.h): the LIMIT RUN settings' SERVO row,
 *         the card's lines, the refusals before a start, a D series run that
 *         programs 0xB2 and 0xB0 through the seam, a STOP that ends a run with
 *         every output off, and the 5.0V every run session asks.
 *
 * The bench is hitec_limit_panel_rig.h.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_limit_panel_rig.h"
#include "hitec_prog_run.h"
#include "servo_active.h"
#include "servo_end_ask.h"

#include "servo_ready_int.h"
#include "ui_text.h"
#include "../../shared/ui/servo_run/servo_end_ask_test.h"

/** @brief The screen's left column, where LIMIT RUN asks. */
static const gfx_rect_t k_left = { UI_MARGIN, UI_MARGIN, 620,
                                   436 - UI_MARGIN };
/* Of servo_screen_int.h, whose layout macros are the rig's too. */
void servo_orig_keep_begin(void);
bool servo_orig_keep_first(uint8_t fam, servo_limrun_servo_t *sv);

/* Row @p i of the open list. */
static ui_setlist_row_t list_row(int i)
{
    return servo_screen_list()->host->row(i);
}

/* The list's rows on a bench where both programmers can run: SERVO
 * picked from its choice list, SERVO PULSES locked with a Hitec family,
 * D RECEIVE under SERVO with HITEC D SERIES only.  The series is LIMIT
 * RUN's own: the HITEC page's SET_HITEC_SERIES changes nothing here, and
 * opening the HITEC or the KST programmer leaves the pick as it is. */
TEST_CASE(the_limit_run_list_picks_its_own_family_and_hides_servo_pulses)
{
    hl_fresh(true);
    open_limrun_list();                /* the list, on a SAFE bench */
    scr->tick(0.02f);
    /* KST/CHASERVO first, no D RECEIVE: SERVO PULSES under SERVO. */
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_KST);
    CHECK(list_row(LL_PULSES).kind == (uint8_t)UI_SL_CUSTOM);
    sl_choose(LL_SERVO, SERVO_LIMRUN_FAM_HITEC_D);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_HITEC_D);
    /* D RECEIVE under SERVO: the HITEC page's setting. */
    CHECK(list_row(LL_RX).kind == (uint8_t)UI_SL_SETTING);
    CHECK_EQ(list_row(LL_RX).id, SET_HITEC_RX);
    /* HITEC locks SERVO PULSES, one row down: a step changes nothing. */
    CHECK(!servo_screen_limit_pulses());
    HL_STEP(LL_PULSES + 1);
    CHECK(!servo_screen_limit_pulses());
    /* CLASSIC from the list, with the HITEC page at D SERIES: CLASSIC, and
     * no D RECEIVE. */
    sl_choose(LL_SERVO, SERVO_LIMRUN_FAM_HITEC_C);
    CHECK_EQ(settings_get_int(SET_HITEC_SERIES), (int)HITEC_D);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_HITEC_C);
    CHECK(list_row(LL_PULSES).kind == (uint8_t)UI_SL_CUSTOM);
    /* The HITEC page's series moves; LIMIT RUN's stays. */
    settings_set(SET_HITEC_SERIES, (float)HITEC_CLASSIC);
    settings_set(SET_HITEC_SERIES, (float)HITEC_D);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_HITEC_C);
    /* Back to KST/CHASERVO: SERVO PULSES taps again. */
    sl_choose(LL_SERVO, SERVO_LIMRUN_FAM_KST);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_KST);
    HL_STEP(LL_PULSES);
    CHECK(servo_screen_limit_pulses());
    HL_STEP(LL_PULSES);
    /* HITEC D SERIES, then the programmers' tiles: the pick stays, and
     * RUDDER AUTO's own is untouched. */
    sl_choose(LL_SERVO, SERVO_LIMRUN_FAM_HITEC_D);
    go(SERVO_FN_HITEC);
    hl_ms(100u);
    CHECK(hitec_panel_is_open());
    hitec_panel_close();
    hl_ms(100u);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_HITEC_D);
    open_kst();
    hl_ms(100u);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_HITEC_D);
    close_kst();
    hl_ms(100u);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_HITEC_D);
    CHECK_EQ(servo_screen_rauto_family(), 0);    /* KST/CHASERVO */
}

/* The refusals a Hitec run meets before any hold: PULSE MIN and MAX short
 * of the model's full travel, and a classic servo with no PD mini. */
TEST_CASE(a_hitec_start_is_refused_before_a_drive_where_it_cannot_run)
{
    char want[80];

    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    CHECK(servo_screen_limit_blocked() == NULL);
    choose_type(0);                          /* STANDARD PWM: 1000-2000us */
    hl_ms(100u);
    snprintf(want, sizeof(want), TR(SV_LIM_HITEC_RANGE), 850u, 2150u);
    CHECK(servo_screen_limit_blocked() != NULL);
    CHECK_STR_EQ(servo_screen_limit_blocked(), want);
    CHECK_STR_EQ(want, "HITEC: SET PULSE MIN/MAX TO COVER 850-2150us");
    /* The RANGE row shows its tag with the model's pulses; the band and a
     * tap keep the whole text. */
    rdy_row_t r;
    CHECK(lim_ready_row(LRR_RANGE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK_STR_EQ(r.why, want);
    CHECK_STR_EQ(r.value, "NEEDS 850-2150us");
    ui_text_set_language(UI_LANG_DE);
    CHECK(lim_ready_row(LRR_RANGE, &r));
    CHECK_STR_EQ(r.value, "BRAUCHT 850-2150us");
    CHECK_STR_EQ(r.why, "HITEC: STELLE PULS MIN/MAX AUF 850-2150us");
    ui_text_set_language(UI_LANG_EN);
    hl_hold_start();
    CHECK(!servo_screen_limit_running());
    CHECK_EQ(g_drv.d_writes, 0u);
    choose_type(2);
    hl_ms(100u);
    CHECK(servo_screen_limit_blocked() == NULL);
    /* LIMIT RUN at CLASSIC: its entry needs a supply the bench switches. */
    settings_set(SET_LIMIT_FAMILY, (float)SERVO_LIMRUN_FAM_HITEC_C);
    hl_ms(100u);
    CHECK_STR_EQ(servo_screen_limit_blocked(), TR(HP_NEED_PD_C));
    settings_set(SET_LIMIT_FAMILY, (float)SERVO_LIMRUN_FAM_HITEC_D);
}

/**
 * @brief PULSE MIN and MAX typed on the output settings, back to TEST.
 * @param min PULSE MIN, us, as typed
 * @param max PULSE MAX, us, as typed
 */
static void hl_pulses(const char *min, const char *max)
{
    open_settings();
    sl_tap(HL_MIN);                  /* PULSE MIN */
    keys(min);
    sl_tap(HL_MAX);                  /* PULSE MAX */
    keys(max);
    close_settings();
    hl_ms(100u);
}

/* The D series model's full travel at the exact limits: PULSE MIN 850us and
 * MAX 2150us take it; 851us or 2149us falls 1us short. */
TEST_CASE(pulse_min_850us_and_max_2150us_are_the_d_series_exact_limits)
{
    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    hl_pulses("850", "2150");
    CHECK(servo_screen_limit_blocked() == NULL);
    hl_pulses("851", "2150");
    CHECK_STR_EQ(servo_screen_limit_blocked(),
                 "HITEC: SET PULSE MIN/MAX TO COVER 850-2150us");
    hl_pulses("850", "2149");
    CHECK_STR_EQ(servo_screen_limit_blocked(),
                 "HITEC: SET PULSE MIN/MAX TO COVER 850-2150us");
    hl_pulses("850", "2150");
    CHECK(servo_screen_limit_blocked() == NULL);
}

/* SEARCH + PROGRAM on the D485HW, no PD mini: the read session, then each
 * write a session of the Hitec programmer -- SAFE, CONNECT, the write with
 * its save and reboot, LEAVE, ARMED -- 0xB2 and 0xB0 lowered toward 0xC2
 * until neither end binds, one backup file, PASS. */
TEST_CASE(a_d_series_limit_run_programs_0xb2_and_0xb0_through_the_seam)
{
    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    CHECK(servo_screen_limit_blocked() == NULL);
    hl_hold_start();
    CHECK(servo_screen_limit_running());
    hl_run_out();
    CHECK(!servo_screen_limit_running());
    CHECK(strstr(hlp.report, "Result:         PASS\n") != NULL);
    CHECK(strstr(hlp.report, "Hitec D SERIES") != NULL);
    CHECK(strstr(hlp.report, "LEFT END (0xB2): 4841 before") != NULL);
    CHECK(strstr(hlp.report, "RIGHT END (0xB0): 4811 before") != NULL);
    /* On the wire: both end points moved toward NEUTRAL, NEUTRAL stayed. */
    CHECK_EQ(g_drv.dreg[0xC2], 8192u);
    CHECK(g_drv.dreg[0xB2] > 3351u && g_drv.dreg[0xB2] < 8192u);
    CHECK(g_drv.dreg[0xB0] < 13003u && g_drv.dreg[0xB0] > 8192u);
    /* Each write sent saved and restarted the servo; each LEAVE restarted
     * it once more. */
    CHECK(strstr(hlp.report, "writes sent 3,") != NULL);
    CHECK_EQ(g_drv.d_saves, 3u);
    CHECK(g_drv.d_reboots > g_drv.d_saves);
    /* The full travel inside both stops by the model's resolution: a push
     * of 3us past a stop draws less than the knee (test_servo_limrun.c). */
    hlp.cmd = 850u;
    CHECK(hl_horn() >= 1150u - 3u);
    hlp.cmd = 2150u;
    CHECK(hl_horn() <= 1880u + 3u);
    /* One backup file, the servo as the run found it. */
    CHECK_EQ(g_files_saves, 1u);
    CHECK(strstr(hlp.report, "Backup:         HITEC001") != NULL);
    /* The bench back to ARMED after every session, SAFE after the run's
     * end; the run's end shut the write gate. */
    CHECK(!hlp.armed);
    CHECK(hlp.arms >= 2u);
    CHECK(!hitec_prog_write_on(model()));
    CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
}

/* A classic HS-5645MG at DIRECTION CCW: the short pulses are cell 0x13's,
 * 194 counts, 427us past the stop at 1150us; the long ones cell 0x14's,
 * 162 counts, 356us inside the stop at 1880us.  The run lowers 0x13 only
 * and names it LEFT END. */
TEST_CASE(a_classic_ccw_limit_run_lowers_cell_0x13_for_the_short_pulses)
{
    hl_fresh(true);
    servo_hs5645();
    hl_classic_ccw();
    /* LIMIT RUN's own CLASSIC, picked on its READY card: the HITEC page
     * stays at D SERIES, and the run's sessions go in as CLASSIC. */
    hl_card_family(SERVO_LIMRUN_FAM_HITEC_C);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_HITEC_C);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_C, true);
    CHECK_EQ(settings_get_int(SET_HITEC_SERIES), (int)HITEC_D);
    CHECK(servo_screen_limit_blocked() == NULL);
    hl_hold_start();
    CHECK(servo_screen_limit_running());
    hl_run_out();
    CHECK(!servo_screen_limit_running());
    CHECK(strstr(hlp.report, "Result:         PASS\n") != NULL);
    CHECK(strstr(hlp.report, "DIRECTION CCW") != NULL);
    CHECK(strstr(hlp.report, "LEFT END (CELL 0x13): 194 before") != NULL);
    CHECK(strstr(hlp.report, "RIGHT END (CELL 0x14): 162 before") != NULL);
    CHECK(g_drv.eeprom[0x13] < 194u);
    CHECK_EQ(g_drv.eeprom[0x14], 162u);
    CHECK_EQ(g_drv.eeprom[0x1B] & 1u, 0u);
    /* The run over, the programmer's series is the HITEC page's again. */
    CHECK_EQ(hitec_prog_series(model()), (uint8_t)HITEC_D);
}

/* A STOP while the run searches after its first write: the run ends
 * ABORTED, the servo let go, the supply's output off, the bench SAFE, and
 * the box names the backup file to load. */
TEST_CASE(a_stop_during_a_hitec_run_ends_it_with_every_output_off)
{
    hl_fresh(true);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    hl_hold_start();
    CHECK(servo_screen_limit_running());
    /* Until the first write landed and the bench is ARMED again. */
    for (int i = 0; i < 400000 && g_drv.d_saves == 0u; ++i) {
        hl_ms(1u);
    }
    CHECK(g_drv.d_saves == 1u);
    for (int i = 0; i < 20000 && !hlp.armed; ++i) {
        hl_ms(1u);
    }
    CHECK(hlp.armed);
    hl_ms(500u);
    CHECK(servo_screen_limit_running());
    /* The run holds the screen: SERVO takes no pick. */
    CHECK(servo_screen_family_refused() != NULL);
    tap(SV_RDY_X, SV_RDY_ROW_Y(1));          /* LRR_SERVO */
    CHECK_EQ(servo_screen_family_choices(), -1);
    CHECK_EQ(servo_screen_limit_family(), SERVO_LIMRUN_FAM_HITEC_D);
    const unsigned offs = hlp.offs;
    const unsigned disarms = hlp.disarms;
    press_stop();
    servo_screen_cancel_arm();
    hlp.armed = false;
    servo_screen_set_armed(false);
    hl_ms(200u);
    CHECK(!servo_screen_limit_running());
    CHECK(hlp.offs > offs);
    CHECK(!hlp.pd_out);
    CHECK(hlp.disarms > disarms);        /* the pulse ends where it stands */
    CHECK_EQ(hlp.cmd, 1500u);
    CHECK(!hlp.armed);
    hl_ms(1000u);
    CHECK(strstr(hlp.report, "ABORTED") != NULL);
    CHECK(strstr(hlp.report, "Restore:        RESTORE on the programming page") != NULL);
    CHECK(!hitec_prog_write_on(model()));
    /* No ARM follows the STOP. */
    const unsigned arms = hlp.arms;
    hl_ms(3000u);
    CHECK_EQ(hlp.arms, arms);
}

/* A STOP after the first write's session saved HITEC001 and before the
 * write's answer: the write may land, so the run counts as programmed,
 * RESTORE is offered and the report names the backup. */
TEST_CASE(a_stop_with_the_first_hitec_write_on_its_way_offers_restore)
{
    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    hl_hold_start();
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 400000 && g_files_saves == 0u; ++i) {
        hl_ms(1u);
    }
    CHECK_EQ(g_files_saves, 1u);
    CHECK_EQ(g_drv.d_saves, 0u);
    CHECK(servo_screen_limit_running());
    press_stop();
    servo_screen_cancel_arm();
    hlp.armed = false;
    servo_screen_set_armed(false);
    hl_ms(200u);
    CHECK(!servo_screen_limit_running());
    hl_ms(10000u);
    CHECK(strstr(hlp.report, "ABORTED") != NULL);
    CHECK(strstr(hlp.report, "Backup:         HITEC001") != NULL);
    CHECK(strstr(hlp.report, "Restore:        RESTORE on the programming page") != NULL);
    CHECK(!hlp.armed);
    CHECK(!hitec_prog_write_on(model()));
}

/* The high stop at 100us once the servo saved the run's first values. */
static void stop_comes_near(void)
{
    if (g_drv.d_saves >= 2u) {
        hlp.sv.cfg.stop_hi_us = 1600u;
    }
}

/** @brief The run to its question on the high end alone, and DO NOT WRITE. */
static void leave_the_high_end(void)
{
    for (int i = 0; i < 6000 && servo_screen_limit_running() && !ea_shown();
         ++i) {
        hl_ms(100u);
    }
    CHECK(ea_shown());
    CHECK(ea_rect(k_left, EA_LEAVE, SERVO_LIMRUN_LO).w == 0);
    const gfx_rect_t r = ea_rect(k_left, EA_LEAVE, SERVO_LIMRUN_HI);
    ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1);
    hl_ms(40u);
    ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1);
    hl_ms(2000u);
    CHECK(!servo_screen_limit_running());
}

/* A D series run whose end is under 40% after a write and is left, and START
 * again with the backup not loaded, an end at 270us of horn: over 40% of what
 * the first run left, under 40% of the 723us before it.  Asked again, nothing
 * written; the report and the card name the file. */
TEST_CASE(a_new_hitec_run_counts_on_the_values_of_the_backup)
{
    hl_fresh(false);
    CHECK(servo_active_set("HIT_D-00001", SERVO_ACTIVE_SCAN, false));
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    hlp.each_ms = stop_comes_near;
    hl_hold_start();
    CHECK(servo_screen_limit_running());
    leave_the_high_end();
    CHECK(strstr(hlp.report, "FAIL - end left as it was, as chosen\n") != NULL);
    const uint32_t b2 = g_drv.dreg[0xB2], b0 = g_drv.dreg[0xB0];
    CHECK(b2 > 3351u && b0 < 13003u);
    char want[96];
    snprintf(want, sizeof(want), "Servo holds:    LEFT END (0xB2) 4841 -> %u, "
             "RIGHT END (0xB0) 4811 -> %u\n", (unsigned)(8192u - b2),
             (unsigned)(b0 - 8192u));
    CHECK(strstr(hlp.report, want) != NULL);
    hlp.each_ms = NULL;
    hlp.sv.cfg.stop_hi_us = 1770u;
    memset(hlp.report, 0, sizeof(hlp.report));
    hlp.len = 0u;
    const unsigned saves = g_drv.d_saves;
    hlp.armed = true;
    servo_screen_set_armed(true);
    hl_ms(200u);
    hl_hold_start();
    CHECK(servo_screen_limit_running());
    leave_the_high_end();
    CHECK(strstr(hlp.report, "FAIL - end left as it was, as chosen\n") != NULL);
    CHECK(strstr(hlp.report, want) != NULL);
    CHECK_EQ(g_drv.d_saves, saves);
    CHECK_EQ(g_drv.dreg[0xB2], b2);
    CHECK_EQ(g_drv.dreg[0xB0], b0);
    bool named = false;
    for (int i = 0; i < 8; ++i) {
        char b[96];
        named = named || strstr(servo_screen_limit_line(i, b, sizeof(b)),
                                "HITEC001") != NULL;
    }
    CHECK(named);
}

/** @brief A run ended by a person at its next save in the servo. */
static void stopped_at_a_save(void)
{
    const unsigned saves = g_drv.d_saves;
    hlp.armed = true;
    servo_screen_set_armed(true);
    hl_ms(200u);
    memset(hlp.report, 0, sizeof(hlp.report));
    hlp.len = 0u;
    hl_hold_start();
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 400000 && servo_screen_limit_running()
                    && g_drv.d_saves == saves; ++i) {
        gfx_rect_t r = ea_rect(k_left, EA_WRITE, SERVO_LIMRUN_LO);
        if (r.w == 0) {
            r = ea_rect(k_left, EA_WRITE, SERVO_LIMRUN_HI);
        }
        if (r.w > 0) {                      /* an end near: written */
            ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1);
            hl_ms(2100u);
            ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1);
        }
        hl_ms(1u);
    }
    CHECK(servo_screen_limit_running());
    servo_screen_cancel_arm();
    hlp.armed = false;
    servo_screen_set_armed(false);
    hl_ms(10000u);
    CHECK(!servo_screen_limit_running());
}

/* Two D series runs in a row that end with a value written: the second one
 * saves a file of the first one's leftovers, and the card and the report
 * still name the first file, which holds the servo's own values. */
TEST_CASE(a_second_failed_hitec_run_names_the_first_file)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    hl_fresh(false);
    CHECK(servo_active_set("HIT_D-00001", SERVO_ACTIVE_SCAN, false));
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    memset(mem, 0, sizeof(mem));
    servo_orig_keep_start(mem, NULL, 0u);
    for (int run = 0; run < 2; ++run) {
        if (run == 1) {
            hlp.sv.cfg.stop_lo_us = 1250u;   /* another value is written */
            hlp.sv.cfg.stop_hi_us = 2000u;
        }
        stopped_at_a_save();
        CHECK_EQ(g_files_saves, (unsigned)run + 1u);
        CHECK(strstr(hlp.report, "Backup:         HITEC001") != NULL);
        bool named = false;
        for (int i = 0; i < 8; ++i) {
            char b[96];
            const char *line = servo_screen_limit_line(i, b, sizeof(b));
            named = named || strstr(line, "HITEC001") != NULL;
            CHECK(strstr(line, "HITEC002") == NULL);
        }
        CHECK(named);
    }
    servo_orig_list_t l;
    memset(&l, 0, sizeof(l));
    (void)servo_orig_get(&l, mem[0], SERVO_ORIG_BYTES);
    (void)servo_orig_get(&l, mem[1], SERVO_ORIG_BYTES);
    CHECK_EQ(l.n, 1u);
    CHECK_EQ(l.rec[0].value[0], 4841u);
    CHECK_EQ(l.rec[0].value[1], 4811u);
}

/** @brief A tap or a press on the HITEC page. */
static void page_press(gfx_rect_t r, uint32_t ms)
{
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .strength = 40 } };
    e.point.x = (int16_t)(r.x + r.w / 2);
    e.point.y = (int16_t)(r.y + r.h / 2);
    CHECK(r.w > 0);
    hitec_panel_event(&e);
    hl_ms(ms);
    e.type = TOUCH_EVENT_UP;
    hitec_panel_event(&e);
    hl_ms(40u);
}

/** @brief The entry of the open list that reads @p t. */
static int entry(const char *t)
{
    for (int i = 0; hitec_panel_choice_label(i) != NULL; ++i) {
        if (strcmp(hitec_panel_choice_label(i), t) == 0) {
            return i;
        }
    }
    printf("      no entry \"%s\"\n", t);
    return -1;
}

/** @brief RESTORE's row of the SERVO tab, pressed. */
static void restore_open(void)
{
    page_press(hitec_panel_tab_rect(HITEC_PANEL_SERVO), 0u);
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 2; ++col) {
            const char *l = hitec_panel_label(HITEC_PANEL_SERVO, row, col);
            if (hitec_panel_editor() == 0 && l != NULL
                && strcmp(l, TR(KP_RESTORE)) == 0) {
                page_press(hitec_panel_value_rect(HITEC_PANEL_SERVO, row, col),
                           0u);
            }
        }
    }
    CHECK(hitec_panel_choice_label(0) != NULL);
}

/* RESTORE on the HITEC page after a failed run.  With the label the entry
 * writes the servo's own values; without it the list has them, the page
 * says that the servo is not known, CANCEL writes nothing, and with a card
 * or without the two ends go back as registers. */
TEST_CASE(the_hitec_page_restores_a_failed_run)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    for (int known = 0; known < 2; ++known) {
        char t[128];
        hl_fresh(false);
        hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
        memset(mem, 0, sizeof(mem));
        servo_orig_keep_start(mem, NULL, 0u);
        if (known != 0) {
            CHECK(servo_active_set("HIT_D-00001", SERVO_ACTIVE_SCAN, false));
        } else {
            (void)servo_active_clear(false);
        }
        stopped_at_a_save();
        CHECK(g_drv.dreg[0xB2] != 3351u || g_drv.dreg[0xB0] != 13003u);
        const uint32_t b2 = g_drv.dreg[0xB2];
        hitec_panel_open();
        CHECK_EQ(hitec_panel_run_connect((uint8_t)HITEC_D, true, 5000u, 1000u),
                 HITEC_PROG_MSG_NONE);
        hl_ms(8000u);
        CHECK(hitec_panel_holds_port());
        hitec_panel_run_end();
        CHECK_EQ(servo_orig_keep_count(false), 1u);
        restore_open();
        if (known != 0) {
            page_press(hitec_panel_choice_rect(entry(TR(KP_FROM_RUN))), 0u);
        } else {
            CHECK(strcmp(hitec_panel_choice_label(0), TR(KP_FROM_RUN)) != 0);
            for (int k = 0; k < 2; ++k) {
                if (k == 1) {
                    restore_open();
                }
                snprintf(t, sizeof(t), TR(SOR_LIST), 1u);
                page_press(hitec_panel_choice_rect(entry(t)), 0u);
                page_press(hitec_panel_choice_rect(
                               entry("3351/13003 HITEC001  FITS")), 0u);
                CHECK_EQ(hitec_panel_editor(), 3);
                if (k == 0) {
                    page_press(hitec_panel_cancel_rect(), 0u);
                    CHECK_EQ(hitec_prog_changes(model()), 0u);
                }
            }
        }
        bool says = false, asks = false;
        if (known != 0) {
            snprintf(t, sizeof(t), TR(SOR_FROM_LABEL), "HITEC001",
                     "HIT_D-00001");
        } else {
            snprintf(t, sizeof(t), TR(SOR_FROM), "HITEC001");
        }
        for (int i = 0; hitec_panel_page_line(i) != NULL; ++i) {
            says = says || strcmp(hitec_panel_page_line(i), t) == 0;
            asks = asks
                   || strcmp(hitec_panel_page_line(i), TR(SOR_NOT_SURE)) == 0;
        }
        CHECK(says);
        CHECK_EQ(asks, known == 0);
        CHECK_EQ(g_drv.dreg[0xB2], b2);
        page_press(hitec_panel_apply_rect(), 2300u);
        hl_ms(12000u);
        CHECK_EQ(g_drv.dreg[0xB2], 3351u);
        CHECK_EQ(g_drv.dreg[0xB0], 13003u);
        CHECK_EQ(servo_orig_keep_count(false), 0u);
        (void)hitec_prog_leave(hitec_panel_model());
        hl_ms(8000u);
        hitec_panel_close();
    }
}

/* RESTORE on the HITEC page is cut between the two ends: the record it came
 * from has what it sends since the hold, in the memory that a restart
 * leaves, so the servo with one end back still fits it and is offered it
 * directly.  Before the hold, and after a CANCEL, the record is as it was. */
TEST_CASE(a_hitec_restore_notes_what_it_sends)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    static servo_orig_list_t l;
    /* The ends 3351 and 13003 as travels from NEUTRAL, 8192. */
    static const uint16_t k_was[2] = { 8192u - 3351u, 13003u - 8192u };
    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    memset(mem, 0, sizeof(mem));
    servo_orig_keep_start(mem, NULL, 0u);
    CHECK(servo_active_set("HIT_D-00001", SERVO_ACTIVE_SCAN, false));
    stopped_at_a_save();
    const uint32_t b2 = g_drv.dreg[0xB2], b0 = g_drv.dreg[0xB0];
    CHECK(b2 != 3351u && b0 == 13003u);
    g_drv.dreg[0xB0] = 12000u;          /* the other end written as well */
    hitec_panel_open();
    CHECK_EQ(hitec_panel_run_connect((uint8_t)HITEC_D, true, 5000u, 1000u),
             HITEC_PROG_MSG_NONE);
    hl_ms(8000u);
    hitec_panel_run_end();
    char t[64];
    for (int k = 0; k < 2; ++k) {
        restore_open();
        snprintf(t, sizeof(t), TR(SOR_LIST), 1u);
        page_press(hitec_panel_choice_rect(entry(t)), 0u);
        page_press(hitec_panel_choice_rect(0), 0u);
        CHECK_EQ(hitec_panel_editor(), 3);
        memset(&l, 0, sizeof(l));
        (void)servo_orig_get(&l, mem[0], SERVO_ORIG_BYTES);
        (void)servo_orig_get(&l, mem[1], SERVO_ORIG_BYTES);
        CHECK_EQ(l.n, 1u);
        CHECK(l.rec[0].sent[0] != k_was[0]);
        if (k == 0) {
            page_press(hitec_panel_cancel_rect(), 0u);
        }
    }
    page_press(hitec_panel_apply_rect(), 2300u);
    CHECK(g_drv.dreg[0xB2] == b2 || g_drv.dreg[0xB0] == 12000u);
    memset(&l, 0, sizeof(l));
    (void)servo_orig_get(&l, mem[0], SERVO_ORIG_BYTES);
    (void)servo_orig_get(&l, mem[1], SERVO_ORIG_BYTES);
    CHECK_EQ(l.n, 1u);
    CHECK_EQ(l.rec[0].left[0], 8192u - b2);
    CHECK_EQ(l.rec[0].left[1], 12000u - 8192u);
    CHECK_EQ(l.rec[0].sent[0], k_was[0]);
    CHECK_EQ(l.rec[0].sent[1], k_was[1]);
    servo_orig_read_t r;
    memset(&r, 0, sizeof(r));
    r.who = l.rec[0].who;
    r.now[2] = l.rec[0].sent[2];
    r.now[3] = l.rec[0].sent[3];
    for (int mix = 0; mix < 4; ++mix) {
        r.now[0] = (uint16_t)((mix & 1) != 0 ? k_was[0] : 8192u - b2);
        r.now[1] = (uint16_t)((mix & 2) != 0 ? k_was[1] : 12000u - 8192u);
        CHECK(servo_orig_of(&l, &r) == &l.rec[0]);
    }
    hl_ms(12000u);
    CHECK_EQ(servo_orig_keep_count(false), 0u);
    (void)hitec_prog_leave(hitec_panel_model());
    hl_ms(8000u);
    hitec_panel_close();
    (void)servo_active_clear(false);
}

/* DISMISS on the HITEC page takes 2s and writes nothing.  A record whose
 * values the servo holds already opens no page, and stays. */
TEST_CASE(the_hitec_page_dismisses_a_record)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    char t[64];
    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    memset(mem, 0, sizeof(mem));
    servo_orig_keep_start(mem, NULL, 0u);
    (void)servo_active_clear(false);
    stopped_at_a_save();
    g_drv.dreg[0xB2] = 3351u;
    g_drv.dreg[0xB0] = 13003u;
    hitec_panel_open();
    CHECK_EQ(hitec_panel_run_connect((uint8_t)HITEC_D, true, 5000u, 1000u),
             HITEC_PROG_MSG_NONE);
    hl_ms(8000u);
    hitec_panel_run_end();
    CHECK_EQ(servo_orig_keep_count(false), 1u);
    snprintf(t, sizeof(t), TR(SOR_LIST), 1u);
    CHECK_EQ(hitec_prog_edit(hitec_panel_model(), HITEC_P_D_SOFT_START, 60),
             HITEC_PROG_EDIT_OK);
    restore_open();
    page_press(hitec_panel_choice_rect(entry(t)), 0u);
    page_press(hitec_panel_choice_rect(entry("3351/13003 HITEC001  FITS")), 0u);
    CHECK_EQ(hitec_panel_editor(), 0);
    CHECK_EQ(hitec_prog_changes(model()), 1u);  /* the edit stands */
    CHECK_EQ(servo_orig_keep_count(false), 1u);
    const unsigned saves = g_drv.d_saves;
    for (int k = 0; k < 2; ++k) {
        restore_open();
        page_press(hitec_panel_choice_rect(entry(t)), 0u);
        const gfx_rect_t r = hitec_panel_choice_rect(0);
        const gfx_rect_t drop = { (int16_t)(r.x + r.w + 8), r.y, 130, r.h };
        page_press(drop, k == 0 ? 1000u : 2200u);
        CHECK_EQ(servo_orig_keep_count(false), k == 0 ? 1u : 0u);
        if (k == 0) {
            page_press(hitec_panel_choice_cancel_rect(), 0u);
        }
    }
    CHECK_EQ(hitec_panel_editor(), 0);
    CHECK_EQ(g_drv.d_saves, saves);
    (void)hitec_prog_leave(hitec_panel_model());
    hl_ms(8000u);
    hitec_panel_close();
}

/* An end near the center on a D series servo, whose session switches no
 * supply on: a PD mini stays on through the question, as a supply from
 * elsewhere does, and the bench is SAFE without a pulse.  2s write. */
TEST_CASE(a_hitec_end_near_the_center_is_asked_about)
{
    for (int pd = 0; pd < 2; ++pd) {
        hl_fresh(pd != 0);
        hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
        hlp.sv.cfg.stop_lo_us = 1380u;
        hl_hold_start();
        for (int i = 0; i < 4000 && servo_screen_limit_running()
                        && !ea_shown(); ++i) {
            hl_ms(100u);
        }
        CHECK(ea_shown());
        hl_ms(4000u);
        CHECK(!hlp.armed);
        CHECK_EQ(hlp.offs, 0u);
        CHECK_EQ(hlp.pd_out, pd != 0);
        CHECK_STR_EQ(ea_supply_text(), TR(EA_SUP_STAYS));
        CHECK_EQ(g_drv.d_saves, 0u);
        const gfx_rect_t r = ea_rect(k_left, EA_WRITE, SERVO_LIMRUN_LO);
        CHECK(r.w > 0);
        ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1);
        hl_ms(1800u);
        CHECK(ea_shown());
        hl_ms(300u);
        ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1);
        CHECK(!ea_shown());
        hl_run_out();
        CHECK(strstr(hlp.report, "asked: written") != NULL);
        CHECK(strstr(hlp.report, "Result:         PASS\n") != NULL);
        CHECK(g_drv.d_saves > 0u);
    }
}

/* RESTORE opened and cancelled, by its button or by the home tag, or opened
 * with nothing to write: the edits a person has not written yet stand as
 * before.  Only the hold drops them. */
TEST_CASE(a_restore_cancelled_keeps_the_edits)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    char t[64];
    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    memset(mem, 0, sizeof(mem));
    servo_orig_keep_start(mem, NULL, 0u);
    CHECK(servo_active_set("HIT_D-00001", SERVO_ACTIVE_SCAN, false));
    stopped_at_a_save();
    hitec_panel_open();
    CHECK_EQ(hitec_panel_run_connect((uint8_t)HITEC_D, true, 5000u, 1000u),
             HITEC_PROG_MSG_NONE);
    hl_ms(8000u);
    hitec_panel_run_end();
    CHECK_EQ(hitec_prog_edit(hitec_panel_model(), HITEC_P_D_SOFT_START, 60),
             HITEC_PROG_EDIT_OK);
    CHECK_EQ(hitec_prog_edit(hitec_panel_model(), HITEC_P_D_LEFT_END, 5000),
             HITEC_PROG_EDIT_CHECK);
    CHECK_EQ(hitec_prog_confirm(hitec_panel_model()), HITEC_PROG_EDIT_OK);
    CHECK_EQ(hitec_prog_changes(model()), 2u);
    const hitec_image_t was = *hitec_prog_draft(model());
    snprintf(t, sizeof(t), TR(SOR_LIST), 1u);
    for (int k = 0; k < 3; ++k) {
        restore_open();
        if (k == 2) {
            page_press(hitec_panel_choice_rect(entry(t)), 0u);
            page_press(hitec_panel_choice_rect(0), 0u);
        } else {
            page_press(hitec_panel_choice_rect(entry(TR(KP_FROM_RUN))), 0u);
        }
        CHECK_EQ(hitec_panel_editor(), 3);
        CHECK(memcmp(&was, hitec_prog_draft(model()), sizeof(was)) != 0);
        if (k == 1) {
            hitec_panel_back();
        } else {
            page_press(hitec_panel_cancel_rect(), 0u);
        }
        CHECK_EQ(hitec_panel_editor(), 0);
        CHECK(memcmp(&was, hitec_prog_draft(model()), sizeof(was)) == 0);
    }
    /* A value confirmed stays confirmed: nothing is asked again. */
    CHECK_EQ(hitec_prog_edit(hitec_panel_model(), HITEC_P_D_LEFT_END, 5200),
             HITEC_PROG_EDIT_OK);
    CHECK_EQ(hitec_prog_edit(hitec_panel_model(), HITEC_P_D_LEFT_END, 5000),
             HITEC_PROG_EDIT_OK);
    /* A record whose end the servo does not take. */
    static const uint16_t k_bad[2] = { 3351u, UINT16_MAX };
    static const uint16_t k_good[2] = { 3351u, 13003u };
    hitec_prog_t *p = hitec_panel_model();
    uint16_t rules = 0u;
    const hitec_image_t mine = *hitec_prog_draft(p);
    CHECK(!hitec_prog_draft_ends(p, k_bad, &rules));
    CHECK(memcmp(&mine, hitec_prog_draft(p), sizeof(mine)) == 0);
    restore_open();
    page_press(hitec_panel_choice_rect(entry(TR(KP_FROM_RUN))), 0u);
    page_press(hitec_panel_apply_rect(), 2300u);
    hl_ms(12000u);
    CHECK_EQ(hitec_prog_changes(model()), 0u);
    hitec_prog_draft_back(p);       /* written: nothing to go back to */
    CHECK_EQ(hitec_prog_changes(p), 0u);
    CHECK_EQ(hitec_prog_edit(p, HITEC_P_D_SOFT_START, 80),
             HITEC_PROG_EDIT_OK);
    CHECK(hitec_prog_draft_ends(p, k_good, &rules));
    (void)hitec_prog_read(p);
    hl_ms(8000u);
    hitec_prog_draft_back(p);       /* nor after a read */
    CHECK_EQ(hitec_prog_changes(p), 0u);
    CHECK_EQ(g_drv.dreg[0xB2], 3351u);
    CHECK_EQ(servo_orig_keep_count(false), 0u);
    (void)hitec_prog_leave(hitec_panel_model());
    hl_ms(8000u);
    hitec_panel_close();
    (void)servo_active_clear(false);
}

/* NEUTRAL changed since the failed run: the ends count from another point,
 * so a run takes no value of the record and names none. */
TEST_CASE(another_neutral_takes_nothing_from_the_record)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    memset(mem, 0, sizeof(mem));
    servo_orig_keep_start(mem, NULL, 0u);
    CHECK(servo_active_set("HIT_D-00001", SERVO_ACTIVE_SCAN, false));
    stopped_at_a_save();
    for (int k = 0; k < 2; ++k) {
        servo_limrun_servo_t sv;
        memset(&sv, 0, sizeof(sv));
        if (k == 1) {               /* the ends' travels stay */
            g_drv.dreg[0xC2] += 10u;
            g_drv.dreg[0xB2] += 10u;
            g_drv.dreg[0xB0] += 10u;
        }
        hitec_panel_open();
        CHECK_EQ(hitec_panel_run_connect((uint8_t)HITEC_D, true, 5000u,
                                         1000u), HITEC_PROG_MSG_NONE);
        hl_ms(8000u);
        servo_orig_keep_begin();
        CHECK(servo_orig_keep_first(SERVO_LIMRUN_FAM_HITEC_D, &sv));
        CHECK_STR_EQ(sv.record, k == 0 ? "HITEC001" : "");
        CHECK_EQ(sv.base[0], k == 0 ? 4841u : 0u);
        CHECK_EQ(sv.wide[0] != 0u, k == 0);
        hitec_panel_run_end();
        (void)hitec_prog_leave(hitec_panel_model());
        hl_ms(8000u);
        hitec_panel_close();
    }
    (void)servo_active_clear(false);
}

/* SET_SERVO_PROG_V at 6.0V and at 4.8V, with and without a PD mini: the
 * run's sessions ask 5000mV.  A PD mini that feeds the servo is at 5.0V
 * after the run and stays there.  The run over, the HITEC page's
 * programmer holds the setting's voltage again. */
TEST_CASE(a_hitec_limit_run_programs_at_5v_whatever_prog_v_holds)
{
    static const float k_v[] = { 6.0f, 4.8f };

    for (int pd = 0; pd < 2; ++pd) {
        for (size_t i = 0; i < 2u; ++i) {
            hl_fresh(pd != 0);
            settings_set(SET_SERVO_PROG_V, k_v[i]);
            hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
            g_step_mv = 0u;
            hl_hold_start();
            CHECK(servo_screen_limit_running());
            hl_run_out();
            CHECK(!servo_screen_limit_running());
            CHECK(strstr(hlp.report, "Result:         PASS\n") != NULL);
            CHECK_EQ(g_step_mv, (uint16_t)SERVO_LIMRUN_SUPPLY_MV);
            if (pd != 0) {
                CHECK(fabsf(supply_screen_set_v() - 5.0f) < 0.005f);
                hl_ms(2000u);
                CHECK(fabsf(supply_screen_set_v() - 5.0f) < 0.005f);
            }
            CHECK_EQ(hitec_prog_mv(model()),
                     (uint16_t)lroundf(k_v[i] * 1000.0f));
        }
    }
    settings_set(SET_SERVO_PROG_V, settings_def(SET_SERVO_PROG_V)->def);
}

int main(void)
{
    RUN(the_limit_run_list_picks_its_own_family_and_hides_servo_pulses);
    RUN(a_hitec_start_is_refused_before_a_drive_where_it_cannot_run);
    RUN(pulse_min_850us_and_max_2150us_are_the_d_series_exact_limits);
    RUN(a_d_series_limit_run_programs_0xb2_and_0xb0_through_the_seam);
    RUN(a_classic_ccw_limit_run_lowers_cell_0x13_for_the_short_pulses);
    RUN(a_stop_during_a_hitec_run_ends_it_with_every_output_off);
    RUN(a_stop_with_the_first_hitec_write_on_its_way_offers_restore);
    RUN(a_new_hitec_run_counts_on_the_values_of_the_backup);
    RUN(a_second_failed_hitec_run_names_the_first_file);
    RUN(the_hitec_page_restores_a_failed_run);
    RUN(a_hitec_restore_notes_what_it_sends);
    RUN(the_hitec_page_dismisses_a_record);
    RUN(a_hitec_end_near_the_center_is_asked_about);
    RUN(a_restore_cancelled_keeps_the_edits);
    RUN(another_neutral_takes_nothing_from_the_record);
    RUN(a_hitec_limit_run_programs_at_5v_whatever_prog_v_holds);
    return test_summary("servo_limit_hitec");
}
