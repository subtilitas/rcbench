/**
 * @file
 * @brief The SERVO screen's automatic test (servo_test.h), which TEST's
 * HOLD 2s: ARM + START starts (servo_test_ready.c).  This file hands the
 * run the steps, the servo's profile and ends, the meter and the supply's
 * caps; does what the run asks -- the servo's position, SUPPLY's set
 * points and output -- through the same paths a finger uses; puts SUPPLY's
 * set points back after it; and draws its box and the lines of the
 * AUTOMATIC TEST card.  The run and what goes with it are static here.
 *
 * The screen is servo_screen.c; the state and the layout both share are
 * servo_screen_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "log_name.h"
#include "log_viewer_screen.h"
#include "prog_choice.h"
#include "rcbench_version.h"
#include "run_info.h"
#include "servo_active.h"
#include "sensors_rows.h"
#include "servo_limrun.h"
#include "settings.h"
#include "settings_sensors.h"
#include "supply_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_screen_test.h"
#include "servo_state_test.h"

/** @brief TEST's state: the run, what it says beside its card, and what
 *         its end still owes the supply. */
typedef struct {
    servo_test_t run;     /**< the automatic test's run                  */
    int      note;        /**< servo_str_t the engine refused a START
                               with, 0 none; test_why() is live          */
    const char *blocked_seen; /**< test_why() at the last tick           */
    bool     online_seen; /**< the supply answering, likewise            */
    bool     box;         /**< the left card shows the run               */
    bool     seen;        /**< the run was running when last looked      */
    bool     on_ina;      /**< the run reads the INA3221's windows       */
    /** @brief SUPPLY's set points go back to what they were before the run,
     *  whichever screen is up (servo_screen_service()): only once its OFF
     *  has gone, a sample taken after that shows the output off, nothing
     *  would switch it on, and nobody has set them since it ended. */
    bool     restore;
    uint8_t  stage;       /**< RS_* below                                */
    uint32_t restore_ms;  /**< the clock at the stage's start            */
    float    v0,          /**< the voltage set point before the run, V   */
             i0;          /**< the current set point before it, A        */
    float    v1,          /**< the voltage set point as the run left it, V */
             i1;          /**< the current set point then, A             */
    uint32_t sig;         /**< what the box last showed                  */
} test_state_t;

/** @brief The stages in which TEST's end puts SUPPLY's set points back
 *         (test_restore_service()). */
enum {
    RS_OFF_POSTED = 0, /**< the run's OFF is posted and not yet taken */
    RS_OFF_SENT,       /**< taken, waiting for the next frame */
    RS_SAMPLE,         /**< waiting for a sample taken since */
    RS_OFF_SEEN        /**< a sample showed the output off */
};

/** @brief The one instance. */
static test_state_t s_test;

static void test_apply(const servo_test_do_t *d);

/** @brief The horn's pulse where it is measured.  @return it, us; 0
 *         without feedback */
static uint16_t horn_us(void)
{
    const svs_told_t *told = svs_told();
    return told->have_feedback ? svs_deg_to_us(told->measured_deg) : 0u;
}

/*
 * The run against the meter @p id decided at change count @p changes: a
 * run on the INA3221 ends when the meter changed under it
 * (servo_test_meter_now()), and what that asks -- the output off, the servo
 * let go -- is done before the window or the sample that brought the
 * answer is looked at.
 */
void test_meter_follow(servo_source_id_t id, uint32_t changes)
{
    const svs_told_t *told = svs_told();
    if (!svs_test_running()) {
        return;
    }
    const servo_test_meter_now_t m = {
        .ina3221    = id == SERVO_SOURCE_INA3221,
        .changes    = changes,
        .dropped    = told->have_drop ? test_abort_of(told->drop_why)
                                  : SERVO_TEST_AB_NONE,
        .dropped_at = told->drop_at,
    };
    servo_test_meter_now(&s_test.run, &m, test_now());
    test_tell();
    if (svs_test_running()) {
        return;
    }
    const servo_test_in_t in = { value_live(), supply_screen_caps().v_max };
    servo_test_do_t d;
    servo_test_step(&s_test.run, test_now(), &in, &d);
    test_apply(&d);
    test_ended();
}

/* --------------------------------------------------------- the automatic test */

/* The steps the run's settings name: 7.4 and 8.4V only while HV SERVO is
 * on. */
uint8_t test_steps(float *v)
{
    static const struct { setting_id_t id; float v; bool hv; } k[] = {
        { SET_SERVO_STEP_48, 4.8f, false },
        { SET_SERVO_STEP_60, 6.0f, false },
        { SET_SERVO_STEP_74, 7.4f, true  },
        { SET_SERVO_STEP_84, 8.4f, true  },
    };
    uint8_t n = 0u;
    for (size_t j = 0; j < sizeof(k) / sizeof(k[0]); ++j) {
        if (settings_get_bool(k[j].id) && (!k[j].hv || s.test_hv)) {
            if (v != NULL) {
                v[n] = k[j].v;
            }
            ++n;
        }
    }
    return n;
}

