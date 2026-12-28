/**
 * @file
 * @brief SERVO NODE's views for tools/render_ui.py (render_srvn.h).
 *
 * The node is a rsn9 on board 4, protocol 4.45, linked with an ARM held on
 * its screen, VIN 14.95V, the rail at its 6.00V set point, 20 window
 * packets a second with 3 gaps.  S1 to S5 and S7 are PASS-THROUGH, S6 and
 * S9 BENCH, S8 OFF; S1 to S6 have port power, S8 has a BEC of 5.12V, S5's
 * receiver is lost.
 *
 * - snode: CHANNELS, the node ARMED, S1 to S6 live.
 * - snode-source: CHANNELS, SAFE, the rail off, S6's source list open.
 * - snode-pass: PASS, ARMED.
 * - snode-power: POWER, SAFE, the rail on.
 * - snode-raise: POWER after +0.1 three times with the rail on: the
 *   set point's tag reads HOLD 2s: SET 6.30V.
 * - snode-channel: S2's channel view with 10s of its traces.
 * - snode-fault: CHANNELS after a critical trip on S4: the rail and the
 *   ports off, SAFE, the alert.
 * - snode-graph: GRAPH, ARMED, current over 10s; window 4150 lost.
 * - snode-graph-pulse: GRAPH, pulse in and out over 60s.
 * - snode-graph-volt: GRAPH, port voltage on one scale for all 9.
 * - snode-log: LOG, an auto log RSRV007.CSV running in BENCH/LOGS.
 * - snode-log-ended: LOG, SAFE, a manual log RSRV008.CSV closed in
 *   USER/LOGS.
 * - servo-hub-node: the SERVO hub with the node bound and linked;
 *   -connecting and -taken: with the longest name beside CONNECTING, and
 *   the state too long to stand beside it.
 * - snode-off, snode-pass-off, snode-power-off, snode-graph-off,
 *   snode-channel-off: those tabs and S2's channel view, SAFE with the rail
 *   and every port off, under the guide's pages (render_help.c).
 * - snode-test*: TEST, posed by render_srvn_test.c.
 * - snode-bus*: BUS, posed by render_srvn_bus.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_srvn.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "link_pages_power.h"
#include "link_pw_names.h"
#include "link_version.h"
#include "settings.h"
#include "srvn_push.h"
#include "srvn_screen.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "../../shared/ui/servo_node/srvn_screen_test.h"

bool render_srvn_view(const char *view)
{
    return strcmp(view, "snode") == 0 || strncmp(view, "snode-", 6) == 0
           || strncmp(view, "servo-hub-node", 14) == 0;
}

/**
 * @brief A tap of contact 1 at the center of a part, through the router.
 * @param p The part.  @param k Its index.
 */
static void tap_part(srvn_part_t p, int k)
{
    const gfx_rect_t r = srvn_part_rect(p, k);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(r.y + r.h / 2 + UI_BAND_H),
                                   .strength = 40 } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

/** @brief The window the radio loses in a view; UINT32_MAX none. */
static uint32_t s_lost = UINT32_MAX;

/** @brief The logger's word the LOG views show. */
static srv_log_card_t s_word;

/** @brief The rows' sink: taken and forgotten. */
static bool post(void *ctx, const srv_log_req_t *r)
{
    (void)ctx;
    (void)r;
    return true;
}

/** @brief The logger's word. */
static void word(void *ctx, srv_log_card_t *out)
{
    (void)ctx;
    *out = s_word;
}

/** @brief The clock the views are taken at, ms. */
#define NOW 600000u

/**
 * @brief The node's view at window @p i.
 * @param v     Receives it.
 * @param i     The window's number.
 * @param armed The node ARMED, else SAFE.
 * @param rail  The rail on.
 */
