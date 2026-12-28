/**
 * @file
 * @brief SERVO NODE > TEST's tab (srvn_test_tab.c, srvn_test_draw.c)
 *        through the router, against srvn_test_sim.h's model of the node:
 *        START after its 2s hold, STOP TEST on the press with 2 and 3
 *        contacts down, the refusals with their reason, the choices kept
 *        while a run goes, the HV hold, the lists, the commands' mailbox,
 *        the files and errors handed to the panel, and no RSRV log beside a
 *        run.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "srvn_test_tab_rig.h"
#include "../../shared/ui/servo_node/srvn_screen_test.h"

/* -------------------------------------------------------------- the tab */

TEST_CASE(the_tab_starts_after_its_hold_and_stop_test_acts_on_the_press)
{
    open_tab();
    CHECK(!srvn_screen_test_busy());
    uint16_t cmd[RCNODE_SRV_CH];
    CHECK(!srvn_screen_take_cmd(cmd));
    /* A short press is a hint: nothing starts. */
    tap_part(SRVN_P_T_RUN, 0);
    CHECK(!srvn_screen_test_busy());
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    {
        /* The run takes SERVO > TEST's Stall threshold as shipped, 1.50A:
         * under the node's 1 to 32767mA and the node's 1.638A range. */
        uint16_t chans, sag;
        uint8_t move, list;
        bool hv;
        int of;
        const snt_t *st = sn_test_state(&chans, &move, &sag, &hv, &list, &of);
        CHECK_EQ(st->cfg.stall_ma, 1500u);
    }
    srvn_req_t r;
    bool bench = false, by_hold = false;
    while (srvn_screen_take(&r)) {
        by_hold = by_hold || (r.kind == SRVN_REQ_SETMV && r.b != 0u);
        bench = bench || (r.kind == SRVN_REQ_SOURCE && r.on == RCNODE_SSRC_BENCH
                          && r.a == 0x01FFu);
    }
    CHECK(bench);
    CHECK(by_hold);         /* the first step's set point is START's hold's */
    /* STOP TEST as a third contact while two others are down. */
    int x = 0, y = 0;
    center(SRVN_P_T_CHANS, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1u);
    touch(x + 4, y + 4, TOUCH_EVENT_DOWN, 2u);
    center(SRVN_P_T_RUN, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 3u);
    CHECK(!srvn_screen_test_busy());
    touch(x, y, TOUCH_EVENT_UP, 3u);
    ui_router_tick(DT);
    CHECK(!srvn_screen_take_cmd(cmd));   /* no command after the end */
}

/* A Stall threshold a person has stored is the run's, not the shipped one. */
TEST_CASE(the_tab_runs_with_the_stored_stall_threshold)
{
    open_tab();
    settings_set(SET_SERVO_STALL_A, 0.8f);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    const snt_t *st = sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(st->cfg.stall_ma, 800u);
}

TEST_CASE(the_tab_refuses_start_with_its_reason_and_keeps_choices_while_running)
{
    open_tab();
    servo_node_drive_set_snap(NULL, g.now);   /* no slot read */
    ui_router_set_alert(NULL);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(!srvn_screen_test_busy());
    tap_part(SRVN_P_T_RUN, 0);
    CHECK(alert_has("NO CHANNEL CHOSEN"));
    slots();
    tab_view();
    /* The lists: CHANNELS toggles and stays, DEFAULT, MOVE, SAG LIMIT. */
    tap_part(SRVN_P_T_CHANS, 0);
    tap_part(SRVN_P_T_LIST, 0);    /* S1 off */
    tap_part(SRVN_P_T_LIST, 0);    /* and on */
    tap_part(SRVN_P_T_LIST, 1);    /* S2 off */
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(chans, 0x01FDu);
    CHECK_EQ(list, 1u);
    tap_part(SRVN_P_T_LIST, (int)RCNODE_SRV_CH);   /* DEFAULT */
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(chans, 0x01FFu);
    home();                        /* the home tag closes the list */
    tap_part(SRVN_P_T_MOVE, 0);
    tap_part(SRVN_P_T_LIST, SNT_MOVE_ALL);
    tap_part(SRVN_P_T_SAG, 0);
    tap_part(SRVN_P_T_LIST, 0);    /* OFF */
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(move, (uint8_t)SNT_MOVE_ALL);
    CHECK_EQ(sag, 0u);
    CHECK_EQ(list, 0u);
    CHECK_EQ(sn_test_sag(3), 500u);
    CHECK_EQ(sn_test_sag(99), 0u);
    /* HV SERVO: a hold to ON, a tap on the press to OFF. */
    tap_part(SRVN_P_T_HV, 0);
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK(!hv);
    hold_part(SRVN_P_T_HV, 0, 0u);
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK(hv);
    int x = 0, y = 0;
    center(SRVN_P_T_HV, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 0u);
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK(!hv);
    touch(x, y, TOUCH_EVENT_UP, 0u);
    ui_router_tick(DT);
    /* While a run goes the choices are refused with the reason. */
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_T_MOVE, 0);
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(list, 0u);
    CHECK(alert_has("STOP TEST FIRST"));
    /* Leaving SERVO NODE ends the run. */
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_tick(DT);
    CHECK(!srvn_screen_test_busy());
}

