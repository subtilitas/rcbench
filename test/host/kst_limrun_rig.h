/**
 * @file
 * @brief LIMIT RUN through the SERVO screen on the programming port: the rig
 *        of the suites test_kst_panel_limrun*.c, over kst_panel_rig.h.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <math.h>

#include "order_stamp.h"
#include "shot_facts_rig.h"
#include "kst_panel_rig.h"
#include "ui_setlist.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "settings_sensors.h"
#include "ui_board.h"
/* kst_prog_say(): the test plants a message the programmer said earlier. */
#include "../../shared/bench/kst_prog_int.h"
#include "../../shared/ui/servo/servo_screen_test.h"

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
static inline void lr_run_list(void);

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

static inline void lr_drain(void)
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

static inline void lr_pd_reading(bool on);

/* What the panel does with the screen's commands. */
static inline void lr_commands(void)
{
    servo_cmd_t c;

    while (servo_screen_take(&c)) {
        order_unmoved(&c);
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

static inline void lr_ms(uint32_t ms)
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
static inline void lr_pd_reading(bool on)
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
static inline void lr_setup(bool reversion, bool pd)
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
static inline void lr_fresh(bool reversion)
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
static inline void lr_fresh_ext(bool reversion)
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
static inline void lr_run_list(void)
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
static inline void lr_step(int i)
{
    ui_setlist_t *sl = (ui_setlist_t *)servo_screen_list();
    ui_setlist_scroll_to(sl, i);
    const gfx_rect_t r = ui_setlist_row_part(
        sl, i, (i == LR_MODE) ? UI_SL_PART_VALUE : UI_SL_PART_PLUS);
    screen_tap(r.x + r.w / 2, r.y + r.h / 2);
}

static inline void lr_hold_start(void)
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
static inline void lr_start_with(bool pulses)
{
    lr_run_list();
    lr_step(LR_MODE);
    if (pulses) {
        lr_step(LR_PULSES);
    }
    CHECK(scr->back());
    lr_hold_start();
}

static inline void lr_start(void)
{
    lr_start_with(true);
}

/**
 * @brief Whether a state line of LIMIT RUN's card reads @p text whole
 *        (servo_screen_limit_line()).
 * @param text the line
 * @return true when one does
 */
static inline bool lr_card_line(const char *text)
{
    for (int i = 0; i < 8; ++i) {
        char b[96];
        if (strcmp(servo_screen_limit_line(i, b, sizeof(b)), text) == 0) {
            return true;
        }
    }
    return false;
}

static inline void lr_run_out(void)
{
    for (int i = 0; i < 1200 && servo_screen_limit_running(); ++i) {
        lr_ms(500u);
    }
    lr_ms(2000u);
}
