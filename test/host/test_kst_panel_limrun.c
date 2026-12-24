/*
 * The limit run through the SERVO screen and the overlay of the programmer
 * (shared/ui/kst_panel.c, shared/servo/servo_limrun.c): the LIMITS page, the
 * refusals before a drive, and the sessions, their 5.0V and the backups
 * around a run on the programming port.  The bench is kst_panel_rig.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>

#include "shot_facts_rig.h"
#include "kst_panel_rig.h"
#include "ui_setlist.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "settings_sensors.h"
#include "ui_board.h"
/* kst_prog_say(): the test plants a message the programmer said earlier. */
#include "../../shared/bench/kst_prog_int.h"

/* ------------------------------------------------- the SERVO screen's limit run */

/*
 * The limit run on the rig: the servo on programming port 1 behind
 * servo_sim's current model, the horn where its registers put it for the
 * pulse (kst_sim.h sim_horn_us(): linear from NEUTRAL to PULSE LOWER and
 * PULSE UPPER, LEFT ANGLE and RIGHT ANGLE the full travel at 4us a count;
 * the bench image's 150 counts are 600us, past both stops at 1150 and
 * 1880us); the INA3221's CH1 windows from it every 50ms; and a bench
 * that goes SAFE and ARMED as the screen asks, an ARM dropped while the
 * programmer holds the port, as the panel's control task drops it.  The
 * SERVO screen's PULSE MIN and MAX are STANDARD PWM's, 1000 and 2000us,
 * the bench image's PULSE LOWER and UPPER 900 and 2100us: a run with
 * SERVO PULSES at KEEP is refused after the read, one at 1000-2000 runs.
 */
#define LR_MODE    0            /* LIMIT RUN's list: MODE         */
#define LR_PULSES  2            /* SERVO PULSES (servo_lists.c)   */

/* Whether lr_run_list() switched the bench to SAFE for the list: the
 * next START arms it again. */
static bool lr_rearm;

/* LIMIT RUN, and its list opened: on a SAFE bench only, so an armed one is
 * switched to SAFE first. */
static void lr_run_list(void);

static struct {
    servo_sim_t sv;
    uint16_t cmd;
    bool armed;
    bool ina;                   /* the windows arrive */
    bool pin;                   /* the target is the bench's GP2 */
    uint16_t rail_mv;           /* the windows' rail; 0 is 6000mV */
    uint16_t win_no;
    uint32_t win_end;
    float sum;
    unsigned n;
    unsigned disarms, arms, dropped;
    unsigned opens_txt, opens_csv, ends;
    char report[8192];
    size_t len;
    /* The panel's adoption of the port's set points (supply_link_adopted()),
     * 5.0V 1.0A, each time the port takes the supply, the output on; and
     * whether SERVO ever asked to restore the operator's. */
    bool adopt, adopted, asked;
    /* The PD mini's last reading: a set point moved since is answered
     * with a reading of its own on the next 20ms. */
    bool pd_sent, pd_sent_on;
    bool load;                  /* 0.20A more from 110us of horn on */
    float pd_sent_v;
} lr;

static void lr_drain(void)
{
    const char *text = NULL;

    for (;;) {
        const servo_test_out_t o = servo_screen_test_peek(&text);

        if (o == SERVO_TEST_OUT_NONE) {
            return;
        }
        if (o == SERVO_TEST_OUT_OPEN_TXT) {
            lr.opens_txt++;
        } else if (o == SERVO_TEST_OUT_OPEN) {
            lr.opens_csv++;     /* LIMITnnn.CSV, then its report */
        } else if (o == SERVO_TEST_OUT_END) {
            lr.ends++;
        } else if (o == SERVO_TEST_OUT_TXT) {
            const size_t n = strlen(text);

            if (lr.len + n + 2u < sizeof(lr.report)) {
                memcpy(lr.report + lr.len, text, n);
                lr.len += n;
                lr.report[lr.len++] = '\n';
                lr.report[lr.len] = '\0';
            }
        }
        servo_screen_test_pop();
    }
}

static void lr_pd_reading(bool on);

/* What the panel does with the screen's commands. */
static void lr_commands(void)
{
    servo_cmd_t c;

    while (servo_screen_take(&c)) {
        if (c.kind == SERVO_CMD_POSITION) {
            lr.cmd = c.value_us;
        } else if (c.kind == SERVO_CMD_RELEASE) {
            lr.cmd = 1500u;
        } else if (c.kind == SERVO_CMD_DISARM) {
            lr.disarms++;
            lr.armed = false;
        } else if (c.kind == SERVO_CMD_ARM) {
            if (kst_panel_holds_port()
                || kst_prog_state(M) != KST_PROG_PWM) {
                lr.dropped++;
            } else {
                lr.arms++;
                lr.armed = true;
            }
        }
    }
    g_rig.safe = !lr.armed;
    servo_screen_set_armed(lr.armed);
    if (lr.pd_sent && fabsf(supply_screen_set_v() - lr.pd_sent_v) > 0.001f) {
        lr_pd_reading(lr.pd_sent_on);
    }
}

static void lr_ms(uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        float amps;

        rig_frame();
        const uint16_t horn = sim_horn_cmd(g_rig.on_rail ? g_rig.sim.acting
                                                         : g_rig.sim.reg,
                                           lr.cmd, 4.0f, false);
        amps = servo_sim_step(&lr.sv, horn, g_rig.ms);
        if (lr.load && horn >= 1610u) {
            amps += 0.20f;
        }
        lr.sum += amps;
        lr.n++;
        if ((int32_t)(g_rig.ms - lr.win_end) >= 0) {
            const int ma = (int)(lr.sum / (float)lr.n * 1000.0f + 0.5f);
            const sense_link_win_t w = {
                .number = ++lr.win_no, .current = true, .voltage = true,
                .mean_ma = (int16_t)ma, .max_ma = (int16_t)ma,
                .min_ma = (int16_t)ma,
                .mean_mv = lr.rail_mv != 0u ? lr.rail_mv : 6000u,
                .min_mv = lr.rail_mv != 0u ? lr.rail_mv : 6000u,
                .taken_ms = g_rig.ms, .stamped = true,
            };

            lr.win_end += 50u;
            lr.sum = 0.0f;
            lr.n = 0u;
            if (lr.ina) {
                servo_screen_window(&w, SERVO_SOURCE_INA3221, 2u);
            }
        }
        if (g_rig.ms % 20u == 0u) {
            servo_screen_clock(g_rig.ms);
            if (lr.pin) {
                servo_screen_set_drive(0u, 2u, true);
            } else {
                servo_screen_set_drive(1u + RIG_PORT, RIG_PIN,
                                       kst_prog_state(M) == KST_PROG_PWM
                                           && !kst_panel_holds_port());
            }
            lr_commands();
            if (lr.adopt) {
                supply_screen_set_output(g_rig.sup_on);
                if (supply_screen_port_held() && !lr.adopted) {
                    supply_screen_adopt(5.0f, 1.0f);
                }
                lr.adopted = supply_screen_port_held();
            }
            scr->tick(0.02f);
            lr.asked = lr.asked || servo_screen_asks_restore();
            servo_screen_service();
            lr_drain();
        }
    }
}