TEST_CASE(the_tab_drives_the_run_and_hands_its_commands_files_and_errors)
{
    open_tab();
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_SERVO_BROWNOUT, 0.0f);
    settings_set(SET_SERVO_SETTLE_MS, 100.0f);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    const char *text = NULL;
    CHECK_EQ(srvn_screen_test_peek(&text), SNT_OUT_OPEN);
    srvn_screen_test_pop();
    srvn_screen_test_files("USER/LOGS", "NTEST003.CSV", 1u);
    /* The screen's requests into the model, as the panel carries them. */
    const snt_io_t io = { io_ask, io_cmd, &g };
    uint32_t errors = srvn_screen_test_errors();
    bool cmd_seen = false;
    for (int i = 0; i < 900 && srvn_screen_test_errors() == errors; ++i) {
        srvn_req_t r;
        while (srvn_screen_take(&r)) {
            io.ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
        }
        uint16_t cmd[RCNODE_SRV_CH];
        if (srvn_screen_take_cmd(cmd)) {
            io.cmd(&g, cmd);
            cmd_seen = true;
        }
        if (g.v.pw.set_mv == 6000u) {
            g.rail_off_mv = 400;   /* the 6.00V step's rail never reaches it */
        }
        g.now += 50u;
        sim_state();
        sim_window();
        tab_view();
        ui_router_tick(DT);
        while (srvn_screen_test_peek(&text) == SNT_OUT_CSV) {
            srvn_screen_test_pop();
        }
    }
    CHECK(cmd_seen);
    CHECK_EQ(srvn_screen_test_errors(), errors + 1u);
    char alert[160];
    (void)srvn_screen_test_alert(alert, sizeof(alert));
    CHECK_STR_EQ(alert, "SERVO NODE TEST: RAIL LATE: CHECK THE SUPPLY, "
                        "PRESS STOP, HOLD IT 2s. SAFE, ALL OFF");
    CHECK_EQ(srvn_screen_test_peek(&text), SNT_OUT_TXT);   /* the report follows */
    /* GRAPH and REPORT show after the run; the file is the logger's name. */
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    const snt_t *t = sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_STR_EQ(t->file, "NTEST003.CSV");
    CHECK(srvn_part_rect(SRVN_P_T_GRAPH, 0).w > 0);
    srvn_screen_test_logger_busy(true);
    CHECK(sn_test_start_refused());
    srvn_screen_test_logger_busy(false);
}

