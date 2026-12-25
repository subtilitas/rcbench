/**
 * @file devupd_ver.c
 * @brief The version a wireless device reports against an image's
 *        (devupd.h), apart from the transfer engine: UPDATES' step model
 *        takes it alone.
 *
 * SPDX-License-Identifier: MIT
 */

#include "devupd.h"

#include "fw_version.h"

bool devupd_same(fw_version_t running, fw_version_t image, bool no_rc)
{
    if (fw_version_cmp_base(running, image) != 0) {
        return false;
    }
    if (no_rc || running.rc == image.rc) {
        return true;
    }
    return running.rc == 0u && fw_version_cmp(image, DEVUPD_RC_SINCE) < 0;
}

bool devupd_image_older(fw_version_t running, fw_version_t image, bool no_rc)
{
    if (fw_version_cmp_base(running, image) == 0
        && (no_rc || running.rc == 0u)) {
        return false;
    }
    return fw_version_cmp(image, running) < 0;
}
