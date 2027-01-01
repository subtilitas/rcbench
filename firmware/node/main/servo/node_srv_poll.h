/**
 * @file
 * @brief The servo node's poll of the Core2350B: which exchange is due
 *        next, and the start of its UART receiver.  Pure C, under the host suite (test_node_srv_poll).
 *
 * The node asks the IOmcu of board 3 over the UART as the panel asks its
 * own over CAN (Controller Area Network): one request in flight.  The rows
 * and their periods (PLAN section 2.5; the conditional rows follow with the
 * panel's packets):
 *
 * | Row | Exchange | Every |
 * | --- | --- | --- |
 * | NODE_SRV_ROW_CONTROL | write CONTROL ARM and THROTTLE | 50ms |
 * | NODE_SRV_ROW_STATUS | read STATUS, 10 registers | 500ms; 50ms while fast |
 * | NODE_SRV_ROW_POWER | read POWER, 6 registers | 100ms |
 * | NODE_SRV_ROW_SUPPLY | read SUPPLY, 18 registers | 100ms |
 * | NODE_SRV_ROW_WIN_A | read SENSE_WIN_A, 32 registers | 50ms |
 * | NODE_SRV_ROW_WIN_B | read SENSE_WIN_B, 32 registers | 50ms |
 * | NODE_SRV_ROW_PASS | read PASS, 31 registers | 50ms; board 3, board 4 from 4.46 |
 * | NODE_SRV_ROW_CHANNELS | read CHANNELS, 8 registers | 50ms; board 4 before 4.46 |
 * | NODE_SRV_ROW_CHANNELS_HI | read CHANNELS_HI, 8 registers | 50ms; board 4 before 4.46 |
 * | NODE_SRV_ROW_BENCH | read BENCH, 13 registers | 50ms while an output is bound as a throttle |
 * | NODE_SRV_ROW_PASS_STAT | read PASS_STAT, 29 registers | 500ms; board 3, board 4 from 4.46 |
 * | NODE_SRV_ROW_OUTPUTS | read OUTPUTS, 32 registers | 1000ms |
 * | NODE_SRV_ROW_OUTPUTS_HI | read OUTPUTS_HI, 32 registers | 1000ms |
 * | NODE_SRV_ROW_CHAN_CFG | read CHAN_CFG, 32 registers | 1000ms |
 * | NODE_SRV_ROW_CHAN_CFG_HI | read CHAN_CFG_HI, 32 registers | 1000ms |
 * | NODE_SRV_ROW_PROG | read PROG, 28 registers | 1000ms |
 *
 * The rows from PASS on feed the node's screen (node_srv_view.h).  The
 * conditional rows (PASS, CHANNELS, CHANNELS_HI, BENCH, PASS_STAT) start
 * switched off; the link switches each on for the board IDENTITY names
 * and for the bindings OUTPUTS shows (node_srv_poll_set()).  A row
 * switched off is never due.
 *
 * After each IDENTITY taken every row is due again
 * (node_srv_poll_restart()) and the view forgets what it read before
 * (node_srv_view_forget()): the screen draws the board only once each of
 * its rows (node_srv_screen_rows()) has been answered again, with DATA or
 * with a NACK for a page the board does not have (the page then reads 0).
 *
 * A read answered DATA goes into the view.  A read answered NACK
 * BAD_PAGE is the board without the page: the row counts as read and
 * joins absent_rows until the next IDENTITY, and its page stays 0, never
 * taken as data; PASS or PASS_STAT absent switches the poll to CHANNELS
 * and CHANNELS_HI, as on a board 4 before 4.46.  Any other answer is
 * taken neither as data nor as read (node_srv_read_verdict()).
 *
 * Every row is due at the start.  A row is due again one period after it
 * was last taken, so a stalled link catches up with one exchange per row,
 * not a burst.  A row with a fast period is due one fast period after it
 * was taken as soon as fast applies.  The first row in the table that is
 * due goes first.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "link_uart.h"
#include "node_srv.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The rows, in the order they go when due together. */
typedef enum {
    NODE_SRV_ROW_CONTROL = 0, /**< write ARM and THROTTLE */
    NODE_SRV_ROW_STATUS,      /**< read STATUS */
    NODE_SRV_ROW_POWER,       /**< read POWER */
    NODE_SRV_ROW_SUPPLY,      /**< read SUPPLY */
    NODE_SRV_ROW_WIN_A,       /**< read SENSE_WIN_A */
    NODE_SRV_ROW_WIN_B,       /**< read SENSE_WIN_B */
    NODE_SRV_ROW_PASS,        /**< read PASS: node_srv_has_pass() */
    NODE_SRV_ROW_CHANNELS,    /**< read CHANNELS: board 4 without PASS */
    NODE_SRV_ROW_CHANNELS_HI, /**< read CHANNELS_HI: board 4 without PASS */
    NODE_SRV_ROW_BENCH,       /**< read BENCH: a throttle bound */
    NODE_SRV_ROW_PASS_STAT,   /**< read PASS_STAT: node_srv_has_pass() */
    NODE_SRV_ROW_OUTPUTS,     /**< read OUTPUTS */
    NODE_SRV_ROW_OUTPUTS_HI,  /**< read OUTPUTS_HI */
    NODE_SRV_ROW_CHAN_CFG,    /**< read CHAN_CFG */
    NODE_SRV_ROW_CHAN_CFG_HI, /**< read CHAN_CFG_HI */
    NODE_SRV_ROW_PROG,        /**< read PROG */
    NODE_SRV_ROWS,            /**< the count */
    NODE_SRV_ROW_NONE = -1,   /**< nothing due */
} node_srv_row_t;

