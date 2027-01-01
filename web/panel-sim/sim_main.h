/**
 * @file
 * @brief What the page (index.html) calls of the browser simulator, by the
 *        names build.sh exports.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Start the panel: the settings at their defaults, the dark theme,
 *        the splash.
 * @param now_ms  the page's clock, ms
 * @param de      1 to start in German
 * @param example 1 to show the example bench
 */
void sim_init(double now_ms, int de, int example);

/**
 * @brief One pointer event, in panel pixels.
 * @param type a touch_event_type_t
 * @param id   the contact, 0 to 4
 * @param x    the column
 * @param y    the line
 */
void sim_touch(int type, int id, int x, int y);

/**
 * @brief A turn of the mouse wheel at a point, in panel pixels: the list
 *        there moves, and nothing is pressed (sim_scroll.h).  While a touch
 *        waits for the next frame it moves nothing.
 * @param x  the column
 * @param y  the line
 * @param px how far the content moves up; negative down
 * @return 1 when something there scrolls, 0 where nothing does
 */
int sim_wheel(int x, int y, double px);

/**
 * @brief One frame's logic at @p now_ms; sim_paint() draws it.
 * @param now_ms the page's clock, ms
 */
void sim_frame(double now_ms);

/** @brief Draw the frame into sim_rgba(). */
void sim_paint(void);

/** @brief The frame as 8-bit RGBA, 1024 x 600.  @return its first byte */
uint8_t *sim_rgba(void);

/**
 * @brief The panel's language, as SETUP > PANEL sets it.
 * @param de 1 for German, 0 for English
 */
void sim_set_lang(int de);

/** @brief The language in force.  @return 1 for German, 0 for English */
int sim_lang(void);

/** @brief How many addresses the page lists.  @return the count */
int sim_routes(void);

/**
 * @brief Address @p i's name.
 * @param i from 0
 * @return the name
 */
const char *sim_route(int i);

/**
 * @brief Address @p i's screen title in the language showing.
 * @param i from 0
 * @return the title
 */
const char *sim_route_label(int i);

/**
 * @brief Open the screen named @p name.
 * @param name an address
 * @return 1 when it is open; 0 while the splash shows or for an unknown name
 */
int sim_go(const char *name);

/**
 * @brief Open the screen named @p name at once, the splash skipped.
 * @param name an address
 * @return 1 when it is open, 0 for an unknown name
 */
int sim_start(const char *name);

/** @brief The address of the screen on top.  @return it; "" for none */
const char *sim_where(void);

/**
 * @brief How many times something was tried that needs a real RCbench
 *        (sim_real.h); the page shows its line while the count moves.
 * @return the count since sim_init()
 */
uint32_t sim_real(void);

/** @brief sim_state(): the bench is ARMED. */
#define SIM_STATE_ARMED 1u
/** @brief sim_state(): a pressed STOP stands, its 2s reset not done. */
#define SIM_STATE_STOP 2u
/** @brief sim_state(): the supply's output is on. */
#define SIM_STATE_SUPPLY 4u

/**
 * @brief The bench now, for the page's test: it reads no pixels.
 * @return SIM_STATE_* bits
 */
uint32_t sim_state(void);

#ifdef __cplusplus
}
#endif
