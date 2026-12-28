/**
 * @file
 * @brief SERVO NODE (srvn_screen.h) through the router: the hub's ninth
 *        tile opens it, grey without a node; the tabs; every ON a 2s hold
 *        that sends nothing on an early release or without its gate; every
 *        OFF on the press, also as a second finger over a held hold; a
 *        lower set point at once, a raise while the rail is on after its
 *        hold; the source list while SAFE only; the node's refusals and a
 *        trip in the alert band; leaving sends SAFE; the stream's rate;
 *        the layout: every part inside the body over the footer, the
 *        buttons a finger tall, and no two parts of one view overlapping.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"
#include "srvn_push.h"

#include "link_pages_power.h"
#include "servo_screen.h"
#include "srvn_screen.h"
#include "srvn_model.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "../../shared/ui/servo/servo_screen_test.h"
#include "../../shared/ui/servo_node/srvn_int.h"
#include "../../shared/ui/servo_node/srvn_screen_test.h"

/** @brief A frame at 60 frames a second. */
#define DT (1.0f / 60.0f)

/** @brief The node's view: linked, the stream fresh, SAFE, accepted.
 *  @param v Receives it.  @param rail The rail on. */
static void node(srv_view_t *v, bool rail)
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
    v->f.flags = RCNODE_SF_ACCEPTED | RCNODE_SF_IOMCU | (rail ? RCNODE_SF_RAIL : 0u);
    v->f.fitted = 0x01FFu;
    v->f.port_on = rail ? 0x0001u : 0u;
    v->pw.state = rail ? LINK_PW_STATE_RUN : LINK_PW_STATE_OFF;
    v->pw.set_mv = 5000u;
    v->w.win.flags = RCNODE_SWF_PASS;
    v->w.win.active = 0x0007u;
}

/** @brief Drop every request queued. */
static void drain(void)
{
    while (srvn_screen_take(NULL)) {
    }
}

/** @brief SERVO NODE on top from the hub's tile, with view @p v. */
static void open(const srv_view_t *v)
{
    settings_set_store(NULL);
    settings_init();
    fresh();
    to_overview();
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, "D4:F9:8D:12:5B:20 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-5B20");
    srvn_screen_set_view(v, 1000u);
    ui_router_goto(SCREEN_SERVO);
    const gfx_rect_t r = servo_hub_tile_rect(SERVO_HUB_NODE_TILE);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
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

/** @brief Press a part with contact @p id for @p s seconds; release when
 *         @p up. */
static void hold(srvn_part_t p, int k, float s, uint8_t id, bool up)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, id);
    for (int i = 0; i < (int)(s * 60.0f + 0.5f); ++i) {
        ui_router_tick(DT);
    }
    if (up) {
        touch(x, y, TOUCH_EVENT_UP, id);
        ui_router_tick(DT);
    }
}

/** @brief The next request, kind NONE for none. */
static srvn_req_t next(void)
{
    srvn_req_t r = { 0u, 0u, 0u, 0u };
    (void)srvn_screen_take(&r);
    return r;
}

TEST_CASE(the_ninth_tile_opens_servo_node_and_home_returns)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_NODE);
    CHECK(srvn_screen_open());
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_CHANNELS);
    CHECK_STR_EQ(ui_router_title(SCREEN_SERVO_NODE), "SERVO NODE");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(ui_router_title(SCREEN_SERVO_NODE), "SERVO MODUL");
    ui_text_set_language(UI_LANG_EN);
    CHECK_EQ(ui_router_parent(SCREEN_SERVO_NODE), SCREEN_SERVO);
    char line[64];
    bool grey = true;
    (void)servo_hub_node_line(line, sizeof(line), &grey, NULL);
    CHECK(!grey);
    CHECK(strstr(line, "rcbench-srv-5B20") != NULL);
}

/* Every state of the link fits the tile, 312px, in the small face: beside
 * the node's name, or alone where the two are wider. */
TEST_CASE(the_tiles_line_fits_with_every_state_of_the_link)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    v.fresh = false;
    char line[64];
    for (int lang = 0; lang < UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int link = SRV_LINK_STARTING; link <= SRV_LINK_TAKEN; ++link) {
            v.link = (uint8_t)link;
            srvn_screen_set_view(&v, 1000u);
            (void)servo_hub_node_line(line, sizeof(line), NULL, NULL);
            CHECK(line[0] != '\0');
            CHECK(gfx_text_width(&gfx_font_8x16, line, 1)
                  <= servo_hub_tile_rect(SERVO_HUB_NODE_TILE).w - 16);
        }
        v.link = (uint8_t)SRV_LINK_CONNECTING;
        srvn_screen_set_view(&v, 1000u);
        (void)servo_hub_node_line(line, sizeof(line), NULL, NULL);
        CHECK_STR_EQ(line, lang == UI_LANG_DE
                               ? "rcbench-srv-5B20 WIRD VERBUNDEN"
                               : "rcbench-srv-5B20 CONNECTING");
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_tile_is_grey_without_a_node_and_says_why)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    ui_router_goto(SCREEN_SERVO);
    settings_set_text(SET_TEXT_SNODE_ADDR, "");
    const gfx_rect_t r = servo_hub_tile_rect(SERVO_HUB_NODE_TILE);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
    ui_router_tick(DT);
    CHECK_EQ(ui_router_current(), SCREEN_SERVO);
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), TR(SVN_NO_NODE));
    }
}

TEST_CASE(tabs_switch_and_a_row_opens_its_channel)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_PASS);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_PASS);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_POWER);
    tap_part(SRVN_P_TAB, SRVN_TAB_CHANNELS);
    tap_part(SRVN_P_ROW, 4);
    CHECK_EQ(srvn_screen_channel(), 4);
    tap_part(SRVN_P_CH_NEXT, 0);
    CHECK_EQ(srvn_screen_channel(), 5);
    tap_part(SRVN_P_CH_PREV, 0);
    tap_part(SRVN_P_CH_PREV, 0);
    CHECK_EQ(srvn_screen_channel(), 3);
    tap_part(SRVN_P_CH_BACK, 0);
    CHECK_EQ(srvn_screen_channel(), -1);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

TEST_CASE(rail_on_is_a_2s_hold_and_an_early_release_sends_nothing)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    hold(SRVN_P_RAIL, 0, 1.5f, 1, true);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    hold(SRVN_P_RAIL, 0, UI_HOLD_S + 0.1f, 1, true);
    const srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_RAIL);
    CHECK_EQ(r.on, 1u);
    CHECK(r.b != 0u);           /* each hold its own number */
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    hold(SRVN_P_RAIL, 0, UI_HOLD_S + 0.1f, 1, true);
    CHECK_EQ(next().b, r.b + 1u);
}

