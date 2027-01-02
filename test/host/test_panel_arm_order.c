/**
 * @file
 * @brief The control task's drain (firmware/panel/main/panel_arm.c, the panel's
 *         own code) and the target a SERVO command was pressed for: the queue,
 *         the judge and what reaches servo_link_apply(), here a count of its
 *         calls.
 *
 * Cases:
 * - a_command_with_the_target_unchanged_is_carried_out_in_the_same_pass
 * - a_command_whose_target_moved_drives_nothing_and_says_so
 * - a_target_that_moves_during_the_pump_refuses_the_arm
 * - what_lets_go_is_carried_out_whatever_the_target_is
 * - a_stop_after_the_press_refuses_without_the_targets_word
 * - the_receivers_bank_names_no_target
 * - an_order_is_judged_by_a_target_no_older_than_itself
 * - a_binding_write_takes_the_receiver_map_back_first
 * - a_binding_written_ends_an_arm_of_the_pass_through_alone
 * - a_throttle_over_the_limit_is_held_and_a_sticks_is_not
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "greatest.h"

#include "arming.h"
#include "bind_link.h"
#include "bench_state.h"
#include "control_aim.h"
#include "esp_timer.h"
#include "freertos/queue.h"
#include "link_pages_prog.h"
#include "link_port.h"
#include "panel.h"
#include "panel_arm.h"
#include "panel_arm_stub.h"
#include "panel_bench.h"
#include "panel_cmd.h"
#include "panel_control.h"
#include "panel_control_settings.h"
#include "panel_link.h"
#include "panel_outputs.h"
#include "panel_services.h"
#include "panel_throttle.h"
#include "port_ref.h"
#include "servo_node_target.h"
#include "settings.h"
#include "telemetry_sim.h"
#include "ui_text.h"

static uint32_t g_told_at;  /* the count as the binding is written */
static unsigned g_wrote;

const link_port_t k_port = { 0 };

static panel_cmd_t g_q[8];
static unsigned    g_n;
static unsigned    g_applied[SERVO_CMD_HOLD + 1];
static unsigned    g_held;      /* sweeps told to hold */
static int         g_move_to;   /* the target the pump finds, -1 none */

int64_t esp_timer_get_time(void) { return 5000000; }

BaseType_t xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    (void)q;
    (void)wait;
    if (g_n == 0u) {
        return pdFALSE;
    }
    memcpy(item, &g_q[0], sizeof g_q[0]);
    --g_n;
    memmove(&g_q[0], &g_q[1], g_n * sizeof g_q[0]);
    return pdTRUE;
}

void control_pump(void)
{
    if (g_move_to >= 0) {
        control_aim(g_move_to);
    }
}

/* The names are the linker's (ld, --wrap=symbol), and it needs them external.
 * NOLINTBEGIN(bugprone-reserved-identifier,misc-use-internal-linkage) */
void __wrap_servo_link_apply(servo_cmd_t c, bool link_up, uint32_t asked);
void __wrap_servo_link_apply(servo_cmd_t c, bool link_up, uint32_t asked)
{
    (void)link_up;
    (void)asked;
    ++g_applied[c.kind];
}
void __wrap_servo_link_hold_sweep(void);
void __wrap_servo_link_hold_sweep(void) { ++g_held; }
bind_write_t __wrap_bind_link_write(link_host_t *h, const link_port_t *port,
                                    uint16_t minor, const uint16_t *cfg,
                                    const uint16_t *slots, bind_rate_t *rate);
bind_write_t __wrap_bind_link_write(link_host_t *h, const link_port_t *port,
                                    uint16_t minor, const uint16_t *cfg,
                                    const uint16_t *slots, bind_rate_t *rate)
{
    (void)h;
    (void)port;
    (void)minor;
    (void)cfg;
    (void)slots;
    *rate = BIND_RATE_NOT_SENT;
    ++g_wrote;
    g_told_at = stub_rebounds;
    return BIND_NO_LINK;
}
/* NOLINTEND(bugprone-reserved-identifier,misc-use-internal-linkage) */

