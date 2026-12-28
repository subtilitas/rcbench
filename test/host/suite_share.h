/**
 * @file
 * @brief A long suite as several tests of a share each (rcbench_shares() of
 *        CMakeLists.txt): a case whole in one share, or its rounds dealt out.
 *
 * Without an argument the program is share 0, the test that carries the
 * suite's name.  With "SHARE COUNT" it is that share, and it fails when the
 * count is not the suite's own: a share that no test runs would leave its
 * cases out unseen.
 *
 * A suite defines SHARES, the number of its shares, before it includes this.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/** @brief This process's share, 0 to SHARES - 1. */
static unsigned t_share;

/** @brief Take the share from the command line; ends the process with 2 when
 *         it is none of the suite's. @param argc main()'s @param argv main()'s */
static inline void share_init(int argc, char **argv)
{
    if (argc == 1) {
        return;
    }
    t_share = (unsigned)strtoul(argv[1], NULL, 10);
    const unsigned count = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 10) : 0u;
    if (count != SHARES || t_share >= SHARES) {
        printf("share %u of %u: the suite has %u\n", t_share, count, SHARES);
        exit(2);
    }
}

/** @brief Whether round @p n of a case is this share's: every SHARES-th.
 *  @param n the round, counted from 0 @return true when it is */
static inline bool share_mine(unsigned n)
{
    return n % SHARES == t_share;
}

/** @brief RUN() in share @p share alone. */
#define RUN_IN(share, name)                                                   \
    do {                                                                      \
        _Static_assert((share) < SHARES, "a share no test runs");             \
        if (t_share == (share)) {                                             \
            RUN(name);                                                        \
        }                                                                     \
    } while (0)
