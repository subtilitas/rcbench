/**
 * @file
 * @brief The bench logic analyser (LA) on this board: the session of
 *        protocols/la (la_run.h) on the board's pins, bank and capture
 *        engine, in every image; and in the IOMCU_CONSOLE build its console
 *        words (la_con.h).
 *
 * Boards 1 and 2 capture with the PIO driver protocols/la/rp2350/la_cap.h,
 * board 3 (rsn) reads the pass-through capture's ring
 * (protocols/passthru/rp2350/pass_cap.h) and loads no program.  The buffer
 * is the block of ram_arena.h, which the LA leases from `la arm` to
 * `la clear`: while the phase tap's capture or BUY holds it, `la arm` is
 * refused with "RAM in use by <owner>".
 *
 * A pin the bench holds: an output slot, a programming port, the supply,
 * the sensor bus, the phase tap, the pass-through, a console test, the
 * board's own pins, another function, an output.  The LA watches it and
 * never touches it.  Every other selected pin is taken for the capture and
 * held in s_la_pins, which reserve_held() adds to every page's refusals.
 *
 * Bank: ARMED while s_outputs.armed; an ARM request waits while the gate
 * passes ARM and the bank is not armed; an update session or an image on
 * trial holds it (update_hw_holds_arm()).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_IOMCU_LA_H
#define RCBENCH_IOMCU_LA_H

#include <stdbool.h>

#include "la_run.h"

/** @brief The session on this board's pins, idle. */
void la_hw_init(void);

/**
 * @brief Once a main-loop pass, after the arming decision.
 *
 * @param arm  The gate passes ARM this pass: a capture ends at once.
 * @param off  The gate switched the outputs off this pass (STOP, the
 *             failsafe): counted, the capture goes on.
 */
void la_hw_pass(bool arm, bool off);

/**
 * @brief The session, for the link pages: la_run_status(), la_run_read(),
 *        la_run_arm(), la_run_stop(), la_run_clear().
 *
 * @return  The session.
 */
la_run_t *la_hw_run(void);

#if IOMCU_CONSOLE
/**
 * @brief A console line that starts with `la`.
 *
 * @param ctx  Unused.
 * @param tok  The line's tokens.
 * @param n    How many.
 * @return     true when the line was the LA's.
 */
bool la_hw_line(void *ctx, char **tok, unsigned n);

/** @brief Once a pass: the LA's news and listings on the console. */
void la_hw_console_pass(void);
#endif

#endif /* RCBENCH_IOMCU_LA_H */
