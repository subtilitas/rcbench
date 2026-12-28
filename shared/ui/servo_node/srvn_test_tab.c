/**
 * @file
 * @brief SERVO NODE's TEST tab (srvn_int.h): the run (srvn_test_run.h), the
 *        tab's choices, its touches, and the hand-overs to the panel: the
 *        BENCH commands, the card's lines and the run's errors.
 *
 * The choices live on the tab until a restart: CHANNELS (the default list
 * until one is picked: every port with a switch, no BEC, a SERVO PWM slot
 * that is no throttle), MOVE (ONE BY ONE + ALL), SAG LIMIT (0.50V) and HV
 * SERVO (OFF).  The steps, times and limits are SERVO > TEST's settings,
 * read at START.  A choice changes while no run goes.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

#include "card_tree.h"
#include "log_name.h"
#include "log_viewer_screen.h"
#include "servo_node_drive.h"
#include "settings.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"
#include "servo_active.h"
#include "servo_run_int.h"

/** @brief SAG LIMIT's values, mV; 0 is OFF. */
static const uint16_t k_sag[] = { 0u, 200u, 300u, 500u, 750u, 1000u };
/** @brief How many. */
#define SAGS ((int)(sizeof(k_sag) / sizeof(k_sag[0])))

/** @brief The lists TEST opens. */
typedef enum {
    TL_NONE = 0, /**< none */
    TL_CHANS,    /**< CHANNELS: S1 to S9 and DEFAULT */
    TL_MOVE,     /**< MOVE's three */
    TL_SAG,      /**< SAG LIMIT's values */
} tl_t;

/** @brief The tab's state, the frame task's. */
typedef struct {
    snt_t    run;        /**< the run */
    bool     ready;      /**< run's io set */
    uint16_t chans;      /**< the channels picked */
    bool     picked;     /**< chans holds a pick; else the default */
    uint8_t  move;       /**< snt_move_t */
    uint8_t  sag;        /**< an index of k_sag */
    bool     hv;         /**< HV SERVO */
    uint8_t  list;       /**< tl_t */
    int      steps_of;   /**< the channel whose steps show, -1 none */
    uint16_t cmd[RCNODE_SRV_CH]; /**< the commands owed */
    bool     cmd_due;    /**< they are */
    bool     busy;       /**< the logger holds a test's OPEN or END */
    char     dir[CARD_RUN_DIR_MAX]; /**< the last run's folder */
    char     name[SERVO_NAME_SIZE]; /**< its CSV, "" none */
    char     servo[SERVO_ID_SIZE]; /**< the servo whose folder takes its files,
                                        "" for the User log folder */
    unsigned mount;      /**< its mount */
    bool     have_view;  /**< view_ms holds a view's clock */
    uint32_t view_ms;    /**< the last view's clock */
} snt_tab_t;

/** @brief The tab (srvn_int.h). */
static snt_tab_t ts = { .sag = 3u, .steps_of = -1 };

/** @brief START holds taken since power-up; not reset with the screen. */
static uint32_t s_starts;

void sn_test_reset(void)
{
    memset(&ts, 0, sizeof(ts));
    ts.sag = 3u;
    ts.steps_of = -1;
}

/**
 * @brief The run's requests into the screen's queue.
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
    sn_ask(kind, on, a, b);
}

/**
 * @brief The run's commands into the mailbox.
 * @param ctx not used
 * @param cmd the commands, one for each of the RCNODE_SRV_CH channels; copied
 */
static void io_cmd(void *ctx, const uint16_t *cmd)
{
    (void)ctx;
    memcpy(ts.cmd, cmd, sizeof(ts.cmd));
    ts.cmd_due = true;
}

/** @brief The run, its io set once. @return The run, never NULL. */
static snt_t *run(void)
{
    if (!ts.ready) {
        const snt_io_t io = { io_ask, io_cmd, NULL };
        snt_init(&ts.run, &io);
        ts.ready = true;
    }
    return &ts.run;
}

