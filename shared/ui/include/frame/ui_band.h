/**
 * @file
 * @brief The status band: the bench state on every screen, and the STOP control
 * that works from every screen.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "ui_screen.h"
#include "ui_text.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Where STOP is drawn, in panel coordinates.  What takes its press
 *        is ui_band_stop_area().
 *
 * @return the rectangle
 */
gfx_rect_t ui_band_stop_rect(void);

/**
 * @brief What takes a press on STOP, in panel coordinates: the button and
 *        the glass above it and right of it, x 850 to 1023 and y 0 to 53.
 *        A finger on the edge of the glass there presses STOP.
 *
 * @return the rectangle
 */
gfx_rect_t ui_band_stop_area(void);

/**
 * @brief What STOP looks like beyond the bench's status.
 *
 * Unlatched, STOP is a red button.  With ui_bench_status_t.stop_latched it
 * stays filled red inside a 3px frame of the text's colour (UI_C_TEXT), as a pressed
 * emergency stop inside its ring, and reads STOPPED over HOLD 2s TO RESET.
 * The reset's hold fades the fill to the frame's colour across UI_HOLD_S
 * (2s) and flashes when the reset is done (stop_hold.h).
 */
typedef struct {
    bool  pressed;  /**< a press is on STOP                     */
    float held_s;   /**< the reset's hold, s; 0 for none        */
    int   flash_ms; /**< the hold's flash still to run, ms      */
} ui_band_stop_t;

/** @brief What the band shows of the screen guide (ui_help.h). */
typedef enum {
    UI_BAND_GUIDE_NONE = 0, /**< no "?": the screen has no guide pages   */
    UI_BAND_GUIDE_SHOWN,    /**< "?" in the accent colour                */
    UI_BAND_GUIDE_OPEN,     /**< "?" on the accent: the guide is open    */
} ui_band_guide_t;

/**
 * @brief Where the guide's "?" chip is, in panel coordinates: 40 x 44px,
 *        8px left of STOP, x 802 to 842.  The other chips start left of
 *        it whether it is drawn or not.
 * @return The rect.
 */
gfx_rect_t ui_band_guide_rect(void);

/**
 * @brief Whether a touch lands on the "?" chip: across the band's height
 *        and 2px either side, as the other chips.
 * @param x The touch's panel x.
 * @param y The touch's panel y.
 * @return true on the chip, drawn or not; the router asks only while it
 *         is drawn.
 */
bool ui_band_guide_at(int x, int y);

/**
 * @brief The mode the band names: BENCH while the link is up and the panel drives
 * the IOmcu's outputs, SIM while it runs on its own models.  Mode
 * names, so English in every language.
 *
 * @param link_up true while the link is up
 * @return the name
 */
const char *ui_band_mode(bool link_up);

/**
 * @brief LA: the mode the band names in place of BENCH while the IOmcu runs
 * its logic analyser image (LINK_CAP_LA_IMAGE): it drives no output, and
 * SETUP > IOMCU holds its capture.  A mode name, so English in every
 * language.
 *
 * @return the name
 */
const char *ui_band_mode_la(void);

#ifdef RCBENCH_TOUCH_INJECTOR
/**
 * @brief INJECT: the mode a panel built with RCBENCH_TOUCH_INJECTOR names in place
 * of BENCH and SIM while a touch injector (testbench/touch-injector) is
 * attached.  A mode name, so English in every language.  A build with
 * RCBENCH_TOUCH_INJECTOR=OFF has neither this nor INJECT's bubble text.
 *
 * @return the name
 */
const char *ui_band_mode_inject(void);
#endif

/**
 * @brief The armed chip's label for @p roles: ARMED MOTOR, ARMED SERVO, or
 *        ARMED for both and for none.
 *
 * English in every language, as STOP and the other controls are.  With a
 * stop latched the chip reads STOP in place of SAFE and ARMED.
 * @param roles UI_ARMED_* bits
 * @return the label
 */
const char *ui_band_armed_label(uint8_t roles);

/**
 * @brief The label for the IOmcu's refused link frames, "Rejected link
 * frames: N" in the language in force, into @p out of @p n bytes: the one place it
 * is built.  MOTOR & ESC shows it in its header strip.  False, with @p out
 * empty, while the link is down or the count (st->link_refused) is 0, so an
 * IOmcu older than 4.21, which sends no count, shows no label.
 *
 * @param st the bench's status
 * @param out receives the label
 * @param n its size, bytes
 * @return true when there are refused frames and the label was written
 */
bool ui_link_refused_label(const ui_bench_status_t *st, char *out, size_t n);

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
 * @brief The status's prog_port from a held port as prog5v_box_held_port()
 *        gives it.
 * @param held 0 to 3, PROG5V_HELD_SOME or PROG5V_HELD_NONE.
 * @return 1 to 4, UI_PROG_PORT_SOME, or 0 for none.
 */
