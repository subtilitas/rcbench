/**
 * @file
 * @brief What SERVO NODE reads from the node's view (srvn_model.h): the
 *        freshness of the figures, the rail's state, the powered and live
 *        channels, the gates and their texts, the node's refusals in words
 *        in both languages, the fault's words, the footer's line and the
 *        stream's rate for the screen's state.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "link_pages_power.h"
#include "link_pw_names.h"
#include "srvn_model.h"
#include "srvn_req.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/servo_node/srvn_model_test.h"

/** @brief A linked node, SAFE, accepted, the stream and the rail packet
 *         fresh, the rail off.  @param v Receives it. */
static void linked(srv_view_t *v)
{
    memset(v, 0, sizeof(*v));
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->win_fresh = true;
    v->win_st = (uint8_t)SRV_WINS_ON;
    v->pw_fresh = true;
    v->pw_st = (uint8_t)SRV_WINS_ON;
    v->w.have_win = true;
    v->f.arm = RCNODE_SRV_SAFE;
    v->f.flags = RCNODE_SF_ACCEPTED | RCNODE_SF_IOMCU;
    v->f.fitted = 0x01FFu;
    v->pw.state = LINK_PW_STATE_OFF;
    v->pw.set_mv = 5000u;
    v->w.win.flags = RCNODE_SWF_PASS;
}

TEST_CASE(figures_show_only_while_the_window_is_fresh)
{
    srv_view_t v;
    linked(&v);
    CHECK(srvn_win(&v));
    v.win_fresh = false;   /* older than 300ms */
    CHECK(!srvn_win(&v));
    CHECK_EQ(srvn_src(&v, 0), 0xFFu);
    linked(&v);
    v.fresh = false;       /* the frame older than 500ms */
    CHECK(!srvn_up(&v));
    CHECK(!srvn_win(&v));
    linked(&v);
    v.w.have_pst = true;
    v.w.pst_ms = 1000u;
    CHECK(srvn_pass(&v, 1000u + SRVN_PASS_STALE_MS - 1u));
    CHECK(!srvn_pass(&v, 1000u + SRVN_PASS_STALE_MS));
    CHECK(!srvn_win(NULL));
}

TEST_CASE(the_rail_state_follows_state_then_the_frame)
{
    srv_view_t v;
    linked(&v);
    CHECK_EQ(srvn_rail(&v), SRVN_RAIL_OFF);
    v.pw.state = LINK_PW_STATE_RUN;
    CHECK_EQ(srvn_rail(&v), SRVN_RAIL_ON);
    v.pw.state = 2u;   /* RAMP */
    CHECK_EQ(srvn_rail(&v), SRVN_RAIL_STARTING);
    v.pw.state = LINK_PW_STATE_FAULT;
    CHECK_EQ(srvn_rail(&v), SRVN_RAIL_FAULT);
    v.pw.state = LINK_PW_STATE_OFF;
    v.f.tripped = LINK_PW_TRIP_CF(3);
    CHECK_EQ(srvn_rail(&v), SRVN_RAIL_FAULT);
    /* Without board 4's STATE: the frame's flags. */
    linked(&v);
    v.pw.state = RCNODE_SPS_NONE;
    v.f.flags |= RCNODE_SF_RAIL_BUSY;
    CHECK_EQ(srvn_rail(&v), SRVN_RAIL_STARTING);
    v.f.flags |= RCNODE_SF_RAIL;
    CHECK_EQ(srvn_rail(&v), SRVN_RAIL_ON);
    v.pw_fresh = false;
    CHECK_EQ(srvn_set_mv(&v), 0u);
}

TEST_CASE(live_needs_armed_power_and_a_source)
{
    srv_view_t v;
    linked(&v);
    v.pw.state = LINK_PW_STATE_RUN;
    v.f.port_on = 0x0003u;
    v.f.fitted = 0x01FBu;   /* S3 has no switch: it follows the rail */
    v.w.win.src = (1u << 0) | (2u << 2);   /* S3 OFF: 0 */
    CHECK_EQ(srvn_powered(&v), 0x0007u);
    CHECK_EQ(srvn_live(&v), 0u);   /* SAFE */
    v.f.arm = RCNODE_SRV_ARMED;
    CHECK_EQ(srvn_live(&v), 0x0003u);   /* S3 is OFF */
    v.f.arm = RCNODE_SRV_ARM_ASK;
    CHECK_EQ(srvn_live(&v), 0u);
    CHECK(srvn_asking(&v));
}

