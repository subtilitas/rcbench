/**
 * @file
 * @brief LIMIT RUN and RUDDER AUTO with a servo node port as the SERVO
 *        screen's target, and TEST's hand-over to SERVO NODE > TEST.
 *
 * LIMIT RUN and RUDDER AUTO run their own steps (servo_limrun.h,
 * servo_rudder_auto.h) on `NODE S<k>`: the port's windows from the node's
 * channel stream are their meter, the node's stall rule and every end are
 * servo_node_run.h's, their commands go to the node through the screen's
 * node session (servo_node_link.h) and their programmer sessions through
 * the page tunnel (rio_prog.h, the KST and HITEC models route there while
 * the target is a node port).  What a node port changes:
 *
 * - the programming port of the node's IOmcu that holds the port's pin
 *   renders the run's pulses as well as its sessions (rio_pulse.h): the
 *   pin has one owner throughout.  The run sets the port's range to its
 *   own pulses before each switch to ARMED;
 * - no PD mini, no PROG 5V and no PORT PWM: the node's rail feeds the
 *   port, and the port's switch cycles the servo for a session;
 * - the rail must read 5.00V (SNR_RAIL_MV, within SNR_RAIL_TOL_MV) and the
 *   port must be on before START, both from SERVO NODE's POWER tab: the
 *   programmer's sessions run at 5.00V, and the run switches neither;
 * - each switch of the bench to ARMED, the run's first and the one after
 *   each programmer session, goes under the panel's grant
 *   (srn_go_begin()).  Without it the first opens the node's card, which
 *   waits for a 2s hold on its own screen, so each switch waits up to
 *   SNR_BENCH_MS (12000ms);
 * - the meter's silence is the node stream's 300ms (SNR_STALE_MS).
 *
 * The OFF a run asks at its end switches the port and the rail off, with
 * SAFE (servo_node_run.h).  State: the run's guard, the frame task's.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "port_name.h"
#include "port_ref.h"
#include "prog_node.h"
#include "rsn9_pins.h"
#include "sensors_rows.h"
#include "settings_sensors.h"
#include "rio_prog.h"
#include "servo_node_drive.h"
#include "servo_node_run.h"
#include "servo_node_runs.h"
#include "servo_screen.h"
#include "servo_node_target.h"
#include "srvn_model.h"
#include "srvn_screen.h"
#include "ui_board.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"
#include "servo_ready_int.h"
#include "servo_rudder_auto_panel_int.h"

/** @brief The guard, its io set once, and what the panel tells it. */
static struct nr_state {
    snr_t    run;        /**< the guard */
    bool     ready;      /**< its io set */
    uint32_t sessions;   /**< programmer sessions the tunnel cut, counted */
    char     port[128];  /**< nr_port_why()'s line */
    char     meter[128]; /**< nr_meter_why()'s line */
    char     rail[128];  /**< nr_rail_why()'s line */
    const char *prog;    /**< nr_prog_why()'s last line */
    servo_str_t engine_why; /**< the engine's reason of the last ENGINE end */
} nr; /**< The one guard of the SERVO screen. */

/**
 * @brief The guard's requests into SERVO NODE's queue.
 * @param ctx not used
 * @param kind the request
 * @param on its on
 * @param a its a
 * @param b its b
 */
static void io_ask(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                   uint16_t b)
{
    (void)ctx;
    srvn_screen_ask(kind, on, a, b);
}

/** @brief The guard, its io set once. @return The guard, never NULL. */
static snr_t *guard(void)
{
    if (!nr.ready) {
        const snr_io_t io = { io_ask, NULL };
        snr_init(&nr.run, &io);
        nr.ready = true;
    }
    return &nr.run;
}

void servo_node_runs_sessions(uint32_t n)
{
    nr.sessions = n;
}

uint32_t servo_node_runs_errors(void)
{
    return nr.run.errors + srn_errors();
}

const char *servo_node_runs_alert(char *buf, size_t n)
{
    if (buf != NULL && n != 0u && !srn_alert(buf, n)) {
        const servo_test_abort_t why = snr_abort_of((snr_end_t)nr.run.err_end);
        snprintf(buf, n, TR(SNR_ALERT),
                 ui_servo_str(nr.run.err_end == (uint8_t)SNR_END_ENGINE
                                  ? nr.engine_why
                                  : servo_test_abort_str(why)));
    }
    return buf;
}

