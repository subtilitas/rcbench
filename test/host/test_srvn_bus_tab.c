/**
 * @file
 * @brief SERVO NODE > BUS's tab (srvn_bus_tab.c, srvn_bus_draw.c) through
 *        the router, against srvn_test_sim.h's model of the node and the
 *        KST and HITEC models fed as the control task feeds them: READ ALL
 *        9 after its 2s hold, refused with its reason (no snapshot, a
 *        programmer not idle, the node not SAFE, a STOP, no rail state,
 *        board 3, the target locked); the question before it switches
 *        node ports off, its CANCEL and its hold; LEAVE on the press with
 *        2 and 3 contacts down; a STOP and the link's end with all off;
 *        SERVO NODE left; SERVO's target put back; the foot row's KST,
 *        HITEC, ESC WIRE and YGE; the rows drawn.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srvn_test_sim.h"

#include "hitec_panel.h"
#include "kst_panel.h"
#include "port_ref.h"
#include "prog_node.h"
#include "rio_prog.h"
#include "servo_node_target.h"
#include "run_span.h"
#include "srvn_bus.h"
#include "wireless_srv.h"
#include "link_pages_identity.h"
#include "link_pages_kst.h"
#include "link_pages_outputs.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"

/** @brief Board 4's GPIO of S1 to S9. */
static const uint8_t k_gpio[RCNODE_SRV_CH] = { 20, 16, 18, 24, 22, 26, 28, 30, 32 };

/** @brief The view to SERVO NODE and to WIRELESS, as the frame task. */
static void tab_view(void)
{
    sim_state();
    wireless_pane_set_srv(&g.v);
    srvn_screen_set_view(&g.v, g.now);
}

/** @brief The tunnel's snapshot: programming ports on S1 to S4's pins, a
 *         SERVO PWM slot on S5, a DShot one on S6. */
static void snap(void)
{
    static rio_snap_t s;
    memset(&s, 0, sizeof(s));
    s.complete = true;
    s.have_out = s.have_cfg = s.have_prog = s.have_id = true;
    s.at_ms = g.now;
    s.id[LINK_ID_PROTOCOL_MINOR] = 47u;
    s.prog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
    for (unsigned p = 0; p < LINK_PG_PORTS_MAX; ++p) {
        s.prog[LINK_PG_REG(p, LINK_PG_PIN)] = k_gpio[p];
    }
    uint16_t *o = &s.out[0];
    o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    o[LINK_OS_PIN] = k_gpio[4];
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0, 1u);
    o[LINK_OS_RATE_HZ] = 50u;
    s.cfg[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    s.cfg[LINK_CC_MIN_US] = 1000u;
    s.cfg[LINK_CC_MAX_US] = 2000u;
    o = &s.out[LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = LINK_DRIVER_DSHOT_BIDIR;
    o[LINK_OS_PIN] = k_gpio[5];
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(1, 1u);
    o[LINK_OS_RATE_HZ] = 600u;
    srvn_bus_set_snap(&s, g.now);
}

/** @brief The KST and HITEC models in PWM, the feed naming programming
 *         port @p target (1 + n; 0 none). */
static void models(uint8_t target)
{
    kst_prog_feed_t k;
    memset(&k, 0, sizeof(k));
    k.rd.phase = KST_LINK_READY;
    k.rd.known = true;
    k.rd.port = LINK_KST_PWM;
    k.target = target;
    hitec_prog_feed_t h;
    memset(&h, 0, sizeof(h));
    h.rd.phase = HITEC_LINK_READY;
    h.rd.known = true;
    h.target = target;
    for (unsigned p = 0; p < LINK_PG_PORTS_MAX; ++p) {
        k.port_pin[p] = k_gpio[p];
        h.port_pin[p] = k_gpio[p];
    }
    k.port_pin_known = 0x0Fu;
    h.port_pin_known = 0x0Fu;
    kst_panel_feed(&k);
    hitec_panel_feed(&h);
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

/** @brief A 2s hold on a part. */
static void hold_part(srvn_part_t p, int k)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1u);
    for (int i = 0; i < 130; ++i) {
        ui_router_tick(DT);
    }
    touch(x, y, TOUCH_EVENT_UP, 1u);
    ui_router_tick(DT);
}

