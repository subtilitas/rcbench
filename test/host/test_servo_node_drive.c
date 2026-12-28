/**
 * @file
 * @brief What LIVE, SWEEP and RUDDER need of a servo node port before ARM
 *        drives it (servo_node_drive.h), its readings, and the READY rows
 *        and ARM of a node target (servo_node_ready.c): every check at its
 *        place in the order, the readings' 300ms, the sweep's rate floor,
 *        SYNC across boards, the SOURCE BENCH tap and the TARGET lock.
 *
 * The failures this is about: ARM taken on a port with no servo PWM bound,
 * a throttle, a channel on PASS-THROUGH or a rail that is off; ARM on a node
 * target switching the local supply on; a reading 300ms old shown as a
 * number; a SOURCE tap that asks while ARMED; the target moved while ARMED.
 *
 * Cases:
 * - the_checks_refuse_in_their_order_and_name_the_port
 * - a_run_needs_a_programming_port_and_live_a_slot
 * - what_holds_the_pin_is_found_past_other_slots
 * - each_reason_of_the_port_has_its_tag
 * - a_port_without_a_switch_needs_the_rail_alone
 * - the_readings_are_dashes_at_300ms_not_at_299
 * - the_sweep_floor_and_sync_across_boards
 * - the_source_tap_asks_bench_once_and_only_while_it_is_the_reason
 * - live_rows_name_the_node_rail_and_port_and_arm_posts_without_steps
 * - an_armed_node_run_locks_the_target_and_refuses_the_source_tap
 * - a_node_port_with_a_surface_sweeps_without_local_surfaces
 * - the_feed_names_the_node_port_not_the_local_meter
 * - the_plot_starts_again_when_the_target_meter_changes
 * - the_node_plot_samples_on_node_packets_alone
 * - a_local_link_loss_ends_a_node_sweep_with_a_disarm
 * - the_node_plot_time_base_is_the_stream_period
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_screen_rig.h"

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "port_ref.h"
#include "prog_choice.h"
#include "rcnode.h"
#include "servo_node_drive.h"
#include "servo_node_target.h"
#include "srv_win.h"
#include "srvn_screen.h"
#include "wireless_srv.h"

#include "servo_ready_int.h"
#include "../../shared/ui/node_link/servo_node_drive_test.h"
#include "../../shared/ui/node_link/servo_node_target_test.h"
#include "../../shared/ui/node_link/srv_win_test.h"

/** @brief The node's view and the tunnel's snapshot the cases edit. */
static srv_view_t v;
static rio_snap_t snap;

/** @brief The view as the frame task hands it over: to SETUP > WIRELESS
 *         and to SERVO NODE, each a copy. */
static void push(void)
{
    v.win_fresh = v.win_age_ms < SRV_WIN_STALE_MS;   /* as srv_node_view() */
    wireless_pane_set_srv(&v);
    srvn_screen_set_view(&v, 0u);
}

/** @brief The clock the snapshot is judged at. */
#define NOW 50000u

/** @brief S3's GPIO on board 4. */
#define S3_GPIO 18u

/** @brief A node ready to drive S3: streaming at 20ms old, the rail and
 *         S3 on, SOURCE BENCH with PASS, slot 2 PWM on GPIO 18 with
 *         channel 5 a surface of 1000 to 2000us. */