/* One reading of a PD mini that answers, its output on or off. */
static void lr_pd_reading(bool on)
{
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    st.online = true;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.output = on;
    st.set_v = supply_screen_set_v();
    st.set_i = supply_screen_set_i();
    st.v = on ? st.set_v : 0.0f;
    st.samples = 1u;
    st.taken_ms = g_rig.ms;
    st.stamped = true;
    servo_screen_supply(&st);
    lr.pd_sent = true;
    lr.pd_sent_on = on;
    lr.pd_sent_v = st.set_v;
}

/**
 * @brief The SERVO screen on the rig, armed, the INA3221 the rail's meter,
 *        the port in PWM with the servo on it.
 *
 * The servo is powered by a PD mini whose output is on where @p pd, and
 * then behaves as the bench measured a Chaservo: it enters programming mode
 * from a power-up only, and acts on a written value from the next one
 * (kst_sim.h).  Without @p pd the rail is fed from elsewhere.
 *
 * @param reversion REVERSION as the servo holds it
 * @param pd a PD mini answers with its output on behind the servo
 */
static void lr_setup(bool reversion, bool pd)
{
    servo_sim_cfg_t sc;
    kst_image_t img;

    lr_rearm = false;
    fresh_screen();
    memset(&lr, 0, sizeof(lr));
    img = rig_servo();
    (void)kst_field_set(&img, KST_F_REVERSION, reversion ? 1u : 0u);
    memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
    servo_sim_defaults(&sc);                /* stops at 1150 and 1880us */
    servo_sim_init(&lr.sv, &sc);
    lr.sv.position_us = 1500.0f;
    lr.cmd = 1500u;
    lr.ina = true;
    lr.armed = true;
    settings_set(SET_INA_FIT(0), 1.0f);
    servo_screen_source(SERVO_SOURCE_PDMINI, 1u);
    servo_screen_source(SERVO_SOURCE_INA3221, 2u);
    if (pd) {
        g_rig.rail = true;
        g_rig.on_rail = true;
        g_rig.sup_on = true;
        g_rig.sup_mv = (uint16_t)lroundf(supply_screen_set_v() * 1000.0f);
        g_rig.sup_ma = (uint16_t)lroundf(supply_screen_set_i() * 1000.0f);
        g_rig.sim.needs_power_up = true;
    }
    link_up();
    lr.win_end = g_rig.ms + 50u;
    if (pd) {
        lr_pd_reading(true);
    }
    lr_ms(400u);
}

/**
 * @brief The rig with the PD mini on behind the servo.
 * @param reversion REVERSION as the servo holds it
 */
static void lr_fresh(bool reversion)
{
    lr_setup(reversion, true);
}

/**
 * @brief The rig with the servo rail fed from elsewhere: no PD mini
 *        answers.  The servo's PULSE LOWER and UPPER are 1000.0 and
 *        2000.0us, inside the bench's MIN and MAX: a run that may not set
 *        them searches.
 * @param reversion REVERSION as the servo holds it
 */
static void lr_fresh_ext(bool reversion)
{
    kst_image_t img;
    uint16_t raw = 0;

    lr_setup(reversion, false);
    img = rig_servo();
    CHECK(kst_field_raw_from_display(KST_F_PULSE_LOWER, 10000, &raw));
    (void)kst_field_set(&img, KST_F_PULSE_LOWER, raw);
    CHECK(kst_field_raw_from_display(KST_F_PULSE_UPPER, 20000, &raw));
    (void)kst_field_set(&img, KST_F_PULSE_UPPER, raw);
    memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
}

/* LIMIT RUN, and its footer's ARM + START held for 2.3s. */
static void lr_run_list(void)
{
    /* A save asked for first: the home tag then closes the list without
     * the leave question. */
    settings_request_save();
    go(SERVO_FN_LIMRUN);
    screen_tap(SV_FOOT_SET_X, SV_FOOT_Y);
    if (!servo_screen_list()->open) {
        lr.armed = false;
        servo_screen_set_armed(false);
        lr_rearm = true;
        screen_tap(SV_FOOT_SET_X, SV_FOOT_Y);
    }
}

/* One step of row @p i of LIMIT RUN's list, on its ">" key; MODE takes a
 * tap on its value. */
static void lr_step(int i)
{
    ui_setlist_t *sl = (ui_setlist_t *)servo_screen_list();
    ui_setlist_scroll_to(sl, i);
    const gfx_rect_t r = ui_setlist_row_part(
        sl, i, (i == LR_MODE) ? UI_SL_PART_VALUE : UI_SL_PART_PLUS);
    screen_tap(r.x + r.w / 2, r.y + r.h / 2);
}

static void lr_hold_start(void)
{
    if (lr_rearm) {
        lr_rearm = false;
        lr.armed = true;
        servo_screen_set_armed(true);
    }
    go(SERVO_FN_LIMRUN);
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_DOWN, 1);
    lr_ms(2300u);
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_UP, 1);
    lr_ms(20u);
}

/* LIMIT RUN's list: MODE to SEARCH+PROG, SERVO PULSES to 1000-2000 where
 * @p pulses; the home tag back to LIMIT RUN, and ARM + START held for
 * 2.3s. */
static void lr_start_with(bool pulses)
{
    lr_run_list();
    lr_step(LR_MODE);
    if (pulses) {
        lr_step(LR_PULSES);
    }
    CHECK(scr->back());
    lr_hold_start();
}

static void lr_start(void)
{
    lr_start_with(true);
}

/**
 * @brief Whether a state line of LIMIT RUN's card reads @p text whole
 *        (servo_screen_limit_line()).
 * @param text the line
 * @return true when one does
 */
static bool lr_card_line(const char *text)
{
    for (int i = 0; i < 8; ++i) {
        char b[96];
        if (strcmp(servo_screen_limit_line(i, b, sizeof(b)), text) == 0) {
            return true;
        }
    }
    return false;
}