void test_steps_text(char *b, size_t n, const float *v, uint8_t count,
                     bool bo)
{
    char head[24] = "";
    if (count == 1u) {
        snprintf(head, sizeof(head), "%.1fV", (double)v[0]);
    } else if (count > 1u) {
        snprintf(head, sizeof(head), "%.1f-%.1fV", (double)v[0],
                 (double)v[count - 1u]);
    }
    snprintf(b, n, "%s%s%s", head, (count > 0u && bo) ? ", " : "",
             bo ? "BROWN-OUT" : "");
}

/* The highest voltage a run would ask for: its top step, or the brown-out's
 * start. */
float test_top_v(void)
{
    float v[SERVO_TEST_STEPS_MAX];
    const uint8_t n = test_steps(v);
    float top = settings_get_bool(SET_SERVO_BROWNOUT)
                    ? SERVO_TEST_BROWNOUT_START_V : 0.0f;
    for (uint8_t k = 0; k < n; ++k) {
        if (v[k] > top) {
            top = v[k];
        }
    }
    return top;
}

/* What the run is told: its settings and SWEEP's, the servo's profile, and
 * its ends -- the sweep's, RANGE of the travel either side of PULSE CENTER. */
void test_ends(uint16_t *end_lo, uint16_t *end_hi)
{
    const sweep_cfg_t sw = sweep_cfg_now();
    uint16_t lo, hi;
    cmd_range(&lo, &hi);
    const float span = (float)(hi - lo);
    const float k = 2.0f * (float)SWEEP_CENTER;
    *end_lo = (uint16_t)lroundf(
        (float)lo + span * (float)(SWEEP_CENTER - sw.amplitude) / k);
    *end_hi = (uint16_t)lroundf(
        (float)lo + span * (float)(SWEEP_CENTER + sw.amplitude) / k);
}

/* Whether a run started now reads the INA3221: it is the rail's meter,
 * and the supply it measures is not the panel's model. */
bool test_on_ina_now(void)
{
    return svs_told()->link_up && svs_told()->source == SERVO_SOURCE_INA3221
           && !supply_screen_model();
}

/**
 * @brief Why the INA3221 is not the meter, as a run's report states it.
 * @return the reason; SERVO_TEST_INA_NONE when there is none to state
 */
static servo_test_ina_t test_ina_why(void)
{
    switch (svs_told()->src_why) {
    case SERVO_SOURCE_WHY_OLD:       return SERVO_TEST_INA_OLD;
    case SERVO_SOURCE_WHY_NOT_HELD:  return SERVO_TEST_INA_NOT_HELD;
    case SERVO_SOURCE_WHY_SILENT:    return SERVO_TEST_INA_SILENT;
    case SERVO_SOURCE_WHY_NO_WINDOW: return SERVO_TEST_INA_NO_WINDOW;
    case SERVO_SOURCE_WHY_RESET:     return SERVO_TEST_INA_RESET;
    case SERVO_SOURCE_WHY_SETTLING:  return SERVO_TEST_INA_SETTLING;
    default:                         return SERVO_TEST_INA_NONE;
    }
}

void test_cfg(servo_test_cfg_t *c)
{
    memset(c, 0, sizeof(*c));
    c->step_count = test_steps(c->steps_v);
    c->brownout   = settings_get_bool(SET_SERVO_BROWNOUT);
    c->bo_floor_v = settings_get(SET_SERVO_BO_FLOOR);
    c->bo_step_v  = settings_get(SET_SERVO_BO_STEP);
    c->i_limit    = supply_screen_set_i();
    c->center_us = s.center_us;
    test_ends(&c->end_lo_us, &c->end_hi_us);
    c->settle_ms     = (uint16_t)settings_get_int(SET_SERVO_SETTLE_MS);
    c->dwell_ms      = (uint16_t)settings_get_int(SET_SERVO_DWELL_MS);
    c->by_moves      = settings_get_int(SET_SERVO_LEN_BY) != 0;
    c->moves         = (uint16_t)settings_get_int(SET_SERVO_LEN_MOVES);
    c->time_s        = (uint16_t)settings_get_int(SET_SERVO_LEN_S);
    c->idle_max_a    = settings_get(SET_SERVO_IDLE_MAX);
    c->hold_max_a    = settings_get(SET_SERVO_HOLD_MAX);
    c->travel_max_ms = (uint16_t)settings_get_int(SET_SERVO_TRAVEL_MAX_MS);
    c->stall_a       = settings_get(SET_SERVO_STALL_A);
    c->report        = settings_get_bool(SET_SERVO_REPORT);
    snprintf(c->dut, sizeof(c->dut), "%s", settings_text(SET_TEXT_DUT_NAME));
    svs_servo_id(c->servo_id, sizeof(c->servo_id));
    snprintf(c->type, sizeof(c->type), "%s", type()->name);
    if (in_force_dangerous()) {
        snprintf(c->danger, sizeof(c->danger), "%s %uHz", type()->name,
                 (unsigned)s.frame_hz);
    }
    c->hv         = s.test_hv;
    c->min_us     = s.min_us;
    c->max_us     = s.max_us;
    c->frame_hz   = s.frame_hz;
    c->trim_us    = s.trim_us;
    c->reverse    = s.reverse;
    c->travel_deg = (uint8_t)s.travel_deg;
    c->range_pct  = (uint8_t)settings_get_int(SET_SERVO_TEST_RANGE);
    c->enc_cmd_deg[0] = us_to_deg(c->end_lo_us);
    c->enc_cmd_deg[1] = us_to_deg(c->end_hi_us);
    test_cfg_bench(c);
}

