/**
 * @file
 * @brief The block of RAM the logic analyser and the phase tap share; see
 *        ram_arena.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "ram_arena.h"

#include "la_cap.h"
#include "tone_svc.h"

/** @brief The phase tap's ring needs a 16KiB boundary. */
#define RAM_ARENA_ALIGN 16384u

_Static_assert(TONE_RING_WORDS * 4u == RAM_ARENA_ALIGN,
               "the phase tap's ring fills one aligned step");
_Static_assert(RAM_ARENA_BYTES >= TONE_RING_WORDS * 4u,
               "the block holds the phase tap's ring");
_Static_assert(RAM_ARENA_STAGE_BYTES == 0u
               || RAM_ARENA_STAGE_BYTES == LA_CAP_STAGE_BYTES,
               "the block holds the LA's staging rings");
_Static_assert((RAM_ARENA_LA_BYTES % 4096u) == 0u,
               "the staging rings start on a 4KiB boundary");

ram_lease_t s_ram_lease;          /* see ram_arena.h */

/** @brief The block. */
static uint32_t s_arena[RAM_ARENA_BYTES / 4u]
    __attribute__((aligned(RAM_ARENA_ALIGN)));

uint32_t *ram_arena(void)
{
    return s_arena;
}
