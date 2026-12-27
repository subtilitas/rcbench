/**
 * @file
 * @brief The STATUS value a central's read returns, written by the face
 *        task and read by NimBLE's host task, on both Dials.
 *
 * Each side copies it whole under one critical section, so a read never
 * gives the head of one STATUS with the tail of another.  The section holds
 * one copy of DK_LEN_STATUS bytes.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dialknob.h"

/**
 * @brief Keep a STATUS.
 * @param pkt its bytes
 * @param len their count; more than DK_LEN_STATUS is refused
 * @return true when it is kept
 */
bool dial_status_put(const uint8_t *pkt, size_t len);

/**
 * @brief The STATUS kept last.
 * @param out room for DK_LEN_STATUS bytes
 * @return its length, 0 before the first one
 */
size_t dial_status_get(uint8_t *out);
