/**
 * @file
 * @brief Renders the display node's screen from a fixed model to a PPM
 *        (portable pixmap) image: the pixels the node's frame holds, drawn
 *        by the code the node runs (firmware/node/main/screen/node_view.c).
 *        Driven by tools/render_node.py, whose committed images CI
 *        compares with the current render.
 *
 *     render_node <out.ppm> <scene> <en|de>
 *
 * Scenes: values, no-sensor (node_view.c); splash, setup-list,
 * setup-page2, setup-page3, setup-page4, setup-name, setup-digits,
 * setup-scan, setup-addr, setup-board, setup-shunt, setup-factor,
 * setup-screen, setup-light, setup-range
 * (node_setup_view.c); graph-idle, graph-run,
 * graph-peak, graph-temps, graph-light, graph-light-temp (node_gview.c,
 * the F5B replay of f5b_replay.c on a 125µΩ shunt; the LIGHT chip from
 * node_light.c, LIGHT OFF but in the graph-light scenes); srv-1, srv-3,
 * srv-6, srv-9, srv-none, srv-chan, srv-hold, srv-splash, srv-bad-fw, srv-menu,
 * srv-menu-busy, srv-info, srv-lang, srv-bright, srv-rail-on, srv-rail-fault,
 * srv-refused, srv-port, srv-ask, srv-run, srv-run-all, srv-run-next, srv-free, srv-bond, srv-bond-open, srv-bond-cmp (the
 * servo node's screen, node_srv_draw.c and node_srv_bscr.c, over
 * board 3's or board 4's pages as fixed below).
 * English is the node without a link; German is the node linked to a
 * panel set to German, or on the splash and SETUP the last panel's
 * language.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "f5b_replay.h"
#include "ina228.h"
#include "node_gview.h"
#include "node_light.h"
#include "node_setup.h"
#include "node_setup_view.h"
#include "node_srv_draw.h"
#include "node_srv_poll.h"
#include "node_srv_spl.h"
#include "link_pw_names.h"
#include "node_srv_rail.h"
#include "node_srv_view.h"
#include "node_store.h"
#include "node_view.h"
#include "link_pages_bench.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_pages_sense_map.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "link_version.h"
#include "rcbench_version.h"
#include "render_versions.h"

/** @brief The frame. */
static gfx_color_t s_fb[NV_W * NV_H];

/**
 * @brief Write the frame as a binary PPM.
 * @param path the file
 * @return 0, or 1 when it cannot be written
 */
static int write_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        perror(path);
        return 1;
    }
    fprintf(f, "P6\n%d %d\n255\n", NV_W, NV_H);
    for (int i = 0; i < NV_W * NV_H; ++i) {
        uint8_t rgb[3];
        gfx_unpack(s_fb[i], &rgb[0], &rgb[1], &rgb[2]);
        fwrite(rgb, 1, 3, f);
    }
    return fclose(f) == 0 ? 0 : 1;
}

/**
 * @brief A run on a 6S pack: windows from 0.2A at rest to 68.4A.
 * @param m Receives the values.
 */
static void run_values(nv_model_t *m)
{
    nv_stats_t s;
    nv_stats_init(&s);
    nv_stats_add(&s, 25150, 200000);
    nv_stats_add(&s, 21480, 68400000);
    nv_stats_frame(&s, &m->f);
    nv_stats_add(&s, 22180, 35240000);
    nv_stats_add(&s, 22200, 35160000);
    nv_stats_frame(&s, &m->f);
}

/**
 * @brief A scan of the display board's bus: the codec at 0x18, the touch
 *        controller at 0x38, INA228s at 0x40 and 0x45, TMP1075s at 0x48
 *        and 0x49.
 * @param r Receives it.
 */
static void bus_scan(nscan_t *r)
{
    static const uint8_t k_addr[] = { 0x18u, 0x38u, 0x40u, 0x45u, 0x48u, 0x49u };
    memset(r, 0, sizeof *r);
    r->done = true;
    for (size_t i = 0; i < sizeof k_addr; ++i) {
        const uint8_t a = k_addr[i];
        r->answered[a >> 3] = (uint8_t)(r->answered[a >> 3] | (1u << (a & 7u)));
    }
    r->ina228[0x40 >> 3] = (uint8_t)((1u << (0x40 & 7u)) | (1u << (0x45 & 7u)));
    r->n = (uint8_t)sizeof k_addr;
    r->n_ina228 = 2u;
    r->tmp1075[0x48 >> 3] = (uint8_t)((1u << (0x48 & 7u)) | (1u << (0x49 & 7u)));
    r->n_tmp1075 = 2u;
}

/**
 * @brief Tap a target's middle.
 * @param s The state.  @param t The target.  @param now The clock.
 */
