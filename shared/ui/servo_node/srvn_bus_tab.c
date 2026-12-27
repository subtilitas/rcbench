/**
 * @file
 * @brief SERVO NODE's BUS tab (srvn_int.h): the rows' inputs, the touches,
 *        READ ALL 9 (srvn_bus.h) through the KST and HITEC programmers'
 *        run seams (kst_panel.h, hitec_panel_run.h), and the foot row that
 *        opens a programmer on the selected port.  Also the dispatch of the
 *        tab parts past CHANNELS' to TEST's or BUS's own.
 *
 * The foot row's KST and HITEC set SERVO's target to `NODE S<k>` and open
 * SERVO > KST or SERVO > HITEC; ESC WIRE and YGE set their page's node
 * port and open MOTOR & ESC > PROGRAM's page.  Each programmer's CONNECT
 * keeps its own 2s hold there, and its READY card's NODE RAIL row.
 *
 * READ ALL 9 is a 2s hold.  With a node port on it opens the question
 * first (`READ ALL 9 AT 5.00V SWITCHES S1, S2 OFF`, CANCEL, HOLD 2s: READ
 * ALL 9), since one port is on at a time.  While it runs the button is
 * LEAVE, which acts on the press.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

#include "esc_wire_node.h"
#include "esc_wire_panel.h"
#include "hitec_panel.h"
#include "hitec_panel_run.h"
#include "hitec_reg.h"
#include "kst_panel.h"
#include "kst_reg.h"
#include "link_pages_prog.h"
#include "motor_screen.h"
#include "out_bind.h"
#include "port_ref.h"
#include "prog_choice.h"
#include "prog_node.h"
#include "rio_prog.h"
#include "servo_node_target.h"
#include "settings.h"
#include "srvn_bus.h"
#include "yge_panel.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

/** @brief The tab's state, the frame task's. */
static struct {
    snb_t      run;       /**< READ ALL 9 */
    bool       ready;     /**< run's io set */
    int        sel;       /**< the selected row, 0 to 8 */
    bool       ask;       /**< the question is open */
    rio_snap_t snap;      /**< the snapshot last handed in */
    bool       snap_any;  /**< snap holds one */
    uint32_t   snap_ms;   /**< the clock it came at */
    uint32_t   ends;      /**< run.ends last told */
    bool       restore;   /**< SERVO's target owed back */
    int        target0;   /**< what it goes back to */
} bs;  /**< BUS's state */

/* ------------------------------------------------------------- the seams */

/**
 * @brief SERVO's target to `NODE S<k>`.
 * @param ctx not used
 * @param k the node port, 1 to 9
 * @return false when it is refused
 */
static bool io_pick(void *ctx, unsigned k)
{
    (void)ctx;
    return servo_node_target_pick(k, prog_choice_locked());
}

/**
 * @brief The programmer's feed names S<k>'s pin and the model is in PWM.
 * @param ctx not used
 * @param fam the programmer, snb_fam_t
 * @param k the node port, 1 to 9
 * @return true once CONNECT would act on that port
 */
static bool io_settled(void *ctx, unsigned fam, unsigned k)
{
    (void)ctx;
    const uint8_t gpio = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, k);
    if (fam == (unsigned)SNB_FAM_HITEC) {
        const hitec_prog_t *h = hitec_panel_model();
        return hitec_panel_run_ready() && hitec_prog_on_port(h) && hitec_prog_pin(h) == gpio;
    }
    const kst_prog_feed_t *f = &kst_panel_model()->f;
    const uint8_t t = f->target;
    return kst_panel_run_ready() && t != 0u && t <= LINK_PG_PORTS_MAX
           && (f->port_pin_known & (1u << (t - 1u))) != 0u && f->port_pin[t - 1u] == gpio;
}

/**
 * @brief Why CONNECT on the node's port is refused now: prog_node_why().
 * @param ctx not used
 * @return the reason, a line; NULL when it is taken
 */
