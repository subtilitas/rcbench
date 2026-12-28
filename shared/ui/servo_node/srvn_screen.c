/**
 * @file
 * @brief SERVO NODE: the state, the parts, the gates, the touches, the
 *        requests and the screen's table (srvn_screen.h).
 *
 * One press at a time takes a tap or a 2s hold.  An OFF is taken on its
 * DOWN whatever else is held (sn_is_off()): it records no press, so a
 * second or third finger on RAIL OFF, a port's OFF, ALL PORTS OFF or
 * DISARM always acts.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

#include "log_viewer_screen.h"
#include "off_press.h"
#include "prog_node.h"
#include "servo_run.h"
#include "settings.h"
#include "ui_footer.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"
#include "srvn_screen_test.h"

_Static_assert(SN_TAB_Y + SN_TAB_H <= SN_STRIP_Y, "the tabs end over the strip");
_Static_assert(SN_STRIP_Y + SN_STRIP_H < SN_BODY_Y, "the strip ends over the body");
_Static_assert(SN_ROW_Y + 9 * SN_ROW_P - (SN_ROW_P - SN_ROW_H) <= SN_FLOOR,
               "CHANNELS' 9 rows end over the footer");
_Static_assert(SN_ROW_Y + 9 * SN_PROW_P <= SN_BTN_Y, "PASS's rows end over its buttons");
_Static_assert(SN_BTN_Y + SN_BTN_H <= SN_FLOOR, "the buttons end over the footer");
_Static_assert(SN_FLOOR == UI_FOOTER_FLOOR, "the floor is the footer's");
_Static_assert(SN_BODY_Y + 3 * SN_TILE_H + 2 * SN_TILE_GY < SN_BTN_Y,
               "the port tiles end over POWER's buttons");
_Static_assert(SN_TILE_X + 3 * SN_TILE_W + 2 * SN_TILE_GX == SN_X1,
               "three tiles fill the right of POWER");
_Static_assert(SN_STRIP_H >= UI_TAP_MIN && SN_BTN_H >= UI_TAP_MIN,
               "the RAIL button and the buttons are a finger tall");
_Static_assert(SN_LIST_Y + SN_LIST_HEAD + SRVN_LIST_ROWS * SN_LIST_RP <= SN_FLOOR,
               "the source list ends over the footer");
_Static_assert(SN_BODY_Y + 3 * SN_GT_H + 2 * SN_GT_GAP <= SN_BTN_Y,
               "GRAPH's tiles end over its buttons");
_Static_assert(SN_X0 + 3 * SN_GT_W + 2 * SN_GT_GAP <= SN_X1,
               "three tiles fit across GRAPH");
_Static_assert(SN_X0 + SN_LOG_W < SN_LOG_RX, "LOG's two cards stand apart");
_Static_assert(SN_TAB_X + SRVN_TABS * SN_TAB_W + (SRVN_TABS - 1) * SN_TAB_GAP <= SN_X1,
               "the tabs fit the row");

srvn_t sn;

void srvn_screen_invalidate(void) { ui_cache_forget(&sn.drawn); }

const srv_view_t *srvn_screen_view(void) { return &sn.view; }

srvn_tab_t srvn_screen_tab(void) { return sn.tab; }

int srvn_screen_channel(void) { return sn.chan; }

int srvn_screen_list(void) { return sn.list; }

uint16_t srvn_screen_mv(void) { return sn.mv; }

int srvn_screen_trace_count(void)
{
    return srvn_graph_count(&sn.graph, SRVN_SPAN_10S);
}

const srv_log_t *srvn_screen_log(void) { return &sn.log; }

const srvn_graph_t *srvn_screen_graph(void) { return &sn.graph; }

srvn_span_t srvn_screen_span(void) { return sn.span; }

srvn_gq_t srvn_screen_gq(void) { return sn.gq; }

bool srvn_screen_shared(void) { return sn.shared; }

void srvn_screen_set_log_io(const srv_log_io_t *io,
                            void (*card)(void *ctx, srv_log_card_t *out),
                            void *ctx)
{
    sn.log_io = io != NULL ? *io : (srv_log_io_t){ NULL, NULL, NULL };
    sn.log_card = card;
    sn.log_ctx = ctx;
}

bool srvn_screen_open(void)
{
    return ui_router_current() == SCREEN_SERVO_NODE;
}

/* ------------------------------------------------------------ the parts */

bool sn_shown(srvn_part_t p)
{
    if (p == SRVN_P_TAB || p == SRVN_P_RAIL || p == SRVN_P_ARM) {
        return true;
    }
    if (sn.list >= 0) {
        /* PORT OFF stands under the list, in the footer, and acts on the
         * press; its hold ON waits for the list. */
        return p == SRVN_P_LIST
               || (p == SRVN_P_CH_PORT && sn.chan >= 0 && sn_is_off(p, 0));
    }
    if (sn.chan >= 0) {
        return p >= SRVN_P_CH_PREV && p <= SRVN_P_CH_SRC;
    }
    switch (sn.tab) {
    case SRVN_TAB_CHANNELS:
        return p == SRVN_P_ROW || p == SRVN_P_SRC;
    case SRVN_TAB_PASS:
        return p == SRVN_P_SRC || p == SRVN_P_ALL_PASS || p == SRVN_P_ALL_BENCH
               || p == SRVN_P_RESET_COUNTS;
    case SRVN_TAB_POWER:
        return p == SRVN_P_MV_DOWN || p == SRVN_P_MV_UP || p == SRVN_P_MV_SET
               || p == SRVN_P_PORT || p == SRVN_P_ALL_OFF || p == SRVN_P_ACTIVE_ON;
    case SRVN_TAB_GRAPH:
        return p >= SRVN_P_SPAN && p <= SRVN_P_TILE;
    case SRVN_TAB_LOG:
        return p >= SRVN_P_LOG_RUN && p <= SRVN_P_LOG_NEXT;
    case SRVN_TAB_TEST:
    case SRVN_TAB_BUS:
        return sn_ext_shown(p);
    default:
        return false;
    }
}

/**
 * @brief The part at a point, the source tags before their rows.
 * @param x The point's x.  @param y Its y.  @param k Receives the index.
 * @return The part; SRVN_P_NONE off every part.
 */