TEST_CASE(a_test_run_writes_no_rsrv_log_beside_it)
{
    open_tab();
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_LOG_AUTO, 1.0f);
    /* A manual log on LOG: START refused until STOP LOG. */
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    tap_part(SRVN_P_LOG_RUN, 0);
    CHECK(srvn_screen_log()->on);
    tap_part(SRVN_P_TAB, SRVN_TAB_TEST);
    ui_router_set_alert(NULL);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(!srvn_screen_test_busy());
    CHECK(alert_has("STOP LOG FIRST"));
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    tap_part(SRVN_P_LOG_RUN, 0);   /* STOP LOG */
    CHECK(!srvn_screen_log()->on);
    tap_part(SRVN_P_TAB, SRVN_TAB_TEST);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    /* While it runs: START LOG refused, and no auto log at the node's ARMED. */
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_LOG_RUN, 0);
    CHECK(!srvn_screen_log()->on);
    CHECK(alert_has("NTEST FILES HOLD THE RUN"));
    const snt_io_t io = { io_ask, io_cmd, &g };
    for (int i = 0; i < 40; ++i) {
        srvn_req_t r;
        while (srvn_screen_take(&r)) {
            io.ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
        }
        g.now += 50u;
        sim_state();
        sim_window();
        tab_view();
        ui_router_tick(DT);
    }
    CHECK_EQ(g.v.f.arm, RCNODE_SRV_ARMED);
    CHECK(srvn_screen_test_busy());
    CHECK(!srvn_screen_log()->on);
}

TEST_CASE(a_run_without_files_takes_no_earlier_runs_file)
{
    open_tab();
    settings_set(SET_LOG_USER, 0.0f);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    uint16_t chans = 0u;
    uint8_t move = 0u, list = 0u;
    uint16_t sag = 0u;
    bool hv = false;
    int of = 0;
    const snt_t *r = sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK(!r->files);
    /* The logger still names the last logged run's file every frame. */
    srvn_screen_test_files("USER/LOGS", "NTEST007.CSV", 1u);
    CHECK_STR_EQ(r->file, "");
    /* A logged run takes its own once its OPEN went. */
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_tick(DT);
    open_tab();
    settings_set(SET_LOG_USER, 1.0f);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    r = sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK(r->files);
    srvn_screen_test_files("USER/LOGS", "NTEST007.CSV", 1u);
    CHECK_STR_EQ(r->file, "");          /* its OPEN has not gone */
    const char *text = NULL;
    CHECK_EQ(srvn_screen_test_peek(&text), SNT_OUT_OPEN);
    srvn_screen_test_pop();
    srvn_screen_test_files("USER/LOGS", "NTEST008.CSV", 1u);
    CHECK_STR_EQ(r->file, "NTEST008.CSV");
}

TEST_CASE(the_table_keeps_the_runs_channels_after_the_node_is_gone)
{
    open_tab();
    settings_set(SET_LOG_USER, 0.0f);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    const uint16_t chans = sn_test_rows();
    CHECK(chans != 0u);
    CHECK(srvn_part_rect(SRVN_P_T_ROW, 0).w > 0);
    /* The node gone: the run ends, its frame is empty. */
    g.v.link = (uint8_t)SRV_LINK_CONNECTING;
    g.v.fresh = false;
    memset(&g.v.f, 0, sizeof(g.v.f));
    tab_view();
    ui_router_tick(DT);
    uint16_t now_chans = 0u, sag = 0u;
    uint8_t move = 0u, list = 0u;
    bool hv = false;
    int of = 0;
    const snt_t *r = sn_test_state(&now_chans, &move, &sag, &hv, &list, &of);
    CHECK(!snt_running(r));
    CHECK_EQ(r->end, (uint8_t)SNT_END_LINK);
    CHECK_EQ(sn_test_rows(), chans);       /* the run's rows stay */
    /* A row is a key once the run has steps to show, a flat row before. */
    CHECK_EQ(sn_test_shown(SRVN_P_T_ROW), sn_test_steps());
    CHECK(srvn_part_rect(SRVN_P_T_ROW, 0).w > 0);
}