TEST_CASE(an_on_without_the_nodes_arm_takes_no_hold_and_says_why)
{
    srv_view_t v;
    node(&v, false);
    v.f.flags = RCNODE_SF_IOMCU;   /* no ARM held on the node */
    open(&v);
    hold(SRVN_P_RAIL, 0, UI_HOLD_S + 0.5f, 1, true);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), TR(SVN_ARM_FIRST));
    }
}

TEST_CASE(offs_act_on_the_press_also_as_a_second_finger)
{
    srv_view_t v;
    node(&v, true);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* A finger holds port S2's ON; a second presses RAIL OFF. */
    hold(SRVN_P_PORT, 1, 0.5f, 1, false);
    int x = 0, y = 0;
    center(SRVN_P_RAIL, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 2);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_RAIL);
    CHECK_EQ(r.on, 0u);
    /* A third presses S1's PORT OFF and ALL PORTS OFF. */
    center(SRVN_P_PORT, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 3);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PORT);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(r.a, 0x0001u);
    center(SRVN_P_ALL_OFF, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 4);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PORT);
    CHECK_EQ(r.on, 0u);
    CHECK(r.a != 0u);
    CHECK(srvn_screen_tab() == SRVN_TAB_POWER);
}

TEST_CASE(disarm_acts_on_the_press_and_leave_sends_safe)
{
    srv_view_t v;
    node(&v, false);
    v.f.arm = RCNODE_SRV_ARMED;
    open(&v);
    int x = 0, y = 0;
    center(SRVN_P_ARM, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    CHECK_EQ(next().kind, SRVN_REQ_SAFE);
    touch(x, y, TOUCH_EVENT_UP, 1);
    ui_router_goto(SCREEN_SERVO);
    CHECK_EQ(next().kind, SRVN_REQ_SAFE);
    CHECK(!srvn_screen_open());
}

TEST_CASE(arm_is_a_2s_hold)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    hold(SRVN_P_ARM, 0, UI_HOLD_S + 0.1f, 1, true);
    CHECK_EQ(next().kind, SRVN_REQ_ARM);
}

TEST_CASE(a_lower_set_point_goes_at_once_a_raise_while_on_after_its_hold)
{
    srv_view_t v;
    node(&v, true);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    tap_part(SRVN_P_MV_DOWN, 0);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SETMV);
    CHECK_EQ(r.a, 4900u);
    CHECK_EQ(r.on, 0u);
    tap_part(SRVN_P_MV_UP, 0);   /* 5000 again over the 4900 out */
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SETMV);
    CHECK_EQ(r.a, 5000u);
    tap_part(SRVN_P_MV_UP, 0);   /* 5100: over the 5000 set */
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_NONE);
    CHECK_EQ(srvn_screen_mv(), 5100u);
    hold(SRVN_P_MV_SET, 0, 1.0f, 1, true);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    hold(SRVN_P_MV_SET, 0, UI_HOLD_S + 0.1f, 1, true);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SETMV);
    CHECK_EQ(r.a, 5100u);
    CHECK_EQ(r.on, 1u);
    CHECK(r.b != 0u);           /* its hold's number */
}

TEST_CASE(set_point_steps_stand_until_the_node_reads_them_back)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* Three steps, a frame with the old 5000 after each. */
    uint32_t t = 1000u;
    for (int i = 0; i < 3; ++i) {
        tap_part(SRVN_P_MV_DOWN, 0);
        t += 17u;
        srvn_screen_set_view(&v, t);
    }
    CHECK_EQ(srvn_screen_mv(), 4700u);
    const srvn_req_t r = next();       /* the last of the three queued */
    CHECK_EQ(r.kind, SRVN_REQ_SETMV);
    CHECK_EQ(r.a, 4700u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    /* The first read-back is not the last value: 4700 stands. */
    v.pw.set_mv = 4900u;
    srvn_screen_set_view(&v, t += 17u);
    CHECK_EQ(srvn_screen_mv(), 4700u);
    tap_part(SRVN_P_MV_DOWN, 0);       /* steps on from 4700, not 4900 */
    CHECK_EQ(srvn_screen_mv(), 4600u);
    CHECK_EQ(next().a, 4600u);
    v.pw.set_mv = 4600u;               /* the read-back */
    srvn_screen_set_view(&v, t += 17u);
    CHECK_EQ(srvn_screen_mv(), 4600u);
    v.pw.set_mv = 5000u;               /* written elsewhere: the keys follow */
    srvn_screen_set_view(&v, t += 17u);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    /* Never read back: the node's value again after SRVN_MV_PEND_MS. */
    tap_part(SRVN_P_MV_UP, 0);
    srvn_screen_set_view(&v, t + SRVN_MV_PEND_MS - 1u);
    CHECK_EQ(srvn_screen_mv(), 5100u);
    srvn_screen_set_view(&v, t += SRVN_MV_PEND_MS);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    /* Refused: the node's value at once. */
    tap_part(SRVN_P_MV_UP, 0);
    v.w.win.op_seq = (uint8_t)(v.w.win.op_seq + 1u);
    v.w.win.op = RCNODE_OP_SRV_SETMV;
    v.w.win.op_res = RCNODE_SOR_REFUSED;
    srvn_screen_set_view(&v, t += 17u);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    /* An OFF keeps it: the keys and the write out stay one value. */
    drain();
    tap_part(SRVN_P_MV_DOWN, 0);
    tap_part(SRVN_P_ALL_OFF, 0);
    srvn_screen_set_view(&v, t += 17u);
    CHECK_EQ(srvn_screen_mv(), 4900u);
    srvn_req_t q = next();
    CHECK_EQ(q.kind, SRVN_REQ_PORT);
    q = next();
    CHECK_EQ(q.kind, SRVN_REQ_SETMV);
    CHECK_EQ(q.a, 4900u);
    v.pw.set_mv = 4900u;
    srvn_screen_set_view(&v, t += 17u);
    v.pw.set_mv = 5000u;
    srvn_screen_set_view(&v, t += 17u);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    /* A stop ends it and takes the write still queued with it. */
    tap_part(SRVN_P_MV_DOWN, 0);
    v.stopped = true;
    srvn_screen_set_view(&v, t += 17u);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    v.stopped = false;
    srvn_screen_set_view(&v, t += 17u);
    for (int i = 0; i < 40; ++i) {
        tap_part(SRVN_P_MV_UP, 0);
        srvn_screen_set_view(&v, t += 17u);
    }
    CHECK_EQ(srvn_screen_mv(), RCNODE_SMV_MAX);
    drain();
}

