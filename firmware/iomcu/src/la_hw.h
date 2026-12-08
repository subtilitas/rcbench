/**
 * @file
 * @brief The bench logic analyser (LA) in the LA image (rcbench-iomcu-la):
 *        the session of protocols/la (la_run.h) on the board's pins and the
 *        PIO driver protocols/la/rp2350/la_cap.h, and in the IOMCU_CONSOLE
 *        build its console words (la_con.h).
 *
 * Boards 1 and 2 only.  The capture buffer is LA_HW_BUF_BYTES of static
 * RAM; the board table's buf_bytes (la_board.c) names the same figure in
 * every build but the console's, which has less.
 *
 * The LA image drives no output and runs no programming session, so the
 * bench holds no pin: every free pin of the board table can be taken.  A
 * pin with another function or its output enable on (the CAN controller's
 * SPI, a UART transport's TX and RX) is watched, never touched.
 *
 * Bank: the image has none.  The session reads SAFE, an ARM write on the
 * CONTROL page as an ARM request (la_hw_pass()), and an update session or
 * an image on trial as LA_BANK_UPDATE (update_hw_holds_arm()).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_HW_H
#define RCBENCH_LA_HW_H

#include <stdbool.h>

#include "la_run.h"

#if IOMCU_CONSOLE
/**
 * @brief The capture buffer of the console build, bytes: 384KiB, 78,643
 *        events of 5B.  The console's code and its 2KiB output ring take the
 *        rest; la_run_init() plans with this size.
 */
#define LA_HW_BUF_BYTES 393216u
#else
/** @brief The capture buffer, bytes: the board table's (LA_BUF_MODULE). */
#define LA_HW_BUF_BYTES LA_BUF_MODULE
#endif

/** @brief The session on this board's pins, idle. */
void la_hw_init(void);

/**
 * @brief Once a main-loop pass.
 *
 * @param arm  An ARM was asked for since the last pass: a capture ends at
 *             once and keeps its data.
 */
void la_hw_pass(bool arm);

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

#endif /* RCBENCH_LA_HW_H */