static void lr_run_out(void)
{
    for (int i = 0; i < 1200 && servo_screen_limit_running(); ++i) {
        lr_ms(500u);
    }
    lr_ms(2000u);
}

/* SEARCH+PROG with SERVO PULSES at 1000-2000, REVERSION off and on: PULSE
 * LOWER and PULSE UPPER at 1000.0 and 2000.0us, both ends found bound,
 * LEFT ANGLE and RIGHT ANGLE lowered so neither binds, the servo's full
 * travel inside both stops, the bench back to ARMED after every session
 * and SAFE after the run, one backup file, PASS in the report with the
 * writes made, and RESTORE putting the servo back as the run found it,
 * 900.0 and 2100.0us. */
TEST_CASE(a_limit_run_programs_the_servo_on_the_programming_port)
{
    for (int rev = 0; rev < 2; ++rev) {
        int32_t d = 0;

        lr_fresh(rev != 0);
        lr_start();
        CHECK(servo_screen_limit_running());
        CHECK(!shot_facts_now().no_test);
        lr_run_out();
        CHECK(!servo_screen_limit_running());
        CHECK(strstr(lr.report, "RCBENCH SERVO LIMIT REPORT\n") == lr.report);
        CHECK(strstr(lr.report, "PASS") != NULL);
        CHECK(strstr(lr.report, "Writes:") != NULL);
        CHECK_EQ(lr.opens_csv, 1u);
        CHECK_EQ(lr.opens_txt, 0u);
        CHECK_EQ(lr.ends, 1u);
        CHECK(strstr(lr.report, "Pulse write:    PULSE LOWER 900.0 -> 1000.0"
                                "us, PULSE UPPER 2100.0 -> 2000.0us") != NULL);
        CHECK(servo(KST_F_LEFT_ANGLE) < 150u);
        CHECK(servo(KST_F_RIGHT_ANGLE) < 150u);
        CHECK(kst_field_display(KST_F_PULSE_LOWER, servo(KST_F_PULSE_LOWER),
                                &d));
        CHECK_EQ(d, 10000);
        CHECK(kst_field_display(KST_F_PULSE_UPPER, servo(KST_F_PULSE_UPPER),
                                &d));
        CHECK_EQ(d, 20000);
        /* The full travel, at the pulse limits, inside both stops by the
         * model's resolution: a push of 3.0us past a stop draws less
         * than the +0.15A a bind needs, and the command rounds to 0.5us
         * (test_servo_limrun.c, every_stop_position_passes). */
        CHECK(sim_horn_us(g_rig.sim.reg, 1000u, 4.0f, false) > 1150.0f - 3.5f);
        CHECK(sim_horn_us(g_rig.sim.reg, 2000u, 4.0f, false) < 1880.0f + 3.5f);
        /* Every other register as it was. */
        {
            static const kst_field_id_t k_run[] = {
                KST_F_LEFT_ANGLE, KST_F_RIGHT_ANGLE, KST_F_PULSE_LOWER,
                KST_F_PULSE_UPPER,
            };
            kst_image_t was = sim_bench_image(), now = rig_servo();

            (void)kst_field_set(&was, KST_F_REVERSION, rev ? 1u : 0u);
            for (size_t k = 0; k < 4u; ++k) {
                (void)kst_field_set(&was, k_run[k], servo(k_run[k]));
            }
            CHECK(memcmp(was.r, now.r, sizeof(was.r)) == 0);
        }
        CHECK(lr.disarms >= 1u);
        CHECK_EQ(lr.dropped, 0u);
        CHECK(!lr.armed);               /* the run's end: SAFE */
        CHECK_EQ(g_rig.fc.saves, 1u);
        CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
        /* Each session entered from a power-up, the read's and the
         * write's, and the LEAVE after the write made a third: the servo
         * acts on what was written, which the check searched. */
        CHECK(g_rig.sim.power_ups >= 3u);
        CHECK(memcmp(g_rig.sim.acting, g_rig.sim.reg,
                     sizeof(g_rig.sim.reg)) == 0);
        CHECK(g_rig.sup_on);
        /* SAFE, PROGRAM, CONNECT: RESTORE offers the servo as the run found
         * it, and puts it back. */
        lr.armed = false;
        lr_ms(40u);
        program_open();
        CHECK(kst_panel_is_open());
        press_port();
        settle();
        CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
        CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
        tap(val(PG_SERVO, 3, 0));
        tap(kst_panel_choice_rect(choice(TR(KP_FROM_RUN))));
        CHECK_EQ(kst_panel_editor(), 3);
        for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
            hold(2.1f);
        }
        settle();
        CHECK_EQ(msg(), KST_PROG_MSG_RESTORED);
        {
            kst_image_t was = sim_bench_image(), now = rig_servo();

            (void)kst_field_set(&was, KST_F_REVERSION, rev ? 1u : 0u);
            CHECK(memcmp(was.r, now.r, sizeof(was.r)) == 0);
        }
        CHECK(kst_field_display(KST_F_PULSE_LOWER, servo(KST_F_PULSE_LOWER),
                                &d));
        CHECK_EQ(d, 9000);
        CHECK(kst_field_display(KST_F_PULSE_UPPER, servo(KST_F_PULSE_UPPER),
                                &d));
        CHECK_EQ(d, 21000);
    }
}

/* The read session's LEAVE inside a run leaves the output on at the
 * port's 5.0V 1.0A, the operator's 6.0V standing before the START set
 * the run's 5.0V: SERVO asks nothing, during the run or after it.  A
 * LEAVE after the run, from PROGRAM, asks. */
TEST_CASE(a_limit_runs_read_session_asks_no_restore)
{
    lr_fresh(false);
    supply_screen_put(6.0f, 1.5f);
    g_rig.sup_mv = 6000u;
    lr.adopt = true;
    lr_start();
    CHECK(servo_screen_limit_running());
    lr_run_out();
    CHECK(!servo_screen_limit_running());
    CHECK(strstr(lr.report, "PASS") != NULL);
    CHECK(g_rig.sup_on);
    CHECK(!lr.asked);
    lr_ms(1000u);
    CHECK(!lr.asked);
    /* SAFE, PROGRAM, CONNECT and LEAVE: the session's LEAVE asks. */
    lr.armed = false;
    lr_ms(40u);
    program_open();
    press_port();
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    CHECK(kst_panel_holds_port());
    lr_ms(40u);
    press_port();
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    for (int i = 0; i < 100 && !lr.asked; ++i) {
        lr_ms(100u);
    }
    CHECK(lr.asked);
}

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