void test_cfg_bench(servo_test_cfg_t *c)
{
    c->model      = supply_screen_model();
    /* Only a source that answers now reads angles: one that is silent, or
     * an AS5600 whose set-up the IOmcu has not taken -- written only while
     * SAFE -- gives the run none, and the run says so. */
    c->enc_on     = enc_on_now();
    c->enc_silent = enc_silent_now();
    c->enc_center = enc_center();
    (void)enc_name(c->enc_source, sizeof(c->enc_source));
    c->enc_imu    = enc_wireless();
    c->enc_node   = (enc_src() == SERVO_ANGLE_NODE);
    memset(&c->meter, 0, sizeof(c->meter));
    c->meter_changes = 0u;
    c->ina_why = 0u;
    /* The meter the run reads to its end: the servo rail's as the panel
     * last said it.  The INA3221 channel's windows while it is the meter of a
     * measured supply; else the PD mini's own readings, whose travel times
     * are an upper bound; and with the supply modelled, the model, which
     * stands in for the PD mini with no lag of its own. */
    if (test_on_ina_now()) {
        servo_test_meter_ina3221(&c->meter, settings_sensors_meter_dmohm());
        (void)sensors_rows_meter(c->meter.name, sizeof(c->meter.name));
        c->meter_changes = svs_told()->changes;
    } else if (c->model) {
        servo_test_meter_model(&c->meter);
    } else {
        servo_test_meter_pdmini(&c->meter);
    }
    /* And why not the INA3221, where SETUP > SENSORS has a part fitted. */
    if (c->meter.kind != (uint8_t)SERVO_TEST_METER_INA3221
        && settings_sensors_fitted() != 0u) {
        c->ina_why = c->model ? (uint8_t)SERVO_TEST_INA_MODEL
                              : (uint8_t)test_ina_why();
    }
    snprintf(c->firmware, sizeof(c->firmware), "%s", RCBENCH_VERSION_STRING);
    run_info_servo(c->info, sizeof(c->info), c->type,
                   c->meter.name[0] != '\0'
                       ? c->meter.name
                       : servo_test_meter_word(c->meter.kind),
                   c->enc_on ? servo_test_enc_source(c) : NULL, c->servo_id);
    /* The report in the language showing at the start; the CSV in English
     * whatever it is. */
    c->text = ui_servo_table();
}

/**
 * @brief What the run asked for, done the way a finger does it here.
 * @param d what this step asks for; fields left false change nothing
 */
static void test_apply(const servo_test_do_t *d)
{
    if (d->set) {
        supply_screen_put(d->set_v, d->set_i);
    }
    if (d->on) {
        supply_screen_ask_on(SUPPLY_BY_SERVO);
    }
    /* A step is a position like any other: only while the value is live.
     * The run itself ends on the edge out of it (value_edge()). */
    if (d->command && value_live()) {
        s.commanded_deg = us_to_deg(d->cmd_us);
        post(SERVO_CMD_POSITION, d->cmd_us);
        /* A step: the servo's own travel is what is timed, not SPEED's. */
        s.pending.slew_per_s = 0u;
        ++s.ctrl_rev;
    }
    if (d->off) {
        supply_screen_ask_off();
    }
    if ((d->disarm || d->release) && value_live()) {
        /* The run ended, however: the bench to SAFE, as DISARM does it,
         * and as RUDDER AUTO's run ends; ARM + START armed it for the run.
         * The disarm lets go of the output, so no release goes before it,
         * and the value stays where the run last drove the servo. */
        svs_ask_disarm();
    } else if (d->release) {
        release();
    }
}

/* The set points back to what they were before the run, in stages; see
 * test_state_t's restore.  Dropped if they were set since the run ended. */
void test_restore_service(void)
{
    if (!s_test.restore) {
        return;
    }
    if (supply_screen_set_v() != s_test.v1
        || supply_screen_set_i() != s_test.i1) {
        s_test.restore = false;         /* the operator's, now */
        return;
    }
    switch (s_test.stage) {
    case RS_OFF_POSTED:
        if (!supply_screen_off_pending()) {
            s_test.stage = RS_OFF_SENT;
            s_test.restore_ms    = test_now();
        }
        break;
    case RS_OFF_SENT:
        /* The frame after the one the OFF went in: a sample stamped from
         * here on was taken after it was sent. */
        if (test_now() != s_test.restore_ms) {
            s_test.stage = RS_SAMPLE;
            s_test.restore_ms    = test_now();
        }
        break;
    case RS_OFF_SEEN:
        /* Not under OUTPUT ON's hold on SUPPLY, nor with an ON
         * on its way: the set point an ON lands at is the one the operator
         * held for. */
        if (!supply_screen_output_held() && !supply_screen_output_live()) {
            s_test.restore = false;
            supply_screen_put(s_test.v0, s_test.i0);
        }
        break;
    default:
        break;                          /* RS_SAMPLE: servo_screen_supply() */
    }
}

