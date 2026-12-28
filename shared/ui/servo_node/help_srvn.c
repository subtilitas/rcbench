/**
 * @file
 * @brief SERVO NODE's screen guide (srvn_int.h): two pages for each of its
 *        7 tabs and for the channel view, a third on TEST after a run.
 *
 * Page 1 takes the dock on the right and marks what stands left of x 528,
 * the RAIL button among it; page 2 takes it on the left and marks the rest
 * and ARM NODE.  TEST's third, the dock on the right, marks GRAPH and REPORT
 * of the run that ended.
 *
 * A page is left out while its dock would cover a part that stops
 * (stops_in()): RAIL OFF, STOP LOG and STOP TEST lie under a dock on the
 * left, DISARM under both, so an ARMED node has no guide.  POWER has its
 * pages while the rail and every port are known to be off
 * (sn_known_off()): ALL PORTS OFF reaches under
 * both.  An open list and the question of BUS leave no page.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srvn_int.h"

#include <string.h>

#include "link_pages_power.h"
#include "ui_help.h"

/** @brief The most pages a tab has. */
#define GUIDE_MAX 3

/** @brief A page's builder: fills @p p, its side set. */
typedef void (*guide_fn)(ui_help_page_t *p);

/** @brief A page: its dock's side, its title and its builder. */
typedef struct {
    ui_help_side_t side;   /**< the dock's side          */
    ui_text_id_t   title;  /**< the dock's header        */
    guide_fn       fill;   /**< its items                */
} guide_t;

/**
 * @brief The smallest rect that holds part @p p from @p a to @p b.
 * @param p The part.  @param a An index.  @param b Another, after it.
 * @return The rectangle around @p a to @p b.
 */
static gfx_rect_t span(srvn_part_t p, int a, int b)
{
    const gfx_rect_t r = srvn_part_rect(p, a);
    const gfx_rect_t e = srvn_part_rect(p, b);
    return gfx_rect_make(r.x, r.y, e.x + e.w - r.x, e.y + e.h - r.y);
}

/** @brief The RAIL button.  @param p The page. */
static void add_rail(ui_help_page_t *p)
{
    (void)ui_help_add(p, sn_is_off(SRVN_P_RAIL, 0) ? TR(SVN_RAIL_OFF)
                                                   : TR(SVN_RAIL_ON_HOLD),
                      TX_HG_SN_RAIL, srvn_part_rect(SRVN_P_RAIL, 0));
}

/** @brief ARM NODE, in the footer.  @param p The page. */
static void add_arm(ui_help_page_t *p)
{
    (void)ui_help_add(p, TR(SVN_ARM_HOLD), TX_HG_SN_ARM,
                      srvn_part_rect(SRVN_P_ARM, 0));
}

/** @brief The source tags of CHANNELS or PASS.  @param p The page. */
static void add_source(ui_help_page_t *p)
{
    (void)ui_help_add_at(p, TR(SVN_H_SOURCE), TX_HG_SN_SOURCE,
                         span(SRVN_P_SRC, 0, (int)RCNODE_SRV_CH - 1),
                         UI_HELP_AT_RIGHT);
}

/** @brief CHANNELS, left.  @param p The page. */
static void channels_l(ui_help_page_t *p)
{
    /* Not the tab CHANNELS: the RAIL button's badge stands above its left
     * end. */
    (void)ui_help_add(p, TR(SVN_TAB_PASS), TX_HG_SN_TABS,
                      span(SRVN_P_TAB, (int)SRVN_TAB_PASS, (int)SRVN_TAB_POWER));
    add_rail(p);
    add_source(p);
    (void)ui_help_add(p, TR(SVN_H_IN), TX_HG_SN_IN, sn_col_rect(SN_COL_IN));
}

/** @brief CHANNELS, right.  @param p The page. */
static void channels_r(ui_help_page_t *p)
{
    (void)ui_help_add(p, TR(HG_SN_PORTS_NAME), TX_HG_SN_STRIP,
                      gfx_rect_make(SN_X0 + SN_RAIL_W + 6, SN_STRIP_Y,
                                    SN_X1 - SN_X0 - SN_RAIL_W - 6, SN_STRIP_H));
    (void)ui_help_add(p, TR(SVN_H_CURRENT), TX_HG_SN_CURRENT,
                      sn_col_rect(SN_COL_CURRENT));
    (void)ui_help_add(p, TR(SVN_H_PEAK), TX_HG_SN_PEAK, sn_col_rect(SN_COL_PEAK));
    (void)ui_help_add(p, TR(SVN_H_VOLT), TX_HG_SN_VOLT, sn_col_rect(SN_COL_VOLT));
    add_arm(p);
}

