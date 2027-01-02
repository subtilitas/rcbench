/**
 * @file
 * @brief main.c: the snapshot the control task hands the screens, and the
 *        band's alerts, posted into it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "bench_loss.h"
#include "bench_state.h"
#include "esc_prog.h"
#include "fw_cu.h"
#include "hitec_prog.h"
#include "kst_prog.h"
#include "bustel_link.h"
#include "rpm_limit.h"
#include "rx_link.h"
#include "rx_pass_link.h"
#include "servo_source.h"
#include "supply.h"
#include "tone_link.h"
#include "ui_alert_slot.h"
#include "ui_screen.h"
#include "yge_prog.h"

/** @brief Capacity of the band alert's text, bytes (UI_ALERT_MAX). */
#define ALERT_MAX         UI_ALERT_MAX

/**
 * @brief Guards s_snap, s_outputs_read and s_outputs_read_fresh.
 *
 * Mutex, made before the tasks start; any task takes it.
 */
extern SemaphoreHandle_t s_snap_lock;

/**
 * @brief The IOmcu's update as the render side needs it: an offer, numbered,
 *        with the version the IOmcu runs; while an update runs, its step and
 *        blocks; and the STARTs the control task has taken, so a progress
 *        screen whose START was spent leaves.
 */
typedef struct {
    uint32_t     offer_gen;  /**< Number of the current offer of an update. */
    bool         offered;  /**< Whether an update is on offer. */
    cu_version_t running;  /**< The version the IOmcu runs. */
    bool         active;  /**< Whether an update runs. */
    uint8_t      step;      /**< the update's step, a cu_step_t */
    uint16_t     block;  /**< The block being written. */
    uint16_t     blocks;  /**< Blocks in the image. */
    uint32_t     starts_taken;  /**< STARTs the control task has taken. */
    uint8_t      check;     /**< the last build check, a cu_check_t */
    bool         mismatch;  /**< an IOmcu of another protocol major
                               answers its identity (the link stays down) */
    char         fail[48];  /**< the last update's failure since the
                                 panel's start, the reason the band named;
                                 "" after a success or a new start       */
} cu_snap_t;

/**
 * @brief What the screen reads.  Written by the control task, copied by
 *        app_main.
 */
typedef struct {
    bench_state_t bench;  /**< The bench's last reading. */
    supply_state_t supply;  /**< The supply's last reading. */
    uint32_t      supply_gen;  /**< which ON, for the render side's ack */
    bool          link_up;  /**< Whether the IOmcu answers. */
    bool          armed;  /**< Whether the bench is armed. */
    /** @brief The roles the bank is armed for, OUT_ROLE_BIT()s; 0 disarmed. */
    uint8_t       armed_roles;
    rpm_limit_out_t throttle;  /**< the throttle sent and its limit */
    bool          arm_wanted;  /**< armed, or an arm waiting: arming_link_needed() */
    bool          iomcu_safe;  /**< arming_reads_safe(), for the band's word */
    uint32_t      arm_gen;     /**< which arm, for the render side's ack */
    /** @brief The stamp of the newest ARM refused (arming_refused_ask()),
     *         for the screen still waiting on it. */
    uint32_t      arm_refused;
    /** @brief The panel's die temperature, degrees Celsius. */
    float         mcu_temp_c;
    bool          stopped;  /**< Whether the stop latch is set. */
    /** @brief arming_held(): an operator's STOP stands, the band's latched
     *         STOP (ui_bench_status_t.stop_latched). */
    bool          held;
    uint32_t      stops;  /**< STOPs counted since boot. */
    uint32_t      pressed;     /**< of the stops, those pressed */
    uint16_t      faults;      /**< STATUS faults as the band shows them */
    bench_loss_t  lost;        /**< the link's losses and the new faults */
    uint32_t      link_errors; /**< ui_bench_status_t's link_errors */
    uint32_t      link_refused; /**< ui_bench_status_t's link_refused */
    uint32_t      run_seconds; /**< arming_run_seconds() */
    /**
     * @brief The control task's alert, numbered: an alert posted and replaced
     *        before a frame took it was never shown (sense_link_alerts()),
     *        and one whose cause is over is taken back
     *        (control_alert_withdraw()).
     */
    ui_alert_slot_t alert;
    /**
     * @brief The phase tap as the control task last read it, for the stick
     *        run's page.
     */
    tone_readout_t tone;
    /**
     * @brief The servo rail's meter as of the last poll (servo_source.h), and
     *        the CH1 windows that left the ring untaken since boot.
     */
    servo_source_id_t servo_source;
    /** @brief Changes of the servo rail's meter since boot. */
    uint32_t      servo_source_changes;
    /**
     * @brief Why the INA3221 is not the meter, and why and when it last
     *        stopped being it (servo_source_why(), servo_source_dropped()).
     */
    servo_source_why_t servo_source_why;
    /** @brief Why the INA3221 last stopped being the meter. */
    servo_source_why_t servo_source_dropped;
    /** @brief The meter's change count at that stop. */
    uint32_t      servo_source_dropped_at;
    /** @brief CH1 windows that left the ring untaken since boot. */
    uint32_t      servo_win_lost;
    /** @brief What the servo programmer's model is fed; see kst_publish(). */
    kst_prog_feed_t kst;
    /** @brief What the Hitec programmer's model is fed; see
     *         hitec_publish(). */
    hitec_prog_feed_t hitec;
    /** @brief What the ESC programmer's model is fed; see esc_publish(). */
    esc_prog_feed_t esc;
    /** @brief What the model of programming for YGE ESCs is fed; see
     *         yge_publish(). */
    yge_prog_feed_t yge;
    /** @brief What the RECEIVER screen is fed; see rx_publish(). */
    rx_link_feed_t rx;
    rx_pass_feed_t rxp;   /**< the pass-through of a bus receiver to the PWM outputs */
    bustel_feed_t bustel; /**< the telemetry sensor; see bustel_publish() */
    /** @brief The IOmcu's update; see cu_service(). */
    cu_snap_t     cu;
} panel_snap_t;