static const char *io_why(void *ctx)
{
    (void)ctx;
    return prog_node_why();
}

/**
 * @brief The refusal may pass: the node half reads no current snapshot,
 *         which the next pass after a session renews.
 * @param ctx not used
 * @return true when waiting is enough
 */
static bool io_passing(void *ctx)
{
    (void)ctx;
    return prog_node_code() == (uint8_t)RIO_PROG_NO_SNAP;
}

/**
 * @brief A run's CONNECT at the programming voltage and current the
 *        settings hold now, read and held to a standard servo's before each
 *        CONNECT (kst_panel_run_options()): KST and HITEC D take the same
 *        values, the ones the question named, whether a programmer's page
 *        was ever opened or not.
 * @param ctx not used
 * @param fam the programmer, snb_fam_t
 * @return false when the programmer refused it
 */
static bool io_connect(void *ctx, unsigned fam)
{
    (void)ctx;
    uint16_t mv = 0u, ma = 0u;
    kst_panel_run_options(&mv, &ma);
    /* The scan asks whether a servo is there: a port without one is its
     * answer, NO SERVO, and no error that ends the ports after it. */
    bool taken;
    if (fam == (unsigned)SNB_FAM_HITEC) {
        hitec_panel_run_begin();
        hitec_panel_run_probe(true);
        taken = hitec_panel_run_connect((uint8_t)HITEC_D, true, mv, ma) == HITEC_PROG_MSG_NONE;
        hitec_panel_run_probe(false);
        return taken;
    }
    kst_panel_run_begin();
    kst_panel_run_probe(true);
    taken = kst_panel_run_connect(true, mv, ma) == KST_PROG_MSG_NONE;
    kst_panel_run_probe(false);
    return taken;
}

/**
 * @brief The step's end; kst_panel_run_t and hitec_panel_run_t count as
 *         snb_poll_t.
 * @param ctx not used
 * @param fam the programmer, snb_fam_t
 * @return an snb_poll_t value; an end is told once
 */
static uint8_t io_poll(void *ctx, unsigned fam)
{
    (void)ctx;
    return fam == (unsigned)SNB_FAM_HITEC ? (uint8_t)hitec_panel_run_poll()
                                          : (uint8_t)kst_panel_run_poll();
}

/**
 * @brief Whether the last CONNECT ended because no servo answered.
 * @param ctx not used
 * @param fam the programmer, snb_fam_t
 * @return true when the last CONNECT ended because no servo answered
 */
static bool io_no_servo(void *ctx, unsigned fam)
{
    (void)ctx;
    return fam == (unsigned)SNB_FAM_HITEC ? hitec_panel_run_no_servo() : kst_panel_run_no_servo();
}

/**
 * @brief The servo read: `KST V8`, `HITEC D485HW`.
 * @param ctx not used
 * @param fam the programmer, snb_fam_t
 * @param out receives the name
 * @param n its size, bytes
 */
static void io_ident(void *ctx, unsigned fam, char *out, size_t n)
{
    (void)ctx;
    if (fam == (unsigned)SNB_FAM_HITEC) {
        const hitec_model_t *m = hitec_prog_model(hitec_panel_model());
        const char *name = m != NULL ? hitec_model_name(m->model) : "";
        snprintf(out, n, "HITEC %s", name);
        return;
    }
    snprintf(out, n, "KST %s", kst_type_name(kst_type(kst_prog_servo(kst_panel_model()))));
}

/**
 * @brief LEAVE asked of the programmer that holds the servo.
 * @param ctx not used
 * @param fam the programmer, snb_fam_t
 * @return false when it is refused, or HITEC holds no servo
 */
static bool io_leave(void *ctx, unsigned fam)
{
    (void)ctx;
    if (fam == (unsigned)SNB_FAM_HITEC) {
        return hitec_prog_state(hitec_panel_model()) == HITEC_PROG_HELD
               && hitec_panel_run_leave() == HITEC_PROG_MSG_NONE;
    }
    return kst_panel_run_leave() == KST_PROG_MSG_NONE;
}

