/**
 * @file
 * @brief A printer file's facts in the forms the label printer's parts
 *        take that protocols/bleuart does not: the label geometry of
 *        label_bitmap.h from a parsed prn_spec_t (protocols/prnengine), and
 *        the printers built into the firmware.  The profile and the scan's
 *        match are prn_ble.h's.
 *
 * Pure C: no heap, no clock, no I/O.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "label_bitmap.h"
#include "prn_spec.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The label geometry of a spec.
 * @param s   the spec
 * @param out the geometry
 */
void print_geom_of(const prn_spec_t *s, label_geom_t *out);

/** @brief A printer file the firmware carries (prn_builtin.h). */
#define PRINT_BUILTIN_T50M "supvan-t50m-pro"

/**
 * @brief Parse a printer file the firmware carries.
 * @param id  its id, PRINT_BUILTIN_T50M
 * @param out the spec
 * @param err the refusal; code 0 when taken
 * @return false for an id the firmware does not carry (err code 0, line 0)
 *         or a file prn_parse() refuses
 */
bool print_builtin_spec(const char *id, prn_spec_t *out, prn_perr_t *err);

#ifdef __cplusplus
}
#endif