TEST_CASE(a_step_back_to_the_read_back_supersedes_the_write_out)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* UP then DOWN before a read-back: the queued 5100 goes, 5000 is
     * written last. */
    tap_part(SRVN_P_MV_UP, 0);
    srvn_screen_set_view(&v, 1017u);
    tap_part(SRVN_P_MV_DOWN, 0);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SETMV);
    CHECK_EQ(r.a, 5000u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    /* The 5100 already handed out: 5000 still follows it. */
    tap_part(SRVN_P_MV_UP, 0);
    CHECK_EQ(next().a, 5100u);
    srvn_screen_set_view(&v, 1034u);
    tap_part(SRVN_P_MV_DOWN, 0);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SETMV);
    CHECK_EQ(r.a, 5000u);
    /* Read back, nothing out: a step there and back writes both. */
    srvn_screen_set_view(&v, 1051u);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

TEST_CASE(a_set_point_out_is_followed_across_leaving_and_reopening)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    tap_part(SRVN_P_MV_DOWN, 0);
    CHECK_EQ(next().a, 4900u);
    ui_router_goto(SCREEN_SERVO);
    srvn_screen_set_view(&v, 1017u);       /* the old 5000, screen closed */
    const gfx_rect_t r = servo_hub_tile_rect(SERVO_HUB_NODE_TILE);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
    ui_router_tick(DT);
    CHECK(srvn_screen_open());
    srvn_screen_set_view(&v, 1034u);
    CHECK_EQ(srvn_screen_mv(), 4900u);
    v.pw.set_mv = 4900u;                   /* the read-back */
    srvn_screen_set_view(&v, 1051u);
    CHECK_EQ(srvn_screen_mv(), 4900u);
    v.pw.set_mv = 5000u;                   /* settled: the keys follow */
    srvn_screen_set_view(&v, 1068u);
    CHECK_EQ(srvn_screen_mv(), 5000u);
    drain();
}

TEST_CASE(a_raise_with_the_rail_off_goes_at_once)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    tap_part(SRVN_P_MV_UP, 0);
    const srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SETMV);
    CHECK_EQ(r.a, 5100u);
    CHECK_EQ(r.b, 0u);          /* a tap has no hold's number */
}

TEST_CASE(the_source_list_opens_while_safe_and_its_rows_are_taps)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_SRC, 5);
    CHECK_EQ(srvn_screen_list(), 5);
    tap_part(SRVN_P_LIST, RCNODE_SSRC_BENCH);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SOURCE);
    CHECK_EQ(r.on, RCNODE_SSRC_BENCH);
    CHECK_EQ(r.a, 0x0020u);
    CHECK_EQ(srvn_screen_list(), -1);
    tap_part(SRVN_P_SRC, 0);
    tap_part(SRVN_P_LIST, SRVN_LIST_ROWS - 1);
    r = next();
    CHECK_EQ(r.on, RCNODE_SSRC_PASS);
    CHECK_EQ(r.a, RCNODE_SPT_PORTS);
    /* A press off the list closes it and does nothing else. */
    tap_part(SRVN_P_SRC, 2);
    tap(1000, UI_BAND_H + 420);
    CHECK_EQ(srvn_screen_list(), -1);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

/** @brief A tap at panel x @p x on row @p k of the 9, @p y0 and @p pitch
 *         the rows' top and pitch, body px. */
static void tap_row(int x, int k, int y0, int pitch)
{
    tap(x, UI_BAND_H + y0 + k * pitch + pitch / 2);
    ui_router_tick(DT);
}

/* PASS: a row opens the source list from CH to the list's left edge and in
 * the gap under it; a second tap at the same place picks nothing in the
 * list.  Right of it the row takes nothing.  CHANNELS: the source tag opens
 * the list, the channel's number and the rest of the row the channel. */
TEST_CASE(a_row_takes_the_source_tap_beside_its_tag)
{
    static const struct { int tab, x, y0, pitch; bool list, chan; } k[] = {
        { SRVN_TAB_PASS, 8, 120, 29, true, false },
        { SRVN_TAB_PASS, 30, 120, 29, true, false },
        { SRVN_TAB_PASS, 135, 120, 29, true, false },
        { SRVN_TAB_PASS, 261, 120, 29, true, false },
        { SRVN_TAB_PASS, 262, 120, 29, false, false },
        { SRVN_TAB_PASS, 400, 120, 29, false, false },
        { SRVN_TAB_PASS, 700, 120, 29, false, false },
        { SRVN_TAB_PASS, 1010, 120, 29, false, false },
        { SRVN_TAB_CHANNELS, 8, 120, 35, false, true },
        { SRVN_TAB_CHANNELS, 59, 120, 35, false, true },
        { SRVN_TAB_CHANNELS, 60, 120, 35, true, false },
        { SRVN_TAB_CHANNELS, 209, 120, 35, true, false },
        { SRVN_TAB_CHANNELS, 210, 120, 35, false, true },
        { SRVN_TAB_CHANNELS, 700, 120, 35, false, true },
        { SRVN_TAB_CHANNELS, 1010, 120, 35, false, true },
    };
    srv_view_t v;
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (int row = 0; row < 9; ++row) {
            node(&v, false);
            open(&v);
            tap_part(SRVN_P_TAB, k[i].tab);
            tap_row(k[i].x, row, k[i].y0, k[i].pitch);
            CHECK_EQ(srvn_screen_list(), k[i].list ? row : -1);
            CHECK_EQ(srvn_screen_channel(), k[i].chan ? row : -1);
            tap_row(k[i].x, row, k[i].y0, k[i].pitch);  /* and again */
            CHECK_EQ(next().kind, SRVN_REQ_NONE);
        }
    }
}

/* What a tap opens stands clear of the control that opened it: the source
 * list of its row's target on PASS and CHANNELS and of the channel view's
 * tag. */
TEST_CASE(the_source_list_opens_beside_the_finger)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    const gfx_rect_t l = srvn_part_rect(SRVN_P_LIST, 0);
    for (int tab = SRVN_TAB_CHANNELS; tab <= SRVN_TAB_PASS; ++tab) {
        tap_part(SRVN_P_TAB, tab);
        for (int row = 0; row < 9; ++row) {
            const gfx_rect_t r = srvn_part_rect(SRVN_P_SRC, row);
            CHECK(r.x + r.w <= l.x);
        }
    }
    const gfx_rect_t c = srvn_part_rect(SRVN_P_CH_SRC, 0);
    CHECK(c.x + c.w <= l.x);
}

/* The tabs take a press from the body's first row to the rail strip. */
TEST_CASE(the_tabs_take_a_press_on_48px)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    const gfx_rect_t r = srvn_part_rect(SRVN_P_TAB, SRVN_TAB_POWER);
    tap(r.x + 20, UI_BAND_H);
    ui_router_tick(DT);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_POWER);
    tap(srvn_part_rect(SRVN_P_TAB, SRVN_TAB_PASS).x + 20, UI_BAND_H + 47);
    ui_router_tick(DT);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_PASS);
}