/**
 * @brief The node ports a run can drive: a SERVO PWM slot that is no
 *        throttle, from the page tunnel's snapshot.
 * @return Bit k S<k+1>.
 */
static uint16_t drivable(void)
{
    uint16_t m = 0u;
    for (unsigned k = 1u; k <= RCNODE_SRV_CH; ++k) {
        if (servo_node_drive_chan(k, NULL) == SND_OK) {
            m |= (uint16_t)(1u << (k - 1u));
        }
    }
    return m;
}

/**
 * @brief The channels a run takes now.
 * @return Bit k channel k.
 */
static uint16_t chans_now(void)
{
    return ts.picked ? ts.chans : snt_default_chans(&sn.view, drivable());
}

/**
 * @brief A run's settings: the tab's choices and SERVO > TEST's.
 * @param c Receives them.
 */
static void cfg_now(snt_cfg_t *c)
{
    memset(c, 0, sizeof(*c));
    c->chans = chans_now();
    c->move = ts.move;
    c->sag_mv = k_sag[ts.sag < SAGS ? ts.sag : 3];
    const servo_run_cfg_t *own = svs_run_cfg();
    if (own != NULL && own->node_test.own) {
        c->move = own->node_test.move;      /* servo_run.h's caller's */
        c->sag_mv = own->node_test.sag_mv;
    }
    c->hv = ts.hv;
    static const struct { setting_id_t id; uint16_t mv; } k_steps[SNT_STEPS_MAX] = {
        { SET_SERVO_STEP_48, 4800u }, { SET_SERVO_STEP_60, 6000u },
        { SET_SERVO_STEP_74, 7400u }, { SET_SERVO_STEP_84, 8400u },
    };
    for (unsigned i = 0; i < SNT_STEPS_MAX; ++i) {
        if (settings_get_bool(k_steps[i].id)) {
            c->steps_mv[c->n_steps++] = k_steps[i].mv;
        }
    }
    c->settle_ms = (uint32_t)settings_get_int(SET_SERVO_SETTLE_MS);
    c->dwell_ms = (uint32_t)settings_get_int(SET_SERVO_DWELL_MS);
    c->range_pct = (uint8_t)settings_get_int(SET_SERVO_TEST_RANGE);
    c->brownout = settings_get_bool(SET_SERVO_BROWNOUT);
    c->bo_floor_mv = (uint16_t)(settings_get(SET_SERVO_BO_FLOOR) * 1000.0f + 0.5f);
    c->bo_step_mv = (uint16_t)(settings_get(SET_SERVO_BO_STEP) * 1000.0f + 0.5f);
    c->idle_max_ma = (uint16_t)(settings_get(SET_SERVO_IDLE_MAX) * 1000.0f + 0.5f);
    c->hold_max_ma = (uint16_t)(settings_get(SET_SERVO_HOLD_MAX) * 1000.0f + 0.5f);
    c->stall_ma = (uint16_t)(settings_get(SET_SERVO_STALL_A) * 1000.0f + 0.5f);
    c->files = settings_get_bool(SET_LOG_USER);
}

/* --------------------------------------------------------------- parts */

bool sn_test_shown(srvn_part_t p)
{
    if (ts.list != (uint8_t)TL_NONE) {
        /* An OFF beside the list acts on its press (sn_test_list_at()). */
        return p == SRVN_P_T_LIST || sn_test_is_off(p, 0);
    }
    if (p == SRVN_P_T_GRAPH || p == SRVN_P_T_REPORT) {
        return !snt_running(&ts.run) && ts.run.end != (uint8_t)SNT_END_NONE;
    }
    if (p == SRVN_P_T_ROW) {
        /* A row opens its steps; only the way back closes them. */
        return ts.steps_of < 0 && sn_test_steps();
    }
    return p >= SRVN_P_T_CHANS && p < SRVN_P_T_ROW;
}

