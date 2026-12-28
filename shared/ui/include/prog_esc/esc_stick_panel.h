/**
 * @file
 * @brief ESC STICK: an ESC (electronic speed controller) programmed through its
 * throttle-stick menu, the session MOTOR & ESC > PROGRAM opens from the
 * STICK MENU row of its list (prog_registry.h).
 *
 * The session runs the stick programmer (esc_stick.h).  Like the MOTOR &
 * ESC screen it owns no hardware: the application hands it the bench's
 * state and the supply's samples, and takes back the ARM, DISARM and
 * THROTTLE commands it posts.  The supply is switched through the SUPPLY
 * screen's own ON and OFF.
 *
 * The session is a full-width page set: it lays out over the whole body
 * under MOTOR & ESC's strip row, where the host draws the output strip
 * (PROG_FULL_*).  Its levels, each one home tag up: TIMING or a run on a
 * profile's page, the page, one maker's models, the makers, then out of
 * the session to PROGRAM's list.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esc_stick.h"
#include "motor_screen.h"
#include "prog_registry.h"
#include "settings.h"
#include "supply.h"
#include "tone_link.h"
#include "ui_keypad.h"
#include "ui_screen.h"

/** @brief The page set MOTOR & ESC opens: the registry's STICK MENU row. */
extern const prog_page_set_t esc_stick_pages;

/**
 * @brief Where the session is, for tests: closed, on the list, or on a
 *  profile's page (esc_stick_pages_int.h's STAGE_*).
 *
 * @return STAGE_CLOSED, STAGE_LIST or STAGE_PAGE, as an int
 */
int esc_stick_panel_stage(void);

/**
 * @brief The bench as this frame found it, before the frame's touch: the time,
 * whether it is armed, how many stops have been counted and how many of
 * those an operator pressed (arming_pressed_count()), and whether the
 * IOmcu answers.  A stop count that moved ends the warning's hold,
 * and a run: with STOP when every new stop was pressed, else with BENCH
 * STOPPED.
 *
 * @param now_ms the frame's time, ms
 * @param armed true when the bench is armed
 * @param stops the stops counted
 * @param pressed how many of them an operator pressed
 * @param link_up true when the IOmcu answers
 */
void esc_stick_panel_bench(uint32_t now_ms, bool armed, uint32_t stops,
                             uint32_t pressed, bool link_up);

/**
 * @brief The servo node's ARM card for a run on its outputs, each frame
 *        (bench_pair_waits()): while it waits the run's ARMING waits on the
 *        pair's deadline; its local 3000ms count from the answer; a card
 *        given up or refused ends the ARMING at once.
 * @param node esc_stick_node_t; another value reads as NONE.
 */
void esc_stick_panel_node_card(uint8_t node);

/**
 * @brief A STOP latch was released by its reset: what a stop ends, this
 *        ends.  The warning's hold under way drops, and a run that queued
 *        an ARM the application has not taken ends with STOP, so a hold
 *        begun while the STOP stood never arms after the release.
 */
void esc_stick_panel_stop_released(void);

/**
 * @brief The M5Stack Dial's HOLD on MOTOR & ESC (motor_screen_dial_hold()):
 *        a run under way ends as ABORT ends it, an ARM it queued and the
 *        application has not taken included, so a run in ARMING never
 *        arms after the HOLD.
 * @return true when a run ended.
 */
bool esc_stick_panel_dial_hold(void);
/**
 * @brief Whether a stick run is under way: from HOLD TO RUN's end to the
 *        run's, whose ONs and ARM go back to that hold (run_span.h).
 * @return true while it is.
 */
bool esc_stick_panel_run_on(void);
/**
 * @brief The bench refused an ARM: the run that asked it ends at once with
 *        ESC_STICK_R_NOT_ARMED.  Any other stamp changes nothing.
 * @param ask The stamp of the ARM refused last.
 */
void esc_stick_panel_arm_refused(uint32_t ask);
/**
 * @brief The bench refused a supply ON: a run that waits for its own ends at
 *        once with ESC_STICK_R_NO_POWER.
 * @param count The supply ONs refused, counted; each new one once.
 */
void esc_stick_panel_on_refused(uint32_t count);

/**
 * @brief The output binding, every frame: whether one is read
 * (BIND_READ_OK), and the channels it binds as a throttle
 * (outputs_role_channels(), one bit each).  RUN is refused
 * while none is read or it binds no throttle, and while the supply is the
 * panel's model (supply_screen_model()); the note names which.  Zero at
 * start: nothing is known until the application says.
 *
 * @param read true when a binding is read
 * @param channels the throttle channels, one bit each
 */
void esc_stick_panel_set_throttle(bool read, uint8_t channels);

/** @brief The channel number esc_stick_panel_meter() takes for the servo
 *         node's INA228: past the INA3221's 12. */
#define ESC_STICK_PANEL_NODE_CH 12u

/**
 * @brief The motors are on the servo node (node_motor.h), every frame.  A
 *        run then counts its beeps from the node's INA228 alone (its BENCH
 *        page's current, one window each 50ms, fed with
 *        ESC_STICK_PANEL_NODE_CH): RUN is refused while it reads no
 *        current (INA228 SOURCE not SERVO NODE, or no page within 200ms).
 *        The bench's binding and tap do not count for it.
 * @param node    The motors are on the node.
 * @param reading The node's INA228 reads a current.
 */
