/**
 * @file
 * @brief The test seam of servo_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_screen.h"

/**
 * @brief The function a router screen shows.
 * @param id The screen.
 * @return Its function; SERVO_FN_HUB for SCREEN_SERVO and for every screen
 *         that is not a SERVO function screen.
 */
servo_fn_t servo_fn_of_screen(ui_screen_id_t id);

/** @brief The SETTINGS list of the hub and the function screens, for the
 *         tests. @return the list */
const struct ui_setlist *servo_screen_list(void);

/**
 * @brief SERVO NODE's tile line: the bound node's name and its word
 *        (wireless_pane_srv_word()), or NO SERVO NODE BOUND.
 * @param buf  Takes the line.  @param n Its size.
 * @param grey Takes whether the tile is grey: SERVO NODE OFF in SETUP or
 *             no node bound; a tap on it then names SETUP > WIRELESS.
 * @param ink  Takes the line's colour; may be NULL.
 * @return buf.
 */
const char *servo_hub_node_line(char *buf, size_t n, bool *grey,
                                gfx_color_t *ink);

/**
 * @brief Hub tile @p i's rectangle in the body: 328 x 96px at x 10, 348 and
 *        686, y 116, 222 and 328; PLANE's 1004 x 96px at x 10, y 10.
 * @param i The tile, 0 for LIVE.
 * @return Its rectangle; an empty one past the last.
 */
gfx_rect_t servo_hub_tile_rect(int i);

/**
 * @brief Whether hub tile @p i is grey: KST and HITEC while the registry
 *        row of their programmer is not live.
 * @param i   The tile, 0 for LIVE.
 * @param why Takes the reason, "" for none; may be NULL.
 * @param n   Its size.
 * @return True while the tile takes no tap.
 */
bool servo_hub_tile_refused(int i, char *why, size_t n);

/**
 * @brief Hub tile @p i's line under its name.  TEST's names the steps a run
 *        started now takes, as TEST's READY card does: `4.8-6.0V,
 *        BROWN-OUT` with HV SERVO off, 7.4V and 8.4V only with it on, NO
 *        STEP CHOSEN with none.
 * @param i   The tile, 0 for LIVE.
 * @param buf Takes TEST's line.
 * @param n   Its size.
 * @return The line, at most 31 cells; "" past the last tile.
 */
const char *servo_hub_tile_line(int i, char *buf, size_t n);

/**
 * @brief Whether the SERVO screen owns the surface role now: its ARM asked,
 *        pending or given, or a step sequence, limit run or RUDDER AUTO run
 *        under way.
 * @return true while it does.
 */
bool servo_screen_holds_surface_role(void);

/**
 * @brief What the output is actually doing, from the bench or from the model.
 *  @p current_a is not shown: the CURRENT row reads the servo rail's meter
 *  (servo_screen_source()).
 *
 * @param position_us the output's pulse width, us
 * @param current_a the output's current, A
 * @param valid the reading is valid
 */
void servo_screen_feedback(uint16_t position_us, float current_a, bool valid);

/**
 * @brief Commanded pulse width, for the application and for tests.
 *
 * @return the pulse width, us
 */
uint16_t servo_screen_commanded(void);

/**
 * @brief The keypad over the left column: a set point's, a settings row's
 *        or TRIM's, which is signed; for tests and the renderer.
 * @return The keypad, open or closed.
 */
const ui_keypad_t *servo_screen_keypad(void);

/**
 * @brief The AUTOMATIC TEST card's summary over START TEST, as it is drawn:
 *        the steps a run started now takes and the length of each, as
 *        "4.8V, 6.0V, BROWN-OUT, 60s EACH", in the language in force.
 * @param out  takes the line
 * @param size bytes at @p out
 */
void servo_screen_test_summary(char *out, size_t size);

/**
 * @brief The pulse width the solid arm is drawn at: measured, or without
 *  feedback the drawing's estimate of the output.  For tests.
 *
 * @return the pulse width, us
 */
uint16_t servo_screen_drawn(void);

/**
 * @brief The frame rate and the type in force, for the application and tests.
 *
 * @return the frame rate, Hz
 */
uint16_t servo_screen_frame_hz(void);

/**
 * @brief The name of the servo profile in force.
 * @return the name
 */
const char *servo_screen_type_name(void);

/**
 * @brief One sample of the supply that feeds the servo.  The automatic test reads
 * every one: as its reading in a run on the PD mini or the model, and for
 * the supply's state alone in a run on the INA3221.  While the servo rail's
 * meter is not the INA3221
 * (servo_screen_source()) it is also the rail's reading: the CURRENT row,
 * the line over the plot and one point of the plot.
 *
 * @param s the sample
 */
void servo_screen_supply(const supply_state_t *s);