/* A load that sets in at 110us of horn on the high side once both sides hold
 * their first value: the run ends under 25% with both sides changed.  Card
 * and report say what the servo holds against before and RESTORE before a
 * new run, first, and nothing of nothing written.  START again without
 * RESTORE is not blocked: its 25% count on the 150 before the first run, so
 * it writes nothing; and once more the same.  RESTORE and the load gone, a
 * run passes. */
TEST_CASE(a_new_run_without_restore_cannot_creep_down)
{
    lr_fresh(false);
    lr.sv.cfg.stop_hi_us = 1800u;
    lr_start();
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 400000 && servo_screen_limit_running(); ++i) {
        lr_ms(1u);
        lr.load = servo(KST_F_RIGHT_ANGLE) < 150u;
    }
    lr_ms(2000u);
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
            lr_run_out();
            CHECK_EQ(servo(KST_F_LEFT_ANGLE), left);
            CHECK_EQ(servo(KST_F_RIGHT_ANGLE), right);
            CHECK(strstr(lr.report, "writes sent 0,") != NULL);
        }
        go(SERVO_FN_LIMRUN);
        CHECK(strstr(lr.report, "FAIL - an end too near the center\n")
              != NULL);
        CHECK(strstr(lr.report, "ot written") == NULL);
        snprintf(want, sizeof(want), "the center\nServo holds:    LEFT ANGLE "
                 "150>%u, RIGHT ANGLE 150>%u\n", left, right);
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
            CHECK(!lr_card_line(TR(SV_LIM_NEAR_SET)));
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
    CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    tap(val(PG_SERVO, 3, 0));
    tap(kst_panel_choice_rect(choice(TR(KP_FROM_RUN))));
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    settle();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 150u);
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

/* SERVO PULSES at KEEP: the bench's PULSE MIN and MAX, 1000 and 2000us,
 * do not hold the servo's 900 and 2100us.  The run reads the servo,
 * gives the port back and ends as FAIL with the bench SAFE: nothing
 * driven, nothing written, both ranges in the report. */
TEST_CASE(a_limit_run_refuses_a_servo_whose_pulses_lie_outside_min_and_max)
{
    lr_fresh(false);
    lr_start_with(false);
    CHECK(servo_screen_limit_running());
    lr_run_out();
    CHECK(!servo_screen_limit_running());
    CHECK(strstr(lr.report, "Result:         FAIL - servo pulses outside "
                            "MIN/MAX\n") != NULL);
    CHECK(strstr(lr.report, "Searched:") == NULL);
    /* The run's LEAVE gives the port back: the box stays on the left
     * card, the programmer does not open over it. */
    CHECK(!kst_panel_holds_port());
    CHECK(!kst_panel_is_open());
    CHECK(strstr(lr.report, "Range:          servo pulses 900.0-2100.0us "
                            "outside PULSE MIN/MAX 1000-2000us") != NULL);
    CHECK_EQ(lr.disarms, 1u);
    CHECK_EQ(lr.arms, 0u);
    CHECK(!lr.armed);
    CHECK_EQ(g_rig.fc.saves, 0u);
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    {
        kst_image_t was = sim_bench_image(), now = rig_servo();

        CHECK(memcmp(was.r, now.r, sizeof(was.r)) == 0);
    }
    CHECK_EQ(lr.cmd, 1500u);
}

/* SEARCH ONLY on a servo that nothing answers on the programming port, a
 * Hitec servo for one: the first CONNECT finds no servo, and the run ends
 * as FAIL with the reason of a read that is no KST or Chaservo servo, in
 * both languages, and not with the session's failure.  Nothing is driven
 * or written.  With a PD mini feeding the port the run's LEAVE keeps its
 * output on: no supply is asked off. */
TEST_CASE(a_limit_run_on_a_servo_that_does_not_answer_names_the_missing_kst_servo)
{
    for (int pd = 0; pd < 2; ++pd) {
        for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
            lr_setup(false, pd != 0);
            ui_text_set_language((ui_lang_t)lang);
            /* No servo on the port: none powers up with the output. */
            g_rig.on_rail = false;
            g_rig.sim.powered = false;
            lr_hold_start();
            CHECK(servo_screen_limit_running());
            lr_run_out();
            CHECK(!servo_screen_limit_running());
            CHECK(strstr(lr.report, servo_str_in(ui_servo_table(),
                                                 SERVO_STR_L_WHY_NOT_KST))
                  != NULL);
            CHECK(strstr(lr.report, servo_str_in(ui_servo_table(),
                                                 SERVO_STR_L_WHY_PROG))
                  == NULL);
            CHECK(strstr(lr.report, "Searched:") == NULL);
            CHECK(!kst_panel_holds_port());
            CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
            CHECK_EQ(g_rig.fc.saves, 0u);
            CHECK_EQ(lr.cmd, 1500u);
            if (pd != 0) {
                CHECK(g_rig.sup_on);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* A NO_SERVO the programmer's screen left stands when the port is back in
 * PWM (a supply gone off, STOP).  A CONNECT of a run that fails with no
 * message of its own is no missing servo: the old message is not this
 * CONNECT's, while a NO_SERVO said during it is. */
TEST_CASE(a_no_servo_message_from_before_is_not_the_connects)
{
    const unsigned no_servo = KST_PROG_MSG_SES + KST_SES_ERR_NO_SERVO;

    fresh();
    link_up();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    (void)kst_prog_say(M, no_servo, 0u);
    CHECK_EQ(msg(), no_servo);

    kst_panel_run_begin();
    CHECK_EQ(kst_panel_run_connect(false, 0u, 0u), KST_PROG_MSG_NONE);
    /* The message stands, and it is older than the CONNECT: a step that
     * ends with nothing new said is no missing servo. */
    CHECK_EQ(msg(), no_servo);
    CHECK(!kst_panel_run_no_servo());

    /* The same message said after the CONNECT is its own. */
    (void)kst_prog_say(M, no_servo, 0u);
    CHECK(kst_panel_run_no_servo());
}

/* The same run where the wire's driver refuses the CONNECT's frames: a
 * failure of the first CONNECT that is not a missing servo is the
 * session's, in both languages. */
TEST_CASE(a_limit_run_whose_first_connect_fails_otherwise_names_the_session)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        lr_fresh(false);
        ui_text_set_language((ui_lang_t)lang);
        sim_add_fault(&g_rig.sim, SIM_ANY, -1, 0, 1000, SIM_F_START_FAIL, 0);
        lr_hold_start();
        CHECK(servo_screen_limit_running());
        lr_run_out();
        CHECK(!servo_screen_limit_running());
        CHECK(!kst_panel_run_no_servo());
        CHECK(strstr(lr.report, servo_str_in(ui_servo_table(),
                                             SERVO_STR_L_WHY_PROG)) != NULL);
        CHECK(strstr(lr.report, servo_str_in(ui_servo_table(),
                                             SERVO_STR_L_WHY_NOT_KST))
              == NULL);
        CHECK(!kst_panel_holds_port());
        CHECK_EQ(g_rig.fc.saves, 0u);
    }
    ui_text_set_language(UI_LANG_EN);
}

/* A run that ends inside a session gives the port back with a LEAVE and
 * ends the programmer's run once that LEAVE is over: through the LEAVE the
 * programmer's run still holds it (its poll says BUSY), after it the run
 * is over (NONE), and the programmer does not open over the box.  A LEAVE
 * that fails leaves the port in programming mode and opens the
 * programmer. */
TEST_CASE(a_run_ended_in_a_session_ends_the_programmers_run_after_its_leave)
{
    bool leaving_seen = false;

    lr_fresh(false);
    lr_start_with(false);
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 200000 && servo_screen_limit_running(); ++i) {
        lr_ms(1u);
    }
    CHECK(!servo_screen_limit_running());
    for (int i = 0; i < 20000 && kst_prog_state(M) != KST_PROG_PWM; ++i) {
        if (kst_prog_state(M) == KST_PROG_LEAVING) {
            leaving_seen = true;
            CHECK_EQ(kst_panel_run_poll(), KST_PANEL_RUN_BUSY);
            CHECK(!kst_panel_is_open());
        }
        lr_ms(1u);
    }
    CHECK(leaving_seen);
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    lr_ms(40u);
    CHECK_EQ(kst_panel_run_poll(), KST_PANEL_RUN_NONE);
    CHECK(!kst_panel_is_open());
    CHECK(strstr(lr.report, "Result:         FAIL - servo pulses outside "
                            "MIN/MAX\n") != NULL);

    /* A LEAVE the control task never takes: the port stays in programming
     * mode, the programmer's run ends, and the programmer opens on KST's
     * screen, where the router takes the bench (test_servo_hub.c). */
    lr_fresh(false);
    lr_start_with(false);
    for (int i = 0; i < 200000 && servo_screen_limit_running(); ++i) {
        lr_ms(1u);
    }
    CHECK(!servo_screen_limit_running());
    g_rig.deaf = true;
    for (int i = 0; i < 400 && kst_prog_state(M) == KST_PROG_LEAVING; ++i) {
        CHECK(!kst_panel_is_open());
        lr_ms(500u);
    }
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    lr_ms(40u);
    CHECK_EQ(kst_panel_run_poll(), KST_PANEL_RUN_NONE);
    go(SERVO_FN_KST);
    lr_ms(40u);
    CHECK(kst_panel_is_open());
    g_rig.deaf = false;
}

