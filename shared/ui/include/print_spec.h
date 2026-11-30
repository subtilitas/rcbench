/**
 * @file
 * @brief A printer file's facts in the forms the label printer's parts
 *        take: the Bluetooth LE profile of protocols/bleuart and the label
 *        geometry of label_bitmap.h, both from a parsed prn_spec_t
 *        (protocols/prnengine), and the printers built into the firmware.
 *
 * The profile:
 *
 * - the `service` UUID, a 16-bit one in the 128 bits of the Bluetooth
 *   base;
 * - `chr rx` the STREAM, `chr cmd` the CMD, `chr other` named only; a
 *   `chr data` of its own is refused (the central writes one
 *   characteristic), one equal to `cmd` is taken;
 * - a characteristic whose UUID is 16 bits, or 16 bits in the 128 of the
 *   Bluetooth base, matches in both forms, as the T50M Pro declares its
 *   own;
 * - `conn` the connect's parameters, the central's scan while connecting;
 * - the first `match oui` the scan's address prefix; with none, a scan
 *   lists a device for the service;
 * - `cccd next` as the profile's cccd_next.
 *
 * Pure C: no heap, no clock, no I/O.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bleuart.h"
#include "label_bitmap.h"
#include "prn_spec.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A profile and the bytes it points to.  Built in place: its
 *         pointers name its own members, so it is not copied. */
typedef struct {
    bleu_profile_t p;                    /**< the profile */
    uint8_t svc[16];                     /**< the service, least significant
                                              byte first */
    uint8_t chr[BLEU_CHR_MAX][16];       /**< 128-bit characteristic UUIDs */
    uint8_t oui[3];                      /**< the address prefix */
} print_prof_t;

/**
 * @brief Build the profile of a spec.
 * @param s   the spec, prn_spec_check()'s
 * @param out the profile; zeroed on a refusal
 * @return false for a spec the central cannot serve (a `data`
 *         characteristic of its own, no `rx` or `cmd`), or a profile
 *         bleu_profile_valid() refuses
 */
bool print_profile_of(const prn_spec_t *s, print_prof_t *out);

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