/** @brief What a row asks for. */
typedef struct {
    uint8_t  page;      /**< LINK_PAGE_* */
    uint8_t  count;     /**< registers from 0 */
    uint16_t period_ms; /**< its period */
    uint16_t fast_ms;   /**< its period while fast; 0 for none */
} node_srv_row_def_t;

/** @brief The table, indexed by node_srv_row_t. */
extern const node_srv_row_def_t node_srv_rows[NODE_SRV_ROWS];

/** @brief The schedule's state.  The caller writes no field. */
typedef struct {
    uint32_t last_ms[NODE_SRV_ROWS]; /**< when each row was last taken */
    bool     taken[NODE_SRV_ROWS];   /**< it was taken since the start */
    bool     off[NODE_SRV_ROWS];     /**< switched off: never due */
} node_srv_poll_t;

/** @brief The rows switched off at the start, a mask of 1 << row. */
#define NODE_SRV_ROWS_COND                                              \
    ((1u << NODE_SRV_ROW_PASS) | (1u << NODE_SRV_ROW_CHANNELS)          \
     | (1u << NODE_SRV_ROW_CHANNELS_HI) | (1u << NODE_SRV_ROW_BENCH)    \
     | (1u << NODE_SRV_ROW_PASS_STAT))

/**
 * @brief Every row due; the rows of NODE_SRV_ROWS_COND switched off.
 * @param p The schedule.
 */
void node_srv_poll_init(node_srv_poll_t *p);

/**
 * @brief Switch a row on or off.  A row switched on again is due as its
 *        last take says.
 * @param p   The schedule.
 * @param row The row; NODE_SRV_ROW_NONE does nothing.
 * @param on  On.
 */
void node_srv_poll_set(node_srv_poll_t *p, node_srv_row_t row, bool on);

/** @brief The rows of PASS and PASS_STAT. */
#define NODE_SRV_ROWS_PASS ((1u << NODE_SRV_ROW_PASS) | (1u << NODE_SRV_ROW_PASS_STAT))

