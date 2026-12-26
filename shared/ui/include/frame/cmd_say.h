/**
 * @file
 * @brief The band's words for an ON or an ARM the control task did not take:
 *        what overtook it, and what to do now.
 *
 * cmd_judge.h decides; here only the text is chosen.  An error, and a stop the
 * bench made itself, has raised an alert of its own that names its cause, so
 * a command one of them overtook has no text: the later alert would take
 * that one's place in the band.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "cmd_judge.h"
#include "ui_text.h"

/**
 * @brief The text for an ON that a programmer's hold, an overtaking act or a
 *        lost touch refused.
 *
 * TX_ALERT_STOP_HELD belongs to a pressed STOP that stands: its reset takes
 * the alert back.
 *
 * @param v     The verdict.
 * @param c     The ON it was given for.
 * @param prog5v The ON was of the programming ports' 5V, not the PD mini's.
 * @param esc   A holding port is an ESC programmer's.
 * @return Its text; TX_COUNT for a verdict that has none here and for an ON
 *         an error or the bench's own stop overtook.
 */
ui_text_id_t cmd_say_on(cmd_on_verdict_t v, const cmd_on_t *c, bool prog5v,
                        bool esc);

/**
 * @brief The text for an ARM that is out of date, crossed a lost touch or
 *        was ended by RECEIVER.
 * @param v     The verdict.
 * @param f     The ARM it was given for.
 * @param after The bench after the drain; NULL when it was refused before.
 * @return Its text; TX_COUNT for a verdict that has none here, for a command
 *         that is no ARM and for an ARM an error or the bench's own stop
 *         overtook.  TX_ALERT_STOP_HELD as for cmd_say_on().
 */
ui_text_id_t cmd_say_arm(cmd_verdict_t v, const cmd_facts_t *f,
                         const cmd_after_t *after);
