/**
 * @file
 * @brief What esc_prog.c and esc_prog_file.c share.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ESC_PROG_INT_H
#define RCBENCH_ESC_PROG_INT_H

#include "esc_prog.h"

/**
 * @brief The page and the panel as the last feed had them.
 * @param p The model.
 * @return They, for prog_slot.h; its outcome is the feed's own.
 */
prog_seen_t esc_prog_seen(const esc_prog_t *p);

/**
 * @brief Whether the slot is free for the operator's next command:
 *        prog_slot_free_why().
 * @param p The model.
 * @return PROG_MSG_NONE, or why not.
 */
prog_msg_t esc_prog_free_why(const esc_prog_t *p);

/**
 * @brief A command of the operator's, unless its gate refused it: that is the
 *        message then.
 * @param p    The model.
 * @param why  What the gate said.
 * @param flow What it is part of, PROG_FLOW_*; PROG_FLOW_CONNECT starts a
 *             CONNECT or goes on with it.
 * @param kind What it asks, a prog_cmd_kind_t.
 * @return What it carries, to fill: 0 each; NULL when refused.
 */
esc_prog_cmd_t *esc_prog_go(esc_prog_t *p, prog_msg_t why, uint8_t flow, uint8_t kind);

#endif /* RCBENCH_ESC_PROG_INT_H */
