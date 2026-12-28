/**
 * @file
 * @brief A configuration's servo node port set up before its run and given
 *        back after it (servo_node_prep.h), for servo_run.c: what the
 *        preparation sees and asks, its words, and its ends as codes.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "ui_text.h"   /* before the theme, which has a UI_TEXT too */

#include "link_pages_control.h"
#include "link_pages_outputs.h"
#include "outputs_node.h"
#include "port_ref.h"
#include "prog_node.h"
#include "rio_prog.h"
#include "servo_limrun.h"
#include "servo_node_drive.h"
#include "servo_node_prep.h"
#include "servo_node_run.h"
#include "servo_node_target.h"
#include "servo_run.h"
#include "servo_run_test.h"
#include "settings.h"
#include "srvn_model.h"
#include "srvn_screen.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/** @brief The preparation, and what it is told once. */
static struct {
    snp_t       p;                /**< the steps */
    bool        ready;            /**< initialised */
    bool      (*keep)(void *ctx, const uint8_t *note, size_t n); /**< the
                                       flash */
    void       *ctx;              /**< its */
    uint32_t    errors;           /**< a rail or port that did not come on */
    char        line[128];        /**< srn_refusal()'s and srn_failure()'s */
    char        alert[128];       /**< the last error's, not told yet */
    char        owed[128];        /**< the owed note's */
    char        say[128];         /**< servo_run_node_say()'s */
    char        busy[128];        /**< srn_busy_why()'s */
    bool        again;            /**< a person asked for ACCEPT again */
    srv_go_t    go;               /**< the run by the hold here, run 0 none */
    uint16_t    go_last;          /**< the last number given */
    uint32_t    errs0;            /**< the view's node_errs at the start */
    bool        stopped0;         /**< the node stood STOPPED then, and since */
    bool        lost0;            /**< PANEL LOST, the same */
} sn; /**< the one instance */

/* ------------------------------------------------------------- the outlets */

/**
 * @brief A request to the node (snp_io_t).
 * @param ctx Not used.
 * @param kind What is asked.
 * @param on ON or OFF, or the source.
 * @param a The mask or the set point.
 * @param b srvn_req_t's b.
 */
static void out_ask(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                    uint16_t b)
{
    (void)ctx;
    srvn_screen_ask(kind, on, a, b);
}

/**
 * @brief A register write to its IOmcu (snp_io_t).
 * @param ctx Not used.
 * @param job The registers.
 * @return false when none is taken now.
 */
static bool out_write(void *ctx, rio_bind_job_t *job)
{
    (void)ctx;
    return outputs_node_post(job);
}

/**
 * @brief The note to the flash (snp_io_t).
 * @param ctx Not used.
 * @param note The bytes; NULL to erase.
 * @param n How many, 0 to erase.
 * @return whether the flash holds them.
 */
static bool out_keep(void *ctx, const uint8_t *note, size_t n)
{
    (void)ctx;
    return sn.keep != NULL && sn.keep(sn.ctx, note, n);
}

/**
 * @brief The preparation, set up once.
 * @return The preparation, never NULL.
 */
static snp_t *prep(void)
{
    if (!sn.ready) {
        const snp_io_t io = { out_ask, out_write, out_keep, NULL };
        snp_init(&sn.p, &io, NULL, 0u);
        sn.ready = true;
    }
    return &sn.p;
}

void servo_run_node_store(bool (*keep)(void *ctx, const uint8_t *note,
                                       size_t n),
                          void *ctx, const uint8_t *note, size_t n)
{
    const snp_io_t io = { out_ask, out_write, out_keep, NULL };
    sn.keep = keep;
    sn.ctx = ctx;
    snp_init(&sn.p, &io, note, n);
    sn.ready = true;
}

void servo_run_node_written(const rio_bind_res_t *res)
{
    snp_written(prep(), res);
}

/**
 * @brief What the preparation sees now.
 * @return The preparation's input for this pass.
 */
static snp_in_t in_now(void)
{
    const srv_view_t *v = srvn_screen_view();
    const snp_in_t in = {
        .v = v,
        .snap = servo_node_drive_snap(),
        .addr = settings_text(SET_TEXT_SNODE_ADDR),
        .stopped = v->stopped || ui_router_status()->stop_latched,
        .halted = srn_halt() != SERVO_RUN_C_NONE,
        .busy = prog_holds() || svs_seq_busy() || svs_run_going(SERVO_RUN_RAUTO)
                || svs_run_going(SERVO_RUN_LIMIT) || srvn_screen_test_busy(),
        .now_ms = test_now(),
    };
    return in;
}