/**
 * @brief How many points the power plot holds.  For tests.
 *
 * @return the points
 */
int   servo_screen_power_points(void);

/** @brief A point of the power plot, the newest at @p back 0. */
float servo_screen_power_sample(int series, int back);

/**
 * @brief The seconds a power plot @p w columns wide shows, one sample a
 *        column: 0.05s a column for the local meters, the node stream's
 *        period (0.05s or 0.1s) for a node target.
 * @param w The plot's width, columns.
 * @return The span, s.
 */
float servo_screen_power_span_s(int w);

/**
 * @brief The OUTPUT page's note while a rate is SERVO_RATE_IN_FORCE: two lines
 *        into
 * @p l1 and @p l2 of @p size bytes each, for the rate @p hz, the drive
 * @p target / @p gpio / @p pwm (as servo_screen_set_drive()) and the PWM
 * TARGET setting @p setting (SET_SERVO_TARGET: 0 OUTPUTS, 1 PROG PORT, the
 * target the panel asks for).  The first line names the target the
 * IOmcu holds, not the setting: "Active: OUTPUTS run at 50Hz.",
 * "Active: GPIO 13 PROG PORT 1 runs at 560Hz.", the port without a known pin,
 * or the target not known (the page not known).  With no link it names no
 * rate: "No link: the rate in force is not known.".  The second line
 * says "The PORT chosen is not active." while the setting and the
 * drive differ, "PORT PWM is OFF" while the port renders no pulse, else
 * that a PPM output keeps its own frame.  Returns which line is the
 * warning: the second for a setting and a drive that differ or a port with
 * its pulse off, else the first for no link, the target not known or a port
 * without a known pin.  Neither line is written with a NULL buffer or a
 * @p size of 0, and SERVO_NOTE_NEWS is returned.
 *
 * @param l1 out: the first line
 * @param l2 out: the second line
 * @param size the size of each, bytes
 * @param hz the rate in force
 * @param target the drive's target, as servo_screen_set_drive()
 * @param gpio the drive's pin, as servo_screen_set_drive()
 * @param pwm whether the port renders a pulse, as servo_screen_set_drive()
 * @param setting SET_SERVO_TARGET: 0 OUTPUTS, 1 PROG PORT
 * @return which line warns; both take the warning colour then
 */
servo_note_t servo_in_force_note(char *l1, char *l2, size_t size, uint16_t hz,
                                 uint8_t target, uint8_t gpio, bool pwm,
                                 int setting);

/**
 * @brief The task the strip shows, a ui_wb_task_t.  For tests.
 *
 * @return the task
 */
int servo_screen_task(void);

/**
 * @brief The PORT button's line, for tests: what the function screens
 *        drive, as servo_target_line() words it for the screen's drive.
 * @param out  Takes the line.
 * @param n    Its size.
 * @return Whether it takes the warning colour.
 */
bool servo_screen_port_line(char *out, size_t n);

/**
 * @brief The frame rate's note, for tests: whether the rate reached the
 *        pins, what the IOmcu runs at it, in two lines.  The hub list's
 *        OUTPUT heading shows one of them.
 * @param l1 Takes the first line.
 * @param l2 Takes the second.
 * @param n  The size of each.
 * @return Whether it takes the warning colour.
 */
bool servo_screen_rate_note(char *l1, char *l2, size_t n);

/**
 * @brief The PORT button's choice, for tests.
 * @return Its entries' count while it shows (OUTPUTS, then PROG PORT 1 to
 *         4), -1 while it does not.
 */
int servo_screen_port_choices(void);

/**
 * @brief Entry @p i of the PORT button's choice, for tests.
 * @param i       The entry, 0 for OUTPUTS.
 * @param refused Takes whether the carrier refuses it; may be NULL.
 * @return Its label, the refusal line on a refused one; "" past the last.
 */
const char *servo_screen_port_choice(int i, bool *refused);

/**
 * @brief Entry @p i's rectangle in the body, of the PORT list or the SERVO
 *        list (one column each), for tests.
 * @param i The entry.
 * @return Its rectangle.
 */
gfx_rect_t servo_screen_port_choice_rect(int i);

/**
 * @brief Which page of rows shows, one level down from its screen.  For
 *        tests.
 * @return 0 none, 1 KST's EXPERT MODE.  TEST's and LIMIT RUN's settings
 *         are lists (servo_screen_list())
 */
int servo_screen_run_settings(void);

/**
 * @brief Whether the TARGET row takes no press: the bench ARMED, a sweep (running
 * or paused) or a run under way, the servo programmer holding the port.
 * The row names the target all the same.
 *
 * @return true when it takes no press
 */
bool servo_screen_target_locked(void);

