/**
 * @file
 * @brief What the browser simulator cannot run, counted for the page's line
 *        beside the panel; see sim_real.h.
 *
 * The requests are taken where the panel's firmware takes them
 * (flush_screen_commands() and the programmers' and SERVO NODE's tasks), so
 * the screens see them leave as on the panel.  None of them goes anywhere.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "gfx.h"
#include "hitec_panel.h"
#include "kst_panel.h"
#include "motor_screen.h"
#include "servo_screen.h"
#include "sim_real.h"
#include "srvn_req.h"
#include "srvn_screen.h"
#include "ui_footer.h"
#include "ui_layout.h"

/** @brief The hold of ARM and ARM + START on the footer's middle slot, ms
 *         ("HOLD 2s"). */
#define SIM_REAL_HOLD_MS 2000u

/** @brief The count sim_real_count() returns. */
static uint32_t s_count;
/** @brief The stamp of the last MOTOR & ESC ARM, refused every frame. */
static uint32_t s_motor_ask;

/** @brief A finger on the footer's middle slot. */
static struct {
    bool     down;   /**< it came down inside and stays there */
    bool     fired;  /**< its 2s are counted                  */
    uint8_t  id;     /**< its contact                         */
    uint32_t t0;     /**< when it came down, ms               */
} s_hold;

/** @brief A run's files waited for the logger at the last frame. */
static bool s_files_wait;

/**
 * @brief Whether @p x, @p y (panel pixels) is on the footer's middle slot.
 * @param x column  @param y row
 * @return true inside it
 */
static bool on_hold_slot(int x, int y)
{
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_HOLD);
    const int top = UI_BAND_H + r.y;
    return x >= r.x && x < r.x + r.w && y >= top && y < top + r.h;
}

void sim_real_touch(const touch_event_t *evt, uint32_t now_ms)
{
    const bool inside = on_hold_slot(evt->point.x, evt->point.y);
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (!s_hold.down && inside) {
            s_hold.down = true;
            s_hold.fired = false;
            s_hold.id = evt->point.id;
            s_hold.t0 = now_ms;
        }
        return;
    }
    if (!s_hold.down || evt->point.id != s_hold.id) {
        return;
    }
    if (evt->type == TOUCH_EVENT_UP || !inside) {
        s_hold.down = false;      /* a finger that leaves abandons it */
    }
}

void sim_real_touch_lost(void)
{
    s_hold.down = false;
}

void sim_real_tried(void)
{
    ++s_count;
}

/**
 * @brief Whether @p route is one whose 2s hold starts what only the IOmcu
 *        runs: SWEEP's curve and LIMIT RUN's search.
 * @param route the screen's name
 * @return true for those two
 */
static bool hold_needs_real(const char *route)
{
    return strcmp(route, "servo/sweep") == 0
           || strcmp(route, "servo/limit-run") == 0;
}

/** @brief MOTOR & ESC's commands, as flush_screen_commands() takes them: an
 *         ARM is refused, as the bench refuses one it cannot arm. */
static void motor_commands(void)
{
    motor_cmd_t mc;
    while (motor_screen_poll_cmd(&mc)) {
        if (mc.kind == MOTOR_CMD_ARM) {
            s_motor_ask = mc.ask;
            ++s_count;
        }
    }
    if (s_motor_ask != 0u) {
        motor_screen_arm_refused(s_motor_ask);
    }
}

/** @brief SERVO NODE's requests and commands; its OFFs ask nothing of a
 *         node and are taken without a word. */
static void node_commands(void)
{
    srvn_req_t req;
    while (srvn_screen_take(&req)) {
        if (!srvn_req_is_off(&req)) {
            ++s_count;
        }
    }
    uint16_t ch[RCNODE_SRV_CH];
    if (srvn_screen_take_cmd(ch)) {
        ++s_count;
    }
}

/** @brief The KST and HITEC programmers' commands; an ABORT or a CLOSE
 *         ends what never started and is taken without a word. */
static void programmer_commands(void)
{
    kst_prog_cmd_t k;
    while (kst_panel_take(&k)) {
        if (k.kind != KST_PROG_CMD_ABORT) {
            ++s_count;
        }
    }
    hitec_prog_cmd_t h;
    while (hitec_panel_take(&h)) {
        if (h.kind != HITEC_PROG_CMD_ABORT && h.kind != HITEC_PROG_CMD_CLOSE) {
            ++s_count;
        }
    }
}

void sim_real_frame(uint32_t now_ms, const char *route)
{
    if (s_hold.down && !s_hold.fired
        && (uint32_t)(now_ms - s_hold.t0) >= SIM_REAL_HOLD_MS) {
        s_hold.fired = true;
        if (hold_needs_real(route)) {
            ++s_count;
        }
    }
    motor_commands();
    node_commands();
    programmer_commands();
    /* A TEST or LIMIT RUN run's files go to the card's logger, which a
     * real RCbench runs: counted once as they start to wait. */
    const char *text = NULL;
    const bool wait = servo_screen_test_peek(&text) != SERVO_TEST_OUT_NONE;
    if (wait && !s_files_wait) {
        ++s_count;
    }
    s_files_wait = wait;
}

uint32_t sim_real_count(void)
{
    return s_count;
}