/**
 * @brief What the configuration's run needs, and at which voltage.
 * @param c The configuration.
 * @param mv Receives the voltage.
 * @return A programming port or a slot.
 */
static snp_for_t need_of(const servo_run_cfg_t *c, uint16_t *mv)
{
    const bool test = c->kind == SERVO_RUN_TEST;
    *mv = (test && c->supply_mv != 0u) ? c->supply_mv
                                       : (uint16_t)SERVO_LIMRUN_SUPPLY_MV;
    return test ? SNP_FOR_SLOT : SNP_FOR_PORT;
}

/* --------------------------------------------------------------- the words */

/**
 * @brief What has the pin of port @p k on OUTPUTS, for a person.
 * @param k The port.
 * @return The name.
 */
static const char *driver_name(unsigned k)
{
    const rio_snap_t *snap = servo_node_drive_snap();
    const uint8_t gpio = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, k);
    for (unsigned i = 0u; snap != NULL && i < LINK_OUT_SLOTS_ALL; ++i) {
        const uint16_t *r = &snap->out[(size_t)i * LINK_OS_STRIDE];
        if (r[LINK_OS_PIN] != gpio) {
            continue;
        }
        switch (r[LINK_OS_DRIVER]) {
        case LINK_DRIVER_PPM:         return "PPM";
        case LINK_DRIVER_SBUS:        return "S.BUS";
        case LINK_DRIVER_DSHOT:
        case LINK_DRIVER_DSHOT_BIDIR: return "DSHOT";
        case LINK_DRIVER_PWM:         return "PWM";
        default:                      break;
        }
    }
    return "DSHOT";                     /* a programming port's */
}

/**
 * @brief @p why as a line for port @p k.
 * @param why The reason.
 * @param k The port.
 * @param mv The run's voltage.
 * @return sn.line
 */
static const char *line_of(snp_why_t why, unsigned k, uint16_t mv)
{
    char *b = sn.line;
    const size_t n = sizeof(sn.line);
    switch (why) {
    case SNP_OK:        return NULL;
    case SNP_NOT_READ:  snprintf(b, n, "%s", TR(SNP_W_NOT_READ)); break;
    case SNP_BOARD:     snprintf(b, n, "%s", TR(SNP_W_BOARD)); break;
    case SNP_THROTTLE:  snprintf(b, n, TR(SNP_W_THROTTLE), k,
                                 driver_name(k)); break;
    case SNP_OTHER_DRV: snprintf(b, n, TR(SNP_W_OTHER), k,
                                 driver_name(k)); break;
    case SNP_FED:       snprintf(b, n, TR(SNP_W_FED), k); break;
    case SNP_FULL:      snprintf(b, n, "%s", TR(SNP_W_FULL)); break;
    case SNP_OWED:      return servo_run_node_owed();
    case SNP_NOT_OFF:   snprintf(b, n, "%s", TR(SNP_W_NOT_OFF)); break;
    case SNP_NO_NOTE:   snprintf(b, n, TR(SNP_W_NO_NOTE), k); break;
    case SNP_NO_SOURCE: snprintf(b, n, TR(SNP_W_NO_SOURCE), k); break;
    case SNP_REFUSED:   snprintf(b, n, TR(SNP_W_REFUSED), k); break;
    case SNP_NO_VOLT:   snprintf(b, n, TR(SNP_W_NO_VOLT),
                                 (unsigned)(mv / 1000u),
                                 (unsigned)(mv % 1000u / 10u)); break;
    case SNP_NO_RAIL:   snprintf(b, n, "%s", TR(SNP_W_NO_RAIL)); break;
    case SNP_NO_PORT:   snprintf(b, n, TR(SNP_W_NO_PORT), k); break;
    case SNP_LINK:
    case SNP_TRIPPED:
    case SNP_STOPPED:
    default:
        snprintf(b, n, "%s", ui_servo_str(servo_test_abort_str(
                                 why == SNP_LINK    ? SERVO_TEST_AB_SNODE_LOST
                                 : why == SNP_TRIPPED
                                     ? snr_abort_of(SNR_END_TRIP)
                                     : SERVO_TEST_AB_STOP)));
        break;
    }
    return b;
}