bool sn_test_steps(void)
{
    for (unsigned k = 0; k < ts.run.n_steps; ++k) {
        if (ts.run.steps[k].run) {
            return true;
        }
    }
    return false;
}

int sn_test_count(srvn_part_t p)
{
    if (p == SRVN_P_T_ROW) {
        return (int)RCNODE_SRV_CH;
    }
    if (p == SRVN_P_T_LIST) {
        return ts.list == (uint8_t)TL_CHANS ? (int)RCNODE_SRV_CH + 1
               : ts.list == (uint8_t)TL_MOVE ? (int)SNT_MOVES
               : ts.list == (uint8_t)TL_SAG ? SAGS : 0;
    }
    return 1;
}

bool sn_test_is_off(srvn_part_t p, int k)
{
    (void)k;
    return sn.tab == SRVN_TAB_TEST
           && ((p == SRVN_P_T_RUN && snt_running(&ts.run))
               || (p == SRVN_P_T_HV && ts.hv && !snt_running(&ts.run)));
}

bool sn_test_is_hold(srvn_part_t p, int k)
{
    (void)k;
    return (p == SRVN_P_T_RUN && !snt_running(&ts.run)) || (p == SRVN_P_T_HV && !ts.hv);
}

/**
 * @brief Why START is refused now.
 * @param bad Receives the channel it names.
 * @return SNT_WHY_OK when it is taken.
 */
static snt_why_t start_why(unsigned *bad)
{
    snt_cfg_t c;
    cfg_now(&c);
    *bad = 0u;
    if (ts.busy) {
        return SNT_WHY_RUNNING;
    }
    const snt_why_t why = snt_why(&ts.run, &c, &sn.view, drivable(), bad);
    /* LOG's manual log ends first: a run writes no RSRV beside its NTEST. */
    return why == SNT_WHY_OK && sn.log.on ? SNT_WHY_LOG : why;
}

/** @brief Whose files the run that starts writes: the servo of a
 *         configuration of servo_run.h; the tab's own START has none. */
static void files_servo(void)
{
    const char *id = svs_run_cfg() != NULL ? servo_active_id() : NULL;
    (void)snprintf(ts.servo, sizeof(ts.servo), "%s", id != NULL ? id : "");
}

/** @brief The settings srvn_screen_test_keep() took, until the start that uses
 *         them. */
static struct {
    bool      on;    /**< there are some */
    snt_cfg_t cfg;   /**< they           */
} s_kept; /**< the one instance */

void srvn_screen_test_keep(void)
{
    cfg_now(&s_kept.cfg);
    s_kept.on = true;
}

uint8_t srvn_screen_test_steps(bool hv, uint16_t *mv, uint16_t bo[2])
{
    snt_cfg_t c;
    cfg_now(&c);
    c.hv = hv;
    return snt_plan(&c, mv, bo);
}

size_t srvn_screen_test_mvs(bool hv, uint16_t *mv, size_t n)
{
    snt_cfg_t c;
    cfg_now(&c);
    if (s_kept.on) {
        c = s_kept.cfg;             /* as the start takes them */
    }
    c.hv = hv;
    uint16_t steps[SNT_STEPS_MAX], bo[2];
    const uint8_t runs = snt_plan(&c, steps, bo);
    size_t k = 0u;
    while (k < runs && k < n) {
        mv[k] = steps[k];
        ++k;
    }
    if (bo[0] != 0u && k < n) {
        mv[k++] = bo[0];
    }
    return k;
}