/** @brief Whether the alert band holds @p t. */
static bool alert_has(const char *t)
{
    return ui_router_alert() != NULL && strstr(ui_router_alert(), t) != NULL;
}

/** @brief The ports the screen's queued OFFs name, or-ed; the rest dropped. */
static uint16_t offs(void)
{
    uint16_t m = 0u;
    srvn_req_t r;
    while (srvn_screen_take(&r)) {
        if (r.kind == SRVN_REQ_PORT && r.on == 0u) {
            m |= r.a;
            g.v.f.port_on &= (uint16_t)~r.a;
        }
    }
    return m;
}

/** @brief READ ALL 9 runs. */
static bool reading(void)
{
    return srvn_screen_tab() == SRVN_TAB_BUS && ui_router_current() == SCREEN_SERVO_NODE
           && sn_bus_run()->st != (uint8_t)SNB_ST_IDLE;
}

/** @brief Frames of the model, the view and the queue, @p ms long. */
static void frames(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 50u) {
        g.now += 50u;
        (void)offs();
        tab_view();
        ui_router_tick(DT);
    }
}

/** @brief BUS on top with the model's node, SERVO's target local. */
static void open_tab(void)
{
    settings_set_store(NULL);
    settings_init();
    fresh();
    to_overview();
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set(SET_SERVO_TARGET, 0.0f);
    sim_init();
    snap();
    models(0u);
    prog_node_set(0u, false);
    tab_view();
    ui_router_goto(SCREEN_SERVO_NODE);
    ui_router_tick(DT);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_TAB, SRVN_TAB_BUS);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_BUS);
    (void)offs();
}

/* READ ALL 9 counts as on from its start, its requests handed out and the
 * view as before: the guide may not cover ALL PORTS OFF then. */
TEST_CASE(a_read_of_all_nine_is_not_known_to_be_off)
{
    open_tab();
    CHECK(sn_known_off());
    hold_part(SRVN_P_B_READ, 0);
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
    }
    CHECK(srvn_screen_read_all_on());
    CHECK(!sn_known_off());
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_tick(DT);
}

TEST_CASE(read_all_starts_after_its_hold_and_leave_acts_on_the_press)
{
    open_tab();
    tap_part(SRVN_P_B_READ, 0);            /* a tap is a hint */
    CHECK(!reading());
    hold_part(SRVN_P_B_READ, 0);
    CHECK(reading());
    tab_view();
    CHECK_EQ(sn_bus_run()->st, SNB_ST_SETTLE);
    CHECK_EQ(servo_node_target(), 1u);
    /* The foot row's programmers are refused while it runs. */
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_PROG, 0);
    CHECK(alert_has("LEAVE IT FIRST"));
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_NODE);
    /* LEAVE as a third contact while two others are down. */
    int x = 0, y = 0;
    center(SRVN_P_B_ROW, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1u);
    touch(x + 4, y + 4, TOUCH_EVENT_DOWN, 2u);
    center(SRVN_P_B_READ, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 3u);
    CHECK(!reading());
    CHECK_EQ(sn_bus_run()->end, SNB_END_LEFT);
    CHECK_EQ(offs(), 0x0001u);
    touch(x, y, TOUCH_EVENT_UP, 3u);
    tab_view();
    CHECK(alert_has("LEFT AT S1"));
    /* SERVO's target is put back once no session holds it. */
    CHECK_EQ(servo_node_target(), 0u);
}