/* With no PD mini to set, the servo rail as the INA3221 reads it holds
 * the programmer's 4.8V: 4799mV refuses every run on the programming
 * port before anything is driven, 4800mV starts one. */
TEST_CASE(a_run_on_the_programming_port_needs_4_8_v_on_the_rail)
{
    lr_fresh_ext(false);
    lr.rail_mv = KST_PORT_SUPPLY_MIN_MV - 1u;
    lr_ms(200u);
    lr_start();
    CHECK(!servo_screen_limit_running());
    CHECK_EQ(lr.disarms, 0u);
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    CHECK_EQ(lr.cmd, 1500u);

    lr_fresh_ext(false);
    lr.rail_mv = KST_PORT_SUPPLY_MIN_MV;
    lr_ms(200u);
    lr_start();
    CHECK(servo_screen_limit_running());
    lr_run_out();
    /* No PD mini: the run searches only. */
    CHECK(strstr(lr.report, "Result:         FOUND") != NULL);
}

/* A PD mini that answers with its output off, the rail fed from
 * elsewhere: the read session's ENTER would switch it on beside that
 * supply, so no run on the programming port starts, and the page says why.
 * With its output on, the run starts. */
TEST_CASE(a_run_on_the_programming_port_needs_the_pd_mini_on)
{
    for (int on = 0; on < 2; ++on) {
        lr_fresh(false);
        CHECK(!supply_screen_model());
        supply_state_t st;
        memset(&st, 0, sizeof(st));
        st.online = true;
        st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
        st.output = on != 0;
        st.set_v = supply_screen_set_v();
        st.set_i = supply_screen_set_i();
        st.v = st.set_v;
        st.samples = 1u;
        st.taken_ms = g_rig.ms;
        st.stamped = true;
        servo_screen_supply(&st);
        lr_ms(200u);
        lr_start();
        CHECK_EQ(servo_screen_limit_running(), on != 0);
        if (on == 0) {
            CHECK_EQ(lr.disarms, 0u);
            CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
            CHECK_EQ(lr.cmd, 1500u);
        } else {
            servo_screen_set_link(false);
            lr_ms(200u);
            CHECK(!servo_screen_limit_running());
            servo_screen_set_link(true);
        }
    }
}

/* A PD mini that is not the supply the run started with, or whose output
 * went off, heard inside the read session: no supply is asked after the
 * read session, and the run ends as a reading outside a session ends it.
 * A PD mini heard first after the start, its output on or off, as a
 * changed supply: that run started without one and searches only, so no
 * CONNECT follows the read.  The run's own PD mini, its output gone off
 * and no reading after it: the next CONNECT is not sent, as it would
 * switch that PD mini on beside the rail's feed, and the run ends as
 * `supply output went off`. */
TEST_CASE(a_pd_mini_heard_first_in_a_session_gets_no_connect)
{
    for (int k = 0; k < 3; ++k) {
        const bool started_with_pd = k == 2;
        const bool on_in_session   = k == 1;

        lr_fresh_ext(false);
        if (started_with_pd) {
            g_rig.rail = true;
            lr_pd_reading(true);
            lr_ms(200u);
        }
        lr_start();
        CHECK(servo_screen_limit_running());
        for (int i = 0; i < 200000 && servo_screen_limit_running()
                        && kst_prog_state(M) != KST_PROG_PROGRAMMING; ++i) {
            lr_ms(1u);
        }
        CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
        lr_pd_reading(on_in_session);
        for (int i = 0; i < 200000 && servo_screen_limit_running()
                        && kst_prog_state(M) != KST_PROG_PWM; ++i) {
            lr_ms(1u);
        }
        const unsigned sets = g_rig.sup_sets;
        CHECK(servo_screen_limit_running());
        if (!started_with_pd) {
            /* The PD mini goes on answering after the session. */
            lr_ms(100u);
            lr_pd_reading(on_in_session);
        }
        lr_run_out();
        CHECK(!servo_screen_limit_running());
        CHECK_EQ(g_rig.sup_sets, sets);
        if (started_with_pd) {
            CHECK(strstr(lr.report, "Result:         ABORTED - supply "
                                    "output went off\n") != NULL);
        } else {
            CHECK(!g_rig.sup_on);
            CHECK(strstr(lr.report, "Result:         ABORTED - supply or "
                                    "rail voltage changed\n") != NULL);
        }
        g_rig.rail = false;
    }
}

