/**
 * @file test_servo_run_node_test.c
 * @brief servo_run.h with TEST on a servo node port, which is SERVO NODE >
 *        TEST's run, called without a screen of either (srvn_test_sim.h,
 *        servo_run_rig.h).
 *
 * The failures this is about: an ARM of the node without the caller's
 * hold; an OFF not asked at the end; the tab's own choices, HV SERVO above
 * all, changed by a caller's run.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srvn_test_sim.h"
#include "servo_run_rig.h"
#include "link_pages_outputs.h"

#include "servo_screen.h"
#include "wireless_srv.h"

/** @brief The person's values before the configuration. */
static run_probe_t person;

/** @brief A snapshot with a SERVO PWM slot on each of S1 to S9. */
static void slots(void)
{
    static rio_snap_t snap;
    static const uint8_t k_gpio[RCNODE_SRV_CH] = { 20, 16, 18, 24, 22, 26,
                                                   28, 30, 32 };
    memset(&snap, 0, sizeof(snap));
    snap.complete = true;
    snap.have_out = true;
    snap.have_cfg = true;
    snap.at_ms = g.now - 100u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint16_t *o = &snap.out[k * LINK_OS_STRIDE];
        o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        o[LINK_OS_PIN] = k_gpio[k];
        o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
        o[LINK_OS_RATE_HZ] = 50u;
        uint16_t *cc = &snap.cfg[k * LINK_CC_STRIDE];
        cc[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
        cc[LINK_CC_MIN_US] = 1000u;
        cc[LINK_CC_MAX_US] = 2000u;
    }
    servo_node_drive_set_snap(&snap, g.now);
}

/** @brief The panel for @p ms: the node's packets, the screens' requests,
 *         the caller's frame. */
static void frames(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 50u) {
        g.now += 50u;
        sim_state();
        if (g.v.fresh) {
            sim_window();
        }
        slots();
        wireless_pane_set_srv(&g.v);
        srvn_screen_set_view(&g.v, g.now);
        srvn_req_t r;
        while (srvn_screen_take(&r)) {
            io_ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
        }
        uint16_t cmd[RCNODE_SRV_CH];
        if (srvn_screen_take_cmd(cmd)) {
            io_cmd(&g, cmd);
        }
        const char *text = NULL;
        while (srvn_screen_test_peek(&text) != SERVO_TEST_OUT_NONE) {
            srvn_screen_test_pop();
        }
        servo_cmd_t c;
        while (servo_screen_take(&c)) {
        }
        servo_screen_clock(g.now);
        servo_screen_service();
        hl_tick(0.05f);
    }
}

/** @brief The node linked and SAFE, the caller in front. */
static void caller_up(void)
{
    settings_set_store(NULL);
    settings_init();
    fresh();
    to_overview();
    servo_fn_screen(SERVO_FN_HUB)->reset();
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_SERVO_BROWNOUT, 1.0f);
    sim_init();
    srvn_screen()->reset();
    hl_fresh();
    run_probe_mark();
    frames(500u);
    run_probe(&person);
}

/** @brief A TEST at @p mv on S4. */
static servo_run_cfg_t cfg_at(uint16_t mv)
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = SERVO_RUN_TEST;
    c.node = true;
    c.port = 4u;
    c.supply_mv = mv;
    c.hv = mv > 6000u;
    return c;
}

/** @brief The tab's own choices. */
static void tab_of(uint16_t *chans, bool *hv)
{
    uint8_t move, list;
    uint16_t sag;
    int of;
    (void)sn_test_state(chans, &move, &sag, hv, &list, &of);
}

/** @brief The configuration in force and startable, then held for 2.1s. */
static void start_at(uint16_t mv, bool hv)
{
    const servo_run_cfg_t c = cfg_at(mv);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    frames(200u);
    CHECK_EQ(hl_refusals(true), 0);
    hl_press(hv);
    frames(2100u);
    hl_lift();
}

/** @brief The node with every output off, the person's values back. */
static void given_back(void)
{
    servo_run_release();
    frames(3000u);
    CHECK(!servo_run_own());
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
    CHECK_EQ(g.v.f.arm, RCNODE_SRV_SAFE);
    CHECK_EQ(g.v.f.port_on, 0u);
    CHECK_EQ(g.v.f.rail_mv, 0u);
}

/* TEST on S4 to its end and its files; no screen is opened for it, and the
 * tab's channels and HV SERVO are the person's after a step past 6.0V. */
