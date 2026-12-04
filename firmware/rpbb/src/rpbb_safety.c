/**
 * @file rpbb_safety.c
 * @brief Heartbeat line and watchdog on core 0 (rpbb_safety.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_safety.h"

#include "hardware/gpio.h"
#include "hardware/structs/powman.h"
#include "hardware/watchdog.h"
#include "pico/time.h"

#include "rpbb_core1.h"
#include "rpbb_outsw.h"
#include "rpbb_pins.h"
#include "rpbb_pwm.h"

/** @brief The repeating timer. */
static repeating_timer_t s_timer;
/** @brief Core 1 heartbeat monitor. */
static rpbb_hb_t s_hb;
/** @brief Heartbeat line. */
static rpbb_hbout_t s_line;
/** @brief Last result of the monitor. */
static volatile bool s_ok = true;

rpbb_reset_t rpbb_safety_reset_cause(void)
{
    if (watchdog_caused_reboot()) {
        return RPBB_RESET_WATCHDOG;
    }
    if (powman_hw->chip_reset & POWMAN_CHIP_RESET_HAD_BOR_BITS) {
        return RPBB_RESET_BROWN_OUT;
    }
    if (powman_hw->chip_reset & POWMAN_CHIP_RESET_HAD_POR_BITS) {
        return RPBB_RESET_POWER_ON;
    }
    return RPBB_RESET_OTHER;
}

/**
 * @brief The 1ms watch.
 * @param t timer
 * @return true: keep running
 */
static bool watch(repeating_timer_t *t)
{
    (void)t;
    const uint32_t now = time_us_32();
    const bool ok = rpbb_hb_check(&s_hb, now, rpbb_core1_ticks());
    if (!ok) {
        rpbb_pwm_all_legs_off();
        gpio_put(RPBB_GPIO_DCON1, false);
        gpio_put(RPBB_GPIO_DCON2, false);
    }
    gpio_put(RPBB_GPIO_HB, rpbb_hbout_step(&s_line, ok, now));
    rpbb_core1_set_hb_line(ok);
    if (ok) {
        watchdog_update();
    }
    s_ok = ok;
    return true;
}

bool rpbb_safety_start(void)
{
    const uint32_t now = time_us_32();
    rpbb_hb_init(&s_hb, now, rpbb_core1_ticks());
    rpbb_hbout_init(&s_line, now);
    if (!add_repeating_timer_us(-RPBB_WATCH_US, watch, NULL, &s_timer)) {
        return false;
    }
    watchdog_enable(RPBB_WATCHDOG_MS, true);
    return true;
}

bool rpbb_safety_loop_ok(void)
{
    return s_ok;
}