static void ready_node(void)
{
    settings_set(SET_SNODE_EN, 1.0f);
    memset(&v, 0, sizeof(v));
    v.fresh = true;
    push();
    v.f.board = OUTBIND_BOARD_RSN9;
    push();
    v.f.arm = RCNODE_SRV_SAFE;
    push();
    v.f.flags = RCNODE_SF_RAIL | RCNODE_SF_IOMCU;
    push();
    v.f.fitted = 0x01FFu;
    push();
    v.f.port_on = 0x0004u;
    push();
    v.f.rail_mv = 6020u;
    push();
    v.win_st = SRV_WINS_ON;
    push();
    v.win_age_ms = 20u;
    push();
    v.w.have_win = true;
    push();
    v.w.win.flags = RCNODE_SWF_PASS | RCNODE_SWF_IOMCU;
    push();
    v.w.win.src = (uint32_t)RCNODE_SSRC_BENCH << 4;   /* S3 */
    push();
    v.w.win.have_i = 0x0004u;
    push();
    v.w.win.have_v = 0x0004u;
    push();
    v.w.win.ch[2].mean_ma = 1234;
    push();
    v.w.win.ch[2].mean_mv = 5980u;
    push();
    v.w.win.ch[2].out_us = 1500u;
    push();
    push();
    memset(&snap, 0, sizeof(snap));
    snap.complete = true;
    snap.have_out = true;
    snap.have_cfg = true;
    snap.at_ms = NOW - 100u;
    uint16_t *o = &snap.out[2u * LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    o[LINK_OS_PIN] = S3_GPIO;
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(5u, 1u);
    o[LINK_OS_RATE_HZ] = 50u;
    uint16_t *c = &snap.cfg[5u * LINK_CC_STRIDE];
    c[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    c[LINK_CC_MIN_US] = 1000u;
    c[LINK_CC_MAX_US] = 2000u;
    servo_node_drive_set_snap(&snap, NOW);
    (void)servo_node_drive_take_source();
}

/** @brief A fresh SERVO screen on @p fn with NODE S3 the target. */
static void screen_on(servo_fn_t fn)
{
    fresh();
    ui_router_init();
    ready_node();
    settings_set(SET_SERVO_TARGET, 7.0f);
    go(fn);
}

/** @brief Row @p i of the drive card. */
static rdy_row_t drow(int i)
{
    rdy_row_t r;
    memset(&r, 0, sizeof(r));
    CHECK(drive_ready_row(i, &r));
    return r;
}

/** @brief LIVE's rows. */
enum { LV_PORT = 0, LV_ZERO, LV_SUPPLY, LV_ARM };

/** @brief Whether @p hay holds @p needle. */
static bool has(const char *hay, const char *needle)
{
    return hay != NULL && strstr(hay, needle) != NULL;
}

/** @brief The node's next channel packet, @p n counted. */
static void node_packet(uint32_t n)
{
    v.w.wins = n;
    push();
    servo_screen_node_frame();
}

TEST_CASE(the_checks_refuse_in_their_order_and_name_the_port)
{
    char b[128];
    screen_on(SERVO_FN_LIVE);
    CHECK_EQ(servo_node_drive_check(3u), SND_OK);
    CHECK(servo_node_drive_refusal(3u, b, sizeof(b)) == NULL);
    snd_chan_t ch;
    CHECK_EQ(servo_node_drive_chan(3u, &ch), SND_OK);
    CHECK_EQ(ch.slot, 2u);
    CHECK_EQ(ch.ch, 5u);
    CHECK_EQ(ch.min_us, 1000u);
    CHECK_EQ(ch.max_us, 2000u);
    CHECK(servo_node_target_arm_refusal() == NULL);
    /* Each check fails alone, from the last to the first: each one wins
     * over every one after it. */
    v.f.port_on = 0u;
    push();
    CHECK_EQ(servo_node_drive_check(3u), SND_PORT_OFF);
    CHECK(has(servo_node_drive_refusal(3u, b, sizeof(b)), "NODE S3: PORT OFF"));
    v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
    push();
    CHECK_EQ(servo_node_drive_check(3u), SND_RAIL_OFF);
    CHECK(has(servo_node_drive_refusal(3u, b, sizeof(b)), "NODE RAIL OFF"));
    v.w.win.src = (uint32_t)RCNODE_SSRC_PASS << 4;
    push();
    CHECK_EQ(servo_node_drive_check(3u), SND_SOURCE);
    CHECK(has(servo_node_drive_refusal(3u, b, sizeof(b)), "NOT BENCH"));
    /* Without PASS every bound channel takes BENCH commands. */
    v.w.win.flags &= (uint8_t)~RCNODE_SWF_PASS;
    push();
    CHECK_EQ(servo_node_drive_check(3u), SND_RAIL_OFF);
    v.w.win.flags |= RCNODE_SWF_PASS;
    push();
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_check(3u), SND_THROTTLE);
    CHECK(has(servo_node_drive_refusal(3u, b, sizeof(b)), "THROTTLE"));
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_DSHOT;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_check(3u), SND_NO_SLOT);
    CHECK(has(servo_node_drive_refusal(3u, b, sizeof(b)), "NO SERVO PWM"));
    /* The snapshot (taken 100ms before NOW) 2499ms old, 2500ms old, or
     * never read. */
    servo_node_drive_set_snap(&snap, NOW + RIO_SNAP_STALE_MS - 101u);
    CHECK_EQ(servo_node_drive_check(3u), SND_NO_SLOT);
    servo_node_drive_set_snap(&snap, NOW + RIO_SNAP_STALE_MS - 100u);
    CHECK_EQ(servo_node_drive_check(3u), SND_NOT_READ);
    servo_node_drive_set_snap(NULL, NOW);
    CHECK_EQ(servo_node_drive_check(3u), SND_NOT_READ);
    CHECK(has(servo_node_drive_refusal(3u, b, sizeof(b)), "STILL BEING READ"));
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    CHECK_EQ(servo_node_drive_check(3u), SND_NO_STREAM);
    CHECK(has(servo_node_drive_refusal(3u, b, sizeof(b)),
              "NODE S3: THE NODE SENDS NO CHANNELS"));
    /* The ARM refusal of LIVE is the port's. */
    CHECK(has(servo_node_target_arm_refusal(), "SENDS NO CHANNELS"));
    /* Ports out of range; no buffer. */
    CHECK_EQ(servo_node_drive_check(0u), SND_NO_SLOT);
    CHECK_EQ(servo_node_drive_check(10u), SND_NO_SLOT);
    CHECK_STR_EQ(servo_node_drive_refusal(3u, NULL, 0u), "");
    CHECK_EQ(servo_node_drive_chan(10u, NULL), SND_NOT_READ);
    /* German names the port MODUL S3. */
    ui_text_set_language(UI_LANG_DE);
    CHECK(has(servo_node_drive_refusal(3u, b, sizeof(b)), "MODUL S3"));
    ui_text_set_language(UI_LANG_EN);
}

