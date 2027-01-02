/**
 * @file
 * @brief The node's own settings: the name's and the address's rules, the
 * INA228's range for a shunt and the shunt's sync between the panel and
 * the node.  See rcnode.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "rcnode.h"
#include "rcnode_int.h"

#include <string.h>

/**
 * @brief Whether a character is one of a node's name.
 *
 * @param ch The character.
 * @return true for A to Z, 0 to 9, space, "-", "_" and ".".
 */
static bool name_char(char ch)
{
    return (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == ' '
           || ch == '-' || ch == '_' || ch == '.';
}

size_t rcnode_name_len(const char *s, size_t max)
{
    size_t n = 0u;
    while (n < max && s[n] != '\0') {
        ++n;
    }
    return n;
}

bool rcnode_uname_ok(const char *s)
{
    if (s == NULL) {
        return false;
    }
    const size_t n = rcnode_name_len(s, RCNODE_UNAME_MAX + 1u);
    if (n > RCNODE_UNAME_MAX) {
        return false;
    }
    if (n > 0u && (s[0] == ' ' || s[n - 1u] == ' ')) {
        return false;
    }
    for (size_t k = 0u; k < n; ++k) {
        if (!name_char(s[k])) {
            return false;
        }
    }
    return true;
}

bool rcnode_len_ok(uint16_t mm)
{
    return mm == RCNODE_LEN_NONE
           || (mm >= RCNODE_LEN_MIN_MM && mm <= RCNODE_LEN_MAX_MM);
}

bool rcnode_i228_ok(uint8_t a)
{
    return a == RCNODE_I228_AUTO || (a >= RCNODE_I228_MIN && a <= RCNODE_I228_MAX);
}

uint8_t rcnode_adcrange(uint32_t shunt_uohm)
{
    if (shunt_uohm == 0u) {
        return 1u;
    }
    return (RCNODE_FS_NARROW_NV / shunt_uohm >= RCNODE_FS_WANT_MA) ? 1u : 0u;
}

uint32_t rcnode_fs_ma(uint8_t adcrange, uint32_t shunt_uohm)
{
    if (shunt_uohm == 0u || adcrange > 1u) {
        return 0u;
    }
    return (adcrange != 0u ? RCNODE_FS_NARROW_NV : RCNODE_FS_WIDE_NV)
           / shunt_uohm;
}

bool rcnode_range_ok(uint8_t choice)
{
    return choice <= RCNODE_RANGE_COARSE;
}

bool rcnode_factor_ok(uint16_t factor)
{
    return factor >= RCNODE_FACTOR_MIN && factor <= RCNODE_FACTOR_MAX;
}

uint8_t rcnode_adcrange_for(uint8_t choice, uint32_t shunt_uohm)
{
    if (choice == RCNODE_RANGE_FINE) {
        return 1u;
    }
    if (choice == RCNODE_RANGE_COARSE) {
        const bool wide = shunt_uohm != 0u
                          && rcnode_fs_ma(0u, shunt_uohm) <= RCNODE_FS_MAX_MA;
        return wide ? (uint8_t)0u : (uint8_t)1u;
    }
    return rcnode_adcrange(shunt_uohm);
}

uint8_t rcnode_cfg_kind(const rcnode_config_t *c)
{
    if (c == NULL) {
        return 0u;
    }
    return (uint8_t)((c->flags & RCNODE_CF_KIND_MASK) >> RCNODE_CF_KIND_SHIFT);
}

uint8_t rcnode_cfg_range(const rcnode_config_t *c)
{
    if (c == NULL || (c->flags & RCNODE_CF_RANGE) == 0u) {
        return RCNODE_RANGE_AUTO;
    }
    const uint8_t r =
        (uint8_t)((c->flags & RCNODE_CF_RANGE_MASK) >> RCNODE_CF_RANGE_SHIFT);
    return rcnode_range_ok(r) ? r : RCNODE_RANGE_AUTO;
}

rcnode_sync_t rcnode_shunt_sync(uint16_t panel, uint16_t node,
                                uint16_t agreed, uint16_t node_age_s,
                                uint32_t panel_age_ms)
{
    if (panel == node) {
        return node == agreed ? RCNODE_SYNC_KEEP : RCNODE_SYNC_ACK;
    }
    const bool node_changed = node != agreed;
    const bool panel_changed = panel != agreed;
    if (!node_changed) {
        return RCNODE_SYNC_WRITE;
    }
    if (!panel_changed) {
        return RCNODE_SYNC_ADOPT;
    }
    /* Both changed: the younger change wins; an unknown age is the oldest. */
    if (node_age_s == RCNODE_AGE_NONE) {
        return panel_age_ms == UINT32_MAX ? RCNODE_SYNC_ADOPT
                                          : RCNODE_SYNC_WRITE;
    }
    /* The panel's age saturates where the node's does (65,534s, 18.2h):
     * two changes past it compare as equal, and equal goes to the node. */
    const uint32_t cap_ms = (uint32_t)(RCNODE_AGE_NONE - 1u) * 1000u;
    const uint32_t panel_ms = panel_age_ms < cap_ms ? panel_age_ms : cap_ms;
    const uint32_t node_ms = (uint32_t)node_age_s * 1000u;
    return node_ms <= panel_ms ? RCNODE_SYNC_ADOPT : RCNODE_SYNC_WRITE;
}