/**
 * @brief An operation on its way aborted.
 * @param ctx not used
 * @param fam the programmer, snb_fam_t
 */
static void io_abort(void *ctx, unsigned fam)
{
    (void)ctx;
    if (fam == (unsigned)SNB_FAM_HITEC) {
        hitec_prog_abort(hitec_panel_model());
    } else {
        kst_prog_abort(kst_panel_model());
    }
}

/**
 * @brief The run is over for a programmer.
 * @param ctx not used
 * @param fam the programmer, snb_fam_t
 */
static void io_end(void *ctx, unsigned fam)
{
    (void)ctx;
    if (fam == (unsigned)SNB_FAM_HITEC) {
        hitec_panel_run_end();
    } else {
        kst_panel_run_end();
    }
}

/**
 * @brief The OFF of node ports, as the screen's own.
 * @param ctx not used
 * @param mask the ports, bit 0 for S1
 */
static void io_ports_off(void *ctx, uint16_t mask)
{
    (void)ctx;
    sn_ask(SRVN_REQ_PORT, 0u, mask, 0u);
}

/**
 * @brief SERVO's target owed back; put back once no session holds it.
 * @param ctx not used
 * @param target what SERVO's target was before the run
 */
static void io_target(void *ctx, int target)
{
    (void)ctx;
    bs.restore = true;
    bs.target0 = target;
}

/** @brief The run, its io set once.  @return The run, never NULL. */
static snb_t *run(void)
{
    if (!bs.ready) {
        const snb_io_t io = {
            io_pick, io_settled, io_why, io_passing, io_connect, io_poll, io_no_servo,
            io_ident, io_leave, io_abort, io_end, io_ports_off, io_target, NULL,
        };
        snb_init(&bs.run, &io);
        bs.ready = true;
    }
    return &bs.run;
}

/* ------------------------------------------------------------ the inputs */

void srvn_bus_set_snap(const rio_snap_t *snap, uint32_t now_ms)
{
    bs.snap_any = snap != NULL;
    if (snap != NULL) {
        bs.snap = *snap;
    }
    bs.snap_ms = now_ms;
}

/**
 * @brief Whether the snapshot is current: a pass completed on this link
 *        younger than RIO_SNAP_STALE_MS, OUTPUTS, CHAN_CFG and PROG read.
 * @return true when the snapshot is current.
 */
static bool snap_fresh(void)
{
    const rio_snap_t *s = &bs.snap;
    return bs.snap_any && s->complete && s->have_out && s->have_cfg && s->have_prog
           && (uint32_t)(bs.snap_ms - s->at_ms) < RIO_SNAP_STALE_MS;
}

void sn_bus_in(snb_in_t *in, const srv_view_t *v)
{
    memset(in, 0, sizeof(*in));
    in->v = v;
    in->snap = &bs.snap;
    /* A session holds the tunnel, so no snapshot pass runs while READ ALL
     * 9 reads: it goes on with the one it started on. */
    in->snap_ok = snap_fresh() || (snb_running(&bs.run) && bs.snap_any && bs.snap.complete);
    const unsigned k = prog_node_k();
    if (k != 0u && kst_panel_holds_port()) {
        in->sess_k = k;
        in->sess_wire = (uint8_t)SNB_WIRE_KST;
    } else if (k != 0u && hitec_panel_holds_port()) {
        in->sess_k = k;
        in->sess_wire = (uint8_t)SNB_WIRE_HITEC;
    } else if (esc_wire_node_held(false)) {
        in->sess_k = esc_wire_node_k(false);
        in->sess_wire = (uint8_t)SNB_WIRE_ESC;
    } else if (esc_wire_node_held(true)) {
        in->sess_k = esc_wire_node_k(true);
        in->sess_wire = (uint8_t)SNB_WIRE_YGE;
    }
}