/* A run's own check asks a programming port in place of the slot, and
 * names what holds the pin instead; LIVE's names the programming port. */
TEST_CASE(a_run_needs_a_programming_port_and_live_a_slot)
{
    char b[128];
    screen_on(SERVO_FN_LIVE);
    snap.have_prog = true;
    snap.prog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
    for (uint8_t p = 0u; p < LINK_PG_PORTS_MAX; ++p) {
        snap.prog[LINK_PG_REG(p, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
    }
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_SLOT);
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_THROTTLE);
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_NONE;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_NO_PROG);
    CHECK_EQ(servo_node_drive_check(3u), SND_NO_SLOT);
    CHECK(!servo_node_drive_surfaces(true));
    uint16_t *fn = &snap.prog[LINK_PG_FUNC(3u)];
    snap.prog[LINK_PG_REG(3u, LINK_PG_PIN)] =
        port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, 3u);
    snap.prog[LINK_PG_REG(3u, LINK_PG_MIN_US)] = 900u;
    snap.prog[LINK_PG_REG(3u, LINK_PG_MAX_US)] = 2100u;
    *fn = (uint16_t)LINK_PG_FN_NONE;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_PROG_NONE);
    *fn = (uint16_t)LINK_PG_FN_DSHOT300;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_THROTTLE);
    *fn = (uint16_t)LINK_PG_FN_SERVO_PWM;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_OK);
    CHECK(servo_node_drive_run_refusal(3u, b, sizeof(b)) == NULL);
    CHECK(servo_node_drive_surfaces(false));
    snd_chan_t ch;
    CHECK_EQ(servo_node_drive_run_chan(3u, &ch), SND_OK);
    CHECK_EQ(ch.pport, 4u);
    CHECK_EQ(ch.min_us, 900u);
    CHECK_EQ(ch.max_us, 2100u);
    CHECK_EQ(ch.rate_hz, 50u);
    CHECK_EQ(servo_node_drive_check(3u), SND_PROG);
    CHECK_STR_EQ(servo_node_target_arm_refusal(),
                 "NODE S3: PROG PORT HOLDS ITS PIN, BIND SERVO PWM ON OUTPUTS");
    /* A pin the IOmcu refused the port is not its. */
    snap.prog[LINK_PG_FLAGS] = LINK_PG_F_REFUSED(3u);
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_NO_PROG);
    snap.prog[LINK_PG_FLAGS] = 0u;
    /* The checks round the port are LIVE's. */
    v.f.port_on = 0u;
    push();
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_PORT_OFF);
    v.w.win.src = (uint32_t)RCNODE_SSRC_PASS << 4;
    push();
    CHECK_EQ(servo_node_drive_run_check(3u), SND_SOURCE);
    CHECK(servo_node_drive_not_bench(3u));
    CHECK(!servo_node_drive_not_bench(0u));
    CHECK(!servo_node_drive_not_bench(10u));
    /* The tap on PORT asks BENCH for the run, though LIVE's own reason is
     * the port on the pin. */
    CHECK_EQ(servo_node_drive_check(3u), SND_PROG);
    CHECK(servo_node_drive_source(3u));
    CHECK_EQ(servo_node_drive_take_source(), 0x0004u);
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    CHECK(!servo_node_drive_not_bench(3u));     /* no stream says so */
    CHECK_EQ(servo_node_drive_run_check(3u), SND_NO_STREAM);
    v.win_age_ms = 20u;
    push();
    snap.have_prog = false;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_NOT_READ);
    CHECK_EQ(servo_node_drive_run_check(0u), SND_NO_PROG);
    CHECK_EQ(servo_node_drive_run_check(10u), SND_NO_PROG);
    /* Asked past the check: no output, no channel. */
    snap.have_prog = true;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_chan(0u, &ch), SND_NO_PROG);
    CHECK_EQ(servo_node_drive_run_chan(10u, &ch), SND_NO_PROG);
    CHECK_EQ(ch.pport, 0u);
    CHECK_EQ(servo_node_drive_chan(0u, &ch), SND_NO_SLOT);
}