/* No PD mini behind the servo: the run cannot switch it off and on, and a
 * written value would act only after that.  SEARCH+PROG and SERVO PULSES
 * are not offered and say why; the run reads and searches, writes nothing
 * and saves no backup.  The card names the port it drove in the language
 * of the moment. */
TEST_CASE(without_a_pd_mini_a_limit_run_writes_nothing)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        const kst_image_t was = (lr_fresh_ext(false), rig_servo());

        ui_text_set_language((ui_lang_t)lang);
        lr_run_list();
        lr_step(LR_MODE);
        lr_step(LR_PULSES);
        CHECK(scr->back());
        lr_hold_start();
        CHECK(servo_screen_limit_running());
        lr_run_out();
        CHECK(!servo_screen_limit_running());
        CHECK(strstr(lr.report, lang == UI_LANG_EN
                                    ? "search only, nothing written"
                                    : "nur Suche, nichts ins Servo") != NULL);
        CHECK(strstr(lr.report, lang == UI_LANG_EN
                                    ? "Result:         FOUND"
                                    : "Ergebnis:        GEFUNDEN") != NULL);
        CHECK_EQ(g_rig.sim.n_writes, 0u);
        CHECK_EQ(g_rig.fc.saves, 0u);
        CHECK(memcmp(was.r, g_rig.sim.reg, sizeof(was.r)) == 0);
        CHECK_STR_EQ(TR(SV_LIM_PROG_NO_PD),
                     ui_tr_in((ui_lang_t)lang, TX_SV_LIM_PROG_NO_PD));
        /* Under the verdict the port the run drove, in the language the
         * card is read in: a change of language after the run rewords it,
         * PROG PORT 1 GPIO 13 or PROG-PORT 1 GPIO 13. */
        for (int now = 0; now < (int)UI_LANG_COUNT; ++now) {
            ui_text_set_language((ui_lang_t)now);
            char want[48];
            snprintf(want, sizeof(want),
                     ui_tr_in((ui_lang_t)now, TX_SV_TARGET_PN_PIN),
                     (unsigned)(1u + RIG_PORT), (unsigned)RIG_PIN);
            CHECK(lr_card_line(want));
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The rbmod carrier's port, fed from the PROG 5V box: the box stands for
 * the PD mini.  A PD mini on the servo rails with its output off refuses
 * nothing there, switched on and off during the run ends nothing, and
 * SEARCH+PROG writes through the box's power cycles.  An abort asks the
 * PROG 5V off and leaves the PD mini alone.
 * With the box off the run does not start. */
TEST_CASE(on_the_carrier_the_prog_5v_stands_for_the_pd_mini)
{
    for (int box_on = 0; box_on < 2; ++box_on) {
        lr_fresh(false);
        g_rig.fixed = true;
        ui_board_set(OUTBIND_BOARD_RBMOD);
        prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
        prog5v_box_publish(box_on ? 3u : 2u, 21u, PROG5V_HELD_NONE);
        lr_pd_reading(false);                /* the rails' PD mini, off */
        lr_ms(200u);
        lr_start();
        CHECK_EQ(servo_screen_limit_running(), box_on != 0);
        if (box_on) {
            /* The rails' PD mini switched on and off through the run is
             * no change of the port's supply. */
            for (int i = 0; i < 600 && servo_screen_limit_running(); ++i) {
                lr_ms(200u);
                lr_pd_reading((i & 1) == 0);
            }
            lr_run_out();
            CHECK(strstr(lr.report, "search only") == NULL);
            CHECK(strstr(lr.report, "ABORTED") == NULL);
            CHECK(g_rig.sim.n_writes > 0u);
        } else {
            CHECK_EQ(lr.disarms, 0u);
        }
        g_rig.fixed = false;
        prog5v_box_reset();
        prog_choice_reset();
        ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    }
    /* An abort asks the PROG 5V off, and not the rails' PD mini. */
    lr_fresh(false);
    g_rig.fixed = true;
    ui_board_set(OUTBIND_BOARD_RBMOD);
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    prog5v_box_publish(3u, 21u, PROG5V_HELD_NONE);
    lr_pd_reading(true);
    lr_ms(200u);
    lr_start();
    CHECK(servo_screen_limit_running());
    (void)prog5v_box_poll_cmd(NULL);
    servo_screen_set_link(false);
    lr_ms(200u);
    CHECK(!servo_screen_limit_running());
    prog5v_cmd_t p5;
    CHECK(prog5v_box_poll_cmd(&p5));
    CHECK(p5.off && !p5.on);
    CHECK_EQ(p5.by, PROG5V_BY_SERVO);
    CHECK(!supply_screen_off_pending());
    servo_screen_set_link(true);
    g_rig.fixed = false;
    prog5v_box_reset();
    prog_choice_reset();
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
}

/* The bench's own PWM output as the target: SERVO PULSES is not on the
 * page and a tap where it stands on the programming port changes nothing;
 * the run searches out to PULSE MIN and PULSE MAX with no session. */
TEST_CASE(servo_pulses_is_not_offered_for_a_pwm_pin)
{
    lr_fresh(false);
    lr.pin = true;
    servo_screen_set_pins((uint64_t)1u << 2, true);
    settings_set(SET_SERVO_TARGET, 0.0f);
    lr_ms(40u);
    lr_run_list();
    lr_step(LR_PULSES);      /* SERVO PULSES, locked for a pin */
    CHECK(scr->back());
    lr_hold_start();
    CHECK(servo_screen_limit_running());
    lr_run_out();
    CHECK(strstr(lr.report, "search only, nothing") != NULL);
    CHECK(strstr(lr.report, "Pulse write") == NULL);
    CHECK(strstr(lr.report, "Searched:       from 1500us out to 1000us "
                            "and 2000us") != NULL);
    CHECK_EQ(lr.disarms, 1u);           /* the run's end alone */
    {
        kst_image_t was = sim_bench_image(), now = rig_servo();

        CHECK(memcmp(was.r, now.r, sizeof(was.r)) == 0);
    }
}

/* SEARCH+PROG ended in a session: STOP, the link cut under a write, a
 * write the servo refuses.  ABORTED or FAIL, the servo let go, and once a
 * value was written the report names RESTORE and the programmer offers the
 * servo as the run found it. */
TEST_CASE(a_limit_run_ended_in_a_session_offers_restore)
{
    for (int how = 0; how < 3; ++how) {
        bool wrote = false, back = false, again = false;

        lr_fresh(false);
        lr_start();
        CHECK(servo_screen_limit_running());
        /* Until the second session holds the port, after a write. */
        for (int i = 0; i < 400000 && servo_screen_limit_running(); ++i) {
            kst_prog_state_t st;

            lr_ms(1u);
            st = kst_prog_state(M);
            wrote = wrote || servo(KST_F_LEFT_ANGLE) != 150u
                    || servo(KST_F_RIGHT_ANGLE) != 150u;
            back = back || (wrote && st == KST_PROG_PWM);
            if (back && st == KST_PROG_PROGRAMMING) {
                again = true;
                break;
            }
        }
        CHECK(again);
        if (how != 1) {
            rig_stop(true);
            servo_screen_cancel_arm();
        } else {
            g_rig.cut = true;
            /* What a session's write sends goes nowhere. */
        }
        for (int i = 0; i < 400 && servo_screen_limit_running(); ++i) {
            lr_ms(500u);
        }
        CHECK(!servo_screen_limit_running());
        lr_ms(1000u);
        CHECK(strstr(lr.report, "ABORTED") != NULL
              || strstr(lr.report, "FAIL") != NULL);
        CHECK(strstr(lr.report, "RESTORE") != NULL);
        if (how == 2) {
            lr_ms(KST_PROG_LET_GO_MS + 5000u);     /* a STOP held for longer */
        }
        rig_stop(false);
        g_rig.cut = false;
        CHECK(rig_settle());
        if (how != 1) {
            /* The port is back; CONNECT on KST, and RESTORE is offered. */
            lr_ms(3000u);
            CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
            lr.armed = false;
            lr_ms(40u);
            program_open();
            press_port();
            settle();
            CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
            CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
        }
    }
}

/* A run after a run: its report names the file its own first write saved,
 * also when that write is sent and lost on the line, never the earlier
 * run's file. */
TEST_CASE(a_later_run_names_its_own_backup_when_its_first_write_is_lost)
{
    char first[sizeof(g_rig.fc.file[0].name)];

    lr_fresh(false);
    lr_start();
    CHECK(servo_screen_limit_running());
    lr_run_out();
    CHECK(strstr(lr.report, "PASS") != NULL);
    CHECK_EQ(g_rig.fc.saves, 1u);
    snprintf(first, sizeof(first), "%s", g_rig.fc.file[0].name);
    CHECK(first[0] != '\0' && strstr(lr.report, first) != NULL);

    /* The servo set back by hand: the second run binds and writes again,
     * its first write lost on the line once sent. */
    {
        kst_image_t img = rig_servo();

        (void)kst_field_set(&img, KST_F_LEFT_ANGLE, 150u);
        (void)kst_field_set(&img, KST_F_RIGHT_ANGLE, 150u);
        memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
    }
    memset(lr.report, 0, sizeof(lr.report));
    lr.len = 0u;
    lr_ms(1000u);
    /* SEARCH+PROG stays chosen from the first run. */
    lr_hold_start();
    CHECK(servo_screen_limit_running());
    bool cut = false;
    for (int i = 0; i < 400000 && servo_screen_limit_running(); ++i) {
        lr_ms(1u);
        /* The file saved before the write goes out: the line cut. */
        if (g_rig.fc.saves == 2u) {
            g_rig.cut = true;
            cut = true;
            break;
        }
    }
    CHECK(cut);
    for (int i = 0; i < 400 && servo_screen_limit_running(); ++i) {
        lr_ms(500u);
    }
    CHECK(!servo_screen_limit_running());
    lr_ms(1000u);
    CHECK_EQ(g_rig.fc.saves, 2u);
    CHECK(strstr(lr.report, "RESTORE") != NULL);
    CHECK(strstr(lr.report, "Backup:") != NULL);
    CHECK(strstr(lr.report, g_rig.fc.file[1].name) != NULL);
    CHECK(strstr(lr.report, first) == NULL);
    g_rig.cut = false;
    rig_stop(false);
    CHECK(rig_settle());
}

/* After a limit run that passed, an ordinary session is the operator's: its
 * first write saves the servo as that session found it, as every session's
 * first write does, also to a field the run never wrote.  RESTORE still
 * offers the servo as the run found it until then. */
TEST_CASE(a_session_after_a_limit_run_saves_its_own_backup)
{
    uint16_t left, right;

    lr_fresh(false);
    lr_start();
    CHECK(servo_screen_limit_running());
    lr_run_out();
    CHECK(strstr(lr.report, "PASS") != NULL);
    CHECK_EQ(g_rig.fc.saves, 1u);
    left = servo(KST_F_LEFT_ANGLE);
    right = servo(KST_F_RIGHT_ANGLE);
    CHECK(left < 150u && right < 150u);
    lr.armed = false;
    lr_ms(40u);
    program_open();
    CHECK(kst_panel_is_open());
    press_port();
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    CHECK(kst_prog_save_first(M));
    edit(KST_F_BOOST, (uint16_t)(servo(KST_F_BOOST) - 1u));
    hold_write();
    settle();
    CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
    CHECK_EQ(g_rig.fc.saves, 2u);
    /* The file holds the servo as this session found it: the run's
     * values. */
    {
        kst_image_t was = rig_servo();

        (void)kst_field_set(&was, KST_F_BOOST,
                            (uint16_t)(servo(KST_F_BOOST) + 1u));
        CHECK(memcmp(g_rig.fc.file[1].img.r, was.r, sizeof(was.r)) == 0);
        CHECK_EQ(kst_field_get(&g_rig.fc.file[1].img, KST_F_LEFT_ANGLE),
                 left);
        CHECK_EQ(kst_field_get(&g_rig.fc.file[1].img, KST_F_RIGHT_ANGLE),
                 right);
    }
}

/* A run's write that is refused before it is sent -- a value the model does
 * not take, or nothing to write -- leaves write enable off: the session the
 * run gives up holds no enabled write for the next edit. */
TEST_CASE(a_run_write_refused_before_it_is_sent_switches_write_enable_off)
{
    uint16_t lo = 0u, hi = 0u;

    lr_fresh(false);
    lr.armed = false;
    lr_ms(40u);
    program_open();
    CHECK(kst_panel_is_open());
    press_port();
    settle();
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    CHECK(kst_prog_range(M, KST_F_LEFT_ANGLE, &lo, &hi));
    kst_panel_run_begin();
    /* Past the hard rules: the model refuses the edit. */
    CHECK(kst_panel_run_write((uint16_t)(hi + 1u), servo(KST_F_RIGHT_ANGLE))
          != KST_PROG_MSG_NONE);
    CHECK(!kst_prog_write_enabled(M));
    CHECK_EQ(kst_prog_changes(M), 0);
    /* The servo's own values: nothing to write. */
    CHECK(kst_panel_run_write(servo(KST_F_LEFT_ANGLE),
                              servo(KST_F_RIGHT_ANGLE))
          != KST_PROG_MSG_NONE);
    CHECK(!kst_prog_write_enabled(M));
    CHECK_EQ(kst_panel_run_poll(), KST_PANEL_RUN_NONE);
    kst_panel_run_end();
}

/* The run aborted in the frame its ARM was asked, before the panel took
 * it: the command waiting is SAFE, and the bench is not armed after the
 * end. */
TEST_CASE(a_limit_run_aborted_behind_its_arm_leaves_the_bench_safe)
{
    bool seen = false;

    lr_fresh(false);
    lr_start();
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 4000000 && servo_screen_limit_running(); ++i) {
        lr_ms(1u);
        if (g_rig.ms % 20u == 0u && servo_screen_limit_running()
            && servo_screen_limit_phase() == SERVO_LIMRUN_PH_ARM
            && !lr.armed) {
            seen = true;
            break;
        }
    }
    CHECK(seen);
    {
        const unsigned arms = lr.arms;

        /* The meter changes under it in that frame. */
        lr.ina = false;
        servo_screen_source(SERVO_SOURCE_PDMINI, 3u);
        CHECK(!servo_screen_limit_running());
        lr_ms(2000u);
        CHECK_EQ(lr.arms, arms);
        CHECK(!lr.armed);
        CHECK(strstr(lr.report, "ABORTED") != NULL);
    }
}