TEST_CASE(read_all_reads_through_the_programmers_and_skips_a_bec_and_a_throttle)
{
    open_tab();
    g.v.pw.bec = 0x0004u;                  /* S3: a BEC */
    tab_view();
    hold_part(SRVN_P_B_READ, 0);
    CHECK(reading());
    /* While it reads the button is LEAVE: neutral, no way to safety. */
    const gfx_rect_t leave = srvn_part_rect(SRVN_P_B_READ, 0);
    ui_router_render(&cv, 0);
    CHECK_EQ(fb[(size_t)(UI_BAND_H + leave.y + leave.h / 2) * W + (size_t)leave.x + 6u],
             UI_PANEL_HI);
    /* The feed never names a node port here: each port's turn ends NOT
     * READY at 2000ms and its OFF follows. */
    for (int i = 0; i < 400 && reading(); ++i) {
        frames(50u);
    }
    CHECK(!reading());
    const snb_t *r = sn_bus_run();
    CHECK_EQ(r->end, SNB_END_DONE);
    CHECK_EQ(r->res[0], SNB_RES_NOT_READY);
    CHECK_EQ(r->res[2], SNB_RES_SKIP_BEC);
    CHECK_EQ(r->res[4], SNB_RES_SKIP_NO_PORT);
    CHECK_EQ(r->res[5], SNB_RES_SKIP_THROTTLE);
    CHECK(alert_has("0 SERVOS READ, 6 PORTS SKIPPED"));
    ui_router_render(&cv, 0);
    ui_router_render(&cv, 1);
}

TEST_CASE(read_all_is_refused_with_its_reason)
{
    open_tab();
    /* The programmers not idle: no model fed. */
    kst_prog_init(kst_panel_model());
    ui_router_set_alert(NULL);
    hold_part(SRVN_P_B_READ, 0);
    CHECK(!reading());
    tap_part(SRVN_P_B_READ, 0);
    CHECK(alert_has("PROGRAMMER HOLDS A PORT. LEAVE IT FIRST"));
    models(0u);
    /* No current snapshot. */
    srvn_bus_set_snap(NULL, g.now);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_READ, 0);
    CHECK(alert_has("IOMCU IS STILL BEING READ"));
    snap();
    /* No rail state from the node. */
    g.v.pw_fresh = false;
    tab_view();
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_READ, 0);
    CHECK(alert_has("RAIL IS STILL BEING READ"));
    g.v.pw_fresh = true;
    /* The node not SAFE. */
    g.v.f.arm = RCNODE_SRV_ARMED;
    tab_view();
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_READ, 0);
    CHECK(alert_has("THE SERVO NODE IS ARMED. DISARM FIRST"));
    g.v.f.arm = RCNODE_SRV_SAFE;
    /* Board 3. */
    g.v.f.board = 3u;
    tab_view();
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_READ, 0);
    CHECK(alert_has("SERVO NODE(9x)"));
    g.v.f.board = OUTBIND_BOARD_RSN9;
    /* A STOP. */
    g.v.stopped = true;
    tab_view();
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_READ, 0);
    CHECK(alert_has("STOPPED. PRESS STOP, THEN HOLD IT 2s"));
    g.v.stopped = false;
    /* No node. */
    g.v.fresh = false;
    tab_view();
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_READ, 0);
    CHECK(!reading());
    g.v.fresh = true;
    tab_view();
    hold_part(SRVN_P_B_READ, 0);
    CHECK(reading());
}

TEST_CASE(the_question_comes_before_read_all_switches_ports_off)
{
    open_tab();
    g.v.f.port_on = 0x0006u;               /* S2 and S3 on */
    g.v.pw.set_mv = 6000u;
    settings_set(SET_SERVO_PROG_V, 5.0f);
    tab_view();
    /* With a port on READ ALL 9 is a tap that asks. */
    hold_part(SRVN_P_B_READ, 0);
    CHECK(!reading());
    CHECK(sn_bus_asking());
    char line[128];
    CHECK_STR_EQ(sn_bus_ask_line(line, sizeof(line)),
                 "READ ALL 9 AT 5.00V SWITCHES S2-S3 OFF");
    ui_router_render(&cv, 0);
    ui_router_render(&cv, 1);
    tap_part(SRVN_P_B_CANCEL, 0);
    CHECK(!sn_bus_asking());
    CHECK(!reading());
    CHECK_EQ(offs(), 0u);
    /* The home tag and a press off the card close it too. */
    tap_part(SRVN_P_B_READ, 0);
    CHECK(sn_bus_asking());
    const gfx_rect_t r = ui_home_tag_rect(ui_router_title(ui_router_current()));
    tap(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(!sn_bus_asking());
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_NODE);
    tap_part(SRVN_P_B_READ, 0);
    tap(20, UI_BAND_H + SN_BODY_Y + 2);
    CHECK(!sn_bus_asking());
    /* Its hold starts it: the ports on go off first. */
    tap_part(SRVN_P_B_READ, 0);
    hold_part(SRVN_P_B_GO, 0);
    CHECK(reading());
    CHECK(!sn_bus_asking());
    CHECK_EQ(offs(), 0x0006u);
    tab_view();
    CHECK_EQ(sn_bus_run()->st, SNB_ST_SETTLE);
}

