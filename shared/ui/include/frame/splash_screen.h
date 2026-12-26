/**
 * @file
 * @brief The splash: the self-test report.
 *
 * Each subsystem reports its result as it initialises: board, display, touch,
 * storage, settings, link, IOmcu.  A missing card or an IOmcu with
 * another protocol version is reported here.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The steps the splash reports, in the order it lists them. */
typedef enum {
    SPLASH_STEP_BOARD = 0, /**< the board's name and the panel firmware's
                                version; always SPLASH_OK */
    SPLASH_STEP_DISPLAY,  /**< the display's start; a failure ends the
                               start-up */
    SPLASH_STEP_TOUCH,    /**< the touch controller's answer; SPLASH_FAIL
                               without one, as the bench then has no STOP */
    SPLASH_STEP_STORAGE,  /**< the SD card; SPLASH_WARN with none mounted */
    SPLASH_STEP_SETTINGS, /**< the settings store in flash (NVS,
                               non-volatile storage); SPLASH_WARN when it is
                               missing */
    SPLASH_STEP_LINK,     /**< the CAN (Controller Area Network) bus */
    SPLASH_STEP_IOMCU,    /**< IOmcu identity and protocol version */
    SPLASH_STEP_COUNT
} splash_step_t;

/** @brief A step's result. */
typedef enum {
    SPLASH_PENDING = 0, /**< no result yet: the splash waits for it */
    SPLASH_OK,
    SPLASH_WARN,   /**< usable without it: no card, no sensor              */
    SPLASH_FAIL,   /**< the bench will not arm                             */
} splash_result_t;

/**
 * @brief Bytes a step's detail keeps, terminator included.
 *
 * The detail is drawn
 * from x 432 to 24px short of the panel's edge, 47 cells of 12 x 24; a
 * German letter takes two bytes, so the CAN self-test's longest verdict
 * (48 bytes, 46 cells) fits whole.
 */
#define SPLASH_DETAIL_MAX 64

/**
 * @brief Reports a step's result and draws the list again.
 * @param step   the step; one out of range is ignored
 * @param result its result
 * @param detail what the step found, cut to SPLASH_DETAIL_MAX - 1 bytes; NULL
 *               for nothing
 */
void splash_screen_set(splash_step_t step, splash_result_t result,
                       const char *detail);
/**
 * @brief Whether the splash may hand over.
 * @return true once every step has answered and the hold has expired, or
 *         a tap skipped the hold.
 */
bool splash_screen_done(void);
/** @brief Draws the whole splash again in every framebuffer. */
void splash_invalidate(void);

/**
 * @brief Gives the screen's table.
 * @return the table
 */
const ui_screen_t *splash_screen(void);

#ifdef __cplusplus
}
#endif
