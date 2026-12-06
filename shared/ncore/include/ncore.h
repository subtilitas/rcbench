/**
 * @file ncore.h
 * @brief The node core's pure C half (shared/ncore): the decisions of the
 *        sensor nodes and the knob that need no hardware.  Each subsystem
 *        adds its own header beside this one.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The node core's interface revision; a subsystem that changes a
 *         call raises it. */
#define NCORE_REV 1u
