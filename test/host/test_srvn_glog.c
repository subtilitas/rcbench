/**
 * @file
 * @brief SERVO NODE's GRAPH and LOG tabs through the router: the traces
 *        fed from the view's packet ring at 20 and 10 packets a second, a
 *        lost window as a break, the traces cleared when the node goes;
 *        GRAPH's span, quantity, scale, RESET PEAKS and tiles; the log
 *        started by ARM and ended by SAFE, START LOG and STOP LOG (on the
 *        press, also as a second finger over a held hold), USER LOGS off,
 *        the card's word ending a log, GRAPH gated until a file is closed;
 *        and the layout: every part in the body, a finger tall, none over
 *        another.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include "srvn_push.h"
#include "srvn_screen.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "../../shared/ui/servo_node/srvn_screen_test.h"

/** @brief A frame at 60 frames a second. */
#define DT (1.0f / 60.0f)

/** @brief The rows the screen posted, and the logger's word it reads. */
static int g_posts;
static srv_log_req_t g_last;
static srv_log_card_t g_card;

static uint32_t g_level;   /**< the level the logger holds */
static int g_levels;       /**< levels handed over */

/** @brief The logger's queue: a row only of the level it holds. */
static bool post(void *ctx, const srv_log_req_t *r)
{
    (void)ctx;
    CHECK_EQ(g_level, r->id);
    ++g_posts;
    g_last = *r;
    return true;
}

/** @brief The logger's level. */
static void level(void *ctx, uint32_t id)
{
    (void)ctx;
    g_level = id;
    ++g_levels;
}

/** @brief The logger's word. */
static void card(void *ctx, srv_log_card_t *out)
{
    (void)ctx;
    *out = g_card;
}

static const srv_log_io_t k_io = { post, level, NULL };

/** @brief The node's view: linked, the stream fresh, SAFE. */
static void node(srv_view_t *v)
{
    memset(v, 0, sizeof(*v));
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->win_fresh = true;
    v->win_st = (uint8_t)SRV_WINS_ON;
    v->pw_fresh = true;
    v->pw_st = (uint8_t)SRV_WINS_ON;
    v->w.have_win = true;
    v->w.since_ms = 900u;
    v->f.arm = RCNODE_SRV_SAFE;
    v->f.flags = RCNODE_SF_ACCEPTED | RCNODE_SF_IOMCU | RCNODE_SF_RAIL;
    v->f.fitted = 0x01FFu;
    v->f.port_on = 0x0001u;
    v->pw.set_mv = 5000u;
    v->w.win.flags = RCNODE_SWF_PASS;
    v->w.win.active = 0x0001u;
    v->w.win.have_i = 0x0001u;
    v->w.win.ch[0].mean_ma = 300;
}

/** @brief Drop every request queued. */
static void drain(void)
{
    while (srvn_screen_take(NULL)) {
    }
}

/** @brief SERVO NODE on top with view @p v, the log's sink in place. */
static void open(const srv_view_t *v)
{
    settings_set_store(NULL);
    settings_init();
    fresh();
    to_overview();
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, "D4:F9:8D:12:5B:20 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-5B20");
    srvn_screen_set_log_io(&k_io, card, NULL);
    g_posts = 0;
    g_levels = 0;
    g_level = 0u;
    memset(&g_card, 0, sizeof(g_card));
    srvn_screen_set_view(v, 1000u);
    ui_router_goto(SCREEN_SERVO_NODE);
    ui_router_tick(DT);
    ui_router_set_alert(NULL);
    drain();
}

/** @brief The center of a part, panel coordinates. */
static void center(srvn_part_t p, int k, int *x, int *y)
{
    const gfx_rect_t r = srvn_part_rect(p, k);
    *x = r.x + r.w / 2;
    *y = UI_BAND_H + r.y + r.h / 2;
}

/** @brief A tap on a part. */
static void tap_part(srvn_part_t p, int k)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    tap(x, y);
    ui_router_tick(DT);
}

/**
 * @brief Windows @p from to @p to into the view, one a view.
 * @param v The view.  @param from The first.  @param to The last.
 * @param skip A number not sent (lost), 0 none.
 */
static void stream(srv_view_t *v, unsigned from, unsigned to, unsigned skip)
{
    for (unsigned n = from; n <= to; ++n) {
        if (n == skip) {
            continue;
        }
        const uint32_t ms = 1000u + n * 50u;
        srvn_push_num(v, (uint16_t)n, ms);
        srvn_screen_set_view(v, ms);
    }
}