static void tap(ns_t *s, int t, uint32_t now)
{
    gfx_rect_t r;
    if (ns_box(s, t, &r)) {
        (void)ns_tap(s, r.x + r.w / 2, r.y + r.h / 2, now);
    }
}

/**
 * @brief Render a splash or SETUP scene.
 * @param scene The scene's name.
 * @param lang  RCNODE_LANG_*.
 * @return 0, or 1 for a scene that is none of these.
 */
static int setup_scene(const char *scene, uint8_t lang)
{
    nst_vals_t v;
    memset(&v, 0, sizeof v);
    strcpy(v.name, "XT90 MAIN");
    v.i228 = 0x45u;
    v.shunt = 500u;
    v.factor = 4030u;
    v.reversed = true;
    if (strcmp(scene, "setup-not-readable") == 0) {
        v.i228 = NST_I228_UNREAD;
        v.shunt = NST_SHUNT_UNREAD;
        v.factor = NST_FACTOR_UNREAD;
    }
    const uint8_t fw[4] = { RCBENCH_VERSION_MAJOR, RCBENCH_VERSION_MINOR,
                            RCBENCH_VERSION_PATCH, 0u };
    ns_t s;
    ns_init(&s, &v, lang, fw, 0u);
    uint32_t now = 3500u;
    if (strcmp(scene, "splash") != 0) {
        tap(&s, NS_T_SETUP, now);
        nscan_t r;
        bus_scan(&r);
        ns_scan_done(&s, &r);
    }
    if (strcmp(scene, "setup-name") == 0) {
        tap(&s, NS_T_ROW0, now);
        tap(&s, NS_T_KEY0 + 0, now);           /* "Q" */
        tap(&s, NS_T_KEY0 + 4, now);           /* "T" */
    } else if (strcmp(scene, "setup-digits") == 0) {
        tap(&s, NS_T_ROW0, now);
        tap(&s, NS_T_KEY0 + NS_KB_PAGE, now);
        tap(&s, NS_T_KEY0 + NS_KB_SPACE, now);
        tap(&s, NS_T_KEY0 + 27, now);          /* "2" */
    } else if (strcmp(scene, "setup-page2") == 0
               || strcmp(scene, "setup-not-readable") == 0) {
        tap(&s, NS_T_PAGE, now);
    } else if (strcmp(scene, "setup-page3") == 0) {
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_PAGE, now);
    } else if (strcmp(scene, "setup-page4") == 0
               || strcmp(scene, "setup-scan") == 0) {
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_PAGE, now);
        if (strcmp(scene, "setup-scan") == 0) {
            tap(&s, NS_T_ROW0, now);
        }
    } else if (strcmp(scene, "setup-addr") == 0) {
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_ROW0 + 1, now);
    } else if (strcmp(scene, "setup-board") == 0) {
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_ROW0, now);
    } else if (strcmp(scene, "setup-factor") == 0) {
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_ROW2, now);
    } else if (strcmp(scene, "setup-shunt") == 0) {
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_ROW0 + 1, now);
        tap(&s, NS_T_KEY0 + NS_KP_CLR, now);
        tap(&s, NS_T_KEY0 + 2, now);
        tap(&s, NS_T_KEY0 + 0, now);
        tap(&s, NS_T_KEY0 + NS_KP_OK, now);    /* 20uΩ: refused */
    } else if (strcmp(scene, "setup-screen") == 0) {
        tap(&s, NS_T_ROW0 + 1, now);
    } else if (strcmp(scene, "setup-light") == 0) {
        tap(&s, NS_T_ROW2, now);
    } else if (strcmp(scene, "setup-range") == 0) {
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_PAGE, now);
        tap(&s, NS_T_ROW2, now);
    } else if (strcmp(scene, "setup-list") != 0
               && strcmp(scene, "splash") != 0) {
        return 1;
    }
    gfx_canvas_t c;
    nsv_t view;
    gfx_canvas_init(&c, s_fb, NV_W, NV_H, 0);
    nsv_init(&view);
    (void)nsv_render(&view, &c, &s, now);
    return 0;
}

/** @brief The graph model of the graph scenes. */
static ng_t s_graph;
/** @brief The graph screen's model. */
static ngv_model_t s_gm;

/**
 * @brief Render a graph scene: 5s at rest, then the F5B run up to a time;
 *        the cards the means of the last 100ms; CHARGE and ENERGY every
 *        500ms from the replay's integral on 125µΩ (625µC and 32mJ a step).
 * @param scene The scene's name.
 * @param lang  RCNODE_LANG_*.
 * @param linked A panel is linked.
 * @return 0, or 1 for a scene that is none of these.
 */
