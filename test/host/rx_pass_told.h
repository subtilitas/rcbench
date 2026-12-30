/**
 * @file
 * @brief The pass-through's module as it is once the screens have followed a
 *        reading of the outputs, for the suites that have no outputs.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "rx_pass_link.h"

/** @brief The map is of the binding the IOmcu holds. */
static inline void rx_pass_told(rx_pass_link_t *l)
{
    rx_pass_map_of_post(l->bind_no);
    l->map_no = l->bind_no;
}