/* PROG WAIT edited after the screen opened: the run's start hands the
 * new wait to the programmer, which its LEAVE and REBOOT send. */
TEST_CASE(a_limit_run_takes_the_prog_wait_set_since_the_screen_opened)
{
    fresh();
    link_up();
    const uint16_t before = kst_prog_wait_ms(kst_panel_model());
    const int wait = (before == 500u) ? 600 : 500;
    settings_set(SET_SERVO_PROG_WAIT, (float)wait);
    CHECK_EQ(kst_prog_wait_ms(kst_panel_model()), before);
    kst_panel_run_begin();
    CHECK_EQ(kst_prog_wait_ms(kst_panel_model()), (uint16_t)wait);
    kst_panel_run_end();
    settings_cancel_save();
}

/* The KST page loaded at 6.0V and at 4.8V, SET_SERVO_PROG_V and the
 * programmer alike, with the PD mini behind the servo and without: every
 * ENTER of the run asks 5000mV.  The PD mini takes 5.0V and is at 5.0V
 * after the run.  The run over, the programmer holds the page's voltage
 * again. */
TEST_CASE(a_limit_run_enters_at_5v_whatever_the_kst_page_loaded)
{
    static const uint16_t k_mv[] = { 6000u, 4800u };

    for (int pd = 0; pd < 2; ++pd) {
        for (size_t i = 0; i < 2u; ++i) {
            if (pd != 0) {
                lr_fresh(false);
            } else {
                lr_fresh_ext(false);
            }
            settings_set(SET_SERVO_PROG_V, (float)k_mv[i] / 1000.0f);
            kst_prog_supply_set(M, k_mv[i], kst_prog_supply_ma(M));
            g_rig.enter_mv = 0u;
            lr_start();
            CHECK(servo_screen_limit_running());
            lr_run_out();
            CHECK(!servo_screen_limit_running());
            CHECK(strstr(lr.report, pd != 0 ? "PASS" : "FOUND") != NULL);
            CHECK_EQ(g_rig.enter_mv, (uint16_t)SERVO_LIMRUN_SUPPLY_MV);
            if (pd != 0) {
                CHECK_EQ(g_rig.sup_mv, (uint16_t)SERVO_LIMRUN_SUPPLY_MV);
                CHECK(fabsf(supply_screen_set_v() - 5.0f) < 0.005f);
            }
            CHECK_EQ(kst_prog_supply_mv(M), k_mv[i]);
        }
    }
    settings_set(SET_SERVO_PROG_V, settings_def(SET_SERVO_PROG_V)->def);
}

