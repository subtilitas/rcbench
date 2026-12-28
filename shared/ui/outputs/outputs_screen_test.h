/**
 * @file
 * @brief The test seam of outputs_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "outputs_screen.h"

/**
 * @brief A binding read from the IOmcu, or one the screen is posed with.
 * The screen then holds a confirmed binding and takes edits.  A binding for
 * another board than the one shown selects OFF, whatever was selected,
 * unless @p b names a protocol its pins do not.
 *
 * @param b the binding
 */
void outputs_screen_set_binding(const outbind_t *b);

/**
 * @brief The state of the cell of catalogue entry @p index and the line printed
 * under its GPIO name, as the screen draws them.  @p label may be NULL.
 *
 * @param index the catalogue entry
 * @param label receives the line; may be NULL
 * @param cap its size, bytes
 * @return the cell's state
 */
outputs_cell_t outputs_screen_cell(uint8_t index, char *label, size_t cap);

/**
 * @brief The line under the protocol that says why no pin can be ticked, or why the
 * PWM pin last tapped cannot be (outputs_clash_reason()), until another pick
 * or tick, as the screen draws it in the language in force; an empty string
 * when there is none.  Returns whether there is one.
 *
 * @param buf receives the line
 * @param cap its size, bytes
 * @return true when there is a line
 */
bool outputs_screen_reason(char *buf, size_t cap);

/**
 * @brief The pins function @p which holds now, bit n GPIO n; 0 for none or
 *  OUTPUTS_IFACE_NONE.
 *
 * @param which the function
 * @return the pins, bit n for GPIO n
 */
uint64_t outputs_iface_pins(outputs_iface_t which);