/**
 * @brief Whether the IOmcu serves PASS and PASS_STAT: board 3, and board
 *        4 from protocol 4.46 (LINK_MINOR_RSN9_PASS), unless either page
 *        answered BAD_PAGE on this link (the rsn9 console image speaks
 *        4.46 and has no pass-through).
 * @param hardware IDENTITY's board.
 * @param minor    IDENTITY's protocol minor.
 * @param absent   node_srv_view_t's absent_rows.
 * @return true when the IOmcu serves PASS and PASS_STAT.
 */
bool node_srv_has_pass(uint16_t hardware, uint16_t minor, uint32_t absent);

/**
 * @brief node_srv_has_pass() of a view.
 * @param v The view.
 * @return true when the view's IOmcu serves PASS.
 */
bool node_srv_view_pass(const node_srv_view_t *v);

/**
 * @brief The conditional rows a board and its bindings want.
 * @param hardware IDENTITY's board: with PASS (node_srv_has_pass()) PASS
 *                 and PASS_STAT, board 4 without it CHANNELS and
 *                 CHANNELS_HI.
 * @param minor    IDENTITY's protocol minor.
 * @param absent   The rows whose page answered BAD_PAGE on this link.
 * @param throttle An output is bound as a throttle: BENCH.
 * @return A mask of 1 << row, within NODE_SRV_ROWS_COND.
 */
uint32_t node_srv_poll_wanted(uint16_t hardware, uint16_t minor, uint32_t absent,
                              bool throttle);

/** @brief What a read's answer is to the view. */
typedef enum {
    NODE_SRV_READ_DATA = 0, /**< DATA with registers: taken into the view */
    NODE_SRV_READ_ABSENT,   /**< NACK BAD_PAGE: the board has no such page;
                                 counted as read, never as data */
    NODE_SRV_READ_AGAIN,    /**< any other answer: not taken, not read; the
                                 row is asked again at its next period */
} node_srv_read_t;

/**
 * @brief How a read's answer goes into the view.
 * @param op     The answer's link_op_t.
 * @param reason regs[0], the NACK's link_nack_t.
 * @param count  The registers it carries.
 * @return node_srv_read_t.
 */
node_srv_read_t node_srv_read_verdict(uint8_t op, uint16_t reason, uint8_t count);

/**
 * @brief The row due first.
 * @param p      The schedule.
 * @param now_ms The clock, ms.
 * @param fast   Rows with a fast period run at it.
 * @return The row, or NODE_SRV_ROW_NONE.
 */
node_srv_row_t node_srv_poll_next(const node_srv_poll_t *p, uint32_t now_ms,
                                  bool fast);

/**
 * @brief Whether one row is due: switched on, and never taken or its
 *        period passed (node_srv_poll_urgent() asks it for CONTROL and
 *        STATUS).
 * @param p      The schedule.
 * @param row    The row; NODE_SRV_ROW_NONE is never due.
 * @param now_ms The clock, ms.
 * @param fast   A row with a fast period runs at it.
 * @return true when due.
 */
bool node_srv_poll_due(const node_srv_poll_t *p, node_srv_row_t row,
                       uint32_t now_ms, bool fast);

/**
 * @brief The row that goes before a tunnel frame or a channel write:
 *        CONTROL when due, else STATUS when due.  CONTROL keeps its 50ms;
 *        STATUS keeps its period, 50ms while an ARM waits for a fault-free
 *        STATUS (`fast`), so a batch never holds back the read the ARM
 *        needs before its 300ms deadline, nor a fault bit.
 * @param p      The schedule.
 * @param now_ms The clock, ms.
 * @param fast   Rows with a fast period run at it.
 * @return NODE_SRV_ROW_CONTROL, NODE_SRV_ROW_STATUS or NODE_SRV_ROW_NONE.
 */
node_srv_row_t node_srv_poll_urgent(const node_srv_poll_t *p, uint32_t now_ms,
                                    bool fast);

/**
 * @brief A row was taken.
 * @param p      The schedule.
 * @param row    The row; NODE_SRV_ROW_NONE does nothing.
 * @param now_ms The clock when it was taken, ms.
 */
