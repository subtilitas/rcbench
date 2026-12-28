/**
 * @file
 * @brief The Dial's bound panel from the store: whose connection it takes.
 *
 * Three answers: no panel is bound, this panel is bound, or a panel may be
 * bound and cannot be read.  The third takes nobody's connection and binds
 * nobody: the turn of a Dial that a stranger binds reaches the stranger's
 * bench and no longer its own.  Forgetting the panel ends it, and then
 * anyone may bind.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ncore_store.h"

/** @brief The record's size: the address type and the address. */
#define DIAL_BOND_LEN 7u

/** @brief Whose connection the Dial takes. */
typedef enum {
    DIAL_BOND_UNREAD = 0, /**< nobody's: a panel may be bound, the store did
                               not give it; as well before the store is read */
    DIAL_BOND_NONE,       /**< anyone's: the first to subscribe is bound */
    DIAL_BOND_PANEL,      /**< the bound panel's alone */
} dial_bond_t;

/**
 * @brief Read the bound panel.
 * @param s   the store
 * @param out DIAL_BOND_LEN bytes: the address type, 0 public or 1 random,
 *            and the address, with DIAL_BOND_PANEL
 * @return DIAL_BOND_NONE only for a store that holds no record;
 *         DIAL_BOND_UNREAD for a failed read and for an unknown type
 */
dial_bond_t dial_bond_load(const ncore_store_t *s, uint8_t *out);

/**
 * @brief Keep the bound panel, or erase it.
 * @param s the store
 * @param v DIAL_BOND_LEN bytes; NULL erases
 * @return true when the store took it
 */
bool dial_bond_store(const ncore_store_t *s, const uint8_t *v);

/** @brief The last bind or forget on its way to the store.  Zeroed: none. */
typedef struct {
    bool          owed;             /**< the store did not take it yet */
    bool          bind;             /**< a bind; else a forget */
    uint8_t       v[DIAL_BOND_LEN]; /**< the bind's panel */
    ncore_again_t again;            /**< when it is tried again */
} dial_bond_way_t;

/**
 * @brief A bind or a forget: tried at once, in place of one still owed.
 * @param w      the way to the store
 * @param s      the store
 * @param v      DIAL_BOND_LEN bytes; NULL forgets
 * @param now_ms the clock, ms
 * @return true when the store took it; else dial_bond_step() tries it again
 */
bool dial_bond_change(dial_bond_way_t *w, const ncore_store_t *s,
                      const uint8_t *v, uint32_t now_ms);

/**
 * @brief The clock: a bind or forget the store did not take is tried again
 *        after each wait (ncore_again_due()).
 * @param w      the way to the store
 * @param s      the store
 * @param now_ms the clock, ms
 * @return true at the try that the store took
 */
bool dial_bond_step(dial_bond_way_t *w, const ncore_store_t *s,
                    uint32_t now_ms);