void esc_stick_panel_set_node(bool node, bool reading);

/**
 * @brief One supply sample, every one, in the order they were taken.
 *
 * @param st the sample
 */
void esc_stick_panel_supply(const supply_state_t *st);

/**
 * @brief The phase tap as the control task last read it (tone_link_readout()),
 *        every frame.
 *
 * While the tap is enabled on SETUP a stick run's page
 * shows it: its state, the last window's pitch, the last beeps, and the
 * counts of beeps lost and beeps not read.  The pitch and the lost count
 * read "--" while tone_readout_t.read is false.
 *
 * A run started while the capture runs (TONE_STATE_RUNNING, read) counts
 * its beeps from the tap: each frame hands the run the tap's state and the
 * beeps that came in since the last frame, oldest first.  More than
 * TONE_LINK_SHOWN beeps between two frames leave a number out, and the run
 * ends with BEEP LOST.
 *
 * @param r  The readout; NULL changes nothing.
 */
void esc_stick_panel_tone(const tone_readout_t *r);

/** @brief The INA3221's window period, ms (SENSE_WIN_A and SENSE_WIN_B). */
#define ESC_STICK_PANEL_WINDOW_MS 50u

/**
 * @brief One window of the INA3221 channel in the ESC's supply line, each
 *        window once, in order: the lowest channel of a fitted part with a
 *        shunt that watches SUPPLY on SETUP > SENSORS.
 *
 * A run started with no running tap counts its beeps from these windows
 * while one has come in within ESC_STICK_STALE_MS; with neither source RUN
 * is refused.  The windows are timed by their number, ESC_STICK_PANEL_
 * WINDOW_MS apart on the IOmcu's clock.
 *
 * @param channel     The channel, 0 to 11: 0x40 + channel / 3, CH channel % 3 + 1.
 * @param window      The window's number, modulo 65536.
 * @param max_ma      Its highest current, mA; a sample at the top of the
 *                    range is given as INT16_MAX.
 * @param current_ok  It holds current samples.
 */
void esc_stick_panel_meter(unsigned channel, uint16_t window, int32_t max_ma,
                           bool current_ok);

/**
 * @brief A command a stick run asks for, oldest first; true when there was
 *   one.
 *
 * @param out receives the command
 * @return true when there was one
 */
bool esc_stick_panel_poll_cmd(motor_cmd_t *out);

/**
 * @brief The profile of a stick run under way, for the simulated ESC on the
 *  panel's modelled supply; NULL when none is.
 *
 * @return the profile; NULL when none is under way
 */
const esc_profile_t *esc_stick_panel_profile(void);

/**
 * @brief How many stick runs have started, so a new one starts a fresh
 *  simulation.
 *
 * @return the count
 */
uint32_t esc_stick_panel_runs(void);

struct ui_setlist;
/**
 * @brief The SETTINGS list the footer opens on a profile's page: the 14
 *        settings of SET_CAT_STICK (esc_stick_settings.c); for tests and
 *        the renderer.
 * @return The list, open or closed.
 */
const struct ui_setlist *esc_stick_settings_list(void);

struct ui_help_page;
/**
 * @brief The guide's pages over the session as it is now
 *        (esc_stick_guide.c): the list's two, a profile's two, or the
 *        OPTIONS list's.
 * @return The pages, 0 over the keyboard, the warning, the manual steps,
 *         a run and its result.
 */
int esc_stick_help_count(void);
/**
 * @brief Page @p i of those esc_stick_help_count() counts.
 * @param i   The page, from 0.
 * @param out The page, filled.
 * @return False past the last page.
 */
bool esc_stick_help_page(int i, struct ui_help_page *out);

/**
 * @brief The SETTINGS list covers the body, MOTOR & ESC's output strip
 *        included; MOTOR & ESC draws no strip under it.
 * @return Whether the list is open.
 */
bool esc_stick_settings_shown(void);

/**
 * @brief The first refusal that stands against every run as the bench is
 *        now, as a short tag: the supply the panel's model (no PD mini),
 *        the output binding not read, no throttle pin, no beep source.  In
 *        the order RUN's note names them.  MOTOR & ESC > PROGRAM shows it on
 *        the ESC STICK row and the maker list in its header, so the bench's
 *        lack is known before a profile is picked.
 * @return The tag in the language showing, at most 22 cells; NULL while
 *         none stands.
 */
const char *esc_stick_panel_bench_tag(void);

/**
 * @brief A profile's family in the language showing: its family_de where the
 *        profile gives one and German shows, else its English family.
 * @param p The profile, or NULL.
 * @return The text, valid as long as the profile; "" for NULL.
 */
const char *esc_stick_panel_family_text(const esc_profile_t *p);

/**
 * @brief The profile page's crumb trail: ESC STICK, the brand, the model
 *        where @p model names one, and the family in the language showing
 *        (esc_stick_panel_family_text()), in @p cells cells at most.
 *
 * The family shows whole where it fits; else its whole words that fit with
 * " .." after them, never part of a word; else not at all.  A brand and
 * model wider than @p cells alone end in "..", with no family.
 *
 * @param p     The profile, or NULL for "".
 * @param model The model's index in @p p, or -1 for none.
 * @param cells The trail's room, in cells.
 * @param out   Takes the trail.
 * @param n     Bytes of @p out.
 */
void esc_stick_panel_crumb(const esc_profile_t *p, int model, int cells,
                           char *out, size_t n);

