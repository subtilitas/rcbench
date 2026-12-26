/**
 * @file node_light.h
 * @brief The display node's LED strip light without hardware: the inputs
 *        a strip frame takes from the graph model and the temperature
 *        tiles, and the top bar's LIGHT chip.  Pure C, under the host
 *        suite (test_node_light); node_strip.c sends the frames.
 *
 * Inputs (ls_input_t, shared/ledstrip).  POWER takes the newest window's
 * power and the run's peak window power (node_graph.h), both in whole
 * watts, as mW.  TEMPERATURE takes the hottest tile with a reading,
 * converted from m°C to 1/16C and rounded half away from zero; without a
 * reading the strip is dark (ls_share() returns -1).
 *
 * The chip (decision D13): "LIGHT:PWR", "LIGHT:TEMP" or "LIGHT:OFF", 6 x 12
 * on a face 60 x 12px.  POWER and TEMPERATURE fill it with the ramp colour
 * of the strip's share before brightness (ls_chip_rgb(), decision D4); OFF
 * fills it grey (NL_OFF_R, NL_OFF_G, NL_OFF_B).  The text is near black
 * (3, 6, 10) or near white (242, 246, 250), whichever has the higher
 * contrast ratio on the face, by the WCAG 2.x (Web Content Accessibility
 * Guidelines) relative luminance: teal (26, 217, 242) and orange
 * (255, 89, 20) take black, the grey takes white.  The chip's text follows
 * the screen's language: "LICHT:PWR", "LICHT:TEMP" and "LICHT:AUS" in
 * German, at most 10 characters, 60px at 6 x 12, the face's full width.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "ledstrip.h"
#include "node_graph.h"
#include "node_gview.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The strip's update period, ms: 25 updates a second (decision D3). */
#define NL_TICK_MS 40u

/** @brief The chip's face with LIGHT OFF: grey. @{ */
#define NL_OFF_R  92u  /**< red */
#define NL_OFF_G 102u  /**< green */
#define NL_OFF_B 114u  /**< blue */
/** @} */

/** @brief The chip's two text colours: near black, the screen's
 *  background, and near white, the screen's text. @{ */
#define NL_INK_DARK_R    3u   /**< near black: red */
#define NL_INK_DARK_G    6u   /**< near black: green */
#define NL_INK_DARK_B   10u   /**< near black: blue */
#define NL_INK_LIGHT_R 242u   /**< near white: red */
#define NL_INK_LIGHT_G 246u   /**< near white: green */
#define NL_INK_LIGHT_B 250u   /**< near white: blue */
/** @} */

/**
 * @brief The light mode of a stored LIGHT value.
 * @param light NST_LIGHT_*; another value is OFF.
 * @return LS_MODE_OFF, LS_MODE_POWER or LS_MODE_TEMP.
 */
ls_mode_t nl_mode(uint8_t light);

/**
 * @brief The strip's inputs from the graph model and the tiles.
 * @param g    The graph model; NULL gives no power and no peak.
 * @param temp The tiles; NULL gives no reading.
 * @param n    Tiles in @p temp.
 * @param in   Receives the inputs; NULL does nothing.
 */
void nl_input(const ng_t *g, const ngv_temp_t *temp, int n, ls_input_t *in);

/**
 * @brief The contrast ratio of two colours, WCAG 2.x.
 * @param a R, G, B.
 * @param b R, G, B.
 * @return (L_hi + 0.05) / (L_lo + 0.05) x 100, rounded: 100 to 2100.
 */
int nl_contrast_x100(const uint8_t a[3], const uint8_t b[3]);

/**
 * @brief Which text colour reads on a face.
 * @param face R, G, B.
 * @return true for the near black text, false for the near white; the
 *         dark one on a tie.
 */
bool nl_ink_dark(const uint8_t face[3]);

/**
 * @brief The LIGHT chip for the top bar.
 * @param light NST_LIGHT_*; another value is OFF.
 * @param lang  RCNODE_LANG_*; another value is English.  German reads
 *              "LICHT:PWR", "LICHT:TEMP" or "LICHT:AUS".
 * @param in    The strip's inputs; NULL counts as no input.
 * @param ch    Receives the chip, always shown; NULL does nothing.
 */
void nl_chip(uint8_t light, uint8_t lang, const ls_input_t *in,
             ngv_chip_t *ch);

/**
 * @brief A cap result as the console writes it.
 * @param r What ls_limit() returned.
 * @return "PASS", "SCALED", "OFF", "REFUSED"; "?" for another value.
 */
const char *nl_cap_name(ls_cap_t r);

/**
 * @brief A light mode as the console writes it.
 * @param m The mode.
 * @return "OFF", "POWER", "TEMPERATURE"; "?" for another value.
 */
const char *nl_mode_name(ls_mode_t m);

#ifdef __cplusplus
}
#endif