TEST_CASE(a_source_while_armed_is_refused_with_its_reason)
{
    srv_view_t v;
    node(&v, false);
    v.f.arm = RCNODE_SRV_ARMED;
    open(&v);
    tap_part(SRVN_P_SRC, 1);
    CHECK_EQ(srvn_screen_list(), -1);
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), TR(SVN_SAFE_ONLY));
    }
    tap_part(SRVN_P_TAB, SRVN_TAB_PASS);
    tap_part(SRVN_P_ALL_PASS, 0);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    tap_part(SRVN_P_RESET_COUNTS, 0);
    const srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PEAKS);
    CHECK_EQ(r.on, RCNODE_SPK_COUNTS);
}

TEST_CASE(a_refusal_shows_as_a_notice_and_a_trip_as_an_alert)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    v.w.win.op_seq = 1u;
    v.w.win.op = RCNODE_OP_SRV_SETMV;
    v.w.win.op_res = RCNODE_SOR_REFUSED;
    v.w.win.op_why = RCNODE_SOY_HOLD;
    srvn_screen_set_view(&v, 1100u);
    CHECK(ui_router_alert() != NULL);
    CHECK(ui_router_alert_is_notice());
    ui_router_set_alert(NULL);
    v.f.tripped = (uint16_t)(LINK_PW_TRIP_CF(3) | LINK_PW_TRIP_CRIT_N);
    v.trips = 1u;
    srvn_screen_set_view(&v, 1200u);
    CHECK(ui_router_alert() != NULL);
    CHECK(!ui_router_alert_is_notice());
    if (ui_router_alert() != NULL) {
        CHECK(strstr(ui_router_alert(), "S4") != NULL);
    }
}

TEST_CASE(the_queue_keeps_an_off_when_full)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_PASS);
    for (int i = 0; i < 20; ++i) {
        tap_part(SRVN_P_RESET_COUNTS, 0);
    }
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    int x = 0, y = 0;
    center(SRVN_P_ALL_OFF, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    touch(x, y, TOUCH_EVENT_UP, 1);
    bool off = false;
    srvn_req_t r;
    while (srvn_screen_take(&r)) {
        off = off || (r.kind == SRVN_REQ_PORT && r.on == 0u);
    }
    CHECK(off);
}

TEST_CASE(offs_are_never_dropped_and_undo_the_ons_queued)
{
    srv_view_t v;
    node(&v, true);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* 30 OFF presses of S1 while the view still shows it on, then RAIL
     * OFF and DISARM's SAFE: all three kinds come out, once each. */
    int x = 0, y = 0;
    center(SRVN_P_PORT, 0, &x, &y);
    for (int i = 0; i < 30; ++i) {
        touch(x, y, TOUCH_EVENT_DOWN, 1);
        touch(x, y, TOUCH_EVENT_UP, 1);
    }
    center(SRVN_P_RAIL, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 2);
    touch(x, y, TOUCH_EVENT_UP, 2);
    ui_router_goto(SCREEN_SERVO);   /* leaving: no SAFE, nothing armed */
    srvn_req_t r;
    unsigned port = 0u, rail = 0u, n = 0u;
    while (srvn_screen_take(&r)) {
        ++n;
        port += r.kind == SRVN_REQ_PORT && r.on == 0u && r.a == 0x0001u ? 1u : 0u;
        rail += r.kind == SRVN_REQ_RAIL && r.on == 0u ? 1u : 0u;
    }
    CHECK_EQ(port, 1u);
    CHECK_EQ(rail, 1u);
    CHECK_EQ(n, 2u);
    /* A RAIL ON queued before a RAIL OFF does not go after it. */
    node(&v, false);
    open(&v);
    hold(SRVN_P_RAIL, 0, UI_HOLD_S + 0.1f, 1, true);
    node(&v, true);
    srvn_screen_set_view(&v, 1100u);
    center(SRVN_P_RAIL, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_RAIL);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

TEST_CASE(all_ports_off_ends_every_port_on_queued_and_owed)
{
    srv_view_t v;
    node(&v, true);   /* S1 on */
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    hold(SRVN_P_PORT, 1, UI_HOLD_S + 0.1f, 1, true);   /* S2's ON queued */
    int x = 0, y = 0;
    center(SRVN_P_ALL_OFF, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PORT);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(r.a, RCNODE_SPT_PORTS);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);   /* S2's ON is gone */
    /* An ON already handed to the controller: the OFF of all nine ends it
     * there too, and RAIL OFF ends a rail ON owed. */
    srv_node_t c;
    srv_node_init(&c);
    c.en = true;
    c.linked = true;
    c.info_ok = true;
    c.bonded = true;
    const srvn_req_t on = { SRVN_REQ_PORT, 1u, 0x0002u, 0u };
    CHECK(srvn_req_apply(&c, &on, 0u));
    CHECK_EQ(c.port_on_due, 0x0002u);
    CHECK(srvn_req_apply(&c, &r, 0u));
    CHECK_EQ(c.port_on_due, 0u);
    CHECK_EQ(c.port_off_due, RCNODE_SPT_PORTS);
    const srvn_req_t ron = { SRVN_REQ_RAIL, 1u, 0u, 0u };
    const srvn_req_t roff = { SRVN_REQ_RAIL, 0u, 0u, 0u };
    CHECK(srvn_req_apply(&c, &ron, 0u));
    CHECK(srvn_req_apply(&c, &on, 0u));
    CHECK(srvn_req_apply(&c, &roff, 0u));
    CHECK(!c.rail_on_due);
    CHECK_EQ(c.port_on_due, 0u);
    CHECK(c.rail_off_due);
}

/** @brief Frames of 1/60s for @p s seconds. */
static void frames(float s)
{
    for (int i = 0; i < (int)(s * 60.0f + 0.5f); ++i) {
        ui_router_tick(DT);
    }
}

TEST_CASE(an_off_by_another_finger_ends_every_running_on_hold)
{
    srv_view_t v;
    node(&v, true);   /* S1 on, the rail on */
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* Finger 1 holds S2's ON; finger 2 presses ALL PORTS OFF; finger 1
     * stays down past 2s, then lifts. */
    int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    center(SRVN_P_PORT, 1, &x1, &y1);
    touch(x1, y1, TOUCH_EVENT_DOWN, 1);
    frames(0.5f);
    center(SRVN_P_ALL_OFF, 0, &x2, &y2);
    touch(x2, y2, TOUCH_EVENT_DOWN, 2);
    touch(x2, y2, TOUCH_EVENT_UP, 2);
    frames(UI_HOLD_S + 0.5f);
    touch(x1, y1, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PORT);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);   /* no ON after the OFF */
    /* The same for a raise's hold and RAIL OFF. */
    tap_part(SRVN_P_MV_UP, 0);
    center(SRVN_P_MV_SET, 0, &x1, &y1);
    touch(x1, y1, TOUCH_EVENT_DOWN, 1);
    frames(1.0f);
    center(SRVN_P_RAIL, 0, &x2, &y2);
    touch(x2, y2, TOUCH_EVENT_DOWN, 2);
    touch(x2, y2, TOUCH_EVENT_UP, 2);
    frames(UI_HOLD_S);
    touch(x1, y1, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_RAIL);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