static void node(srv_view_t *v, unsigned i, bool armed, bool rail)
{
    /* The stream goes on from the view before: its ring and count. */
    static srv_win_t keep;
    if (i == 0u) {
        memset(&keep, 0, sizeof(keep));
    } else {
        keep = v->w;
    }
    memset(v, 0, sizeof(*v));
    memcpy(v->w.ring, keep.ring, sizeof(keep.ring));
    v->w.wins = keep.wins;
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->alive = true;
    v->win_st = (uint8_t)SRV_WINS_ON;
    v->pw_st = (uint8_t)SRV_WINS_ON;
    v->win_fresh = true;
    v->pw_fresh = true;
    rcnode_srv_t *f = &v->f;
    f->panel = RCNODE_SRV_LINKED;
    f->arm = armed ? RCNODE_SRV_ARMED : RCNODE_SRV_SAFE;
    f->flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED
               | (rail ? RCNODE_SF_RAIL : 0u);
    f->board = 4u;
    f->minor = LINK_PROTOCOL_MINOR;
    f->fitted = 0x01FFu;
    f->port_on = rail ? 0x003Fu : 0u;
    f->rail_mv = rail ? 6020u : 0u;
    f->vin_mv = 14950u;
    rcnode_srv_pw_t *p = &v->pw;
    p->set_mv = 6000u;
    p->state = rail ? LINK_PW_STATE_RUN : LINK_PW_STATE_OFF;
    p->check = 0x01FFu | LINK_PW_CK_CHECKED | LINK_PW_CK_TESTED;
    p->want = rail ? 0x003Fu : 0u;
    p->bec = 0x0080u;
    srv_win_t *w = &v->w;
    w->per_s = 20u;
    w->gaps = 3u;
    rcnode_srv_win_t xw;
    memset(&xw, 0, sizeof(xw));
    rcnode_srv_win_t *x = &xw;
    x->num = (uint16_t)(4000u + i);
    x->state = f->arm;
    x->flags = RCNODE_SWF_SENSE | RCNODE_SWF_PASS | RCNODE_SWF_IOMCU;
    x->active = 0x01FFu & ~0x0080u;
    x->lost = 0x0010u;
    x->have_i = rail ? 0x003Fu : 0u;
    x->have_v = rail ? 0x003Fu : 0x0080u;
    /* S1 to S5 and S7 PASS-THROUGH, S6 and S9 BENCH, S8 OFF. */
    static const uint8_t k_src[RCNODE_SRV_CH] = { 1, 1, 1, 1, 1, 2, 1, 0, 2 };
    static const uint16_t k_in[RCNODE_SRV_CH] = { 1502, 1711, 1104, 1898, 0, 0,
                                                  1500, 0, 0 };
    static const int16_t k_ma[RCNODE_SRV_CH] = { 210, 480, 120, 950, 30, 180,
                                                 0, 0, 0 };
    static const int16_t k_pk[RCNODE_SRV_CH] = { 840, 1920, 400, 2710, 610, 520,
                                                 0, 0, 0 };
    const double t = (double)i * 0.05;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        x->src |= (uint32_t)k_src[k] << (2u * k);
        rcnode_srv_ch_t *c = &x->ch[k];
        unsigned in = k_in[k];
        if (k == 1u && in != 0u) {
            in = (unsigned)(1500.0 + 300.0 * sin(t * 0.9));
        }
        c->in_us = (uint16_t)in;
        c->out_us = !armed ? 0u
                    : k_src[k] == 1u ? (uint16_t)(in != 0u ? in + (k == 3u ? 1u : 0u) : 0u)
                    : k_src[k] == 2u && k == 5u ? 1500u : 0u;
        if (rail && k < 6u) {
            double ma = k_ma[k];
            if (k == 1u) {
                ma = 120.0 + 900.0 * fabs(sin(t * 0.9 + 0.3)) * (fmod(t, 3.0) < 1.6 ? 1.0 : 0.2);
            }
            c->mean_ma = (int16_t)ma;
            c->max_ma = (int16_t)(ma * 1.6);
            c->mean_mv = (uint16_t)(6010u - (unsigned)k_ma[k] / 30u);
        }
        if (k == 7u) {
            c->mean_mv = 5120u;
        }
        w->peak_ma[k] = rail ? k_pk[k] : 0;
    }
    if (i != s_lost) {
        srvn_push(v, x, NOW - 10000u + i * 50u);
    } else {
        v->w.win = *x;   /* the window the radio lost: in no ring */
        v->w.have_win = true;
    }
    w->have_pst = true;
    w->pst_ms = NOW;
    w->pst.glitches = 3u;
    static const uint16_t k_period[RCNODE_SRV_CH] = { 20000, 20000, 20000, 20000, 0,
                                                      0, 11000, 0, 0 };
    static const uint16_t k_missed[RCNODE_SRV_CH] = { 0, 0, 2, 0, 41, 0, 0, 0, 0 };
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        w->pst.in[k].period_us = k_period[k];
        w->pst.in[k].missed = k_missed[k];
        w->pst.in[k].frames = k_period[k] != 0u ? (uint16_t)(5132u - k_missed[k])
                               : k == 4u ? 3310u : 0u;
    }
    w->pst.in[6].frames = 9331u;
}