static srvn_part_t part_at(int x, int y, int *k)
{
    static const srvn_part_t k_order[] = {
        SRVN_P_TAB, SRVN_P_RAIL, SRVN_P_ARM, SRVN_P_LIST, SRVN_P_SRC,
        SRVN_P_ROW, SRVN_P_ALL_PASS, SRVN_P_ALL_BENCH, SRVN_P_RESET_COUNTS,
        SRVN_P_MV_DOWN, SRVN_P_MV_UP, SRVN_P_MV_SET, SRVN_P_PORT,
        SRVN_P_ALL_OFF, SRVN_P_ACTIVE_ON, SRVN_P_CH_PREV, SRVN_P_CH_NEXT,
        SRVN_P_CH_PEAKS, SRVN_P_CH_BACK, SRVN_P_CH_PORT, SRVN_P_CH_SRC,
        SRVN_P_SPAN, SRVN_P_QTY, SRVN_P_SCALE, SRVN_P_G_PEAKS, SRVN_P_TILE,
        SRVN_P_LOG_RUN, SRVN_P_LOG_GRAPH, SRVN_P_LOG_PREV, SRVN_P_LOG_NEXT,
        SRVN_P_T_LIST, SRVN_P_T_CHANS, SRVN_P_T_MOVE, SRVN_P_T_SAG, SRVN_P_T_HV,
        SRVN_P_T_RUN, SRVN_P_T_GRAPH, SRVN_P_T_REPORT, SRVN_P_T_ROW,
        SRVN_P_B_CANCEL, SRVN_P_B_GO, SRVN_P_B_ROW, SRVN_P_B_PROG, SRVN_P_B_READ,
    };
    for (size_t i = 0; i < sizeof(k_order) / sizeof(k_order[0]); ++i) {
        const srvn_part_t p = k_order[i];
        /* TEST's list covers what its box has under it. */
        if (!sn_shown(p)
            || (p != SRVN_P_T_LIST && p >= SRVN_P_T_FIRST && sn_test_list_at(x, y))) {
            continue;
        }
        const int n = sn_part_count(p);
        for (int j = 0; j < n; ++j) {
            if (gfx_rect_contains(srvn_part_rect(p, j), x, y)) {
                *k = j;
                return p;
            }
        }
    }
    *k = 0;
    return SRVN_P_NONE;
}

/* ------------------------------------------------------------ the gates */

/**
 * @brief Whether the rail is on or on its way.
 * @return true for ON and STARTING.
 */
static bool rail_up(void)
{
    const srvn_rail_t r = srvn_rail(&sn.view);
    return r == SRVN_RAIL_ON || r == SRVN_RAIL_STARTING;
}

/**
 * @brief The port a part names: k on POWER, the channel view's own.
 * @param p The part.  @param k Its index.  @return 0 to 8, or -1.
 */
static int port_of(srvn_part_t p, int k)
{
    if (p == SRVN_P_PORT) {
        return k;
    }
    return p == SRVN_P_CH_PORT ? sn.chan : -1;
}

/**
 * @brief What the node's log follows now.
 * @param v The view.  @return The log's input for this pass.
 */
static srv_log_in_t log_in(const srv_view_t *v)
{
    /* ARMED as the windows say it while they come: the log's rows and its
     * ends follow one clock. */
    const uint8_t st = v->w.win.state;
    const srv_log_in_t in = {
        .up = srvn_up(v) && v->win_st == (uint8_t)SRV_WINS_ON,
        .armed = srvn_win(v) ? (st != RCNODE_SRV_SAFE && st != RCNODE_SRV_ARM_ASK)
                             : srvn_armed(v),
        /* A TEST run writes its own NTEST files and no RSRV beside them. */
        .auto_on = settings_get_bool(SET_LOG_AUTO) && !srvn_screen_test_busy(),
        .user_on = settings_get_bool(SET_LOG_USER),
    };
    return in;
}

/**
 * @brief Why START LOG is refused now.
 * @return SRVN_WHY_OK when it is taken.
 */
static srvn_why_t log_why(void)
{
    const srv_view_t *v = &sn.view;
    if (!srvn_up(v)) {
        return srvn_src_why(v) != SRVN_WHY_OK ? srvn_src_why(v) : SRVN_WHY_NO_NODE;
    }
    if (v->win_st != (uint8_t)SRV_WINS_ON) {
        return SRVN_WHY_NO_STREAM;
    }
    if (srvn_screen_test_busy()) {
        return SRVN_WHY_TEST;
    }
    return settings_get_bool(SET_LOG_USER) ? SRVN_WHY_OK : SRVN_WHY_USER_LOGS;
}

/** @brief GRAPH on LOG: the last log with a file, open in LOGS. */
static void open_last(void)
{
    log_viewer_tab_t tab = LOG_TAB_BENCH;
    (void)log_viewer_tab_of(sn.last.dir, &tab);
    if (log_viewer_show_in(tab, sn.last.dir, sn.last.name, sn.last.mount)
        != LOG_SHOW_OPEN) {
        char t[96];
        snprintf(t, sizeof(t), TR(MO_LOG_MISSING), sn.last.name);
        ui_action_refused(t);
        return;
    }
    ui_router_goto(SCREEN_LOGS);
    log_viewer_back_leaves();
}

/**
 * @brief Whether a part is an OFF while the node is linked and sends no
 *        frame.  What is on is not known then: the node's own display or its
 *        app may have switched it on since the last frame.  RAIL OFF, DISARM
 *        and ALL PORTS OFF are always there, PORT OFF for every port that
 *        may have a switch.
 * @param p The part.  @param k Its index.
 * @return true for an OFF.
 */
static bool quiet_off(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_RAIL:
    case SRVN_P_ARM:
    case SRVN_P_ALL_OFF:
        return true;
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT: {
        const int port = port_of(p, k);
        return port >= 0
               && (!sn.seen.known || (sn.seen.fitted & (1u << port)) != 0u);
    }
    default:
        return false;
    }
}