TEST_CASE(a_rail_trip_ends_the_running_hold_and_drops_the_queued_ons)
{
    srv_view_t v;
    node(&v, true);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* S3's ON taken and queued; a raise waiting for its hold. */
    hold(SRVN_P_PORT, 2, UI_HOLD_S + 0.1f, 1, true);
    tap_part(SRVN_P_MV_UP, 0);
    /* S2's ON held; the rail trips at 1.5s; the contact stays past 2s. */
    int x = 0, y = 0;
    center(SRVN_P_PORT, 1, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    frames(1.5f);
    v.trips = 1u;
    v.f.tripped = (uint16_t)(LINK_PW_TRIP_CF(3) | LINK_PW_TRIP_RAIL);
    srvn_screen_set_view(&v, 1100u);
    frames(1.0f);
    touch(x, y, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);   /* no ON, queued or new */
    ui_router_set_alert(NULL);
    hold(SRVN_P_MV_SET, 0, UI_HOLD_S + 0.1f, 1, true);   /* no raise waits */
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    /* A new hold after the trip is taken again. */
    hold(SRVN_P_PORT, 1, UI_HOLD_S + 0.1f, 1, true);
    const srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PORT);
    CHECK_EQ(r.on, 1u);
    CHECK_EQ(r.a, 0x0002u);
    CHECK(r.b != 0u);                       /* its hold's number */
    hold(SRVN_P_ACTIVE_ON, 0, UI_HOLD_S + 0.1f, 1, true);
    const srvn_req_t all = next();
    CHECK_EQ(all.kind, SRVN_REQ_PORT);
    CHECK_EQ(all.on, 1u);
    CHECK_EQ(all.b, r.b + 1u);
}

TEST_CASE(a_stop_latched_during_a_hold_ends_it)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    int x = 0, y = 0;
    center(SRVN_P_RAIL, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    frames(1.0f);
    ui_bench_status_t st = *ui_router_status();
    st.stop_latched = true;
    ui_router_set_status(&st);
    frames(UI_HOLD_S);
    touch(x, y, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    st.stop_latched = false;
    ui_router_set_status(&st);
}

/* An OFF pressed on the node under a hold here, and up to 500ms before one:
 * the hold ends and sends nothing, and the band says why.  One
 * begun 500ms after it is taken. */
TEST_CASE(an_off_pressed_on_the_node_ends_the_holds_of_the_panel)
{
    static const srvn_part_t k_part[] = { SRVN_P_RAIL, SRVN_P_ARM };
    for (unsigned i = 0u; i < 4u; ++i) {
        srv_view_t v;
        node(&v, i % 2u != 0u);
        v.node_offs = 7u;
        open(&v);
        const srvn_part_t p = k_part[i % 2u];
        int x = 0, y = 0;
        center(p, 0, &x, &y);
        if (i < 2u) {
            touch(x, y, TOUCH_EVENT_DOWN, 1);
            frames(1.9f);
            ++v.node_offs;
            srvn_screen_set_view(&v, 3000u);
        } else {
            ++v.node_offs;
            srvn_screen_set_view(&v, 3000u);
            srvn_screen_set_view(&v, 3499u);
            touch(x, y, TOUCH_EVENT_DOWN, 1);
            ui_router_tick(DT);
            srvn_screen_set_view(&v, 3500u);
        }
        ui_router_tick(DT);
        CHECK(ui_router_alert() != NULL
              && strcmp(ui_router_alert(), TR(HOLD_NODE_OFF)) == 0);
        frames(UI_HOLD_S + 0.2f);
        touch(x, y, TOUCH_EVENT_UP, 1);
        ui_router_tick(DT);
        CHECK_EQ(next().kind, SRVN_REQ_NONE);
        srvn_screen_set_view(&v, 3600u);
        hold(p, 0, UI_HOLD_S + 0.1f, 1, true);
        CHECK_EQ(next().kind, p == SRVN_P_RAIL ? SRVN_REQ_RAIL : SRVN_REQ_ARM);
    }
}

TEST_CASE(a_channels_source_off_keeps_the_rest_of_all_pass_through)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_PASS);
    tap_part(SRVN_P_ALL_PASS, 0);
    tap_part(SRVN_P_SRC, 0);
    tap_part(SRVN_P_LIST, RCNODE_SSRC_OFF);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SOURCE);
    CHECK_EQ(r.on, RCNODE_SSRC_OFF);
    CHECK_EQ(r.a, 0x0001u);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_SOURCE);
    CHECK_EQ(r.on, RCNODE_SSRC_PASS);
    CHECK_EQ(r.a, 0x01FEu);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

TEST_CASE(leaving_after_an_arm_not_yet_answered_sends_safe)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    hold(SRVN_P_ARM, 0, UI_HOLD_S + 0.1f, 1, true);
    /* The view still says SAFE; the ARM still waits in the queue. */
    ui_router_goto(SCREEN_SERVO);
    CHECK_EQ(next().kind, SRVN_REQ_SAFE);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);   /* the ARM queued is dropped */
    /* An ARM already taken by the panel: SAFE follows on leave. */
    node(&v, false);
    open(&v);
    hold(SRVN_P_ARM, 0, UI_HOLD_S + 0.1f, 1, true);
    CHECK_EQ(next().kind, SRVN_REQ_ARM);
    ui_router_goto(SCREEN_SERVO);
    CHECK_EQ(next().kind, SRVN_REQ_SAFE);
}

TEST_CASE(the_traces_place_samples_by_age_at_either_stream_rate)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    /* 20s in the background at 10 windows a second, then 2s at 20: each
     * window stands by its number, 50ms a bucket, so the 200 buckets hold
     * 10s at either rate. */
    uint32_t t = 1000u;
    uint16_t num = 1u;
    v.win_steps = 2u;
    for (int i = 0; i < 200; ++i) {
        srvn_push_num(&v, num++, t += 100u);
        srvn_screen_set_view(&v, t);
    }
    v.win_steps = 1u;
    for (int i = 0; i < 40; ++i) {
        srvn_push_num(&v, num++, t += 50u);
        srvn_screen_set_view(&v, t);
    }
    const srvn_graph_t *g = srvn_screen_graph();
    CHECK_EQ(srvn_screen_trace_count(), 40 + 80);   /* windows in 10s */
    bool join = false;
    /* The newest 40 buckets: one window each, joined. */
    for (int i = SRVN_GRAPH_N - 40; i < SRVN_GRAPH_N; ++i) {
        CHECK(srvn_graph_held(g, SRVN_SPAN_10S, i));
    }
    /* Before them 8s at 10 a second: every other bucket holds a window. */
    int held = 0;
    for (int i = 0; i < SRVN_GRAPH_N - 40; ++i) {
        held += srvn_graph_held(g, SRVN_SPAN_10S, i) ? 1 : 0;
    }
    CHECK_EQ(held, 80);
    (void)srvn_graph_at(g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, SRVN_GRAPH_N - 1, &join);
    CHECK(join);
    /* A lost window breaks the line. */
    num = (uint16_t)(num + 1u);
    srvn_push_num(&v, num++, t += 100u);
    srvn_screen_set_view(&v, t);
    (void)srvn_graph_at(g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, SRVN_GRAPH_N - 1, &join);
    CHECK(!join);
    CHECK(!srvn_graph_held(g, SRVN_SPAN_10S, SRVN_GRAPH_N - 2));
}