TEST_CASE(graph_and_log_are_tabs_four_and_five)
{
    srv_view_t v;
    node(&v);
    open(&v);
    CHECK_EQ(SRVN_TABS, 7);   /* TEST is the sixth, BUS the seventh */
    tap_part(SRVN_P_TAB, SRVN_TAB_GRAPH);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_GRAPH);
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_LOG);
}

TEST_CASE(the_traces_take_every_window_at_either_rate_and_break_at_a_loss)
{
    srv_view_t v;
    node(&v);
    open(&v);
    /* 8 windows between two views (a slow frame): none lost. */
    for (unsigned n = 1; n <= 8u; ++n) {
        srvn_push_num(&v, (uint16_t)n, 1000u + n * 50u);
    }
    srvn_screen_set_view(&v, 1400u);
    CHECK_EQ(srvn_screen_trace_count(), 8);
    stream(&v, 9u, 30u, 20u);
    CHECK_EQ(srvn_screen_trace_count(), 29);
    const srvn_graph_t *g = srvn_screen_graph();
    bool join = true;
    (void)srvn_graph_at(g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 199 - 9, &join);
    CHECK(!join);         /* window 21, after the lost 20 */
    CHECK(!srvn_graph_held(g, SRVN_SPAN_10S, 199 - 10));
    (void)srvn_graph_at(g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 199 - 8, &join);
    CHECK(join);
    /* The node goes: the traces clear. */
    srv_view_t gone = v;
    gone.link = (uint8_t)SRV_LINK_CONNECTING;
    srvn_screen_set_view(&gone, 3000u);
    CHECK_EQ(srvn_screen_trace_count(), 0);
    /* 10 packets a second: 2 periods a packet. */
    node(&v);
    v.w.since_ms = 3100u;
    v.win_steps = 2u;
    stream(&v, 1u, 30u, 0u);
    CHECK_EQ(srvn_screen_trace_count(), 30);
    CHECK_EQ(srvn_graph_count(g, SRVN_SPAN_60S), 10);
}

TEST_CASE(graph_controls_pick_span_quantity_scale_and_tiles_open_a_channel)
{
    srv_view_t v;
    node(&v);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_GRAPH);
    CHECK_EQ(srvn_screen_span(), SRVN_SPAN_10S);
    CHECK_EQ(srvn_screen_gq(), SRVN_GQ_CURRENT);
    tap_part(SRVN_P_SPAN, 1);
    CHECK_EQ(srvn_screen_span(), SRVN_SPAN_60S);
    tap_part(SRVN_P_QTY, 1);
    CHECK_EQ(srvn_screen_gq(), SRVN_GQ_PULSE);
    tap_part(SRVN_P_QTY, 2);
    CHECK_EQ(srvn_screen_gq(), SRVN_GQ_VOLT);
    CHECK(!srvn_screen_shared());
    tap_part(SRVN_P_SCALE, 0);
    CHECK(srvn_screen_shared());
    tap_part(SRVN_P_G_PEAKS, 0);
    srvn_req_t r = { 0u, 0u, 0u, 0u };
    CHECK(srvn_screen_take(&r));
    CHECK_EQ(r.kind, SRVN_REQ_PEAKS);
    CHECK_EQ(r.on, RCNODE_SPK_PEAKS);
    tap_part(SRVN_P_TILE, 4);
    CHECK_EQ(srvn_screen_channel(), 4);
    CHECK(ui_router_home());
    CHECK_EQ(srvn_screen_channel(), -1);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_GRAPH);
}

TEST_CASE(arm_starts_the_auto_log_and_safe_ends_it)
{
    srv_view_t v;
    node(&v);
    open(&v);
    stream(&v, 1u, 3u, 0u);
    CHECK(!srvn_screen_log()->on);
    CHECK_EQ(g_posts, 0);
    v.f.arm = RCNODE_SRV_ARMED;
    v.w.win.state = RCNODE_SRV_ARMED;
    stream(&v, 4u, 10u, 0u);
    CHECK(srvn_screen_log()->on);
    CHECK_EQ(srvn_screen_log()->by, SRV_LOG_BY_ARM);
    CHECK_EQ(g_posts, 7);
    CHECK_EQ(g_last.user, 0u);
    CHECK_EQ(g_last.win.num, 10u);
    v.f.arm = RCNODE_SRV_SAFE;
    v.w.win.state = RCNODE_SRV_SAFE;
    stream(&v, 11u, 12u, 0u);
    CHECK(!srvn_screen_log()->on);
    CHECK_EQ(g_posts, 7);
    /* AUTO LOGS off: an ARMED time without a log. */
    settings_set(SET_LOG_AUTO, 0.0f);
    v.f.arm = RCNODE_SRV_ARMED;
    v.w.win.state = RCNODE_SRV_ARMED;
    stream(&v, 13u, 14u, 0u);
    CHECK(!srvn_screen_log()->on);
}