bool sn_is_off(srvn_part_t p, int k)
{
    if (p >= SRVN_P_T_FIRST) {
        return sn_ext_is_off(p, k);   /* STOP TEST, LEAVE with or without a node */
    }
    if (p == SRVN_P_LOG_RUN) {
        return sn.log.on;   /* STOP LOG on the press, with or without a node */
    }
    if (!srvn_up(&sn.view)) {
        return srvn_takes_off(&sn.view) && quiet_off(p, k);
    }
    switch (p) {
    case SRVN_P_RAIL:    return rail_up();
    case SRVN_P_ARM:     return srvn_armed(&sn.view) || srvn_asking(&sn.view);
    case SRVN_P_ALL_OFF: return true;
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT: {
        const int port = port_of(p, k);
        return port >= 0 && (sn.view.f.port_on & (1u << port)) != 0u;
    }
    default:
        return false;
    }
}

bool sn_is_hold(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_RAIL:
    case SRVN_P_ARM:
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT:
        return !sn_is_off(p, k);
    case SRVN_P_ACTIVE_ON:
        return true;
    case SRVN_P_MV_SET:
        return sn.mv_raise;
    default:
        return p >= SRVN_P_T_FIRST && sn_ext_is_hold(p, k);
    }
}

srvn_why_t sn_why(srvn_part_t p, int k)
{
    const srv_view_t *v = &sn.view;
    if (sn_is_off(p, k)) {
        return SRVN_WHY_OK;
    }
    switch (p) {
    case SRVN_P_RAIL:
    case SRVN_P_MV_SET:
        return srvn_on_why(v);
    case SRVN_P_ALL_OFF:
        return srvn_off_why(v);
    case SRVN_P_ARM:
        return srvn_arm_why(v);
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT:
        return srvn_port_why(v, (unsigned)port_of(p, k));
    case SRVN_P_ACTIVE_ON: {
        const srvn_why_t why = srvn_on_why(v);
        return why != SRVN_WHY_OK ? why
               : srvn_active_off(v) == 0u ? SRVN_WHY_NONE_ACTIVE : SRVN_WHY_OK;
    }
    case SRVN_P_SRC:
    case SRVN_P_CH_SRC:
        return srvn_src_why(v);
    case SRVN_P_LIST:
        /* OFF always; PASS and BENCH, its last row for every channel. */
        return k == (int)RCNODE_SSRC_OFF ? srvn_src_why(v)
               : srvn_src_on_why(v, k == SRVN_LIST_ROWS - 1 || sn.list < 0
                                        ? (uint16_t)RCNODE_SPT_PORTS
                                        : (uint16_t)(1u << sn.list));
    case SRVN_P_ALL_PASS:
    case SRVN_P_ALL_BENCH:
        return srvn_src_on_why(v, RCNODE_SPT_PORTS);
    case SRVN_P_LOG_RUN:
        return log_why();
    case SRVN_P_LOG_GRAPH:
        return sn.last.name[0] != '\0' ? SRVN_WHY_OK : SRVN_WHY_NO_LOG;
    case SRVN_P_RESET_COUNTS:
    case SRVN_P_G_PEAKS:
    case SRVN_P_CH_PEAKS: {
        const srvn_why_t why = srvn_src_why(v);
        return why == SRVN_WHY_ARMED ? SRVN_WHY_OK : why;
    }
    case SRVN_P_MV_DOWN:
    case SRVN_P_MV_UP: {
        const srvn_why_t why = srvn_src_why(v);
        if (why != SRVN_WHY_OK && why != SRVN_WHY_ARMED) {
            return why;
        }
        if (srvn_set_mv(v) == 0u) {
            return SRVN_WHY_NO_SET;
        }
        if (p == SRVN_P_MV_DOWN) {
            return sn.mv <= RCNODE_SMV_MIN ? SRVN_WHY_RANGE : SRVN_WHY_OK;
        }
        if (sn.mv >= RCNODE_SMV_MAX) {
            return SRVN_WHY_RANGE;
        }
        return rail_up() ? SRVN_WHY_OK : srvn_on_why(v);
    }
    default:
        return p >= SRVN_P_T_FIRST ? sn_ext_why(p, k) : SRVN_WHY_OK;
    }
}

bool sn_pressed(srvn_part_t p, int k)
{
    return sn.have_press && sn.press == p && sn.press_k == k;
}

/* --------------------------------------------------------- the requests */

static void cancel_hold(void);

/**
 * @brief Whether a queued ON is undone by an OFF: the same target's ON, an
 *        ARM for SAFE, a source other than OFF of its channels.
 * @param q The queued request.  @param off The OFF.
 * @return true when the OFF cancels it.
 */
static bool undone(const srvn_req_t *q, const srvn_req_t *off)
{
    switch (off->kind) {
    case SRVN_REQ_SAFE:   return q->kind == SRVN_REQ_ARM || q->kind == SRVN_REQ_ARM_RUN;
    case SRVN_REQ_RAIL:   return (q->kind == SRVN_REQ_RAIL && q->on != 0u)
                                 || (q->kind == SRVN_REQ_PORT && q->on != 0u);
    case SRVN_REQ_PORT:   return q->kind == SRVN_REQ_PORT && q->on != 0u
                                 && (q->a & off->a) != 0u;
    case SRVN_REQ_SOURCE: return q->kind == SRVN_REQ_SOURCE && (q->a & off->a) != 0u;
    default:              return false;
    }
}

/** @brief Every queued request of @p kind dropped. @param kind The kind. */
static void drop_kind(srvn_req_kind_t kind)
{
    int n = 0;
    for (int i = 0; i < sn.qn; ++i) {
        if (sn.q[i].kind != (uint8_t)kind) {
            sn.q[n++] = sn.q[i];
        }
    }
    sn.qn = n;
}

/* An OFF is kept apart as a flag or a mask, so it always fits and goes before
 * every other request, and it drops the queued ONs it undoes; a set point
 * replaces a queued one; a port ON of several ports keeps the ports the OFF
 * leaves.  Another request that finds the queue full is dropped. */