TEST_CASE(the_traces_start_again_when_the_node_goes)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    for (unsigned i = 1; i <= 5u; ++i) {
        srvn_push_num(&v, (uint16_t)i, 1000u + i * 50u);
        srvn_screen_set_view(&v, 1000u + i * 50u);
    }
    const srv_view_t *seen = srvn_screen_view();
    CHECK(seen->w.win.num == 5u);
    CHECK_EQ(srvn_screen_trace_count(), 5);
    srv_view_t gone = v;
    gone.link = (uint8_t)SRV_LINK_CONNECTING;
    srvn_screen_set_view(&gone, 2000u);
    CHECK_EQ(srvn_screen_trace_count(), 0);
    /* Another node's stream (srv_win_expect()) and its first window: a
     * trace of one sample. */
    v.w.wins = 0u;
    v.w.since_ms = 2050u;
    srvn_push_num(&v, 900u, 2100u);
    srvn_screen_set_view(&v, 2100u);
    tap_part(SRVN_P_ROW, 0);
    CHECK_EQ(srvn_screen_trace_count(), 1);
    srvn_push_num(&v, 901u, 2150u);
    srvn_push_num(&v, 902u, 2200u);
    srvn_screen_set_view(&v, 2200u);
    CHECK_EQ(srvn_screen_trace_count(), 3);
    /* The same node again, its stream new between two views (its count
     * fell): the trace starts again. */
    v.w.wins = 0u;
    srvn_push_num(&v, 3u, 2300u);
    srvn_screen_set_view(&v, 2300u);
    CHECK_EQ(srvn_screen_trace_count(), 1);
    /* A stalled stream on a standing link: the trace starts again too. */
    v.win_fresh = false;
    srvn_screen_set_view(&v, 2700u);
    CHECK_EQ(srvn_screen_trace_count(), 0);
}

/** @brief Every part of the view shown now, for the layout's cases. */
static const struct { srvn_part_t p; int n; } k_parts[] = {
    { SRVN_P_TAB, SRVN_TABS }, { SRVN_P_RAIL, 1 }, { SRVN_P_ARM, 1 },
    { SRVN_P_SRC, 9 }, { SRVN_P_ALL_PASS, 1 }, { SRVN_P_ALL_BENCH, 1 },
    { SRVN_P_RESET_COUNTS, 1 }, { SRVN_P_MV_DOWN, 1 }, { SRVN_P_MV_UP, 1 },
    { SRVN_P_MV_SET, 1 }, { SRVN_P_PORT, 9 }, { SRVN_P_ALL_OFF, 1 },
    { SRVN_P_ACTIVE_ON, 1 }, { SRVN_P_CH_PREV, 1 }, { SRVN_P_CH_NEXT, 1 },
    { SRVN_P_CH_PEAKS, 1 }, { SRVN_P_CH_BACK, 1 }, { SRVN_P_CH_PORT, 1 },
    { SRVN_P_CH_SRC, 1 }, { SRVN_P_ROW, 9 }, { SRVN_P_LIST, SRVN_LIST_ROWS },
};

TEST_CASE(every_part_lies_in_the_body)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    for (size_t i = 0; i < sizeof(k_parts) / sizeof(k_parts[0]); ++i) {
        for (int k = 0; k < k_parts[i].n; ++k) {
            const gfx_rect_t r = srvn_part_rect(k_parts[i].p, k);
            CHECK(r.w > 0 && r.h > 0);
            CHECK(r.x >= 0 && r.x + r.w <= UI_PANEL_W);
            const bool foot = k_parts[i].p == SRVN_P_ARM
                              || k_parts[i].p == SRVN_P_CH_PORT;
            CHECK(foot || r.y + r.h <= UI_FOOTER_FLOOR);
        }
    }
    CHECK(srvn_part_rect(SRVN_P_ROW, 9).w == 0);
}

/* The parts lower than a finger, UI_TAP_MIN, and what they have: rows of 9
 * channels (docs/Screens.md, "Touch targets").  A new one fails. */
TEST_CASE(only_the_listed_parts_are_under_48px)
{
    static const struct { srvn_part_t p; int h; } k_low[] = {
        { SRVN_P_ROW, 35 }, { SRVN_P_SRC, 29 }, { SRVN_P_T_ROW, 30 },
        { SRVN_P_T_LIST, 26 }, { SRVN_P_B_ROW, 27 },
    };
    srv_view_t v;
    node(&v, false);
    open(&v);
    for (int t = 0; t < SRVN_TABS; ++t) {
        tap_part(SRVN_P_TAB, t);
        for (int p = SRVN_P_TAB; p < SRVN_P_COUNT; ++p) {
            for (int k = 0; k < 9; ++k) {
                const gfx_rect_t r = srvn_part_rect((srvn_part_t)p, k);
                int least = UI_TAP_MIN;
                for (size_t i = 0; i < sizeof(k_low) / sizeof(k_low[0]); ++i) {
                    least = k_low[i].p == (srvn_part_t)p ? k_low[i].h : least;
                }
                if (r.w > 0 && (r.h < least || r.w < UI_TAP_MIN)) {
                    T_FAIL("tab %d: part %d/%d is %d x %dpx", t, p, k, r.w, r.h);
                }
            }
        }
    }
}