const snb_t *sn_bus_run(void) { return run(); }

bool srvn_screen_read_all_on(void) { return snb_running(run()); }

int sn_bus_sel(void) { return bs.sel; }

bool sn_bus_asking(void) { return bs.ask; }

/* ------------------------------------------------------------ the gates */

/**
 * @brief Why READ ALL 9 does not start now.
 * @param buf Receives the line.  @param n Its size.
 * @return buf, or NULL when it starts.
 */
static const char *read_why(char *buf, size_t n)
{
    const srv_view_t *v = &sn.view;
    const char *who = TR(SNB_READ_ALL);
    const ui_bench_status_t *st = ui_router_status();
    if (!srvn_up(v)) {
        return srvn_why_text(srvn_src_why(v), 0u, v, buf, n);
    }
    if (v->off_late != 0u) {
        snprintf(buf, n, TR(PNP_WHY_OFF_LATE), who);
    } else if (v->stopped || st->stop_latched) {
        snprintf(buf, n, TR(PNP_WHY_STOPPED), who);
    } else if (v->f.board != (uint8_t)OUTBIND_BOARD_RSN9) {
        snprintf(buf, n, TR(PREF_NOT_BOARD), who, (unsigned)v->f.board);
    } else if (st->armed) {
        snprintf(buf, n, TR(PNP_WHY_ARMED), who);
    } else if (srvn_armed(v) || srvn_asking(v)) {
        snprintf(buf, n, TR(PNP_WHY_NODE_ARMED), who);
    } else if (srvn_screen_test_busy()) {
        snprintf(buf, n, TR(SNB_WHY_TEST), who);
    } else if (!snap_fresh()) {
        snprintf(buf, n, TR(PNP_WHY_SNAP), who);
    } else if (kst_panel_holds_port() || hitec_panel_holds_port() || esc_wire_node_held(false)
               || esc_wire_node_held(true) || !kst_panel_run_ready()
               || !hitec_panel_run_ready()) {
        snprintf(buf, n, TR(SNB_WHY_BUSY), who);
    } else if (prog_choice_locked() || settings_held(SET_SERVO_TARGET)) {
        snprintf(buf, n, TR(SNB_WHY_LOCKED), who);
    } else if (!v->pw_fresh) {
        snprintf(buf, n, TR(SNB_WHY_NO_RAIL), who);
    } else {
        return NULL;
    }
    return buf;
}

/** @brief The node ports that read on.  @return Bit k - 1 for S<k>. */
static uint16_t ports_on(void)
{
    return srvn_up(&sn.view) ? (uint16_t)(sn.view.f.port_on & SNB_ALL) : 0u;
}

const char *sn_bus_ask_line(char *buf, size_t n)
{
    char ports[48];
    const uint16_t mv = kst_panel_run_mv();
    snprintf(buf, n, TR(PNP_ASK), TR(SNB_READ_ALL), (unsigned)(mv / 1000u),
             (unsigned)(mv % 1000u / 10u), srvn_ranges(ports_on(), ports, sizeof(ports)));
    return buf;
}

/* ------------------------------------------------------------ the parts */

/** @brief Whether a BUS part is on the glass.  @param p The part.
 *  @return true when a BUS part is on the glass. */
static bool sn_bus_shown(srvn_part_t p)
{
    if (bs.ask) {
        return p == SRVN_P_B_CANCEL || p == SRVN_P_B_GO;
    }
    return p == SRVN_P_B_ROW || p == SRVN_P_B_PROG || p == SRVN_P_B_READ;
}

/** @brief How many of a BUS part.  @param p The part.  @return Its count. */
static int sn_bus_count(srvn_part_t p)
{
    return p == SRVN_P_B_ROW ? (int)SNB_PORTS : p == SRVN_P_B_PROG ? 4 : 1;
}

/** @brief Whether a BUS part acts on the press: LEAVE while READ ALL 9 runs.  @param p The part.  @param k Its index.
 *  @return true when a BUS part acts on the press. */