/**
 * @brief The snapshot the control task writes and app_main copies.
 *
 * Written by the control task, its alert by the logger task and the render
 * loop as well (control_alert()), read by any task; s_snap_lock.
 */
extern panel_snap_t s_snap;

/** @brief Take s_snap_lock, waiting as long as it takes. */
static inline void snap_lock(void)   { xSemaphoreTake(s_snap_lock, portMAX_DELAY); }
/** @brief Give s_snap_lock back. */
static inline void snap_unlock(void) { xSemaphoreGive(s_snap_lock); }

/**
 * @brief Post an alert from the control task, which must not touch the
 *        router.  The slot holds one alert; a later one replaces it.
 * @param text the alert's text
 * @return the alert's number in the slot, never 0
 */
uint32_t control_alert_numbered(const char *text);

/**
 * @brief Take back alert number @p gen, whose cause is over: one not yet
 *        taken by a frame is dropped, and the last one a frame took is
 *        cleared from the band if it is still showing
 *        (ui_router_withdraw_alert()).  An older alert is left alone, so
 *        withdrawals of several causes in one frame do not hide each other
 *        (ui_alert_slot.h).  Control task only.
 * @param gen the number control_alert_numbered() returned
 */
void control_alert_withdraw(uint32_t gen);

/**
 * @brief Post an alert as control_alert_numbered() does, for callers that do
 *        not follow it: the control task, the logger task and the render
 *        loop.
 *
 * Inlined where it is called: a frame of its own puts 32 bytes on the control
 * task's deepest chain (drv_lost() through control_pump()) and moves
 * stack_check's walk onto a deeper path through ESP-IDF's logging.
 * @param text the alert's text
 */
__attribute__((always_inline)) static inline void
control_alert(const char *text)
{
    snap_lock();
    snprintf(s_snap.alert.text, sizeof(s_snap.alert.text), "%s", text);
    s_snap.alert.pending = true;
    /* ui_alert_slot_post(), written out for the same reason. */
    ++s_snap.alert.posted;
    if (s_snap.alert.posted == 0u) {
        s_snap.alert.posted = 1u;
    }
    snap_unlock();
}

/**
 * @brief Post the word that something asked for has worked: the band shows
 *        it in green (ui_alert_slot_post_done()).  Control task only.
 * @param text the word
 */
static inline void control_done(const char *text)
{
    snap_lock();
    ui_alert_slot_post_done(&s_snap.alert, text);
    snap_unlock();
}

/**
 * @brief Post an alert the caller takes back once its cause is over, and keep
 *        its number (ui_alert_slot_post_kept()): the number of this post,
 *        taken under the lock, whatever the logger task or the render loop
 *        posts next.  Control task only.
 * @param number the caller's record of the alert it keeps, 0 for none; takes
 *               the new number, never 0
 * @param text   the alert
 */
static inline void control_alert_keep(uint32_t *number, const char *text)
{
    snap_lock();
    ui_alert_slot_post_kept(&s_snap.alert, text, number);
    snap_unlock();
}
