/**
 * @file
 * @brief The SERVO screen's automatic test (servo_test.h), which TEST's
 * HOLD 2s: ARM + START starts (servo_test_ready.c).  This file hands the
 * run the steps, the servo's profile and ends, the meter and the supply's
 * caps; does what the run asks -- the servo's position, SUPPLY's set
 * points and output -- through the same paths a finger uses; puts SUPPLY's
 * set points back after it; and draws its box and the lines of the
 * AUTOMATIC TEST card.  It also serves the card writer the outbox of the
 * runs, the automatic test's first, then the limit run's.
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
#include "servo_screen_int.h"
#include "servo_run_int.h"

static void test_apply(const servo_test_do_t *d);

/*
 * The run against the meter @p id decided at change count @p changes: a
 * run on the INA3221 ends when the meter changed under it
 * (servo_test_meter_now()), and what that asks -- the output off, the servo
 * let go -- is done before the window or the sample that brought the
 * answer is looked at.
 */
void test_meter_follow(servo_source_id_t id, uint32_t changes)
{
    if (!servo_test_running(&s.test)) {
        return;
    }
    const servo_test_meter_now_t m = {
        .ina3221    = id == SERVO_SOURCE_INA3221,
        .changes    = changes,
        .dropped    = s.have_drop ? test_abort_of(s.drop_why)
                                  : SERVO_TEST_AB_NONE,
        .dropped_at = s.drop_at,
    };
    servo_test_meter_now(&s.test, &m, test_now());
    test_tell();
    if (servo_test_running(&s.test)) {
        return;
    }
    const servo_test_in_t in = { value_live(), supply_screen_caps().v_max };
    servo_test_do_t d;
    servo_test_step(&s.test, test_now(), &in, &d);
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
    return s.link_up && s.source == SERVO_SOURCE_INA3221
           && !supply_screen_model();
}

/**
 * @brief Why the INA3221 is not the meter, as a run's report states it.
 * @return the reason; SERVO_TEST_INA_NONE when there is none to state
 */