/* End a run now, and do what that asks -- the output off, the servo let
 * go -- before whatever ended it acts. */
void test_end_now(servo_test_abort_t why)
{
    svs_seq_end(why);
    lim_end_now(why);
    rauto_end_now(why);
    if (!svs_test_running()) {
        return;
    }
    servo_test_abort(&s_test.run, why, test_now());
    test_tell();
    const servo_test_in_t in = { value_live(), supply_screen_caps().v_max };
    servo_test_do_t d;
    servo_test_step(&s_test.run, test_now(), &in, &d);
    test_apply(&d);
    test_ended();
}

bool test_launch(const servo_test_cfg_t *c)
{
    s_test.note = 0;
    servo_test_reading_t last;
    memset(&last, 0, sizeof(last));
    if (svs_told()->have_sup) {
        last = test_reading_of(&svs_told()->sup);
    }
    const supply_caps_t caps = supply_screen_caps();
    const float v0 = supply_screen_set_v();
    const float i0 = supply_screen_set_i();
    const servo_test_start_t why = servo_test_start(
        &s_test.run, c, test_now(), &last, caps.v_min, caps.v_max);
    test_tell();
    if (why != SERVO_TEST_START_OK) {
        s_test.note = (int)SERVO_STR_START_OK + (int)why;
        ++s.ctrl_rev;
        return false;
    }
    svs_run_went();
    /* "No magnet" arrives once, when it begins: a run that starts in it is
     * told so, and its report gives the reason for its missing angles. */
    if (svs_told()->enc_no_magnet) {
        const servo_test_enc_t none = { .valid = false, .no_magnet = true,
                                        .taken_ms = test_now() };
        servo_test_encoder(&s_test.run, &none);
    } else if (!svs_told()->enc_valid) {
        /* Nor does "not answering": a run that starts in it starts in a
         * gap of the encoder, which it rides through for SERVO_GAP_MAX_MS. */
        const servo_test_enc_t none = { .valid = false,
                                        .taken_ms = test_now() };
        servo_test_encoder(&s_test.run, &none);
    }
    stop_sweep();
    s_test.v0      = v0;
    s_test.i0      = i0;
    s_test.restore = false;
    s_test.seen    = true;
    s_test.on_ina  = c->meter.kind == (uint8_t)SERVO_TEST_METER_INA3221;
    svs_run_file_begin(PEEK_TEST);
    s_test.box     = true;
    close_panels();
    servo_invalidate();
    ++s.ctrl_rev;
    return true;
}

/* The HV warning, for a run with a step past a standard servo's rating. */
void ask_hv_test(void)
{
    close_panels();
    s.ask.open      = true;
    s.ask.hv        = true;
    s.ask.purpose   = ASK_TEST;
    s.ask.target    = KT_NONE;
    s.ask.off_count = supply_screen_off_count();
    s.ask.stops     = svs_told()->stops;
    s.ask.v         = test_top_v();
    s.ask.i         = supply_screen_set_i();
    s.ask.down      = false;
    ui_hold_reset(&s.ask.hold);
    servo_invalidate();
}

bool servo_screen_testing(void) { return svs_test_running(); }

/* ------------------------------------------- what reaches it, and its state */

bool svs_test_running(void)
{
    return servo_test_running(&s_test.run);
}

const servo_test_t *svs_test(void)
{
    return &s_test.run;
}

servo_test_t *servo_state_test(void)
{
    return &s_test.run;
}

void test_reset(void)
{
    memset(&s_test, 0, sizeof(s_test));
    servo_test_init(&s_test.run);
}

void test_looked(void)
{
    s_test.sig = test_signature();
}

void test_feed_encoder(const servo_test_enc_t *e)
{
    servo_test_encoder(&s_test.run, e);
}

void test_feed_supply(const supply_state_t *st, const servo_test_reading_t *r)
{
    /* A restore waits for a sample taken after the run's OFF went in which
     * the supply itself reports the output off.  The panel's own flag is
     * its request: the PD mini switches off a link exchange and a module
     * transaction behind it, and a set point put back before then reaches
     * an output that is still on. */
    if (s_test.restore && s_test.stage == RS_SAMPLE && !st->output
        && st->online && st->mode == SUPPLY_MODE_OFF
        && (int32_t)(r->taken_ms - s_test.restore_ms) >= 0) {
        s_test.stage = RS_OFF_SEEN;
    }
    servo_test_reading(&s_test.run, r, horn_us());
}

void test_feed_window(const servo_test_win_t *w)
{
    if (s_test.on_ina) {
        servo_test_window(&s_test.run, w, horn_us());
    }
}