void node_srv_poll_taken(node_srv_poll_t *p, node_srv_row_t row,
                         uint32_t now_ms);

/**
 * @brief Make a row due now: a write that cannot wait for its period.
 * @param p   The schedule.
 * @param row The row; NODE_SRV_ROW_NONE does nothing.
 */
void node_srv_poll_now(node_srv_poll_t *p, node_srv_row_t row);

/**
 * @brief Every row due now, switched on or off as it was: after a new
 *        IDENTITY.
 * @param p The schedule.
 */
void node_srv_poll_restart(node_srv_poll_t *p);

/**
 * @brief The rows the screen needs read before it draws a board: every
 *        row switched on at the start and the board's conditional rows,
 *        BENCH and CONTROL left out.
 * @param hardware IDENTITY's board.
 * @param minor    IDENTITY's protocol minor.
 * @param absent   The rows whose page answered BAD_PAGE on this link.
 * @return A mask of 1 << row.
 */
uint32_t node_srv_screen_rows(uint16_t hardware, uint16_t minor, uint32_t absent);

/**
 * @brief Forget the pages read before a new IDENTITY: every page the poll
 *        fills reads 0, no row is read, @p need is what the screen waits
 *        for, and id_gen moves on (the trace starts again).
 * @param v    The view.
 * @param need node_srv_screen_rows() of the board, 0 for none taken.
 */
void node_srv_view_forget(node_srv_view_t *v, uint32_t need);

/**
 * @brief Row @p row read (or found absent): its bit set in read_rows and
 *        cleared in stale_rows.
 * @param v   The view.
 * @param row The row; NODE_SRV_ROW_NONE does nothing.
 */
void node_srv_view_took_row(node_srv_view_t *v, node_srv_row_t row);

/** @brief POWER's period on board 4 from protocol 4.44, ms: F8's pause
 *         request reaches the display within it and one exchange, inside
 *         the 20ms F8 allows the link. */
#define NODE_SRV_POWER_FAST_MS 10u

/**
 * @brief The POWER registers to read: 16 from board 4 at protocol 4.49 or
 *        later (LINK_PW_COUNT_MA, RAIL_MA the last), 13 from board 4 at
 *        4.44 to 4.48 (LINK_PW_COUNT_RSN9), else 6.
 * @param hardware IDENTITY's board.
 * @param minor    IDENTITY's protocol minor.
 * @return The count.
 */
uint8_t node_srv_power_count(uint16_t hardware, uint16_t minor);

/** @brief The F8 heartbeat pause as the display keeps it. */
typedef struct {
    bool     seen;  /**< a HB_PAUSE has been read since the start */
    uint8_t  seq;   /**< its sequence */
    bool     on;    /**< a pause runs */
    uint32_t until; /**< when it ends, ms */
} node_srv_pause_t;

/**
 * @brief No pause, no request seen.
 * @param p The state.
 */
void node_srv_pause_init(node_srv_pause_t *p);

/**
 * @brief A HB_PAUSE read: a new sequence with a pause over 0 starts a pause
 *        of that length, LINK_PW_PAUSE_MAX_MS at most, from @p now_ms.  The
 *        first read after the start only takes the sequence, so a request
 *        made before the display read the page is not acted on.
 * @param p      The state.
 * @param reg    HB_PAUSE.
 * @param now_ms The clock, ms.
 */
void node_srv_pause_take(node_srv_pause_t *p, uint16_t reg, uint32_t now_ms);

/**
 * @brief Whether the heartbeat is paused now; a pause past its end ends.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @return true while paused.
 */
bool node_srv_pause_on(node_srv_pause_t *p, uint32_t now_ms);

/**
 * @brief Start the node's UART receiver as after a 0x00, as
 *        link_uart_ring_init() starts the Core2350B's: on a line idle at
 *        the start the first answer is taken (the first all-off write's
 *        ACK), and noise on the line ends as one refused frame at its
 *        0x00.  The caller flushes what the
 *        driver received before it started.
 * @param rx The decoder.
 */
