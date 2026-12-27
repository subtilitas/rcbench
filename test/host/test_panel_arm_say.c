/**
 * @file
 * @brief The control task's drain (firmware/panel/main/panel_arm.c, the panel's
 *         own code) and the band's word for an ARM that something overtook,
 *         before the drain of the touch queue or in it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "greatest.h"

#include "arming.h"
#include "bench_state.h"
#include "control_aim.h"
#include "esp_timer.h"
#include "freertos/queue.h"
#include "link_port.h"
#include "motor_screen.h"
#include "panel.h"
#include "panel_arm.h"
#include "panel_bench.h"
#include "panel_cmd.h"
#include "panel_control.h"
#include "panel_link.h"
#include "panel_stop.h"
#include "panel_supply.h"
#include "panel_touch.h"
#include "servo_node_target.h"
#include "settings.h"
#include "telemetry_sim.h"
#include "ui_alert_slot.h"
#include "ui_text.h"

const link_port_t k_port = { 0 };

/** @brief What happens to the bench between an ARM's press and its turn. */
typedef enum {
    HIT_NOTHING, HIT_PRESS, HIT_PRESS_RESET, HIT_BENCH, HIT_BENCH_DISARM,
    HIT_ERROR, HIT_DISARM, HIT_TOUCH, HIT_MOVE,
} hit_t;

static panel_cmd_t g_cmd;
static bool        g_waits;     /* g_cmd is in the queue */
static hit_t       g_in_drain;  /* what the pump does    */
static bool        g_names_target;  /* a SERVO ARM is of the target */

int64_t esp_timer_get_time(void) { return 5000000; }

BaseType_t xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    (void)q;
    (void)wait;
    if (!g_waits) {
        return pdFALSE;
    }
    g_waits = false;
    memcpy(item, &g_cmd, sizeof g_cmd);
    return pdTRUE;
}

/** @brief One event at the bench, a stop of its own with its alert. */
static void hit(hit_t h)
{
    switch (h) {
    case HIT_PRESS:
        arming_stop_pressed(&s_arm);
        break;
    case HIT_PRESS_RESET:
        arming_stop_pressed(&s_arm);
        arming_stop_release(&s_arm);
        atomic_fetch_add(&s_stop_resets, 1u);
        break;
    case HIT_BENCH:
    case HIT_BENCH_DISARM:
        arming_stop(&s_arm);
        control_alert("LINK LOST");
        if (h == HIT_BENCH_DISARM) {
            atomic_fetch_add(&s_lets_go, 1u);
        }
        break;
    case HIT_ERROR:
        atomic_fetch_add(&s_errors_found, 1u);
        control_alert("OVERCURRENT");
        break;
    case HIT_DISARM:
        atomic_fetch_add(&s_lets_go, 1u);
        break;
    case HIT_TOUCH:
        atomic_fetch_add(&s_loss_gen, 1u);
        break;
    case HIT_MOVE:
        control_aim(2);
        break;
    case HIT_NOTHING:
    default:
        break;
    }
}

/** @brief Another task's alert, posted as the lock is given back. */
static bool g_other;
void panel_stub_given(void)
{
    if (g_other) {
        g_other = false;
        (void)ui_alert_slot_post(&s_snap.alert, "C6 LINK");
    }
}

void control_pump(void)
{
    hit(g_in_drain);
    g_in_drain = HIT_NOTHING;
}

/** @brief The alert in the band, "" for none. */
static const char *said(void)
{
    return s_snap.alert.pending ? s_snap.alert.text : "";
}

/** @brief An ARM pressed on a SAFE bench, @p before before its turn and
 *         @p in_drain in it.  @return Whether it was refused. */
static bool arm(panel_cmd_kind_t kind, hit_t before, hit_t in_drain)
{
    static telemetry_sim_t sim;
    static bench_state_t bench;
    static uint32_t ask = 40u;
    settings_init();
    control_setup(&sim, &bench);
    s_snap.alert.pending = false;
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.kind = kind;
    ++ask;
    if (kind == PANEL_CMD_MOTOR) {
        g_cmd.motor.kind = MOTOR_CMD_ARM;
        g_cmd.motor.ask = ask;
    } else {
        g_cmd.servo.kind = SERVO_CMD_ARM;
        g_cmd.servo.bank = !g_names_target; /* RECEIVER's names none */
        control_aim(1);
        g_cmd.servo.at = servo_order_now(0u);
        g_cmd.servo.ask = ask;
    }
    g_cmd.stops = arming_stop_count(&s_arm);
    g_cmd.pressed = arming_pressed_count(&s_arm);
    g_cmd.lets_go = atomic_load(&s_lets_go);
    g_cmd.resets = atomic_load(&s_stop_resets);
    g_cmd.errors = atomic_load(&s_errors_found);
    g_cmd.loss_gen = atomic_load(&s_loss_gen);
    hit(before);
    g_in_drain = in_drain;
    g_waits = true;
    drain_commands(false, &bench);
    return arming_refused_ask(&s_arm) == ask;
}

