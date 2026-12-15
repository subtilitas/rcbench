/**
 * @file node_srv_uiset.h
 * @brief The servo node's own screen settings on the node: LANGUAGE and
 *        BRIGHTNESS, through a node core store (ncore_store.h).  Pure C,
 *        under the host suite (test_node_srv_uiset).
 *
 * NVS (non-volatile storage): namespace "srvui", keys "lang" (U8,
 * nss_lang_set_t) and "bright" (U8, percent).  A missing or unknown value
 * loads as the default: LANGUAGE FROM THE PANEL (NSS_LANG_PANEL), the
 * language the screen took before the setting existed, and BRIGHTNESS
 * 100%.  BRIGHTNESS takes 25, 50, 75 or 100%: no step turns the
 * backlight off.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ncore_store.h"
#include "node_srv_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief BRIGHTNESS's steps, percent. @{ */
#define NSU_BRIGHT_MIN  25u  /**< the lowest: the screen stays readable */
#define NSU_BRIGHT_STEP 25u  /**< between steps */
#define NSU_BRIGHT_MAX 100u  /**< the highest, the default */
/** @} */

/** @brief The settings. */
typedef struct {
    uint8_t lang_set;  /**< nss_lang_set_t */
    uint8_t bright;    /**< percent, a step of NSU_BRIGHT_STEP */
} nsu_t;

/**
 * @brief Whether a value is a BRIGHTNESS step.
 * @param pct The value.
 * @return true for 25, 50, 75 or 100.
 */
bool nsu_bright_ok(uint8_t pct);

/**
 * @brief The next BRIGHTNESS step.
 * @param pct The level now; a value that is no step counts as 100.
 * @param up  true for +, false for −.
 * @return The step, held at NSU_BRIGHT_MIN and NSU_BRIGHT_MAX.
 */
uint8_t nsu_bright_step(uint8_t pct, bool up);

/**
 * @brief Load the settings; each missing or unknown value takes its default.
 * @param s The store.
 * @param u Receives them.
 */
void nsu_load(const ncore_store_t *s, nsu_t *u);

/**
 * @brief Save LANGUAGE.
 * @param s The store.  @param set nss_lang_set_t.
 * @return false for a value out of range or a failed write.
 */
bool nsu_save_lang(const ncore_store_t *s, uint8_t set);

/**
 * @brief Save BRIGHTNESS.
 * @param s The store.  @param pct A step (nsu_bright_ok()).
 * @return false for another value or a failed write.
 */
bool nsu_save_bright(const ncore_store_t *s, uint8_t pct);

#ifdef __cplusplus
}
#endif