void node_srv_rx_start(link_uart_rx_t *rx);

/** @brief Whether the IOmcu sees the heartbeat the node drives. */
typedef enum {
    NODE_SRV_HB_UNKNOWN = 0, /**< STATUS not read since the last IDENTITY, or the IOmcu lost */
    NODE_SRV_HB_SEEN,        /**< STATUS read, FAULTS bit 4 (LINK_FAULT_HEARTBEAT) clear */
    NODE_SRV_HB_NOT_SEEN,    /**< STATUS read, FAULTS bit 4 set */
} node_srv_hb_t;

/**
 * @brief What the IOmcu's STATUS says about the heartbeat line: UNKNOWN
 *        while no IDENTITY is taken, the IOmcu is lost, or the STATUS row
 *        is not read (or absent) since the last IDENTITY; else SEEN with
 *        LINK_FAULT_HEARTBEAT clear and NOT_SEEN with it set.
 * @param v The view; NULL gives UNKNOWN.
 * @return node_srv_hb_t.
 */
static inline node_srv_hb_t node_srv_hb_seen(const node_srv_view_t *v)
{
    if (v == NULL || !v->linked || v->pol.iomcu_lost
        || (v->read_rows & (1u << NODE_SRV_ROW_STATUS)) == 0u
        || (v->absent_rows & (1u << NODE_SRV_ROW_STATUS)) != 0u) {
        return NODE_SRV_HB_UNKNOWN;
    }
    return (v->status[LINK_ST_FAULTS] & (uint16_t)LINK_FAULT_HEARTBEAT) != 0u
               ? NODE_SRV_HB_NOT_SEEN : NODE_SRV_HB_SEEN;
}

/**
 * @brief Whether STATUS or POWER is not read: the node's pill and
 *        RCNODE_T_SRV's unread both follow it.
 *
 * What the view holds of an unread page is 0 and says nothing.  STATUS counts
 * as node_srv_hb_seen() has it, POWER alike: read since the last IDENTITY,
 * not refused with BAD_PAGE, and the IOmcu not lost.
 * @param v The view; NULL is unread.
 * @return true while one of the two is not read.
 */
static inline bool node_srv_unread(const node_srv_view_t *v)
{
    const uint32_t row = 1u << NODE_SRV_ROW_POWER;
    return node_srv_hb_seen(v) == NODE_SRV_HB_UNKNOWN
           || (v->read_rows & row) == 0u || (v->absent_rows & row) != 0u;
}

/**
 * @brief Whether the PD mini behind the IOmcu is off as read: the node's pill
 *        and RCNODE_T_SRV's sup_off both follow it.
 *
 * Off takes the IOmcu there and its SUPPLY page read: OUTPUT 0, neither on
 * nor possibly on, no port's hold, no wiring waiting, and an enabled module
 * that answers.  An enabled module that never answered reads 0 everywhere
 * and is not known.
 * @param v The view; NULL is not off.
 * @return true when it is off as read.  With an IOmcu that has no SUPPLY page
 *         true on board 4 alone, which has no PD mini.
 */
static inline bool node_srv_sup_off(const node_srv_view_t *v)
{
    const uint32_t row = 1u << NODE_SRV_ROW_SUPPLY;
    if (v == NULL || !v->linked || v->pol.iomcu_lost || (v->read_rows & row) == 0u) {
        return false;
    }
    if ((v->absent_rows & row) != 0u) {
        return v->board == NODE_SRV_IOMCU_BOARD_RSN9;
    }
    const uint16_t f = v->supply[LINK_SP_FLAGS];
    return v->supply[LINK_SP_OUTPUT] == 0u
           && (f & (LINK_SP_ON | LINK_SP_LIVE | LINK_SP_PORT | LINK_SP_WIRE_WAIT)) == 0u
           && (v->supply[LINK_SP_ENABLE] == 0u || (f & LINK_SP_ONLINE) != 0u);
}

#ifdef __cplusplus
}
#endif