TEST_CASE(a_stop_the_links_end_and_leaving_end_read_all)
{
    for (int c = 0; c < 4; ++c) {
        open_tab();
        hold_part(SRVN_P_B_READ, 0);
        tab_view();
        CHECK(reading());
        CHECK(run_span_on());
        ui_router_set_alert(NULL);
        if (c == 0) {
            g.v.stopped = true;
        } else if (c == 3) {
            ++g.v.stops;                   /* an error of the bench */
        } else if (c == 1) {
            g.v.fresh = false;
        } else {
            ui_router_goto(SCREEN_OVERVIEW);
        }
        tab_view();
        CHECK_EQ(sn_bus_run()->st, SNB_ST_IDLE);
        CHECK(!run_span_on());
        CHECK_EQ(sn_bus_run()->end, c == 0 || c == 3 ? SNB_END_STOP
                                    : c == 1 ? SNB_END_LINK : SNB_END_SCREEN);
        CHECK_EQ(offs(), c == 2 ? 0x0001u : 0x01FFu);
        if (c == 0 || c == 3) {
            CHECK(alert_has("CUT BY A STOP"));
        } else if (c == 1) {
            CHECK(alert_has("NODE LOST"));
        }
    }
}

TEST_CASE(the_foot_row_opens_a_programmer_on_the_selected_port)
{
    open_tab();
    tap_part(SRVN_P_B_ROW, 2);
    CHECK_EQ(sn_bus_sel(), 2);
    tap_part(SRVN_P_B_PROG, 0);
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_KST);
    CHECK_EQ(servo_node_target(), 3u);
    ui_router_goto(SCREEN_SERVO_NODE);
    ui_router_tick(DT);
    tap_part(SRVN_P_TAB, SRVN_TAB_BUS);
    tap_part(SRVN_P_B_PROG, 1);
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_HITEC);
    ui_router_goto(SCREEN_SERVO_NODE);
    ui_router_tick(DT);
    tap_part(SRVN_P_TAB, SRVN_TAB_BUS);
    /* ESC WIRE and YGE: the node does not offer the port here. */
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_PROG, 2);
    CHECK(alert_has("ESC WIRE CANNOT USE THIS PORT"));
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_PROG, 3);
    CHECK(alert_has("YGE CANNOT USE THIS PORT"));
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_NODE);
    /* A node not on board 4 is no target. */
    g.v.f.board = 3u;
    tab_view();
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_PROG, 0);
    CHECK(alert_has("SERVO NODE(9x)"));
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_NODE);
}

TEST_CASE(the_rows_draw_every_wire_and_state)
{
    open_tab();
    g.v.pw.bec = 0x0080u;                  /* S8: a BEC */
    g.v.w.win.have_v = 0x0080u;
    g.v.w.win.ch[7].mean_mv = 5120;
    tab_view();
    ui_router_render(&cv, 0);
    ui_router_render(&cv, 1);
    snb_in_t in;
    sn_bus_in(&in, &g.v);
    CHECK(in.snap_ok);
    CHECK_EQ(in.sess_k, 0u);
    snb_row_t r;
    snb_row(&in, 6u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_DSHOT_BIDIR);
    /* A stale snapshot is not read. */
    g.now += RIO_SNAP_STALE_MS;
    srvn_bus_set_snap(NULL, g.now);
    sn_bus_in(&in, &g.v);
    CHECK(!in.snap_ok);
    ui_router_render(&cv, 0);
}