TEST_CASE(the_tab_hands_the_watchdog_a_run_past_prep)
{
    open_tab();
    settings_set(SET_LOG_USER, 0.0f);
    CHECK(!srvn_screen_test_watched());
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    CHECK(!srvn_screen_test_watched());          /* PREP */
    const snt_io_t io = { io_ask, io_cmd, &g };
    for (int i = 0; i < 100 && !srvn_screen_test_watched(); ++i) {
        srvn_req_t r;
        while (srvn_screen_take(&r)) {
            io.ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
        }
        g.now += 50u;
        sim_state();
        sim_window();
        tab_view();
        ui_router_tick(DT);
    }
    CHECK(srvn_screen_test_watched());
    /* STOP TEST: watched until the node reads SAFE. */
    tap_part(SRVN_P_T_RUN, 0);
    CHECK(srvn_screen_test_watched());
    for (int i = 0; i < 20 && srvn_screen_test_watched(); ++i) {
        srvn_req_t r;
        while (srvn_screen_take(&r)) {
            io.ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
        }
        g.now += 50u;
        sim_state();
        sim_window();
        tab_view();
        ui_router_tick(DT);
    }
    CHECK(!srvn_screen_test_watched());
}

/* The item of TEST's guide on the run's key, NULL for none. */
static const ui_help_item_t *guide_of_run(ui_help_page_t *p)
{
    const gfx_rect_t r = srvn_part_rect(SRVN_P_T_RUN, 0);
    if (!srvn_screen()->help_page(0, p)) {
        return NULL;
    }
    for (int i = 0; i < p->count; ++i) {
        if (memcmp(&p->item[i].rect, &r, sizeof(r)) == 0) {
            return &p->item[i];
        }
    }
    return NULL;
}

/* The guide names the run's key as it reads: ARM + START, and STOP TEST from
 * the hold on, before the node is asked to arm. */
TEST_CASE(the_guide_names_the_key_of_the_run_as_it_reads)
{
    ui_help_page_t p;
    open_tab();
    settings_set(SET_LOG_USER, 0.0f);
    const ui_help_item_t *it = guide_of_run(&p);
    CHECK(it != NULL);
    if (it == NULL) {
        return;
    }
    CHECK_STR_EQ(it->label, TR(SNT_START));
    CHECK_EQ(it->text, TX_HG_SN_T_START);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    it = guide_of_run(&p);
    CHECK(it != NULL);
    if (it == NULL) {
        return;
    }
    CHECK_STR_EQ(it->label, TR(SV_STOP_TEST));
    CHECK_EQ(it->text, TX_HG_SN_T_STOP);
    tap_part(SRVN_P_T_RUN, 0);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_tick(DT);
}

/* A run counts as on from its START, its first requests handed out and the
 * view as before: the guide may not cover ALL PORTS OFF then. */
TEST_CASE(a_run_is_not_known_to_be_off)
{
    open_tab();
    settings_set(SET_LOG_USER, 0.0f);
    CHECK(sn_known_off());
    hold_part(SRVN_P_T_RUN, 0, 0u);
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
    }
    CHECK(srvn_screen_test_busy());
    CHECK(!sn_known_off());
    tap_part(SRVN_P_T_RUN, 0);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_tick(DT);
}

/* @p touch: for a touch lost since START, else not taken. */
static void refused_at_arm(bool touch)
{
    open_tab();
    settings_set(SET_LOG_USER, 0.0f);
    const uint32_t starts = srvn_screen_test_starts();
    /* A refused START counts nothing. */
    srvn_screen_test_arm_refused(touch);             /* no run: nothing */
    CHECK(!srvn_screen_test_busy());
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    CHECK_EQ(srvn_screen_test_starts(), starts + 1u);
    uint16_t chans = 0u, sag = 0u;
    uint8_t move = 0u, list = 0u;
    bool hv = false;
    int of = 0;
    const snt_t *r = sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    /* In PREP a refusal changes nothing. */
    CHECK_EQ(r->st, (uint8_t)SNT_PREP);
    srvn_screen_test_arm_refused(touch);
    CHECK_EQ(r->st, (uint8_t)SNT_PREP);
    const snt_io_t io = { io_ask, io_cmd, &g };
    for (int i = 0; i < 100 && r->st != (uint8_t)SNT_ARM; ++i) {
        srvn_req_t q;
        while (srvn_screen_take(&q)) {
            io.ask(&g, (srvn_req_kind_t)q.kind, q.on, q.a, q.b);
        }
        g.now += 50u;
        sim_state();
        sim_window();
        tab_view();
        ui_router_tick(DT);
    }
    CHECK_EQ(r->st, (uint8_t)SNT_ARM);
    /* The panel refused the ARM: the run ends there, SAFE asked. */
    srvn_screen_test_arm_refused(touch);
    CHECK(!snt_running(r));
    CHECK_EQ(r->end, (uint8_t)(touch ? SNT_END_TOUCH : SNT_END_ARM));
    CHECK_EQ(r->errors, 0u);
    bool safe = false;
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
        safe = safe || q.kind == (uint8_t)SRVN_REQ_SAFE;
    }
    CHECK(safe);
    CHECK_STR_EQ(snt_end_text((snt_end_t)r->end),
                 touch ? "A TOUCH WAS LOST, NO ARM: START AGAIN"
                       : "THE NODE DID NOT TAKE THE ARM: START AGAIN");
}