static bench_state_t g_bench;

static void bench(void)
{
    static telemetry_sim_t sim;
    settings_init();
    control_setup(&sim, &g_bench);
    g_n = 0u;
    g_held = 0u;
    g_move_to = -1;
    memset(g_applied, 0, sizeof g_applied);
    (void)drive_moved_take();
    s_snap.alert.pending = false;
}

/* A command of @p kind, pressed for SERVO's target as it is now. */
static servo_cmd_t press(servo_cmd_kind_t kind)
{
    static uint32_t ask = 40u;
    panel_cmd_t pc;
    memset(&pc, 0, sizeof pc);
    pc.kind = PANEL_CMD_SERVO;
    pc.servo.kind = kind;
    pc.servo.ask = ++ask;
    pc.servo.at = servo_order_now(0u);
    pc.stops = arming_stop_count(&s_arm);
    g_q[g_n++] = pc;
    return pc.servo;
}

/* The band's word for a moved target is posted. */
static bool said_moved(void)
{
    return s_snap.alert.pending
           && strcmp(s_snap.alert.text, TR(ORDER_MOVED)) == 0;
}

static const servo_cmd_kind_t k_drives[] = {
    SERVO_CMD_ARM, SERVO_CMD_POSITION, SERVO_CMD_CENTER, SERVO_CMD_SWEEP,
};
#define DRIVES (sizeof k_drives / sizeof k_drives[0])

TEST_CASE(a_command_with_the_target_unchanged_is_carried_out_in_the_same_pass)
{
    for (int t = 0; t <= (int)LINK_PG_PORTS_MAX; ++t) {
        for (unsigned i = 0u; i < DRIVES; ++i) {
            bench();
            control_aim(t);
            (void)press(k_drives[i]);
            drain_commands(false, &g_bench);
            CHECK_EQ(g_applied[k_drives[i]], 1u);
            CHECK(!s_snap.alert.pending);
            CHECK(!drive_moved_take());
            CHECK_EQ(g_held, 0u);
        }
    }
}

TEST_CASE(a_command_whose_target_moved_drives_nothing_and_says_so)
{
    /* Another port, the standard outputs, a servo node port. */
    static const int k_to[] = { 2, 0, PORT_REF_TARGET_NODE_FIRST };
    for (unsigned to = 0u; to < 3u; ++to) {
        for (unsigned i = 0u; i < DRIVES; ++i) {
            bench();
            control_aim(1);
            const servo_cmd_t c = press(k_drives[i]);
            control_aim(k_to[to]);
            drain_commands(false, &g_bench);
            CHECK_EQ(g_applied[k_drives[i]], 0u);
            CHECK(said_moved());
            CHECK_EQ(drive_moved_take(),
                     k_drives[i] != SERVO_CMD_ARM);
            /* What ran before it stands. */
            CHECK_EQ(g_held, k_drives[i] != SERVO_CMD_ARM ? 1u : 0u);
            CHECK_EQ(arming_refused_ask(&s_arm) == c.ask,
                     k_drives[i] == SERVO_CMD_ARM);
        }
    }
}

/* The render loop runs during the wait for the touch queue's drain. */
TEST_CASE(a_target_that_moves_during_the_pump_refuses_the_arm)
{
    bench();
    control_aim(1);
    const servo_cmd_t c = press(SERVO_CMD_ARM);
    g_move_to = 2;
    drain_commands(false, &g_bench);
    CHECK_EQ(g_applied[SERVO_CMD_ARM], 0u);
    CHECK_EQ(arming_refused_ask(&s_arm), c.ask);
    CHECK(said_moved());
}

/* The settings of the pass are taken at its top; the edit and the order come
 * after that, while the pass waits on the link.  The order is judged by the
 * target published before it was queued, whatever the pass goes by. */