/* The slot that holds the pin is found past others, and one whose channel
 * is out of the bank's 16 still holds it.  A run's hold answers for its
 * port on either question. */
TEST_CASE(what_holds_the_pin_is_found_past_other_slots)
{
    screen_on(SERVO_FN_LIVE);
    snap.have_prog = true;
    snap.prog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
    for (uint8_t p = 0u; p < LINK_PG_PORTS_MAX; ++p) {
        snap.prog[LINK_PG_REG(p, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
    }
    snap.out[LINK_OS_DRIVER] = LINK_DRIVER_PWM;     /* slot 0 on S4 */
    snap.out[LINK_OS_PIN] = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, 4u);
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_SLOT);
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_RANGE] =
        LINK_OS_RANGE_OF(LINK_OUT_CHANNELS_ALL, 1u);
    servo_node_drive_set_snap(&snap, NOW);
    CHECK_EQ(servo_node_drive_run_check(3u), SND_SLOT);
    const snd_chan_t held = { .role = LINK_CC_ROLE_SURFACE, .min_us = 936u,
                              .max_us = 2064u, .rate_hz = 50u, .pport = 2u };
    servo_node_drive_hold(3u, &held);
    snd_chan_t ch;
    CHECK_EQ(servo_node_drive_chan(3u, &ch), SND_OK);
    CHECK_EQ(ch.max_us, 2064u);
    CHECK_EQ(servo_node_drive_run_chan(3u, NULL), SND_OK);
    CHECK_EQ(servo_node_drive_run_chan(4u, NULL), SND_THROTTLE);   /* channel 0 */
    servo_node_drive_hold(0u, NULL);
}

/* Every refusal of the port has its tag for the READY row; the rail's and
 * the port switch's have none. */
