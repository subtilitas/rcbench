/**
 * @file
 * @brief The firmware version, as one number both images and the host suite
 * agree on.
 *
 * It lives beside the link because its only job is to travel: the IOmcu
 * publishes it on the identity page and the panel prints what came back, so
 * the version on the wire and the version in the changelog are the same
 * claim.  Before this existed both images reported 0.0.0 while the repository
 * said otherwise, which is the kind of disagreement nobody notices until a
 * board in the field is asked what it is running.
 *
 * The IDENTITY page carries MAJOR, MINOR and PATCH in registers 2 to 4 and,
 * from protocol 4.50, RCBENCH_VERSION_RC in register 9
 * (LINK_ID_FIRMWARE_RC); RCBENCH_VERSION_STRING is the text of all four (the
 * images' esp_app_desc_t.version).
 *
 * `tools/check_docs.py` holds these numbers to the newest heading in
 * CHANGELOG.md ("## 0.24.0-rc1 - " for a release candidate), so cutting a
 * release without moving them fails the build rather than shipping a lie.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_VERSION_H
#define RCBENCH_VERSION_H

/** @brief The release's MAJOR number. */
#define RCBENCH_VERSION_MAJOR 0
/** @brief The release's MINOR number: odd testing, even stable. */
#define RCBENCH_VERSION_MINOR 24
/** @brief The release's PATCH number. */
#define RCBENCH_VERSION_PATCH 1
/**
 * @brief The release candidate's number N of MAJOR.MINOR.PATCH-rcN, 1 to
 * 255 (FW_VERSION_RC_MAX in fw_version.h); 0 for the final release.  A
 * release candidate is tagged vMAJOR.MINOR.PATCH-rcN, is always a GitHub
 * pre-release and sorts below its final release.
 */
#define RCBENCH_VERSION_RC 7

/** @brief The inner step of RCBENCH_STRINGIFY(): turns the token @p x into a string. */
#define RCBENCH_STRINGIFY_(x) #x
/** @brief The token @p x, after macro expansion, as a string. */
#define RCBENCH_STRINGIFY(x)  RCBENCH_STRINGIFY_(x)

#if RCBENCH_VERSION_RC
/** @brief "-rcN" of a release candidate; empty for the final release. */
#define RCBENCH_VERSION_RC_SUFFIX "-rc" RCBENCH_STRINGIFY(RCBENCH_VERSION_RC)
#else
/** @brief Empty: the final release. */
#define RCBENCH_VERSION_RC_SUFFIX ""
#endif

/** @brief "0.24.1-rc7", for anything that prints it rather than sends it. */
#define RCBENCH_VERSION_STRING              \
    RCBENCH_STRINGIFY(RCBENCH_VERSION_MAJOR) "." \
    RCBENCH_STRINGIFY(RCBENCH_VERSION_MINOR) "." \
    RCBENCH_STRINGIFY(RCBENCH_VERSION_PATCH) RCBENCH_VERSION_RC_SUFFIX

#endif /* RCBENCH_VERSION_H */