/** @brief PASS, left.  @param p The page. */
static void pass_l(ui_help_page_t *p)
{
    add_rail(p);
    add_source(p);
    (void)ui_help_add(p, "DIFF", TX_HG_SN_DIFF, sn_col_rect(SN_COL_DIFF));
    (void)ui_help_add(p, TR(SVN_ALL_PASS), TX_HG_SN_ALL_PASS,
                      srvn_part_rect(SRVN_P_ALL_PASS, 0));
}

/** @brief PASS, right.  @param p The page. */
static void pass_r(ui_help_page_t *p)
{
    (void)ui_help_add(p, TR(SVN_H_RATE), TX_HG_SN_RATE, sn_col_rect(SN_COL_RATE));
    (void)ui_help_add(p, TR(SVN_H_MISSED), TX_HG_SN_MISSED,
                      sn_col_rect(SN_COL_MISSED));
    (void)ui_help_add(p, TR(SVN_ALL_BENCH), TX_HG_SN_ALL_BENCH,
                      srvn_part_rect(SRVN_P_ALL_BENCH, 0));
    (void)ui_help_add(p, TR(SVN_RESET_COUNTS), TX_HG_SN_COUNTS,
                      srvn_part_rect(SRVN_P_RESET_COUNTS, 0));
    add_arm(p);
}

/** @brief POWER, left.  @param p The page. */
static void power_l(ui_help_page_t *p)
{
    gfx_rect_t keys = srvn_part_rect(SRVN_P_MV_DOWN, 0);
    const gfx_rect_t set = srvn_part_rect(SRVN_P_MV_SET, 0);
    add_rail(p);
    keys.w = (int16_t)(set.x - 4 - keys.x);
    (void)ui_help_add(p, "-0.1", TX_HG_SN_KEYS, keys);
    (void)ui_help_add_at(p, TR(SVN_OP_SETMV), TX_HG_SN_SET, set,
                         UI_HELP_AT_RIGHT);
    (void)ui_help_add(p, TR(SVN_L_CRIT), TX_HG_SN_CRIT,
                      gfx_rect_make(SN_X0 + 8, SN_KEYS_Y + SN_BTN_H + 28,
                                    SN_CARD_W - 16, 92));
}

/** @brief POWER, right.  @param p The page. */
static void power_r(ui_help_page_t *p)
{
    (void)ui_help_add(p, TR(SVN_PORT_ON_HOLD), TX_HG_SN_PORT,
                      srvn_part_rect(SRVN_P_PORT, 1));
    (void)ui_help_add(p, TR(SVN_ALL_OFF), TX_HG_SN_ALL_OFF,
                      srvn_part_rect(SRVN_P_ALL_OFF, 0));
    (void)ui_help_add(p, TR(SVN_ACTIVE_ON), TX_HG_SN_ACTIVE,
                      srvn_part_rect(SRVN_P_ACTIVE_ON, 0));
    add_arm(p);
}

/** @brief GRAPH, left.  @param p The page. */
static void graph_l(ui_help_page_t *p)
{
    add_rail(p);
    (void)ui_help_add(p, "S1", TX_HG_SN_TILE, srvn_part_rect(SRVN_P_TILE, 0));
    (void)ui_help_add(p, TR(SVN_G_10S), TX_HG_SN_SPAN,
                      span(SRVN_P_SPAN, 0, (int)SRVN_SPANS - 1));
    (void)ui_help_add(p, TR(SVN_H_CURRENT), TX_HG_SN_QTY,
                      span(SRVN_P_QTY, 0, (int)SRVN_GQS - 1));
}