TEST_CASE(start_log_writes_to_the_user_folder_and_stop_log_acts_on_the_press)
{
    srv_view_t v;
    node(&v);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    tap_part(SRVN_P_LOG_RUN, 0);
    CHECK(srvn_screen_log()->on);
    if (!(srvn_screen_log()->on)) {
        return;
    }
    CHECK_EQ(srvn_screen_log()->by, SRV_LOG_BY_USER);
    stream(&v, 1u, 5u, 3u);
    CHECK_EQ(g_posts, 4);
    CHECK_EQ(g_last.user, 1u);
    CHECK_EQ(srvn_screen_log()->gaps, 1u);
    /* A second finger on STOP LOG while the rail's hold is held. */
    int x = 0, y = 0;
    const gfx_rect_t rr = srvn_part_rect(SRVN_P_RAIL, 0);
    touch(rr.x + rr.w / 2, UI_BAND_H + rr.y + rr.h / 2, TOUCH_EVENT_DOWN, 1);
    ui_router_tick(DT);
    center(SRVN_P_LOG_RUN, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 2);
    CHECK(!srvn_screen_log()->on);
    touch(x, y, TOUCH_EVENT_UP, 2);
    touch(rr.x + rr.w / 2, UI_BAND_H + rr.y + rr.h / 2, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    CHECK(!srvn_screen_log()->on);
    /* USER LOGS off: refused, said in the band. */
    settings_set(SET_LOG_USER, 0.0f);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_LOG_RUN, 0);
    CHECK(!srvn_screen_log()->on);
    CHECK(ui_router_alert() != NULL);
    if (!(ui_router_alert() != NULL)) {
        return;
    }
    CHECK_STR_EQ(ui_router_alert(), TR(SVN_LOG_USER_OFF));
}

TEST_CASE(the_card_refusing_the_file_ends_the_log_and_graph_waits_for_a_file)
{
    srv_view_t v;
    node(&v);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_LOG_GRAPH, 0);
    CHECK(ui_router_alert() != NULL);
    if (!(ui_router_alert() != NULL)) {
        return;
    }
    CHECK_STR_EQ(ui_router_alert(), TR(SVN_LOG_NONE_YET));
    tap_part(SRVN_P_LOG_RUN, 0);
    CHECK(srvn_screen_log()->on);
    if (!(srvn_screen_log()->on)) {
        return;
    }
    stream(&v, 1u, 2u, 0u);
    g_card.id = srvn_screen_log()->id;
    g_card.st = SRV_LOG_CARD_FULL;
    stream(&v, 3u, 3u, 0u);
    CHECK(!srvn_screen_log()->on);
    CHECK_EQ(srvn_screen_log()->card.st, SRV_LOG_CARD_FULL);
    /* A log closed whole: GRAPH takes it. */
    tap_part(SRVN_P_LOG_RUN, 0);
    CHECK(srvn_screen_log()->on);
    if (!(srvn_screen_log()->on)) {
        return;
    }
    g_card.id = srvn_screen_log()->id;
    g_card.st = SRV_LOG_CARD_OPEN;
    snprintf(g_card.name, sizeof(g_card.name), "RSRV003.CSV");
    snprintf(g_card.dir, sizeof(g_card.dir), "USER/LOGS");
    stream(&v, 4u, 5u, 0u);
    CHECK_STR_EQ(srvn_screen_log()->card.name, "RSRV003.CSV");
    tap_part(SRVN_P_LOG_RUN, 0);    /* STOP LOG */
    g_card.st = SRV_LOG_CARD_CLOSED;
    stream(&v, 6u, 6u, 0u);
    /* GRAPH hands the closed file to LOGS; this card does not hold it. */
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_LOG_GRAPH, 0);
    CHECK(ui_router_alert() != NULL);
    if (!(ui_router_alert() != NULL)) {
        return;
    }
    char want[96];
    snprintf(want, sizeof(want), TR(MO_LOG_MISSING), "RSRV003.CSV");
    CHECK_STR_EQ(ui_router_alert(), want);
}

