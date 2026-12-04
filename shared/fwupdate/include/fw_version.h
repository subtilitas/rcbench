/**
 * @file fw_version.h
 * @brief A release number, MAJOR.MINOR.PATCH or MAJOR.MINOR.PATCH-rcN: read
 *        from text, compared and written.
 *
 * The form is the tag's without its "v" (tools/release_kind.py): MAJOR,
 * MINOR and PATCH each 0 to 65535; N of a release candidate 1 to
 * FW_VERSION_RC_MAX, after a lower-case "-rc", without a leading zero.
 * The order: X.Y.Z-rc1 < X.Y.Z-rc2 < X.Y.Z, and X.Y.(Z-1) < X.Y.Z-rcN; a
 * final release counts as rc 0 and sorts above every rc of its number.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 * The panel's update checks (fw_image.h, fw_release.h), the device
 * updates (devimg.h, devupd.h) and the screens that print a version link
 * it.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_FW_VERSION_H
#define RCBENCH_FW_VERSION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The largest release-candidate number N of MAJOR.MINOR.PATCH-rcN:
 *        255, one byte, the width of each version number the Bluetooth LE
 *        status messages of the nodes and the Dial carry.
 */
#define FW_VERSION_RC_MAX   255u
/** @brief The longest version text, "65535.65535.65535-rc255", with its
 *         terminator, bytes. */
#define FW_VERSION_TEXT_MAX 24u

/**
 * @brief A release number, MAJOR.MINOR.PATCH or MAJOR.MINOR.PATCH-rcN.
 *
 * rc 0 is the final release; 1 to FW_VERSION_RC_MAX a release candidate
 * of it, which sorts below it (fw_version_cmp()).  Four 16-bit fields, no
 * padding: two versions compare equal by memcmp() when their numbers do.
 */
typedef struct {
    uint16_t major; /**< MAJOR */
    uint16_t minor; /**< MINOR */
    uint16_t patch; /**< PATCH */
    uint16_t rc;    /**< N of -rcN; 0 for the final release */
} fw_version_t;

/**
 * @brief Parses "MAJOR.MINOR.PATCH" or "MAJOR.MINOR.PATCH-rcN" from at most
 *        @p n bytes of @p text: digits only, each number 0 to 65535; N 1 to
 *        FW_VERSION_RC_MAX without a leading zero, after a lower-case
 *        "-rc"; terminated by '\0' or by the end of the field.
 *
 * Anything else ("4184795", "0.19.0-dirty", "1..2", "0.24.0-rc0",
 * "0.24.0-RC1", "0.24.0rc1") is false.
 *
 * @param text the version text
 * @param n the bytes of @p text that may be read
 * @param out the version, written on success
 * @return true when the text parses
 */
bool fw_version_parse(const char *text, size_t n, fw_version_t *out);

/**
 * @brief Reads the "-rcN" that may end a version text.
 *
 * @param s   the text after PATCH, not terminated
 * @param n   its bytes; 0 for a final release
 * @param rc  receives N, or 0 for a final release
 * @return true when the @p n bytes are nothing or "-rc" and N, 1 to
 *         FW_VERSION_RC_MAX, without a leading zero
 */
bool fw_version_parse_rc(const char *s, size_t n, uint16_t *rc);

/**
 * @brief Compares two versions: MAJOR, MINOR, PATCH by number, then a
 *        release candidate below its final release and rcN below rcN+1.
 * @param a the first version
 * @param b the second version
 * @return negative, zero or positive as @p a is older, the same or newer
 */
int fw_version_cmp(fw_version_t a, fw_version_t b);

/**
 * @brief Compares MAJOR, MINOR and PATCH alone: for a version read from a
 *        device whose message carries no rc (the IOmcu's IDENTITY page, the
 *        nodes' and the Dial's Bluetooth LE status, BLE OTA).
 * @param a the first version
 * @param b the second version
 * @return negative, zero or positive as @p a is older, the same or newer
 */
int fw_version_cmp_base(fw_version_t a, fw_version_t b);

/**
 * @brief Writes "MAJOR.MINOR.PATCH", and "-rcN" for a release candidate.
 * @param v   the version
 * @param out receives the text, terminated
 * @param n   bytes of @p out; FW_VERSION_TEXT_MAX takes every version
 * @return false when @p out is NULL, @p n is 0 or the text does not fit
 */
bool fw_version_format(fw_version_t v, char *out, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_FW_VERSION_H */