const char *srvn_screen_test_port(unsigned k, bool hv, bool start, char *buf,
                                  size_t n)
{
    if (buf == NULL || n == 0u || k < 1u || k > RCNODE_SRV_CH) {
        return NULL;
    }
    snt_cfg_t c;
    cfg_now(&c);
    if (start) {
        if (s_kept.on && svs_run_cfg() != NULL) {
            c = s_kept.cfg;         /* those its hold was given for */
        }
        s_kept.on = false;
    }
    c.chans = (uint16_t)(1u << (k - 1u));
    c.hv = hv;
    unsigned bad = 0u;
    snt_why_t why = ts.busy ? SNT_WHY_RUNNING
                            : snt_why(run(), &c, &sn.view, drivable(), &bad);
    if (why == SNT_WHY_OK && sn.log.on) {
        why = SNT_WHY_LOG;
    }
    if (why == SNT_WHY_OK && start) {
        c.held = servo_run_node_number();   /* none under a run's grant */
        why = snt_start(run(), &c, &sn.view, drivable(), ts.view_ms);
    }
    if (why != SNT_WHY_OK) {
        return snt_why_text(why, bad, buf, n);
    }
    if (start) {
        /* The run shows on TEST with its one channel picked; its START
         * was SERVO > TEST's hold, stamped as this tab's. */
        if (!servo_run_own()) {
            /* A configuration of servo_run.h is not the person's choice:
             * HV SERVO above all does not stay on for the tab's next. */
            ts.chans = c.chans;
            ts.picked = true;
            ts.hv = hv;
            sn.tab = SRVN_TAB_TEST;
            sn.chan = -1;
        }
        ts.list = (uint8_t)TL_NONE;
        ts.name[0] = '\0';
        files_servo();
        ts.steps_of = -1;
        ++s_starts;
    }
    return NULL;
}

bool srvn_screen_test_sag_ok(uint16_t mv)
{
    for (int i = 0; i < SAGS; ++i) {
        if (k_sag[i] == mv) {
            return true;
        }
    }
    return false;
}

const char *srvn_screen_test_servo(void)
{
    return ts.servo;
}

void srvn_screen_ask(srvn_req_kind_t kind, uint8_t on, uint16_t a, uint16_t b)
{
    sn_ask(kind, on, a, b);
}

srvn_why_t sn_test_why(srvn_part_t p, int k)
{
    (void)k;
    unsigned bad = 0u;
    const bool idle = !snt_running(&ts.run);
    switch (p) {
    case SRVN_P_T_RUN:
        return start_why(&bad) == SNT_WHY_OK ? SRVN_WHY_OK : SRVN_WHY_NO_STATE;
    case SRVN_P_T_CHANS:
    case SRVN_P_T_MOVE:
    case SRVN_P_T_SAG:
    case SRVN_P_T_HV:
        return idle ? SRVN_WHY_OK : SRVN_WHY_NO_STATE;
    case SRVN_P_T_GRAPH:
    case SRVN_P_T_REPORT:
        return ts.name[0] != '\0' && !snt_files_busy(&ts.run) ? SRVN_WHY_OK
                                                              : SRVN_WHY_NO_STATE;
    default:
        return SRVN_WHY_OK;
    }
}

void sn_test_refused(srvn_part_t p, int k)
{
    (void)k;
    unsigned bad = 0u;
    if (p == SRVN_P_T_RUN) {
        char t[96];
        ui_action_refused(snt_why_text(start_why(&bad), bad, t, sizeof(t)));
    } else if (p == SRVN_P_T_GRAPH || p == SRVN_P_T_REPORT) {
        ui_action_refused(TR(SNT_NO_FILE));
    } else {
        ui_action_refused(TR(SNT_WHILE_RUN));
    }
}

int sn_test_hint(srvn_part_t p)
{
    return p == SRVN_P_T_HV ? TX_SNT_HINT_HV : TX_SNT_HINT_START;
}

void sn_test_off(srvn_part_t p, int k)
{
    (void)k;
    if (p == SRVN_P_T_RUN) {
        snt_abort(&ts.run, SNT_END_USER, ts.view_ms);
    } else if (p == SRVN_P_T_HV) {
        ts.hv = false;
    }
}

