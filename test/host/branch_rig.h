/**
 * @file branch_rig.h
 * @brief A simulated run branched at a moment: a case that strikes one run
 *        at many moments simulates the run once and strikes a copy of the
 *        process at each of them, rather than the whole run up to the
 *        moment again for every strike.
 *
 *     CHECK(started(kind));
 *     for (at = 0; at <= 3500; at += 100) {
 *         if (branch()) {
 *             ...the strike at this moment, and its checks...
 *             branch_end();
 *         }
 *         ra_ms(100);             the run that nothing struck
 *     }
 *
 * The copy has every module's state as it stands, and nothing it does
 * reaches the run it left.  Its failed checks and its crash fail the case.
 * The copies run one after the other.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "greatest.h"

/**
 * @brief Copies the process here and waits for the copy's end.
 * @return true in the copy, which ends with branch_end(); false in the run
 *         it left, once the copy has ended
 */
static inline bool branch(void)
{
    (void)fflush(NULL);             /* else the copy prints it once more */
    const pid_t copy = fork();
    if (copy == 0) {
        t_case_failed = 0;
        return true;
    }
    int st = 0;
    if (copy < 0 || waitpid(copy, &st, 0) != copy) {
        T_FAIL("no copy of the run");
    } else if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) {
        T_FAIL("the copy of the run failed, status %d", st);
    }
    return false;
}

/** @brief The copy's end, with whether a check of it failed. */
static inline _Noreturn void branch_end(void)
{
    exit(t_case_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}