TEST_CASE(a_bec_port_and_an_unknown_bec_count_as_live)
{
    srv_view_t v;
    linked(&v);
    v.f.arm = RCNODE_SRV_ARMED;
    v.w.win.src = 1u | (1u << 2);   /* S1, S2 PASS-THROUGH; rail and ports off */
    CHECK_EQ(srvn_live(&v), 0u);
    v.pw.bec = 0x0002u;             /* S2 fed by its own BEC */
    CHECK_EQ(srvn_live(&v), 0x0002u);
    char b[64];
    gfx_color_t ink = 0;
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(srvn_live_text(&v, b, sizeof(b), &ink), "S2 LIVE: 1 PASS, 0 BENCH");
    /* Without the rail packet a BEC is not known: every channel with a
     * source counts. */
    v.pw_fresh = false;
    CHECK_EQ(srvn_live(&v), 0x0003u);
    /* Without the window the source is not known either: all nine. */
    v.win_fresh = false;
    CHECK_EQ(srvn_live(&v), 0x01FFu);
}

TEST_CASE(the_gates_name_their_first_reason)
{
    srv_view_t v;
    memset(&v, 0, sizeof(v));
    CHECK_EQ(srvn_on_why(&v), SRVN_WHY_NO_NODE);
    v.link = (uint8_t)SRV_LINK_QUIET;
    CHECK_EQ(srvn_on_why(&v), SRVN_WHY_NO_STATE);
    linked(&v);
    CHECK_EQ(srvn_on_why(&v), SRVN_WHY_OK);
    v.stopped = true;
    CHECK_EQ(srvn_on_why(&v), SRVN_WHY_STOPPED);
    CHECK_EQ(srvn_arm_why(&v), SRVN_WHY_STOPPED);
    /* A late OFF outlasts the STOP's reset; the sources' list keeps its OFF. */
    v.off_late = RCNODE_SPT_RAIL;
    CHECK_EQ(srvn_on_why(&v), SRVN_WHY_OFF_LATE);
    CHECK_EQ(srvn_arm_why(&v), SRVN_WHY_OFF_LATE);
    v.stopped = false;
    CHECK_EQ(srvn_on_why(&v), SRVN_WHY_OFF_LATE);
    CHECK_EQ(srvn_arm_why(&v), SRVN_WHY_OFF_LATE);
    CHECK_EQ(srvn_port_why(&v, 0), SRVN_WHY_OFF_LATE);
    CHECK_EQ(srvn_src_why(&v), SRVN_WHY_OK);
    char late[128];
    CHECK_STR_EQ(srvn_why_text(SRVN_WHY_OFF_LATE, 0u, &v, late, sizeof(late)),
                 ui_tr(TX_SNODE_LOCK_OFF_LATE));
    /* Another source: only the channels whose SOURCE OFF is late. */
    CHECK_EQ(srvn_src_on_why(&v, RCNODE_SPT_PORTS), SRVN_WHY_OK);
    v.src_late = 0x0004u;
    CHECK_EQ(srvn_src_on_why(&v, 0x0004u), SRVN_WHY_OFF_LATE);
    CHECK_EQ(srvn_src_on_why(&v, 0x0008u), SRVN_WHY_OK);
    CHECK_EQ(srvn_src_on_why(&v, RCNODE_SPT_PORTS), SRVN_WHY_OFF_LATE);
    v.stopped = true;
    CHECK_EQ(srvn_src_on_why(&v, 0x0004u), SRVN_WHY_STOPPED);
    v.fresh = false;
    CHECK_EQ(srvn_on_why(&v), SRVN_WHY_NO_STATE);
    linked(&v);
    v.f.flags = 0u;
    CHECK_EQ(srvn_on_why(&v), SRVN_WHY_ARM_FIRST);
    CHECK_EQ(srvn_arm_why(&v), SRVN_WHY_OK);
    linked(&v);
    v.f.fitted = 0x01FEu;
    CHECK_EQ(srvn_port_why(&v, 0), SRVN_WHY_NO_SWITCH);
    v.pw.bec = 0x0002u;
    CHECK_EQ(srvn_port_why(&v, 1), SRVN_WHY_BEC);
    CHECK_EQ(srvn_port_why(&v, 2), SRVN_WHY_OK);
    CHECK_EQ(srvn_src_why(&v), SRVN_WHY_OK);
    v.f.arm = RCNODE_SRV_ARMED;
    CHECK_EQ(srvn_src_why(&v), SRVN_WHY_ARMED);
    linked(&v);
    v.win_st = (uint8_t)SRV_WINS_NONE;
    CHECK_EQ(srvn_src_why(&v), SRVN_WHY_NO_STREAM);
}