const char *servo_run_node_owed(void)
{
    const snp_t *p = prep();
    if (p->bad) {
        return TR(PB_NODE_NOTE);
    }
    if (!snp_owed(p)) {
        return NULL;
    }
    const bool here = strcmp(p->note.addr,
                             settings_text(SET_TEXT_SNODE_ADDR)) == 0;
    char who[18];                   /* without the kind of address */
    snprintf(who, sizeof(who), "%.17s", p->note.addr);
    snprintf(sn.owed, sizeof(sn.owed), here ? TR(SNP_W_OWED) : TR(SNP_W_OWED_N),
             (unsigned)p->note.k, who);
    return sn.owed;
}

bool servo_run_node_here(void)
{
    const snp_t *p = prep();
    return snp_owed(p) && strcmp(p->note.addr,
                                 settings_text(SET_TEXT_SNODE_ADDR)) == 0;
}

unsigned servo_run_node_need(ui_screen_id_t shown)
{
    const unsigned k = servo_node_target();
    return (k == 0u && shown == SCREEN_PLANE && servo_run_node_owed() != NULL
            && servo_run_node_here())
               ? prep()->note.k : k;
}

void servo_run_node_leave(void)
{
    snp_leave(prep());
}

void servo_run_node_again(void)
{
    sn.again = true;
}

bool servo_run_node_take_again(void)
{
    const bool a = sn.again;
    sn.again = false;
    return a;
}

/** @brief A voltage in mV as the two arguments of "%u.%02uV". */
#define V_OF(mv) (unsigned)((mv) / 1000u), (unsigned)((mv) % 1000u / 10u)

const char *servo_run_node_say(void)
{
    snp_t *p = prep();
    const snp_say_t what = snp_take_say(p);
    const char *line = NULL;
    switch (what) {
    case SNP_SAY_BACK:    line = TR(SNP_S_BACK); break;
    case SNP_SAY_CHANGED: return TR(SNP_S_CHANGED);
    case SNP_SAY_STUCK:   return TR(SNP_S_STUCK);
    case SNP_SAY_MV_LEFT:
        snprintf(sn.say, sizeof(sn.say), TR(SNP_S_MV_LEFT),
                 (unsigned)p->say_k, V_OF(p->say_is), V_OF(p->say_was));
        line = sn.say;
        break;
    case SNP_SAY_MV_DOWN:
        snprintf(sn.say, sizeof(sn.say), TR(SNP_S_MV_DOWN),
                 (unsigned)p->say_k, V_OF(p->say_is), V_OF(p->say_was));
        line = sn.say;
        break;
    default:              return NULL;
    }
    if (p->say_off) {               /* it stood at PASS-THROUGH */
        if (what == SNP_SAY_BACK) {
            snprintf(sn.say, sizeof(sn.say), "%s", line);
        }
        const size_t at = strlen(sn.say);
        snprintf(&sn.say[at], sizeof(sn.say) - at, TR(SNP_S_OFF),
                 (unsigned)p->say_k);
        line = sn.say;
    }
    return line;
}

/** @brief A set point into the grant, once.  @param g It.  @param mv The
 *         set point, mV; 0 for none. */
static void go_mv(srv_go_t *g, uint16_t mv)
{
    unsigned i = 0u;
    while (i < RCNODE_GRANT_MVS && g->mv[i] != 0u && g->mv[i] != mv) {
        ++i;
    }
    if (i < RCNODE_GRANT_MVS && mv != 0u) {
        g->mv[i] = mv;
    }
}

void srn_halt_hold(void)
{
    const srv_view_t *v = srvn_screen_view();
    sn.errs0 = v->node_errs;
    sn.stopped0 = v->f.panel == RCNODE_SRV_STOPPED;
    sn.lost0 = v->f.panel == RCNODE_SRV_LOST;
}

servo_run_code_t srn_halt(void)
{
    const srv_view_t *v = srvn_screen_view();
    if (!v->fresh) {
        return SERVO_RUN_C_NONE;        /* the link's own end */
    }
    const bool lost = v->f.panel == RCNODE_SRV_LOST;
    sn.stopped0 = sn.stopped0 && v->f.panel == RCNODE_SRV_STOPPED;
    sn.lost0 = sn.lost0 && lost;
    if (srvn_stopped_there(v) && !sn.stopped0) {
        return SERVO_RUN_C_NODE_STOP;
    }
    if (v->stopped) {
        return SERVO_RUN_C_NONE;        /* the panel's */
    }
    return (lost && !sn.lost0) || v->node_errs != sn.errs0
               ? SERVO_RUN_C_NODE_ERROR : SERVO_RUN_C_NONE;
}

uint16_t servo_run_node_number(void)
{
    sn.go_last = (uint16_t)(sn.go_last == UINT16_MAX ? 1u : sn.go_last + 1u);
    return sn.go_last;
}