TEST_CASE(what_overtook_an_arm_has_its_word_or_leaves_the_alert)
{
    static const panel_cmd_kind_t k_kind[] = { PANEL_CMD_MOTOR,
                                               PANEL_CMD_SERVO };
    static const struct {
        hit_t        hit;
        ui_text_id_t say;    /* TX_COUNT: @c text stands */
        const char  *text;
    } k_cases[] = {
        { HIT_PRESS, TX_ALERT_STOP_HELD, NULL },
        { HIT_PRESS_RESET, TX_ALERT_ARM_AFTER_STOP, NULL },
        { HIT_DISARM, TX_ALERT_ARM_AFTER_DISARM, NULL },
        { HIT_BENCH, TX_COUNT, "LINK LOST" },
        { HIT_BENCH_DISARM, TX_COUNT, "LINK LOST" },
        { HIT_ERROR, TX_COUNT, "OVERCURRENT" },
    };
    for (size_t k = 0u; k < 2u; ++k) {
        for (size_t i = 0u; i < sizeof k_cases / sizeof k_cases[0]; ++i) {
            const char *want = k_cases[i].say != TX_COUNT
                                   ? ui_tr(k_cases[i].say) : k_cases[i].text;
            CHECK(arm(k_kind[k], k_cases[i].hit, HIT_NOTHING));
            CHECK_STR_EQ(said(), want);
            CHECK(arm(k_kind[k], HIT_NOTHING, k_cases[i].hit));
            CHECK_STR_EQ(said(), want);
        }
        CHECK(arm(k_kind[k], HIT_NOTHING, HIT_TOUCH));
        CHECK_STR_EQ(said(), TR(ALERT_TOUCH_LOST_ARMING));
    }
    CHECK(!arm(PANEL_CMD_MOTOR, HIT_NOTHING, HIT_NOTHING));
    CHECK_STR_EQ(said(), "");
}

/* A SERVO ARM whose target is another one by its turn, or moves in the
 * drain: the panel's word for it, once. */
TEST_CASE(an_arm_whose_target_moved_says_so_once)
{
    static const struct {
        hit_t before, in_drain;
    } k_cases[] = { { HIT_MOVE, HIT_NOTHING }, { HIT_NOTHING, HIT_MOVE } };
    g_names_target = true;
    for (size_t i = 0u; i < 2u; ++i) {
        const uint32_t was = s_snap.alert.posted;
        CHECK(arm(PANEL_CMD_SERVO, k_cases[i].before, k_cases[i].in_drain));
        CHECK_STR_EQ(said(), TR(ORDER_MOVED));
        CHECK_EQ(s_snap.alert.posted, was + 1u);
    }
    g_names_target = false;
}

/* The render loop posts an alert of its own the moment the STOP's is in the
 * slot: the number kept is the STOP's, and the reset takes back that one and
 * leaves the other. */
TEST_CASE(a_stops_alert_is_kept_by_its_own_number)
{
    static const panel_cmd_kind_t k_kind[] = { PANEL_CMD_MOTOR,
                                               PANEL_CMD_SERVO };
    for (size_t k = 0u; k < 2u; ++k) {
        for (int late = 0; late < 2; ++late) {
            const uint32_t was = s_snap.alert.posted;
            g_other = true;
            CHECK(arm(k_kind[k], late ? HIT_NOTHING : HIT_PRESS,
                      late ? HIT_PRESS : HIT_NOTHING));
            CHECK(!g_other);
            CHECK_EQ(s_snap.alert.posted, was + 2u);
            CHECK_EQ(s_stop_alert, was + 1u);
            CHECK(ui_alert_slot_withdraw_over(&s_snap.alert, &s_stop_alert,
                                              false));
            CHECK_STR_EQ(said(), "C6 LINK");
        }
    }
}

/* The ramp the bank starts with is the one published before the task. */
TEST_CASE(the_bank_starts_on_the_ramp_published)
{
    static telemetry_sim_t sim;
    static bench_state_t bench;
    settings_init();
    settings_set(SET_OUT_RAMP, 125.0f);
    control_settings_edited(SET_OUT_RAMP);
    control_settings_publish();
    settings_set(SET_OUT_RAMP, 50.0f);      /* edited, not published */
    control_settings_take();
    control_setup(&sim, &bench);
    CHECK_EQ(s_out.channel[PANEL_CH_THROTTLE].slew_per_s, 1250u);
}

int main(void)
{
    RUN(the_bank_starts_on_the_ramp_published);
    RUN(a_stops_alert_is_kept_by_its_own_number);
    RUN(what_overtook_an_arm_has_its_word_or_leaves_the_alert);
    RUN(an_arm_whose_target_moved_says_so_once);
    return test_summary("panel_arm_say");
}
