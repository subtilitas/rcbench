/**
 * @file
 * @brief The OFFs a person pressed, counted.  See off_press.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "off_press.h"

/** @brief Those pressed at the panel. */
static uint32_t s_pressed;
/** @brief Those pressed on the servo node, as its view last said. */
static uint32_t s_node;

void off_press_note(void)
{
    ++s_pressed;
}

void off_press_node(uint32_t offs)
{
    s_node = offs;
}

uint32_t off_press_count(void)
{
    return s_pressed + s_node;
}