static bool sn_bus_is_off(srvn_part_t p, int k)
{
    (void)k;
    return p == SRVN_P_B_READ && sn.tab == SRVN_TAB_BUS && !bs.ask && snb_running(&bs.run);
}

/** @brief Whether a BUS part is a 2s hold: READ ALL 9 with no port on, the question's.  @param p The part.  @param k Its index.
 *  @return true when a BUS part is a 2s hold. */
static bool sn_bus_is_hold(srvn_part_t p, int k)
{
    (void)k;
    return p == SRVN_P_B_GO
           || (p == SRVN_P_B_READ && !snb_running(&bs.run) && ports_on() == 0u);
}

/**
 * @brief Why a part is refused: its line, or NULL.
 * @param p The part.  @param k Its index.
 * @param buf Receives the line.  @param n Its size.
 * @return buf or NULL.
 */
static const char *part_why(srvn_part_t p, int k, char *buf, size_t n)
{
    (void)k;
    if (p == SRVN_P_B_ROW || p == SRVN_P_B_CANCEL) {
        return NULL;
    }
    if (snb_running(&bs.run)) {
        snprintf(buf, n, "%s", TR(SNB_WHY_RUNNING));
        return buf;
    }
    return p == SRVN_P_B_READ || p == SRVN_P_B_GO ? read_why(buf, n) : NULL;
}

/** @brief Whether a BUS part takes its press.  @param p The part.  @param k Its index.  @return SRVN_WHY_OK, else SRVN_WHY_NO_STATE. */
static srvn_why_t sn_bus_why(srvn_part_t p, int k)
{
    char t[96];
    return part_why(p, k, t, sizeof(t)) == NULL ? SRVN_WHY_OK : SRVN_WHY_NO_STATE;
}

/** @brief A refused BUS part's reason in the band.  @param p The part.  @param k Its index. */
static void sn_bus_refused(srvn_part_t p, int k)
{
    char t[96];
    if (part_why(p, k, t, sizeof(t)) != NULL) {
        ui_action_refused(t);
    }
}

/** @brief The hint of a hold released early.  @param p The part.  @return The text's id. */
static int sn_bus_hint(srvn_part_t p)
{
    (void)p;
    return TX_SNB_HINT_READ;
}

/** @brief LEAVE on its press: READ ALL 9 ends.  @param p The part.  @param k Its index. */
static void sn_bus_off(srvn_part_t p, int k)
{
    (void)p;
    (void)k;
    snb_leave(&bs.run, (uint8_t)SNB_END_LEFT);
}

/** @brief READ ALL 9's hold fired: it starts.  @param p The part.  @param k Its index. */
static void sn_bus_hold(srvn_part_t p, int k)
{
    (void)p;
    (void)k;
    bs.ask = false;
    (void)snb_start(run(), settings_get_int(SET_SERVO_TARGET), ports_on(), sn.view_ms);
}

/**
 * @brief A programmer of the foot row on the selected port.
 * @param i 0 KST, 1 HITEC, 2 ESC WIRE, 3 YGE.
 */
static void open_prog(int i)
{
    const unsigned k = (unsigned)bs.sel + 1u;
    char t[96], name[32];
    (void)esc_wire_node_name(k, name, sizeof(name));
    if (i < 2) {
        if (!servo_node_target_pick(k, prog_choice_locked())) {
            if (!servo_node_target_refusal(k, t, sizeof(t))) {
                snprintf(t, sizeof(t), TR(SNB_WHY_LOCKED), name);
            }
            ui_action_refused(t);
            return;
        }
        ui_router_goto(i == 0 ? SCREEN_SERVO_KST : SCREEN_SERVO_HITEC);
        return;
    }
    const bool yge = i == 3;
    if ((esc_wire_node_offered(yge) & (1u << (k - 1u))) == 0u) {
        snprintf(t, sizeof(t), TR(SNB_NOT_OFFERED), name, yge ? "YGE" : "ESC WIRE");
        ui_action_refused(t);
        return;
    }
    esc_wire_node_pick(yge, k);
    ui_router_goto(SCREEN_MOTOR);
    if (!motor_screen_open_program(yge ? &yge_pages : &esc_wire_pages)) {
        snprintf(t, sizeof(t), TR(SNB_NOT_OFFERED), name, yge ? "YGE" : "ESC WIRE");
        ui_action_refused(t);
    }
}

