/**
 * @file
 * @brief OUTPUTS with two boards: the board switch and the servo node's
 *        grid.
 *
 * While the servo node is ON in SETUP > WIRELESS, its link is up and its
 * IOmcu answers (a current snapshot of the remote IOmcu context, rio.h,
 * with IDENTITY's board 3 or 4), every view of OUTPUTS shows the board
 * switch: `BENCH IOMCU` (the panel's own IOmcu, the views of
 * outputs_screen.h) and `SERVO NODE`, each with the pins bound on that
 * board (`3 OF 9 PINS`), the bench's first.  Without the node the switch
 * is not drawn and OUTPUTS is as it was.
 *
 * SERVO NODE shows the node's binding: a protocol list as the grid view's
 * with one PROG PORT entry, and its outputs S1 to S9 as a 3 x 3 grid,
 * each with its GPIO and its port's power tag (ON, PWR OFF, NO SWITCH,
 * BEC, CRIT and the port's critical limit, CRIT 4.0A by default).  Only board 4 (the rsn9 carrier) takes a binding here;
 * a board 3 node's cells are grey and the reason line says so.  The
 * binding model holds 8 slots, so 8 of the 9 outputs take a pin at once.
 *
 * With PROG PORT picked a tap gives an output's pin to one of the node
 * IOmcu's programming ports, with FUNC SERVO PWM, or frees it: the port
 * runs a servo programmer's sessions and LIMIT RUN's and RUDDER AUTO's
 * pulses.  The IOmcu gives a pin to one owner, so an output a protocol
 * holds is unticked there first, and the reverse.
 *
 * A tap on a cell writes the node's binding at once, as the bench's grid
 * does, through the apply hook (outputs_node_set_apply()); never to the
 * bench's IOmcu, and the bench's views never write the node.  A tap is
 * refused, with its line under the protocol and nothing written, while the
 * node is ARMED or its ARM card waits, while a programmer session holds
 * the node's tunnel, while a write is on its way, and while the binding
 * read is not one the model describes.  A write that ends NO LINK or
 * REFUSED puts back the binding last read or last written whole: nothing
 * is assumed bound, and an earlier write the IOmcu took stays.  A refusal with a cause names it (outputs_screen_set_why()'s
 * lines, OUT_WHY_SILICON).
 *
 * The binding shown is read from the snapshot's OUTPUTS and CHAN_CFG
 * pages; after a write only a snapshot whose pass started after the
 * write's end is taken, so a pass that read one page before the write and
 * one after is never shown.
 *
 * A write holds the tunnel, so no snapshot pass runs meanwhile: the last
 * snapshot keeps the node available until the write's result, at most
 * 69000ms.  A press on a cell survives a reading that leaves the pins as
 * they were.
 *
 * Every function runs on the UI task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bind_link.h"
#include "gfx.h"
#include "outputs_screen.h"
#include "rio.h"
#include "rio_bind.h"
#include "touch_types.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The node's outputs the grid shows: S1 to S9. */
#define OUTPUTS_NODE_CELLS 9u

/**
 * @brief The node IOmcu's snapshot as last published, every frame.
 * @param snap   The snapshot; NULL for none.
 * @param now_ms The clock, ms.
 */
void outputs_node_set_snapshot(const rio_snap_t *snap, uint32_t now_ms);

/**
 * @brief A register job of another module (RIO_BIND_REGS), through this
 *        screen's one writer.  Its end goes to outputs_node_set_written()'s
 *        taker; the screen reads the node anew after it.
 * @param job The job; its seq is set here.
 * @return false while a write, a session or a run holds the node.
 */
bool outputs_node_post(rio_bind_job_t *job);

/**
 * @brief Who takes the end of outputs_node_post()'s jobs.
 * @param fn Called with it on the UI task; NULL for nobody.
 */
void outputs_node_set_written(void (*fn)(const rio_bind_res_t *res));

/**
 * @brief Whether a programmer session holds the node's tunnel.
 * @param held true while one does
 */
void outputs_node_set_session(bool held);

/**
 * @brief Whether another write to the node's binding pages is on its way
 *        (MOTOR & ESC's Idle and Full pulse, node_motor.h): a tap is
 *        refused as while the view's own write is on its way, so the two
 *        never run built on the same reading.
 * @param busy true while one is
 */
void outputs_node_set_other(bool busy);

/**
 * @brief Whether a snapshot pass that started at @p from_ms reads the
 *        node's binding as no write of this view leaves it open: none on
 *        its way, and the last one ended at or before @p from_ms.
 * @param from_ms the pass's start, ms
 * @return true when a snapshot pass that started at @p from_ms reads the
 *         node's binding as no write of this view leaves it open
 */
bool outputs_node_quiet_since(uint32_t from_ms);

/**
 * @brief Posts one write of the node's binding.
 * @param job the job; copied
 * @return true when taken; false refuses the write
 */
typedef bool (*outputs_node_apply_fn)(const rio_bind_job_t *job);

/**
 * @brief Sets the function that writes the node's binding.
 * @param fn the function; NULL for none (every write refused)
 */
void outputs_node_set_apply(outputs_node_apply_fn fn);

/**
 * @brief What became of a write: taken when its seq is the one on its way.
 * @param res the result; NULL does nothing
 */
void outputs_node_set_result(const rio_bind_res_t *res);

/**
 * @brief Whether the board switch is shown: the node ON, its link up and a
 *        current snapshot naming board 3 or 4.
 * @return true when the board switch is shown
 */
bool outputs_node_available(void);

/**
 * @brief The node IOmcu's board as the snapshot names it.
 * @return 3, 4 or another number; 0 while none is known
 */
uint16_t outputs_node_board(void);

