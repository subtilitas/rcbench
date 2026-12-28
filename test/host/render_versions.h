/**
 * @file
 * @brief The versions of the update screens' examples.
 *
 * Taken from rcbench_version.h, less its release candidate: a panel and an
 * IOmcu on MAJOR.MINOR.PATCH, the patch release after it offered and
 * installed, the release before it as the older one.  The pictures change
 * with the PATCH number, not with each release candidate.  A video sets
 * RCBENCH_VIDEO_VERSIONS to "running,newer,older", three versions of the
 * form X.Y.Z, and its views show those in the same places; the start-up
 * check then shows the running one.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RENDER_VERSIONS_H
#define RENDER_VERSIONS_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "rcbench_version.h"

/** @brief The panel image of 0.24.1-rc8, bytes: the examples' download. */
#define EX_PANEL_BYTES 5840416u
/** @brief The IOmcu image of 0.24.1-rc8, bytes. */
#define EX_IOMCU_BYTES 346752u

/** @brief The older example's MINOR: the one before when PATCH is 0. */
#define EX_OLDER_MINOR                                     \
    (RCBENCH_VERSION_MINOR - (RCBENCH_VERSION_PATCH == 0   \
                              && RCBENCH_VERSION_MINOR != 0))
/** @brief The older example's PATCH. */
#define EX_OLDER_PATCH (RCBENCH_VERSION_PATCH - (RCBENCH_VERSION_PATCH != 0))

/** @brief Which example version. */
typedef enum { EX_VER_RUNNING, EX_VER_NEWER, EX_VER_OLDER } ex_ver_t;

/** @brief One example version as numbers and as text. */
typedef struct {
    unsigned n[3];
    char text[24];
} ex_version_t;

/**
 * @brief Whether a video set the example versions.
 * @return true with RCBENCH_VIDEO_VERSIONS holding three versions
 */
static inline bool ex_versions_set(void)
{
    const char *s = getenv("RCBENCH_VIDEO_VERSIONS");
    unsigned v[9];
    return s != NULL && sscanf(s, "%u.%u.%u,%u.%u.%u,%u.%u.%u", &v[0], &v[1],
                               &v[2], &v[3], &v[4], &v[5], &v[6], &v[7],
                               &v[8]) == 9;
}

/**
 * @brief An example version.
 * @param which the running, the newer or the older one
 * @return its numbers and its text
 */
static inline ex_version_t ex_version(ex_ver_t which)
{
    unsigned v[9] = {
        RCBENCH_VERSION_MAJOR, RCBENCH_VERSION_MINOR, RCBENCH_VERSION_PATCH,
        RCBENCH_VERSION_MAJOR, RCBENCH_VERSION_MINOR,
        RCBENCH_VERSION_PATCH + 1,
        RCBENCH_VERSION_MAJOR, EX_OLDER_MINOR, EX_OLDER_PATCH,
    };
    const char *s = getenv("RCBENCH_VIDEO_VERSIONS");
    unsigned r[9];
    if (s != NULL && sscanf(s, "%u.%u.%u,%u.%u.%u,%u.%u.%u", &r[0], &r[1],
                            &r[2], &r[3], &r[4], &r[5], &r[6], &r[7],
                            &r[8]) == 9) {
        for (int i = 0; i < 9; ++i) {
            v[i] = r[i] % 1000u;
        }
    }
    ex_version_t out;
    for (int i = 0; i < 3; ++i) {
        out.n[i] = v[(int)which * 3 + i];
    }
    snprintf(out.text, sizeof(out.text), "%u.%u.%u", out.n[0], out.n[1],
             out.n[2]);
    return out;
}

#endif /* RENDER_VERSIONS_H */
