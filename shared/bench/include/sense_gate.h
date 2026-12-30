/**
 * @file
 * @brief Whether the settings published for the current monitors are those of
 *        the board of this link-up.
 *
 * A board that solders the monitors holds their pins, FITTED and WATCHES rows,
 * and the UI's task takes them over in the frame after a link-up.  What is
 * published before that is the set-up of the board before, or of none: the
 * IOmcu refuses it, or saves it to its flash.  The gate counts the link-ups;
 * the UI's frame says which one it has seen, and SENSE and SENSE_MAP are
 * written only while that is the newest.
 *
 * Any board opens it, known or not, as every frame answers: nothing here asks
 * which board it is.  A frame begun before a link-up does not open it.
 *
 * The servo outputs' pins choose the INA3221 channel read at 1kHz on a board
 * that solders the part.  While the output pages have not been read the pins
 * are not known, which is not the same as none, and the gate stays shut.
 *
 * The control task closes and asks; the UI's task begins and ends its frames.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdatomic.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The gate; all zero is a panel no IOmcu has answered yet. */
typedef struct {
    atomic_uint ups;     /**< link-ups so far; the control task's       */
    atomic_uint seen;    /**< the link-up a whole frame has seen; the
                              UI task's                                 */
    atomic_bool no_pins; /**< the output pages did not read: the servo
                              outputs' pins are not known               */
} sense_gate_t;

/**
 * @brief A link-up, or another version of the board: closed until a frame
 *        begun from here on has ended.  Called once the board, its version
 *        and its outputs are recorded for the UI.
 *
 * @param g The gate.
 */
void sense_gate_close(sense_gate_t *g);

/**
 * @brief Whether the output pages have been read, once their pins, none
 *        included, are recorded for the UI.  Not read: shut.  Read after that:
 *        shut until a frame begun from here on has ended.
 *
 * @param g     The gate.
 * @param known true when the pages were read.
 */
void sense_gate_pins(sense_gate_t *g, bool known);

/**
 * @brief A frame of the UI begins, before it reads what a link-up recorded.
 *
 * @param g The gate.
 * @return The link-up this frame sees, for sense_gate_frame_end().
 */
unsigned sense_gate_frame_begin(sense_gate_t *g);

/**
 * @brief The frame has applied the board and published the settings.
 *
 * @param g  The gate.
 * @param up sense_gate_frame_begin()'s answer in this frame.
 */
void sense_gate_frame_end(sense_gate_t *g, unsigned up);

/**
 * @brief Whether the set-up published is this link-up's.  Asked before the
 *        set-up is copied.
 *
 * @param g The gate.
 * @return true while SENSE and SENSE_MAP may be written from it.
 */
bool sense_gate_open(sense_gate_t *g);

#ifdef __cplusplus
}
#endif