void sn_test_hold(srvn_part_t p, int k)
{
    (void)k;
    if (p == SRVN_P_T_HV) {
        ts.hv = true;
        return;
    }
    if (p != SRVN_P_T_RUN) {
        return;
    }
    snt_cfg_t c;
    cfg_now(&c);
    unsigned bad = 0u;
    snt_why_t why = start_why(&bad);
    if (why == SNT_WHY_OK) {
        c.held = servo_run_node_number();
        why = snt_start(run(), &c, &sn.view, drivable(), ts.view_ms);
    }
    if (why != SNT_WHY_OK) {
        char t[96];
        ui_action_refused(snt_why_text(why, bad, t, sizeof(t)));
        return;
    }
    ts.name[0] = '\0';
    files_servo();
    ts.steps_of = -1;
    svs_watch_tab_hold();
    ++s_starts;   /* the panel stamps the touch stream on it */
}

/**
 * @brief GRAPH or REPORT: the last run's file in LOGS or the text viewer.
 * @param report The report, not the CSV.
 */
static void open_file(bool report)
{
    char name[SERVO_NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s", ts.name);
    const size_t len = strlen(name);
    if (report && len > 4u) {
        (void)snprintf(name + len - 3u, sizeof(name) - (len - 3u), "%s",
                       name[len - 1u] == 'v' ? "txt" : "TXT");
    }
    log_viewer_tab_t tab = LOG_TAB_USER;
    (void)log_viewer_tab_of(ts.dir, &tab);
    if (log_viewer_show_in(tab, ts.dir, name, ts.mount) != LOG_SHOW_OPEN) {
        char t[96];
        snprintf(t, sizeof(t), TR(MO_LOG_MISSING), name);
        ui_action_refused(t);
        return;
    }
    if (!report) {
        ui_router_goto(SCREEN_LOGS);
    }
    log_viewer_back_leaves();
}

void sn_test_tap(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_T_CHANS:
        ts.list = (uint8_t)TL_CHANS;
        break;
    case SRVN_P_T_MOVE:
        ts.list = (uint8_t)TL_MOVE;
        break;
    case SRVN_P_T_SAG:
        ts.list = (uint8_t)TL_SAG;
        break;
    case SRVN_P_T_GRAPH:
    case SRVN_P_T_REPORT:
        open_file(p == SRVN_P_T_REPORT);
        break;
    case SRVN_P_T_ROW:
        ts.steps_of = k;
        break;
    case SRVN_P_T_LIST:
        if (ts.list == (uint8_t)TL_CHANS) {
            if (k >= (int)RCNODE_SRV_CH) {
                ts.picked = false;   /* DEFAULT */
            } else {
                ts.chans = (uint16_t)(chans_now() ^ (1u << k));
                ts.picked = true;
            }
            return;                  /* the list stays for the next */
        }
        if (ts.list == (uint8_t)TL_MOVE && k >= 0 && k < (int)SNT_MOVES) {
            ts.move = (uint8_t)k;
        } else if (ts.list == (uint8_t)TL_SAG && k >= 0 && k < SAGS) {
            ts.sag = (uint8_t)k;
        }
        ts.list = (uint8_t)TL_NONE;
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------- the run */

void sn_test_view(const srv_view_t *v, uint32_t now_ms)
{
    ts.view_ms = now_ms;
    ts.have_view = true;
    svs_run_watch();            /* before the run asks an ARM or an ON */
    if (snt_running(&ts.run)) {
        srn_go_word();
    }
    svs_watch_tab();
    snt_view(run(), v, now_ms);
}

void sn_test_leave(void)
{
    ts.list = (uint8_t)TL_NONE;
    snt_abort(&ts.run, SNT_END_SCREEN, ts.view_ms);
}

bool sn_test_back(void)
{
    if (ts.list != (uint8_t)TL_NONE) {
        ts.list = (uint8_t)TL_NONE;
        return true;
    }
    if (sn.tab == SRVN_TAB_TEST && ts.steps_of >= 0) {
        ts.steps_of = -1;
        return true;
    }
    return false;
}

bool sn_test_covered(void)
{
    return ts.list != (uint8_t)TL_NONE;
}

/* ------------------------------------------------------ the hand-overs */

bool srvn_screen_take_cmd(uint16_t *out)
{
    if (!ts.cmd_due || out == NULL) {
        return false;
    }
    ts.cmd_due = false;
    if (!snt_running(&ts.run)) {
        return false;   /* the run ended: no command after it */
    }
    memcpy(out, ts.cmd, sizeof(ts.cmd));
    return true;
}

uint8_t srvn_screen_test_peek(const char **text)
{
    return snt_peek(run(), text);
}

void srvn_screen_test_pop(void)
{
    snt_pop(run());
}

void srvn_screen_test_files(const char *dir, const char *name, unsigned mount)
{
    if (!ts.run.files || ts.run.out_st == (uint8_t)SNT_FO_OPEN) {
        /* A run without files, or whose OPEN has not gone: the answer is
         * an earlier run's. */
        return;
    }
    (void)snprintf(ts.dir, sizeof(ts.dir), "%s", dir != NULL ? dir : "");
    (void)snprintf(ts.name, sizeof(ts.name), "%s", name != NULL ? name : "");
    ts.mount = mount;
    snt_set_file(run(), ts.name);
}

const snt_t *srvn_screen_test_run(void)
{
    return run();
}

void srvn_screen_test_end(snt_end_t why)
{
    snt_abort(run(), why, ts.view_ms);
}

bool srvn_screen_test_file(char *dir, size_t dn, char *name, size_t nn)
{
    if (ts.name[0] == '\0') {
        return false;
    }
    (void)snprintf(dir, dn, "%s", ts.dir);
    (void)snprintf(name, nn, "%s", ts.name);
    return true;
}

void srvn_screen_test_logger_busy(bool busy)
{
    ts.busy = busy;
}

uint32_t srvn_screen_test_starts(void)
{
    return s_starts;
}

void srvn_screen_test_arm_refused(bool touch)
{
    if (ts.run.st == (uint8_t)SNT_ARM) {
        snt_abort(&ts.run, touch ? SNT_END_TOUCH : SNT_END_ARM, ts.view_ms);
    }
}

bool srvn_screen_test_watched(void)
{
    return snt_watched(&ts.run);
}

bool srvn_screen_test_busy(void)
{
    return snt_running(&ts.run) || snt_files_busy(&ts.run);
}

uint32_t srvn_screen_test_errors(void)
{
    return ts.run.errors;
}

const char *srvn_screen_test_alert(char *buf, size_t n)
{
    snprintf(buf, n, TR(ALERT_SNT), snt_end_text((snt_end_t)ts.run.err_end));
    return buf;
}

/* ----------------------------------------------------- for the drawing */

uint16_t sn_test_rows(void)
{
    /* A run, running or ended, keeps its own channels in the table: a
     * node gone after it leaves the live choice empty. */
    return snt_running(&ts.run) || ts.run.end != (uint8_t)SNT_END_NONE ? ts.run.cfg.chans
                                                                        : chans_now();
}

const snt_t *sn_test_state(uint16_t *chans, uint8_t *move, uint16_t *sag_mv,
                           bool *hv, uint8_t *list, int *steps_of)
{
    *chans = snt_running(&ts.run) ? ts.run.cfg.chans : chans_now();
    *move = ts.move;
    *sag_mv = k_sag[ts.sag < SAGS ? ts.sag : 3];
    *hv = ts.hv;
    *list = ts.list;
    *steps_of = ts.steps_of;
    return run();
}

uint16_t sn_test_sag(int k)
{
    return (k >= 0 && k < SAGS) ? k_sag[k] : 0u;
}

bool sn_test_start_refused(void)
{
    unsigned bad = 0u;
    return start_why(&bad) != SNT_WHY_OK;
}
