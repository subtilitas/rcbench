/**
 * @file
 * @brief MOTOR & ESC on the servo node's outputs
 *         (shared/ui/motor/node_motor.c): the node's throttle outputs read
 *         from the remote IOmcu's snapshot, held to the node's own reading of
 *         the same pages (firmware/node/main/ node_srv_thr.c's nthr_bound());
 *         where the run's motors are; ARM's refusals in their order and at
 *         their limits; what the run asks of the bench's one state; the node's
 *         BENCH page in the bench state; the gap judgement at its ms boundaries
 *         and across the clock's wrap; INA228 SOURCE SERVO NODE changed on a
 *         SAFE bench only.
 *
 * The failures this is about: a panel that sends a THROTTLE mask the node
 * refuses (or one that spins a motor the operator did not mean); motors on
 * two boards armed; a run armed with a BEC feeding a node port, or with a
 * stale or partial INA228 reading; readings shown as current after 200ms;
 * a stale BENCH page that rides past 300ms or twice in 10s.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "bench_pair.h"
#include "bench_state.h"
#include "link_pages_bench.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "node_motor.h"
#include "node_srv_bind.h"
#include "node_srv_policy.h"
#include "node_srv_poll.h"
#include "node_srv_thr.h"
#include "outputs.h"
#include "settings.h"
#include "../../shared/ui/motor/node_motor_test.h"

#include <string.h>

/** @brief S1, S3, S5, S7, S8 and S9. @{ */
#define S1 0x0001u
#define S3 0x0004u
#define S5 0x0010u
#define S7 0x0040u
#define S8 0x0080u
#define S9 0x0100u
/** @} */

/** @brief A start that wraps the clock 1000ms in. */
#define T_WRAP (0xFFFFFFFFu - 999u)

/** @brief A snapshot of board @p board with every page read, nothing
 *         bound. */
static void snap_of(rio_snap_t *s, uint16_t board)
{
    memset(s, 0, sizeof *s);
    s->have_id = true;
    s->have_out = true;
    s->have_cfg = true;
    s->have_prog = true;
    s->complete = true;
    s->id[LINK_ID_HARDWARE] = board;
}

/** @brief Slot @p slot on output @p k (0 to 8) with @p driver, its range
 *         from channel @p ch, @p n channels; channel @p role_ch's ROLE
 *         @p role. */