/** @brief GRAPH, right.  @param p The page. */
static void graph_r(ui_help_page_t *p)
{
    (void)ui_help_add(p, sn.shared ? TR(SVN_G_SHARED) : TR(SVN_G_OWN),
                      TX_HG_SN_SCALE, srvn_part_rect(SRVN_P_SCALE, 0));
    (void)ui_help_add(p, TR(SVN_RESET_PEAKS), TX_HG_SN_PEAKS,
                      srvn_part_rect(SRVN_P_G_PEAKS, 0));
    add_arm(p);
}

/** @brief LOG, left.  @param p The page. */
static void log_l(ui_help_page_t *p)
{
    (void)ui_help_add(p, TR(SVN_LOG_ROWS), TX_HG_SN_ROWS,
                      gfx_rect_make(SN_X0 + 14, SN_BODY_Y + 92, SN_LOG_W - 28, 60));
    (void)ui_help_add_at(p, TR(SVN_LOG_AUTO), TX_HG_SN_AUTO,
                         gfx_rect_make(SN_X0 + 8, SN_BODY_Y + 184, SN_LOG_W - 16, 50),
                         UI_HELP_AT_RIGHT);
    (void)ui_help_add(p, sn.log.on ? TR(SVN_LOG_STOP) : TR(SVN_LOG_START),
                      TX_HG_SN_LOG_RUN, srvn_part_rect(SRVN_P_LOG_RUN, 0));
    (void)ui_help_add(p, TR(GK_KEY), TX_HG_SN_LOG_GRAPH,
                      srvn_part_rect(SRVN_P_LOG_GRAPH, 0));
}

/** @brief LOG, right.  @param p The page. */
static void log_r(ui_help_page_t *p)
{
    (void)ui_help_add(p, TR(SVN_LOG_C_WIN), TX_HG_SN_LAST,
                      gfx_rect_make(SN_LOG_RX + 6, SN_BODY_Y + 48,
                                    SN_X1 - SN_LOG_RX - 12, SN_LOG_ROWS * 22));
    gfx_rect_t step = srvn_part_rect(SRVN_P_LOG_PREV, 0);
    const gfx_rect_t next = srvn_part_rect(SRVN_P_LOG_NEXT, 0);
    step.w = (int16_t)(next.x + next.w - step.x);
    (void)ui_help_add(p, "S1", TX_HG_SN_STEP, step);
    add_arm(p);
}

/** @brief TEST, left.  @param p The page. */
static void test_l(ui_help_page_t *p)
{
    static const srvn_part_t k_part[4] = { SRVN_P_T_CHANS, SRVN_P_T_MOVE,
                                           SRVN_P_T_SAG, SRVN_P_T_HV };
    static const ui_text_id_t k_text[4] = { TX_HG_SN_T_CHANS, TX_HG_SN_T_MOVE,
                                            TX_HG_SN_T_SAG, TX_HG_SN_T_HV };
    const char *const name[4] = { TR(SNT_CHANNELS), TR(SNT_MOVE), TR(SNT_SAG),
                                  TR(HG_SN_HV_NAME) };
    for (int i = 0; i < 4; ++i) {
        (void)ui_help_add_at(p, name[i], k_text[i], srvn_part_rect(k_part[i], 0),
                             UI_HELP_AT_RIGHT);
    }
    /* As srvn_test_draw.c draws the key: STOP TEST while a run goes. */
    const bool runs = sn_is_off(SRVN_P_T_RUN, 0);
    (void)ui_help_add(p, runs ? TR(SV_STOP_TEST) : TR(SNT_START),
                      runs ? TX_HG_SN_T_STOP : TX_HG_SN_T_START,
                      srvn_part_rect(SRVN_P_T_RUN, 0));
}

/** @brief TEST, right: the table.  @param p The page. */
static void test_r(ui_help_page_t *p)
{
    const int x = SN_T_RX + 4;
    const int h = (int)RCNODE_SRV_CH * SN_T_ROW_P - 2;
    (void)ui_help_add_at(p, TR(SNT_C_VERDICT), TX_HG_SN_T_VERDICT,
                         gfx_rect_make(x, SN_T_ROW_Y, 200, h), UI_HELP_AT_RIGHT);
    (void)ui_help_add(p, TR(SNT_C_IDLE), TX_HG_SN_T_FIGURES,
                      gfx_rect_make(x + 206, SN_T_ROW_Y, SN_X1 - 4 - x - 206, h));
}