TEST_CASE(no_two_parts_of_a_view_overlap)
{
    /* The parts of each view: the frame and one tab's or level's own. */
    static const srvn_part_t k_view[4][8] = {
        { SRVN_P_ROW, SRVN_P_NONE },
        { SRVN_P_SRC, SRVN_P_ALL_PASS, SRVN_P_ALL_BENCH, SRVN_P_RESET_COUNTS,
          SRVN_P_NONE },
        { SRVN_P_MV_DOWN, SRVN_P_MV_UP, SRVN_P_MV_SET, SRVN_P_PORT, SRVN_P_ALL_OFF,
          SRVN_P_ACTIVE_ON, SRVN_P_NONE },
        { SRVN_P_CH_PREV, SRVN_P_CH_NEXT, SRVN_P_CH_PEAKS, SRVN_P_CH_BACK,
          SRVN_P_CH_PORT, SRVN_P_CH_SRC, SRVN_P_NONE },
    };
    srv_view_t v;
    node(&v, false);
    open(&v);
    for (int t = 0; t < 4; ++t) {
        if (t < 3) {
            tap_part(SRVN_P_TAB, t);
        }
        gfx_rect_t rs[40];
        int n = 0;
        rs[n++] = srvn_part_rect(SRVN_P_RAIL, 0);
        rs[n++] = srvn_part_rect(SRVN_P_ARM, 0);
        for (int k = 0; k < SRVN_TABS; ++k) {
            rs[n++] = srvn_part_rect(SRVN_P_TAB, k);
        }
        for (int i = 0; k_view[t][i] != SRVN_P_NONE; ++i) {
            const srvn_part_t p = k_view[t][i];
            const int cnt = (p == SRVN_P_ROW || p == SRVN_P_PORT) ? 9 : 1;
            for (int k = 0; k < cnt; ++k) {
                rs[n++] = srvn_part_rect(p, k);
            }
        }
        for (int a = 0; a < n; ++a) {
            for (int b = a + 1; b < n; ++b) {
                gfx_rect_t o;
                if (gfx_rect_intersect(rs[a], rs[b], &o) && o.w > 0 && o.h > 0) {
                    T_FAIL("view %d: parts %d and %d overlap", t, a, b);
                }
            }
        }
    }
}

/** @brief A press on an OFF: what goes out, and that it goes on the press.
 *  @param p The part.  @param k Its index.  @return the request. */
static srvn_req_t press_off(srvn_part_t p, int k)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    drain();
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    const srvn_req_t r = next();
    touch(x, y, TOUCH_EVENT_UP, 1);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    return r;
}

/** @brief The view @p v without a frame, as srv_node_view() gives it.
 *  @param v The view.  @param link SRV_LINK_*. */
static void silent(srv_view_t *v, srv_link_t link)
{
    memset(v, 0, sizeof(*v));
    v->link = (uint8_t)link;
}

/* Linked and no frame for 500ms: what is on is not known, every OFF acts on
 * the press and goes out, whatever the last frame showed; an ON stays
 * refused.  The node's own display or its app switches a port on without a
 * frame that says so. */
TEST_CASE(an_off_goes_out_while_the_node_is_quiet)
{
    static const struct {
        bool     frame;    /* a frame came on this link */
        bool     on;       /* it showed the rail and S1 on */
        bool     iomcu;    /* it named its IOmcu */
        uint16_t fitted;   /* its ports with a switch */
        uint16_t offs;     /* the ports with an OFF */
    } k[] = {
        { true, true, true, 0x01FEu, 0x01FEu },
        { true, false, true, 0x01FFu, 0x01FFu },   /* all off, then ON there */
        { true, false, true, 0x00F0u, 0x00F0u },
        { true, false, false, 0u, 0x01FFu },
        { true, false, false, 0x00F0u, 0x01FFu },
        { true, false, true, 0u, 0x01FFu },        /* its POWER page not read */
        { false, false, false, 0u, 0x01FFu },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        srv_view_t v;
        node(&v, k[i].on);
        v.f.fitted = k[i].fitted;
        if (!k[i].iomcu) {
            v.f.flags &= (uint16_t)~RCNODE_SF_IOMCU;
        }
        if (!k[i].frame) {
            silent(&v, SRV_LINK_CONNECTING);
        }
        open(&v);
        silent(&v, SRV_LINK_QUIET);
        srvn_screen_set_view(&v, 1600u);
        drain();
        tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
        srvn_req_t r = press_off(SRVN_P_ALL_OFF, 0);
        CHECK(r.kind == SRVN_REQ_PORT && r.on == 0u && r.a == RCNODE_SPT_PORTS);
        r = press_off(SRVN_P_RAIL, 0);
        CHECK(r.kind == SRVN_REQ_RAIL && r.on == 0u);
        CHECK_EQ(press_off(SRVN_P_ARM, 0).kind, SRVN_REQ_SAFE);
        for (int p = 0; p < 9; ++p) {
            const bool off = (k[i].offs & (1u << p)) != 0u;
            CHECK_EQ(sn_is_off(SRVN_P_PORT, p), off);
            if (off) {
                r = press_off(SRVN_P_PORT, p);
                CHECK(r.kind == SRVN_REQ_PORT && r.on == 0u && r.a == 1u << p);
            }
        }
        ui_router_set_alert(NULL);
        hold(SRVN_P_ACTIVE_ON, 0, 2.5f, 1, true);
        CHECK_EQ(next().kind, SRVN_REQ_NONE);
        ui_router_set_alert(NULL);
        /* The link gone and back: its ports are not known any more. */
        silent(&v, SRV_LINK_CONNECTING);
        srvn_screen_set_view(&v, 1700u);
        CHECK(!sn_is_off(SRVN_P_RAIL, 0));
        silent(&v, SRV_LINK_QUIET);
        srvn_screen_set_view(&v, 1800u);
        CHECK(sn_is_off(SRVN_P_RAIL, 0));
        CHECK(sn_is_off(SRVN_P_PORT, 0));
        CHECK(sn_is_off(SRVN_P_PORT, 8));
    }
}

/* The frames stop under a hold that switches on: it ends, nothing goes. */
TEST_CASE(a_hold_ends_as_the_node_goes_quiet)
{
    static const srvn_part_t k_part[] = { SRVN_P_RAIL, SRVN_P_PORT, SRVN_P_ARM };
    for (size_t i = 0u; i < 3u; ++i) {
        srv_view_t v;
        node(&v, false);
        open(&v);
        tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
        hold(k_part[i], 0, 1.0f, 1, false);
        silent(&v, SRV_LINK_QUIET);
        srvn_screen_set_view(&v, 1600u);
        for (int t = 0; t < 120; ++t) {
            ui_router_tick(DT);
        }
        CHECK_EQ(next().kind, SRVN_REQ_NONE);
        int x = 0, y = 0;
        center(k_part[i], 0, &x, &y);
        touch(x, y, TOUCH_EVENT_UP, 1);
        CHECK_EQ(next().kind, SRVN_REQ_NONE);
    }
}

/* DISARM of a node that was ARMED goes out while it is quiet. */
TEST_CASE(disarm_goes_out_while_the_node_is_quiet)
{
    srv_view_t v;
    node(&v, false);
    v.f.arm = RCNODE_SRV_ARMED;
    open(&v);
    silent(&v, SRV_LINK_QUIET);
    srvn_screen_set_view(&v, 1600u);
    CHECK_EQ(press_off(SRVN_P_ARM, 0).kind, SRVN_REQ_SAFE);
}