/**
 * @brief Whether ARM's hold on LIVE, SWEEP or RUDDER switches a part on
 *        before it arms: PORT PWM on a PROG PORT, the carrier's PROG 5V,
 *        the PD mini's output where it feeds the servo.
 * @return true while one of them reads off; false on any other screen
 */
bool servo_screen_arm_switches(void);

/**
 * @brief Whether SERVO asks to restore the operator's set points onto the
 *        live output a programming port left on
 *        (supply_screen_restore_offer()), as the question or, after YES to
 *        a voltage above 6.0V, as the HV warning.
 * @return true while it asks
 */
bool servo_screen_asks_restore(void);

/**
 * @brief How far the sweep's curve clock is from its phase 0, paused or not.
 *  For tests, which stand in for the panel's timing.
 *
 * @return the curve clock, ms
 */
uint32_t servo_screen_curve_ms(void);

/**
 * @brief Set the commanded angle without a touch event, for the application and
 * for tests.  A position like the dial's: taken on an armed bench, and
 * refused with nothing changed on a disarmed one.
 *
 * @param deg the angle, degrees from center
 */
void servo_screen_set_commanded(float deg);

/**
 * @brief The limit run's phase (servo_limrun_phase_t), for the tests.
 *
 * @return the phase
 */
int servo_screen_limit_phase(void);

/** @brief AUTO's phase, for the tests.
 *  @return a servo_rauto_phase_t, as an int */
int servo_screen_rauto_phase(void);

/** @brief The servo family a limit run started now takes, LIMIT RUN's
 *         own SERVO (SET_LIMIT_FAMILY), for the tests.
 *  @return a servo_limrun_family_t, as an int */
int servo_screen_limit_family(void);

/** @brief The servo family a RUDDER AUTO run started now takes, RUDDER
 *         AUTO's own SERVO (SET_RAUTO_FAMILY), for the tests.
 *  @return a servo_rauto_family_t, as an int */
int servo_screen_rauto_family(void);

/** @brief The choice list a READY card's SERVO row (LIMIT RUN, RUDDER
 *         AUTO) or SERIES row (HITEC) opens, for the tests.
 *  @return its entries' count while it shows, -1 while it does not */
int servo_screen_family_choices(void);

/** @brief Entry @p i of that list, for the tests; its rectangle is
 *         servo_screen_port_choice_rect()'s.
 *  @param i the entry, 0 for KST/CHASERVO or D SERIES
 *  @return its label, "" past the last */
const char *servo_screen_family_choice(int i);

/** @brief Why the SERVO row of the screen shown takes no pick now, for
 *         the tests.
 *  @return the reason, NULL while it takes one */
const char *servo_screen_family_refused(void);

/** @brief SERVO PULSES for the session, for the tests.
 *  @return true while it reads 1000-2000 */
bool servo_screen_limit_pulses(void);

/** @brief Why a limit run cannot start now, ARM + START's steps aside:
 *         the gate's first text, for the tests.
 *  @return the text, or NULL */
const char *servo_screen_limit_blocked(void);

/** @brief SEARCH + PROGRAM chosen in LIMIT RUN's list, for the tests.
 *  @return true while MODE reads SEARCH + PROGRAM */
bool servo_screen_limit_prog(void);

/**
 * @brief LIMIT RUN's left card, its state line @p i as it reads now, for
 *        the tests.
 * @param i   the line, from 0
 * @param buf takes it
 * @param n   its size
 * @return @p buf; "" past the last
 */
const char *servo_screen_limit_line(int i, char *buf, size_t n);

/**
 * @brief The top of LIMIT RUN's state line @p i as drawn now, in the body's
 *        coordinates, for the tests: the report's line beside GRAPH stands
 *        half a pitch lower, and the lines after it a pitch lower.
 * @param i the line, from 0
 * @return its top, px; past the last, where a line more would stand; -1
 *         for a negative @p i
 */
int servo_screen_limit_line_y(int i);

/**
 * @brief GRAPH on the result card shown -- LIMIT RUN's, RUDDER AUTO's or
 *        the run's box on TEST -- in the body's coordinates, for the tests.
 * @return the key; empty where none takes a press
 */
gfx_rect_t servo_screen_graph_rect(void);

/**
 * @brief The number of the files the run's items went to, and whether the
 *        card took the .TXT whole.
 *
 * The files are ATESTnnn.CSV and, with REPORT, ATESTnnn.TXT; a limit run's
 * LIMITnnn.TXT; or AUTO's RUDDRnnn.CSV and RUDDRnnn.TXT.  Ignored for a
 * run started with USER LOGS off, which sent the logger nothing.
 * @param number the number; -1 when the card took none
 * @param report whether the card took the .TXT whole
 */
void servo_screen_test_files(int number, bool report);