int main(void)
{
    RUN(a_limit_run_programs_the_servo_on_the_programming_port);
    RUN(a_new_run_without_restore_cannot_creep_down);
    RUN(a_limit_runs_read_session_asks_no_restore);
    RUN(a_limit_run_refuses_a_servo_whose_pulses_lie_outside_min_and_max);
    RUN(a_limit_run_on_a_servo_that_does_not_answer_names_the_missing_kst_servo);
    RUN(a_limit_run_whose_first_connect_fails_otherwise_names_the_session);
    RUN(a_no_servo_message_from_before_is_not_the_connects);
    RUN(a_run_ended_in_a_session_ends_the_programmers_run_after_its_leave);
    RUN(a_run_on_the_programming_port_needs_4_8_v_on_the_rail);
    RUN(a_run_on_the_programming_port_needs_the_pd_mini_on);
    RUN(without_a_pd_mini_a_limit_run_writes_nothing);
    RUN(on_the_carrier_the_prog_5v_stands_for_the_pd_mini);
    RUN(a_pd_mini_heard_first_in_a_session_gets_no_connect);
    RUN(servo_pulses_is_not_offered_for_a_pwm_pin);
    RUN(a_limit_run_ended_in_a_session_offers_restore);
    RUN(a_later_run_names_its_own_backup_when_its_first_write_is_lost);
    RUN(a_session_after_a_limit_run_saves_its_own_backup);
    RUN(a_run_write_refused_before_it_is_sent_switches_write_enable_off);
    RUN(a_limit_run_aborted_behind_its_arm_leaves_the_bench_safe);
    RUN(a_limit_run_takes_the_prog_wait_set_since_the_screen_opened);
    RUN(a_limit_run_enters_at_5v_whatever_the_kst_page_loaded);
    return test_summary("kst_panel_limrun");
}