static void slot(rio_snap_t *s, unsigned slot, unsigned k, uint16_t driver,
                 unsigned ch, unsigned n, unsigned role_ch, uint16_t role)
{
    uint16_t *o = &s->out[slot * LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = driver;
    o[LINK_OS_PIN] = nsb_pin(s->id[LINK_ID_HARDWARE], k);
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(ch, n);
    o[LINK_OS_RATE_HZ] = driver == LINK_DRIVER_PWM ? 50u : 600u;
    for (unsigned c = ch; c < ch + (n == 0u ? 1u : n); ++c) {
        s->cfg[c * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    }
    s->cfg[role_ch * LINK_CC_STRIDE + LINK_CC_ROLE] = role;
}

/** @brief Programming port @p q on output @p k with FUNC @p fn. */
static void port(rio_snap_t *s, unsigned q, unsigned k, uint16_t fn,
                 bool refused)
{
    if (s->prog[LINK_PG_COUNT] < q + 1u) {
        s->prog[LINK_PG_COUNT] = (uint16_t)(q + 1u);
    }
    s->prog[LINK_PG_REG(q, LINK_PG_PIN)] = nsb_pin(s->id[LINK_ID_HARDWARE], k);
    s->prog[LINK_PG_FUNC(q)] = fn;
    if (refused) {
        s->prog[LINK_PG_FLAGS] |= (uint16_t)LINK_PG_F_REFUSED(q);
    }
}

/** @brief The node's own reading of the snapshot's pages. */
static uint16_t node_reads(const rio_snap_t *s)
{
    node_srv_view_t v;
    memset(&v, 0, sizeof v);
    v.linked = true;
    v.board = s->id[LINK_ID_HARDWARE];
    v.read_rows = 0xFFFFFFFFu;
    memcpy(v.outputs, s->out, sizeof v.outputs);
    memcpy(v.chan_cfg, s->cfg, sizeof v.chan_cfg);
    memcpy(v.prog, s->prog, sizeof v.prog);
    bool known = false;
    const uint16_t m = nthr_bound(&v, &known);
    CHECK(known);
    return m;
}

/** @brief A binding with every kind of output: DShot on S3, a PWM
 *         throttle on S5, a surface on S1, a PPM slot on S7 whose third
 *         channel is the throttle, a DShot port on S9, a refused one on S8
 *         and a PWM port on S2. */
static void every_kind(rio_snap_t *s, uint16_t board)
{
    snap_of(s, board);
    slot(s, 0u, 2u, LINK_DRIVER_DSHOT, 0u, 1u, 0u, LINK_CC_ROLE_SURFACE);
    slot(s, 1u, 4u, LINK_DRIVER_PWM, 1u, 1u, 1u, LINK_CC_ROLE_THROTTLE);
    slot(s, 2u, 0u, LINK_DRIVER_PWM, 2u, 1u, 2u, LINK_CC_ROLE_SURFACE);
    slot(s, 3u, 6u, LINK_DRIVER_PPM, 3u, 4u, 5u, LINK_CC_ROLE_THROTTLE);
    port(s, 0u, 8u, LINK_PG_FN_DSHOT300, false);
    port(s, 1u, 7u, LINK_PG_FN_DSHOT600, true);
    port(s, 2u, 1u, LINK_PG_FN_SERVO_PWM, false);
}

/* ----------------------------------------------------- the node's outputs */

TEST_CASE(the_node_mask_is_the_node_s_own_reading_of_the_pages)
{
    static rio_snap_t s;
    for (uint16_t board = 3u; board <= 4u; ++board) {
        every_kind(&s, board);
        bool known = false;
        const uint16_t m = nmot_node_mask(&s, &known);
        CHECK(known);
        CHECK_EQ(m, (uint16_t)(S3 | S5 | S7 | S9));
        CHECK_EQ(m, node_reads(&s));
    }
    /* A second slot on S3's pin after a surface slot: the first wins, on
     * both ends. */
    snap_of(&s, 4u);
    slot(&s, 0u, 2u, LINK_DRIVER_PWM, 0u, 1u, 0u, LINK_CC_ROLE_SURFACE);
    slot(&s, 1u, 2u, LINK_DRIVER_DSHOT, 1u, 1u, 1u, LINK_CC_ROLE_THROTTLE);
    CHECK_EQ(nmot_node_mask(&s, NULL), 0u);
    CHECK_EQ(node_reads(&s), 0u);
    /* A slot of the high bank's last channel. */
    snap_of(&s, 4u);
    slot(&s, LINK_OUT_SLOTS_ALL - 1u, 0u, LINK_DRIVER_PWM,
         LINK_OUT_CHANNELS_ALL - 1u, 1u, LINK_OUT_CHANNELS_ALL - 1u,
         LINK_CC_ROLE_THROTTLE);
    CHECK_EQ(nmot_node_mask(&s, NULL), S1);
    CHECK_EQ(node_reads(&s), S1);
}

TEST_CASE(the_mask_is_not_known_without_every_page_or_a_node_board)
{
    static rio_snap_t s;
    every_kind(&s, 4u);
    bool known = true;
    s.have_prog = false;
    CHECK_EQ(nmot_node_mask(&s, &known), 0u);
    CHECK(!known);
    every_kind(&s, 4u);
    s.have_cfg = false;
    CHECK_EQ(nmot_node_mask(&s, &known), 0u);
    CHECK(!known);
    every_kind(&s, 4u);
    s.id[LINK_ID_HARDWARE] = 2u;     /* the bench's own carrier */
    CHECK_EQ(nmot_node_mask(&s, &known), 0u);
    CHECK(!known);
    CHECK_EQ(nmot_node_mask(NULL, &known), 0u);
    CHECK(!known);
    CHECK_EQ(nmot_node_mask(NULL, NULL), 0u);
}

TEST_CASE(the_motors_of_one_run_are_on_one_board)
{
    CHECK_EQ(nmot_target(false, 0u), NMOT_NONE);
    CHECK_EQ(nmot_target(true, 0u), NMOT_LOCAL);
    CHECK_EQ(nmot_target(false, S3), NMOT_NODE);
    CHECK_EQ(nmot_target(true, S3), NMOT_BOTH);
}

/* ------------------------------------------------------------------ ARM */

/** @brief A run on S3 of board 4 that may ARM: SOURCE SERVO NODE with a
 *         reading 99ms old. */
static nmot_in_t ready_in(void)
{
    nmot_in_t in;
    memset(&in, 0, sizeof in);
    in.target = NMOT_NODE;
    in.bonded = true;
    in.board = 4u;
    in.poles = true;
    in.endpoints = true;
    in.mask = S3;
    in.pw_fresh = true;
    in.src_node = true;
    in.have_page = true;
    in.page_age_ms = NMOT_READING_MS - 1u;
    in.page_flags = LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK | LINK_BN_SENSED;
    in.have_clip = true;
    in.clip_age_ms = NMOT_READING_MS - 1u;
    return in;
}

/*
 * An ARM goes to the board the screen showed as it was pressed, or nowhere:
 * over every pair of targets, with the node's outputs as shown and changed.
 */
TEST_CASE(an_arm_goes_where_the_screen_showed_the_motors_or_nowhere)
{
    static const nmot_target_t k_all[] = { NMOT_NONE, NMOT_LOCAL, NMOT_NODE, NMOT_BOTH };
    for (unsigned i = 0u; i < 4u; ++i) {
        for (unsigned j = 0u; j < 4u; ++j) {
            const nmot_target_t a = k_all[i];
            const nmot_target_t b = k_all[j];
            const bool node = a == NMOT_NODE || a == NMOT_BOTH;
            const nmot_route_t want = a != b ? NMOT_ROUTE_MOVED
                                      : node ? NMOT_ROUTE_NODE : NMOT_ROUTE_BENCH;
            CHECK_EQ(nmot_route(a, 4u, b, 4u), want);
            CHECK_EQ(nmot_route(a, 4u, b, 8u), NMOT_ROUTE_MOVED);
        }
    }
    /* The node's snapshot stale since the press: its motor is not the
     * bench's, with a throttle bound on the bench and without. */
    CHECK_EQ(nmot_route(nmot_target(true, 4u), 4u, nmot_target(true, 0u), 0u),
             NMOT_ROUTE_MOVED);
    CHECK_EQ(nmot_route(nmot_target(false, 4u), 4u, nmot_target(false, 0u), 0u),
             NMOT_ROUTE_MOVED);
}

TEST_CASE(arm_is_refused_in_order_and_taken_at_the_limits)
{
    nmot_in_t in = ready_in();
    CHECK_EQ(nmot_ready(&in), NMOT_OK);
    CHECK_EQ(nmot_ready(NULL), NMOT_OK);
    /* The bench's run keeps its own rules. */
    in.target = NMOT_LOCAL;
    in.board = 0u;
    CHECK_EQ(nmot_ready(&in), NMOT_OK);
    in.target = NMOT_NONE;
    CHECK_EQ(nmot_ready(&in), NMOT_OK);
    /* A link without its bond refuses first, whatever else is missing:
     * nothing on the node runs without it. */
    in = ready_in();
    in.bonded = false;
    CHECK_EQ(nmot_ready(&in), NMOT_UNBONDED);
    in.target = NMOT_BOTH;
    in.board = 0u;
    in.poles = false;
    in.pw_fresh = false;
    in.have_page = false;
    CHECK_EQ(nmot_ready(&in), NMOT_UNBONDED);
    /* The bench's own run needs no bond of the node. */
    in.target = NMOT_LOCAL;
    CHECK_EQ(nmot_ready(&in), NMOT_OK);
    in = ready_in();
    in.target = NMOT_BOTH;
    in.board = 3u;
    CHECK_EQ(nmot_ready(&in), NMOT_TWO_BOARDS);
    in = ready_in();
    in.board = 3u;
    CHECK_EQ(nmot_ready(&in), NMOT_BOARD);
    in.board = 0u;
    CHECK_EQ(nmot_ready(&in), NMOT_BOARD);
    in = ready_in();
    in.poles = false;
    in.endpoints = false;
    in.pw_fresh = false;
    CHECK_EQ(nmot_ready(&in), NMOT_POLES);
    in = ready_in();
    in.endpoints = false;
    in.pw_fresh = false;
    CHECK_EQ(nmot_ready(&in), NMOT_ENDPOINTS);
    /* The ESC's telemetry with the INA228 off: no INA228 reading. */
    in = ready_in();
    in.page_flags = LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK;
    CHECK_EQ(nmot_ready(&in), NMOT_NO_READING);
    in = ready_in();
    in.pw_fresh = false;
    CHECK_EQ(nmot_ready(&in), NMOT_NO_RAIL_STATE);
    in = ready_in();
    in.bec = S3;
    CHECK_EQ(nmot_ready(&in), NMOT_BEC);
    in.bec = (uint16_t)(S1 | S5);     /* not the run's outputs */
    CHECK_EQ(nmot_ready(&in), NMOT_OK);
    in = ready_in();
    in.page_age_ms = NMOT_READING_MS;
    CHECK_EQ(nmot_ready(&in), NMOT_NO_READING);
    in = ready_in();
    in.have_page = false;
    CHECK_EQ(nmot_ready(&in), NMOT_NO_READING);
    in = ready_in();
    in.page_flags = LINK_BN_VOLTAGE_OK | LINK_BN_SENSED;
    CHECK_EQ(nmot_ready(&in), NMOT_NO_READING);
    in.page_flags = LINK_BN_CURRENT_OK | LINK_BN_SENSED;
    CHECK_EQ(nmot_ready(&in), NMOT_NO_READING);
    /* The reading's clip bit: missing, or 100ms old, is no reading. */
    in = ready_in();
    in.have_clip = false;
    CHECK_EQ(nmot_ready(&in), NMOT_NO_READING);
    in = ready_in();
    in.clip_age_ms = NMOT_READING_MS;
    CHECK_EQ(nmot_ready(&in), NMOT_NO_READING);
    in.clip_age_ms = NMOT_READING_MS - 1u;
    CHECK_EQ(nmot_ready(&in), NMOT_OK);
    /* SOURCE WIRED: the node's reading is not asked for. */
    in.src_node = false;
    in.have_page = false;
    CHECK_EQ(nmot_ready(&in), NMOT_OK);
    /* Every refusal has a line; OK none. */
    for (int w = NMOT_TWO_BOARDS; w <= NMOT_UNBONDED; ++w) {
        CHECK(nmot_why_text((nmot_why_t)w) != TX_COUNT);
    }
    CHECK_EQ(nmot_why_text(NMOT_OK), TX_COUNT);
    CHECK_STR_EQ(ui_tr(nmot_why_text(NMOT_TWO_BOARDS)),
                 "NO ARM: MOTOR PINS ON THE BENCH AND THE SERVO NODE. LEAVE ONE BOARD'S ON OUTPUTS");
    CHECK_STR_EQ(ui_tr(nmot_why_text(NMOT_UNBONDED)),
                 "NO ARM: THE LINK TO THE SERVO NODE IS NOT BONDED: PAIR THE "
                 "SERVO NODE FIRST");
}

/*
 * The bond's end in an ARMED run on the node is one error, once a run; a
 * bonded run and a run that is not ARMED have none.  The next run is
 * watched anew.
 */
TEST_CASE(the_bond_s_end_in_an_armed_run_is_one_error)
{
    nmot_bond_t b;
    nmot_bond_init(&b);
    nmot_bond_init(NULL);
    CHECK(!nmot_bond_step(NULL, true, false));
    /* Not ARMED: a link without a bond is no error. */
    CHECK(!nmot_bond_step(&b, false, false));
    CHECK(!nmot_bond_step(&b, false, true));
    /* A bonded run. */
    for (int i = 0; i < 100; ++i) {
        CHECK(!nmot_bond_step(&b, true, true));
    }
    CHECK_EQ(b.errors, 0u);
    /* The bond ends: one error on that step, none after. */
    CHECK(nmot_bond_step(&b, true, false));
    CHECK_EQ(b.errors, 1u);
    CHECK(!nmot_bond_step(&b, true, false));
    CHECK(!nmot_bond_step(&b, true, true));
    CHECK(!nmot_bond_step(&b, true, false));
    CHECK_EQ(b.errors, 1u);
    /* The error's STOP ends the run; the next run is watched again. */
    CHECK(!nmot_bond_step(&b, false, false));
    CHECK(!nmot_bond_step(&b, true, true));
    CHECK(nmot_bond_step(&b, true, false));
    CHECK_EQ(b.errors, 2u);
    CHECK_STR_EQ(ui_tr(TX_NMOT_ERR_BOND),
                 "SERVO NODE'S BOND ENDED IN THE RUN: ALL OFF. PRESS "
                 "STOP, THEN HOLD IT 2s. THEN PAIR IT AGAIN");
}

TEST_CASE(a_run_on_the_node_arms_the_node_for_its_throttle_then_the_bench)
{
    pair_need_t n;
    memset(&n, 0xA5, sizeof n);
    nmot_need(&n);
    CHECK_EQ(n.node_roles, LINK_ARM_THROTTLE);
    CHECK_EQ(n.local_roles, OUT_ROLE_BIT(OUT_ROLE_THROTTLE));
    CHECK(n.board4);
    CHECK(!n.measure);
    CHECK_EQ(n.rail_mv, 0u);
    CHECK_EQ(n.ports, 0u);
    nmot_need(NULL);
}

/** @brief The bench as settings_set_armed() reads it. */
static bool s_armed;

/** @brief The ARMED source.  @return s_armed. */
static bool armed_now(void)
{
    return s_armed;
}

TEST_CASE(ina228_source_servo_node_changes_on_a_safe_bench_only)
{
    settings_init();
    CHECK(settings_safe_only(SET_I228_SRC));
    CHECK_EQ(settings_def(SET_I228_SRC)->option_count, 3u);
    CHECK_STR_EQ(settings_def(SET_I228_SRC)->options[2], "SERVO NODE");
    settings_set_armed(armed_now);
    s_armed = true;
    settings_set(SET_I228_SRC, 2.0f);
    CHECK_EQ(settings_get_int(SET_I228_SRC), 0);
    s_armed = false;
    settings_set(SET_I228_SRC, 2.0f);
    CHECK_EQ(settings_get_int(SET_I228_SRC), 2);
    s_armed = true;
    settings_set(SET_I228_SRC, 0.0f);
    CHECK_EQ(settings_get_int(SET_I228_SRC), 2);
    settings_set_armed(NULL);
}

/* ------------------------------------------------------ the pole count */

TEST_CASE(the_pole_count_goes_to_the_node_per_link_and_change_and_again_at_1000ms)
{
    nmot_poles_t p;
    nmot_poles_init(&p);
    /* Not while the node does not answer, nor while the run drives. */
    CHECK(!nmot_poles_due(&p, 14u, 1u, false, false, 100u));
    CHECK(!nmot_poles_due(&p, 14u, 1u, true, true, 100u));
    CHECK(nmot_poles_due(&p, 14u, 1u, true, false, 100u));
    nmot_poles_sent(&p, 14u, 1u, 100u);
    /* One on its way at a time. */
    CHECK(!nmot_poles_due(&p, 14u, 1u, true, false, 5000u));
    CHECK(!nmot_poles_taken(&p, 14u, 1u));
    /* Not acknowledged: again at 1000ms, not at 999ms. */
    nmot_poles_done(&p, false);
    CHECK(!nmot_poles_taken(&p, 14u, 1u));
    CHECK(!nmot_poles_due(&p, 14u, 1u, true, false, 100u + NMOT_POLES_RETRY_MS - 1u));
    CHECK(nmot_poles_due(&p, 14u, 1u, true, false, 100u + NMOT_POLES_RETRY_MS));
    /* A changed count goes at once. */
    CHECK(nmot_poles_due(&p, 12u, 1u, true, false, 200u));
    nmot_poles_sent(&p, 14u, 1u, 1100u);
    nmot_poles_done(&p, true);
    CHECK(nmot_poles_taken(&p, 14u, 1u));
    CHECK(!nmot_poles_due(&p, 14u, 1u, true, false, 99999u));
    /* Another count, or a new link or IOmcu: not taken, due at once. */
    CHECK(!nmot_poles_taken(&p, 12u, 1u));
    CHECK(nmot_poles_due(&p, 12u, 1u, true, false, 1101u));
    CHECK(!nmot_poles_taken(&p, 14u, 2u));
    CHECK(nmot_poles_due(&p, 14u, 2u, true, false, 1101u));
    /* A late end of nothing on its way changes nothing. */
    nmot_poles_done(&p, false);
    CHECK(nmot_poles_taken(&p, 14u, 1u));
    CHECK(!nmot_poles_taken(NULL, 14u, 1u));
    CHECK(!nmot_poles_due(NULL, 14u, 1u, true, false, 0u));
    nmot_poles_sent(NULL, 14u, 1u, 0u);
    nmot_poles_done(NULL, true);
    nmot_poles_init(NULL);
}

/* ------------------------------------------------- the IOmcu's restarts */

TEST_CASE(an_uptime_500ms_behind_is_no_restart_and_501ms_is)
{
    nmot_boot_t b;
    nmot_boot_init(&b);
    CHECK(!nmot_boot_fresh(&b, 0u));
    CHECK(nmot_boot_after(&b, 0u));
    CHECK(!nmot_boot_feed(&b, 60000u, 1000u));
    /* 500ms read 500ms on: the uptime ran with the clock. */
    CHECK(!nmot_boot_feed(&b, 60500u, 1500u));
    /* Read late, the uptime 500ms behind the clock: no restart. */
    CHECK(!nmot_boot_feed(&b, 60500u, 2000u));
    CHECK_EQ(b.boots, 0u);
    /* 501ms behind: a restart, seen at its read. */
    CHECK(nmot_boot_feed(&b, 60500u, 2501u));
    CHECK_EQ(b.boots, 1u);
    CHECK_EQ(b.boot_ms, 2501u);
    /* A restart into a small uptime. */
    CHECK(nmot_boot_feed(&b, 120u, 3001u));
    CHECK_EQ(b.boots, 2u);
    CHECK(!nmot_boot_feed(&b, 620u, 3501u));
    /* A pass that started at the restart's read is not after it; one
     * that started 1ms later is. */
    CHECK(!nmot_boot_after(&b, 3001u));
    CHECK(nmot_boot_after(&b, 3002u));
    /* ARM needs an uptime read 999ms old at most. */
    CHECK(nmot_boot_fresh(&b, 3501u + NMOT_BOOT_FRESH_MS - 1u));
    CHECK(!nmot_boot_fresh(&b, 3501u + NMOT_BOOT_FRESH_MS));
    /* Across both clocks' wrap. */
    nmot_boot_init(&b);
    CHECK(!nmot_boot_feed(&b, 0xFFFFFF00u, 0xFFFFFF00u));
    CHECK(!nmot_boot_feed(&b, 0x00000100u, 0x00000100u));
    CHECK(nmot_boot_feed(&b, 0x00000100u + 0u, 0x00000100u + 501u));
    /* A restart makes the pole count taken before it not taken. */
    nmot_poles_t p;
    nmot_poles_init(&p);
    nmot_boot_t r;
    nmot_boot_init(&r);
    (void)nmot_boot_feed(&r, 5000u, 100u);
    const uint32_t g0 = nmot_poles_gen(1u, 0u, &r);
    nmot_poles_sent(&p, 14u, g0, 100u);
    nmot_poles_done(&p, true);
    CHECK(nmot_poles_taken(&p, 14u, nmot_poles_gen(1u, 0u, &r)));
    CHECK(nmot_boot_feed(&r, 10u, 600u));
    const uint32_t g1 = nmot_poles_gen(1u, 0u, &r);
    CHECK(g1 != g0);
    CHECK(!nmot_poles_taken(&p, 14u, g1));
    CHECK(nmot_poles_due(&p, 14u, g1, true, false, 601u));
    CHECK(nmot_poles_gen(2u, 0u, NULL) != nmot_poles_gen(1u, 0u, NULL));
    CHECK(nmot_poles_gen(1u, 1u, NULL) != nmot_poles_gen(1u, 0u, NULL));
    CHECK(!nmot_boot_feed(NULL, 0u, 0u));
    CHECK(!nmot_boot_fresh(NULL, 0u));
    CHECK(nmot_boot_after(NULL, 0u));
    nmot_boot_init(NULL);
}

/* ------------------------------------------------------- the endpoints */

/** @brief Board 4 at minor @p minor: channel 0 a throttle, channel 1 a
 *         surface, every other channel unwritten (ROLE 0, the throttle's)
 *         at 1000 to 2000us. */
static void ep_snap(rio_snap_t *s, uint16_t minor)
{
    snap_of(s, 4u);
    s->id[LINK_ID_PROTOCOL_MINOR] = minor;
    for (unsigned c = 0; c < LINK_OUT_CHANNELS_ALL; ++c) {
        uint16_t *r = &s->cfg[c * LINK_CC_STRIDE];
        r[LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
        r[LINK_CC_SLEW] = 7u;
        r[LINK_CC_MIN_US] = LINK_CC_DEFAULT_MIN;
        r[LINK_CC_MAX_US] = LINK_CC_DEFAULT_MAX;
    }
    s->cfg[1u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    s->cfg[1u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 900u;
}

TEST_CASE(every_throttle_channel_of_the_node_holds_idle_and_full_or_no_arm)
{
    static rio_snap_t s;
    uint16_t regs[LINK_CC_COUNT];
    ep_snap(&s, 47u);
    CHECK(nmot_endpoints_hold(&s, 1000u, 2000u));
    /* A surface's own range is not the throttle's. */
    CHECK(!nmot_endpoints_page(&s, false, 1000u, 2000u, regs));
    CHECK(!nmot_endpoints_page(&s, true, 1000u, 2000u, regs));
    /* Idle 1001us: every throttle channel owes it, on both pages. */
    CHECK(!nmot_endpoints_hold(&s, 1001u, 2000u));
    CHECK(!nmot_endpoints_hold(&s, 1000u, 1999u));
    CHECK(nmot_endpoints_page(&s, false, 1001u, 1999u, regs));
    CHECK_EQ(regs[LINK_CC_MIN_US], 1001u);
    CHECK_EQ(regs[LINK_CC_MAX_US], 1999u);
    CHECK_EQ(regs[LINK_CC_SLEW], 7u);
    CHECK_EQ(regs[LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_SURFACE);
    CHECK_EQ(regs[LINK_CC_STRIDE + LINK_CC_MIN_US], 900u);
    CHECK(nmot_endpoints_page(&s, true, 1001u, 1999u, regs));
    CHECK_EQ(regs[7u * LINK_CC_STRIDE + LINK_CC_MIN_US], 1001u);
    /* The written pages read back: held. */
    CHECK(nmot_endpoints_page(&s, false, 1001u, 1999u, &s.cfg[0]));
    CHECK(!nmot_endpoints_hold(&s, 1001u, 1999u));
    CHECK(nmot_endpoints_page(&s, true, 1001u, 1999u, &s.cfg[LINK_CC_COUNT]));
    CHECK(nmot_endpoints_hold(&s, 1001u, 1999u));
    /* The last channel of the high page alone off: not held. */
    s.cfg[(LINK_OUT_CHANNELS_ALL - 1u) * LINK_CC_STRIDE + LINK_CC_MAX_US] = 2000u;
    CHECK(!nmot_endpoints_hold(&s, 1001u, 1999u));
    /* Before 4.41 the high page is not there: neither judged nor written. */
    ep_snap(&s, 40u);
    s.cfg[9u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 0u;
    CHECK(nmot_endpoints_hold(&s, 1000u, 2000u));
    CHECK(!nmot_endpoints_page(&s, true, 1001u, 2000u, regs));
    ep_snap(&s, 41u);
    s.cfg[9u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 0u;
    CHECK(!nmot_endpoints_hold(&s, 1000u, 2000u));
    /* CHAN_CFG not read: not held, nothing written. */
    s.have_cfg = false;
    CHECK(!nmot_endpoints_hold(&s, 1000u, 2000u));
    CHECK(!nmot_endpoints_page(&s, false, 1001u, 2000u, regs));
    CHECK(!nmot_endpoints_hold(NULL, 1000u, 2000u));
    CHECK(!nmot_endpoints_page(NULL, false, 1000u, 2000u, regs));
}

/* -------------------------------------------------------- the BENCH page */

/** @brief The bench's own state: its INA228 at 12.00V and 3.00A, no
 *         speed. */
static void bench_local(bench_state_t *b)
{
    memset(b, 0, sizeof *b);
    b->voltage = 12.0f;
    b->current = 3.0f;
    b->flags = LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK | LINK_BN_SENSED;
}

/** @brief The node's page: 16.80V, 25.00A, 420W, 21000rpm, 45.0C. */
static void node_page(uint16_t *r)
{
    memset(r, 0, LINK_BN_COUNT * sizeof r[0]);
    r[LINK_BN_VOLTAGE_CV] = 1680u;
    r[LINK_BN_CURRENT_CA] = 2500u;
    r[LINK_BN_POWER_W] = 420u;
    r[LINK_BN_RPM] = 21000u;
    r[LINK_BN_TEMP_ESC_DC] = 450u;
    r[LINK_BN_RPM_MAX] = 22000u;
    r[LINK_BN_FLAGS] = LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK | LINK_BN_RPM_OK
                       | LINK_BN_TEMP_OK | LINK_BN_SENSED;
}

TEST_CASE(the_node_s_speed_and_temperature_replace_the_bench_s)
{
    bench_state_t b;
    uint16_t r[LINK_BN_COUNT];
    node_page(r);
    bench_local(&b);
    nmot_bench(&b, r, NMOT_PAGE_STALE_MS - 1u, false);
    CHECK_NEAR(b.rpm, 21000.0f, 0.5f);
    CHECK_NEAR(b.rpm_max, 22000.0f, 0.5f);
    CHECK_NEAR(b.temp_esc, 45.0f, 0.05f);
    CHECK((b.flags & LINK_BN_RPM_OK) != 0u);
    CHECK((b.flags & LINK_BN_TEMP_OK) != 0u);
    /* SOURCE WIRED: the bench's INA228 stays. */
    CHECK_NEAR(b.voltage, 12.0f, 0.005f);
    CHECK_NEAR(b.current, 3.0f, 0.005f);
    CHECK((b.flags & LINK_BN_SENSED) != 0u);
    CHECK(!b.from_node);
    /* 200ms: the speed reads `--`, the temperature stands to 1999ms. */
    bench_local(&b);
    nmot_bench(&b, r, NMOT_PAGE_STALE_MS, false);
    CHECK((b.flags & LINK_BN_RPM_OK) == 0u);
    CHECK((b.flags & LINK_BN_TEMP_OK) != 0u);
    bench_local(&b);
    nmot_bench(&b, r, NMOT_TELEM_STALE_MS - 1u, false);
    CHECK((b.flags & LINK_BN_TEMP_OK) != 0u);
    bench_local(&b);
    nmot_bench(&b, r, NMOT_TELEM_STALE_MS, false);
    CHECK((b.flags & LINK_BN_TEMP_OK) == 0u);
    /* No page: the node's figures read `--`, the bench's stand. */
    bench_local(&b);
    b.flags |= LINK_BN_RPM_OK;
    nmot_bench(&b, NULL, 0u, false);
    CHECK((b.flags & LINK_BN_RPM_OK) == 0u);
    CHECK((b.flags & LINK_BN_VOLTAGE_OK) != 0u);
    nmot_bench(NULL, r, 0u, false);
}

TEST_CASE(source_servo_node_takes_the_node_s_voltage_current_and_power)
{
    bench_state_t b;
    uint16_t r[LINK_BN_COUNT];
    node_page(r);
    bench_local(&b);
    nmot_bench(&b, r, NMOT_PAGE_STALE_MS - 1u, true);
    CHECK_NEAR(b.voltage, 16.8f, 0.005f);
    CHECK_NEAR(b.current, 25.0f, 0.005f);
    CHECK_NEAR(b.power, 420.0f, 0.5f);
    CHECK((b.flags & (LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK)) != 0u);
    CHECK(b.from_node);
    /* 200ms: voltage and current read `--` too. */
    bench_local(&b);
    nmot_bench(&b, r, NMOT_PAGE_STALE_MS, true);
    CHECK((b.flags & (LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                      | LINK_BN_SENSED)) == 0u);
    /* The bench's totals are not the node's: their flag goes, and the
     * panel counts the node's 25.00A, 5s at 50ms: 34.7mAh. */
    bench_local(&b);
    b.flags |= LINK_BN_TOTALS_OK;
    b.charge_mah = 0.0f;
    bench_totals_t tot;
    bench_totals_reset(&tot);
    for (int k = 0; k < 100; ++k) {
        nmot_bench(&b, r, 0u, true);
        CHECK((b.flags & LINK_BN_TOTALS_OK) == 0u);
        bench_totals_count(&tot, &b, 0.05f, true);
    }
    bench_totals_show(&tot, &b);
    CHECK_NEAR(b.charge_mah, 25.0f * 5.0f / 3.6f, 0.5f);
    /* SOURCE WIRED keeps the bench's totals as they are. */
    bench_local(&b);
    b.flags |= LINK_BN_TOTALS_OK;
    nmot_bench(&b, r, 0u, false);
    CHECK((b.flags & LINK_BN_TOTALS_OK) != 0u);
    /* The node's INA228 off: the ESC's telemetry is no INA228 reading. */
    CHECK(nmot_ina228(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK | LINK_BN_SENSED));
    CHECK(!nmot_ina228(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK));
    r[LINK_BN_FLAGS] &= (uint16_t)~LINK_BN_SENSED;
    bench_local(&b);
    nmot_bench(&b, r, 0u, true);
    CHECK((b.flags & (LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK)) == 0u);
    CHECK((b.flags & LINK_BN_RPM_OK) != 0u);
    node_page(r);
    /* No page: never the bench's INA228 under the node's name. */
    bench_local(&b);
    nmot_bench(&b, NULL, 0u, true);
    CHECK((b.flags & (LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK)) == 0u);
    CHECK(b.from_node);
}

/* ---------------------------------------------------------- the gaps */

/** @brief Pages every 50ms from @p from for @p ms; the newest's age read
 *         at each ms.  Returns whether an error was counted. */
static bool pages(nmot_gap_t *g, uint32_t *now, uint32_t ms, uint32_t *last)
{
    bool err = false;
    for (uint32_t k = 0; k < ms; ++k) {
        ++*now;
        if ((*now - *last) >= 50u) {
            *last = *now;
        }
        err = nmot_gap_step(g, true, true, *now - *last, *now) || err;
    }
    return err;
}

/** @brief A gap of @p gap ms after a run of pages from @p t0. */
static bool gap_of(uint32_t t0, uint32_t gap)
{
    nmot_gap_t g;
    nmot_gap_init(&g);
    uint32_t now = t0;
    uint32_t last = t0;
    CHECK(!nmot_gap_step(&g, true, true, 0u, now));
    CHECK(!pages(&g, &now, 500u, &last));
    bool err = false;
    for (uint32_t k = 1; k <= gap; ++k) {
        err = nmot_gap_step(&g, true, true, now + k - last, now + k) || err;
    }
    return err;
}

/*
 * CLIPPED with INA228 SOURCE SERVO NODE is the node INA228's: the node
 * clipped and the bench's INA228 not reads CLIPPED; the reverse does not.
 * A clip bit missing or 200ms old makes voltage, current and power `--`
 * (199ms keeps them).  With SOURCE WIRED the bench's own CLIPPED stands.
 */
TEST_CASE(clipped_is_the_node_ina228_s_with_source_servo_node)
{
    const uint16_t meter = (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                                      | LINK_BN_SENSED);
    bench_state_t b;
    memset(&b, 0, sizeof b);
    b.flags = meter;
    b.clipped = false;                            /* the bench's: clear */
    nmot_clip(&b, true, true, true, 0u);
    CHECK(b.clipped);
    CHECK_EQ(b.flags & meter, meter);
    b.clipped = true;                             /* the bench's: clipped */
    nmot_clip(&b, true, true, false, NMOT_PAGE_STALE_MS - 1u);
    CHECK(!b.clipped);
    CHECK_EQ(b.flags & meter, meter);
    /* 200ms old: not known, the readings `--`. */
    nmot_clip(&b, true, true, true, NMOT_PAGE_STALE_MS);
    CHECK(!b.clipped);
    CHECK_EQ(b.flags & meter, 0u);
    b.flags = meter;
    nmot_clip(&b, true, false, false, 0u);
    CHECK_EQ(b.flags & meter, 0u);
    /* SOURCE WIRED: nothing changes. */
    b.flags = meter;
    b.clipped = true;
    nmot_clip(&b, false, true, false, 0u);
    CHECK(b.clipped);
    CHECK_EQ(b.flags, meter);
    nmot_clip(NULL, true, true, true, 0u);
}

TEST_CASE(a_gap_of_299ms_rides_and_300ms_is_one_error)
{
    CHECK(!gap_of(1000u, 299u));
    CHECK(gap_of(1000u, 300u));
    CHECK(!gap_of(T_WRAP, 299u));
    CHECK(gap_of(T_WRAP, 300u));
}

/** @brief Two late gaps of 250ms, the second @p apart ms after the
 *         first began late. */
static bool two_lates(uint32_t t0, uint32_t apart)
{
    nmot_gap_t g;
    nmot_gap_init(&g);
    uint32_t now = t0;
    uint32_t last = t0;
    (void)nmot_gap_step(&g, true, true, 0u, now);
    CHECK(!pages(&g, &now, 200u, &last));
    /* The first: late at 200ms, a page at 250ms. */
    bool err = false;
    for (uint32_t k = 0; k < 250u; ++k) {
        ++now;
        err = nmot_gap_step(&g, true, true, now - last, now) || err;
    }
    CHECK(!err);
    CHECK_EQ(g.lates, 1u);
    const uint32_t late_at = g.late_ms;
    last = now;
    /* Pages until the second gap turns late @p apart after the first. */
    CHECK(!pages(&g, &now, late_at + apart - NMOT_PAGE_STALE_MS - now, &last));
    last = now;
    for (uint32_t k = 0; k < 250u; ++k) {
        ++now;
        err = nmot_gap_step(&g, true, true, now - last, now) || err;
    }
    return err;
}

TEST_CASE(a_second_late_gap_within_9999ms_is_an_error_and_at_10000ms_rides)
{
    CHECK(two_lates(1000u, NMOT_LATE_WINDOW_MS - 1u));
    CHECK(!two_lates(1000u, NMOT_LATE_WINDOW_MS));
    CHECK(two_lates(T_WRAP, NMOT_LATE_WINDOW_MS - 1u));
    CHECK(!two_lates(T_WRAP, NMOT_LATE_WINDOW_MS));
}

TEST_CASE(the_first_page_comes_within_999ms_of_armed_or_the_run_ends)
{
    nmot_gap_t g;
    nmot_gap_init(&g);
    /* A page read before ARMED is not this run's. */
    for (uint32_t t = 0; t < NMOT_FIRST_MS; ++t) {
        CHECK(!nmot_gap_step(&g, true, true, 120u + t, 5000u + t));
    }
    CHECK(nmot_gap_step(&g, true, true, 1120u, 5000u + NMOT_FIRST_MS));
    CHECK_EQ(g.errors, 1u);
    /* One error a run. */
    CHECK(!nmot_gap_step(&g, true, false, 0u, 5000u + 2u * NMOT_FIRST_MS));
    /* SAFE clears; the next run's first page at 999ms. */
    CHECK(!nmot_gap_step(&g, false, false, 0u, 9000u));
    CHECK(!nmot_gap_step(&g, true, false, 0u, 10000u));
    CHECK(!nmot_gap_step(&g, true, true, 0u, 10000u + NMOT_FIRST_MS - 1u));
    CHECK(!nmot_gap_step(&g, true, true, 50u, 10000u + NMOT_FIRST_MS + 49u));
    CHECK_EQ(g.errors, 1u);
    /* A page that stops counting (the link went) ends the run at 300ms. */
    CHECK(!nmot_gap_step(&g, true, false, 0u, 10000u + NMOT_FIRST_MS + 298u));
    CHECK(nmot_gap_step(&g, true, false, 0u, 10000u + NMOT_FIRST_MS - 1u
                                               + NMOT_GAP_MS));
    CHECK_EQ(g.errors, 2u);
    CHECK(!nmot_gap_step(NULL, true, true, 0u, 0u));
    nmot_gap_init(NULL);
}

/** @brief A pass of a run on S3 with everything as it should be. */
static nmot_run_in_t good(pair_state_t st)
{
    const nmot_run_in_t in = {
        .st = st, .bonded = true, .may = true,
        .armed = st == PAIR_ARMED, .target = NMOT_NODE, .mask = S3,
        .have = true,
    };
    return in;
}

/** @brief One pass; returns what it does. */
static nmot_run_out_t pass(nmot_run_t *r, const nmot_run_in_t *in,
                           uint32_t now)
{
    nmot_run_out_t out;
    nmot_run_step(r, in, now, &out);
    return out;
}

/*
 * The snapshot goes stale between the ARM taken and ARMED: the run keeps
 * its outputs and its watches, and ends.  Without the hold its target read
 * NONE, no THROTTLE went and nothing was watched, ARMED on the screen.
 */
TEST_CASE(a_node_gone_between_the_arm_and_armed_ends_the_run)
{
    const uint32_t starts[2] = { 1000u, T_WRAP };
    for (unsigned k = 0; k < 2u; ++k) {
        const uint32_t t0 = starts[k];
        nmot_run_t r;
        nmot_run_init(&r);
        nmot_run_take(&r, S3, false);
        nmot_run_in_t in = good(PAIR_CARD);
        in.have = false;
        CHECK_EQ(pass(&r, &in, t0).err, NMOT_ERR_NONE);
        /* The card waits: not read rides 1499ms, the outputs stay. */
        in.target = NMOT_NONE;
        in.mask = 0u;
        CHECK_EQ(pass(&r, &in, t0 + 1u).err, NMOT_ERR_NONE);
        CHECK_EQ(pass(&r, &in, t0 + NMOT_MISS_MS).err, NMOT_ERR_NONE);
        CHECK(r.held);
        CHECK_EQ(r.mask, S3);
        nmot_run_t late = r;
        CHECK_EQ(pass(&late, &in, t0 + 1u + NMOT_MISS_MS).err, NMOT_ERR_AWAY);
        /* One error a run. */
        CHECK_EQ(pass(&late, &in, t0 + 9000u).err, NMOT_ERR_NONE);
        /* The node ARMED with its outputs not read: at once, before the
         * bench arms. */
        in.st = PAIR_LOCAL;
        CHECK_EQ(pass(&r, &in, t0 + NMOT_MISS_MS).err, NMOT_ERR_AWAY);
    }
    /* Read as others, the card still waiting: at once. */
    const nmot_target_t to[3] = { NMOT_NODE, NMOT_LOCAL, NMOT_BOTH };
    for (unsigned k = 0; k < 3u; ++k) {
        nmot_run_t r;
        nmot_run_init(&r);
        nmot_run_take(&r, S3, false);
        nmot_run_in_t in = good(PAIR_CARD);
        in.target = to[k];
        in.mask = S5;
        CHECK_EQ(pass(&r, &in, 1u).err, NMOT_ERR_AWAY);
    }
}

TEST_CASE(armed_without_a_page_of_the_run_ends_within_1000ms)
{
    nmot_run_t r;
    nmot_run_init(&r);
    nmot_run_take(&r, S3, false);
    nmot_run_in_t in = good(PAIR_LOCAL);
    in.have = false;
    CHECK_EQ(pass(&r, &in, 100u).err, NMOT_ERR_NONE);
    in.st = PAIR_ARMED;
    in.armed = true;
    CHECK_EQ(pass(&r, &in, 100u + NMOT_FIRST_MS - 1u).err, NMOT_ERR_NONE);
    /* Counted from the node's ARMED, not from the bench's. */
    CHECK_EQ(pass(&r, &in, 100u + NMOT_FIRST_MS).err, NMOT_ERR_GAP);
    /* A page of the run shows that the node follows: a snapshot that goes
     * stale after it ends nothing, the page's gaps do. */
    nmot_run_init(&r);
    nmot_run_take(&r, S3, false);
    in = good(PAIR_ARMED);
    CHECK_EQ(pass(&r, &in, 5000u).err, NMOT_ERR_NONE);   /* 0 asked */
    in.target = NMOT_NONE;
    in.mask = 0u;
    in.thr = 4000u;
    const nmot_run_out_t o = pass(&r, &in, 5100u);
    CHECK_EQ(o.err, NMOT_ERR_NONE);
    CHECK(o.drives);
    CHECK_EQ(o.thr, 4000u);
    in.have = false;
    CHECK_EQ(pass(&r, &in, 5100u + NMOT_GAP_MS).err, NMOT_ERR_GAP);
}

TEST_CASE(the_throttle_goes_as_0_from_the_node_s_armed_and_counts_from_both)
{
    nmot_run_t r;
    nmot_run_init(&r);
    nmot_run_in_t in = good(PAIR_ARMED);
    in.thr = 5000u;
    CHECK(!pass(&r, &in, 0u).drives);           /* no ARM taken */
    nmot_run_take(&r, S3, true);
    CHECK(r.entry);
    in.st = PAIR_CARD;
    CHECK(!pass(&r, &in, 0u).drives);           /* the node is SAFE */
    in.st = PAIR_LOCAL;
    nmot_run_out_t o = pass(&r, &in, 1u);
    CHECK(o.drives);
    CHECK_EQ(o.thr, 0u);
    in.st = PAIR_POWER;
    CHECK_EQ(pass(&r, &in, 2u).thr, 0u);
    in.st = PAIR_ARMED;
    in.armed = false;
    CHECK_EQ(pass(&r, &in, 3u).thr, 0u);
    in.armed = true;
    CHECK_EQ(pass(&r, &in, 4u).thr, 5000u);
    /* A stop or a DISARM on its way: none. */
    in.may = false;
    o = pass(&r, &in, 5u);
    CHECK(!o.drives);
    CHECK_EQ(o.thr, 0u);
    /* A second ARM changes nothing of the run held; the pair's end frees. */
    nmot_run_take(&r, S5, false);
    CHECK_EQ(r.mask, S3);
    in.st = PAIR_IDLE;
    CHECK(!pass(&r, &in, 6u).drives);
    CHECK(!r.held);
    nmot_run_take(&r, S5, false);
    CHECK_EQ(r.mask, S5);
    nmot_run_out_t none;
    nmot_run_step(NULL, &in, 0u, &none);
    CHECK(!none.drives);
    nmot_run_init(NULL);
    nmot_run_take(NULL, S3, false);
}

TEST_CASE(the_bond_and_a_refused_throttle_end_the_run_from_the_arm_on)
{
    nmot_run_t r;
    nmot_run_init(&r);
    nmot_run_take(&r, S3, false);
    nmot_run_in_t in = good(PAIR_CARD);
    CHECK_EQ(pass(&r, &in, 0u).err, NMOT_ERR_NONE);
    in.bonded = false;
    CHECK_EQ(pass(&r, &in, 1u).err, NMOT_ERR_BONDED);
    /* Refusals of runs before this one are none of its own. */
    nmot_run_init(&r);
    nmot_run_take(&r, S3, false);
    in = good(PAIR_LOCAL);
    in.refusals = 7u;
    CHECK_EQ(pass(&r, &in, 0u).err, NMOT_ERR_NONE);
    in.refusals = 8u;
    CHECK_EQ(pass(&r, &in, 1u).err, NMOT_ERR_THR);
}

TEST_CASE(a_throttle_that_waits_for_0_is_told_once)
{
    nmot_run_t r;
    nmot_run_init(&r);
    nmot_run_take(&r, S3, false);
    nmot_run_in_t in = good(PAIR_ARMED);
    in.waits = true;
    CHECK(!pass(&r, &in, 0u).to_zero);          /* 0 asked already */
    in.thr = 3000u;
    CHECK(pass(&r, &in, 1u).to_zero);
    CHECK(!pass(&r, &in, 2u).to_zero);
    CHECK_EQ(nmot_zero_text(&r), TX_NMOT_TO_ZERO);
    r.entry = true;                             /* no slider there */
    CHECK_EQ(nmot_zero_text(&r), TX_NMOT_STICK_0);
    CHECK_EQ(nmot_zero_text(NULL), TX_NMOT_TO_ZERO);
}

/** @brief A frame for nmot_off_step(): the motor on S3, the outputs read.
 *  @param o the state  @param offs the count  @param rail the rail reads on
 *  @param on the ports that do  @param at the clock */
static bool off_at(nmot_off_t *o, uint32_t offs, bool rail, uint16_t on,
                   uint32_t at)
{
    const nmot_off_in_t in = { offs, rail, on, S3, true, false };
    return nmot_off_step(o, &in, at);
}

/* An OFF pressed on the node counts for the motor when the rail reads off or
 * its own output goes off, up to 500ms before or after the count. */
TEST_CASE(an_off_there_counts_when_it_covers_the_motor)
{
    for (unsigned k = 0u; k < 7u; ++k) {
        nmot_off_t o;
        memset(&o, 0, sizeof(o));
        const uint32_t t = 0xFFFFFF00u;         /* across the clock's wrap */
        const uint16_t on = k == 5u ? S1 : S3 | S1;
        CHECK(!off_at(&o, 7u, true, on, t));
        const bool rail = k != 0u;
        uint16_t after = k == 1u || k == 6u ? (uint16_t)S1 : on;
        if (k == 2u) {                          /* another port's OFF */
            after = S3;
        }
        if (k == 6u) {                          /* the state 600ms before */
            (void)off_at(&o, 7u, true, after, t + 100u);
        }
        bool hit = off_at(&o, k == 4u ? 7u : 8u, rail, after, t + 700u);
        if (k == 3u) {                          /* the state 100ms later */
            CHECK(!hit);
            hit = off_at(&o, 8u, true, S1, t + 800u);
        }
        const bool want = k == 0u || k == 1u || k == 3u;
        CHECK_EQ(hit, want);
        CHECK_EQ(o.hits, want ? 1u : 0u);
        if (want) {
            const uint32_t at = t + (k == 3u ? 800u : 700u);
            CHECK(off_at(&o, 8u, true, S3, at + 2499u));
            CHECK(!off_at(&o, 8u, true, S3, at + 2500u));
            CHECK_EQ(o.hits, 1u);
        }
    }
}

/* A press the panel cannot place is the motor's: its port tripped long before
 * with the throttle up, or the outputs not read, a run held or not.  With the
 * throttle at 0 a tripped port says nothing, nor does a node without a
 * motor. */
TEST_CASE(an_off_there_that_cannot_be_placed_is_the_motors)
{
    for (unsigned k = 0u; k < 6u; ++k) {
        nmot_off_t o;
        memset(&o, 0, sizeof(o));
        nmot_off_in_t in = { 7u, true, S3 | S1, S3, true, true };
        CHECK(!nmot_off_step(&o, &in, 0u));
        if (k < 2u) {
            in.port_on = S1;                    /* tripped */
            CHECK(!nmot_off_step(&o, &in, 100u));
        }
        in.up = k == 0u;
        in.known = k != 2u && k != 3u;
        in.mask = k == 3u || k == 4u ? 0u : S3;
        CHECK(!nmot_off_step(&o, &in, 5000u));  /* no press */
        in.offs = 8u;
        const bool want = k == 0u || k == 2u || k == 3u;
        CHECK_EQ(nmot_off_step(&o, &in, 5100u), want);
        CHECK_EQ(o.hits, want ? 1u : 0u);
    }
}

/* 0 from an OFF there to the next ARM, and the band says why: at the OFF
 * under a throttle and each time it is asked again. */
TEST_CASE(an_off_there_keeps_the_throttle_at_0_until_the_next_arm)
{
    nmot_run_t r;
    nmot_run_init(&r);
    nmot_run_take(&r, S3, false);
    nmot_run_in_t in = good(PAIR_ARMED);
    in.offs = 5u;                               /* long before the run */
    (void)pass(&r, &in, 0u);
    in.thr = 4000u;
    CHECK_EQ(pass(&r, &in, 1u).thr, 4000u);
    in.offs = 6u;
    in.off_new = true;
    nmot_run_out_t o = pass(&r, &in, 2u);
    CHECK_EQ(o.thr, 0u);
    CHECK(o.to_zero && o.drives);
    CHECK_EQ(o.err, NMOT_ERR_NONE);
    CHECK_EQ(nmot_zero_text(&r), TX_NMOT_OFF);
    in.off_new = false;
    CHECK(!pass(&r, &in, 3u).to_zero);
    in.thr = 0u;
    CHECK(!pass(&r, &in, 4u).to_zero);
    in.thr = 100u;
    o = pass(&r, &in, 5u);
    CHECK(o.to_zero);
    CHECK_EQ(o.thr, 0u);
    /* A new ARM frees it, but one within 2500ms: the node keeps 0. */
    for (unsigned soon = 0u; soon < 2u; ++soon) {
        nmot_run_init(&r);
        nmot_run_take(&r, S3, false);
        in = good(PAIR_ARMED);
        in.offs = 6u;
        in.off_new = soon != 0u;
        (void)pass(&r, &in, 10u);
        in.off_new = false;
        in.thr = 4000u;
        CHECK_EQ(pass(&r, &in, 11u).thr, soon != 0u ? 0u : 4000u);
    }
}

/*
 * The slider at 100% before the run's first page: the motor stays at 0,
 * and the page alone does not start it; 0 asked after it does.
 */
TEST_CASE(no_throttle_goes_before_the_first_page_and_a_0_after_it)
{
    for (unsigned entry = 0u; entry < 2u; ++entry) {
        nmot_run_t r;
        nmot_run_init(&r);
        nmot_run_take(&r, S3, entry != 0u);
        nmot_run_in_t in = good(PAIR_LOCAL);
        in.have = false;
        CHECK_EQ(pass(&r, &in, 0u).thr, 0u);    /* 0 asked, no page */
        in.st = PAIR_ARMED;
        in.armed = true;
        in.thr = 10000u;
        nmot_run_out_t o = pass(&r, &in, 810u);
        CHECK(o.drives);
        /* ESC STICK's stick position waits for no page. */
        CHECK_EQ(o.thr, entry != 0u ? 10000u : 0u);
        CHECK_EQ(o.to_zero, entry == 0u);
        in.have = true;
        CHECK_EQ(pass(&r, &in, 820u).thr, entry != 0u ? 10000u : 0u);
        in.thr = 0u;
        CHECK_EQ(pass(&r, &in, 830u).thr, 0u);
        in.thr = 10000u;
        o = pass(&r, &in, 840u);
        CHECK_EQ(o.thr, 10000u);
        CHECK(!o.to_zero);
    }
}

/*
 * The limits the cases above step across, pinned to their ms values: a
 * case written in the names alone moves along with a changed figure.
 */
TEST_CASE(every_limit_holds_its_figure_in_ms)
{
    CHECK_EQ(NMOT_READING_MS, 100u);
    CHECK_EQ(NMOT_PAGE_STALE_MS, 200u);
    CHECK_EQ(NMOT_TELEM_STALE_MS, 2000u);
    CHECK_EQ(NMOT_FIRST_MS, 1000u);
    CHECK_EQ(NMOT_MISS_MS, 1500u);
    CHECK_EQ(NMOT_OFF_SEEN_MS, 500u);
    CHECK_EQ(NMOT_OFF_MS, 2500u);
    CHECK_EQ(NMOT_GAP_MS, 300u);
    CHECK_EQ(NMOT_LATE_WINDOW_MS, 10000u);
    CHECK_EQ(NMOT_POLES_RETRY_MS, 1000u);
    CHECK_EQ(NMOT_BOOT_READ_MS, 500u);
    CHECK_EQ(NMOT_BOOT_SLACK_MS, 500u);
    CHECK_EQ(NMOT_BOOT_FRESH_MS, 1000u);
}

/* The node's page marked backwards: no current for the bench, and still an
 * INA228 that answers, for ARM and the dropout rule. */
TEST_CASE(a_node_s_current_backwards_is_no_reading_and_no_dropout)
{
    bench_state_t b;
    uint16_t r[LINK_BN_COUNT];
    node_page(r);
    r[LINK_BN_CURRENT_CA] = 0u;
    r[LINK_BN_POWER_W] = 0u;
    r[LINK_BN_FLAGS] |= LINK_BN_CURRENT_REV;
    CHECK(nmot_ina228(r[LINK_BN_FLAGS]));
    bench_local(&b);
    nmot_bench(&b, r, 0u, true);
    CHECK((b.flags & LINK_BN_CURRENT_OK) == 0u);
    CHECK((b.flags & LINK_BN_VOLTAGE_OK) != 0u);
    CHECK(bench_state_current_rev(&b));
    /* A page too old, and no clip bit, take it off again. */
    nmot_clip(&b, true, false, false, 0u);
    CHECK(!bench_state_current_rev(&b));
    nmot_bench(&b, r, NMOT_PAGE_STALE_MS, true);
    CHECK(!bench_state_current_rev(&b));
    /* SOURCE WIRED: the bench's own word stands. */
    bench_local(&b);
    nmot_bench(&b, r, 0u, false);
    CHECK(!bench_state_current_rev(&b));
}

int main(void)
{
    RUN(every_limit_holds_its_figure_in_ms);
    RUN(the_node_mask_is_the_node_s_own_reading_of_the_pages);
    RUN(the_mask_is_not_known_without_every_page_or_a_node_board);
    RUN(the_motors_of_one_run_are_on_one_board);
    RUN(an_arm_goes_where_the_screen_showed_the_motors_or_nowhere);
    RUN(arm_is_refused_in_order_and_taken_at_the_limits);
    RUN(the_bond_s_end_in_an_armed_run_is_one_error);
    RUN(a_run_on_the_node_arms_the_node_for_its_throttle_then_the_bench);
    RUN(ina228_source_servo_node_changes_on_a_safe_bench_only);
    RUN(the_pole_count_goes_to_the_node_per_link_and_change_and_again_at_1000ms);
    RUN(every_throttle_channel_of_the_node_holds_idle_and_full_or_no_arm);
    RUN(an_uptime_500ms_behind_is_no_restart_and_501ms_is);
    RUN(the_node_s_speed_and_temperature_replace_the_bench_s);
    RUN(source_servo_node_takes_the_node_s_voltage_current_and_power);
    RUN(clipped_is_the_node_ina228_s_with_source_servo_node);
    RUN(a_gap_of_299ms_rides_and_300ms_is_one_error);
    RUN(a_second_late_gap_within_9999ms_is_an_error_and_at_10000ms_rides);
    RUN(the_first_page_comes_within_999ms_of_armed_or_the_run_ends);
    RUN(a_node_gone_between_the_arm_and_armed_ends_the_run);
    RUN(armed_without_a_page_of_the_run_ends_within_1000ms);
    RUN(the_throttle_goes_as_0_from_the_node_s_armed_and_counts_from_both);
    RUN(the_bond_and_a_refused_throttle_end_the_run_from_the_arm_on);
    RUN(a_throttle_that_waits_for_0_is_told_once);
    RUN(an_off_there_counts_when_it_covers_the_motor);
    RUN(an_off_there_that_cannot_be_placed_is_the_motors);
    RUN(an_off_there_keeps_the_throttle_at_0_until_the_next_arm);
    RUN(no_throttle_goes_before_the_first_page_and_a_0_after_it);
    RUN(a_node_s_current_backwards_is_no_reading_and_no_dropout);
    return test_summary("node_motor");
}