bool servo_node_runs_running(void)
{
    return snr_running(&nr.run);
}

bool servo_node_runs_scope(void)
{
    if (svs_row_on_node()) {
        return true;            /* one card for CENTER's ports */
    }
    if (servo_run_node_go(NULL)) {
        return true;            /* a run by the hold here, TEST's too */
    }
    const servo_fn_t fn = servo_screen_fn();
    if (!nr_on() || (fn != SERVO_FN_LIMRUN && fn != SERVO_FN_RAUTO)) {
        return false;
    }
    return svs_seq_busy() || svs_lim_running()
           || svs_rauto_running();
}

bool nr_on(void)
{
    return servo_node_target() != 0u;
}

/** @brief The node's pages this young leave a CONNECT 1000ms to reach the
 *         `rio` task before they count as stale, ms. */
#define NR_SNAP_YOUNG_MS (RIO_SNAP_STALE_MS - 1000u)

/** @brief Whether the node's pages were read that short ago.
 *  @return true when the node's pages were read that short ago */
static bool nr_snap_young(void)
{
    const rio_snap_t *snap = servo_node_drive_snap();
    return snap != NULL && test_now() - snap->at_ms < NR_SNAP_YOUNG_MS;
}

bool nr_safe(void)
{
    const srv_view_t *v = srvn_screen_view();
    return !nr_on()
           || (v->fresh && v->f.arm == RCNODE_SRV_SAFE
               && nr_snap_young());
}

bool nr_connect(bool *due, bool asked, bool running)
{
    *due = running && (*due || asked);
    if (!*due || !nr_safe()) {
        return false;
    }
    *due = false;
    return true;
}

bool lim_no_pd(void)
{
    return nr_on() || lim_fixed_supply();
}

void svs_run_off(void)
{
    const unsigned k = servo_node_target();
    if (k != 0u) {
        /* The node: SAFE, the port and the rail off (an OFF goes before
         * every other write of the node's controller). */
        srvn_screen_ask(SRVN_REQ_SAFE, 0u, 0u, 0u);
        srvn_screen_ask(SRVN_REQ_PORT, 0u, (uint16_t)(1u << (k - 1u)), 0u);
        srvn_screen_ask(SRVN_REQ_RAIL, 0u, 0u, 0u);
    } else if (lim_fixed_supply()) {
        prog5v_box_ask_off(PROG5V_BY_SERVO);
    } else {
        supply_screen_ask_off();
    }
}

void nr_times(uint32_t *bench_ms, uint32_t *stale_ms)
{
    const bool on = nr_on();
    *bench_ms = on ? SNR_BENCH_MS : 0u;
    *stale_ms = on ? SNR_STALE_MS : 0u;
}

/**
 * @brief What the guard watches now: the view, the sessions cut, and
 *        whether the run's steps expect the node ARMED.
 * @return The guard's input for this pass.
 */
static snr_in_t in_now(void)
{
    bool expect = false;
    if (svs_lim_running()) {
        expect = !servo_limrun_switching(svs_lim())
                 && !servo_limrun_programming(svs_lim());
    } else if (svs_rauto_running()) {
        expect = !servo_rauto_switching(svs_rauto())
                 && !servo_rauto_programming(svs_rauto());
    }
    const snr_in_t in = { srvn_screen_view(), nr.sessions, expect,
                          svs_asks_servo() };
    return in;
}

/** @brief FINE CENTER's stall rule at the node: SERVO_LIMRUN_HARD_MA for
 *         SERVO_LIMRUN_STALL_MS.  A person pushes at the linkage there: the
 *         panel ends the run at SERVO_FINE_PUSH_MA for SERVO_FINE_PUSH_MS,
 *         longer than the 20 windows a rule of the node takes, and at one
 *         sample of SERVO_LIMRUN_HARD_MA.  So the node's rule never comes
 *         before the panel's; it is there for a panel whose run hangs.
 *  @return The threshold of the run under way, mA. */
static uint16_t stall_ma(void)
{
    return (uint16_t)(lim_fine() ? SERVO_LIMRUN_HARD_MA
                                 : SERVO_LIMRUN_STALL_MA);
}