TEST_CASE(armed_windows_in_front_of_a_safe_one_are_all_logged)
{
    srv_view_t v;
    node(&v);
    v.f.arm = RCNODE_SRV_ARMED;
    v.w.win.state = RCNODE_SRV_ARMED;
    open(&v);
    stream(&v, 1u, 2u, 0u);
    CHECK(srvn_screen_log()->on);
    CHECK_EQ(g_posts, 2);
    /* 5 windows between two views: 3 ARMED, then SAFE; the view SAFE. */
    for (unsigned n = 3; n <= 7u; ++n) {
        v.w.win.state = n <= 5u ? RCNODE_SRV_ARMED : RCNODE_SRV_SAFE;
        srvn_push_num(&v, (uint16_t)n, 1000u + n * 50u);
    }
    v.f.arm = RCNODE_SRV_SAFE;
    srvn_screen_set_view(&v, 1400u);
    CHECK(!srvn_screen_log()->on);
    CHECK_EQ(g_posts, 5);
    CHECK_EQ(g_last.win.num, 5u);
    CHECK_EQ(srvn_screen_log()->gaps, 0u);
    /* The level went to the logger before the first row and back to 0. */
    CHECK_EQ(g_level, 0u);
    CHECK_EQ(g_levels, 2);
}

/** @brief Every GRAPH and LOG part with its count. */
static const struct { srvn_part_t p; int n; int tab; } k_parts[] = {
    { SRVN_P_SPAN, 2, SRVN_TAB_GRAPH }, { SRVN_P_QTY, 3, SRVN_TAB_GRAPH },
    { SRVN_P_SCALE, 1, SRVN_TAB_GRAPH }, { SRVN_P_G_PEAKS, 1, SRVN_TAB_GRAPH },
    { SRVN_P_TILE, 9, SRVN_TAB_GRAPH }, { SRVN_P_LOG_RUN, 1, SRVN_TAB_LOG },
    { SRVN_P_LOG_GRAPH, 1, SRVN_TAB_LOG }, { SRVN_P_LOG_PREV, 1, SRVN_TAB_LOG },
    { SRVN_P_LOG_NEXT, 1, SRVN_TAB_LOG },
};

TEST_CASE(graph_and_log_parts_lie_in_the_body_a_finger_tall_and_apart)
{
    for (int tab = SRVN_TAB_GRAPH; tab <= SRVN_TAB_LOG; ++tab) {
        gfx_rect_t rs[40];
        int n = 0;
        rs[n++] = srvn_part_rect(SRVN_P_RAIL, 0);
        rs[n++] = srvn_part_rect(SRVN_P_ARM, 0);
        for (int k = 0; k < SRVN_TABS; ++k) {
            rs[n++] = srvn_part_rect(SRVN_P_TAB, k);
        }
        for (size_t i = 0; i < sizeof(k_parts) / sizeof(k_parts[0]); ++i) {
            if (k_parts[i].tab != tab) {
                continue;
            }
            for (int k = 0; k < k_parts[i].n; ++k) {
                const gfx_rect_t r = srvn_part_rect(k_parts[i].p, k);
                CHECK(r.w >= UI_TAP_MIN && r.h >= UI_TAP_MIN);
                CHECK(r.x >= 0 && r.x + r.w <= UI_PANEL_W);
                CHECK(r.y >= 96 && r.y + r.h <= UI_FOOTER_FLOOR);
                rs[n++] = r;
            }
        }
        for (int a = 0; a < n; ++a) {
            for (int b = a + 1; b < n; ++b) {
                gfx_rect_t o;
                if (gfx_rect_intersect(rs[a], rs[b], &o) && o.w > 0 && o.h > 0) {
                    T_FAIL("tab %d: parts %d and %d overlap", tab, a, b);
                }
            }
        }
    }
    CHECK_EQ(srvn_part_rect(SRVN_P_TILE, 9).w, 0);
    CHECK_EQ(srvn_part_rect(SRVN_P_SPAN, 2).w, 0);
    CHECK_EQ(srvn_part_rect(SRVN_P_QTY, 3).w, 0);
}

int main(void)
{
    RUN(graph_and_log_are_tabs_four_and_five);
    RUN(the_traces_take_every_window_at_either_rate_and_break_at_a_loss);
    RUN(graph_controls_pick_span_quantity_scale_and_tiles_open_a_channel);
    RUN(arm_starts_the_auto_log_and_safe_ends_it);
    RUN(start_log_writes_to_the_user_folder_and_stop_log_acts_on_the_press);
    RUN(the_card_refusing_the_file_ends_the_log_and_graph_waits_for_a_file);
    RUN(armed_windows_in_front_of_a_safe_one_are_all_logged);
    RUN(graph_and_log_parts_lie_in_the_body_a_finger_tall_and_apart);
    return test_summary("srvn_glog");
}