/** @brief TEST's files, after a run.  @param p The page. */
static void test_files(ui_help_page_t *p)
{
    add_rail(p);
    (void)ui_help_add(p, TR(GK_KEY), TX_HG_SN_T_GRAPH,
                      srvn_part_rect(SRVN_P_T_GRAPH, 0));
    (void)ui_help_add(p, TR(HG_SN_REPORT_NAME), TX_HG_SN_T_REPORT,
                      srvn_part_rect(SRVN_P_T_REPORT, 0));
}

/** @brief BUS, left.  @param p The page. */
static void bus_l(ui_help_page_t *p)
{
    /* One row: its right end is free, the channels' column is not. */
    (void)ui_help_add_at(p, "S1", TX_HG_SN_B_ROW,
                         srvn_part_rect(SRVN_P_B_ROW, 0), UI_HELP_AT_RIGHT);
    (void)ui_help_add_at(p, TR(SNB_H_WIRE), TX_HG_SN_B_WIRE,
                         sn_col_rect(SN_COL_WIRE), UI_HELP_AT_RIGHT);
    (void)ui_help_add(p, "KST", TX_HG_SN_B_SERVO, span(SRVN_P_B_PROG, 0, 1));
    (void)ui_help_add(p, "ESC WIRE", TX_HG_SN_B_ESC, span(SRVN_P_B_PROG, 2, 3));
}

/** @brief BUS, right.  @param p The page. */
static void bus_r(ui_help_page_t *p)
{
    (void)ui_help_add_at(p, TR(SNB_H_SESSION), TX_HG_SN_B_SESSION,
                         sn_col_rect(SN_COL_SESSION), UI_HELP_AT_RIGHT);
    (void)ui_help_add(p, "PORT", TX_HG_SN_B_PORT, sn_col_rect(SN_COL_BUS_PORT));
    (void)ui_help_add(p, TR(SNB_READ_ALL), TX_HG_SN_B_READ,
                      srvn_part_rect(SRVN_P_B_READ, 0));
    add_arm(p);
}

/** @brief The channel view, left.  @param p The page. */
static void channel_l(ui_help_page_t *p)
{
    add_rail(p);
    (void)ui_help_add_at(p, TR(SVN_H_SOURCE), TX_HG_SN_SOURCE,
                         srvn_part_rect(SRVN_P_CH_SRC, 0), UI_HELP_AT_RIGHT);
    (void)ui_help_add(p, TR(SVN_CV_IN), TX_HG_SN_CV,
                      gfx_rect_make(SN_X0 + 8, SN_BODY_Y + 56, SN_CV_W - 16, 200));
    (void)ui_help_add(p, "S1", TX_HG_SN_STEP,
                      gfx_rect_make(SN_X0 + 8, SN_CV_BY, 304, SN_BTN_H));
    (void)ui_help_add(p, TR(SVN_RESET_PEAKS), TX_HG_SN_PEAKS,
                      srvn_part_rect(SRVN_P_CH_PEAKS, 0));
}

/** @brief The channel view, right.  @param p The page. */
static void channel_r(ui_help_page_t *p)
{
    (void)ui_help_add(p, TR(SVN_CV_LAST), TX_HG_SN_CV_LAST,
                      gfx_rect_make(SN_CV_RX + 8, SN_BODY_Y + 50,
                                    SN_X1 - SN_CV_RX - 16, 222));
    (void)ui_help_add(p, TR(SVN_CV_BACK), TX_HG_SN_CV_BACK,
                      srvn_part_rect(SRVN_P_CH_BACK, 0));
    (void)ui_help_add(p, sn_is_off(SRVN_P_CH_PORT, 0) ? TR(SVN_PORT_OFF_BTN)
                                                      : TR(SVN_CV_PORT_ON),
                      TX_HG_SN_PORT, srvn_part_rect(SRVN_P_CH_PORT, 0));
    add_arm(p);
}

bool sn_known_off(void)
{
    const srv_view_t *v = &sn.view;
    const uint16_t need = RCNODE_SF_IOMCU;
    const uint16_t none = RCNODE_SF_IOMCU_LOST | RCNODE_SF_RAIL
                          | RCNODE_SF_RAIL_BUSY;
    return srvn_up(v) && (v->f.flags & (need | none)) == need
           && v->pw_fresh && v->pw.state == LINK_PW_STATE_OFF
           && (v->f.port_on & RCNODE_SPT_PORTS) == 0u && v->pw.want == 0u
           && !v->on_open && !v->off_open && v->off_late == 0u
           && sn.qn == 0 && !sn.have_press && !srvn_screen_test_busy()
           && !srvn_screen_read_all_on();
}