/** @brief A BUS part's tap.  @param p The part.  @param k Its index. */
static void sn_bus_tap(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_B_ROW:
        bs.sel = k;
        break;
    case SRVN_P_B_PROG:
        open_prog(k);
        break;
    case SRVN_P_B_READ:
        bs.ask = true;   /* a tap only while a port is on: the question */
        break;
    default:             /* SRVN_P_B_CANCEL */
        bs.ask = false;
        break;
    }
}

/* ------------------------------------------------------------- the frame */

/**
 * @brief The band's line for an end of READ ALL 9.
 * @param r The run.
 */
static void tell_end(const snb_t *r)
{
    char t[128];
    unsigned nread = 0u, nskip = 0u;
    snb_counts(r, &nread, &nskip);
    switch (r->end) {
    case SNB_END_DONE:
        snprintf(t, sizeof(t), TR(SNB_END_DONE), nread, nskip);
        ui_router_set_notice(t);
        break;
    case SNB_END_LEFT:
        snprintf(t, sizeof(t), TR(SNB_END_LEFT), (unsigned)r->end_k);
        ui_router_set_notice(t);
        break;
    case SNB_END_STOP:
        ui_router_set_alert(TR(SNB_END_STOP));
        break;
    case SNB_END_LINK:
        ui_router_set_alert(TR(SNB_END_LINK));
        break;
    case SNB_END_OFF_LATE:
        snprintf(t, sizeof(t), TR(SNB_END_OFF_LATE), (unsigned)r->end_k);
        ui_router_set_alert(t);
        break;
    case SNB_END_STEP_LATE:
        snprintf(t, sizeof(t), TR(SNB_END_STEP_LATE), (unsigned)r->end_k);
        ui_router_set_alert(t);
        break;
    case SNB_END_SECOND:
        ui_router_set_alert(TR(SNB_END_SECOND));
        break;
    default:            /* SNB_END_SCREEN: the screen is gone */
        break;
    }
}

/** @brief A frame: READ ALL 9's step, its end in the band, SERVO's target put back.  @param v The view.  @param now_ms The clock, ms. */
static void sn_bus_view(const srv_view_t *v, uint32_t now_ms)
{
    snb_t *r = run();
    if (snb_running(r) && !srvn_screen_open()) {
        snb_leave(r, (uint8_t)SNB_END_SCREEN);
    }
    snb_in_t in;
    sn_bus_in(&in, v);
    snb_step(r, &in, now_ms);
    if (r->ends != bs.ends) {
        bs.ends = r->ends;
        tell_end(r);
        srvn_screen_invalidate();
    }
    if (snb_running(r) || bs.ask) {
        srvn_screen_invalidate();
    }
    if (bs.restore && !snb_running(r) && !settings_held(SET_SERVO_TARGET)) {
        bs.restore = false;
        if (settings_get_int(SET_SERVO_TARGET) != bs.target0) {
            settings_set(SET_SERVO_TARGET, (float)bs.target0);
            settings_request_save();
        }
    }
}

/** @brief BUS at the start. */
static void sn_bus_reset(void)
{
    memset(&bs, 0, sizeof(bs));
}

/** @brief SERVO NODE left: the question closes, READ ALL 9 ends. */
static void sn_bus_leave(void)
{
    bs.ask = false;
    snb_leave(run(), (uint8_t)SNB_END_SCREEN);
}