void sn_ask(srvn_req_kind_t kind, uint8_t on, uint16_t a, uint16_t b)
{
    const srvn_req_t r = { (uint8_t)kind, on, a, b };
    if (!srvn_req_is_off(&r)) {
        if (kind == SRVN_REQ_ARM || kind == SRVN_REQ_ARM_RUN) {
            sn.arm_asked = true;
        }
        if (kind == SRVN_REQ_SETMV) {
            drop_kind(SRVN_REQ_SETMV);   /* the last set point wins */
        }
        if (sn.qn < SN_QUEUE) {
            sn.q[sn.qn++] = r;
        }
        return;
    }
    int n = 0;
    for (int i = 0; i < sn.qn; ++i) {
        srvn_req_t q = sn.q[i];
        const bool part = (kind == SRVN_REQ_PORT && q.kind == SRVN_REQ_PORT
                           && q.on != 0u)
                          || (kind == SRVN_REQ_SOURCE && q.kind == SRVN_REQ_SOURCE);
        if (part) {
            q.a = (uint16_t)(q.a & ~a);   /* the channels the OFF leaves */
            if (q.a != 0u) {
                sn.q[n++] = q;
            }
        } else if (!undone(&q, &r)) {
            sn.q[n++] = q;
        }
    }
    sn.qn = n;
    /* Every OFF ends a running ON hold, whatever finger holds it: its 2s
     * could not then switch on again what the OFF switched off. */
    if (sn.press_hold) {
        cancel_hold();
    }
    switch (kind) {
    case SRVN_REQ_SAFE:   sn.off_safe = true; sn.arm_asked = false; break;
    case SRVN_REQ_RAIL:   sn.off_rail = true; break;
    case SRVN_REQ_PORT:   sn.off_ports |= a; break;
    default:              sn.off_src |= a; break;
    }
}

/** @brief sn_ask() by no hold.  @param kind srvn_req_kind_t.
 *  @param on Its on.  @param a Its a. */
static void ask(srvn_req_kind_t kind, uint8_t on, uint16_t a)
{
    sn_ask(kind, on, a, 0u);
}

void srvn_screen_port_off(unsigned k)
{
    if (k >= 1u && k <= 9u) {
        ask(SRVN_REQ_PORT, 0u, (uint16_t)(1u << (k - 1u)));
    }
}

bool srvn_screen_take(srvn_req_t *out)
{
    srvn_req_t r = { 0u, 0u, 0u, 0u };
    if (sn.off_safe) {
        r.kind = SRVN_REQ_SAFE;
        sn.off_safe = false;
    } else if (sn.off_rail) {
        r.kind = SRVN_REQ_RAIL;
        sn.off_rail = false;
    } else if (sn.off_ports != 0u) {
        r.kind = SRVN_REQ_PORT;
        r.a = sn.off_ports;
        sn.off_ports = 0u;
    } else if (sn.off_src != 0u) {
        r.kind = SRVN_REQ_SOURCE;
        r.on = RCNODE_SSRC_OFF;
        r.a = sn.off_src;
        sn.off_src = 0u;
    } else if (sn.qn > 0) {
        r = sn.q[0];
        memmove(&sn.q[0], &sn.q[1], (size_t)(sn.qn - 1) * sizeof(sn.q[0]));
        --sn.qn;
    } else {
        return false;
    }
    if (out != NULL) {
        *out = r;
    }
    return true;
}

/**
 * @brief A source for a mask of channels, the list closed.
 * @param mask The channels.  @param src RCNODE_SSRC_*.
 */
static void set_source(uint16_t mask, uint8_t src)
{
    ask(SRVN_REQ_SOURCE, src, mask);
    sn.list = -1;
}

/** @brief A set point write is out: mv stands until the node reads it
 *         back (srvn_screen_set_view()). */
static void mv_ask(void)
{
    ask(SRVN_REQ_SETMV, 0u, sn.mv);
    sn.mv_pend = true;
    sn.mv_pend_ms = sn.view_ms;
}

/**
 * @brief The set point a step down or up.  A lower value, and any value
 *        while the rail is off, is written at once; a raise while the rail
 *        is on waits for the tag's 2s hold (decision 5).
 * @param up The step's direction.
 */
static void mv_step(bool up)
{
    const uint16_t set = srvn_set_mv(&sn.view);
    if (set == 0u) {
        return;
    }
    if (sn.mv == 0u) {
        sn.mv = set;
    }
    if (up) {
        sn.mv = (uint16_t)(sn.mv + SRVN_MV_STEP > RCNODE_SMV_MAX
                               ? RCNODE_SMV_MAX : sn.mv + SRVN_MV_STEP);
    } else {
        sn.mv = (uint16_t)(sn.mv < RCNODE_SMV_MIN + SRVN_MV_STEP
                               ? RCNODE_SMV_MIN : sn.mv - SRVN_MV_STEP);
    }
    if (sn.mv > set && rail_up()) {
        sn.mv_raise = true;
        return;
    }
    sn.mv_raise = false;
    /* Back at the read-back with a write still out: the node's value is
     * written again, so the node ends at the keys' value. */
    if (sn.mv != set || sn.mv_pend) {
        mv_ask();
    }
}

/**
 * @brief An OFF on its press.
 * @param p The part.  @param k Its index.
 */
static void act_off(srvn_part_t p, int k)
{
    sn_ext_user_off(p);   /* the operator's OFF ends READ ALL 9 */
    if (p == SRVN_P_RAIL || p == SRVN_P_ALL_OFF || p == SRVN_P_PORT
        || p == SRVN_P_CH_PORT) {
        off_press_note();   /* and a run on the node */
    }
    switch (p) {
    case SRVN_P_RAIL:
        ask(SRVN_REQ_RAIL, 0u, 0u);
        break;
    case SRVN_P_ARM:
        ask(SRVN_REQ_SAFE, 0u, 0u);
        break;
    case SRVN_P_LOG_RUN:
        srv_log_stop(&sn.log);
        break;
    case SRVN_P_ALL_OFF:
        /* All nine, whatever the frames show: the OFF also ends every port
         * ON still queued here or owed in the controller. */
        ask(SRVN_REQ_PORT, 0u, (uint16_t)RCNODE_SPT_PORTS);
        break;
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT:
        ask(SRVN_REQ_PORT, 0u, (uint16_t)(1u << port_of(p, k)));
        break;
    default:
        sn_ext_off(p, k);
        break;
    }
}

/** @brief An ON or a set point by its completed 2s hold, with the hold's
 *         number.  @param kind RAIL, PORT or SETMV.  @param a Its a. */
static void ask_held(srvn_req_kind_t kind, uint16_t a)
{
    sn_ask(kind, 1u, a, servo_run_node_number());
}

/**
 * @brief A hold that fired.
 * @param p The part.  @param k Its index.
 */
