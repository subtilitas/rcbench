/**
 * @file
 * @brief Programming for YGE ESCs (electronic speed controllers), MOTOR & ESC
 *        > PROGRAM's row `YGE ESCs`: the render loop's one model (yge_prog.h)
 *        and the pages that drive it.
 *
 * CONNECT names the programming port and the power, and takes a red 2s hold.
 * The ESC is entered over its telemetry wire and its table read; its identity
 * and its fields show in tabs, 8 rows a tab.  A field docs/OpenYGE.md marks
 * CHECK draws in the warning colour, and while the draft changes one the line
 * over the footer names it with its new value.  An edit changes a draft here.
 * WRITE n VALUES in the footer is a red 2s hold: no ENABLE WRITE, no confirm.
 * The first write of a session saves the backup to BENCH/YGE/CONF first;
 * without a card the write goes and the old values are kept in RAM only.
 * LEAVE ends the session, a tap; with edits not written it is a page held
 * 2s.  FILES loads a settings file into the draft.
 *
 * Every page of the session draws under the output strip of MOTOR & ESC >
 * PROGRAM: `GPIO 13 PROG PORT 1`, the supply or `BY HAND`, and SAFE
 * (yge_panel_target_text(), yge_panel_by_hand()).
 *
 * A held pin counts for ARM and the runs that arm the bench through
 * prog_reg_servo_holds().  The row stays dimmed until the IOmcu reports
 * LINK_CAP_YGE.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_YGE_PANEL_H
#define RCBENCH_YGE_PANEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esc_stage.h"
#include "gfx.h"
#include "prog_registry.h"
#include "touch_types.h"
#include "ui_keypad.h"
#include "yge_card.h"
#include "yge_prog.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Programming ports the CONNECT page offers at most. */
#define YGE_PANEL_PORTS 4u

/** @brief The session's hooks, for the programmers' registry. */
extern const prog_page_set_t yge_pages;

/**
 * @brief Sets up the model with the gate its commands are claimed at.
 * @param g The gate.
 */
void yge_panel_gate(yge_prog_gate_t *g);

/**
 * @brief The frame's feed.
 * @param f What the control task published.
 */
void yge_panel_feed(const yge_prog_feed_t *f);

/**
 * @brief The command for the control task, once.
 * @param out Receives it.
 * @return true when there is one.
 */
bool yge_panel_next_cmd(yge_prog_cmd_t *out);

/**
 * @brief Whether the YGE_PROG page holds a pin, any writer's, or is asked to.
 * @return true when the YGE_PROG page holds a pin, any writer's, or is asked
 *         to.
 */
bool yge_panel_holds_port(void);

/**
 * @brief Whether nothing of the YGE_PROG page is under way (yge_prog_idle()).
 * @return true then; false for a page not known.
 */
bool yge_panel_idle(void);

/**
 * @brief The pin this session drives or would drive, for the output strip.
 * @param out  Takes `GPIO 13 PROG PORT 1`, or `PROG PORT 1` while the port's pin is
 *             not read.
 * @param size Bytes at @p out.
 * @return true for a pin not known: in the warning colour.
 */
bool yge_panel_target_text(char *out, size_t size);

/**
 * @brief Whether the session's power is BY HAND: the strip says so in the
 *        supply's place.
 * @return true when the session's power is BY HAND.
 */
bool yge_panel_by_hand(void);

/**
 * @brief Whether a tap asked for a look at the card, once.
 * @return true when a tap asked for a look at the card, once.
 */
bool yge_panel_card_look(void);

/**
 * @brief The card request for the log task, once: the session's backup, a
 *        list of the files or a load.
 * @param out Receives it.
 * @return true when there is one.
 */
bool yge_panel_card_take(yge_card_req_t *out);

/**
 * @brief The answer to the request yge_panel_card_take() gave.
 * @param d The answer.
 */
void yge_panel_card_done(const yge_card_done_t *d);

/* --- for the tests and the renderer -------------------------------------- */

/**
 * @brief The model.
 * @return The model, never NULL.
 */
yge_prog_t *yge_panel_model(void);

/**
 * @brief A row's value, on the tab shown, or of the CONNECT page.
 * @param i The row, from 0.
 * @return The rectangle a tap takes; all 0 for no such row.
 */
gfx_rect_t yge_panel_value_rect(int i);

/**
 * @brief The 2s hold's control shown now: CONNECT, ENTER AGAIN, a page's,
 *        or WRITE n VALUES in the footer.
 * @return The rectangle; all 0 for none.
 */
gfx_rect_t yge_panel_hold_rect(void);

/**
 * @brief Whether a 2s hold on yge_panel_hold_rect() does anything: WRITE n
 *        VALUES is greyed with no write to make.
 * @return true when a 2s hold on yge_panel_hold_rect() does anything.
 */
bool yge_panel_hold_live(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_YGE_PANEL_H */