/** @brief The home tag closes the question.  @return true when it did. */
static bool sn_bus_back(void)
{
    if (!bs.ask) {
        return false;
    }
    bs.ask = false;
    return true;
}

/* ------------------------------------------------ TEST's and BUS's parts */

/**
 * @brief Whether a part is BUS's.
 * @param p The part.  @return true when a part is BUS's.
 */
static bool bus_part(srvn_part_t p)
{
    return p >= SRVN_P_B_ROW && p <= SRVN_P_B_GO;
}

bool sn_ext_shown(srvn_part_t p)
{
    return sn.tab == SRVN_TAB_BUS ? sn_bus_shown(p) : sn_test_shown(p);
}

int sn_ext_count(srvn_part_t p)
{
    return bus_part(p) ? sn_bus_count(p) : sn_test_count(p);
}

gfx_rect_t sn_ext_rect(srvn_part_t p, int k)
{
    return bus_part(p) ? sn_bus_rect(p, k) : sn_test_rect(p, k);
}

bool sn_ext_is_off(srvn_part_t p, int k)
{
    return bus_part(p) ? sn_bus_is_off(p, k) : sn_test_is_off(p, k);
}

bool sn_ext_is_hold(srvn_part_t p, int k)
{
    return bus_part(p) ? sn_bus_is_hold(p, k) : sn_test_is_hold(p, k);
}

/**
 * @brief Whether TEST's START is held back by READ ALL 9: both switch the
 *        node's rail and ports, so neither starts while the other runs.
 * @param p The part.  @return true for START while the scan runs.
 */
static bool test_start_held(srvn_part_t p)
{
    return p == SRVN_P_T_RUN && !srvn_screen_test_busy() && snb_running(&bs.run);
}

srvn_why_t sn_ext_why(srvn_part_t p, int k)
{
    if (test_start_held(p)) {
        return SRVN_WHY_NO_STATE;
    }
    return bus_part(p) ? sn_bus_why(p, k) : sn_test_why(p, k);
}

void sn_ext_refused(srvn_part_t p, int k)
{
    if (test_start_held(p)) {
        ui_action_refused(TR(SNB_TEST_HELD));
    } else if (bus_part(p)) {
        sn_bus_refused(p, k);
    } else {
        sn_test_refused(p, k);
    }
}

int sn_ext_hint(srvn_part_t p)
{
    return bus_part(p) ? sn_bus_hint(p) : sn_test_hint(p);
}

void sn_ext_off(srvn_part_t p, int k)
{
    if (bus_part(p)) {
        sn_bus_off(p, k);
    } else {
        sn_test_off(p, k);
    }
}

void sn_ext_hold(srvn_part_t p, int k)
{
    if (test_start_held(p)) {
        return;              /* the hold's last frame met the scan */
    }
    if (bus_part(p)) {
        sn_bus_hold(p, k);
    } else {
        sn_test_hold(p, k);
    }
}

void sn_ext_tap(srvn_part_t p, int k)
{
    if (bus_part(p)) {
        sn_bus_tap(p, k);
    } else {
        sn_test_tap(p, k);
    }
}

void sn_ext_view(const srv_view_t *v, uint32_t now_ms)
{
    sn_test_view(v, now_ms);
    sn_bus_view(v, now_ms);
}

void sn_ext_reset(void)
{
    sn_test_reset();
    sn_bus_reset();
}

void sn_ext_leave(void)
{
    sn_test_leave();
    sn_bus_leave();
}

void sn_ext_user_off(srvn_part_t p)
{
    if (p == SRVN_P_RAIL || p == SRVN_P_ALL_OFF || p == SRVN_P_PORT || p == SRVN_P_CH_PORT) {
        snb_leave(&bs.run, (uint8_t)SNB_END_LEFT);
    }
}

bool sn_ext_back(void)
{
    return sn_bus_back() || sn_test_back();
}

bool sn_ext_covered(void)
{
    return bs.ask || sn_test_covered();
}