static void act_hold(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_RAIL:
        ask_held(SRVN_REQ_RAIL, 0u);
        break;
    case SRVN_P_ARM:
        ask(SRVN_REQ_ARM, 0u, 0u);
        break;
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT:
        ask_held(SRVN_REQ_PORT, (uint16_t)(1u << port_of(p, k)));
        break;
    case SRVN_P_ACTIVE_ON:
        ask_held(SRVN_REQ_PORT, srvn_active_off(&sn.view));
        break;
    case SRVN_P_MV_SET:
        ask_held(SRVN_REQ_SETMV, sn.mv);
        sn.mv_raise = false;
        sn.mv_pend = true;
        sn.mv_pend_ms = sn.view_ms;
        break;
    default:
        sn_ext_hold(p, k);
        break;
    }
}

/**
 * @brief A tap released on its part.
 * @param p The part.  @param k Its index.
 */
static void act_tap(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_TAB:
        if (k >= 0 && k < (int)SRVN_TABS) {
            static const srvn_tab_t tabs[SRVN_TABS] = {
                SRVN_TAB_CHANNELS, SRVN_TAB_PASS, SRVN_TAB_POWER, SRVN_TAB_GRAPH,
                SRVN_TAB_LOG, SRVN_TAB_TEST, SRVN_TAB_BUS
            };
            sn.tab = tabs[k];
            sn.chan = -1;
        }
        break;
    case SRVN_P_ROW:
        sn.chan = k;
        break;
    case SRVN_P_SRC:
        sn.list = k;
        break;
    case SRVN_P_CH_SRC:
        sn.list = sn.chan;
        break;
    case SRVN_P_LIST:
        if (k == SRVN_LIST_ROWS - 1) {
            set_source(RCNODE_SPT_PORTS, RCNODE_SSRC_PASS);
        } else {
            set_source((uint16_t)(1u << sn.list), (uint8_t)k);
        }
        break;
    case SRVN_P_ALL_PASS:
        set_source(RCNODE_SPT_PORTS, RCNODE_SSRC_PASS);
        break;
    case SRVN_P_ALL_BENCH:
        set_source(RCNODE_SPT_PORTS, RCNODE_SSRC_BENCH);
        break;
    case SRVN_P_RESET_COUNTS:
        ask(SRVN_REQ_PEAKS, RCNODE_SPK_COUNTS, 0u);
        break;
    case SRVN_P_CH_PEAKS:
    case SRVN_P_G_PEAKS:
        ask(SRVN_REQ_PEAKS, RCNODE_SPK_PEAKS, 0u);
        break;
    case SRVN_P_SPAN:
        sn.span = (srvn_span_t)k;
        break;
    case SRVN_P_QTY:
        sn.gq = (srvn_gq_t)k;
        break;
    case SRVN_P_SCALE:
        sn.shared = !sn.shared;
        break;
    case SRVN_P_TILE:
        sn.chan = k;
        break;
    case SRVN_P_LOG_RUN: {
        const srv_log_in_t in = log_in(&sn.view);
        (void)srv_log_start(&sn.log, &in);
        break;
    }
    case SRVN_P_LOG_GRAPH:
        open_last();
        break;
    case SRVN_P_LOG_PREV:
        sn.log_k = (sn.log_k + (int)RCNODE_SRV_CH - 1) % (int)RCNODE_SRV_CH;
        break;
    case SRVN_P_LOG_NEXT:
        sn.log_k = (sn.log_k + 1) % (int)RCNODE_SRV_CH;
        break;
    case SRVN_P_CH_PREV:
        sn.chan = (sn.chan + (int)RCNODE_SRV_CH - 1) % (int)RCNODE_SRV_CH;
        break;
    case SRVN_P_CH_NEXT:
        sn.chan = (sn.chan + 1) % (int)RCNODE_SRV_CH;
        break;
    case SRVN_P_CH_BACK:
        sn.chan = -1;
        break;
    default:
        sn_ext_tap(p, k);
        break;
    }
}

/** @brief The press is over. */
static void drop_press(void)
{
    sn.have_press = false;
    sn.press_hold = false;
    sn.press = SRVN_P_NONE;
    sn.press_k = 0;
    sn.key_held_s = 0.0f;
}

/** @brief A running ON hold ends and fires no more: its press goes; the
 *         finger's later release does nothing. */
static void cancel_hold(void)
{
    (void)ui_hold_left(&sn.hold);
    drop_press();
    srvn_screen_invalidate();
}

/**
 * @brief A hold's hint for a release before 2s.
 * @param p The part.  @return The text's id.
 */
static int hold_hint(srvn_part_t p)
{
    switch (p) {
    case SRVN_P_RAIL:      return TX_SVN_HINT_RAIL;
    case SRVN_P_ARM:       return TX_HOLD_HINT_ARM;
    case SRVN_P_ACTIVE_ON: return TX_SVN_HINT_ACTIVE;
    case SRVN_P_MV_SET:    return TX_SVN_HINT_MV;
    default:               return p >= SRVN_P_T_FIRST ? sn_ext_hint(p) : TX_SVN_HINT_PORT;
    }
}

/**
 * @brief A DOWN.
 * @param evt The event.
 */
static void on_down(const touch_event_t *evt)
{
    int k = 0;
    const srvn_part_t p = part_at(evt->point.x, evt->point.y, &k);
    if (sn_is_off(p, k)) {
        act_off(p, k);      /* on the press, whatever else is held */
        srvn_screen_invalidate();
        return;
    }
    if (sn.have_press) {
        return;             /* one press at a time */
    }
    if (p == SRVN_P_NONE) {
        if (sn.list >= 0 || sn_ext_covered()) {
            sn.list = -1;   /* a press off a list closes it */
            (void)sn_ext_back();
            srvn_screen_invalidate();
        }
        return;
    }
    sn.have_press = true;
    sn.press = p;
    sn.press_k = k;
    sn.press_id = evt->point.id;
    sn.key_held_s = 0.0f;
    if (sn_is_hold(p, k) && sn_why(p, k) == SRVN_WHY_OK) {
        sn.press_hold = true;
        ui_hold_begin(&sn.hold, hold_hint(p));
    } else if ((p == SRVN_P_MV_DOWN || p == SRVN_P_MV_UP)
               && sn_why(p, k) == SRVN_WHY_OK) {
        mv_step(p == SRVN_P_MV_UP);   /* the key's step on its press */
    }
    srvn_screen_invalidate();
}

/**
 * @brief A press's MOVE or UP.
 * @param evt The event.
 */
