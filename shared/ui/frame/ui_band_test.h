/**
 * @file
 * @brief The test seam of ui_band.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_band.h"

/**
 * @brief Whether the band names the heartbeat fault HWSTOP: SETUP > PANEL >
 *        Hardware stop (SET_HW_STOP) is ON and @p st carries
 *        LINK_FAULT_HEARTBEAT.
 *
 * The bench's stop button sits in the heartbeat line, so a pressed button
 * and an open wire both clear the line.  The red HWSTOP chip then stands in
 * FAULT's place; the other bits are in its help box, and the FAULT chip
 * returns with them when the line closes.  The bit itself is the IOmcu's,
 * read with STATUS at every bench poll while the chip stands
 * (status_poll_fast(), the same rule); the chip goes on the first band
 * drawn from a bitmap without it.  With the setting OFF the band is as
 * without it.
 * @param st The bench status; NULL is false.
 * @return true while HWSTOP shows.
 */
bool ui_band_hwstop(const ui_bench_status_t *st);

/**
 * @brief Whether the SAFE chip names what a SAFE bench still drives: MOVE
 *        SERVO on the HITEC page (`SAFE MOVE`), else the programming port a
 *        programmer holds (`SAFE PROG n`, `SAFE PROG` with its number not
 *        known), on the warning's amber.  A latched STOP and an arm read
 *        as without it.
 * @param st The bench status; NULL is false.
 * @return true while the chip reads more than SAFE.
 */
bool ui_band_safe_drives(const ui_bench_status_t *st);

/**
 * @brief Whether the OFF button of an output's own screen takes a press now:
 *        OUTPUT OFF and PROG 5V OFF on SUPPLY, RAIL OFF on SERVO NODE.
 *
 * PROG 5V OFF takes none while a programming port holds the supply, and
 * OUTPUT OFF none while a session's power cycle has the output off: STOP is
 * what switches it off then.  Render loop only.
 * @param o the output
 * @return true while it does
 */
bool ui_band_supply_button(band_supply_id_t o);

/**
 * @brief Paragraph @p i of the help bubble of @p chip.
 * @param st   the bench's status
 * @param chip the chip
 * @param i    the paragraph, from 0
 * @return its text until the next call into the band, or NULL past the last
 */
const char *ui_band_help_line(const ui_bench_status_t *st, ui_band_chip_t chip,
                              int i);

/**
 * @brief A chip's label for @p st.
 * @param st the bench status
 * @param chip the chip
 * @param buf room for a formatted label
 * @param n its size, bytes
 * @return the label; "" for a chip with none
 */
const char *ui_band_chip_text(const ui_bench_status_t *st, ui_band_chip_t chip,
                              char *buf, size_t n);

/**
 * @brief The fill and the text colour ui_band_render() draws @p chip in for
 *        @p st, in the theme in force.
 *
 * The armed badge and the FAULT chip draw the dark text of the buttons on
 * bright fills; the other chips draw the theme's text on its sunk panel.
 * @param st The bench status the band shows.
 * @param chip The chip.
 * @param fill The chip's fill, or NULL.
 * @param ink The chip's text colour, or NULL.
 * @return False, with both untouched, for @p st NULL or a chip that is not
 *         one of the band's.
 */
bool ui_band_chip_colors(const ui_bench_status_t *st, ui_band_chip_t chip,
                         gfx_color_t *fill, gfx_color_t *ink);