servo_test_out_t test_outbox_peek(const char **text)
{
    return servo_test_peek(&s_test.run, text);
}

void test_outbox_pop(void)
{
    servo_test_pop(&s_test.run);
}

int test_refusal(void)
{
    return s_test.note;
}

void test_refusal_clear(void)
{
    s_test.note = 0;
}

bool test_box_open(void)
{
    return s_test.box;
}

void test_box_set(bool open)
{
    s_test.box = open;
}

void svs_servo_id(char *out, size_t n)
{
    const char *id = servo_active_id();
    (void)snprintf(out, n, "%s", (id != NULL) ? id : "");
}

bool servo_screen_start_under_way(void)
{
    return svs_seq_busy() || svs_test_running()
           || svs_lim_running() || svs_rauto_running();
}

bool servo_screen_run_active(void)
{
    return svs_armed() || svs_seq_busy() || svs_test_running()
           || (s_test.run.state != SERVO_TEST_IDLE
               && !servo_test_drained(&s_test.run))
           || svs_lim_running()
           || !servo_limrun_drained(svs_lim()) || svs_rauto_running()
           || !servo_rauto_drained(svs_rauto()) || svs_logger_busy()
           || servo_run_own();
}

/* ----------------------------------------------------------------- drawing */

/**
 * @brief The run's report, as the card names it: ATESTnnn.CSV, USER LOGS off,
 *        not recorded, or being written.
 * @param b receives the text
 * @param n its size, bytes
 */
static void test_file_name(char *b, size_t n)
{
    const svs_run_file_t *f = svs_run_file(PEEK_TEST);
    if (f->off) {
        snprintf(b, n, "%s", TR(SV_USER_LOGS_OFF));
    } else if (f->number > 0) {
        snprintf(b, n, "%s", f->name);
    } else {
        snprintf(b, n, "%s", (f->number < 0) ? TR(SV_NOT_RECORDED)
                                               : TR(SV_WRITING));
    }
}

/** @brief Whether the card took the run's CSV and its report whole.
 *  @return true for both files */
static bool both_files(void)
{
    const svs_run_file_t *f = svs_run_file(PEEK_TEST);
    return f->number > 0 && f->report;
}

/**
 * @brief What a failed run failed on first (servo_test_fail()), with its
 *        reading and its limit, one line of the box.
 * @param t  the run, its verdict FAIL
 * @param b  receives the line
 * @param n  size of @p b
 */
static void fail_text(const servo_test_t *t, char *b, size_t n)
{
    float a = 0.0f;
    uint32_t ms = 0u;
    switch (servo_test_fail(t)) {
    case SERVO_TEST_FAIL_STALL:
        snprintf(b, n, TR(SV_FAIL_STALL), (double)t->stall_peak_a,
                 (double)t->cfg.stall_a);
        break;
    case SERVO_TEST_FAIL_HOLD:
        (void)servo_test_max_hold(t, &a);
        snprintf(b, n, TR(SV_FAIL_HOLD), (double)a, (double)t->cfg.hold_max_a);
        break;
    case SERVO_TEST_FAIL_IDLE:
        (void)servo_test_max_idle(t, &a);
        snprintf(b, n, TR(SV_FAIL_IDLE), (double)a, (double)t->cfg.idle_max_a);
        break;
    case SERVO_TEST_FAIL_TRAVEL:
        (void)servo_test_max_travel(t, &ms);
        snprintf(b, n, TR(SV_FAIL_TRAVEL), (unsigned long)ms,
                 (unsigned)t->cfg.travel_max_ms);
        break;
    case SERVO_TEST_FAIL_LATE:
    default:
        snprintf(b, n, TR(SV_FAIL_LATE), servo_test_late_moves(t));
        break;
    }
}

/**
 * @brief The run on LIVE's card: the step and phase while it runs, with
 *        STOP TEST; PASS with its figures, FAIL or ABORTED and why, and the
 *        files, after it, with CLOSE.
 * @param c the canvas
 */
