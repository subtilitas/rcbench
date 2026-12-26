/*
 * The SERVO screen's commands for a servo node port through the panel's own
 * code (firmware/panel/main/panel_snode.c): routed by the frame task, taken
 * by the `blec` task's half, into a session on the scripted node.  The
 * target moves between the press and the taking, or does not.
 *
 * Cases:
 * - an_arm_with_the_target_unchanged_asks_the_node_at_once
 * - an_arm_whose_target_moved_asks_no_card_and_says_so
 * - an_arm_for_the_bench_is_not_the_nodes
 * - a_position_whose_target_moved_moves_nothing
 * - a_sweep_whose_target_moved_holds_and_the_screen_is_told
 * - a_disarm_reaches_the_node_whatever_the_target_is
 * - a_disarm_in_the_same_pass_wins_over_an_arm
 * - a_disarm_between_the_taking_and_the_frame_reaches_the_node
 * - a_release_goes_to_the_port_it_was_pressed_for
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "greatest.h"

#include "panel_rio.h"
#include "panel_rio_prog.h"
#include "panel_snode.h"
#include "panel_srv.h"
#include "port_ref.h"
#include "servo_node_runs.h"
#include "servo_node_target.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_text.h"
/* Behind the panel's headers: its state is named `g`, as arguments there. */
#include "snl_rig.h"

/* ------------------------------------------- the panel around the module */

/* panel_touch.h declares these; the rig has a name of its own in there (s_arm).
 * NOLINTBEGIN(misc-use-internal-linkage) */
atomic_uint s_loss_gen;
atomic_uint s_pump_notice;
atomic_uint s_pumps;

int64_t esp_timer_get_time(void) { return (int64_t)g.now * 1000; }
/* NOLINTEND(misc-use-internal-linkage) */
uint32_t panel_srv_stop_seq(void) { return 0u; }
bool panel_srv_test_watched(void) { return false; }
void panel_rio_snapshot(rio_snap_t *out) { memset(out, 0, sizeof *out); }
void panel_rio_prog_pulse(const rio_pulse_ask_t *ask) { (void)ask; }
/* Runs in the `blec` task's poll between an order taken and the session
 * published: where the frame task can preempt it. */
static void (*g_between)(void);
uint8_t panel_rio_prog_pulse_state(uint32_t *seq)
{
    void (*const f)(void) = g_between;
    g_between = NULL;
    if (f != NULL) {
        f();
    }
    *seq = 0u;
    return 0u;
}

static uint32_t    g_refused;       /* the last ARM stamp the screen was told */
static unsigned    g_drives_refused;
static const char *g_alert;

/* The names are the linker's (ld, --wrap=symbol), and it needs them external.
 * NOLINTBEGIN(bugprone-reserved-identifier,misc-use-internal-linkage) */
void __wrap_servo_screen_arm_refused(uint32_t ask);
snd_why_t __wrap_servo_node_runs_chan(unsigned k, snd_chan_t *out);
void __wrap_servo_screen_sweep_refused(void);
void __wrap_servo_screen_drive_refused(void);
void __wrap_servo_screen_node_frame(void);
void __wrap_ui_router_set_alert(const char *text);

/* Every node port is a servo of 1000 to 2000us. */
snd_why_t __wrap_servo_node_runs_chan(unsigned k, snd_chan_t *out)
{
    (void)k;
    memset(out, 0, sizeof *out);
    out->min_us = 1000u;
    out->max_us = 2000u;
    return SND_OK;
}
void __wrap_servo_screen_arm_refused(uint32_t ask) { g_refused = ask; }
void __wrap_servo_screen_sweep_refused(void) { }
void __wrap_servo_screen_drive_refused(void) { ++g_drives_refused; }
void __wrap_servo_screen_node_frame(void) { }
void __wrap_ui_router_set_alert(const char *text) { g_alert = text; }
/* NOLINTEND(bugprone-reserved-identifier,misc-use-internal-linkage) */

/* ------------------------------------------------------------- the driver */

/* SERVO's target: node port S@p k, or an output of the bench below 0. */
static void target_node(unsigned k)
{
    settings_set(SET_SERVO_TARGET, (float)(PORT_REF_TARGET_NODE_FIRST + (int)k - 1));
}

/* @p ms of the node's link with the module's poll after each, and a frame
 * of the screen every 20ms; the touch queue is drained every 5ms. */
static void pass(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; ++t) {
        if (g.now % 100u == 0u) {
            frame(&g, s_arm, 0u, s_ports);
        }
        run(&g, 1u);
        if (g.now % 5u == 0u) {
            atomic_fetch_add(&s_pumps, 1u);
        }
        panel_snode_blec(&g.c, g.now);
        if (g.now % 20u == 0u) {
            panel_snode_frame();
        }
    }
}

