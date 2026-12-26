/**
 * @file
 * @brief What esc_prog.c and esc_prog_file.c share.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ESC_PROG_INT_H
#define RCBENCH_ESC_PROG_INT_H

#include "esc_prog.h"

/** @brief What the model's commands are part of. */
enum {
    ESC_PROG_FLOW_NONE = 0, /**< none runs */
    ESC_PROG_FLOW_CONNECT, /**< OPEN, ENTER, READ */
    ESC_PROG_FLOW_LEAVE,   /**< LEAVE, CLOSE      */
    ESC_PROG_FLOW_ONE,     /**< one command       */
};

/**
 * @brief A message.
 * @param p      the model
 * @param m      the message
 * @param detail its code
 * @return @p m
 */
esc_prog_msg_t esc_prog_say(esc_prog_t *p, esc_prog_msg_t m, uint16_t detail);

/**
 * @brief Whether the one command slot is free for the operator's next command:
 *        every one asks here before esc_prog_issue(), which writes over what
 *        the slot holds.  An ABORT not handed out yet stands in it until the
 *        frame collects it (esc_prog_next_cmd()); only another ABORT takes
 *        its place.
 * @param p the model
 * @return ESC_PROG_MSG_NONE; ESC_PROG_MSG_ABORTED while the ABORT stands, which
 *         leaves its word as it is; ESC_PROG_MSG_BUSY with a command or a flow
 *         under way, or the link not ready
 */
esc_prog_msg_t esc_prog_free_why(const esc_prog_t *p);

/**
 * @brief A command made, its pass offered.
 * @param p    the model
 * @param kind what it asks
 * @return it, to fill
 */
esc_prog_cmd_t *esc_prog_issue(esc_prog_t *p, esc_prog_cmd_kind_t kind);

#endif /* RCBENCH_ESC_PROG_INT_H */