void render_srvn_pose(const char *full)
{
    if (!render_srvn_view(full)) {
        return;
    }
    /* `-off`: the view SAFE, its rail and every port off. */
    char view[40];
    (void)snprintf(view, sizeof(view), "%s", full);
    const size_t len = strlen(view);
    const bool all_off = len > 4u && strcmp(view + len - 4u, "-off") == 0;
    if (all_off) {
        view[len - 4u] = '\0';
    }
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, "D4:F9:8D:12:5B:20 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-5B20");
    if (strncmp(view, "snode-test", 10) == 0) {
        render_srvn_test_pose(view);
        return;
    }
    if (strncmp(view, "snode-bus", 9) == 0) {
        render_srvn_bus_pose(full);
        return;
    }
    const bool graph = strncmp(view, "snode-graph", 11) == 0;
    const bool armed = !all_off
                       && (strcmp(view, "snode") == 0 || strcmp(view, "snode-pass") == 0
                           || strcmp(view, "snode-channel") == 0 || graph
                           || strcmp(view, "snode-log") == 0);
    static const srv_log_io_t k_io = { post, NULL, NULL };
    memset(&s_word, 0, sizeof(s_word));
    srvn_screen_set_log_io(&k_io, word, NULL);
    const bool rail = !all_off && strcmp(view, "snode-source") != 0
                      && strcmp(view, "snode-fault") != 0;
    const bool ended = strcmp(view, "snode-log-ended") == 0;
    const unsigned views = graph ? 1200u : ended ? 300u : 200u;
    s_lost = graph ? 1150u : UINT32_MAX;
    srv_view_t v;
    for (unsigned i = 0; i < views; ++i) {
        node(&v, i, armed, rail);
        if (ended && i == 40u) {
            tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
            tap_part(SRVN_P_LOG_RUN, 0);    /* START LOG */
            s_word.id = srvn_screen_log()->id;
            s_word.st = SRV_LOG_CARD_OPEN;
            snprintf(s_word.name, sizeof(s_word.name), "RSRV008.CSV");
            snprintf(s_word.dir, sizeof(s_word.dir), "USER/LOGS");
        }
        if (ended && i == 280u) {
            tap_part(SRVN_P_LOG_RUN, 0);    /* STOP LOG */
            s_word.st = SRV_LOG_CARD_CLOSED;
            s_word.rows = 240u;
        }
        if (i == 1u && !ended) {
            s_word.id = 1u;
            s_word.st = SRV_LOG_CARD_OPEN;
            snprintf(s_word.name, sizeof(s_word.name), "RSRV007.CSV");
            snprintf(s_word.dir, sizeof(s_word.dir), "BENCH/LOGS");
        }
        srvn_screen_set_view(&v, NOW);
    }
    if (strncmp(view, "servo-hub-node-", 15) == 0) {
        v.link = (uint8_t)(strcmp(view + 15, "taken") == 0
                               ? SRV_LINK_TAKEN : SRV_LINK_CONNECTING);
        v.fresh = false;
        srvn_screen_set_view(&v, NOW);
    }
    if (strcmp(view, "snode-fault") == 0) {
        /* The trip: CRIT_N and S4's alert flag, the rail stopped. */
        v.f.tripped = (uint16_t)(LINK_PW_TRIP_CF(3) | LINK_PW_TRIP_CRIT_N
                                 | LINK_PW_TRIP_RAIL);
        v.pw.state = LINK_PW_STATE_FAULT;
        v.pw.reason = LINK_PW_REASON_CRIT;
        v.w.peak_ma[3] = 4000;
        v.trips = 1u;
        srvn_screen_set_view(&v, NOW);
    }
    if (strcmp(view, "snode-pass") == 0) {
        tap_part(SRVN_P_TAB, SRVN_TAB_PASS);
    } else if (strcmp(view, "snode-power") == 0 || strcmp(view, "snode-raise") == 0) {
        tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
        for (int n = 0; n < 3 && strcmp(view, "snode-raise") == 0; ++n) {
            tap_part(SRVN_P_MV_UP, 0);
        }
    } else if (strcmp(view, "snode-source") == 0) {
        tap_part(SRVN_P_SRC, 5);
    } else if (strcmp(view, "snode-channel") == 0) {
        tap_part(SRVN_P_ROW, 1);
    } else if (graph) {
        tap_part(SRVN_P_TAB, SRVN_TAB_GRAPH);
        if (strcmp(view, "snode-graph-pulse") == 0) {
            tap_part(SRVN_P_SPAN, 1);
            tap_part(SRVN_P_QTY, 1);
        } else if (strcmp(view, "snode-graph-volt") == 0) {
            tap_part(SRVN_P_QTY, 2);
            tap_part(SRVN_P_SCALE, 0);
        }
    } else if (strcmp(view, "snode-log") == 0) {
        tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
        tap_part(SRVN_P_LOG_NEXT, 0);
    }
}