static void on_rest(const touch_event_t *evt)
{
    if (!sn.have_press || evt->point.id != sn.press_id) {
        return;
    }
    const gfx_rect_t r = srvn_part_rect(sn.press, sn.press_k);
    if (evt->type == TOUCH_EVENT_MOVE) {
        if (sn.press_hold && !gfx_rect_contains(r, evt->point.x, evt->point.y)
            && ui_hold_leave(&sn.hold)) {
            drop_press();
            srvn_screen_invalidate();
        }
        return;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return;
    }
    const srvn_part_t p = sn.press;
    const int k = sn.press_k;
    const bool was_hold = sn.press_hold;
    drop_press();
    srvn_screen_invalidate();
    if (was_hold) {
        (void)ui_hold_end(&sn.hold, evt, r);
        return;
    }
    if (!touch_event_is_tap_up(evt) || !gfx_rect_contains(r, evt->point.x, evt->point.y)
        || p == SRVN_P_MV_DOWN || p == SRVN_P_MV_UP) {
        if ((p == SRVN_P_MV_DOWN || p == SRVN_P_MV_UP) && touch_event_is_tap_up(evt)
            && sn_why(p, k) != SRVN_WHY_OK) {
            char why[96];
            ui_action_refused(srvn_why_text(sn_why(p, k), 0u, &sn.view, why,
                                            sizeof(why)));
        }
        return;
    }
    const bool gated = p != SRVN_P_TAB && p != SRVN_P_ROW && p != SRVN_P_CH_PREV
                       && p != SRVN_P_CH_NEXT && p != SRVN_P_CH_BACK
                       && p != SRVN_P_SPAN && p != SRVN_P_QTY && p != SRVN_P_SCALE
                       && p != SRVN_P_TILE && p != SRVN_P_LOG_PREV
                       && p != SRVN_P_LOG_NEXT;
    const srvn_why_t why = gated ? sn_why(p, k) : SRVN_WHY_OK;
    if (why != SRVN_WHY_OK && p >= SRVN_P_T_FIRST) {
        sn_ext_refused(p, k);
        return;
    }
    if (why != SRVN_WHY_OK) {
        char text[96];
        ui_action_refused(srvn_why_text(why, (unsigned)(port_of(p, k) >= 0
                                                            ? port_of(p, k) : 0),
                                        &sn.view, text, sizeof(text)));
        return;
    }
    act_tap(p, k);
}

/** @brief Takes a touch event.  @param evt The event. */
static void event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    if (evt->type == TOUCH_EVENT_DOWN) {
        on_down(evt);
    } else {
        on_rest(evt);
    }
}

/** @brief A frame: the hold, a key's repeats.  @param dt_s Its time, s. */
static void tick(float dt_s)
{
    /* The TEST tab names SERVO > TEST's steps, whoever set them. */
    if (sn.tab == SRVN_TAB_TEST && sn.steps_drawn != sn_test_steps_look()) {
        srvn_screen_invalidate();
    }
    if (sn.hold.down || sn.hold.flash_ms > 0) {
        srvn_screen_invalidate();
    }
    ui_hold_flash_step(&sn.hold, dt_s);
    if (sn.have_press && (sn.press == SRVN_P_MV_DOWN || sn.press == SRVN_P_MV_UP)) {
        for (int n = ui_key_repeat(&sn.key_held_s, dt_s); n > 0; --n) {
            if (sn_why(sn.press, 0) == SRVN_WHY_OK) {
                mv_step(sn.press == SRVN_P_MV_UP);
                srvn_screen_invalidate();
            }
        }
    }
    if (!sn.press_hold) {
        return;
    }
    /* The panel's STOP, latched this frame, ends a running hold before the
     * view of the node says so. */
    if (!sn_is_hold(sn.press, sn.press_k) || sn_why(sn.press, sn.press_k) != SRVN_WHY_OK
        || ui_router_status()->stop_latched) {
        if (ui_hold_left(&sn.hold)) {
            drop_press();
        }
        return;
    }
    if (ui_hold_tick(&sn.hold, dt_s)) {
        act_hold(sn.press, sn.press_k);
        ui_hold_reached(&sn.hold);
        srvn_screen_invalidate();
    } else if (!sn.hold.down) {
        drop_press();       /* ended by an OFF pressed on the node */
        srvn_screen_invalidate();
    }
}

/** @brief Touch events were lost: the press goes. */
static void cancel(void)
{
    if (sn.press_hold) {
        (void)ui_hold_left(&sn.hold);
    }
    drop_press();
    srvn_screen_invalidate();
}

/* ------------------------------------------------------------- the view */

/**
 * @brief What counts while no frame comes, from the last frame of this
 *        link: the ports that may have a switch, all nine when the frame
 *        named none (the node had no word of its IOmcu), and whether leaving
 *        owes a SAFE.  Forgotten with the link.
 * @param v The new view.
 */
static void remember(const srv_view_t *v)
{
    if (srvn_up(v)) {
        const bool named = (v->f.flags & RCNODE_SF_IOMCU) != 0u
                           && v->f.fitted != 0u;
        sn.seen.known = true;
        sn.seen.arm = srvn_armed(v) || srvn_asking(v);
        sn.seen.fitted = named ? v->f.fitted : (uint16_t)RCNODE_SPT_PORTS;
    } else if (!srvn_takes_off(v)) {
        memset(&sn.seen, 0, sizeof(sn.seen));
    }
}

/**
 * @brief The packets the view's ring holds that are new: into the traces,
 *        the log and LOG's last rows.
 * @param v The new view.
 */
static void drain(const srv_view_t *v)
{
    const srv_win_rec_t *r;
    srv_log_in_t in = log_in(v);
    while ((r = srv_win_next(&v->w, &sn.cur)) != NULL) {
        if (!srvn_graph_take(&sn.graph, &r->win, v->win_steps)) {
            continue;   /* the same window again */
        }
        /* Each window against its own state: the ARMED windows in front
         * of a SAFE one are rows of the log that SAFE ends. */
        in.armed = r->win.state != RCNODE_SRV_SAFE && r->win.state != RCNODE_SRV_ARM_ASK;
        srv_log_step(&sn.log, &in);
        (void)srv_log_take(&sn.log, r, &sn.log_io);
        if (sn.rows_n == SN_LOG_ROWS) {
            memmove(&sn.rows[0], &sn.rows[1], (SN_LOG_ROWS - 1) * sizeof(sn.rows[0]));
            --sn.rows_n;
        }
        sn.rows[sn.rows_n++] = *r;
    }
}

