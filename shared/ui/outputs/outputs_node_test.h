/**
 * @file
 * @brief The test seam of outputs_node.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "outputs_node.h"

/**
 * @brief The node IOmcu's board as the snapshot names it.
 * @return 3, 4 or another number; 0 while none is known
 */
uint16_t outputs_node_board(void);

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