bool nr_begin(void)
{
    const unsigned k = servo_node_target();
    if (k == 0u) {
        return true;
    }
    const snr_in_t in = in_now();
    snd_chan_t c;
    if (servo_node_runs_chan(k, &c) != SND_OK
        || !snr_start(guard(), k, stall_ma(),
                      SERVO_LIMRUN_STALL_MS, &in, test_now())) {
        return false;
    }
    servo_node_drive_hold(k, &c);       /* the channel START validated */
    return true;
}

void nr_frame(void)
{
    snr_t *g = guard();
    const bool lim = svs_lim_running();
    const bool ra = svs_rauto_running();
    const bool was = snr_running(g);
    const snr_in_t in = in_now();
    if (!was) {
        servo_node_drive_hold(0u, NULL);
    }
    servo_test_win_t w[SRV_WIN_RING];
    const size_t n = snr_windows(g, &in, test_now(), w, SRV_WIN_RING);
    for (size_t i = 0; i < n; ++i) {
        if (lim) {
            lim_feed_window(&w[i]);
        } else if (ra) {
            rauto_feed_window(&w[i]);
        }
    }
    if (n != 0u) {
        test_tell();
    }
    (void)snr_watch(g, &in, test_now());
    /* An end of the guard's, in its windows or its watch, ends the run
     * with its reason; the guard asked every output off already. */
    if (!was || snr_running(g) || (!lim && !ra)) {
        return;
    }
    const servo_test_abort_t why = snr_abort_of((snr_end_t)g->end);
    if (lim) {
        lim_end_now(why);
    } else {
        rauto_end_now(why);
    }
}

void nr_done(bool all_off, bool error, servo_str_t why)
{
    if (error && snr_running(guard())) {
        nr.engine_why = why;            /* the alert names it */
    }
    snr_stop(guard(), error ? SNR_END_ENGINE
                            : all_off ? SNR_END_USER : SNR_END_DONE);
    servo_node_drive_hold(0u, NULL);
}

/**
 * @brief The pulses the run on the screen asks at most, for whatever servo
 *        its first session reads: PULSE MIN and MAX; for RUDDER AUTO the
 *        range its commands carry on every NEUTRAL a servo may hold
 *        (servo_rauto_cmd_range()); for a Hitec LIMIT RUN also the model's
 *        full travel.  Held to what the IOmcu takes as MIN_US and MAX_US.
 * @param us Out: the lower and the upper end, us.
 */
static void need_us(uint16_t us[2])
{
    us[0] = s.min_us;
    us[1] = s.max_us;
    uint16_t p[3];
    if (s.fn == SERVO_FN_RAUTO) {
        (void)servo_rauto_cmd_range(rauto_margin_now(), s.center_us, s.min_us,
                                    s.max_us, us);
    } else if (servo_limrun_family_pulses(lim_family_now(), p)) {
        const uint16_t lo = (uint16_t)(p[SERVO_LIMRUN_P_LOWER] / 10u);
        const uint16_t hi = (uint16_t)((p[SERVO_LIMRUN_P_UPPER] + 9u) / 10u);
        us[0] = lo < us[0] ? lo : us[0];
        us[1] = hi > us[1] ? hi : us[1];
    }
    if (s.fn != SERVO_FN_RAUTO) {
        /* Symmetric about PULSE CENTER, as RUDDER AUTO's is: the port rests
         * at the middle of its range as the node arms, and the run's ramps
         * start from PULSE CENTER. */
        const int c = (int)s.center_us;
        const int below = c - (int)us[0], above = (int)us[1] - c;
        const int half = below > above ? below : above;
        const int lo = c - half;
        us[0] = (uint16_t)(lo < 0 ? 0 : lo);
        us[1] = (uint16_t)(c + half);
    }
    us[0] = us[0] < LINK_CC_FLOOR_US ? (uint16_t)LINK_CC_FLOOR_US : us[0];
    us[1] = us[1] > LINK_CC_CEILING_US ? (uint16_t)LINK_CC_CEILING_US : us[1];
}