TEST_CASE(an_arm_refused_for_a_touch_loss_ends_the_run_at_arm)
{
    refused_at_arm(true);
}

TEST_CASE(an_arm_the_node_does_not_get_ends_the_run_with_its_own_reason)
{
    refused_at_arm(false);
}

/* What a grant names is what the run sets: 7.40V and 8.40V only with HV
 * SERVO, whatever SETUP's steps say, and the brown-out's start.  A setting
 * changed after the hold changes none of them. */
TEST_CASE(the_set_points_named_are_the_ones_the_run_sets)
{
    static const setting_id_t k_step[] = { SET_SERVO_STEP_48, SET_SERVO_STEP_60,
                                           SET_SERVO_STEP_74, SET_SERVO_STEP_84 };
    static const uint16_t k_mv[] = { 4800u, 6000u, 7400u, 8400u };
    open_tab();
    for (unsigned m = 0u; m < 32u; ++m) {
        const bool hv = (m & 16u) != 0u;
        for (unsigned i = 0u; i < 4u; ++i) {
            settings_set(k_step[i], (m & (1u << i)) != 0u ? 1.0f : 0.0f);
        }
        settings_set(SET_SERVO_BROWNOUT, 0.0f);
        uint16_t mv[RCNODE_GRANT_MVS] = { 0u };
        const size_t n = srvn_screen_test_mvs(hv, mv, RCNODE_GRANT_MVS);
        size_t want = 0u;
        for (unsigned i = 0u; i < 4u; ++i) {
            if ((m & (1u << i)) != 0u && (i < 2u || hv)) {
                CHECK_EQ(mv[want], k_mv[i]);
                ++want;
            }
        }
        if (n != want) {
            T_FAIL("steps %x, HV %d: %u set points, want %u", m & 15u, hv,
                   (unsigned)n, (unsigned)want);
        }
        CHECK_EQ(srvn_screen_test_mvs(hv, mv, 1u), want != 0u ? 1u : 0u);
        settings_set(SET_SERVO_BROWNOUT, 1.0f);
        CHECK_EQ(srvn_screen_test_mvs(hv, mv, RCNODE_GRANT_MVS), want + 1u);
    }
    settings_set(SET_SERVO_BROWNOUT, 0.0f);
    settings_set(SET_SERVO_STEP_84, 0.0f);
    srvn_screen_test_keep();
    settings_set(SET_SERVO_STEP_84, 1.0f);
    uint16_t mv[RCNODE_GRANT_MVS] = { 0u };
    CHECK_EQ(srvn_screen_test_mvs(true, mv, RCNODE_GRANT_MVS), 3u);
    CHECK_EQ(mv[2], 7400u);
    char buf[64];
    (void)srvn_screen_test_port(1u, true, true, buf, sizeof(buf));  /* spent */
}

/** @brief A 50ms frame of the panel: the screen's requests into the node, the
 *         node's window, the view handed over. */
static void tab_frame(void)
{
    srvn_req_t r;
    uint16_t cmd[RCNODE_SRV_CH];
    while (srvn_screen_take(&r)) {
        io_ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
    }
    if (srvn_screen_take_cmd(cmd)) {
        io_cmd(&g, cmd);
    }
    g.now += 50u;
    sim_state();
    sim_window();
    servo_screen_service();
    tab_view();
    ui_router_tick(DT);
}