TEST_CASE(read_all_connects_the_kst_model_and_a_stop_aborts_it)
{
    open_tab();
    hold_part(SRVN_P_B_READ, 0);
    CHECK(reading());
    models(1u);                            /* the feed names S1's pin */
    frames(100u);
    CHECK_EQ(sn_bus_run()->st, SNB_ST_CONNECT);
    CHECK_EQ(sn_bus_run()->fam, SNB_FAM_KST);
    CHECK(kst_prog_state(kst_panel_model()) != KST_PROG_PWM);
    ui_router_render(&cv, 0);
    g.v.stopped = true;
    tab_view();
    CHECK(!reading());
    CHECK_EQ(sn_bus_run()->end, SNB_END_STOP);
    CHECK_EQ(sn_bus_run()->res[0], SNB_RES_CUT);
    CHECK_EQ(offs(), 0x01FFu);
    /* Refused by the node half: the line is kept, the port goes off. */
    open_tab();
    hold_part(SRVN_P_B_READ, 0);
    models(1u);
    prog_node_set(RIO_PROG_NODE_ARMED, false);
    frames(100u);
    CHECK_EQ(sn_bus_run()->res[0], SNB_RES_REFUSED);
    CHECK(strstr(sn_bus_run()->why, "ARMED") != NULL);
    ui_router_render(&cv, 0);
    prog_node_set(0u, false);
}

TEST_CASE(the_seams_reach_both_programmers)
{
    open_tab();
    models(1u);
    const snb_io_t *io = &sn_bus_run()->io;
    CHECK(io->pick(io->ctx, 1u));
    CHECK(io->settled(io->ctx, SNB_FAM_KST, 1u));
    CHECK(io->settled(io->ctx, SNB_FAM_HITEC, 1u));
    CHECK(!io->settled(io->ctx, SNB_FAM_HITEC, 2u));
    char t[SNB_IDENT];
    io->ident(io->ctx, SNB_FAM_KST, t, sizeof(t));
    CHECK(strncmp(t, "KST", 3) == 0);
    io->ident(io->ctx, SNB_FAM_HITEC, t, sizeof(t));
    CHECK(strncmp(t, "HITEC", 5) == 0);
    CHECK(!io->leave(io->ctx, SNB_FAM_HITEC));   /* no session held */
    CHECK(!io->no_servo(io->ctx, SNB_FAM_HITEC));
    CHECK(!io->no_servo(io->ctx, SNB_FAM_KST));
    CHECK(io->connect(io->ctx, SNB_FAM_HITEC));
    CHECK_EQ(io->poll(io->ctx, SNB_FAM_HITEC), SNB_POLL_BUSY);
    io->abort(io->ctx, SNB_FAM_HITEC);
    io->end(io->ctx, SNB_FAM_HITEC);
    io->abort(io->ctx, SNB_FAM_KST);
    io->end(io->ctx, SNB_FAM_KST);
    (void)io->poll(io->ctx, SNB_FAM_KST);
    io->ports_off(io->ctx, 0x0010u);
    CHECK_EQ(offs(), 0x0010u);
    CHECK(io->why(io->ctx) == NULL);
}

TEST_CASE(every_cut_says_its_end_in_the_band)
{
    /* A second port on beside the one read. */
    open_tab();
    hold_part(SRVN_P_B_READ, 0);
    tab_view();
    g.v.f.port_on = 0x0100u;
    ui_router_set_alert(NULL);
    tab_view();
    CHECK_EQ(sn_bus_run()->end, SNB_END_SECOND);
    CHECK(alert_has("A SECOND PORT WENT ON"));
    /* A port held on past 1000ms after its OFF at the start. */
    open_tab();
    g.v.f.port_on = 0x0002u;
    tab_view();
    tap_part(SRVN_P_B_READ, 0);
    hold_part(SRVN_P_B_GO, 0);
    (void)srvn_screen_take(NULL);          /* the OFF lost on the way */
    while (srvn_screen_take(NULL)) {
    }
    ui_router_set_alert(NULL);
    for (int i = 0; i < 30; ++i) {
        g.now += 50u;
        tab_view();
    }
    CHECK_EQ(sn_bus_run()->end, SNB_END_OFF_LATE);
    CHECK(alert_has("DID NOT GO OFF IN 1000ms"));
    /* A step without end in 30s. */
    open_tab();
    hold_part(SRVN_P_B_READ, 0);
    models(1u);
    frames(100u);
    CHECK_EQ(sn_bus_run()->st, SNB_ST_CONNECT);
    ui_router_set_alert(NULL);
    g.now += SNB_STEP_MS;
    tab_view();
    CHECK_EQ(sn_bus_run()->end, SNB_END_STEP_LATE);
    CHECK(alert_has("DID NOT FINISH IN 30s"));
}

