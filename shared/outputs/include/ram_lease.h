/**
 * @file
 * @brief One block of the IOmcu's RAM lent to one owner at a time: the
 *        logic analyser's capture or the phase tap's ring.
 *
 * Each of them needs its memory only while it runs.  The lease keeps them
 * apart: the one that comes second is refused.  One block serves both,
 * sized for the larger.
 *
 * - ram_lease_take() gives the block to a free lease's caller, and again to
 *   the owner that has it; to anyone else it refuses, and the owner stays.
 * - ram_lease_give() frees the block for its owner only; any other caller
 *   changes nothing.
 * - A refusal names the owner (ram_lease_name()) so the caller can say
 *   "RAM in use by <owner>".
 *
 * Called from one core.  Pure C, no SDK (software development kit).
 * Host-tested in test_ram_lease.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RAM_LEASE_H
#define RCBENCH_RAM_LEASE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Who holds the block. */
typedef enum {
    RAM_LEASE_FREE = 0, /**< nobody */
    RAM_LEASE_LA   = 1, /**< the logic analyser, from `la arm` to `la clear` */
    RAM_LEASE_TONE = 2, /**< the phase tap, while its capture runs */
    RAM_LEASE_OWNERS    /**< the count of the values above */
} ram_owner_t;

/** @brief The lease. */
typedef struct {
    uint8_t owner; /**< a ram_owner_t */
} ram_lease_t;

/**
 * @brief A free lease.
 *
 * @param l  The lease.
 */
void ram_lease_init(ram_lease_t *l);

/**
 * @brief The block for @p who.
 *
 * @param l    The lease.
 * @param who  The owner asking; not RAM_LEASE_FREE.
 * @return     true when @p who holds it now; false when another owner does
 *             (or @p who is no owner), and nothing changed.
 */
bool ram_lease_take(ram_lease_t *l, ram_owner_t who);

/**
 * @brief The block given back by @p who.
 *
 * @param l    The lease.
 * @param who  The owner giving it back.
 * @return     true when @p who held it and it is free now.
 */
bool ram_lease_give(ram_lease_t *l, ram_owner_t who);

/**
 * @brief Who holds the block.
 *
 * @param l  The lease.
 * @return   The owner, RAM_LEASE_FREE for nobody.
 */
ram_owner_t ram_lease_owner(const ram_lease_t *l);

/**
 * @brief An owner's name for a refusal: "LA", "TONE" or "nobody".
 *
 * @param who  The owner.
 * @return     The name.
 */
const char *ram_lease_name(ram_owner_t who);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RAM_LEASE_H */