/* Leaving while the node is quiet sends SAFE as with a fresh frame: for a
 * node whose last frame was ARMED or asked, or with an ARM under way; and
 * for one that sent no frame on this link.  A node last seen SAFE gets none:
 * a SAFE takes the panel's own bench to SAFE too. */
TEST_CASE(leaving_while_the_node_is_quiet_sends_safe_unless_it_was_seen_safe)
{
    static const struct {
        bool    frame;    /* a frame came on this link */
        uint8_t arm;      /* its RCNODE_SRV_* */
        bool    ask;      /* an ARM NODE held before the frames stopped */
        bool    safe;     /* SAFE goes out */
    } k[] = {
        { true, RCNODE_SRV_ARMED, false, true },
        { true, RCNODE_SRV_ARM_ASK, false, true },
        { true, RCNODE_SRV_SAFE, false, false },
        { false, RCNODE_SRV_SAFE, false, false },
        { true, RCNODE_SRV_SAFE, true, true },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (int quiet = 0; quiet < 2; ++quiet) {
            srv_view_t v;
            node(&v, false);
            v.f.arm = k[i].arm;
            if (!k[i].frame) {
                silent(&v, SRV_LINK_CONNECTING);
            }
            open(&v);
            if (k[i].ask) {
                hold(SRVN_P_ARM, 0, 2.2f, 1, true);
                CHECK_EQ(next().kind, SRVN_REQ_ARM);
            }
            if (quiet != 0) {
                silent(&v, SRV_LINK_QUIET);
                srvn_screen_set_view(&v, 1600u);
            }
            drain();
            ui_router_goto(SCREEN_SERVO);
            const bool unseen = !k[i].frame && quiet != 0;
            CHECK_EQ(next().kind, k[i].safe || unseen ? SRVN_REQ_SAFE
                                                      : SRVN_REQ_NONE);
        }
    }
    /* The link gone after ARMED: nothing can be sent, nothing is. */
    srv_view_t v;
    node(&v, false);
    v.f.arm = RCNODE_SRV_ARMED;
    open(&v);
    silent(&v, SRV_LINK_CONNECTING);
    srvn_screen_set_view(&v, 1600u);
    ui_router_goto(SCREEN_SERVO);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

/* With no link nothing goes out, and the press on ALL PORTS OFF says so. */
TEST_CASE(an_off_without_a_link_names_the_reason)
{
    static const struct {
        srv_link_t link;
        ui_text_id_t why;
    } k[] = {
        { SRV_LINK_OFF, TX_SVN_NO_NODE },
        { SRV_LINK_NONE, TX_SVN_NO_NODE },
        { SRV_LINK_SCANNING, TX_SNODE_LOCK_NO_LINK },
        { SRV_LINK_CONNECTING, TX_SNODE_LOCK_NO_LINK },
        { SRV_LINK_TAKEN, TX_SNODE_LOCK_NO_LINK },
        { SRV_LINK_WAITING, TX_SNODE_LOCK_NO_STATE },
        { SRV_LINK_WRONG, TX_SNODE_LOCK_NO_STATE },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        srv_view_t v;
        node(&v, true);
        open(&v);
        tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
        silent(&v, k[i].link);
        srvn_screen_set_view(&v, 1600u);
        drain();
        static const srvn_part_t k_part[] = { SRVN_P_ALL_OFF, SRVN_P_RAIL,
                                              SRVN_P_PORT };
        for (size_t p = 0u; p < 3u; ++p) {
            ui_router_set_alert(NULL);
            CHECK(!sn_is_off(k_part[p], 0));
            tap_part(k_part[p], 0);
            CHECK_EQ(next().kind, SRVN_REQ_NONE);
            CHECK(ui_router_alert() != NULL);
            CHECK(p != 0u || ui_router_alert() == NULL
                  || strcmp(ui_router_alert(), ui_tr(k[i].why)) == 0);
        }
    }
    ui_router_set_alert(NULL);
}

int main(void)
{
    RUN(an_off_goes_out_while_the_node_is_quiet);
    RUN(a_hold_ends_as_the_node_goes_quiet);
    RUN(disarm_goes_out_while_the_node_is_quiet);
    RUN(leaving_while_the_node_is_quiet_sends_safe_unless_it_was_seen_safe);
    RUN(an_off_without_a_link_names_the_reason);
    RUN(the_ninth_tile_opens_servo_node_and_home_returns);
    RUN(the_tiles_line_fits_with_every_state_of_the_link);
    RUN(the_tile_is_grey_without_a_node_and_says_why);
    RUN(tabs_switch_and_a_row_opens_its_channel);
    RUN(rail_on_is_a_2s_hold_and_an_early_release_sends_nothing);
    RUN(an_on_without_the_nodes_arm_takes_no_hold_and_says_why);
    RUN(offs_act_on_the_press_also_as_a_second_finger);
    RUN(disarm_acts_on_the_press_and_leave_sends_safe);
    RUN(arm_is_a_2s_hold);
    RUN(a_lower_set_point_goes_at_once_a_raise_while_on_after_its_hold);
    RUN(set_point_steps_stand_until_the_node_reads_them_back);
    RUN(a_step_back_to_the_read_back_supersedes_the_write_out);
    RUN(a_set_point_out_is_followed_across_leaving_and_reopening);
    RUN(a_raise_with_the_rail_off_goes_at_once);
    RUN(the_source_list_opens_while_safe_and_its_rows_are_taps);
    RUN(a_row_takes_the_source_tap_beside_its_tag);
    RUN(the_source_list_opens_beside_the_finger);
    RUN(the_tabs_take_a_press_on_48px);
    RUN(only_the_listed_parts_are_under_48px);
    RUN(a_source_while_armed_is_refused_with_its_reason);
    RUN(a_refusal_shows_as_a_notice_and_a_trip_as_an_alert);
    RUN(the_queue_keeps_an_off_when_full);
    RUN(offs_are_never_dropped_and_undo_the_ons_queued);
    RUN(all_ports_off_ends_every_port_on_queued_and_owed);
    RUN(an_off_by_another_finger_ends_every_running_on_hold);
    RUN(a_rail_trip_ends_the_running_hold_and_drops_the_queued_ons);
    RUN(a_stop_latched_during_a_hold_ends_it);
    RUN(an_off_pressed_on_the_node_ends_the_holds_of_the_panel);
    RUN(a_channels_source_off_keeps_the_rest_of_all_pass_through);
    RUN(leaving_after_an_arm_not_yet_answered_sends_safe);
    RUN(the_traces_place_samples_by_age_at_either_stream_rate);
    RUN(the_traces_start_again_when_the_node_goes);
    RUN(every_part_lies_in_the_body);
    RUN(no_two_parts_of_a_view_overlap);
    return test_summary("srvn_screen");
}
