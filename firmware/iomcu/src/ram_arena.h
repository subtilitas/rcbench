/**
 * @file
 * @brief The block of RAM that the logic analyser and the phase tap's
 *        capture share, one at a time under one lease
 *        (shared/outputs/ram_lease.h).
 *
 * Layout while each owner holds it:
 *
 * | Owner | Use |
 * |---|---|
 * | LA | the capture buffer (RAM_ARENA_LA_BYTES), then on boards 1 and 2 the edge mode's staging rings (8KiB, on a 4KiB boundary) |
 * | TONE | the phase tap's ring: 16KiB at offset 0, on the block's 16KiB boundary |
 *
 * The lease keeps the two apart: the one that comes second is refused, the
 * LA's `la arm` with "RAM in use by TONE", the TONE page's write with BUSY.
 * The phase tap's capture runs in any state, a saved set-up from the
 * start, so it is the second owner's only check.  The other large buffers
 * of the image are not in the block: the programming sessions' line
 * buffers are live while the LA watches their pins, the update's state and
 * BUY's work space are needed on a trial image whatever else runs, and the
 * pass-through's rings run in every state on board 3.
 *
 * Core 0 only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RAM_ARENA_H
#define RCBENCH_RAM_ARENA_H

#include <stdint.h>

#include "ram_lease.h"

#if IOMCU_BOARD_RSN
/** @brief The remote servo node: a 24KiB buffer, 3,072 events of 8B. */
#define RAM_ARENA_LA_BYTES    24576u
/** @brief No staging rings: the node reads the pass-through's ring. */
#define RAM_ARENA_STAGE_BYTES 0u
#elif IOMCU_CONSOLE
/** @brief Boards 1 and 2, console build: 64KiB, 13,107 events of 5B. */
#define RAM_ARENA_LA_BYTES    65536u
/** @brief The edge mode's staging rings (LA_CAP_STAGE_BYTES). */
#define RAM_ARENA_STAGE_BYTES 8192u
#else
/** @brief Boards 1 and 2: 80KiB, 16,384 events of 5B. */
#define RAM_ARENA_LA_BYTES    81920u
/** @brief The edge mode's staging rings (LA_CAP_STAGE_BYTES). */
#define RAM_ARENA_STAGE_BYTES 8192u
#endif

/** @brief The block: the largest owner's need, the LA's. */
#define RAM_ARENA_BYTES (RAM_ARENA_LA_BYTES + RAM_ARENA_STAGE_BYTES)

/** @brief The lease on the block. */
extern ram_lease_t s_ram_lease;

/**
 * @brief The block, on a 16KiB boundary.  Its holder of the lease uses it.
 *
 * @return  Its first word.
 */
uint32_t *ram_arena(void);

#endif /* RCBENCH_RAM_ARENA_H */
