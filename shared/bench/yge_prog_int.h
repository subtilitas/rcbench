/**
 * @file
 * @brief What yge_prog.c and yge_prog_file.c share.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_YGE_PROG_INT_H
#define RCBENCH_YGE_PROG_INT_H

#include "yge_prog.h"

/**
 * @brief The page and the panel as the last feed had them.
 * @param p The model.
 * @return They, for prog_slot.h; its outcome is the feed's own.
 */
prog_seen_t yge_prog_seen(const yge_prog_t *p);

/**
 * @brief Whether the slot is free for the operator's next command:
 *        prog_slot_free_why().
 * @param p The model.
 * @return PROG_MSG_NONE, or why not.
 */
prog_msg_t yge_prog_free_why(const yge_prog_t *p);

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
yge_prog_cmd_t *yge_prog_go(yge_prog_t *p, prog_msg_t why, uint8_t flow, uint8_t kind);

/**
 * @brief Whether a write may go now: the gate of an operation on an ESC that
 *        answered, a table that is written, and a draft of the read copy as it
 *        stands.  Says nothing.
 * @param p        the model
 * @param n        the draft's values
 * @param reads    the read copy it was made from
 * @param read_crc and its CRC
 * @return PROG_MSG_NONE, or why not
 */
prog_msg_t yge_prog_write_gate(const yge_prog_t *p, uint16_t n,
                               uint16_t reads, uint16_t read_crc);

/**
 * @brief WRITE goes: the command, its draft and the read copy it was made
 *        from.
 * @param p        the model
 * @param draft    the draft
 * @param n        its values
 * @param reads    LINK_YP_READS
 * @param read_crc LINK_YP_READ_CRC
 */
void yge_prog_write_go(yge_prog_t *p, const uint16_t *draft, uint16_t n,
                       uint16_t reads, uint16_t read_crc);

#endif /* RCBENCH_YGE_PROG_INT_H */