/**
 * @brief The logger's word on the node's log.
 */
static void log_word(void)
{
    if (sn.log_card != NULL) {
        srv_log_card_t c;
        memset(&c, 0, sizeof(c));
        sn.log_card(sn.log_ctx, &c);
        srv_log_card(&sn.log, &c);
        if (c.id != 0u && c.name[0] != '\0'
            && (c.st == (uint8_t)SRV_LOG_CARD_CLOSED
                || c.st == (uint8_t)SRV_LOG_CARD_FAILED)) {
            sn.last = c;
        }
    }
}

/**
 * @brief A rail trip, as an error: nothing switches on after it without a
 *        new hold.  The running ON hold ends, a raise waiting for its hold
 *        ends, and every queued request that switches something on goes:
 *        RAIL and PORT ON, ARM, a SOURCE to PASS-THROUGH or BENCH, a raise
 *        of the set point.  The OFFs, a lower set point and RESET PEAKS stay.
 */
static void trip_drops(void)
{
    if (sn.press_hold) {
        cancel_hold();
    }
    sn.mv_raise = false;
    int n = 0;
    for (int i = 0; i < sn.qn; ++i) {
        const srvn_req_t q = sn.q[i];
        const bool on = q.kind == (uint8_t)SRVN_REQ_RAIL
                        || q.kind == (uint8_t)SRVN_REQ_PORT
                        || q.kind == (uint8_t)SRVN_REQ_ARM
                        || q.kind == (uint8_t)SRVN_REQ_ARM_RUN
                        || q.kind == (uint8_t)SRVN_REQ_SOURCE
                        || (q.kind == (uint8_t)SRVN_REQ_SETMV && q.on != 0u);
        if (!on) {
            sn.q[n++] = q;
        }
    }
    sn.qn = n;
    sn.arm_asked = false;
}

/**
 * @brief The node's refusals and a trip since the last view, in the alert
 *        band: a refusal as a notice while the screen is on top, a trip as
 *        an alert on any screen.
 * @param v The new view.
 */
static void news(const srv_view_t *v)
{
    char text[128];
    if (v->trips != sn.trips) {
        char why[48];
        if (srvn_fault_text(v, why, sizeof(why)) == 0u) {
            snprintf(why, sizeof(why), "%s", TR(SVN_TRIP_NO_REASON));
        }
        snprintf(text, sizeof(text), TR(SVN_TRIP), why);
        ui_router_set_alert(text);
        sn.trips = v->trips;
        trip_drops();
    }
    if (!srvn_win(v)) {
        return;
    }
    const uint8_t op_seq = v->w.win.op_seq;
    const uint8_t seq_end = v->pw_fresh ? v->pw.seq_end : sn.seq_end;
    if (sn.seq_known && srvn_screen_open()) {
        if (op_seq != sn.op_seq && srvn_op_text(&v->w.win, text, sizeof(text)) > 0u) {
            ui_router_set_notice(text);
        }
        if (v->pw_fresh && seq_end != sn.seq_end
            && srvn_pw_text(&v->pw, text, sizeof(text)) > 0u) {
            ui_router_set_notice(text);
        }
    }
    sn.op_seq = op_seq;
    sn.seq_end = seq_end;
    sn.seq_known = sn.seq_known || v->pw_fresh || v->pw_st == (uint8_t)SRV_WINS_NONE;
}

/**
 * @brief Whether a written set point still stands over the node's: until
 *        the node reads it back, refuses a SETMV, the link or the node's
 *        power report goes, the panel stands stopped, or SRVN_MV_PEND_MS
 *        pass.  An OFF leaves it standing.  Ended any way but the
 *        read-back, it takes a set point still queued here with it, so the
 *        keys never show one value while another goes out.  Runs before
 *        news() takes the op count.
 * @param next   The view coming in.
 * @param now_ms The clock, ms.
 */
static void mv_settle(const srv_view_t *next, uint32_t now_ms)
{
    if (!sn.mv_pend) {
        return;
    }
    const uint16_t set = srvn_set_mv(next);
    const bool refused = sn.seq_known && srvn_win(next)
                         && next->w.win.op_seq != sn.op_seq
                         && next->w.win.op == RCNODE_OP_SRV_SETMV
                         && next->w.win.op_res != RCNODE_SOR_TAKEN;
    if (set == sn.mv) {
        sn.mv_pend = false;
    } else if (set == 0u || refused || next->stopped
               || (uint32_t)(now_ms - sn.mv_pend_ms) >= SRVN_MV_PEND_MS) {
        sn.mv_pend = false;
        drop_kind(SRVN_REQ_SETMV);
    }
}

void srvn_screen_set_view(const srv_view_t *v, uint32_t now_ms)
{
    /* Static: the frame task's stack holds no copy of the view. */
    static srv_view_t next;
    if (v != NULL) {
        memcpy(&next, v, sizeof(next));
        if (off_press_node(next.node_offs)) {   /* before a run steps on it */
            sn.off_any = true;
            sn.off_ms = now_ms;
            prog_node_off_pressed();
        }
        /* The holds that run, and any begun in the 500ms after: the node
         * takes no ON of a hold that begins sooner (node_srv_grant.h,
         * NSG_OFF_MS), and its refusal would end the start as an error. */
        if (sn.off_any) {
            ui_hold_node_off();
            sn.off_any = (uint32_t)(now_ms - sn.off_ms) < SRVN_OFF_HOLD_MS;
        }
    } else {
        memset(&next, 0, sizeof(next));
    }
    remember(&next);
    next.win_age_ms = 0u;    /* moves every call; freshness is win_fresh */
    if (!srvn_up(&next)) {
        sn.seq_known = false;
        sn.mv_raise = false;
        sn.mv_pend = false;
        drop_kind(SRVN_REQ_SETMV);
    }
    if (!srvn_win(&next) || next.w.wins < sn.view.w.wins) {
        /* No current window: the link ended, the node went, another was
         * bound, or the stream stalled; or the stream's count fell, a new
         * stream between two views.  The traces start again with the next
         * window, so no line joins two links or hides a gap. */
        srvn_graph_reset(&sn.graph);
        sn.rows_n = 0;
    }
    /* The log: the logger's word, the new windows each with its state,
     * then the view's step (the node gone, AUTO LOGS off), then its level
     * for the logger. */
    log_word();
    if (srvn_win(&next)) {
        drain(&next);
    }
    const srv_log_in_t in = log_in(&next);
    srv_log_step(&sn.log, &in);
    srv_log_tell(&sn.log, &sn.log_io);
    mv_settle(&next, now_ms);
    news(&next);
    /* Before the runs' steps: what stops one is read from the view, and a STOP
     * that comes with an OFF is seen with it (svs_run_watch()). */
    sn.view_ms = now_ms;
    /* next is copied whole from the view, padding included: a padding
     * byte costs a repaint at most. */
    /* NOLINTNEXTLINE(bugprone-suspicious-memory-comparison) */
    if (memcmp(&next, &sn.view, sizeof(next)) != 0) {
        sn.view = next;
        srvn_screen_invalidate();
    }
    sn_ext_view(&next, now_ms);
    if (!sn.mv_raise && !sn.mv_pend) {
        sn.mv = srvn_set_mv(&next);
    }
}