/** @brief The bench as the frame reads it.  @param up the link to the IOmcu
 *  @param faults the faults on the band */
static void bench_is(bool up, uint16_t faults)
{
    ui_bench_status_t st = *ui_router_status();
    st.link_up = up;
    st.faults = faults;
    servo_screen_set_link(up);
    ui_router_set_status(&st);
}

/** @brief TEST's own START held on a bench with @p up and @p faults. */
static void tab_started(bool up, uint16_t faults)
{
    open_tab();
    bench_is(up, faults);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
}

/** @brief The tab's run.  @return it */
static const snt_t *tab_run(void)
{
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    return sn_test_state(&chans, &move, &sag, &hv, &list, &of);
}

/** @brief Whether its rail and ports are not on yet.  @return true then */
static bool tab_starts(void)
{
    return srvn_screen_test_busy() && tab_run()->st <= (uint8_t)SNT_POWER;
}

/* The link lost or a fault for one frame, at every frame from the hold until
 * the rail and the ports are on: the run ends in that frame with its reason,
 * asks every OFF, and nothing comes on after it. */
TEST_CASE(a_loss_ends_the_tabs_start_until_its_outputs_are_on)
{
    static uint32_t links, rises;
    for (int c = 0; c < 4; ++c) {
        /* 2 and 3: over before the frame, in the counts alone. */
        tab_started(true, 0u);
        int at = 0;
        for (; at < 200 && tab_starts(); ++at) {
            if (branch()) {
                bench_is(c != 0, c == 1 ? 1u : 0u);
                links += c == 2 ? 1u : 0u;
                rises += c == 3 ? 1u : 0u;
                servo_screen_set_lost(links, rises);
                const int from = g.nreq;
                const bool prep = tab_run()->st == (uint8_t)SNT_PREP;
                tab_frame();
                bench_is(true, 0u);
                if (srvn_screen_test_busy()
                    || tab_run()->end != (c % 2 != 0 ? SNT_END_FAULT
                                                     : SNT_END_IOMCU)) {
                    T_FAIL("loss %d at frame %d: end %u", c, at,
                           tab_run()->end);
                }
                tab_frame();
                const int after = g.nreq;
                for (int i = 0; i < 100; ++i) {
                    tab_frame();
                }
                for (int i = after; i < g.nreq; ++i) {
                    const srvn_req_t *q = &g.req[i];
                    CHECK(q->kind != SRVN_REQ_ARM_RUN);
                    CHECK(q->on == 0u || (q->kind != SRVN_REQ_RAIL
                                          && q->kind != SRVN_REQ_PORT));
                }
                /* In PREP nothing was asked on. */
                CHECK(prep || count(SRVN_REQ_SAFE, from) > 0);
                CHECK(!g.rail_on && g.v.f.port_on == 0u);
                branch_end();
            }
            tab_frame();
        }
        CHECK(at > 3);
        CHECK(srvn_screen_test_busy());
        ui_router_goto(SCREEN_OVERVIEW);
        tab_frame();
    }
}

/* A panel without its IOmcu, or with a fault that stands, starts the test;
 * another fault, or the link back and lost again, ends it. */
TEST_CASE(what_stood_before_the_tabs_hold_ends_nothing)
{
    for (int c = 0; c < 4; ++c) {
        const bool up = c % 2 != 0;
        tab_started(up, up ? 1u : 0u);
        tab_frame();
        CHECK(srvn_screen_test_busy());
        if (c == 2) {
            bench_is(true, 0u);
            tab_frame();
            bench_is(false, 0u);
        } else if (c == 3) {
            bench_is(true, 3u);
        }
        for (int i = 0; i < 200 && tab_starts(); ++i) {
            tab_frame();
        }
        CHECK_EQ(srvn_screen_test_busy(), c < 2);
        if (c >= 2) {
            CHECK_EQ(tab_run()->end, c == 2 ? SNT_END_IOMCU : SNT_END_FAULT);
        }
        bench_is(true, 0u);
        ui_router_goto(SCREEN_OVERVIEW);
        tab_frame();
    }
}