/* READ ALL asks each port whether a servo is there: a port without one is
 * no error of the panel, which would send the node a STOP and end the ports
 * after it.  A CONNECT on a programmer's page after it is no probe. */
TEST_CASE(read_all_connects_as_a_question)
{
    open_tab();
    models(1u);
    const snb_io_t *io = &sn_bus_run()->io;
    CHECK(io->pick(io->ctx, 1u));
    CHECK(io->connect(io->ctx, SNB_FAM_KST));
    CHECK(kst_panel_model()->probe);
    CHECK(!kst_panel_model()->probe_next);
    io->abort(io->ctx, SNB_FAM_KST);
    io->end(io->ctx, SNB_FAM_KST);
    CHECK(io->connect(io->ctx, SNB_FAM_HITEC));
    CHECK(hitec_panel_model()->probe);
    CHECK(!hitec_panel_model()->probe_next);
    io->abort(io->ctx, SNB_FAM_HITEC);
    io->end(io->ctx, SNB_FAM_HITEC);
}

TEST_CASE(each_connect_takes_the_settings_voltage_the_same_for_kst_and_hitec)
{
    open_tab();
    models(1u);
    const snb_io_t *io = &sn_bus_run()->io;
    CHECK(io->pick(io->ctx, 1u));
    /* The pages never opened; the setting changed since the start. */
    settings_set(SET_SERVO_PROG_V, 5.5f);
    settings_set(SET_SERVO_PROG_I, 1.2f);
    CHECK(io->connect(io->ctx, SNB_FAM_KST));
    CHECK_EQ(kst_prog_supply_mv(kst_panel_model()), 5500u);
    CHECK_EQ(kst_prog_supply_ma(kst_panel_model()), 1200u);
    io->abort(io->ctx, SNB_FAM_KST);
    io->end(io->ctx, SNB_FAM_KST);
    CHECK(io->connect(io->ctx, SNB_FAM_HITEC));
    CHECK_EQ(hitec_prog_mv(hitec_panel_model()), 5500u);
    CHECK_EQ(hitec_prog_ma(hitec_panel_model()), 1200u);
    io->abort(io->ctx, SNB_FAM_HITEC);
    io->end(io->ctx, SNB_FAM_HITEC);
    /* Above a standard servo's 6.00V both take 6.00V, and the question
     * names it. */
    models(1u);
    settings_set(SET_SERVO_PROG_V, 7.4f);
    CHECK_EQ(kst_panel_run_mv(), 6000u);
    CHECK(io->connect(io->ctx, SNB_FAM_KST));
    CHECK_EQ(kst_prog_supply_mv(kst_panel_model()), 6000u);
    io->abort(io->ctx, SNB_FAM_KST);
    io->end(io->ctx, SNB_FAM_KST);
    CHECK(io->connect(io->ctx, SNB_FAM_HITEC));
    CHECK_EQ(hitec_prog_mv(hitec_panel_model()), 6000u);
    io->abort(io->ctx, SNB_FAM_HITEC);
    io->end(io->ctx, SNB_FAM_HITEC);
    g.v.f.port_on = 0x0002u;
    tab_view();
    char line[128];
    CHECK_STR_EQ(sn_bus_ask_line(line, sizeof(line)),
                 "READ ALL 9 AT 6.00V SWITCHES S2 OFF");
}

/** @brief A SERVO PWM slot on each of S1 to S9 for TEST (as test_srvn_test_tab.c). */
static void test_slots(void)
{
    static rio_snap_t s;
    memset(&s, 0, sizeof(s));
    s.complete = true;
    s.have_out = true;
    s.have_cfg = true;
    s.at_ms = g.now - 100u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint16_t *o = &s.out[k * LINK_OS_STRIDE];
        o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        o[LINK_OS_PIN] = k_gpio[k];
        o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
        o[LINK_OS_RATE_HZ] = 50u;
        uint16_t *cc = &s.cfg[k * LINK_CC_STRIDE];
        cc[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
        cc[LINK_CC_MIN_US] = 1000u;
        cc[LINK_CC_MAX_US] = 2000u;
    }
    servo_node_drive_set_snap(&s, g.now);
}

