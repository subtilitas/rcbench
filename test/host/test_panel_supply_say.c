/*
 * An ON of the PD mini and of the programming ports' 5V as the control task
 * takes it (firmware/panel/main/panel_supply.c, the panel's own code), and
 * the band's word for one that something overtook.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "greatest.h"

#include "arming.h"
#include "esp_timer.h"
#include "freertos/queue.h"
#include "link_port.h"
#include "panel.h"
#include "panel_bench.h"
#include "panel_cmd.h"
#include "panel_control.h"
#include "panel_link.h"
#include "panel_services.h"
#include "panel_supply.h"
#include "panel_supply_ask.h"
#include "panel_touch.h"
#include "settings.h"
#include "ui_text.h"

const link_port_t k_port = { 0 };

/** @brief What the drain of the touch queue finds. */
typedef enum {
    HIT_NOTHING, HIT_PRESS_RESET, HIT_BENCH, HIT_ERROR, HIT_OFF, HIT_EDIT,
    HIT_PORT, HIT_PORT_ERROR,
} hit_t;

static hit_t g_hit;
static bool  g_p5;

int64_t esp_timer_get_time(void) { return 5000000; }

BaseType_t xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    (void)q;
    (void)item;
    (void)wait;
    return pdFALSE;
}

BaseType_t xQueueSend(QueueHandle_t q, const void *item, TickType_t wait)
{
    (void)q;
    (void)item;
    (void)wait;
    return pdTRUE;
}

uint32_t control_alert_numbered(const char *text)
{
    return control_alert_kept(text);
}

void control_pump(void)
{
    switch (g_hit) {
    case HIT_PRESS_RESET:
        arming_stop_pressed(&s_arm);
        arming_stop_release(&s_arm);
        atomic_fetch_add(&s_stop_resets, 1u);
        break;
    case HIT_BENCH:
        arming_stop(&s_arm);
        control_alert("LINK LOST");
        break;
    case HIT_PORT_ERROR:
    case HIT_ERROR:
        atomic_fetch_add(&s_errors_found, 1u);
        control_alert("OVERCURRENT");
        s_prog_taken = g_hit == HIT_PORT_ERROR;
        break;
    case HIT_OFF:
        atomic_fetch_add(g_p5 ? &s_prog5v_offs : &s_supply_offs, 1u);
        break;
    case HIT_EDIT:
        atomic_fetch_add(&s_pdmini_edits, 1u);
        break;
    case HIT_PORT:
        s_prog_taken = true;
        break;
    case HIT_NOTHING:
    default:
        break;
    }
    g_hit = HIT_NOTHING;
}

/** @brief An ON that @p h meets in the drain.  @return What the band says. */
static const char *on(bool p5, hit_t h)
{
    panel_cmd_t pc;
    memset(&pc, 0, sizeof pc);
    g_p5 = p5;
    s_snap.alert.pending = false;
    s_prog_taken = false;
    pc.kind = p5 ? PANEL_CMD_PROG5V : PANEL_CMD_SUPPLY;
    pc.prog5v.on = p5;
    pc.supply.on = !p5;
    pc.stops = arming_stop_count(&s_arm);
    pc.pressed = arming_pressed_count(&s_arm);
    pc.resets = atomic_load(&s_stop_resets);
    pc.errors = atomic_load(&s_errors_found);
    pc.supply_offs = atomic_load(&s_supply_offs);
    pc.prog5v_offs = atomic_load(&s_prog5v_offs);
    pc.pdmini_edits = atomic_load(&s_pdmini_edits);
    pc.loss_gen = atomic_load(&s_loss_gen);
    g_hit = h;
    if (p5) {
        apply_prog5v_cmd(&pc);
    } else {
        apply_supply_cmd(&pc);
    }
    return s_snap.alert.pending ? s_snap.alert.text : "";
}

TEST_CASE(what_overtook_an_on_has_its_word_or_leaves_the_alert)
{
    settings_init();
    arming_init(&s_arm, 0u, 0u);
    CHECK_STR_EQ(on(false, HIT_PRESS_RESET), TR(ALERT_ON_AFTER_STOP));
    CHECK_STR_EQ(on(true, HIT_PRESS_RESET), TR(ALERT_ON_AFTER_STOP));
    CHECK_STR_EQ(on(false, HIT_BENCH), "LINK LOST");
    CHECK_STR_EQ(on(true, HIT_BENCH), "LINK LOST");
    CHECK_STR_EQ(on(false, HIT_ERROR), "OVERCURRENT");
    CHECK_STR_EQ(on(true, HIT_ERROR), "OVERCURRENT");
    CHECK_STR_EQ(on(true, HIT_PORT_ERROR), "OVERCURRENT");
    CHECK_STR_EQ(on(false, HIT_OFF), TR(ALERT_ON_AFTER_OFF));
    CHECK_STR_EQ(on(true, HIT_OFF), TR(ALERT_P5_AFTER_OFF));
    CHECK_STR_EQ(on(false, HIT_EDIT), TR(ALERT_ON_AFTER_EDIT));
    CHECK_STR_EQ(on(true, HIT_PORT), TR(ALERT_P5_HELD));
    CHECK_STR_EQ(on(true, HIT_NOTHING), "");
}

int main(void)
{
    RUN(what_overtook_an_on_has_its_word_or_leaves_the_alert);
    return test_summary("panel_supply_say");
}
