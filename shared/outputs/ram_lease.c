/**
 * @file
 * @brief The block of RAM lent to one owner at a time; see ram_lease.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "ram_lease.h"

#include <stddef.h>

void ram_lease_init(ram_lease_t *l)
{
    if (l != NULL) {
        l->owner = (uint8_t)RAM_LEASE_FREE;
    }
}

bool ram_lease_take(ram_lease_t *l, ram_owner_t who)
{
    if (l == NULL || who == RAM_LEASE_FREE || who >= RAM_LEASE_OWNERS) {
        return false;
    }
    if (l->owner == (uint8_t)RAM_LEASE_FREE) {
        l->owner = (uint8_t)who;
    }
    return l->owner == (uint8_t)who;
}

bool ram_lease_give(ram_lease_t *l, ram_owner_t who)
{
    if (l == NULL || who == RAM_LEASE_FREE || l->owner != (uint8_t)who) {
        return false;
    }
    l->owner = (uint8_t)RAM_LEASE_FREE;
    return true;
}

ram_owner_t ram_lease_owner(const ram_lease_t *l)
{
    if (l == NULL || l->owner >= (uint8_t)RAM_LEASE_OWNERS) {
        return RAM_LEASE_FREE;
    }
    return (ram_owner_t)l->owner;
}

const char *ram_lease_name(ram_owner_t who)
{
    switch (who) {
    case RAM_LEASE_LA:   return "LA";
    case RAM_LEASE_TONE: return "TONE";
    default:             return "nobody";
    }
}