TEST_CASE(a_caller_without_a_screen_runs_test_on_a_node_port)
{
    caller_up();
    uint16_t chans0 = 0u, chans = 0u;
    bool hv0 = false, hv = false;
    tab_of(&chans0, &hv0);
    CHECK(!hv0);
    const ui_screen_id_t at = ui_router_current();
    start_at(7400u, true);
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    CHECK_EQ(ui_router_current(), at);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_RUNNING);
    servo_run_status_t st;
    servo_run_status(&st);
    CHECK(st.phase[0] != '\0');
    CHECK_EQ(st.steps, 1u);
    for (int i = 0; i < 6000 && hl_state() == SERVO_RUN_ST_RUNNING; ++i) {
        frames(100u);
    }
    frames(2000u);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
    srvn_screen_test_files("Logs/User", "NTEST012.CSV", 1u);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_PASS);
    CHECK_EQ(r.files, SERVO_RUN_F_WRITTEN);
    CHECK_STR_EQ(r.dir, "Logs/User");
    CHECK_STR_EQ(r.csv, "NTEST012.CSV");
    CHECK_STR_EQ(r.txt, "NTEST012.TXT");
    given_back();
    tab_of(&chans, &hv);
    CHECK_EQ(chans, chans0);
    CHECK(!hv);
}

/* The hold rules hold here too: none, a short one, one that is not on the
 * HV warning, a second one; the node is asked for nothing. */
TEST_CASE(the_node_is_asked_for_nothing_without_the_hold)
{
    caller_up();
    const servo_run_cfg_t c = cfg_at(8400u);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    frames(500u);
    CHECK_EQ(servo_run_start(&hl_hold), SERVO_RUN_NO_HOLD);
    hl_press(false);
    frames(1500u);
    CHECK_EQ(servo_run_start(&hl_hold), SERVO_RUN_NO_HOLD);
    hl_lift();
    hl_press(false);
    frames(2100u);
    CHECK_EQ(hl_got, SERVO_RUN_NO_HV);
    hl_lift();
    frames(500u);
    CHECK_EQ(count(SRVN_REQ_ARM_RUN, 0), 0);
    CHECK_EQ(count(SRVN_REQ_RAIL, 0), 0);
    hl_press(true);
    frames(2100u);
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    hl_lift();
    hl_press(true);
    frames(2100u);
    CHECK_EQ(hl_got, SERVO_RUN_BUSY);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_BUSY);
    given_back();
    CHECK_EQ(count(SRVN_REQ_ARM_RUN, 0), 1);
}

/** @brief What ends it. */
typedef enum { F_STOP, F_SAFE, F_LINK, F_TAP, F_CANCEL, F_RELEASE,
               F_ASLEEP, F_COUNT } fault_t;

/* Every state of the run, each ended in each way: the rail, the port and
 * the ARM taken back, no ARM after it. */
TEST_CASE(test_on_a_node_port_ends_safe_from_every_state)
{
    for (int st = (int)SNT_IDLE + 1; st < (int)SNT_END; ++st) {
        for (int f = 0; f < (int)F_COUNT; ++f) {
            caller_up();
            start_at(6000u, false);
            CHECK_EQ(hl_got, SERVO_RUN_GO);
            for (int i = 0; i < 3000
                            && (int)srvn_screen_test_run()->st < st
                            && hl_state() == SERVO_RUN_ST_RUNNING; ++i) {
                frames(50u);
            }
            if (hl_state() != SERVO_RUN_ST_RUNNING) {
                given_back();       /* a state this run does not enter */
                continue;
            }
            const int arms = count(SRVN_REQ_ARM_RUN, 0);
            /* SAFE already: the node has not taken the ARM. */
            const bool is_safe = (int)srvn_screen_test_run()->st
                                 <= (int)SNT_ARM;
            switch ((fault_t)f) {
            case F_STOP: servo_screen_cancel_arm(); break;
            case F_SAFE:
                g.arm_asked = false;
                g.v.f.arm = RCNODE_SRV_SAFE;
                break;
            case F_LINK:
                g.v.link = (uint8_t)SRV_LINK_CONNECTING;
                g.v.fresh = false;
                g.v.win_fresh = false;
                break;
            case F_TAP: CHECK(servo_run_stop()); break;
            case F_CANCEL: servo_run_cancel(); break;
            case F_RELEASE: servo_run_release(); break;
            default: hl_asleep = true; break;
            }
            frames(4000u);
            hl_asleep = false;
            if (!(f == F_SAFE && is_safe)) {
                /* Silence is noticed SERVO_RUN_IDLE_FRAMES later. */
                const int late = f == F_ASLEEP ? 1 : 0;
                if (snt_running(srvn_screen_test_run())
                    || count(SRVN_REQ_ARM_RUN, 0) > arms + late) {
                    T_FAIL("fault %d in state %d: running %d, %d ARMs", f, st,
                           snt_running(srvn_screen_test_run()),
                           count(SRVN_REQ_ARM_RUN, 0) - arms);
                }
                servo_run_result_t r;
                if (f != F_RELEASE && f != F_ASLEEP) {
                    CHECK(servo_run_result(&r));
                    CHECK_EQ(r.verdict, f == F_TAP ? SERVO_RUN_V_STOPPED
                                                   : SERVO_RUN_V_ABORTED);
                    CHECK(f == F_TAP ? r.code == SERVO_RUN_C_STOP
                                     : r.code >= SERVO_RUN_C_FAULTS);
                    CHECK(r.why[0] != '\0');
                }
            }
            g.v.link = (uint8_t)SRV_LINK_UP;
            g.v.fresh = true;
            frames(500u);
            given_back();
        }
    }
}