/* A command of @p kind, pressed for SERVO's target as it is now. */
static servo_cmd_t pressed(servo_cmd_kind_t kind)
{
    static uint32_t ask = 100u;
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = kind;
    c.value_us = 1700u;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.ask = ++ask;
    c.at = servo_order_now(4u);
    return c;
}

static bool route(const servo_cmd_t *c)
{
    return panel_snode_route(c, atomic_load(&s_loss_gen), 0u, 0u);
}

/* The node's writes of @p op since @p from. */
static unsigned ops(unsigned from, uint8_t op)
{
    unsigned n = 0u;
    for (unsigned i = from; i < g.nw && i < AR_WRITES; ++i) {
        n += g.w[i].op == op ? 1u : 0u;
    }
    return n;
}

/* The node up and SAFE, S3 the target, the module idle. */
static void bench(void)
{
    settings_init();
    up();
    target_node(3u);
    const servo_cmd_t off = pressed(SERVO_CMD_DISARM);
    (void)route(&off);
    s_arm = RCNODE_SRV_SAFE;
    pass(400u);
    CHECK(!panel_snode_watched());
    g_refused = 0u;
    g_drives_refused = 0u;
    g_alert = NULL;
    g.nw = 0u;
}

/* ARM on S3, its card confirmed. */
static void armed(void)
{
    bench();
    const servo_cmd_t c = pressed(SERVO_CMD_ARM);
    CHECK(route(&c));
    pass(150u);
    CHECK_EQ(ops(0u, RCNODE_OP_SRV_ARM), 1u);
    s_arm = RCNODE_SRV_ARM_ASK;
    pass(200u);
    s_arm = RCNODE_SRV_ARMED;
    pass(150u);
    CHECK(panel_snode_armed(false));
}

/* ------------------------------------------------------------------ cases */

TEST_CASE(an_arm_with_the_target_unchanged_asks_the_node_at_once)
{
    armed();
    CHECK_EQ(g_refused, 0u);
    CHECK(g_alert == NULL);
    CHECK(panel_snode_watched());
    /* A position and a node whose board is not in the stamp: both go. */
    servo_cmd_t c = pressed(SERVO_CMD_POSITION);
    c.at.board = 0u;
    g.nw = 0u;
    CHECK(route(&c));
    pass(60u);
    CHECK(last_cmd() != NULL);
    CHECK_EQ(last_cmd() != NULL ? last_cmd()->cmd[2] : 0u, 700u);
    CHECK(g_alert == NULL);
}

/* Another node port, an output of the bench, and the same port on another
 * node's board: nothing is asked of the node, the screen reads SAFE again
 * and the band names the way out. */
TEST_CASE(an_arm_whose_target_moved_asks_no_card_and_says_so)
{
    for (unsigned way = 0u; way < 3u; ++way) {
        bench();
        servo_cmd_t c = pressed(SERVO_CMD_ARM);
        if (way == 2u) {
            c.at.board = 5u;
        }
        CHECK(route(&c));
        if (way == 0u) {
            target_node(4u);
        } else if (way == 1u) {
            settings_set(SET_SERVO_TARGET, (float)0);
        }
        pass(200u);
        CHECK_EQ(ops(0u, RCNODE_OP_SRV_ARM), 0u);
        CHECK_EQ(g_refused, c.ask);
        CHECK(g_alert != NULL && strcmp(g_alert, TR(ORDER_MOVED)) == 0);
        CHECK(!panel_snode_watched());
    }
}

/* Pressed for the bench, the target a node port by the time the frame hands
 * it on: the control task's, which judges it. */
TEST_CASE(an_arm_for_the_bench_is_not_the_nodes)
{
    bench();
    settings_set(SET_SERVO_TARGET, (float)1);
    const servo_cmd_t c = pressed(SERVO_CMD_ARM);
    target_node(3u);
    CHECK(!route(&c));
    pass(100u);
    CHECK_EQ(ops(0u, RCNODE_OP_SRV_ARM), 0u);
}

TEST_CASE(a_position_whose_target_moved_moves_nothing)
{
    armed();
    servo_cmd_t c = pressed(SERVO_CMD_POSITION);
    CHECK(route(&c));
    pass(60u);
    CHECK(last_cmd() != NULL);
    c.value_us = 1200u;
    CHECK(route(&c));
    target_node(4u);
    g.nw = 0u;
    pass(60u);
    for (unsigned i = 0u; i < g.nw; ++i) {
        CHECK(g.w[i].op != RCNODE_OP_SRV_CMD || g.w[i].cmd[2] != 200u);
    }
    CHECK(g_alert != NULL);
}