snd_why_t servo_node_runs_chan(unsigned k, snd_chan_t *out)
{
    const servo_fn_t fn = servo_screen_fn();
    if (fn != SERVO_FN_LIMRUN && fn != SERVO_FN_RAUTO) {
        return servo_node_drive_chan(k, out);
    }
    const snd_why_t why = servo_node_drive_run_chan(k, out);
    if (why == SND_OK && out != NULL && servo_node_drive_held() != k) {
        /* The run sets its programming port to its own pulses. */
        uint16_t us[2];
        need_us(us);
        out->min_us = us[0];
        out->max_us = us[1];
    }
    return why;
}

const char *nr_slew_why(void)
{
    const unsigned k = servo_node_target();
    snd_chan_t c;
    if (k == 0u || servo_node_drive_chan(k, &c) != SND_OK || c.slew == 0u) {
        return NULL;
    }
    /* The node's IOmcu slews the channel itself: a run would judge the
     * pulse it commanded while the output is still on its way. */
    port_ref_t r;
    char name[32] = "";
    if (port_ref_node(k, &r)) {
        (void)port_ref_compact(&r, name, sizeof(name));
    }
    snprintf(nr.port, sizeof(nr.port), TR(SNR_CHAN_SLEW), name,
             (unsigned)(c.slew / 10u), (unsigned)(c.slew % 10u));
    return nr.port;
}

bool nr_cmd_ok(uint16_t us)
{
    snd_chan_t c;
    const unsigned k = servo_node_target();
    if (k == 0u || (servo_node_runs_chan(k, &c) == SND_OK
                    && us >= c.min_us && us <= c.max_us)) {
        return true;
    }
    /* The port would hold the pulse at its range's end: the run ends
     * rather than take an end it never reached. */
    if (svs_lim_running()) {
        lim_end_now(SERVO_TEST_AB_SNODE_RANGE);
    } else if (svs_rauto_running()) {
        rauto_end_now(SERVO_TEST_AB_SNODE_RANGE);
    }
    return false;
}

const char *nr_port_why(void)
{
    const char *busy = srn_busy_why();
    if (busy != NULL) {
        snprintf(nr.port, sizeof(nr.port), "%s", busy);
        return nr.port;             /* the PORT row's */
    }
    const unsigned k = servo_node_target();
    const snd_why_t why = servo_node_drive_run_check(k);
    if (why == SND_OK || why == SND_NO_STREAM || why == SND_RAIL_OFF
        || why == SND_PORT_OFF) {
        return NULL;                /* the METER and RAIL rows' */
    }
    return servo_node_drive_run_refusal(k, nr.port, sizeof(nr.port));
}

const char *nr_meter_why(void)
{
    const unsigned k = servo_node_target();
    if (servo_node_drive_run_check(k) != SND_NO_STREAM) {
        return NULL;
    }
    return servo_node_drive_run_refusal(k, nr.meter, sizeof(nr.meter));
}

const char *nr_rail_why(void)
{
    const unsigned k = servo_node_target();
    const snd_why_t why = servo_node_drive_run_check(k);
    if (why == SND_RAIL_OFF || why == SND_PORT_OFF) {
        return servo_node_drive_run_refusal(k, nr.rail, sizeof(nr.rail));
    }
    return why == SND_OK ? nr_rail_5v_why() : NULL;
}

const char *nr_rail_5v_why(void)
{
    const unsigned k = servo_node_target();
    const uint16_t mv = srvn_screen_view()->f.rail_mv;
    const uint16_t d = mv > SNR_RAIL_MV ? (uint16_t)(mv - SNR_RAIL_MV)
                                        : (uint16_t)(SNR_RAIL_MV - mv);
    if (d <= SNR_RAIL_TOL_MV) {
        return NULL;
    }
    port_ref_t r;
    char name[32] = "";
    if (port_ref_node(k, &r)) {
        (void)port_ref_compact(&r, name, sizeof(name));
    }
    snprintf(nr.rail, sizeof(nr.rail), TR(SNR_RAIL_5V), name);
    return nr.rail;
}

nr_row_t nr_row(const char *why)
{
    if (why == NULL || !nr_on()) {
        return NR_ROW_NONE;
    }
    if (why == nr.port) {
        return NR_ROW_PORT;
    }
    if (why == nr.meter) {
        return NR_ROW_METER;
    }
    if (why == nr.rail) {
        return NR_ROW_RAIL;
    }
    return why == nr.prog ? NR_ROW_PROG : NR_ROW_NONE;
}