/** @brief The grant's number and port: a new one stands.  @param port 1 to 9. */
static void go_new(uint8_t port)
{
    sn.go.run = servo_run_node_number();
    sn.go.port = port;
    sn.go.roles = LINK_ARM_SURFACE;
}

/** @brief A set point SERVO's runs start on, as nr_rail_5v_why() reads the
 *         rail.  @param mv It, 0 while the node's is not read.
 *  @return true when @p mv is such a set point. */
static bool is_5v(uint16_t mv)
{
    return mv >= SNR_RAIL_MV - SNR_RAIL_TOL_MV
           && mv <= SNR_RAIL_MV + SNR_RAIL_TOL_MV;
}

bool srn_card_here(void)
{
    const unsigned k = servo_node_target();
    const servo_run_kind_t kind = servo_run_kind();
    if (servo_run_own() || k == 0u
        || (kind != SERVO_RUN_LIMIT && kind != SERVO_RUN_RAUTO)) {
        return false;
    }
    /* SERVO takes the node as a person left it, where a configuration sets it
     * up: what the node would refuse the grant or its ARM for goes by the
     * card. */
    const srv_view_t *v = srvn_screen_view();
    const uint16_t others = (uint16_t)(RCNODE_SPT_PORTS & ~(1u << (k - 1u)));
    return !v->fresh || (v->f.flags & RCNODE_SF_RUN_FREE) == 0u
           || (v->f.port_on & others) != 0u
           || !is_5v(srvn_set_mv(v));
}

/** @brief srn_go_begin() for LIMIT RUN and RUDDER AUTO of a SERVO screen. */
static void go_here(void)
{
    if (servo_node_target() == 0u || servo_run_kind() == SERVO_RUN_TEST
        || srn_card_here()
        || srvn_screen_view()->f.arm != RCNODE_SRV_SAFE) {
        return;     /* no card for TEST; else the node's; ARMED refuses START */
    }
    /* The programmer's sessions name 5.0V; the rail stands at its own. */
    go_mv(&sn.go, SNR_RAIL_MV);
    go_mv(&sn.go, srvn_set_mv(srvn_screen_view()));
    go_new((uint8_t)servo_node_target());
}

void srn_go_begin(void)
{
    const servo_run_cfg_t *c = svs_run_cfg();
    memset(&sn.go, 0, sizeof(sn.go));
    if (c == NULL) {
        go_here();
        return;
    }
    const srv_view_t *v = srvn_screen_view();
    if (!v->fresh || (v->f.flags & RCNODE_SF_RUN_FREE) == 0u || !c->node
        || c->port == 0u) {
        return;                         /* the node's own card, as before */
    }
    uint16_t mv = 0u;
    (void)need_of(c, &mv);
    go_mv(&sn.go, mv);
    if (c->kind == SERVO_RUN_TEST) {
        uint16_t steps[RCNODE_GRANT_MVS - 1u];
        const size_t n = srvn_screen_test_mvs(c->hv, steps, RCNODE_GRANT_MVS - 1u);
        for (size_t i = 0u; i < n; ++i) {
            go_mv(&sn.go, steps[i]);
        }
    }
    go_new(c->port);
}

void srn_go_follow(bool on)
{
    if (!on) {
        sn.go.run = 0u;
    }
}

void srn_go_word(void)
{
    ++sn.go.word;
}

bool servo_run_node_go(srv_go_t *out)
{
    if (out != NULL) {
        *out = sn.go;
    }
    return sn.go.run != 0u;
}

void servo_run_node_go_seed(uint16_t n)
{
    sn.go_last = n;
}

bool servo_run_node_card(void)
{
    const srv_view_t *v = srvn_screen_view();
    if (v->fresh && (v->f.flags & RCNODE_SF_RUN_FREE) != 0u) {
        return false;
    }
    /* An older node: TEST's ARM is one outside a run, a bond in APP MODE
     * takes it; every other run asks its card. */
    const uint16_t need = RCNODE_SF_BONDED | RCNODE_SF_APP_MODE;
    return servo_run_kind() != SERVO_RUN_TEST || !v->fresh
           || (v->f.flags & need) != need;
}

/* ----------------------------------------------------- servo_run.c's calls */

const char *srn_refusal(const servo_run_cfg_t *c)
{
    const snp_in_t in = in_now();
    uint16_t mv = 0u;
    const snp_for_t what = need_of(c, &mv);
    if (servo_run_node_owed() != NULL) {
        return servo_run_node_owed();
    }
    return line_of(snp_plan(&in, c->port, what, mv, NULL), c->port, mv);
}

