/**
 * @file
 * @brief panel_sense.c: the SENSE_MAP page, the windows of the INA3221 and
 *        INA228 channels and the PROG 5V watch's reading.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"
#include "log_cols.h"
#include "sense_link.h"
#include "sense_map_link.h"

/* What SETUP > SENSORS left for the current monitors
 * and the phase tap, read by the control task; panel_sense.c publishes the
 * monitors' from the settings observer. */
/**
 * @brief Take the current monitors' set-up from the settings for the control
 *        task; app_main, from the settings observer.
 */
void            publish_sense(void);

/**
 * @brief The current monitors' set-up SETUP > SENSORS left.
 * @return the set-up
 */
sense_setup_t   sense_wanted(void);

/**
 * @brief The IOmcu's board, version and outputs are recorded for the UI: the
 *        SENSE and SENSE_MAP set-ups are written once a whole frame has seen
 *        them (sense_gate.h).  Control task.
 */
void            sense_settings_owed(void);

/**
 * @brief The output pages were read, or did not read, and s_servo_pins says
 *        so: SENSE and SENSE_MAP are not written while the servo outputs' pins
 *        are not known (sense_gate.h).  Control task.
 * @param known true when the pages were read, with no servo output as well
 */
void            sense_servo_pins_read(bool known);

/**
 * @brief A frame begins, before it reads what a link-up recorded.  app_main.
 * @return the link-up it sees, for sense_frame_end()
 */
unsigned        sense_frame_begin(void);

/**
 * @brief The frame has applied the board to the settings.  app_main.
 * @param up sense_frame_begin()'s answer in this frame
 */
void            sense_frame_end(unsigned up);

/**
 * @brief Whether the set-ups published are of this link-up's board, as
 *        sense_map_service() found it in this poll.  Control task.
 * @return true while they may be written
 */
bool            sense_settings_ours(void);

/** @brief The SENSE_MAP page's module (4.25).  Control task only. */
extern sense_map_link_t s_sense_map;

/**
 * @brief The INA3221 parts' states for SETUP > SENSORS
 *        (sense_map_link_status()'s word).
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_sense_parts;

/**
 * @brief The INA228's state in the same words, sense_map_link_i228()'s.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_sense_i228;

/**
 * @brief The link came up; hand the SENSE_MAP module the minor.
 * @param minor the IOmcu's protocol minor; below 25 nothing is sent
 */
void sense_map_came_up(uint16_t minor);

/** @brief The link went; clear the parts' states and the log's columns. */
void sense_map_lost(void);

/**
 * @brief Serve the SENSE_MAP page, from the poll before sense_link_service();
 *        control task.
 * @param idle whether the map SENSORS asks for may be written
 */
void sense_map_service(bool idle);

/**
 * @brief SENSE_WIN_A and SENSE_WIN_B (4.25): read on every poll after
 *        SERVO_WIN; the window number @p b's servo_window names attached as
 *        its chw, FAST's channel from the ring's window with @p ring.
 *        Control task.
 */
void sense_win_service(void);

/**
 * @brief Attach the SENSE windows to the bench sample.
 * @param b the sample; its servo_window names the window attached as chw
 * @param ring whether FAST's channels come from the ring
 */
void sense_win_attach(bench_state_t *b, bool ring);

/**
 * @brief Each channel's highest current of the windows read since the last
 *        call, and cleared (sense_win_link_take_peaks()); control task.
 * @param out Receives 12 figures, mA, signed.
 * @return Bit c set when channel c has a window in @p out.
 */
uint16_t sense_win_take_peaks(int16_t *out);

/**
 * @brief The log's INA3221 columns for a file opened now (log_cols.h); false
 *        for CH1 to CH3.  Any task.
 * @param out takes the columns; may be NULL
 * @return true when a map in force made the columns, false for CH1 to CH3
 */
bool sense_log_cols(log_cols_t *out);

/**
 * @brief Publish to the PROG 5V box the last window of the INA3221 channel
 *        the held map has watching the ports' 5V, and step the PROG 5V
 *        watch with it (prog5v_lost.h): a 5V that does not come after an
 *        ON, or collapses under it, is an error (bench_error_stop()), with
 *        one alert and one console line; control task.
 */
void prog5v_publish_reading(void);

/**
 * @brief Queue to the stick run the last window of the INA3221 channel in the
 *        ESC's supply line, each window once: the lowest channel of a fitted
 *        part with a shunt that the held map has watching SUPPLY; control
 *        task.
 */
void stick_meter_publish(void);