const char *nr_prog_why(void)
{
    /* The run's own ARM: from its sequence on, the node and the bench
     * ARMED or arming are the run's, not a refusal.  STOP and every other
     * refusal stand. */
    const uint8_t st = prog_node_code();
    if (servo_node_runs_scope()
        && (st == RIO_PROG_NODE_ARMED || st == RIO_PROG_LOCAL_ARMED)) {
        return NULL;
    }
    const char *why = prog_node_why();
    if (why == NULL && lim_family_now() == SERVO_LIMRUN_FAM_HITEC_C) {
        why = prog_node_classic_why();
    }
    if (why != NULL) {
        nr.prog = why;
    }
    return why;
}

void nr_port_line(unsigned k, char *out, size_t on)
{
    /* Board 4: S<k> on its GPIO (rsn9_pins.h). */
    static const uint8_t k_gpio[RSN9_OUT_COUNT] = RSN9_OUT_PINS_INIT;
    port_ref_t r;
    char name[32] = "";
    if (port_ref_node(k, &r)) {
        (void)port_ref_compact(&r, name, sizeof(name));
    }
    snprintf(out, on, "%s GPIO %u", name, (unsigned)k_gpio[k - 1u]);
}

void nr_run_lines(char *out, size_t on, char *meter, size_t mn,
                  uint16_t *shunt)
{
    const svs_told_t *told = svs_told();
    const unsigned k = servo_node_target();
    if (k == 0u) {
        (void)servo_target_line(out, on, told->drive_target, told->drive_pin,
                                told->drive_pwm, told->pins, told->pin_proto,
                                told->pins_known);
        if (meter != NULL) {
            (void)sensors_rows_meter(meter, mn);
        }
        if (shunt != NULL) {
            *shunt = settings_sensors_meter_dmohm();
        }
        return;
    }
    /* Its INA3221 0x40 to 0x42 by threes, CH1 to CH3, a 20mOhm shunt each
     * (rsn9_pins.h). */
    nr_port_line(k, out, on);
    port_ref_t r;
    char name[32] = "";
    if (port_ref_node(k, &r)) {
        (void)port_ref_compact(&r, name, sizeof(name));
    }
    if (meter != NULL) {
        snprintf(meter, mn, "%s 0x%02X CH%u", name,
                 (unsigned)(0x40u + (k - 1u) / 3u), (k - 1u) % 3u + 1u);
    }
    if (shunt != NULL) {
        *shunt = RSN9_SHUNT_DMOHM;
    }
}

void nr_report_gpio(char *out, size_t on)
{
    const svs_told_t *told = svs_told();
    char at[12], pin[16];
    if (servo_node_target() != 0u || told->drive_target < 1u
        || told->drive_target > LINK_PG_PORTS_MAX
        || !port_name_place(ui_board(), told->drive_pin, at, sizeof(at))) {
        return;
    }
    const size_t n = strlen(out);
    const int k = snprintf(pin, sizeof(pin), ", GPIO %u",
                           (unsigned)told->drive_pin);
    if (n + (size_t)k < on) {
        memcpy(out + n, pin, (size_t)k + 1u);
    }
}

uint16_t nr_rate_hz(uint16_t local_hz)
{
    snd_chan_t c;
    const unsigned k = servo_node_target();
    if (k == 0u || servo_node_runs_chan(k, &c) != SND_OK || c.rate_hz == 0u) {
        return local_hz;
    }
    return c.rate_hz;               /* the programming port runs its own */
}

bool nr_value(nr_row_t row, char *b, size_t n)
{
    const unsigned k = servo_node_target();
    if (k == 0u) {
        return false;
    }
    port_ref_t r;
    char name[32] = "";
    if (port_ref_node(k, &r)) {
        (void)port_ref_compact(&r, name, sizeof(name));
    }
    const srv_view_t *v = srvn_screen_view();
    switch (row) {
    case NR_ROW_METER:
        snprintf(b, n, "%s", name);
        return true;
    case NR_ROW_RAIL:
        if (v->f.rail_mv != 0u) {
            snprintf(b, n, "%u.%02uV", (unsigned)(v->f.rail_mv / 1000u),
                     (unsigned)(v->f.rail_mv % 1000u / 10u));
        } else {
            snprintf(b, n, "--");
        }
        return true;
    default:
        snprintf(b, n, "--");
        return true;
    }
}