const char *srn_begin(const servo_run_cfg_t *c)
{
    const snp_in_t in = in_now();
    uint16_t mv = 0u;
    const snp_for_t what = need_of(c, &mv);
    return line_of(snp_begin(prep(), &in, c->port, what, mv), c->port, mv);
}

void srn_end(bool stopped)
{
    const snp_in_t in = in_now();
    snp_end(prep(), &in, stopped ? SNP_STOPPED : SNP_OK);
}

void srn_service(void)
{
    snp_t *p = prep();
    const bool power = p->st == (uint8_t)SNP_RAIL
                       || p->st == (uint8_t)SNP_PORT;
    const snp_in_t in = in_now();
    if (srn_working()) {
        srn_go_word();
    }
    snp_step(p, &in);
    if (power && p->st == (uint8_t)SNP_END
        && (p->why == (uint8_t)SNP_NO_RAIL
            || p->why == (uint8_t)SNP_NO_PORT)) {
        ++sn.errors;
        const char *why = srn_failure();
        snprintf(sn.alert, sizeof(sn.alert), "%s", why != NULL ? why : "");
    }
}

bool srn_preparing(void)
{
    return snp_preparing(prep());
}

bool srn_ready(void)
{
    return prep()->st == (uint8_t)SNP_READY;
}

bool srn_working(void)
{
    return snp_working(prep());
}

/**
 * @brief The line of a port on its way back.
 * @param p The state.
 * @return sn.busy.
 */
static const char *busy_line(const snp_t *p)
{
    snprintf(sn.busy, sizeof(sn.busy), TR(SNP_W_BUSY), (unsigned)p->note.k);
    return sn.busy;
}

const char *srn_busy_why(void)
{
    const snp_t *p = prep();
    return (svs_run_cfg() != NULL || !snp_working(p)) ? NULL : busy_line(p);
}

const char *servo_run_node_returns(void)
{
    const snp_t *p = prep();
    return snp_returns(p) ? busy_line(p) : NULL;
}

bool srn_proven(void)
{
    return prep()->proven;
}

const char *srn_failure(void)
{
    const snp_t *p = prep();
    return line_of((snp_why_t)p->why, p->note.k, p->note.mv);
}

servo_run_code_t srn_code(bool by_person)
{
    switch ((snp_why_t)prep()->why) {
    case SNP_STOPPED: return by_person ? SERVO_RUN_C_STOP
                                       : SERVO_RUN_C_BENCH_STOP;
    case SNP_LINK:    return SERVO_RUN_C_NODE_LOST;
    case SNP_TRIPPED: return SERVO_RUN_C_NODE_TRIP;
    case SNP_NO_RAIL:
    case SNP_NO_PORT: return SERVO_RUN_C_NODE_RAIL;
    default:          return SERVO_RUN_C_NODE_PREP;
    }
}

bool srn_alert(char *buf, size_t n)
{
    if (sn.alert[0] == '\0') {
        return false;
    }
    snprintf(buf, n, TR(SNR_ALERT), sn.alert);
    sn.alert[0] = '\0';
    return true;
}

uint32_t srn_errors(void)
{
    return sn.errors;
}

void srn_phase(char *b, size_t n)
{
    const snp_t *p = prep();
    snprintf(b, n, p->st <= (uint8_t)SNP_READ ? TR(SNP_P_SET)
                                              : TR(SNP_P_POWER),
             (unsigned)p->note.k);
}

bool srn_mends(const char *why)
{
    const nr_row_t row = nr_row(why);
    return row == NR_ROW_PORT || row == NR_ROW_RAIL
           || (row == NR_ROW_PROG
               && (prog_node_code() == (uint8_t)RIO_PROG_NO_PORT_PIN
                   || prog_node_code() == (uint8_t)RIO_PROG_PORT_DSHOT))
           || (nr_on() && why == test_node_line());
}

bool srn_streams(void)
{
    const srv_view_t *v = srvn_screen_view();
    return v->link == (uint8_t)SRV_LINK_UP && v->fresh && v->win_fresh
           && (v->f.flags & RCNODE_SF_IOMCU) != 0u;
}

servo_run_code_t srn_row_cut(void)
{
    const srv_view_t *v = srvn_screen_view();
    const uint16_t need = RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED;
    const servo_run_code_t halt = srn_halt();
    if (halt != SERVO_RUN_C_NONE) {
        return halt;
    }
    return (!v->fresh || (v->f.flags & need) != need)
               ? SERVO_RUN_C_NODE_LOST : (servo_run_code_t)0;
}
