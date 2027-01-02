/**
 * @file
 * @brief Where the node's own settings live in NVS (non-volatile storage):
 *        node_store.h's keys over the node core's records.
 *
 * Namespace "pwr", key "shunt_uohm": the shunt.  Namespace "node", keys
 * "name", "i228", "shunt_agr", "range", "lang", "screen", "light" and "front".
 * Namespace "kept", keys "i228" and "front": the marks that an INA228 address
 * setting, and a voltage factor with its direction, were stored
 * (ncore_kept_lookup()), so a damaged one is not taken for the default.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "node_store.h"

/**
 * @brief Read a key's record.
 * @param s   The store.
 * @param k   The key.
 * @param buf Receives the value.
 * @param n   Its size.
 * @return NCORE_READ_*; NCORE_READ_ERROR as well for a key out of range and
 *         for an address setting or a factor that was stored and is gone.
 */
ncore_read_t nrec_load(const ncore_store_t *s, nst_key_t k, void *buf,
                       size_t n);

/**
 * @brief Write a key's record, the address setting's and the factor's with
 *        its mark.
 * @param s   The store.
 * @param k   The key.
 * @param buf The value.
 * @param n   Its size.
 * @return false when the store did not take it.
 */
bool nrec_save(const ncore_store_t *s, nst_key_t k, const void *buf, size_t n);
