/**
 * @file
 * @brief The control task's half of SETUP > SENSORS > BUS SENSOR: the
 *        BUSTEL_CTL and BUSTEL_DATA pages' module (bustel_link.h), what the
 *        settings want of it, a stop, and what the screens and the log are
 *        fed.
 *
 * bustel_pass() runs every pass of the control task, 5ms, and makes at most
 * one exchange.  A stop this end latches ends the polling with that exchange,
 * and the IOmcu ends it on its own stop line before.  The sensor is asked
 * again once no stop is latched and STOP is not held.  No value of it feeds
 * a limit, an ARM or an error.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>

#include "arming.h"
#include "bus_sensor_pane.h"
#include "link_pages_bustel.h"
#include "panel.h"
#include "panel_bench.h"
#include "panel_bustel.h"
#include "panel_control_settings.h"
#include "panel_rx.h"

/** @brief The pages' module.  Control task only. */
static bustel_link_t s_bt;
/** @brief The stop count as last seen, for the edge. */
static uint32_t      s_bt_stops;
/** @brief The link as last seen, for the edge. */
static bool          s_bt_up;
/** @brief The IOmcu's minor at its identity read, 0 for none.  Written by
 *         the polling task, taken by the control task. */
static atomic_uint   s_bt_minor;
/** @brief Its capability bitmap, with the minor. */
static atomic_uint   s_bt_caps;
/** @brief A search asked by the render loop. */
static atomic_bool   s_bt_search;

void bustel_init(void)
{
    bustel_link_init(&s_bt);
    s_bt_stops = arming_stop_count(&s_arm);
    s_bt_up = false;
}

void bustel_came_up(uint16_t minor, uint16_t caps)
{
    atomic_store(&s_bt_caps, caps);
    atomic_store(&s_bt_minor, minor);
}

__attribute__((noinline)) void bustel_pass(bool link_up)
{
    const uint16_t minor = (uint16_t)atomic_exchange(&s_bt_minor, 0u);
    const uint32_t stops = arming_stop_count(&s_arm);
    const control_settings_t *c = control_settings();

    if (minor != 0u) {
        bustel_link_came_up(&s_bt, minor, (uint16_t)atomic_load(&s_bt_caps));
    }
    if (s_bt_up && !link_up) {
        bustel_link_lost(&s_bt);
    }
    s_bt_up = link_up;
    bustel_link_want(&s_bt, c->btel_on, c->btel_port,
                     c->btel_id == 0u ? (uint8_t)LINK_BT_NO_ID
                                      : (uint8_t)(c->btel_id - 1u));
    if (atomic_exchange(&s_bt_search, false)) {
        bustel_link_search(&s_bt);
    }
    if (stops != s_bt_stops) {
        s_bt_stops = stops;
        bustel_link_stop(&s_bt);
    }
    bustel_link_hold(&s_bt, arming_stopped(&s_arm) || arming_held(&s_arm));
    if (link_up) {
        (void)bustel_link_service(&s_bt, now_ms(), rx_xchg, NULL);
    }
}

void bustel_publish(bustel_feed_t *f)
{
    bustel_link_feed(&s_bt, now_ms(), f);
}

void bustel_log_row(log_bus_t *row)
{
    row->cols = s_bt.want_on;
    bustel_link_feed(&s_bt, now_ms(), &row->at);
}

void bustel_ui_service(void)
{
    static bustel_feed_t feed;

    snap_lock();
    feed = s_snap.bustel;
    snap_unlock();
    bus_sensor_pane_set_view(&feed);
    if (bus_sensor_pane_take_search()) {
        atomic_store(&s_bt_search, true);
    }
}