/* RAIL OFF or a PORT OFF on the node, at every frame of a run: it ends as by
 * STOP TEST, asks every OFF, and nothing comes on after it. */
TEST_CASE(an_off_pressed_on_the_node_ends_the_tabs_run)
{
    tab_started(true, 0u);
    int at = 0;
    for (; at < 400 && srvn_screen_test_busy(); at += 3) {
        if (branch()) {
            ++g.v.node_offs;
            tab_frame();
            CHECK(!snt_running(tab_run()));
            CHECK_EQ(tab_run()->end, SNT_END_USER);
            tab_frame();
            const int after = g.nreq;
            for (int i = 0; i < 100; ++i) {
                tab_frame();
            }
            for (int i = after; i < g.nreq; ++i) {
                CHECK(g.req[i].on == 0u || (g.req[i].kind != SRVN_REQ_RAIL
                                            && g.req[i].kind != SRVN_REQ_PORT));
            }
            CHECK(!g.rail_on && g.v.f.port_on == 0u);
            branch_end();
        }
        for (int i = 0; i < 3; ++i) {
            tab_frame();
        }
    }
    CHECK(at > 100);
    ui_router_goto(SCREEN_OVERVIEW);
    tab_frame();
}

/** @brief HV SERVO as TEST has it now, and the list open. */
static bool hv_now(uint8_t *list)
{
    uint16_t chans, sag;
    uint8_t move;
    bool hv;
    int of;
    (void)sn_test_state(&chans, &move, &sag, &hv, list, &of);
    return hv;
}

/* HV SERVO ON and a list open: the part of its OFF left of the list's box
 * switches it off on the press, and the list stays.  Under the box a press is
 * the list's: in its title it closes the list and leaves HV SERVO ON. */
TEST_CASE(hv_servo_goes_off_on_the_press_beside_an_open_list)
{
    static const srvn_part_t k_open[] = { SRVN_P_T_CHANS, SRVN_P_T_MOVE,
                                          SRVN_P_T_SAG };
    uint8_t list = 0u;
    for (size_t i = 0; i < sizeof(k_open) / sizeof(k_open[0]); ++i) {
        open_tab();
        hold_part(SRVN_P_T_HV, 0, 0u);
        CHECK(hv_now(&list));
        tap_part(k_open[i], 0);
        CHECK(hv_now(&list));
        CHECK_EQ(list, (uint8_t)(i + 1u));
        const gfx_rect_t r = srvn_part_rect(SRVN_P_T_HV, 0);
        const int y = UI_BAND_H + r.y + r.h / 2;
        CHECK(srvn_screen()->safe_at(r.x + 10, r.y + r.h / 2));
        touch(r.x + 10, y, TOUCH_EVENT_DOWN, 0u);
        CHECK(!hv_now(&list));
        CHECK_EQ(list, (uint8_t)(i + 1u));
        touch(r.x + 10, y, TOUCH_EVENT_UP, 0u);
        ui_router_tick(DT);
        /* It reads OFF now: its hold ON waits for the list. */
        CHECK(!srvn_screen()->safe_at(r.x + 10, r.y + r.h / 2));

        tap(r.x + 10, y);
        CHECK(!hv_now(&list));
        CHECK_EQ(list, 0u);
        hold_part(SRVN_P_T_HV, 0, 0u);
        tap_part(k_open[i], 0);
        const gfx_rect_t row = srvn_part_rect(SRVN_P_T_LIST, 0);
        tap(row.x + 60, UI_BAND_H + row.y - 20);    /* the title */
        CHECK(hv_now(&list));
        CHECK_EQ(list, 0u);
        ui_router_goto(SCREEN_OVERVIEW);
        ui_router_tick(DT);
    }
}

/* A tab left with its list open: no box stands on the next one. */
TEST_CASE(the_box_of_a_list_is_on_test_only)
{
    open_tab();
    tap_part(SRVN_P_T_CHANS, 0);
    const gfx_rect_t row = srvn_part_rect(SRVN_P_T_LIST, 0);
    CHECK(sn_test_list_at(row.x, row.y));
    tap_part(SRVN_P_TAB, SRVN_TAB_BUS);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_BUS);
    CHECK(!sn_test_list_at(row.x, row.y));
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_tick(DT);
}

