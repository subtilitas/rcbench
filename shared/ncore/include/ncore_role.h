/**
 * @file
 * @brief The node core's role rules: which roles an image offers, the role
 *        a node starts in, and whether a change of role is taken.  Pure C,
 *        under the host suite (test_ncore_role).
 *
 * Roles are small numbers the caller names (rcnode's RCNODE_ROLE_* on the
 * sensor nodes), 1 to 7.  An image offers a set of them (a mask of
 * 1 << role) and has a default: the role its update kind implies, so a
 * node that takes a new image starts in the role it had.  The stored role
 * (NVS key "role") wins when the image offers it; anything else, a value
 * never stored included, gives the default.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The highest role number. */
#define NCORE_ROLE_MAX 7u
/** @brief A role's bit in a mask. */
#define NCORE_ROLE_BIT(r) ((uint8_t)(1u << (r)))

/** @brief What an image offers. */
typedef struct {
    uint8_t kind;     /**< the image's update kind (BLEOTA_KIND_*), 0 for none */
    uint8_t def;      /**< the role it starts in without a stored one */
    uint8_t offered;  /**< NCORE_ROLE_BIT() of each role it runs */
} ncore_role_image_t;

/** @brief What holds a node in its role: a change restarts the node, so
 *         anything a restart would cut off holds it.  Bits of a mask. @{ */
#define NCORE_HOLD_ROLE   0x01u  /**< the running role is busy (a pack on the power node's XT60) */
#define NCORE_HOLD_UPDATE 0x02u  /**< a firmware update transfers or installs */
/** @} */

/** @brief What a change of role does. */
typedef enum {
    NCORE_ROLE_TAKE = 0,  /**< keep it and restart in it */
    NCORE_ROLE_SAME,      /**< the node runs it already: nothing to do */
    NCORE_ROLE_REFUSED,   /**< the image does not offer it */
    NCORE_ROLE_BUSY,      /**< the running role holds the node, or a hold
                               bit the rules do not name */
    NCORE_ROLE_UPDATING,  /**< a firmware update holds the node */
} ncore_role_change_t;

/**
 * @brief Whether an image offers a role.
 * @param img  the image; NULL offers none
 * @param role the role
 * @return true when an image offers a role
 */
bool ncore_role_offered(const ncore_role_image_t *img, uint8_t role);

/**
 * @brief The role a node starts in.
 * @param img    the image
 * @param stored the stored role, 0 when none is stored
 * @return @p stored when the image offers it, else the image's default
 */
uint8_t ncore_role_pick(const ncore_role_image_t *img, uint8_t stored);

/**
 * @brief Whether a change of role is taken.
 * @param img  the image
 * @param cur  the role the node runs
 * @param want the role asked for
 * @param holds NCORE_HOLD_* bits that hold the node now, 0 for none
 * @return NCORE_ROLE_REFUSED for a role the image does not offer,
 *         NCORE_ROLE_SAME for the running one, NCORE_ROLE_UPDATING while an
 *         update holds it, NCORE_ROLE_BUSY for any other hold,
 *         NCORE_ROLE_TAKE otherwise
 */
ncore_role_change_t ncore_role_change(const ncore_role_image_t *img,
                                      uint8_t cur, uint8_t want,
                                      uint8_t holds);

/**
 * @brief Whether a change's result keeps the role and restarts.
 * @param c ncore_role_change()'s result
 * @return true for NCORE_ROLE_TAKE only
 */
bool ncore_role_taken(ncore_role_change_t c);

/**
 * @brief The number of roles an image offers.
 * @param img the image
 * @return 0 to NCORE_ROLE_MAX
 */
unsigned ncore_role_count(const ncore_role_image_t *img);

#ifdef __cplusplus
}
#endif