/* ----------------------------------------------------------- the screen */

/** @brief The screen's state at start. */
static void reset(void)
{
    /* The log's sink is the panel's, set once at the start. */
    const srv_log_io_t io = sn.log_io;
    void (*card)(void *ctx, srv_log_card_t *out) = sn.log_card;
    void *ctx = sn.log_ctx;
    memset(&sn, 0, sizeof(sn));
    sn_ext_reset();
    sn.log_io = io;
    sn.log_card = card;
    sn.log_ctx = ctx;
    sn.chan = -1;
    sn.list = -1;
    ui_hold_reset(&sn.hold);
    drop_press();
}

/** @brief Shown: nothing held, CHANNELS' list closed. */
static void enter(void)
{
    drop_press();
    ui_hold_reset(&sn.hold);
    sn.list = -1;
    sn.mv_raise = false;
    /* mv_pend stands: a write out is followed to its read-back, open or
     * not (srvn_screen_set_view() runs while the screen is closed too). */
    sn.arm_asked = false;
    srvn_screen_invalidate();
}

/** @brief Left: the node to SAFE when it is ARMED, asks, or an ARM went
 *         out from this screen without a SAFE after it.  While it is linked
 *         and sends no frame its last one counts, and with none on this link
 *         a SAFE goes out.  A last frame that read SAFE sends none: the node
 *         arms only on an ARM of this link, and a SAFE takes the panel's own
 *         bench to SAFE too (srv_pair.h).  The rail and the ports stay as
 *         they are. */
static void leave(void)
{
    sn_ext_leave();
    if (sn.press_hold) {
        (void)ui_hold_left(&sn.hold);
    }
    drop_press();
    ui_hold_reset(&sn.hold);
    sn.list = -1;
    sn.mv_raise = false;
    /* An ARM handed out may not show in the view yet: SAFE follows it, and
     * one still queued is dropped (ask()). */
    const bool unseen = srvn_takes_off(&sn.view) && !sn.seen.known;
    if (sn.seen.arm || sn.arm_asked || unseen) {
        ask(SRVN_REQ_SAFE, 0u, 0u);
    }
}

/** @brief The home tag: the list closes, then the channel view.
 *  @return true when a level closed. */
static bool back(void)
{
    if (sn_ext_back()) {
        srvn_screen_invalidate();
        return true;
    }
    if (sn.list >= 0) {
        sn.list = -1;
        srvn_screen_invalidate();
        return true;
    }
    if (sn.chan >= 0) {
        sn.chan = -1;
        srvn_screen_invalidate();
        return true;
    }
    return false;
}

/** @brief The list covers the body.  @return true while it is open. */
static bool covered(void) { return sn.list >= 0 || sn_ext_covered(); }

/**
 * @brief An OFF's press under the alert band or the guide.
 * @param x The press.  @param y The press.
 * @return true on an OFF in its OFF state; ALL PORTS OFF in every state.
 */
static bool safe_at(int x, int y)
{
    int k = 0;
    const srvn_part_t p = part_at(x, y, &k);
    return sn_is_off(p, k);
}

/** @brief Drawn whole once per framebuffer and through a hold.
 *  @param c The canvas.  @param buffer_index The buffer. */
static void render(gfx_canvas_t *c, int buffer_index)
{
    if (ui_cache_holds(&sn.drawn, buffer_index)) {
        return;
    }
    gfx_clear(c, UI_BG);
    if (sn.chan >= 0) {
        sn_draw_channel(c);
    } else if (sn.tab == SRVN_TAB_PASS) {
        sn_draw_pass(c);
    } else if (sn.tab == SRVN_TAB_POWER) {
        sn_draw_power(c);
    } else if (sn.tab == SRVN_TAB_GRAPH) {
        sn_draw_graph(c);
    } else if (sn.tab == SRVN_TAB_LOG) {
        sn_draw_log(c);
    } else if (sn.tab == SRVN_TAB_TEST) {
        sn_draw_test(c);
    } else if (sn.tab == SRVN_TAB_BUS) {
        sn_draw_bus(c);
    } else {
        sn_draw_channels(c);
    }
    sn_draw_frame(c);
    if (sn.list >= 0) {
        sn_draw_list(c);
    }
    ui_hold_ghost(c, &sn.hold);
    ui_cache_drew(&sn.drawn, buffer_index,
                  sn.hold.flash_ms > 0 || sn.hold.down);
}

const char *srvn_screen_name(void) { return TR(SVN_TITLE); }

/** @brief The screen, for the router. */
static const ui_screen_t k_screen = {
    .title   = "SERVO NODE",
    .title_now = srvn_screen_name,
    .reset   = reset,
    .enter   = enter,
    .leave   = leave,
    .tick    = tick,
    .event   = event,
    .cancel  = cancel,
    .render  = render,
    .back    = back,
    .safe_at = safe_at,
    .covered = covered,
    .help_count = srvn_help_count,
    .help_page  = srvn_help_page,
    .invalidate = srvn_screen_invalidate,
    .parent = SCREEN_SERVO,
    .la_ok = true,
};

const ui_screen_t *srvn_screen(void) { return &k_screen; }
