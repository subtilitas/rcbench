/**
 * @file
 * @brief What the suites of the plane model share: ids, goals and planes to
 *         start from.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <string.h>

#include "greatest.h"

#include "plane.h"

#define ADDR "A0:B1:C2:7F:3A:10 P"

static const plane_goals_t k_goals = { { 200u, 120u }, 10u, 5u, 45u };
static const plane_goals_t k_other = { { 300u, 150u }, 0u, 10u, 0u };

/* A servo's id for a number. */
static inline const char *id_of(unsigned n)
{
    static char id[SERVO_ID_SIZE];
    (void)servo_id_build(id, sizeof(id), "KST_X10", n);
    return id;
}

static inline plane_t fresh(plane_type_t type)
{
    plane_t p;
    CHECK_EQ(plane_init(&p, type), PLANE_OK);
    return p;
}

static inline bool same_goals(const plane_t *p, plane_group_t group,
                              const plane_goals_t *want)
{
    plane_goals_t g = { { 0u, 0u }, 0u, 0u, 0u };
    return plane_goals(p, group, &g) && memcmp(&g, want, sizeof(g)) == 0;
}