/* The panel's link to its IOmcu or a fault on the band for 100ms, from the
 * hold to the rail's ON: the node's ARM, rail and port are taken back, none is
 * asked after it, and the end names it. */
TEST_CASE(the_panels_iomcu_lost_in_the_start_ends_it)
{
    for (int st = (int)SNT_PREP; st <= (int)SNT_POWER; ++st) {
        for (int f = 0; f < 2; ++f) {
            caller_up();
            start_at(6000u, false);
            CHECK_EQ(hl_got, SERVO_RUN_GO);
            for (int i = 0; i < 3000
                            && (int)srvn_screen_test_run()->st < st; ++i) {
                frames(50u);
            }
            CHECK_EQ(srvn_screen_test_run()->st, st);
            ui_bench_status_t b = *ui_router_status();
            const int from = g.nreq;
            b.faults = f != 0 ? 1u : 0u;
            ui_router_set_status(&b);
            servo_screen_set_link(f != 0);
            frames(100u);
            b.faults = 0u;
            ui_router_set_status(&b);
            servo_screen_set_link(true);
            frames(4000u);
            CHECK(!snt_running(srvn_screen_test_run()));
            for (int i = from; i < g.nreq; ++i) {
                const uint8_t kind = g.req[i].kind;
                CHECK(kind != SRVN_REQ_ARM_RUN);
                CHECK((kind != SRVN_REQ_RAIL && kind != SRVN_REQ_PORT)
                      || g.req[i].on == 0u);
            }
            servo_run_result_t r;
            CHECK(servo_run_result(&r));
            CHECK_EQ(r.verdict, SERVO_RUN_V_ABORTED);
            CHECK_EQ(r.code, f != 0 ? SERVO_RUN_C_FAULT : SERVO_RUN_C_LINK);
            CHECK_STR_EQ(r.why, f != 0 ? "FAULT OF THE PANEL'S IOMCU: TAP FAULT IN THE BAND"
                                       : "LINK TO THE PANEL'S IOMCU LOST: CHECK THE CAN CABLE");
            given_back();
        }
    }
}

/* The servo's id, MOVE and SAG LIMIT are the caller's; the tab's stay the
 * person's, and its own START files under no servo. */
TEST_CASE(a_callers_test_names_its_servo_its_move_and_its_sag)
{
    caller_up();
    servo_run_cfg_t c = cfg_at(6000u);
    snprintf(c.servo_id, sizeof(c.servo_id), "KST_X10-0000A");
    c.node_test = (servo_run_node_test_t){ true, (uint8_t)SNT_MOVE_ONE,
                                           750u };
    servo_run_cfg_t bad = c;
    bad.node_test.sag_mv = 400u;
    CHECK_EQ(servo_run_configure(&bad), SERVO_RUN_CFG_NODE_TEST);
    bad = c;
    bad.node_test.move = (uint8_t)SNT_MOVES;
    CHECK_EQ(servo_run_configure(&bad), SERVO_RUN_CFG_NODE_TEST);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    frames(200u);
    hl_press(false);
    frames(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    const snt_t *t = srvn_screen_test_run();
    CHECK_EQ(t->cfg.move, SNT_MOVE_ONE);
    CHECK_EQ(t->cfg.sag_mv, 750u);
    CHECK_STR_EQ(srvn_screen_test_servo(), "KST_X10-0000A");
    for (int i = 0; i < 6000 && hl_state() == SERVO_RUN_ST_RUNNING; ++i) {
        frames(50u);
    }
    /* The logger names a servo's run by its kind, lower case. */
    srvn_screen_test_files("Servos/KST_X10-0000A", "automatic test_003.csv",
                           1u);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_STR_EQ(r.csv, "automatic test_003.csv");
    CHECK_STR_EQ(r.txt, "automatic test_003.txt");
    CHECK_STR_EQ(r.dir, "Servos/KST_X10-0000A");
    CHECK(r.values.draw);
    CHECK(r.values.peak_ma >= r.values.hold_ma);
    given_back();
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(move, SNT_MOVE_BOTH);
    CHECK_EQ(sag, 500u);
}

int main(void)
{
    RUN(a_caller_without_a_screen_runs_test_on_a_node_port);
    RUN(the_node_is_asked_for_nothing_without_the_hold);
    RUN(test_on_a_node_port_ends_safe_from_every_state);
    RUN(the_panels_iomcu_lost_in_the_start_ends_it);
    RUN(a_callers_test_names_its_servo_its_move_and_its_sag);
    return test_summary("servo_run_node_test");
}