TEST_CASE(each_reason_of_the_port_has_its_tag)
{
    static const struct { snd_why_t why; const char *en, *de; } k[] = {
        { SND_NO_SLOT, "NO SERVO PWM", "KEIN SERVO PWM" },
        { SND_PROG, "HELD BY PROG PORT", "PROG-PORT BELEGT IHN" },
        { SND_NO_PROG, "NO PROG PORT", "KEIN PROG-PORT" },
        { SND_SLOT, "HELD BY AN OUTPUT", "AUSGANG BELEGT IHN" },
        { SND_PROG_NONE, "FUNCTION NONE", "FUNKTION KEINE" },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        ui_text_set_language(UI_LANG_EN);
        CHECK_STR_EQ(servo_node_drive_tag(k[i].why), k[i].en);
        ui_text_set_language(UI_LANG_DE);
        CHECK_STR_EQ(servo_node_drive_tag(k[i].why), k[i].de);
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK(servo_node_drive_tag(SND_OK) == NULL);
    CHECK(servo_node_drive_tag(SND_RAIL_OFF) == NULL);
    CHECK(servo_node_drive_tag(SND_PORT_OFF) == NULL);
}

TEST_CASE(a_port_without_a_switch_needs_the_rail_alone)
{
    screen_on(SERVO_FN_SWEEP);
    v.f.fitted = 0u;
    push();
    v.f.port_on = 0u;
    push();
    CHECK_EQ(servo_node_drive_check(3u), SND_OK);
    CHECK(servo_node_target_arm_refusal() == NULL);
    v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
    push();
    CHECK_EQ(servo_node_drive_check(3u), SND_RAIL_OFF);
    /* No slot on S9's GPIO. */
    v.f.flags |= RCNODE_SF_RAIL;
    push();
    CHECK_EQ(servo_node_drive_check(9u), SND_NO_SLOT);
}

TEST_CASE(the_readings_are_dashes_at_300ms_not_at_299)
{
    /* The view's win_fresh is srv_win_fresh(): 299ms fresh, 300ms not. */
    srv_win_t m;
    srv_win_init(&m);
    m.have_win = true;
    m.win_ms = 1000u;
    CHECK(srv_win_fresh(&m, 1000u + SRV_WIN_STALE_MS - 1u));
    CHECK(!srv_win_fresh(&m, 1000u + SRV_WIN_STALE_MS));
    screen_on(SERVO_FN_LIVE);
    snd_reading_t r;
    v.win_age_ms = SRV_WIN_STALE_MS - 1u;
    push();
    CHECK(servo_node_drive_reading(3u, &r));
    CHECK(r.i_ok && r.v_ok);
    CHECK_EQ(r.ma, 1234);
    CHECK_EQ(r.mv, 5980u);
    CHECK_EQ(r.out_us, 1500u);
    /* The CURRENT row, the rail line and the plot read the node's: a
     * channel packet pushes the plot's point. */
    node_packet(1u);
    CHECK(fabsf(servo_screen_power_sample(1, 0) - 1.234f) < 0.001f);
    CHECK(fabsf(servo_screen_power_sample(0, 0) - 5.98f) < 0.001f);
    CHECK(has(drow(LV_PORT).value, "NODE S3 1500us"));
    servo_screen_node_frame();
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    CHECK(!servo_node_drive_reading(3u, &r));
    CHECK(!r.fresh && !r.i_ok && !r.v_ok);
    CHECK_EQ(r.out_us, 0u);
    const int points = servo_screen_power_points();
    node_packet(2u);                    /* stale: no point */
    CHECK_EQ(servo_screen_power_points(), points);
    /* A window without current samples on S3: no current, the voltage. */
    v.win_age_ms = 0u;
    push();
    v.w.win.have_i = 0u;
    push();
    CHECK(servo_node_drive_reading(3u, &r));
    CHECK(!r.i_ok && r.v_ok);
    CHECK_EQ(r.ma, 0);
    node_packet(3u);
    CHECK(isnan(servo_screen_power_sample(1, 0)));
    v.w.win.ch[2].mean_ma = -1234;
    push();
    v.w.win.have_i = 0x0004u;
    push();
    node_packet(4u);
    CHECK(fabsf(servo_screen_power_sample(1, 0) + 1.234f) < 0.001f);
    /* No OUT pulse: the row reads the dashes. */
    v.w.win.ch[2].out_us = 0u;
    push();
    CHECK(has(drow(LV_PORT).value, "NODE S3 --us"));
    CHECK(!servo_node_drive_reading(0u, &r));
    CHECK(!servo_node_drive_reading(3u, NULL));
    /* A local target: the rail is the local meter's. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    servo_screen_node_frame();
    CHECK_EQ(servo_node_target(), 0u);
}

TEST_CASE(the_sweep_floor_and_sync_across_boards)
{
    CHECK(servo_node_drive_sweep_refusal(1001u) != NULL);
    CHECK(has(servo_node_drive_sweep_refusal(1001u), "1.00Hz AT MOST"));
    CHECK(servo_node_drive_sweep_refusal(1000u) == NULL);
    port_ref_t a;
    port_ref_t b;
    CHECK(port_ref_node(3u, &a));
    CHECK(port_ref_node(5u, &b));
    CHECK(servo_node_drive_sync_refusal(&a, &b) == NULL);
    CHECK(port_ref_from_target(1, &b));
    CHECK(has(servo_node_drive_sync_refusal(&a, &b),
              "BOTH SERVOS MUST BE ON ONE BOARD: CHOOSE ANOTHER PORT FOR ONE"));
    CHECK(servo_node_drive_sync_refusal(&a, NULL) != NULL);
    CHECK(port_ref_from_target(2, &a));
    CHECK(servo_node_drive_sync_refusal(&a, &b) == NULL);
}

TEST_CASE(the_source_tap_asks_bench_once_and_only_while_it_is_the_reason)
{
    screen_on(SERVO_FN_LIVE);
    CHECK(!servo_node_drive_source(3u));          /* BENCH already */
    v.w.win.src = (uint32_t)RCNODE_SSRC_PASS << 4;
    push();
    rdy_row_t r = drow(LV_PORT);
    CHECK_EQ(r.st, RDY_BAD);
    CHECK_STR_EQ(r.value, "TAP: SET BENCH");
    CHECK(has(r.why, "NODE S3: SOURCE IS NOT BENCH"));
    drive_ready_tap(LV_PORT);
    CHECK_EQ(servo_node_drive_take_source(), 0x0004u);
    CHECK_EQ(servo_node_drive_take_source(), 0u);
    CHECK(!servo_node_drive_source(0u));
    CHECK(!servo_node_drive_source(10u));
    /* Another reason: the tap opens the port list, asks nothing. */
    v.w.win.src = (uint32_t)RCNODE_SSRC_BENCH << 4;
    push();
    v.f.port_on = 0u;
    push();
    drive_ready_tap(LV_PORT);
    CHECK_EQ(servo_node_drive_take_source(), 0u);
}

TEST_CASE(live_rows_name_the_node_rail_and_port_and_arm_posts_without_steps)
{
    screen_on(SERVO_FN_LIVE);
    rdy_row_t r = drow(LV_SUPPLY);
    CHECK_STR_EQ(r.label, "NODE RAIL");
    CHECK_STR_EQ(r.value, "ON 6.02V");
    CHECK_EQ(r.st, RDY_LIVE);
    CHECK_EQ(drow(LV_PORT).st, RDY_OK);
    /* ARM switches nothing on a node target: no steps, the hold posts
     * ARM, and the row reads CONFIRM ON NODE while it waits. */
    CHECK(!drive_switches());
    servo_cmd_t junk;
    while (servo_screen_take(&junk)) { }
    arm_press();
    hold_for(UI_HOLD_S + 0.3f);
    arm_release();
    hold_for(0.2f);
    servo_cmd_t cmd;
    bool armed = false;
    while (servo_screen_take(&cmd)) {
        armed = armed || cmd.kind == SERVO_CMD_ARM;
    }
    CHECK(armed);
    CHECK(servo_screen_arm_asked());
    CHECK_STR_EQ(drow(LV_ARM).value, "CONFIRM ON NODE");
    /* The rail off, then S3 off: each refuses ARM in its row. */
    servo_screen_arm_refused(cmd.ask);
    v.f.port_on = 0u;
    push();
    r = drow(LV_SUPPLY);
    CHECK_STR_EQ(r.value, "ON: S3 OFF");      /* the rail is on */
    CHECK_EQ(r.st, RDY_BAD);
    v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
    push();
    r = drow(LV_SUPPLY);
    CHECK_STR_EQ(r.value, "OFF");
    CHECK(has(r.why, "NODE RAIL OFF"));
    /* No stream: PORT's reason, and the row it keeps waiting has it for a
     * tap. */
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    r = drow(LV_SUPPLY);
    CHECK_STR_EQ(r.value, "--");
    CHECK_EQ(r.st, RDY_IDLE);
    CHECK(r.why != NULL);
    CHECK_STR_EQ(drow(LV_PORT).value, "NO STREAM");
    CHECK_EQ(drow(LV_PORT).st, RDY_BAD);
    /* German. */
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(drow(LV_SUPPLY).label, "MODULSCH.");
    CHECK_STR_EQ(drow(LV_PORT).value, "KEIN KANALSTROM");
    ui_text_set_language(UI_LANG_EN);
    /* A local target keeps its own rows. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(!has(drow(LV_SUPPLY).label, "NODE"));
}

TEST_CASE(an_armed_node_run_locks_the_target_and_refuses_the_source_tap)
{
    screen_on(SERVO_FN_RUDDER);
    CHECK(servo_node_target_arm_refusal() == NULL);
    servo_screen_set_armed(true);
    CHECK(prog_choice_locked());
    CHECK(!servo_node_target_pick(4u, prog_choice_locked()));
    CHECK_EQ(servo_node_target(), 3u);
    /* SOURCE is SAFE's only: while ARMED the row warns and a tap asks
     * nothing. */
    v.w.win.src = (uint32_t)RCNODE_SSRC_PASS << 4;
    push();
    servo_screen_set_armed(false);
    servo_screen_set_armed(true);
    drive_ready_tap(0);
    CHECK_EQ(servo_node_drive_take_source(), 0u);
    servo_screen_set_armed(false);
}

/* The local IOmcu with no surface output: a node port with a surface
 * bound still offers SWEEP, and an ARMED run posts the sweep. */
TEST_CASE(a_node_port_with_a_surface_sweeps_without_local_surfaces)
{
    screen_on(SERVO_FN_SWEEP);
    CHECK(servo_node_drive_surfaces(false));
    servo_screen_set_surfaces(servo_node_drive_surfaces(false));
    servo_screen_set_sweep(servo_node_drive_surfaces(false));
    servo_screen_set_armed(true);
    servo_cmd_t junk;
    while (servo_screen_take(&junk)) { }
    tap(SWEEP_X, BTN_Y);
    CHECK_EQ(last_cmd().kind, SERVO_CMD_SWEEP);
    servo_screen_set_armed(false);
    /* No slot on the node: none, whatever the local IOmcu answers. */
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_NONE;
    servo_node_drive_set_snap(&snap, NOW);
    CHECK(!servo_node_drive_surfaces(true));
    /* A local target: the local IOmcu's answer. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(servo_node_drive_surfaces(true));
    CHECK(!servo_node_drive_surfaces(false));
}

/* With the panel's supply model on, the rail line and the legend of a
 * node target name the node's port and no model word: the readings are
 * the node's measurement. */
TEST_CASE(the_feed_names_the_node_port_not_the_local_meter)
{
    screen_on(SERVO_FN_LIVE);
    char b[24];
    CHECK(servo_node_drive_feed_name(b, sizeof(b)));
    CHECK_STR_EQ(b, "NODE S3");
    ui_text_set_language(UI_LANG_DE);
    CHECK(servo_node_drive_feed_name(b, sizeof(b)));
    CHECK_STR_EQ(b, "MODUL S3");
    ui_text_set_language(UI_LANG_EN);
    CHECK(servo_node_drive_feed_name(NULL, 0u));
    /* The card drawn with the node's feed, the plot and the rail line. */
    scr->render(&cv, 0);
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(!servo_node_drive_feed_name(b, sizeof(b)));
    CHECK_STR_EQ(b, "");
    scr->render(&cv, 0);
}

/* The power plot holds one meter's samples: local to NODE S3, S3 to S4
 * and back to local each start it again; the same target keeps it. */
TEST_CASE(the_plot_starts_again_when_the_target_meter_changes)
{
    screen_on(SERVO_FN_LIVE);
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    settings_set(SET_SERVO_TARGET, 0.0f);
    servo_screen_node_frame();
    servo_screen_supply(&st);
    servo_screen_supply(&st);
    CHECK_EQ(servo_screen_power_points(), 2);
    settings_set(SET_SERVO_TARGET, 7.0f);           /* NODE S3 */
    servo_screen_node_frame();
    CHECK_EQ(servo_screen_power_points(), 0);
    node_packet(1u);
    CHECK_EQ(servo_screen_power_points(), 1);
    settings_set(SET_SERVO_TARGET, 8.0f);           /* NODE S4 */
    servo_screen_supply(&st);                       /* before the frame */
    CHECK_EQ(servo_screen_power_points(), 0);
    node_packet(2u);
    CHECK_EQ(servo_screen_power_points(), 1);
    settings_set(SET_SERVO_TARGET, 0.0f);
    servo_screen_node_frame();
    CHECK_EQ(servo_screen_power_points(), 0);
}

/* A node target's plot takes one point a new channel packet: none for the
 * same packet twice, none from the local supply's samples, none from a
 * stream 300ms old, and one at 299ms. */
TEST_CASE(the_node_plot_samples_on_node_packets_alone)
{
    screen_on(SERVO_FN_LIVE);
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    servo_screen_node_frame();
    CHECK_EQ(servo_screen_power_points(), 0);       /* no packet counted */
    node_packet(1u);
    CHECK_EQ(servo_screen_power_points(), 1);
    servo_screen_node_frame();                      /* the same packet */
    node_packet(1u);
    CHECK_EQ(servo_screen_power_points(), 1);
    servo_screen_supply(&st);                       /* a local meter's */
    servo_screen_supply(&st);
    CHECK_EQ(servo_screen_power_points(), 1);
    node_packet(2u);
    node_packet(3u);
    CHECK_EQ(servo_screen_power_points(), 3);
    v.win_age_ms = SRV_WIN_STALE_MS - 1u;
    node_packet(4u);
    CHECK_EQ(servo_screen_power_points(), 4);
    v.win_age_ms = SRV_WIN_STALE_MS;
    node_packet(5u);
    CHECK_EQ(servo_screen_power_points(), 4);
}

/* The local IOmcu's link lost during a node sweep: the screen ends its
 * sweep and the node run with it (DISARM, SAFE to the node).  A local
 * target's run gets no DISARM from the screen: the panel's STOP for a
 * local arm (arming_link_lost()) ends that one. */
TEST_CASE(a_local_link_loss_ends_a_node_sweep_with_a_disarm)
{
    for (unsigned k = 0; k < 2u; ++k) {
        screen_on(SERVO_FN_SWEEP);
        servo_screen_set_link(true);
        servo_screen_set_surfaces(true);
        servo_screen_set_sweep(true);
        if (k == 1u) {
            settings_set(SET_SERVO_TARGET, 0.0f);
        }
        servo_screen_set_armed(true);
        servo_cmd_t cmd;
        while (servo_screen_take(&cmd)) { }
        tap(SWEEP_X, BTN_Y);
        CHECK_EQ(last_cmd().kind, SERVO_CMD_SWEEP);
        while (servo_screen_take(&cmd)) { }
        servo_screen_set_link(false);
        bool disarm = false;
        while (servo_screen_take(&cmd)) {
            disarm = disarm || cmd.kind == SERVO_CMD_DISARM;
        }
        CHECK_EQ(disarm, k == 0u);
        servo_screen_set_armed(false);
    }
}

/* A column a node packet: at 10 packets a second (2 steps) a 400-column
 * plot shows 40s, at 20 a second 20s, as the local meters' do.  A change
 * of the stream's period starts the trace again. */
TEST_CASE(the_node_plot_time_base_is_the_stream_period)
{
    screen_on(SERVO_FN_LIVE);
    v.win_steps = 2u;
    node_packet(1u);
    node_packet(2u);
    CHECK_EQ(servo_node_drive_period_ms(), 100u);
    CHECK_EQ(servo_screen_power_points(), 2);
    CHECK(fabsf(servo_screen_power_span_s(400) - 40.0f) < 0.001f);
    v.win_steps = 1u;
    node_packet(3u);
    CHECK_EQ(servo_node_drive_period_ms(), 50u);
    CHECK_EQ(servo_screen_power_points(), 1);
    CHECK(fabsf(servo_screen_power_span_s(400) - 20.0f) < 0.001f);
    CHECK(fabsf(servo_screen_power_span_s(0)) < 0.001f);
    /* No current stream: no period. */
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    CHECK_EQ(servo_node_drive_period_ms(), 0u);
    /* A local target: 20 a second. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(fabsf(servo_screen_power_span_s(400) - 20.0f) < 0.001f);
}

int main(void)
{
    RUN(the_checks_refuse_in_their_order_and_name_the_port);
    RUN(a_run_needs_a_programming_port_and_live_a_slot);
    RUN(what_holds_the_pin_is_found_past_other_slots);
    RUN(each_reason_of_the_port_has_its_tag);
    RUN(a_port_without_a_switch_needs_the_rail_alone);
    RUN(the_readings_are_dashes_at_300ms_not_at_299);
    RUN(the_sweep_floor_and_sync_across_boards);
    RUN(the_source_tap_asks_bench_once_and_only_while_it_is_the_reason);
    RUN(live_rows_name_the_node_rail_and_port_and_arm_posts_without_steps);
    RUN(an_armed_node_run_locks_the_target_and_refuses_the_source_tap);
    RUN(a_node_port_with_a_surface_sweeps_without_local_surfaces);
    RUN(the_feed_names_the_node_port_not_the_local_meter);
    RUN(the_plot_starts_again_when_the_target_meter_changes);
    RUN(the_node_plot_samples_on_node_packets_alone);
    RUN(a_local_link_loss_ends_a_node_sweep_with_a_disarm);
    RUN(the_node_plot_time_base_is_the_stream_period);
    return test_summary("servo_node_drive");
}
