/**
 * @file nobodys_off.h
 * @brief A supply on that no screen switched on, as after a restart of the
 *        panel alone: what keeps it on, and the band's line once it is off.
 *
 * The PD mini's output (supply_screen.h) and the programming ports' own 5V
 * (prog5v_box.h) go off as a screen of theirs is left, by one rule
 * (supply_own_nobodys()).  Each tells here that its OFF was asked for that
 * rule and when it reads off.  Both can go with one leave: the line names
 * both then.  app_main only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The supplies, a bit each. */
typedef enum {
    NOBODYS_PDMINI = 1u << 0, /**< the PD mini's output            */
    NOBODYS_PROG5V = 1u << 1, /**< the programming ports' own 5V   */
} nobodys_t;

/**
 * @brief Whether something works off a supply though no screen owns it: a run
 *        (run_span_on(): a test, CENTER, a batch, a stick run) or
 *        PASS-THROUGH, whose receivers and servos it may feed.
 * @return true while it does
 */
bool nobodys_in_use(void);

/**
 * @brief A supply's OFF was asked because nobody owns it.
 * @param which the supply
 */
void nobodys_off_asked(nobodys_t which);

/**
 * @brief A supply reads off: the band's line, when nobodys_off_asked() was
 *        last for it.  Every frame or once.
 * @param which the supply
 */
void nobodys_reads_off(nobodys_t which);

/** @brief A stop, which has its own words, or a new start: no line. */
void nobodys_off_forget(void);

#ifdef __cplusplus
}
#endif