TEST_CASE(a_sweep_whose_target_moved_holds_and_the_screen_is_told)
{
    armed();
    servo_cmd_t c = sine_cmd(1000u, 7u);
    c.at = servo_order_now(4u);
    CHECK(route(&c));
    pass(300u);
    CHECK_EQ(g_drives_refused, 0u);
    CHECK(distinct_cmds(0u) > 3u);          /* it runs */
    c.start_seq = 8u;
    CHECK(route(&c));
    target_node(4u);
    pass(40u);
    CHECK_EQ(g_drives_refused, 1u);
    CHECK(g_alert != NULL);
    g.nw = 0u;
    pass(300u);
    CHECK(distinct_cmds(0u) <= 1u);         /* it stands */
}

/* A settings backup answered late takes the target off the node while its
 * run is ARMED: the DISARM ends that run, and goes to the bench too. */
TEST_CASE(a_disarm_reaches_the_node_whatever_the_target_is)
{
    for (int to = 0; to <= PORT_REF_TARGET_NODE_LAST; ++to) {
        armed();
        settings_set(SET_SERVO_TARGET, (float)to);
        const servo_cmd_t c = pressed(SERVO_CMD_DISARM);
        CHECK(!route(&c));
        g.nw = 0u;
        pass(20u);
        CHECK(ops(0u, RCNODE_OP_SRV_SAFE) > 0u);
        CHECK(g_alert == NULL);
        s_arm = RCNODE_SRV_SAFE;
        pass(300u);
        CHECK(!panel_snode_watched());
    }
    /* No run and a target of the bench: nothing for the node. */
    settings_set(SET_SERVO_TARGET, (float)0);
    const servo_cmd_t c = pressed(SERVO_CMD_DISARM);
    CHECK(!route(&c));
    CHECK(!panel_snode_watched());
}

/* The ARM is still in the ring, its target moved, as the DISARM comes. */
TEST_CASE(a_disarm_in_the_same_pass_wins_over_an_arm)
{
    for (unsigned moved = 0u; moved < 2u; ++moved) {
        bench();
        const servo_cmd_t c = pressed(SERVO_CMD_ARM);
        CHECK(route(&c));
        if (moved != 0u) {
            settings_set(SET_SERVO_TARGET, (float)0);
        }
        const servo_cmd_t off = pressed(SERVO_CMD_DISARM);
        CHECK(!route(&off));
        pass(200u);
        CHECK_EQ(ops(0u, RCNODE_OP_SRV_ARM), 0u);
        CHECK_EQ(g_refused, c.ask);
        CHECK(!panel_snode_watched());
    }
}

/* The target moves off the node and DISARM is pressed. */
static void off_and_disarm(void)
{
    settings_set(SET_SERVO_TARGET, 0.0f);
    const servo_cmd_t off = pressed(SERVO_CMD_DISARM);
    CHECK(!route(&off));
}

/* The ARM is off the ring and the session not published yet. */
TEST_CASE(a_disarm_between_the_taking_and_the_frame_reaches_the_node)
{
    bench();
    const servo_cmd_t c = pressed(SERVO_CMD_ARM);
    CHECK(route(&c));
    atomic_fetch_add(&s_pumps, 2u);     /* the touch queue was drained */
    g_between = off_and_disarm;
    panel_snode_blec(&g.c, g.now);
    CHECK(g_between == NULL);
    pass(300u);
    CHECK(!panel_snode_watched());
    CHECK(ops(0u, RCNODE_OP_SRV_SAFE) > 0u || ops(0u, RCNODE_OP_SRV_ARM) == 0u);
}

TEST_CASE(a_release_goes_to_the_port_it_was_pressed_for)
{
    armed();
    servo_cmd_t c = sine_cmd(1000u, 9u);
    c.at = servo_order_now(4u);
    CHECK(route(&c));
    pass(200u);
    const servo_cmd_t rel = pressed(SERVO_CMD_RELEASE);
    target_node(4u);
    CHECK(route(&rel));
    pass(40u);
    CHECK(g_alert == NULL);
    g.nw = 0u;
    pass(300u);
    CHECK(distinct_cmds(0u) <= 1u);         /* the curve ended */
}

/* ARMED on S3 with a sweep that runs. */
static void sweeping(void)
{
    armed();
    servo_cmd_t c = sine_cmd(1000u, 21u);
    c.at = servo_order_now(4u);
    CHECK(route(&c));
    g.nw = 0u;
    pass(300u);
    CHECK(distinct_cmds(0u) > 3u);
    CHECK(g_alert == NULL);
    CHECK_EQ(g_drives_refused, 0u);
}

/* The node's output stands: @p ms later the writes name one value. */
static void stands(void)
{
    pass(40u);
    g.nw = 0u;
    pass(300u);
    CHECK(distinct_cmds(0u) <= 1u);
}