TEST_CASE(an_order_is_judged_by_a_target_no_older_than_itself)
{
    for (unsigned i = 0u; i < DRIVES; ++i) {
        /* The edit, then the order for the new target: carried out. */
        bench();
        control_aim(1);
        control_settings_take();
        control_aim(2);
        (void)press(k_drives[i]);
        drain_commands(false, &g_bench);
        CHECK_EQ(control_settings()->servo_target, 1);
        CHECK_EQ(g_applied[k_drives[i]], 1u);
        CHECK(!s_snap.alert.pending);

        /* The order, then the edit: refused. */
        bench();
        control_aim(1);
        control_settings_take();
        (void)press(k_drives[i]);
        control_aim(2);
        drain_commands(false, &g_bench);
        CHECK_EQ(control_settings()->servo_target, 1);
        CHECK_EQ(g_applied[k_drives[i]], 0u);
        CHECK(said_moved());
    }
}

TEST_CASE(what_lets_go_is_carried_out_whatever_the_target_is)
{
    static const servo_cmd_kind_t k_off[] = {
        SERVO_CMD_DISARM, SERVO_CMD_RELEASE, SERVO_CMD_HOLD,
    };
    for (unsigned i = 0u; i < 3u; ++i) {
        for (int to = 0; to <= PORT_REF_TARGET_NODE_LAST; ++to) {
            bench();
            control_aim(1);
            (void)press(SERVO_CMD_POSITION);
            (void)press(k_off[i]);
            control_aim(to);
            drain_commands(false, &g_bench);
            CHECK_EQ(g_applied[k_off[i]], 1u);
            CHECK_EQ(g_applied[SERVO_CMD_POSITION], to == 1 ? 1u : 0u);
        }
    }
}

TEST_CASE(a_stop_after_the_press_refuses_without_the_targets_word)
{
    bench();
    control_aim(1);
    const servo_cmd_t c = press(SERVO_CMD_ARM);
    control_aim(2);
    arming_stop(&s_arm);
    drain_commands(false, &g_bench);
    CHECK_EQ(g_applied[SERVO_CMD_ARM], 0u);
    CHECK_EQ(arming_refused_ask(&s_arm), c.ask);
    CHECK(!s_snap.alert.pending);
}

TEST_CASE(the_receivers_bank_names_no_target)
{
    bench();
    control_aim(1);
    (void)press(SERVO_CMD_ARM);
    g_q[0].servo.bank = true;
    control_aim(2);
    drain_commands(false, &g_bench);
    CHECK_EQ(g_applied[SERVO_CMD_ARM], 1u);
    CHECK(!s_snap.alert.pending);
}

/* The same port on another pin: an OUTPUTS map written in between. */
TEST_CASE(a_port_bound_to_another_pin_since_is_moved)
{
    for (unsigned pin = 7u; pin <= 8u; ++pin) {
        bench();
        control_aim(1);
        s_prog_link.page = true;
        s_prog_link.known = true;
        s_prog_link.regs[LINK_PG_COUNT] = 1u;
        s_prog_link.regs[LINK_PG_REG(0u, LINK_PG_PIN)] = (uint16_t)pin;
        (void)press(SERVO_CMD_POSITION);
        g_q[0].servo.at.pin = 7u;
        drain_commands(false, &g_bench);
        CHECK_EQ(g_applied[SERVO_CMD_POSITION], pin == 7u ? 1u : 0u);
        CHECK_EQ(said_moved(), pin != 7u);
    }
}

/* An ARM of RECEIVER's was asked on the map of the binding before: the write
 * of another binding ends it, and leaves MOTOR's and SERVO's. */
TEST_CASE(a_binding_written_ends_an_arm_of_the_pass_through_alone)
{
    static const arming_owner_t k_owner[] = {
        ARMING_OWNER_MOTOR, ARMING_OWNER_SERVO, ARMING_OWNER_RECEIVER,
    };
    for (unsigned i = 0u; i < 3u; ++i) {
        panel_cmd_t pc;
        memset(&pc, 0, sizeof pc);
        bench();
        pc.kind = PANEL_CMD_OUTPUTS;
        outbind_init(&pc.bind);
        outbind_set_board(&pc.bind, OUTBIND_BOARD_RBMOD);
        s_board = OUTBIND_BOARD_RBMOD;
        s_bind_read = BIND_READ_OK;
        arming_request_arm_owner(&s_arm, 5000u,
                                 OUT_ROLE_BIT(OUT_ROLE_SURFACE), 77u,
                                 k_owner[i]);
        CHECK_EQ((int)arming_owner(&s_arm), (int)k_owner[i]);
        g_q[g_n++] = pc;
        drain_commands(true, &g_bench);
        CHECK_EQ((int)arming_owner(&s_arm),
                 k_owner[i] == ARMING_OWNER_RECEIVER ? (int)ARMING_OWNER_NONE
                                                     : (int)k_owner[i]);
    }
}