static int graph_scene(const char *scene, uint8_t lang, bool linked)
{
    int end_ms = 0;
    uint8_t light = NST_LIGHT_OFF;
    const bool temps = strcmp(scene, "graph-temps") == 0
                       || strcmp(scene, "graph-light-temp") == 0;
    if (strcmp(scene, "graph-run") == 0) {
        end_ms = 600;
    } else if (strcmp(scene, "graph-light") == 0) {
        end_ms = 1000;
        light = NST_LIGHT_POWER;
    } else if (strcmp(scene, "graph-peak") == 0 || temps) {
        end_ms = 1500;
        light = strcmp(scene, "graph-light-temp") == 0 ? NST_LIGHT_TEMP
                                                       : NST_LIGHT_OFF;
    } else if (strcmp(scene, "graph-not-readable") == 0) {
        end_ms = -5000;     /* no window */
    } else if (strcmp(scene, "graph-idle") != 0) {
        return 1;
    }
    ina228_cal_t cal;
    (void)ina228_calibrate(125u, 300000u, &cal);
    ng_init(&s_graph);
    nv_stats_t st;
    nv_stats_init(&st);
    rcnode_pwr_acc_t acc;
    memset(&acc, 0, sizeof acc);
    acc.flags = RCNODE_AF_CHARGE_OK | RCNODE_AF_ENERGY_OK | RCNODE_AF_ONLINE;
    double q_uc = 0.0;
    double e_mj = 0.0;
    int k = 0;
    for (int t = -4980; t <= end_ms; t += 20, ++k) {
        rcnode_pwr_win_t w;
        f5b_window((int64_t)t * 1000, (uint32_t)(10000000 + t * 1000), &w);
        ng_window(&s_graph, &w);
        if (end_ms - t < 100) {
            nv_stats_window(&st, &w);
        }
        const double v = (double)w.v_mean * 0.002;
        q_uc += (double)w.i_mean * 0.02;
        e_mj += v * (double)w.i_mean * 0.02 / 1000.0;
        if (k % 25 == 24) {
            acc.charge = (uint64_t)(q_uc / 625.0);
            acc.energy = (uint64_t)(e_mj / 32.0);
            ng_acc(&s_graph, &acc, &cal);
        }
    }
    memset(&s_gm, 0, sizeof s_gm);
    s_gm.lang = lang;
    s_gm.linked = linked;
    nv_stats_frame(&st, &s_gm.f);
    s_gm.unread = strcmp(scene, "graph-not-readable") == 0 ? NST_CH_I228 : 0u;
    ngv_fill(&s_gm, &s_graph);
    if (temps) {
        /* Readings across the tiles' colour stops, one sensor lost. */
        static const int32_t k_mdeg[NGV_TILES] = { 24000, 25500, 31000, 36000,
                                                   48000, 62000, 0, 71000 };
        for (int i = 0; i < NGV_TILES; ++i) {
            s_gm.temp[i].ok = i != 6;
            s_gm.temp[i].mdeg = k_mdeg[i];
        }
    }
    /* The LIGHT chip as the firmware fills it (node_disp.c). */
    ls_input_t in;
    nl_input(&s_graph, s_gm.temp, NGV_TILES, &in);
    nl_chip(light, lang, &in, &s_gm.chip);
    gfx_canvas_t c;
    ngv_view_t view;
    gfx_canvas_init(&c, s_fb, NV_W, NV_H, 0);
    ngv_view_init(&view);
    (void)ngv_render(&view, &c, &s_gm);
    return 0;
}

/**
 * @brief Give an output to the panel: SOURCE BENCH and a servo PWM slot.
 * @param v The view.
 * @param k The output, 0 for S1.
 */
