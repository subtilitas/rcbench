/**
 * @file ncore_led.h
 * @brief A node board's status LED: what it shows for the link and for a
 *        firmware update's key window.  Pure C, under the host suite
 *        (test_ncore_led); the node's LED task (firmware/node,
 *        node_led.c) steps it and sends the colour it returns.
 *
 * The node cannot tell a bound panel from none: the panel keeps the
 * bind, the node only advertises until a central connects.  So the LED
 * shows the link, not the bind:
 *
 * | Priority | Condition | LED |
 * | --- | --- | --- |
 * | 1 | an update waits for the BOOT key (BLEOTA_DEV_CONFIRM) | white, 100ms on every 500ms |
 * | 2 | a central connected, the first 1,000ms | green, steady |
 * | 3 | a central connected, after 1,000ms | off |
 * | 4 | no central, advertising | blue, 100ms on every 2,000ms |
 * | 5 | no central, not advertising | off |
 *
 * A blink starts lit when its condition begins: the first blue flash
 * comes at once after the start or a link's end.  The green shows once
 * per link: a key window that ends inside the 1,000ms lets the rest of
 * the green show, one that ends after it leaves the LED off.  Every lit
 * colour is NCORE_LED_LEVEL of 255 on each of its channels.
 *
 * Times are the caller's ms clock; differences are taken unsigned, so
 * the clock's wrap after 2^32ms changes no pattern.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The level of each lit channel, of 255. */
#define NCORE_LED_LEVEL 8u
/** @brief The blue blink while the node advertises, ms. @{ */
#define NCORE_LED_ADV_ON_MS      100u   /**< lit */
#define NCORE_LED_ADV_PERIOD_MS 2000u   /**< from one flash to the next */
/** @} */
/** @brief The white blink while an update waits for the BOOT key, ms. @{ */
#define NCORE_LED_KEY_ON_MS     100u    /**< lit */
#define NCORE_LED_KEY_PERIOD_MS 500u    /**< from one flash to the next */
/** @} */
/** @brief How long the green shows after a central connected, ms. */
#define NCORE_LED_LINK_MS 1000u
/** @brief The caller's step, ms: a quarter of the shortest lit time. */
#define NCORE_LED_STEP_MS 25u

/** @brief The colours. */
typedef enum {
    NCORE_LED_OFF = 0,  /**< dark */
    NCORE_LED_BLUE,     /**< advertising */
    NCORE_LED_GREEN,    /**< a central connected */
    NCORE_LED_WHITE,    /**< an update waits for the BOOT key */
} ncore_led_color_t;

/** @brief What the LED shows, read each step. */
typedef struct {
    bool linked;       /**< a central is connected */
    bool advertising;  /**< the node advertises */
    bool key_wait;     /**< an update waits for the BOOT key */
} ncore_led_in_t;

/** @brief The LED's memory. */
typedef struct {
    uint8_t  mode;     /**< the condition of the last step (ncore_led.c) */
    uint32_t anchor;   /**< the start of the blink's current period, ms */
    bool     linked;   /**< the last step saw a central */
    bool     green;    /**< the green of this link still owed */
    uint32_t link_ms;  /**< when the central connected, ms */
} ncore_led_t;

/**
 * @brief The start: nothing shown yet, no central.
 * @param l The LED.
 */
void ncore_led_init(ncore_led_t *l);

/**
 * @brief One step: the colour to show now.
 * @param l      The LED.
 * @param in     What the node sees.
 * @param now_ms The ms clock.
 * @return The colour.
 */
ncore_led_color_t ncore_led_step(ncore_led_t *l, const ncore_led_in_t *in,
                                 uint32_t now_ms);

/**
 * @brief A colour's channel levels.
 * @param c   The colour.
 * @param rgb Receives red, green and blue, 0 to NCORE_LED_LEVEL.
 */
void ncore_led_rgb(ncore_led_color_t c, uint8_t rgb[3]);

#ifdef __cplusplus
}
#endif
