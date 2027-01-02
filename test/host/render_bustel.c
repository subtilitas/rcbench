/**
 * @file
 * @brief The telemetry sensor's views for tools/render_ui.py
 *        (render_bustel.h).
 *
 * setup-bus-sensor: SETUP > SENSORS > BUS SENSOR, ID 20 at 23.28V and
 * 36.00A with a new value every 100ms, the port's 5V on.
 * setup-bus-sensor-more: the same, scrolled to its last rows.
 * setup-bus-sensor-choose: two sensors found and none chosen, the list
 * open.  setup-bus-sensor-5v: no answer, the port's 5V off.
 * setup-bus-sensor-5v-rbmod: the same on the carrier.
 * motor-table-bus-sensor: MOTOR & ESC's TABLE with the same reading.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_bustel.h"

#include <string.h>

#include "bus_sensor_pane.h"
#include "port_order.h"
#include "prog5v_box.h"
#include "sensors_pane.h"
#include "settings.h"
#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_setlist.h"
#include "../../shared/ui/setup/bus_sensor_pane_test.h"
#include "../../shared/ui/setup/settings_screen_test.h"
#include "link_pages_bustel.h"

/** @brief prog5v_box_publish()'s states: read OFF, read ON. */
enum { P5_READ_OFF = 2, P5_READ_ON = 3 };

/**
 * @brief Drags the rows from @p y0 to @p y1, body px.
 * @param y0 The start.  @param y1 The end.
 */
static void drag(int y0, int y1)
{
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = 500, .strength = 40 } };
    for (int i = 0; i <= 8; ++i) {
        e.point.y = (int16_t)(UI_BAND_H + y0 + (y1 - y0) * i / 8);
        ui_router_event(&e);
        e.type = TOUCH_EVENT_MOVE;
    }
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

void render_bustel_pose(const char *view)
{
    const bool motor = strcmp(view, "motor-table-bus-sensor") == 0;
    if (!motor && strncmp(view, "setup-bus-sensor", 16) != 0) {
        return;
    }
    const bool choose = strcmp(view, "setup-bus-sensor-choose") == 0;
    const bool off = strncmp(view, "setup-bus-sensor-5v", 19) == 0;
    bustel_feed_t f = {
        .state = (uint8_t)BUSTEL_LIVE, .id = 19u, .found = 1u << 19,
        .grade = (uint8_t)BUSTEL_GRADE_MEASURE, .volt_ok = true,
        .curr_ok = true, .volts = 23.28f, .amps = 36.0f, .age_ms = 14u,
        .iv_mean = 100u, .iv_max = 112u, .iv_n = 50u,
    };
    bus_sensor_pane_reset();
    settings_set(SET_BTEL_EN, 1.0f);
    /* The first place of the board's ports: J1-1 on the carrier. */
    settings_set(SET_BTEL_PORT,
                 (float)(port_order_port(0u, BUSTEL_LINK_PORTS) - 1));
    settings_set(SET_BTEL_ID, choose ? 0.0f : 20.0f);
    if (choose || off) {
        memset(&f, 0, sizeof(f));
        f.id = (uint8_t)LINK_BT_NO_ID;
        f.state = (uint8_t)(choose ? BUSTEL_CHOOSE : BUSTEL_NO_ANSWER);
        f.found = choose ? (1u << 2) | (1u << 19) : 0u;
    }
    prog5v_box_publish(off ? P5_READ_OFF : P5_READ_ON, 21u, PROG5V_HELD_NONE);
    prog5v_box_reading(!off, 5020u, 31, 1u);
    bus_sensor_pane_set_view(&f);
    settings_cancel_save();    /* the carrier's pins asked for one */
    if (motor) {
        return;
    }
    settings_screen_open_on(SET_CAT_SENSORS, SENS_ENTRY_BUSTEL);
    if (strcmp(view, "setup-bus-sensor-more") == 0) {
        drag(400, 20);
    } else if (choose) {
        /* The Sensor row: a tap opens its list. */
        const gfx_rect_t r = settings_screen_row_rect(4);
        drag(r.y + r.h / 2, r.y + r.h / 2);
    }
}