static void srv_bench(node_srv_view_t *v, unsigned k)
{
    uint16_t *r = &v->outputs[k * LINK_OS_STRIDE];
    r[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    r[LINK_OS_PIN] = nsb_pin((uint8_t)v->board, k);
    r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
    r[LINK_OS_RATE_HZ] = 50u;
    v->pass[LINK_PA_SOURCE(k)] = LINK_PA_SRC_BENCH;
    v->pass[LINK_PA_IN_US(k)] = 0u;
    v->pass_stat[LINK_PT_PERIOD0 + k] = 0u;
    v->pass_stat[LINK_PT_MISSED0 + k] = 0u;
}

/**
 * @brief A servo node's view of board 3: linked, every page read, the rail
 *        on at 6.00V from the PD mini, none of its outputs bound.  The first
 *        @p n are on PASS-THROUGH with a receiver on them, each with a window
 *        of its own; the rest on BENCH, as board 3 starts, and so not active.
 *        Board 4 (srv_board4()) starts with all nine on PASS-THROUGH
 *        (thru_default()), so its scenes have n = 9.
 * @param v Receives it.
 * @param n Active outputs.
 */
static void srv_view(node_srv_view_t *v, unsigned n)
{
    static const uint16_t k_ma[9] = { 420, 880, 310, 50, 1360, 190, 640, 270, 980 };
    static const uint16_t k_us[9] = { 1497, 1612, 1388, 1500, 1720, 1455, 1530, 1250, 1810 };
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = 3u;
    v->pol.panel = NODE_SRV_LINKED;
    v->pol.accepted = true;
    v->identity[LINK_ID_HARDWARE] = 3u;
    v->identity[LINK_ID_PROTOCOL_MINOR] = 41u;
    v->power[LINK_PW_RAIL] = 1u;
    v->power[LINK_PW_PORT_ON] = LINK_PW_PORT_ALL;
    v->supply[LINK_SP_FLAGS] = LINK_SP_ONLINE | LINK_SP_ON;
    v->supply[LINK_SP_V_MV] = 6000u;
    v->supply[LINK_SP_VIN_MV] = 15020u;
    v->win_a[LINK_SX_FLAGS] = LINK_SX_HAVE;
    v->need_rows = node_srv_screen_rows(3u, 41u, 0u);
    v->read_rows = v->need_rows;
    v->prog[LINK_PG_COUNT] = 4u;
    for (unsigned q = 0; q < 4u; ++q) {
        v->prog[LINK_PG_REG(q, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
        v->prog[LINK_PG_FUNC(q)] = LINK_PG_FN_NONE;
    }
    for (unsigned k = 0; k < 9u; ++k) {
        v->pass[LINK_PA_SOURCE(k)] = k < n ? LINK_PA_SRC_PASS : LINK_PA_SRC_BENCH;
        v->chan_cfg[k * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    }
    for (unsigned k = 0; k < n; ++k) {
        v->pass[LINK_PA_OUT_US(k)] = k_us[k];
        v->pass[LINK_PA_IN_US(k)] = k_us[k];
        v->pass_stat[LINK_PT_PERIOD0 + k] = 20000u;
        v->pass_stat[LINK_PT_MISSED0 + k] = k == 1u ? 3u : 0u;
        uint16_t *page = k < 6u ? v->win_a : v->win_b;
        const unsigned e = k % 6u;
        page[LINK_SX_E(e, LINK_SX_E_FLAGS)] = LINK_SX_E_CURRENT | LINK_SX_E_VOLTAGE;
        page[LINK_SX_E(e, LINK_SX_E_MEAN_MA)] = k_ma[k];
        page[LINK_SX_E(e, LINK_SX_E_MAX_MA)] = (uint16_t)(k_ma[k] * 3u);
        page[LINK_SX_E(e, LINK_SX_E_MEAN_MV)] = (uint16_t)(6040u - 10u * k);
    }
}

/**
 * @brief 10s of traces as the mock-up draws them, and the peaks.
 * @param t Receives them.
 * @param v The view: each output's mean current.
 */
static void srv_traces(nss_trace_t *t, const node_srv_view_t *v)
{
    nss_trace_init(t);
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        const uint16_t *page = k < 6u ? v->win_a : v->win_b;
        const double base = (double)page[LINK_SX_E(k % 6u, LINK_SX_E_MEAN_MA)];
        const double ph = 1.7 * (double)k;
        if (base <= 0.0) {
            continue;               /* no power: a line on 0A */
        }
        for (unsigned i = 0; i < NSS_TRACE_N; ++i) {
            const double s = 10.0 * (double)i / (double)NSS_TRACE_N;
            double y = base + 0.18 * base * sin(s * 2.1 + ph) + 60.0 * sin(s * 7.3 + ph * 2.0);
            if (k == 4u && s > 6.2 && s < 7.4) {
                y += 1200.0 * sin((s - 6.2) / 1.2 * 3.14159265);
            }
            if (k == 1u && s > 2.0 && s < 2.9) {
                y += 1300.0 * sin((s - 2.0) / 0.9 * 3.14159265);
            }
            t->ma[k][i] = (int16_t)(y < 0.0 ? 0.0 : y);
        }
        t->peak[k] = 3 * (int32_t)base;
    }
    t->count = NSS_TRACE_N;
    t->head = 0u;
}

/**
 * @brief Turn a board 3 view into board 4's: the servo node(9x) at protocol
 *        4.44, its rail controller running at 5.02V from VIN 15.02V,
 *        every port switch found.
 * @param v The view.
 */
static void srv_board4(node_srv_view_t *v)
{
    v->board = 4u;
    v->identity[LINK_ID_HARDWARE] = 4u;
    v->identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
    v->power[LINK_PW_STATE] = LINK_PW_STATE_RUN;
    v->power[LINK_PW_RAIL_V_MV] = 5020u;
    v->power[LINK_PW_VIN_MV] = 15020u;
    v->power[LINK_PW_FITTED] = LINK_PW_PORT_ALL;
    v->power[LINK_PW_PORT_WANT] = LINK_PW_PORT_ALL;
    v->power[LINK_PW_CHECK] = (uint16_t)(LINK_PW_CK_CHECKED | LINK_PW_CK_TESTED
                                         | LINK_PW_PORT_ALL);
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        v->chan_cfg[k * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
        v->chan_cfg[k * LINK_CC_STRIDE + LINK_CC_MIN_US] = 1000u;
        v->chan_cfg[k * LINK_CC_STRIDE + LINK_CC_MAX_US] = 2000u;
        v->channels[k] = (uint16_t)(300u + 100u * k);
    }
}

/**
 * @brief Make the readings those of the view's power and state: an output
 *        whose port has no power draws nothing and reads 0V, and a node that
 *        is not ARMED sends no pulse.
 * @param v The view, its rail, ports and state set.
 */
static void srv_settle(node_srv_view_t *v)
{
    const bool rail = v->power[LINK_PW_RAIL] != 0u
                      && v->power[LINK_PW_STATE] != LINK_PW_STATE_FAULT;
    const uint16_t on = rail ? (uint16_t)(v->power[LINK_PW_PORT_ON]
                                          | (v->board == 4u
                                             && v->power[LINK_PW_FITTED] == 0u
                                                 ? LINK_PW_PORT_ALL : 0u))
                             : 0u;
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        uint16_t *page = k < 6u ? v->win_a : v->win_b;
        if ((on & (1u << k)) == 0u) {
            page[LINK_SX_E(k % 6u, LINK_SX_E_MEAN_MA)] = 0u;
            page[LINK_SX_E(k % 6u, LINK_SX_E_MEAN_MV)] = 0u;
        } else if (v->board == 4u) {
            /* The controller's rail, 10mV less from port to port. */
            page[LINK_SX_E(k % 6u, LINK_SX_E_MEAN_MV)] =
                (uint16_t)(v->power[LINK_PW_RAIL_V_MV] - 10u * k);
        }
        if (v->pol.arm != NODE_SRV_ARMED) {
            v->pass[LINK_PA_OUT_US(k)] = 0u;
        }
    }
}

/**
 * @brief Draw a servo node scene into the frame.
 * @param scene srv-1, srv-3, srv-6, srv-9, srv-none, srv-chan, srv-hold,
 *              srv-splash, srv-bad-fw, srv-menu, srv-menu-busy, srv-info, srv-lang,
 *              srv-bright, srv-rail-on, srv-rail-fault, srv-refused, srv-port, srv-ask,
 *              srv-bond, srv-bond-open, srv-bond-cmp.
 * @param lang  RCNODE_LANG_*.
 * @return 0, or 1 for an unknown scene.
 */
static int srv_scene(const char *scene, uint8_t lang)
{
    static node_srv_view_t v;
    static nss_trace_t t;
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    unsigned n = NSB_OUTS;
    if (strcmp(scene, "srv-1") == 0) {
        n = 1u;
    } else if (strcmp(scene, "srv-3") == 0) {
        n = 3u;
    } else if (strcmp(scene, "srv-6") == 0) {
        n = 6u;
    } else if (strcmp(scene, "srv-none") == 0) {
        n = 0u;
    } else {
        static const char *const k_nine[] = {
            "srv-9", "srv-chan", "srv-hold", "srv-splash", "srv-bad-fw", "srv-menu",
            "srv-menu-busy", "srv-info", "srv-lang", "srv-bright", "srv-rail-on",
            "srv-rail-fault", "srv-refused", "srv-port", "srv-ask", "srv-free", "srv-run",
            "srv-run-all", "srv-run-next", "srv-bond", "srv-bond-open", "srv-bond-cmp",
        };
        size_t i = 0u;
        while (i < sizeof k_nine / sizeof k_nine[0] && strcmp(scene, k_nine[i]) != 0) {
            ++i;
        }
        if (i == sizeof k_nine / sizeof k_nine[0]) {
            return 1;
        }
    }
    srv_view(&v, n);
    if (strncmp(scene, "srv-rail", 8) == 0 || strcmp(scene, "srv-port") == 0
        || strcmp(scene, "srv-refused") == 0 || strcmp(scene, "srv-ask") == 0 || strncmp(scene, "srv-run", 7u) == 0
        || strcmp(scene, "srv-free") == 0
        || strcmp(scene, "srv-menu-busy") == 0 || strcmp(scene, "srv-bond") == 0) {
        srv_board4(&v);
    }
    if (strcmp(scene, "srv-1") == 0 || strcmp(scene, "srv-3") == 0
        || strcmp(scene, "srv-chan") == 0) {
        v.pol.arm = NODE_SRV_ARMED;         /* the outputs send */
        v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
    }
    if (strcmp(scene, "srv-6") == 0) {
        /* ARMED; S6's port switched off. */
        v.pol.arm = NODE_SRV_ARMED;
        v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
        v.power[LINK_PW_PORT_ON] = (uint16_t)(LINK_PW_PORT_ALL & ~(1u << 5));
    } else if (strcmp(scene, "srv-9") == 0) {
        /* ARMED; S3 a DShot600 throttle at 42% and 12340rpm, S2's
         * receiver lost. */
        v.pol.arm = NODE_SRV_ARMED;
        v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
        srv_bench(&v, 2u);
        uint16_t *r = &v.outputs[2u * LINK_OS_STRIDE];
        r[LINK_OS_DRIVER] = LINK_DRIVER_DSHOT;
        r[LINK_OS_RATE_HZ] = 600u;
        v.throttle = 4200u;
        v.bench[LINK_BN_FLAGS] = LINK_BN_RPM_OK;
        v.bench[LINK_BN_RPM] = 12340u;
        v.pass[LINK_PA_LOST] = 0x0002u;
    } else if (strcmp(scene, "srv-none") == 0) {
        v.power[LINK_PW_RAIL] = 0u;
        v.power[LINK_PW_PORT_ON] = 0u;
    } else if (strcmp(scene, "srv-chan") == 0) {
        m.view = 1;
    } else if (strcmp(scene, "srv-hold") == 0) {
        /* MENU's RESET PEAKS 1.2s into its hold. */
        m.ui.page = NSS_PG_MENU;
        m.hold_on = NSS_HOLD_PEAKS;
        m.hold_pm = 600u;
    } else if (strcmp(scene, "srv-bad-fw") == 0) {
        gfx_canvas_t bad;
        gfx_canvas_init(&bad, s_fb, NSS_W, NSS_H, 0);
        nspl_draw_refused(&bad, lang);
        return 0;
    } else if (strcmp(scene, "srv-splash") == 0) {
        /* 3.8s into the splash: the bar at 62%, MENU 200 x 52px. */
        nspl_start(&m, 0u);
        (void)nspl_step(&m, 3800u);
    } else if (strcmp(scene, "srv-menu") == 0 || strcmp(scene, "srv-info") == 0
               || strcmp(scene, "srv-lang") == 0 || strcmp(scene, "srv-bright") == 0) {
        /* SAFE, the rail and every port off: RESTART acts. */
        v.power[LINK_PW_RAIL] = 0u;
        v.power[LINK_PW_PORT_ON] = 0u;
        m.ui.page = strcmp(scene, "srv-menu") == 0 ? (uint8_t)NSS_PG_MENU
                    : strcmp(scene, "srv-info") == 0 ? (uint8_t)NSS_PG_INFO
                    : strcmp(scene, "srv-lang") == 0 ? (uint8_t)NSS_PG_LANG
                                                     : (uint8_t)NSS_PG_BRIGHT;
        m.ui.bright = 75u;
        /* STATUS read with LINK_FAULT_HEARTBEAT clear: IOMCU HEARTBEAT reads SEEN. */
        v.read_rows |= 1u << NODE_SRV_ROW_STATUS;
        v.status[LINK_ST_FAULTS] = 0u;
    } else if (strcmp(scene, "srv-menu-busy") == 0) {
        /* Board 4, ARMED, the rail on: RESTART grey with its reason. */
        v.pol.arm = NODE_SRV_ARMED;
        v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
        v.power[LINK_PW_RAIL] = 1u;
        m.ui.page = NSS_PG_MENU;
    } else if (strcmp(scene, "srv-rail-on") == 0) {
        /* ARMED, the rail on: RAIL OFF acts on the press. */
        v.pol.arm = NODE_SRV_ARMED;
        v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
        v.power[LINK_PW_RAIL] = 1u;
    } else if (strcmp(scene, "srv-rail-fault") == 0) {
        /* The controller stopped: S9 asked, no switch found on it. */
        v.power[LINK_PW_STATE] = LINK_PW_STATE_FAULT;
        v.power[LINK_PW_REASON] = LINK_PW_REASON_PORT_MISSING;
        v.power[LINK_PW_CHECK] = (uint16_t)(LINK_PW_CK_CHECKED | 0x00FFu);
        v.power[LINK_PW_PORT_ON] = 0u;
        v.power[LINK_PW_RAIL_V_MV] = 0u;
        v.power[LINK_PW_TRIPPED] = LINK_PW_TRIP_RAIL;
    } else if (strcmp(scene, "srv-refused") == 0) {
        /* The rail off, a hold on RAIL ON refused: no heartbeat. */
        v.power[LINK_PW_RAIL] = 0u;
        v.power[LINK_PW_STATE] = LINK_PW_STATE_OFF;
        v.power[LINK_PW_PORT_ON] = 0u;
        v.power[LINK_PW_RAIL_V_MV] = 0u;
        v.pw_result = NODE_SRV_PWR_NACK;
        v.pw_nack = LINK_NACK_NOT_ARMED;
        v.pw_what = NODE_SRV_PW_RAIL;
        m.lang = lang == RCNODE_LANG_DE ? RCNODE_LANG_DE : RCNODE_LANG_EN;
        (void)nsr_note_text(&v, m.lang, m.note, sizeof m.note);
    } else if (strcmp(scene, "srv-ask") == 0) {
        /* The panel's ARM: the card, 1.2s into its hold, 8s left, the rail
         * on, so RAIL OFF stays at hand. */
        static const uint8_t k_panel[6] = { 0x20, 0x5B, 0x4F, 0x3B, 0x01, 0x5C };
        v.power[LINK_PW_RAIL] = 1u;
        v.ask.open = true;
        v.ask.seq = 1u;
        v.ask.roles = LINK_ARM_ALL;
        memcpy(v.ask.addr, k_panel, sizeof v.ask.addr);
        v.ask_left_s = 8u;
        m.hold_on = NSS_HOLD_ASK;
        m.hold_pm = 600u;
        m.bond.link = NODE_BOND_LINK_BONDED;
    } else if (strcmp(scene, "srv-run") == 0 || strcmp(scene, "srv-run-all") == 0) {
        /* A paired panel's hold runs S3 at 5.02V: STOP at hand. */
        srv_bench(&v, 2u);
        v.pol.arm = NODE_SRV_ARMED;
        v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
        v.power[LINK_PW_RAIL] = 1u;
        v.power[LINK_PW_PORT_ON] = 1u << 2;
        v.run_port = 3u;
        memcpy(v.who, "rcbench-1A2B", 13u);
        m.bond.link = NODE_BOND_LINK_BONDED;
        if (strcmp(scene, "srv-run-all") == 0) {    /* no port switches */
            v.power[LINK_PW_FITTED] = 0u;
            v.power[LINK_PW_PORT_ON] = 0u;
        }
    } else if (strcmp(scene, "srv-run-next") == 0) {
        /* Between two ports of a row: nothing on, STOP at hand. */
        srv_bench(&v, 2u);
        v.power[LINK_PW_RAIL] = 0u;
        v.power[LINK_PW_STATE] = LINK_PW_STATE_OFF;
        v.power[LINK_PW_PORT_ON] = 0u;
        v.run_port = 3u;
        v.run_next = true;
        memcpy(v.who, "rcbench-1A2B", 13u);
        m.bond.link = NODE_BOND_LINK_BONDED;
    } else if (strcmp(scene, "srv-free") == 0) {
        /* The panel paired and APP MODE on: the strip says what it may. */
        v.power[LINK_PW_RAIL] = 0u;
        v.power[LINK_PW_STATE] = LINK_PW_STATE_OFF;
        v.power[LINK_PW_PORT_ON] = 0u;
        memcpy(v.who, "rcbench-1A2B", 13u);
        m.bond.bonds = 1u;
        m.bond.app_mode = true;
        m.bond.link = NODE_BOND_LINK_BONDED;
    } else if (strcmp(scene, "srv-bond") == 0) {
        /* The BOND screen: the panel bonded, APP MODE on, 1.2s into
         * PAIR's hold; nothing on. */
        m.ui.page = NSS_PG_BOND;
        v.power[LINK_PW_RAIL] = 0u;
        v.power[LINK_PW_PORT_ON] = 0u;
        m.bond.bonds = 1u;
        m.bond.link = NODE_BOND_LINK_BONDED;
        memcpy(v.who, "rcbench-1A2B", 13u);
        m.bond.app_mode = true;
        m.hold_on = NSS_HOLD_B_PAIR;
        m.hold_pm = 600u;
    } else if (strcmp(scene, "srv-bond-open") == 0) {
        /* The window open with 21s left, an app linked without a bond,
         * APP MODE off, nothing on. */
        m.ui.page = NSS_PG_BOND;
        v.power[LINK_PW_RAIL] = 0u;
        v.power[LINK_PW_PORT_ON] = 0u;
        m.bond.st = NBD_P_OPEN;
        m.bond.secs = 21u;
        m.bond.link = NODE_BOND_LINK_OPEN;
    } else if (strcmp(scene, "srv-bond-cmp") == 0) {
        /* The comparison: 123 456, 24s left, 1.2s into SAME NUMBER, the
         * rail on: ALL OFF. */
        m.ui.page = NSS_PG_BOND;
        v.power[LINK_PW_RAIL] = 1u;
        m.bond.st = NBD_P_COMPARE;
        m.bond.num = 123456u;
        m.bond.secs = 24u;
        m.bond.link = NODE_BOND_LINK_OPEN;
        m.bond.app_mode = true;
        m.hold_on = NSS_HOLD_B_SAME;
        m.hold_pm = 600u;
    } else if (strcmp(scene, "srv-port") == 0) {
        /* The channel view of S2 with the rail on and S2's port off,
         * 1.2s into its hold. */
        v.power[LINK_PW_RAIL] = 1u;
        v.power[LINK_PW_PORT_WANT] = (uint16_t)(LINK_PW_PORT_ALL & ~(1u << 1));
        v.power[LINK_PW_PORT_ON] = v.power[LINK_PW_PORT_WANT];
        m.view = 1;
        m.hold_on = NSS_HOLD_PORT;
        m.hold_pm = 600u;
    }
    if (m.ui.bright == 0u) {
        m.ui.bright = 100u;
    }
    /* NODE INFO's name and address, as the stack gives them. */
    (void)snprintf(m.ui.name, sizeof m.ui.name, "%s", "rcbench-srv-1A2B");
    static const uint8_t k_addr[6] = { 0x20, 0x5B, 0x4F, 0x3B, 0x01, 0x5C };
    memcpy(m.ui.addr, k_addr, sizeof k_addr);
    m.ui.addr_ok = true;
    (void)snprintf(m.ui.fw, sizeof m.ui.fw, "%s",
                   ex_version(EX_VER_RUNNING).text);
    /* IDENTITY: this link protocol and this firmware. */
    v.identity[LINK_ID_PROTOCOL_MAJOR] = LINK_PROTOCOL_MAJOR;
    v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_PROTOCOL_MINOR;
    v.identity[LINK_ID_FIRMWARE_MAJOR] = RCBENCH_VERSION_MAJOR;
    v.identity[LINK_ID_FIRMWARE_MINOR] = RCBENCH_VERSION_MINOR;
    v.identity[LINK_ID_FIRMWARE_PATCH] = RCBENCH_VERSION_PATCH;
    srv_settle(&v);
    srv_traces(&t, &v);
    nss_build(&m, &v, &t, lang);
    gfx_canvas_t c;
    nss_view_t d;
    gfx_canvas_init(&c, s_fb, NV_W, NV_H, 0);
    nss_view_init(&d);
    (void)nss_render(&d, &c, &m, &t);
    return 0;
}

/**
 * @brief Render one scene.
 * @param argc 4
 * @param argv the program, the image, the scene, the language
 * @return 0, or 1 on an unknown scene or language or a write error
 */
int main(int argc, char **argv)
{
    nv_model_t m;
    nv_view_t v;
    gfx_canvas_t c;
    if (argc != 4) {
        fprintf(stderr, "usage: render_node <out.ppm> <scene> <en|de>\n");
        return 1;
    }
    memset(&m, 0, sizeof m);
    if (strcmp(argv[3], "de") == 0) {
        m.linked = true;
        m.lang = RCNODE_LANG_DE;
    } else if (strcmp(argv[3], "en") != 0) {
        fprintf(stderr, "unknown language %s\n", argv[3]);
        return 1;
    }
    if (strncmp(argv[2], "setup", 5) == 0 || strcmp(argv[2], "splash") == 0) {
        if (setup_scene(argv[2], m.lang) != 0) {
            fprintf(stderr, "unknown scene %s\n", argv[2]);
            return 1;
        }
        return write_ppm(argv[1]);
    }
    if (strncmp(argv[2], "srv-", 4) == 0) {
        if (srv_scene(argv[2], m.lang) != 0) {
            fprintf(stderr, "unknown scene %s\n", argv[2]);
            return 1;
        }
        return write_ppm(argv[1]);
    }
    if (strncmp(argv[2], "graph", 5) == 0) {
        if (graph_scene(argv[2], m.lang, m.linked) != 0) {
            fprintf(stderr, "unknown scene %s\n", argv[2]);
            return 1;
        }
        return write_ppm(argv[1]);
    }
    if (strcmp(argv[2], "values") == 0) {
        run_values(&m);
    } else if (strcmp(argv[2], "not-readable") == 0) {
        m.unread = NST_CH_SHUNT;
    } else if (strcmp(argv[2], "no-sensor") != 0) {
        fprintf(stderr, "unknown scene %s\n", argv[2]);
        return 1;
    }
    gfx_canvas_init(&c, s_fb, NV_W, NV_H, 0);
    nv_view_init(&v);
    (void)nv_render(&v, &c, &m);
    return write_ppm(argv[1]);
}