/**
 * @brief Whether OUTPUTS shows the node: SERVO NODE picked on the switch
 *        and the node available.
 * @return true when OUTPUTS shows the node
 */
bool outputs_node_shown(void);

/**
 * @brief The board the next entry of OUTPUTS opens on, for a screen that
 *        sends the operator there (MOTOR & ESC's TARGET with motors on the
 *        node): the entry takes it once (outputs_node_take_open()).
 * @param node true for SERVO NODE; the entry ignores it while the node is
 *             not available
 */
void outputs_node_open_on(bool node);

/**
 * @brief The board outputs_node_open_on() asked for, taken: false after.
 * @return true when the entry opens on SERVO NODE
 */
bool outputs_node_take_open(void);

/**
 * @brief Picks a board on the switch, as a tap on it does.
 * @param node true for SERVO NODE; ignored while the node is not available
 */
void outputs_node_show(bool node);

/**
 * @brief The node's binding shown: the last read, plus an edit on its way.
 * @return the binding
 */
const outbind_t *outputs_node_binding(void);

/**
 * @brief The state of the last reading of the node's pages.
 * @return BIND_READ_NONE until one is taken
 */
bind_read_t outputs_node_read_state(void);

/**
 * @brief What became of the last write to the node.
 * @return the result; OUTPUTS_IDLE while one is on its way
 */
outputs_result_t outputs_node_result(void);

/**
 * @brief Whether a write to the node is on its way.
 * @return true until its result comes
 */
bool outputs_node_writing(void);

/**
 * @brief Select protocol @p proto in the node view, as a pick in its list.
 * @param proto the protocol; past the table ignored
 */
void outputs_node_select(uint8_t proto);

/** @brief Select PROG PORT in the node view, as a pick of its last row. */
void outputs_node_select_port(void);

/**
 * @brief A tap on S @p k's cell, as the screen takes it.
 * @param k 1 to 9
 * @return true when it wrote a binding
 */
bool outputs_node_tap(unsigned k);

/**
 * @brief S @p k's cell as the node view draws it, and the line under its
 *        name: what holds it, or its GPIO.
 * @param k     1 to 9
 * @param label receives the line; may be NULL
 * @param cap   its size, bytes
 * @return the cell's state; OUTPUTS_CELL_NONE for a @p k out of range or
 *         a board whose catalogue lacks it
 */
outputs_cell_t outputs_node_cell(unsigned k, char *label, size_t cap);

/**
 * @brief S @p k's port power tag: ON, PWR OFF, NO SWITCH, BEC, CRIT 4.0A (the port's critical limit),
 *        or `--` without a current frame from the node.
 * @param k   1 to 9
 * @param ink receives its colour; may be NULL
 * @return the tag
 */
const char *outputs_node_port_tag(unsigned k, gfx_color_t *ink);

/**
 * @brief The line under the protocol in the node view.
 * @param buf receives it
 * @param cap its size, bytes
 * @return true when there is one
 */
bool outputs_node_reason(char *buf, size_t cap);

/**
 * @brief Pins bound on one board, for the switch's counts.
 * @param node   true for the node, false for the bench's IOmcu
 * @param bound  receives the pins bound
 * @param pins   receives the pins the board's grid has
 */
void outputs_node_counts(bool node, unsigned *bound, unsigned *pins);

/**
 * @brief The node view's protocol list face.
 * @return its rect in the body
 */
gfx_rect_t outputs_node_face_rect(void);

/**
 * @brief Row @p i of the node view's open list: protocol @p i, or PROG
 *        PORT at OUTBIND_LIST_ROWS.
 * @param i the row
 * @return its rect
 */
gfx_rect_t outputs_node_row_rect(int i);

/**
 * @brief S @p k's cell in the node view: three rows of three, S1 top left.
 * @param k 1 to 9
 * @return its rect
 */
gfx_rect_t outputs_node_cell_rect(unsigned k);

/**
 * @brief The node view's hooks: drawn and driven by outputs_view.c while
 *        outputs_node_shown().
 * @return its hooks
 */
const ui_screen_t *outputs_node_screen(void);

/** @brief Repaint the node view in every frame buffer. */
void outputs_node_invalidate(void);

/**
 * @brief Counts every change of what the switch shows; the views repaint
 *        on a change of it (outputs_screen_revision()).
 * @return the count
 */
uint32_t outputs_node_sw_revision(void);

/**
 * @brief Where the switch lies in the view drawn: the left column of the
 *        grid and node views, the foot of the IN USE column in the board
 *        view.  Not in the grid view while it shows a PROG PORT entry,
 *        whose rows fill its left column.
 * @param board true for the board view
 * @return its rect; w 0 while it is not shown
 */
gfx_rect_t outputs_node_sw_rect(bool board);

/**
 * @brief A touch event for the switch: a tap on a segment picks its
 *        board.  A press that began on it is its own until released.
 * @param evt   the event
 * @param board true while the board view is drawn
 * @return true when the event was the switch's
 */
bool outputs_node_sw_event(const touch_event_t *evt, bool board);

/**
 * @brief Where the board view's IN USE column ends: 8px over the switch
 *        while it is shown, else the view's foot.  UNBIND ALL PINS and LAST
 *        WRITE stand on it there.
 * @return the body y
 */
int outputs_node_board_foot(void);

/** @brief A press on the switch under way is dropped. */
void outputs_node_sw_cancel(void);

/**
 * @brief Draws the switch in the view drawn; nothing while not shown.
 * @param c     the canvas
 * @param board true for the board view
 */
void outputs_node_sw_draw(gfx_canvas_t *c, bool board);

/** @brief Forgets everything: the bench's board on the switch, no
 *         snapshot, no reading, no write. */
void outputs_node_reset(void);

#ifdef __cplusplus
}
#endif