TEST_CASE(test_start_is_refused_while_read_all_runs_and_taken_after_it)
{
    open_tab();
    settings_set(SET_LOG_USER, 0.0f);
    test_slots();
    hold_part(SRVN_P_B_READ, 0);
    tab_view();
    CHECK(reading());
    /* TEST's START during the scan: refused with its reason. */
    tap_part(SRVN_P_TAB, SRVN_TAB_TEST);
    CHECK_EQ(sn_why(SRVN_P_T_RUN, 0), SRVN_WHY_NO_STATE);
    ui_router_set_alert(NULL);
    hold_part(SRVN_P_T_RUN, 0);
    CHECK(!srvn_screen_test_busy());
    tap_part(SRVN_P_T_RUN, 0);
    CHECK(alert_has("READ ALL 9 RUNS ON BUS"));
    /* Another tab leaves the scan running. */
    CHECK_EQ(sn_bus_run()->st, SNB_ST_SETTLE);
    /* The scan ends: START is TEST's own again and starts. */
    tap_part(SRVN_P_TAB, SRVN_TAB_BUS);
    tap_part(SRVN_P_B_READ, 0);            /* LEAVE on the press */
    CHECK_EQ(sn_bus_run()->st, SNB_ST_IDLE);
    tap_part(SRVN_P_TAB, SRVN_TAB_TEST);
    (void)offs();
    tab_view();
    CHECK_EQ(sn_why(SRVN_P_T_RUN, 0), sn_test_why(SRVN_P_T_RUN, 0));
    hold_part(SRVN_P_T_RUN, 0);
    CHECK(srvn_screen_test_busy());
    /* And BUS refuses READ ALL 9 while TEST runs. */
    tap_part(SRVN_P_TAB, SRVN_TAB_BUS);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_B_READ, 0);
    CHECK(alert_has("A TEST RUN IS UNDER WAY"));
}

TEST_CASE(an_off_of_the_rail_or_a_port_on_any_tab_ends_read_all)
{
    static const srvn_part_t k_parts[] = { SRVN_P_ALL_OFF, SRVN_P_PORT, SRVN_P_RAIL };
    for (size_t i = 0; i < sizeof(k_parts) / sizeof(k_parts[0]); ++i) {
        open_tab();
        g.v.f.flags |= RCNODE_SF_RAIL;
        g.v.pw.state = LINK_PW_STATE_RUN;
        tab_view();
        hold_part(SRVN_P_B_READ, 0);
        tab_view();
        g.v.f.port_on = 0x0001u;           /* S1, the port read */
        tab_view();
        CHECK(reading());
        tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
        tap_part(k_parts[i], 0);
        CHECK(!reading());
        CHECK_EQ(sn_bus_run()->end, SNB_END_LEFT);
    }
}

int main(void)
{
    RUN(a_read_of_all_nine_is_not_known_to_be_off);
    RUN(read_all_starts_after_its_hold_and_leave_acts_on_the_press);
    RUN(read_all_reads_through_the_programmers_and_skips_a_bec_and_a_throttle);
    RUN(read_all_is_refused_with_its_reason);
    RUN(the_question_comes_before_read_all_switches_ports_off);
    RUN(a_stop_the_links_end_and_leaving_end_read_all);
    RUN(the_foot_row_opens_a_programmer_on_the_selected_port);
    RUN(the_rows_draw_every_wire_and_state);
    RUN(read_all_connects_the_kst_model_and_a_stop_aborts_it);
    RUN(the_seams_reach_both_programmers);
    RUN(every_cut_says_its_end_in_the_band);
    RUN(read_all_connects_as_a_question);
    RUN(each_connect_takes_the_settings_voltage_the_same_for_kst_and_hitec);
    RUN(test_start_is_refused_while_read_all_runs_and_taken_after_it);
    RUN(an_off_of_the_rail_or_a_port_on_any_tab_ends_read_all);
    return test_summary("srvn_bus_tab");
}