/* The target moves with S3 ARMED: the screen reads ARMED on every target,
 * and a HOLD and a RELEASE pressed then reach S3. */
TEST_CASE(an_armed_session_is_shown_and_stopped_on_every_target)
{
    static const servo_cmd_kind_t k_stops[] = { SERVO_CMD_HOLD,
                                                SERVO_CMD_RELEASE };
    for (int to = 0; to <= PORT_REF_TARGET_NODE_LAST; ++to) {
        for (unsigned i = 0u; i < 2u; ++i) {
            sweeping();
            settings_set(SET_SERVO_TARGET, (float)to);
            CHECK(panel_snode_armed(false));
            const servo_cmd_t c = pressed(k_stops[i]);
            /* Pressed for the bench, it stops the bench as well. */
            CHECK_EQ(route(&c), to >= PORT_REF_TARGET_NODE_FIRST);
            stands();
            CHECK(g_alert == NULL);
            CHECK(panel_snode_armed(false));
        }
    }
}

/* A drive for the new target with S3 ARMED: S3 stands, nothing is driven on
 * the bench or on the other port, and the band says to DISARM. */
TEST_CASE(a_drive_for_another_target_stops_the_armed_ports_sweep)
{
    for (int to = 0; to <= PORT_REF_TARGET_NODE_LAST; ++to) {
        if (to == PORT_REF_TARGET_NODE_FIRST + 2) {
            continue;                               /* S3 itself */
        }
        sweeping();
        settings_set(SET_SERVO_TARGET, (float)to);
        const servo_cmd_t c = pressed(SERVO_CMD_POSITION);
        CHECK(route(&c));                           /* not the bench's */
        stands();
        CHECK_EQ(g_drives_refused, 1u);
        CHECK(g_alert != NULL
              && strcmp(g_alert, TR(ORDER_OTHER_PORT)) == 0);
    }
}

/* A position and a CENTER pressed for S3, the target moved before the
 * taking: the sweep they would have ended stands. */
TEST_CASE(a_refused_position_or_center_stops_the_sweep)
{
    static const servo_cmd_kind_t k_drives[] = { SERVO_CMD_POSITION,
                                                 SERVO_CMD_CENTER };
    for (unsigned i = 0u; i < 2u; ++i) {
        sweeping();
        const servo_cmd_t c = pressed(k_drives[i]);
        CHECK(route(&c));
        target_node(4u);
        stands();
        CHECK_EQ(g_drives_refused, 1u);
        CHECK(g_alert != NULL && strcmp(g_alert, TR(ORDER_MOVED)) == 0);
    }
}

/* An ARM waits in the ring for the touch queue; the target is off the node
 * for the DISARM alone and back on it for the taking. */
TEST_CASE(a_disarm_behind_an_arm_in_the_ring_reaches_the_node)
{
    bench();
    const servo_cmd_t c = pressed(SERVO_CMD_ARM);
    CHECK(route(&c));
    off_and_disarm();
    target_node(3u);
    pass(200u);
    CHECK_EQ(ops(0u, RCNODE_OP_SRV_ARM), 0u);
    CHECK_EQ(g_refused, c.ask);
}

static bool g_watched;
static void look(void) { g_watched = panel_snode_watched(); }

/* Taken off the ring and not published: a load is refused then too. */
TEST_CASE(an_arm_just_taken_is_watched)
{
    bench();
    const servo_cmd_t c = pressed(SERVO_CMD_ARM);
    CHECK(route(&c));
    atomic_fetch_add(&s_pumps, 2u);
    g_watched = false;
    g_between = look;
    panel_snode_blec(&g.c, g.now);
    CHECK(g_watched);
}

int main(void)
{
    RUN(an_arm_with_the_target_unchanged_asks_the_node_at_once);
    RUN(an_arm_whose_target_moved_asks_no_card_and_says_so);
    RUN(an_arm_for_the_bench_is_not_the_nodes);
    RUN(a_position_whose_target_moved_moves_nothing);
    RUN(a_sweep_whose_target_moved_holds_and_the_screen_is_told);
    RUN(a_disarm_reaches_the_node_whatever_the_target_is);
    RUN(a_disarm_in_the_same_pass_wins_over_an_arm);
    RUN(a_disarm_between_the_taking_and_the_frame_reaches_the_node);
    RUN(a_release_goes_to_the_port_it_was_pressed_for);
    RUN(an_armed_session_is_shown_and_stopped_on_every_target);
    RUN(a_drive_for_another_target_stops_the_armed_ports_sweep);
    RUN(a_refused_position_or_center_stops_the_sweep);
    RUN(a_disarm_behind_an_arm_in_the_ring_reaches_the_node);
    RUN(an_arm_just_taken_is_watched);
    return test_summary("panel_snode");
}