TEST_CASE(active_ports_skip_bec_no_switch_and_those_on)
{
    srv_view_t v;
    linked(&v);
    v.w.win.active = 0x00FFu;
    v.f.fitted = 0x01FDu;
    v.pw.bec = 0x0004u;
    v.f.port_on = 0x0008u;
    CHECK_EQ(srvn_active_off(&v), 0x00F1u);
}

TEST_CASE(refusals_read_in_both_languages)
{
    rcnode_srv_win_t w;
    memset(&w, 0, sizeof(w));
    char b[128];
    CHECK_EQ(srvn_op_text(&w, b, sizeof(b)), 0u);   /* taken */
    w.op = RCNODE_OP_SRV_SOURCE;
    w.op_res = RCNODE_SOR_REFUSED;
    w.op_why = RCNODE_SOY_ARMED;
    ui_text_set_language(UI_LANG_EN);
    CHECK(srvn_op_text(&w, b, sizeof(b)) > 0u);
    CHECK_STR_EQ(b, "SERVO NODE REFUSED SOURCE: SOURCE CHANGES ON SAFE ONLY: TAP SAFE NODE FIRST");
    w.op = RCNODE_OP_SRV_CMD;
    w.op_why = RCNODE_SOY_NO_BENCH;
    (void)srvn_op_text(&w, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO NODE REFUSED COMMAND: NO CHANNEL ON BENCH. SET ONE UNDER CHANNELS");
    ui_text_set_language(UI_LANG_DE);
    (void)srvn_op_text(&w, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO MODUL LEHNT BEFEHL AB: KEIN KANAL AUF BENCH. STELLE EINEN UNTER KANÄLE");
    ui_text_set_language(UI_LANG_EN);
    w.op = RCNODE_OP_SRV_SETMV;
    w.op_why = RCNODE_SOY_GRANT;        /* past the panel's grant */
    (void)srvn_op_text(&w, b, sizeof(b));
    CHECK(strstr(b, TR(SVN_R_GRANT)) != NULL);
    /* Every reason of a THROTTLE's refusal has its words; the first not at 0
     * and a grant that is over say different things to do. */
    static const uint8_t k_thr[] = {
        RCNODE_SOY_NO_PANEL, RCNODE_SOY_NOT_ARMED, RCNODE_SOY_NOT_THROTTLE,
        RCNODE_SOY_THR_AGED, RCNODE_SOY_THR_FIRST, RCNODE_SOY_GRANT };
    w.op = RCNODE_OP_SRV_THR;
    for (size_t i = 0u; i < sizeof(k_thr); ++i) {
        w.op_why = k_thr[i];
        (void)srvn_op_text(&w, b, sizeof(b));
        CHECK(strchr(b, '?') == NULL);
        CHECK_EQ(strstr(b, "MOVE IT TO 0 FIRST") != NULL, i == 3u || i == 4u);
        CHECK_EQ(strstr(b, "HOLD RAIL ON, OR ARM NODE") != NULL, i == 5u);
    }
    w.op = RCNODE_OP_SRV_SETMV;
    ui_text_set_language(UI_LANG_DE);
    w.op_res = RCNODE_SOR_NACK;
    w.op_why = 7u;
    (void)srvn_op_text(&w, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO MODUL LEHNT SOLLWERT AB: SEIN IOMCU LEHNTE AB. VERSUCHE ES NEU (CODE 7)");
    ui_text_set_language(UI_LANG_EN);
    rcnode_srv_pw_t p;
    memset(&p, 0, sizeof(p));
    CHECK_EQ(srvn_pw_text(&p, b, sizeof(b)), 0u);
    p.result = RCNODE_SPW_REFUSED;
    p.why = RCNODE_SPY_NO_PANEL;
    p.what = 0x0008u;
    (void)srvn_pw_text(&p, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO NODE REFUSED S4 ON: IT IS NOT ARMED BY THIS PANEL. HOLD 2s ON ARM NODE");
    p.why = RCNODE_SPY_GRANT;
    (void)srvn_pw_text(&p, b, sizeof(b));
    CHECK(strstr(b, TR(SVN_R_GRANT)) != NULL);
    CHECK(strstr(b, "HOLD RAIL ON, OR ARM NODE") != NULL);     /* the way out */
    p.what = RCNODE_SPT_RAIL;
    p.result = RCNODE_SPW_NO_ANSWER;
    (void)srvn_pw_text(&p, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO NODE REFUSED RAIL ON: ITS IOMCU DID NOT ANSWER. TRY AGAIN");
    p.result = RCNODE_SPW_PORTS_OFF;
    p.what = 0x0001u;
    (void)srvn_pw_text(&p, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO NODE REFUSED S1 ON OFF: IT SWITCHED ALL PORTS OFF. SWITCH ON AGAIN WHAT YOU NEED");
}

/* Every reason and every operation of a node of this release has its words,
 * a newer node's a number, and none is cut: the line ends with the reason's
 * last word. */
TEST_CASE(no_reason_is_a_question_mark_or_cut)
{
    static const uint8_t k_ops[] = {
        RCNODE_OP_SRV_SETMV, RCNODE_OP_SRV_SOURCE, RCNODE_OP_SRV_PEAKS,
        RCNODE_OP_SRV_CMD, RCNODE_OP_SRV_THR, RCNODE_OP_SRV_TRIP };
    rcnode_srv_win_t w;
    rcnode_srv_pw_t p;
    memset(&w, 0, sizeof(w));
    memset(&p, 0, sizeof(p));
    char b[UI_ALERT_MAX];
    char end[UI_ALERT_MAX];
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (size_t o = 0u; o < sizeof(k_ops); ++o) {
            w.op = k_ops[o];
            w.op_res = RCNODE_SOR_REFUSED;
            for (unsigned why = RCNODE_SOY_NO_PANEL; why <= 255u; ++why) {
                w.op_why = (uint8_t)why;
                const size_t n = srvn_op_text(&w, b, sizeof(b));
                CHECK_EQ(n, strlen(b));
                CHECK(n + 1u < sizeof(b));
                CHECK(strchr(b, '?') == NULL);
            }
            CHECK(strstr(b, lang == 0 ? "REASON 255" : "GRUND 255") != NULL);
            w.op_why = RCNODE_SOY_NO_CRIT;
            (void)srvn_op_text(&w, b, sizeof(b));
            CHECK(strstr(b, TR(SVN_R_NO_CRIT)) != NULL);
            w.op_res = RCNODE_SOR_NACK;
            w.op_why = 255u;
            (void)srvn_op_text(&w, b, sizeof(b));
            snprintf(end, sizeof(end), TR(SVN_R_NACK), 255u);
            CHECK(strstr(b, end) != NULL);
        }
        p.what = RCNODE_SPT_RAIL;
        p.result = RCNODE_SPW_NACK;
        p.nack = 255u;
        (void)srvn_pw_text(&p, b, sizeof(b));
        CHECK(strstr(b, end) != NULL);
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_fault_names_the_reason_and_its_port)
{
    srv_view_t v;
    linked(&v);
    char b[48];
    v.pw.state = LINK_PW_STATE_FAULT;
    v.pw.reason = LINK_PW_REASON_CRIT;
    v.f.tripped = (uint16_t)(LINK_PW_TRIP_CF(3) | LINK_PW_TRIP_CRIT_N);
    CHECK(srvn_fault_text(&v, b, sizeof(b)) > 0u);
    CHECK(strstr(b, " S4") != NULL);
    /* Without the rail packet: TRIPPED's words. */
    v.pw_fresh = false;
    CHECK(srvn_fault_text(&v, b, sizeof(b)) > 0u);
    CHECK(strstr(b, "S4") != NULL);
}

TEST_CASE(ranges_and_figures)
{
    char b[48];
    CHECK_STR_EQ(srvn_ranges(0x0177u, b, sizeof(b)), "S1-S3,S5-S7,S9");
    CHECK_STR_EQ(srvn_ranges(0u, b, sizeof(b)), "");
    CHECK_STR_EQ(srvn_ranges(0x0155u, b, sizeof(b)), "S1,S3,S5,S7,S9");
    CHECK_STR_EQ(srvn_fmt_v(6024u, b, sizeof(b)), "6.02V");
    CHECK_STR_EQ(srvn_fmt_a(-8, b, sizeof(b)), "-0.01A");
    CHECK_STR_EQ(srvn_fmt_a(-4, b, sizeof(b)), "0.00A");
    CHECK_STR_EQ(srvn_fmt_a(1975, b, sizeof(b)), "1.98A");
    CHECK_STR_EQ(srvn_state_name(LINK_PW_STATE_RUN), "RUN");
    CHECK_STR_EQ(srvn_state_name(RCNODE_SPS_NONE), "--");
}

TEST_CASE(the_footer_line_names_live_then_the_rail_then_none)
{
    srv_view_t v;
    linked(&v);
    ui_text_set_language(UI_LANG_EN);
    char b[64];
    gfx_color_t ink = 0;
    CHECK_STR_EQ(srvn_live_text(&v, b, sizeof(b), &ink), "NODE: NO OUTPUT LIVE");
    CHECK_EQ(ink, ui_theme_color(UI_C_TEXT_DIM));
    /* A port switched on without the rail: the band's amber, in words. */
    v.f.port_on = 0x0002u;
    CHECK_STR_EQ(srvn_live_text(&v, b, sizeof(b), &ink), "Port switched on, rail off");
    CHECK_EQ(ink, ui_theme_color(UI_C_WARN));
    v.pw.state = LINK_PW_STATE_RUN;
    v.f.rail_mv = 6020u;
    v.f.port_on = 0x0007u;
    CHECK_STR_EQ(srvn_live_text(&v, b, sizeof(b), &ink), "RAIL ON 6.02V, PORTS S1-S3");
    CHECK(ink == ui_theme_color(UI_C_DANGER));
    v.f.arm = RCNODE_SRV_ARMED;
    v.w.win.src = 1u | (1u << 2) | (2u << 4);
    CHECK_STR_EQ(srvn_live_text(&v, b, sizeof(b), &ink), "S1-S3 LIVE: 2 PASS, 1 BENCH");
    CHECK(ink == ui_theme_color(UI_C_DANGER));
}

TEST_CASE(the_stream_runs_at_20_a_second_while_open)
{
    CHECK_EQ(srvn_req_win_steps(true, false), 1u);
    CHECK_EQ(srvn_req_win_steps(false, false), 2u);
    CHECK_EQ(srvn_req_win_steps(false, true), 1u);
    srvn_req_t r = { SRVN_REQ_RAIL, 0u, 0u, 0u };
    CHECK(srvn_req_is_off(&r));
    r.on = 1u;
    CHECK(!srvn_req_is_off(&r));
    r.kind = SRVN_REQ_SOURCE;
    r.on = RCNODE_SSRC_OFF;
    CHECK(srvn_req_is_off(&r));
    r.kind = SRVN_REQ_SAFE;
    CHECK(srvn_req_is_off(&r));
    r.kind = SRVN_REQ_SETMV;
    CHECK(!srvn_req_is_off(&r));
    CHECK(!srvn_req_apply(NULL, &r, 0u));
}

TEST_CASE(a_safe_past_the_queue_voids_the_arms_posted_before_it)
{
    srvn_req_t r = { SRVN_REQ_ARM, 0u, 0u, 0u };
    CHECK(srvn_req_void(&r, 4u, 5u));
    CHECK(!srvn_req_void(&r, 5u, 5u));          /* asked after it */
    CHECK(srvn_req_void(&r, UINT32_MAX, 0u));
    r.kind = SRVN_REQ_ARM_RUN;
    CHECK(srvn_req_void(&r, 4u, 5u));
    r.kind = SRVN_REQ_SAFE;
    CHECK(!srvn_req_void(&r, 4u, 5u));          /* an OFF is never dropped */
    r.kind = SRVN_REQ_RAIL;
    CHECK(!srvn_req_void(&r, 4u, 5u));
    CHECK(!srvn_req_void(NULL, 4u, 5u));
}

TEST_CASE(every_gate_has_words_in_both_languages)
{
    srv_view_t v;
    linked(&v);
    char b[128];
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int w = (int)SRVN_WHY_NO_NODE; w <= (int)SRVN_WHY_NONE_ACTIVE; ++w) {
            CHECK(srvn_why_text((srvn_why_t)w, 2u, &v, b, sizeof(b))[0] != '\0');
        }
        CHECK_STR_EQ(srvn_why_text(SRVN_WHY_OK, 0u, &v, b, sizeof(b)), "");
    }
    ui_text_set_language(UI_LANG_EN);
    (void)srvn_why_text(SRVN_WHY_NO_SWITCH, 2u, &v, b, sizeof(b));
    CHECK_STR_EQ(b, "S3 HAS NO SWITCH OF ITS OWN: SWITCH THE RAIL ON OR OFF");
}

/** @brief Each port's critical limit: the node's report while fresh and
 *  with its flag, else 4000mA; the trip tag names it, rounded to 0.1A. */
TEST_CASE(the_critical_limit_is_the_nodes_report_or_4000ma)
{
    srv_view_t v;
    linked(&v);
    CHECK_EQ(srvn_crit_ma(&v, 0u), 4000);
    CHECK(srvn_crit_same(&v));
    v.lim_fresh = true;
    v.lim.flags = RCNODE_SLM_LIMITS;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        v.lim.limit_ma[k] = 1500u;
    }
    CHECK_EQ(srvn_crit_ma(&v, 4u), 1500);
    CHECK(srvn_crit_same(&v));
    v.lim.limit_ma[4] = 1960u;
    CHECK(!srvn_crit_same(&v));
    gfx_color_t ink;
    v.f.tripped = 0x0010u;
    CHECK_STR_EQ(srvn_port_tag(&v, 4u, &ink), "CRIT 2.0A");
    CHECK_EQ(ink, UI_DANGER);
    v.lim.limit_ma[4] = 100u;
    CHECK_STR_EQ(srvn_port_tag(&v, 4u, &ink), "CRIT 0.1A");
    /* On with the rail on: the red of its OFF button.  Without the rail the
     * switch reads ON in amber, as the band's NODE PORT ON. */
    v.f.tripped = 0u;
    v.f.fitted |= 0x0010u;
    v.f.port_on = 0x0010u;
    v.pw_fresh = false;
    v.f.flags |= RCNODE_SF_RAIL;
    CHECK_STR_EQ(srvn_port_tag(&v, 4u, &ink), "ON");
    CHECK_EQ(ink, UI_DANGER);
    CHECK(srvn_port_live(&v, 4u));
    CHECK(!srvn_port_live(&v, 3u));
    CHECK(!srvn_port_live(&v, 16u));
    CHECK(!srvn_port_live(NULL, 4u));
    v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
    CHECK_STR_EQ(srvn_port_tag(&v, 4u, &ink), "ON");
    CHECK_EQ(ink, UI_WARN);
    CHECK(!srvn_port_live(&v, 4u));
    v.f.port_on = 0u;
    v.f.tripped = 0x0010u;
    /* Without the flag, stale, past port 8, or 0 (not read): 4000mA. */
    v.lim.flags = 0u;
    CHECK_EQ(srvn_crit_ma(&v, 4u), 4000);
    CHECK_STR_EQ(srvn_port_tag(&v, 4u, &ink), "CRIT 4.0A");
    v.lim.flags = RCNODE_SLM_LIMITS;
    v.lim_fresh = false;
    CHECK_EQ(srvn_crit_ma(&v, 4u), 4000);
    v.lim_fresh = true;
    CHECK_EQ(srvn_crit_ma(&v, 9u), 4000);
    v.lim.limit_ma[2] = 0u;
    CHECK_EQ(srvn_crit_ma(&v, 2u), 4000);
    CHECK_EQ(srvn_crit_ma(NULL, 0u), 4000);
}

int main(void)
{
    RUN(figures_show_only_while_the_window_is_fresh);
    RUN(the_rail_state_follows_state_then_the_frame);
    RUN(live_needs_armed_power_and_a_source);
    RUN(a_bec_port_and_an_unknown_bec_count_as_live);
    RUN(the_gates_name_their_first_reason);
    RUN(active_ports_skip_bec_no_switch_and_those_on);
    RUN(refusals_read_in_both_languages);
    RUN(the_fault_names_the_reason_and_its_port);
    RUN(ranges_and_figures);
    RUN(the_footer_line_names_live_then_the_rail_then_none);
    RUN(the_stream_runs_at_20_a_second_while_open);
    RUN(a_safe_past_the_queue_voids_the_arms_posted_before_it);
    RUN(every_gate_has_words_in_both_languages);
    RUN(no_reason_is_a_question_mark_or_cut);
    RUN(the_critical_limit_is_the_nodes_report_or_4000ma);
    return test_summary("srvn_model");
}