/* The receiver map is of the binding before as soon as another is written: the
 * control task says so before the write. */
TEST_CASE(a_binding_write_takes_the_receiver_map_back_first)
{
    panel_cmd_t pc;
    memset(&pc, 0, sizeof pc);
    bench();
    pc.kind = PANEL_CMD_OUTPUTS;
    outbind_init(&pc.bind);
    outbind_set_board(&pc.bind, OUTBIND_BOARD_RBMOD);
    s_board = OUTBIND_BOARD_RBMOD;
    s_bind_read = BIND_READ_OK;
    g_wrote = 0u;
    stub_rebounds = 0u;
    g_q[g_n++] = pc;
    drain_commands(true, &g_bench);
    CHECK_EQ(g_wrote, 1u);
    CHECK_EQ(g_told_at, 1u);
}

/* MOTOR & ESC's 64% and ESC STICK's 100% through the queue, with a BASELINE
 * run of 52%. */
TEST_CASE(a_throttle_over_the_limit_is_held_and_a_sticks_is_not)
{
    static const struct {
        float    pct;
        bool     whole;
        uint16_t sent;
    } k[] = { { 64.0f, false, 5200u }, { 100.0f, true, 10000u },
              { 40.0f, false, 4000u } };
    bench();
    control_settings_publish();
    control_settings_take();
    const rpm_limit_ref_t ref = { .seq = 1u, .throttle = 5200u,
                                  .rpm = 6380u };
    throttle_limit_reference(&ref);
    outputs_arm_roles(&s_out, OUT_ROLE_BIT(OUT_ROLE_THROTTLE), 5000u);
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        panel_cmd_t pc;
        memset(&pc, 0, sizeof pc);
        pc.kind = PANEL_CMD_MOTOR;
        pc.motor.kind = MOTOR_CMD_THROTTLE;
        pc.motor.value = k[i].pct;
        pc.motor.whole = k[i].whole;
        pc.stops = arming_stop_count(&s_arm);
        g_q[g_n++] = pc;
        drain_commands(false, &g_bench);
        CHECK_EQ(s_throttle_hundredths, k[i].sent);
    }
    /* A DISARM through the same queue: 0%, whatever was asked. */
    panel_cmd_t off;
    memset(&off, 0, sizeof off);
    off.kind = PANEL_CMD_MOTOR;
    off.motor.kind = MOTOR_CMD_DISARM;
    g_q[g_n++] = off;
    drain_commands(false, &g_bench);
    throttle_limit_service();
    CHECK_EQ(s_throttle_hundredths, 0);
}

int main(void)
{
    RUN(a_command_with_the_target_unchanged_is_carried_out_in_the_same_pass);
    RUN(a_command_whose_target_moved_drives_nothing_and_says_so);
    RUN(a_target_that_moves_during_the_pump_refuses_the_arm);
    RUN(an_order_is_judged_by_a_target_no_older_than_itself);
    RUN(what_lets_go_is_carried_out_whatever_the_target_is);
    RUN(a_stop_after_the_press_refuses_without_the_targets_word);
    RUN(the_receivers_bank_names_no_target);
    RUN(a_port_bound_to_another_pin_since_is_moved);
    RUN(a_binding_write_takes_the_receiver_map_back_first);
    RUN(a_binding_written_ends_an_arm_of_the_pass_through_alone);
    RUN(a_throttle_over_the_limit_is_held_and_a_sticks_is_not);
    return test_summary("panel_arm_order");
}