/* Every point of the list's box is the list's: no OFF under it acts. */
TEST_CASE(no_off_acts_through_the_box_of_an_open_list)
{
    open_tab();
    hold_part(SRVN_P_T_HV, 0, 0u);
    tap_part(SRVN_P_T_CHANS, 0);
    const gfx_rect_t r = srvn_part_rect(SRVN_P_T_HV, 0);
    int in = 0, beside = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            const bool under = sn_test_list_at(x, y);
            CHECK_EQ(srvn_screen()->safe_at(x, y), !under);
            in += under ? 1 : 0;
            beside += under ? 0 : 1;
        }
    }
    CHECK(in > 0);
    CHECK(beside >= 48 * UI_TAP_MIN);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_tick(DT);
}

/* SERVO > TEST's steps set from elsewhere show in the tab's line, in both
 * buffers. */
TEST_CASE(the_steps_line_follows_the_settings)
{
    const size_t n = (size_t)UI_PANEL_W * UI_PANEL_H * sizeof(gfx_color_t);
    gfx_color_t *px = calloc(3u, n);
    REQUIRE_ALLOC(px);
    gfx_color_t *b[3];
    gfx_canvas_t c[3];
    for (int i = 0; i < 3; ++i) {
        b[i] = px + (size_t)i * UI_PANEL_W * UI_PANEL_H;
        gfx_canvas_init(&c[i], b[i], UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    }
    const ui_screen_t *scr = srvn_screen();
    open_tab();
    for (int k = 0; k < 2; ++k) {
        for (int i = 0; i < 4; ++i) {
            scr->tick(0.02f);
            scr->render(&c[i & 1], i & 1);
        }
        const setting_id_t id = k == 0 ? SET_SERVO_STEP_48 : SET_SERVO_BROWNOUT;
        settings_set(id, settings_get_bool(id) ? 0.0f : 1.0f);
        for (int i = 0; i < 2; ++i) {
            scr->tick(0.02f);
            scr->render(&c[i], i);
        }
        srvn_screen_invalidate();
        scr->render(&c[2], 0);
        CHECK_EQ(memcmp(b[0], b[2], n), 0);
        CHECK_EQ(memcmp(b[1], b[2], n), 0);
    }
    free(px);
}

int main(void)
{
    RUN(the_guide_names_the_key_of_the_run_as_it_reads);
    RUN(a_run_is_not_known_to_be_off);
    RUN(an_off_pressed_on_the_node_ends_the_tabs_run);
    RUN(the_set_points_named_are_the_ones_the_run_sets);
    RUN(the_tab_starts_after_its_hold_and_stop_test_acts_on_the_press);
    RUN(the_tab_runs_with_the_stored_stall_threshold);
    RUN(the_tab_refuses_start_with_its_reason_and_keeps_choices_while_running);
    RUN(the_tab_drives_the_run_and_hands_its_commands_files_and_errors);
    RUN(a_test_run_writes_no_rsrv_log_beside_it);
    RUN(a_run_without_files_takes_no_earlier_runs_file);
    RUN(the_table_keeps_the_runs_channels_after_the_node_is_gone);
    RUN(the_tab_hands_the_watchdog_a_run_past_prep);
    RUN(an_arm_refused_for_a_touch_loss_ends_the_run_at_arm);
    RUN(an_arm_the_node_does_not_get_ends_the_run_with_its_own_reason);
    RUN(a_loss_ends_the_tabs_start_until_its_outputs_are_on);
    RUN(what_stood_before_the_tabs_hold_ends_nothing);
    RUN(hv_servo_goes_off_on_the_press_beside_an_open_list);
    RUN(the_box_of_a_list_is_on_test_only);
    RUN(no_off_acts_through_the_box_of_an_open_list);
    RUN(the_steps_line_follows_the_settings);
    return test_summary("srvn_test_tab");
}