/**
 * @brief Whether every part that stops something now lies whole in @p live.
 *        ALL PORTS OFF counts unless every output is known to be off
 *        (sn_known_off()).
 * @param live A half of the body, in body coordinates.
 * @return True when every part that stops something now lies whole in @p live.
 */
static bool stops_in(gfx_rect_t live)
{
    const bool off = sn_known_off();
    for (int p = SRVN_P_NONE + 1; p < (int)SRVN_P_COUNT; ++p) {
        const srvn_part_t part = (srvn_part_t)p;
        if (!sn_shown(part) || (part == SRVN_P_ALL_OFF && off)) {
            continue;
        }
        for (int k = 0; k < sn_part_count(part); ++k) {
            const gfx_rect_t r = srvn_part_rect(part, k);
            if (r.w > 0 && (r.x < live.x || r.x + r.w > live.x + live.w)
                && (part == SRVN_P_ALL_OFF || sn_is_off(part, k))) {
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief The pages offered now, in order.
 * @param out Takes them, GUIDE_MAX at most.
 * @return Their count.
 */
static int pages_now(guide_t out[GUIDE_MAX])
{
    static const struct {
        ui_text_id_t title;  /**< both pages' title */
        guide_fn     l;      /**< the left half's   */
        guide_fn     r;      /**< the right half's  */
    } k_tab[SRVN_TABS] = {
        [SRVN_TAB_CHANNELS] = { TX_HG_SN_TITLE_CHANNELS, channels_l, channels_r },
        [SRVN_TAB_PASS]     = { TX_HG_SN_TITLE_PASS, pass_l, pass_r },
        [SRVN_TAB_POWER]    = { TX_HG_SN_TITLE_POWER, power_l, power_r },
        [SRVN_TAB_GRAPH]    = { TX_HG_SN_TITLE_GRAPH, graph_l, graph_r },
        [SRVN_TAB_LOG]      = { TX_HG_SN_TITLE_LOG, log_l, log_r },
        [SRVN_TAB_TEST]     = { TX_HG_SN_TITLE_TEST, test_l, test_r },
        [SRVN_TAB_BUS]      = { TX_HG_SN_TITLE_BUS, bus_l, bus_r },
    };
    if (sn.list >= 0 || sn_ext_covered()) {
        return 0;
    }
    const bool cv = sn.chan >= 0;
    const ui_text_id_t title = cv ? TX_HG_SN_TITLE_CHANNEL : k_tab[sn.tab].title;
    const bool right = stops_in(ui_help_live_rect(UI_HELP_DOCK_RIGHT));
    int n = 0;
    if (right) {
        out[n++] = (guide_t){ UI_HELP_DOCK_RIGHT, title,
                              cv ? channel_l : k_tab[sn.tab].l };
    }
    if (stops_in(ui_help_live_rect(UI_HELP_DOCK_LEFT))) {
        out[n++] = (guide_t){ UI_HELP_DOCK_LEFT, title,
                              cv ? channel_r : k_tab[sn.tab].r };
    }
    if (right && !cv && sn.tab == SRVN_TAB_TEST && sn_test_shown(SRVN_P_T_GRAPH)) {
        out[n++] = (guide_t){ UI_HELP_DOCK_RIGHT, title, test_files };
    }
    return n;
}

int srvn_help_count(void)
{
    guide_t g[GUIDE_MAX];
    return pages_now(g);
}

bool srvn_help_page(int i, ui_help_page_t *out)
{
    guide_t g[GUIDE_MAX];
    if (out == NULL || i < 0 || i >= pages_now(g)) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    out->title = g[i].title;
    out->side = g[i].side;
    out->armed_ok = true;
    if (sn_shown(SRVN_P_ALL_OFF)) {
        /* Offered only while every output is known to be off (stops_in()). */
        out->off_known = srvn_part_rect(SRVN_P_ALL_OFF, 0);
    }
    g[i].fill(out);
    return true;
}