uint8_t ui_band_prog_port(uint8_t held);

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
 * @brief The alert for a switch to ARMED the IOmcu refused, built from its
 *        STATUS fault bitmap at the refusal.
 *
 * LINK_FAULT_HEARTBEAT is the usual cause on a bench being built: the wire
 * from IO28 of the panel's P3 to GPIO 3 of the IOmcu is open, or the stop
 * button in it is pressed.  The alert names both and the chip the band
 * shows for it, HWSTOP with SETUP > PANEL > Hardware stop ON (the rule of
 * ui_band_hwstop()), FAULT 10 otherwise.  Any other bit stands on the FAULT
 * chip, and the alert sends the operator there.  With no bit set the alert
 * is the bare refusal: there is no chip to tap.
 * @param faults  The IOmcu's STATUS fault bitmap (link_fault_t bits).
 * @param hw_stop SETUP > PANEL > Hardware stop (SET_HW_STOP).
 * @return The alert's text ID.
 */
ui_text_id_t ui_band_arm_refused(uint16_t faults, bool hw_stop);

/**
 * @brief Where @p chip is drawn for @p st, in panel coordinates, into @p out (which
 * may be NULL).  False when @p st draws no such chip: no FAULT chip while
 * the bitmap is 0, no clock before a run, no mode chip without a mode.
 *
 * @param st the bench's status
 * @param chip the chip
 * @param out receives the rectangle; may be NULL
 * @return true when the band draws the chip
 */
bool ui_band_chip_rect(const ui_bench_status_t *st, ui_band_chip_t chip,
                       gfx_rect_t *out);

/**
 * @brief The chip a touch lands on.
 *
 * A chip is hit across the band's whole height and 2px either side, half
 * the gap to the next one; STOP, the home tag and "?" are not chips.
 * @param st The bench status the band shows.
 * @param x The touch's panel x.
 * @param y The touch's panel y.
 * @return The chip, or UI_BAND_CHIP_NONE.
 */
ui_band_chip_t ui_band_chip_at(const ui_bench_status_t *st, int x, int y);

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
 * @brief The help bubble of @p chip for @p st, in panel coordinates: under
 *        the band, at the chip's left edge, moved left as far as the panel's
 *        right edge needs, and as tall as its text.
 *
 * FAULT's and HWSTOP's span the panel, so a line per bit has room.
 * @param st   The bench status.
 * @param chip The chip.
 * @param out  The bubble, filled; may be NULL.
 * @return False when the chip is not drawn.
 */
bool ui_band_help_rect(const ui_bench_status_t *st, ui_band_chip_t chip,
                       gfx_rect_t *out);

/**
 * @brief Draw the help bubble of @p chip for @p st: the chip's label as its title,
 * then what the state means for the bench and what to do about it, in the
 * language showing.  Built from @p st each time, so it follows the state.
 *
 * @param c the canvas to draw on
 * @param st the bench's status
 * @param chip the chip
 */
void ui_band_help_render(gfx_canvas_t *c, const ui_bench_status_t *st,
                         ui_band_chip_t chip);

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

/**
 * @brief A number for what ui_band_render() draws from the same arguments:
 *        the title, the home tag's and STOP's presses, the theme, and every
 *        chip's place, label and colours.  Two calls that return the same
 *        number draw the same band, so the router repaints a buffer's band
 *        only when the number moves (ui_router_render()).
 * @param title the current screen's title, or NULL
 * @param show_home whether the title is the home tag
 * @param st the bench's status, or NULL
 * @param stop STOP's press and hold, or NULL for none
 * @param home_pressed the home tag is pressed
 * @param guide what the band shows of the guide
 * @return the number, a 32-bit FNV-1a hash
 */
uint32_t ui_band_key(const char *title, bool show_home,
                     const ui_bench_status_t *st, const ui_band_stop_t *stop,
                     bool home_pressed, ui_band_guide_t guide);

/**
 * @brief Draw the band.
 * @param c            The panel's canvas.
 * @param title        The current screen's title, or NULL on the splash,
 *                     which has no home tag and no bench status.
 * @param show_home    Whether the title is the home tag.
 * @param st           The bench's status, or NULL.
 * @param stop         STOP's press and hold, or NULL for none.
 * @param home_pressed The home tag is pressed.
 * @param guide        What the band shows of the screen guide.  With the
 *                     guide open the home tag is not drawn: the guide's
 *                     PREV and NEXT take its place (ui_help_render_nav()).
 */
void ui_band_render(gfx_canvas_t *c, const char *title, bool show_home,
                    const ui_bench_status_t *st, const ui_band_stop_t *stop,
                    bool home_pressed, ui_band_guide_t guide);

#ifdef __cplusplus
}
#endif
