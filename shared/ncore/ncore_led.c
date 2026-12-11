/**
 * @file ncore_led.c
 * @brief A node board's status LED (ncore_led.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "ncore_led.h"

#include <string.h>

/** @brief The condition of a step, as ncore_led_t's mode. @{ */
#define M_NONE 0u  /**< before the first step */
#define M_KEY  1u  /**< the white blink */
#define M_LINK 2u  /**< a central connected */
#define M_ADV  3u  /**< the blue blink */
#define M_DARK 4u  /**< no central, no advertising */
/** @} */

void ncore_led_init(ncore_led_t *l)
{
    memset(l, 0, sizeof *l);
}

/**
 * @brief A blink: lit for the first @p on_ms of each @p period_ms from
 *        the anchor.  The anchor moves on by whole periods, so the
 *        difference to it stays under one period and never wraps.
 * @param l         The LED; its anchor moves.
 * @param now_ms    The ms clock.
 * @param on_ms     The lit time.
 * @param period_ms The period.
 * @return true while lit.
 */
static bool blink(ncore_led_t *l, uint32_t now_ms, uint32_t on_ms,
                  uint32_t period_ms)
{
    uint32_t in = now_ms - l->anchor;
    if (in >= period_ms) {
        l->anchor += in - in % period_ms;
        in %= period_ms;
    }
    return in < on_ms;
}

ncore_led_color_t ncore_led_step(ncore_led_t *l, const ncore_led_in_t *in,
                                 uint32_t now_ms)
{
    if (in->linked && !l->linked) {
        l->green = true;
        l->link_ms = now_ms;
    }
    l->linked = in->linked;
    if (!in->linked
        || (l->green && now_ms - l->link_ms >= NCORE_LED_LINK_MS)) {
        l->green = false;
    }

    const uint8_t mode = in->key_wait ? M_KEY
                         : in->linked ? M_LINK
                         : in->advertising ? M_ADV : M_DARK;
    if (mode != l->mode) {
        l->mode = mode;
        l->anchor = now_ms;   /* a blink starts lit */
    }
    switch (mode) {
    case M_KEY:
        return blink(l, now_ms, NCORE_LED_KEY_ON_MS, NCORE_LED_KEY_PERIOD_MS)
               ? NCORE_LED_WHITE : NCORE_LED_OFF;
    case M_LINK:
        return l->green ? NCORE_LED_GREEN : NCORE_LED_OFF;
    case M_ADV:
        return blink(l, now_ms, NCORE_LED_ADV_ON_MS, NCORE_LED_ADV_PERIOD_MS)
               ? NCORE_LED_BLUE : NCORE_LED_OFF;
    default:
        return NCORE_LED_OFF;
    }
}

void ncore_led_rgb(ncore_led_color_t c, uint8_t rgb[3])
{
    const uint8_t v = (uint8_t)NCORE_LED_LEVEL;
    rgb[0] = c == NCORE_LED_WHITE ? v : 0u;
    rgb[1] = c == NCORE_LED_GREEN || c == NCORE_LED_WHITE ? v : 0u;
    rgb[2] = c == NCORE_LED_BLUE || c == NCORE_LED_WHITE ? v : 0u;
}