void draw_test_box(gfx_canvas_t *c)
{
    const gfx_rect_t b = test_box_rect();
    const servo_test_t *t = &s_test.run;
    const bool running = servo_test_running(t);
    ui_well_edge(c, b, ui_theme_color(UI_C_PANEL_SUNK),
                 ui_theme_color(UI_C_EDGE));
    char l1[64], l2[64], l3[64];
    gfx_color_t head = ui_theme_color(UI_C_ACCENT);
    if (running) {
        snprintf(l1, sizeof(l1), "%s", TR(SV_AUTO_TEST));
        const servo_test_step_t *st = &t->steps[t->step];
        snprintf(l2, sizeof(l2), TR(SV_STEP_OF),
                 ui_servo_str(st->brownout ? SERVO_STR_TEST_BROWNOUT
                                           : SERVO_STR_TEST_STEP),
                 servo_test_step_now(t), servo_test_steps_planned(t),
                 (double)st->set_v);
        const bool moving = t->phase == SERVO_TEST_PH_MOVE
                            || t->phase == SERVO_TEST_PH_HOLD;
        if (moving && t->counted && !st->brownout && t->cfg.by_moves) {
            snprintf(l3, sizeof(l3), TR(SV_PHASE_OF),
                     ui_servo_str(servo_test_phase_str(t->phase)),
                     (unsigned)t->moves_done + 1u, (unsigned)t->cfg.moves);
        } else if (moving && t->counted) {
            snprintf(l3, sizeof(l3), "%s %u",
                     ui_servo_str(servo_test_phase_str(t->phase)),
                     (unsigned)t->moves_done + 1u);
        } else {
            snprintf(l3, sizeof(l3), "%s",
                     ui_servo_str(servo_test_phase_str(t->phase)));
        }
    } else {
        const servo_test_verdict_t v = servo_test_verdict(t);
        head = (v == SERVO_TEST_PASS)   ? ui_theme_color(UI_C_OK)
               : (v == SERVO_TEST_FAIL) ? ui_theme_color(UI_C_DANGER)
                                        : ui_theme_color(UI_C_WARN);
        snprintf(l1, sizeof(l1), TR(SV_TEST_VERDICT),
                 ui_servo_str(servo_test_verdict_str(v)));
        uint32_t ms = 0u;
        float hold = 0.0f;
        if (v == SERVO_TEST_ABORTED) {
            snprintf(l2, sizeof(l2), "%s",
                     ui_servo_str(servo_test_why_str(t)));
        } else if (v == SERVO_TEST_FAIL) {
            fail_text(t, l2, sizeof(l2));
        } else if (servo_test_max_travel(t, &ms) && servo_test_max_hold(t, &hold)) {
            snprintf(l2, sizeof(l2), TR(SV_TRAVEL_HOLD),
                     (unsigned long)ms, (double)hold);
        } else {
            l2[0] = '\0';
        }
        char f[SERVO_NAME_SIZE + 4];
        test_file_name(f, sizeof(f));
        snprintf(l3, sizeof(l3), "%s%s", f, both_files() ? " + .TXT" : "");
    }
    if (running) {
        ui_panel_header(c, b, l1, head);
    } else {
        gfx_text(c, b.x + 10, b.y + 10, l1, SV_FONT_LABEL, head, 1);
    }
    /* The second line takes the box's third as well where it is longer
     * than the box is wide; the third moves down to the fourth. */
    const int n2 = wrap_text(c, b.x + 10, b.y + 10 + BOX_PITCH, BOX_PITCH,
                             l2, BOX_CELLS, ui_theme_color(UI_C_TEXT),
                             SV_FONT_LABEL);
    const int y3 = b.y + 10 + BOX_PITCH * (1 + ((n2 > 1) ? n2 : 1));
    gfx_text(c, b.x + 10, y3, l3, SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    /* GRAPH at the file's line, flush right, once the run has ended:
     * 36px tall from 4px over the line, clear of the line above. */
    gfx_rect_t key = { (int16_t)(b.x + b.w - 10 - GRAPH_KEY_W),
                       (int16_t)(y3 - 4), GRAPH_KEY_W, GRAPH_KEY_H - 4 };
    if (running) {
        key = (gfx_rect_t){ 0, 0, 0, 0 };
    }
    svs_gk_draw(c, GRAPH_KEY_ATEST, key,
                s.ov_have && s.ov_pressed == OP_GRAPH);
    ui_button_font(c, test_btn_rect(),
                   running ? TR(SV_STOP_TEST) : TR(SUP_CLOSE),
                   running ? ui_theme_color(UI_C_DANGER_FILL)
                           : ui_theme_color(UI_C_PANEL_HI), false, true,
                   SV_FONT_LABEL);
    /* The meter the run reads or read, beside the button, flush right. */
    const char *meter =
        (t->cfg.meter.kind == (uint8_t)SERVO_TEST_METER_MODEL)
            ? TR(SV_METER_MODEL) : t->cfg.meter.name;
    /* An INA3221 channel as over the plot, "INA 0x41 CH2": the whole
     * name passes the button. */
    char shortname[sizeof(t->cfg.meter.name)];
    if (t->cfg.meter.kind == (uint8_t)SERVO_TEST_METER_INA3221
        && strncmp(meter, "INA3221 0x", 10u) == 0) {
        snprintf(shortname, sizeof(shortname), "INA %s", meter + 8);
        meter = shortname;
    }
    const gfx_rect_t btn = test_btn_rect();
    const int mw = gfx_text_width(SV_FONT_LABEL, meter, 1);
    gfx_text(c, b.x + b.w - 10 - mw, btn.y + 14, meter, SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
}

void servo_screen_plan_text(char *out, size_t size, const float *v,
                            uint8_t n, bool brownout)
{
    if (out == NULL || size == 0u) {
        return;
    }
    out[0] = '\0';
    size_t k = 0u;
    for (uint8_t j = 0; v != NULL && j < n && k < size; ++j) {
        const int w = snprintf(out + k, size - k, "%s%.1fV",
                               (j > 0u) ? ", " : "", (double)v[j]);
        k = (w > 0) ? k + (size_t)w : size;
    }
    if (brownout && k < size) {
        (void)snprintf(out + k, size - k, "%sBROWN-OUT",
                       (n > 0u && v != NULL) ? ", " : "");
    }
}

/**
 * @brief The steps a run would take, as the card says them: "4.8V, 6.0V,
 *        BROWN-OUT", or NO STEP CHOSEN.
 * @param plan  takes the line
 * @param size  bytes at @p plan
 */
static void test_plan(char *plan, size_t size)
{
    float v[SERVO_TEST_STEPS_MAX];
    const uint8_t n = test_steps(v);
    const bool bo = settings_get_bool(SET_SERVO_BROWNOUT);
    if (n == 0u && !bo) {
        snprintf(plan, size, "%s", ui_servo_str(SERVO_STR_START_NO_STEPS));
        return;
    }
    servo_screen_plan_text(plan, size, v, n, bo);
}

void servo_screen_test_summary(char *out, size_t size)
{
    if (out == NULL || size == 0u) {
        return;
    }
    char plan[48];
    test_plan(plan, sizeof(plan));
    if (settings_get_int(SET_SERVO_LEN_BY) != 0) {
        snprintf(out, size, TR(SV_SUM_MOVES), plan,
                 (unsigned)settings_get_int(SET_SERVO_LEN_MOVES));
    } else {
        snprintf(out, size, TR(SV_SUM_TIME), plan,
                 (unsigned)settings_get_int(SET_SERVO_LEN_S));
    }
}

/**
 * @brief A Stall threshold the run's readings cannot pass, in the warning colour:
 *        the current limit first, then the meter's range.  Nothing when it
 *        can.
 * @param c the canvas
 * @param x the line's left edge, px
 * @param y its top, px
 * @return true when it drew the line
 */
bool draw_test_stall(gfx_canvas_t *c, int x, int y)
{
    servo_test_cfg_t tc;
    test_cfg(&tc);
    char note[96];
    if (servo_test_stall_note(&tc, note, sizeof(note))) {
        gfx_text(c, x, y, note, SV_FONT_LABEL, ui_theme_color(UI_C_WARN), 1);
        return true;
    }
    return false;
}

/**
 * @brief The card's line of a run whose angle source did not answer at its
 *        start.
 * @param line takes it
 * @param n    its size
 * @return false, @p line unwritten, for a run with angles or with its source
 *         off
 */
static bool test_no_angles(char *line, size_t n)
{
    const servo_test_cfg_t *g = &s_test.run.cfg;
    if (s_test.run.state == SERVO_TEST_IDLE || !g->enc_silent) {
        return false;
    }
    snprintf(line, n, TR(SV_RUN_NO_ANGLES), servo_test_enc_source(g));
    return true;
}

/**
 * @brief The AUTOMATIC TEST card's first line: what the run does now, the
 *        step ARM + START is at, the last start's failure, why the hold is
 *        refused, or how to start.
 * @param line takes it
 * @param n    its size
 * @return true for the warning colour
 */
static bool test_state_line(char *line, size_t n)
{
    if (svs_test_running()) {
        snprintf(line, n, TR(SV_RUNNING), servo_test_step_now(&s_test.run),
                 servo_test_steps_planned(&s_test.run));
        return false;
    }
    if (svs_seq_busy()) {
        (void)svs_seq_line(line, n);
        return false;
    }
    const char *why = svs_gk_note(GRAPH_KEY_ATEST);
    if (why == NULL) {
        why = svs_seq_failure();
    }
    if (why == NULL && s_test.note != 0) {
        why = ui_servo_str((servo_str_t)s_test.note);
    }
    if (why == NULL) {
        why = test_hold_blocked(NULL);
    }
    if (why != NULL) {
        snprintf(line, n, "%s", why);
        return true;
    }
    snprintf(line, n, "%s", test_needs_hv() ? TR(SV_TAP_HV)
                                            : TR(SV_HOLD_START));
    return false;
}

/**
 * @brief The AUTOMATIC TEST card's lines: the steps and the length of
 *        each, then what the run does now or why it cannot start, the last
 *        result and its file or, for an aborted run, its reason, and that
 *        the run went without angles, else a Stall threshold no reading can
 *        pass.  While a run without angles goes, the threshold has the last
 *        result's line; after it the report alone names the threshold.
 * @param c the canvas
 */
void draw_test_lines(gfx_canvas_t *c)
{
    const gfx_rect_t k = test_card_rect();
    const int x = k.x + 10;
    char line[96];
    servo_screen_test_summary(line, sizeof(line));
    gfx_text(c, x, k.y + RUN_SUM_DY, line, SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);

    const int y = k.y + TEST_LINE_DY;
    const bool warn = test_state_line(line, sizeof(line));
    gfx_text(c, x, y, line, SV_FONT_LABEL,
             ui_theme_color(warn ? UI_C_WARN : UI_C_TEXT_FAINT), 1);

    if (s_test.run.state == SERVO_TEST_DONE && !svs_test_running()) {
        const servo_test_verdict_t v = servo_test_verdict(&s_test.run);
        gfx_color_t last = ui_theme_color(UI_C_TEXT_DIM);
        if (v == SERVO_TEST_ABORTED) {
            /* An aborted run names why on the card it was started from:
             * the band may show something else by then. */
            snprintf(line, sizeof(line), TR(SV_CARD_LAST_WHY),
                     ui_servo_str(servo_test_verdict_str(v)),
                     ui_servo_str(servo_test_why_str(&s_test.run)));
            last = ui_theme_color(UI_C_WARN);
        } else {
            char f[SERVO_NAME_SIZE + 4];
            test_file_name(f, sizeof(f));
            char name[SERVO_NAME_SIZE + 12];
            snprintf(name, sizeof(name), "%s%s", f,
                     both_files() ? " + .TXT" : "");
            snprintf(line, sizeof(line), TR(SV_CARD_LAST),
                     ui_servo_str(servo_test_verdict_str(v)), name);
        }
        gfx_text(c, x, y + RUN_LINE_P, line, SV_FONT_LABEL, last, 1);
    }
    if (!test_no_angles(line, sizeof(line))) {
        (void)draw_test_stall(c, x, y + 2 * RUN_LINE_P);
        return;
    }
    gfx_text(c, x, y + 2 * RUN_LINE_P, line, SV_FONT_LABEL,
             ui_theme_color(UI_C_WARN), 1);
    if (svs_test_running()) {   /* the last result's line is free */
        (void)draw_test_stall(c, x, y + RUN_LINE_P);
    }
}

/**
 * @brief A run that was running is over, however it ended: its OFF is posted
 * (test_apply()), and the restore of the set points starts waiting.
 */
void test_ended(void)
{
    if (!s_test.seen || svs_test_running()) {
        return;
    }
    s_test.seen     = false;
    s_test.run.error = svs_error_test(s_test.run.why);
    s_test.restore  = true;
    s_test.stage = RS_OFF_POSTED;
    s_test.v1       = supply_screen_set_v();
    s_test.i1       = supply_screen_set_i();
    ++s.test_rev;
    ++s.ctrl_rev;
}

/* What the box and the AUTOMATIC TEST card show of the run, as one number. */
uint32_t test_signature(void)
{
    const servo_test_t *t = &s_test.run;
    const svs_run_file_t *f0 = svs_run_file(PEEK_TEST);
    const uint32_t f[] = {
        (uint32_t)t->state, (uint32_t)t->phase, (uint32_t)t->step,
        (uint32_t)t->moves_done, (uint32_t)(f0->number + 2),
        f0->report ? 1u : 0u, f0->off ? 1u : 0u,
        (uint32_t)(uintptr_t)test_hold_blocked(NULL),
        (uint32_t)(uintptr_t)svs_seq_failure(),
        (uint32_t)s_test.note, test_needs_hv() ? 1u : 0u,
        svs_gk_sig(GRAPH_KEY_ATEST),
    };
    uint32_t h = GFX_KEY_SEED;           /* FNV-1a over the fields */
    h = gfx_key_words(h, f, sizeof(f) / sizeof(f[0]));
    /* The card's steps and length, its Stall threshold's note and CAPS:
     * settings and the supply's limits, whoever changed them. */
    char line[2][96] = { "", "" };
    servo_test_cfg_t tc;
    test_cfg(&tc);
    servo_screen_test_summary(line[0], sizeof(line[0]));
    (void)servo_test_stall_note(&tc, line[1], sizeof(line[1]));
    for (size_t k = 0; k < 2u; ++k) {
        h = gfx_key_text(h, line[k]);
    }
    const supply_caps_t caps = supply_screen_caps();
    h = gfx_key_word(h, (uint32_t)lroundf(caps.v_max * 1000.0f));
    return gfx_key_word(h, (uint32_t)lroundf(caps.i_max * 1000.0f));
}

/*
 * The run, every frame: its timers against the panel's clock and the cap in
 * force, and what it asks done.  Once it is over and the output reads off,
 * SUPPLY's set points go back to what they were before it.
 */
void test_tick(void)
{
    const servo_test_in_t in = { value_live(), supply_screen_caps().v_max };
    servo_test_do_t d;
    servo_test_step(&s_test.run, test_now(), &in, &d);
    test_tell();
    test_apply(&d);
    test_ended();
    test_restore_service();
    /* A refusal the engine gave goes once what it was about changes: the
     * bench armed or disarmed, a report taken, a cap moved, the supply
     * answering or not. */
    const char *blocked = test_why();
    const bool online = svs_told()->have_sup && svs_told()->sup.online;
    if (blocked != s_test.blocked_seen || online != s_test.online_seen) {
        s_test.blocked_seen = blocked;
        s_test.online_seen  = online;
        s_test.note = 0;
        ++s.test_rev;
    }
    /* The box and the card say the step, the phase and the move. */
    const uint32_t sig = test_signature();
    if (sig != s_test.sig) {
        s_test.sig = sig;
        ++s.ctrl_rev;
    }
}
