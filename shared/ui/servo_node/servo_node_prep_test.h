/**
 * @file
 * @brief The test seam of servo_node_prep.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_node_prep.h"

/**
 * @brief A note as the flash has it.
 * @param note It.  @param buf Receives SNP_NOTE_MAX bytes at most.
 * @return How many.
 */
size_t snp_note_put(const snp_note_t *note, uint8_t buf[SNP_NOTE_MAX]);

/**
 * @brief The flash's bytes as a note.
 * @param buf They.  @param n How many.  @param out Receives it.
 * @return false for one that is not whole.
 */
bool snp_note_get(const uint8_t *buf, size_t n, snp_note_t *out);