static servo_test_ina_t test_ina_why(void)
{
    switch (s.src_why) {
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
    /* Only an AS5600 the IOmcu holds on reads angles: a set-up it has
     * not taken -- written only while SAFE -- gives a run none.  The IMU
     * reads them with a reading on show. */
    c->enc_on     = enc_on_now();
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
        c->meter_changes = s.changes;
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
 * test_restore.  Dropped if they were set since the run ended. */
void test_restore_service(void)
{
    if (!s.test_restore) {
        return;
    }
    if (supply_screen_set_v() != s.test_v1
        || supply_screen_set_i() != s.test_i1) {
        s.test_restore = false;         /* the operator's, now */
        return;
    }
    switch (s.restore_stage) {
    case RS_OFF_POSTED:
        if (!supply_screen_off_pending()) {
            s.restore_stage = RS_OFF_SENT;
            s.restore_ms    = test_now();
        }
        break;
    case RS_OFF_SENT:
        /* The frame after the one the OFF went in: a sample stamped from
         * here on was taken after it was sent. */
        if (test_now() != s.restore_ms) {
            s.restore_stage = RS_SAMPLE;
            s.restore_ms    = test_now();
        }
        break;
    case RS_OFF_SEEN:
        /* Not under OUTPUT ON's hold, here or on SUPPLY, nor with an ON
         * on its way: the set point an ON lands at is the one the operator
         * held for. */
        if (!s.out_down && !supply_screen_output_held()
            && !supply_screen_output_live()) {
            s.test_restore = false;
            supply_screen_put(s.test_v0, s.test_i0);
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
    if (!servo_test_running(&s.test)) {
        return;
    }
    servo_test_abort(&s.test, why, test_now());
    test_tell();
    const servo_test_in_t in = { value_live(), supply_screen_caps().v_max };
    servo_test_do_t d;
    servo_test_step(&s.test, test_now(), &in, &d);
    test_apply(&d);
    test_ended();
}

bool test_launch(const servo_test_cfg_t *c)
{
    s.test_note = 0;
    servo_test_reading_t last;
    memset(&last, 0, sizeof(last));
    if (s.have_sup) {
        last = test_reading_of(&s.sup);
    }
    const supply_caps_t caps = supply_screen_caps();
    const float v0 = supply_screen_set_v();
    const float i0 = supply_screen_set_i();
    const servo_test_start_t why = servo_test_start(
        &s.test, c, test_now(), &last, caps.v_min, caps.v_max);
    test_tell();
    if (why != SERVO_TEST_START_OK) {
        s.test_note = (int)SERVO_STR_START_OK + (int)why;
        ++s.ctrl_rev;
        return false;
    }
    svs_run_went();
    /* "No magnet" arrives once, when it begins: a run that starts in it is
     * told so, and its report gives the reason for its missing angles. */
    if (s.enc_no_magnet) {
        const servo_test_enc_t none = { .valid = false, .no_magnet = true,
                                        .taken_ms = test_now() };
        servo_test_encoder(&s.test, &none);
    } else if (!s.enc_valid) {
        /* Nor does "not answering": a run that starts in it starts in a
         * gap of the encoder, which it rides through for SERVO_GAP_MAX_MS. */
        const servo_test_enc_t none = { .valid = false,
                                        .taken_ms = test_now() };
        servo_test_encoder(&s.test, &none);
    }
    stop_sweep();
    s.test_v0      = v0;
    s.test_i0      = i0;
    s.test_restore = false;
    s.test_seen    = true;
    s.test_on_ina  = c->meter.kind == (uint8_t)SERVO_TEST_METER_INA3221;
    s.test_file    = 0;
    s.test_report  = false;
    /* USER LOGS on SETUP > SD CARD, as it stands at the start: the run
     * writes its files or none, never half of them. */
    s.test_off     = !settings_get_bool(SET_LOG_USER);
    s.test_box     = true;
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
    s.ask.stops     = s.stops;
    s.ask.v         = test_top_v();
    s.ask.i         = supply_screen_set_i();
    s.ask.down      = false;
    ui_hold_reset(&s.ask.hold);
    servo_invalidate();
}

bool servo_screen_testing(void) { return servo_test_running(&s.test); }

/*
 * The automatic test's outbox first, then the limit run's, then AUTO's on
 * RUDDER: one of the runs at a time, and each drained before another
 * starts.  A run started with USER LOGS off hands the logger nothing: its
 * lines are taken here and dropped, so no OPEN reaches the logger, no
 * number is taken and no card alert can follow.
 */
servo_test_out_t servo_screen_test_peek(const char **text)
{
    for (;;) {
        servo_test_out_t k = servo_test_peek(&s.test, text);
        uint8_t from = PEEK_TEST;
        if (k == SERVO_TEST_OUT_NONE) {
            k = servo_limrun_peek(&s.lim, text);
            from = PEEK_LIM;
        }
        if (k == SERVO_TEST_OUT_NONE) {
            k = servo_rauto_peek(&s.ra.run, text);
            from = PEEK_RAUTO;
        }
        const bool off = from == PEEK_LIM     ? s.lim_off
                         : from == PEEK_RAUTO ? s.ra.off
                                              : s.test_off;
        if (k != SERVO_TEST_OUT_NONE && off) {
            if (from == PEEK_LIM) {
                servo_limrun_pop(&s.lim);
            } else if (from == PEEK_RAUTO) {
                servo_rauto_pop(&s.ra.run);
            } else {
                servo_test_pop(&s.test);
            }
            continue;
        }
        s.peek_from = k == SERVO_TEST_OUT_NONE ? PEEK_TEST : from;
        s.peek_kind = k;
        return k;
    }
}

int servo_screen_test_prefix(void)
{
    return s.peek_from == PEEK_RAUTO ? (int)LOG_PREFIX_RUDDR
           : s.peek_from == PEEK_LIM ? (int)LOG_PREFIX_LIMIT
                                     : (int)LOG_PREFIX_ATEST;
}

void servo_screen_test_pop(void)
{
    if (s.peek_kind == SERVO_TEST_OUT_OPEN
        || s.peek_kind == SERVO_TEST_OUT_OPEN_TXT) {
        s.files_from = s.peek_from;
    }
    if (s.peek_from == PEEK_LIM) {
        servo_limrun_pop(&s.lim);
    } else if (s.peek_from == PEEK_RAUTO) {
        servo_rauto_pop(&s.ra.run);
    } else {
        servo_test_pop(&s.test);
    }
    s.peek_kind = SERVO_TEST_OUT_NONE;
    s.peek_from = PEEK_TEST;
}

/**
 * @brief A token for the file @p f names: its number in a log folder
 *        (1 to 999), its servo_run_mark() in a servo's folder (1,000 to
 *        4,999), 1 for another name; 0 not yet, -1 none.  The cards read a
 *        token above 0 as a file taken.
 * @param f the answer
 * @return the token
 */
static int file_token(const log_test_files_t *f)
{
    if (f->state <= 0) {
        return (f->state < 0) ? -1 : 0;
    }
    const int n = log_name_number(f->name);
    if (n > 0) {
        return n;
    }
    servo_kind_t k = SERVO_KIND_COUNT;
    const unsigned m = servo_run_mark(k, servo_run_parse(f->name, &k, NULL));
    return (m != 0u) ? (int)m : 1;
}

void servo_screen_test_files_at(const log_test_files_t *f, bool report)
{
    /* The last OPEN's answer, which is not the answer for a run whose
     * OPEN never went. */
    const uint8_t fr = s.files_from;
    if (f == NULL
        || (fr == PEEK_LIM ? s.lim_off : fr == PEEK_RAUTO ? s.ra.off
                                                           : s.test_off)) {
        return;
    }
    int *file = fr == PEEK_LIM     ? &s.lim_file
                : fr == PEEK_RAUTO ? &s.ra.file
                                   : &s.test_file;
    bool *whole = fr == PEEK_LIM     ? &s.lim_report
                  : fr == PEEK_RAUTO ? &s.ra.report
                                     : &s.test_report;
    const int token = file_token(f);
    const bool moved = token != *file
                       || strcmp(s.files_name[fr], f->name) != 0
                       || strcmp(s.gk_dir[fr], f->dir) != 0;
    if (moved || report != *whole) {
        if (moved) {
            /* GRAPH's card and folder, kept for this run whatever the
             * setting or the active servo says since. */
            s.gk_mount[fr] = f->mount;
            (void)snprintf(s.gk_dir[fr], sizeof(s.gk_dir[fr]), "%s", f->dir);
            (void)snprintf(s.files_name[fr], sizeof(s.files_name[fr]), "%s",
                           (token > 0) ? f->name : "");
        }
        *file  = token;
        *whole = report;
        ++s.ctrl_rev;
    }
}

void servo_screen_test_files(int number, bool report)
{
    const uint8_t fr = s.files_from;
    const log_prefix_t prefix = fr == PEEK_LIM     ? LOG_PREFIX_LIMIT
                                : fr == PEEK_RAUTO ? LOG_PREFIX_RUDDR
                                                   : LOG_PREFIX_ATEST;
    log_test_files_t f;
    memset(&f, 0, sizeof(f));
    f.state = (int8_t)((number > 0) ? 1 : (number < 0) ? -1 : 0);
    if (number > 0) {
        log_name_build(f.name, sizeof(f.name), prefix, number, false);
    }
    (void)snprintf(f.dir, sizeof(f.dir), "%s",
                   log_viewer_tab_dir(LOG_TAB_USER));
    f.mount = log_viewer_mount_now();
    servo_screen_test_files_at(&f, report);
}

void svs_report_name(char *b, size_t n, uint8_t peek)
{
    (void)snprintf(b, n, "%s", s.files_name[peek]);
    const size_t len = strlen(b);
    if (len > 4u && b[len - 4u] == '.') {
        /* The CSV's report beside it: .CSV to .TXT, .csv to .txt. */
        const bool upper = b[len - 3u] == 'C';
        (void)snprintf(b + len - 3u, n - (len - 3u), "%s",
                       upper ? "TXT" : "txt");
    }
}

void svs_servo_id(char *out, size_t n)
{
    const char *id = servo_active_id();
    (void)snprintf(out, n, "%s", (id != NULL) ? id : "");
}

bool servo_screen_start_under_way(void)
{
    return svs_seq_busy() || servo_test_running(&s.test)
           || servo_limrun_running(&s.lim) || servo_rauto_running(&s.ra.run);
}

bool servo_screen_run_active(void)
{
    return s.gate.armed || svs_seq_busy() || servo_test_running(&s.test)
           || (s.test.state != SERVO_TEST_IDLE && !servo_test_drained(&s.test))
           || servo_limrun_running(&s.lim)
           || !servo_limrun_drained(&s.lim) || servo_rauto_running(&s.ra.run)
           || !servo_rauto_drained(&s.ra.run) || s.logger_busy
           || servo_run_own();
}

void servo_screen_test_logger_busy(bool busy)
{
    if (busy != s.logger_busy) {
        s.logger_busy = busy;
        ++s.ctrl_rev;
    }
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
    if (s.test_off) {
        snprintf(b, n, "%s", TR(SV_USER_LOGS_OFF));
    } else if (s.test_file > 0) {
        snprintf(b, n, "%s", s.files_name[PEEK_TEST]);
    } else {
        snprintf(b, n, "%s", (s.test_file < 0) ? TR(SV_NOT_RECORDED)
                                                : TR(SV_WRITING));
    }
}

/**
 * @brief The run on LIVE's card: the step and phase while it runs, with
 *        STOP TEST; PASS, FAIL or ABORTED and why, and the files, after it,
 *        with CLOSE.
 * @param c the canvas
 */
void draw_test_box(gfx_canvas_t *c)
{
    const gfx_rect_t b = test_box_rect();
    const servo_test_t *t = &s.test;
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
        } else if (servo_test_max_travel(t, &ms) && servo_test_max_hold(t, &hold)) {
            snprintf(l2, sizeof(l2), TR(SV_TRAVEL_HOLD),
                     (unsigned long)ms, (double)hold);
        } else {
            l2[0] = '\0';
        }
        char f[SERVO_NAME_SIZE + 4];
        test_file_name(f, sizeof(f));
        snprintf(l3, sizeof(l3), "%s%s", f,
                 (s.test_file > 0 && s.test_report) ? " + .TXT" : "");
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
 */
void draw_test_stall(gfx_canvas_t *c, int x, int y)
{
    servo_test_cfg_t tc;
    test_cfg(&tc);
    char note[96];
    if (servo_test_stall_note(&tc, note, sizeof(note))) {
        gfx_text(c, x, y, note, SV_FONT_LABEL, ui_theme_color(UI_C_WARN), 1);
    }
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
    if (servo_test_running(&s.test)) {
        snprintf(line, n, TR(SV_RUNNING), servo_test_step_now(&s.test),
                 servo_test_steps_planned(&s.test));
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
    if (why == NULL && s.test_note != 0) {
        why = ui_servo_str((servo_str_t)s.test_note);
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
 *        result and its file or, for an aborted run, its reason, and a
 *        Stall threshold no reading can pass.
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

    if (s.test.state == SERVO_TEST_DONE && !servo_test_running(&s.test)) {
        const servo_test_verdict_t v = servo_test_verdict(&s.test);
        gfx_color_t last = ui_theme_color(UI_C_TEXT_DIM);
        if (v == SERVO_TEST_ABORTED) {
            /* An aborted run names why on the card it was started from:
             * the band may show something else by then. */
            snprintf(line, sizeof(line), TR(SV_CARD_LAST_WHY),
                     ui_servo_str(servo_test_verdict_str(v)),
                     ui_servo_str(servo_test_why_str(&s.test)));
            last = ui_theme_color(UI_C_WARN);
        } else {
            char f[SERVO_NAME_SIZE + 4];
            test_file_name(f, sizeof(f));
            char name[SERVO_NAME_SIZE + 12];
            snprintf(name, sizeof(name), "%s%s", f,
                     (s.test_file > 0 && s.test_report) ? " + .TXT" : "");
            snprintf(line, sizeof(line), TR(SV_CARD_LAST),
                     ui_servo_str(servo_test_verdict_str(v)), name);
        }
        gfx_text(c, x, y + RUN_LINE_P, line, SV_FONT_LABEL, last, 1);
    }
    draw_test_stall(c, x, y + 2 * RUN_LINE_P);
}

/* What the box and the AUTOMATIC TEST card show of the run, as one number. */
uint32_t test_signature(void)
{
    const servo_test_t *t = &s.test;
    const uint32_t f[] = {
        (uint32_t)t->state, (uint32_t)t->phase, (uint32_t)t->step,
        (uint32_t)t->moves_done, (uint32_t)(s.test_file + 2),
        s.test_report ? 1u : 0u, s.test_off ? 1u : 0u,
        (uint32_t)(uintptr_t)test_hold_blocked(NULL),
        (uint32_t)(uintptr_t)svs_seq_failure(),
        (uint32_t)s.test_note, test_needs_hv() ? 1u : 0u,
        svs_gk_sig(GRAPH_KEY_ATEST),
    };
    uint32_t h = 2166136261u;           /* FNV-1a over the fields */
    for (size_t k = 0; k < sizeof(f) / sizeof(f[0]); ++k) {
        h = (h ^ f[k]) * 16777619u;
    }
    /* The card's steps and length, its Stall threshold's note and CAPS:
     * settings and the supply's limits, whoever changed them. */
    char line[2][96] = { "", "" };
    servo_test_cfg_t tc;
    test_cfg(&tc);
    servo_screen_test_summary(line[0], sizeof(line[0]));
    (void)servo_test_stall_note(&tc, line[1], sizeof(line[1]));
    for (size_t k = 0; k < 2u; ++k) {
        for (const char *p = line[k]; *p != '\0'; ++p) {
            h = (h ^ (uint8_t)*p) * 16777619u;
        }
    }
    const supply_caps_t caps = supply_screen_caps();
    h = (h ^ (uint32_t)lroundf(caps.v_max * 1000.0f)) * 16777619u;
    return (h ^ (uint32_t)lroundf(caps.i_max * 1000.0f)) * 16777619u;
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
    servo_test_step(&s.test, test_now(), &in, &d);
    test_tell();
    test_apply(&d);
    test_ended();
    test_restore_service();
    /* A refusal the engine gave goes once what it was about changes: the
     * bench armed or disarmed, a report taken, a cap moved, the supply
     * answering or not. */
    const char *blocked = test_why();
    const bool online = s.have_sup && s.sup.online;
    if (blocked != s.test_blocked_seen || online != s.test_online_seen) {
        s.test_blocked_seen = blocked;
        s.test_online_seen  = online;
        s.test_note = 0;
        ++s.test_rev;
    }
    /* The box and the card say the step, the phase and the move. */
    const uint32_t sig = test_signature();
    if (sig != s.test_sig) {
        s.test_sig = sig;
        ++s.ctrl_rev;
    }
}
