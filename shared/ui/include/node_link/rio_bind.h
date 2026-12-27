/**
 * @file
 * @brief OUTPUTS' binding written to the servo node's IOmcu through the
 *        remote IOmcu context (rio.h), on rio's task.  Pure C, under the
 *        host suite (test_rio_bind); firmware/panel/main/panel_rio_bind.c
 *        runs it as a rio service.
 *
 * A job is one binding of board 4 (the rsn9 carrier) from the screen's node
 * view (outputs_node.h).  rio_bind_run() takes it in this order:
 *
 * | Check | Result |
 * | --- | --- |
 * | a session holds the tunnel (rio_held()) | REFUSED, RIO_BIND_SESSION, nothing sent |
 * | no tunnel, or no complete snapshot within RIO_SNAP_STALE_MS (2500ms) | NO LINK, nothing sent |
 * | the snapshot's IDENTITY names another board than the job's, or a board other than 4 | REFUSED, RIO_BIND_BOARD, nothing sent |
 * | the binding does not fit the IOmcu's protocol minor (bind_link_fits()) | REFUSED, nothing sent |
 *
 * Then the pages of bind_link_write_pages(): 33 exchanges to a 4.41 or
 * later IOmcu, each one tunnel job, in session mode (rio_hold()): a job
 * that ends TIMEOUT, NO ANSWER, LINK END or BUSY counts an error of the
 * panel (rio_errors()), which latches its STOP and switches every output
 * off.  No SERVO rate reset leads them: the tunnel refuses every SERVO
 * write (bind_link_write_pages()).  A refusal by the IOmcu is followed by
 * a read of BIND's WHY (bind_link_why()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "out_bind.h"
#include "rio.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The longest a job can take before rio_bind_run() returns: every
 *        exchange it can carry, each at its own longest.  @{
 */
/** @brief Exchanges of one job: the 33 of bind_link_write_pages() to a
 *         4.41 or later IOmcu and the read of BIND's WHY after a
 *         refusal. */
#define RIO_BIND_EXCHANGES 34u
/** @brief One exchange at its longest: up to 1000ms for a KEEPALIVE slot
 *         that takes the write, then SRV_TUN_ANSWER_MS for the answer;
 *         past either the job ends. */
#define RIO_BIND_EXCHANGE_MS (1000u + SRV_TUN_ANSWER_MS)
/** @brief A job's bound: 34 x 2000ms = 68000ms.  A write healthy at any
 *         pace returns before it; the screen gives up on a result only
 *         after it (outputs_node.h). */
#define RIO_BIND_JOB_MAX_MS (RIO_BIND_EXCHANGES * RIO_BIND_EXCHANGE_MS)
/** @} */

/** @brief Why rio_bind_run() refused a job without sending it. */
typedef enum {
    RIO_BIND_SENT = 0, /**< the job was sent; result says how it ended */
    RIO_BIND_SESSION,  /**< a programmer session holds the tunnel */
    RIO_BIND_NO_SNAP,  /**< no tunnel, or no current snapshot */
    RIO_BIND_BOARD,    /**< the node's IOmcu is not the job's board 4 */
    RIO_BIND_FIT,      /**< the binding does not fit the IOmcu's minor */
} rio_bind_gate_t;

/** @brief What a job writes. */
typedef enum {
    RIO_BIND_SLOTS = 0, /**< the binding: OUTPUTS and CHAN_CFG */
    RIO_BIND_PORT_ON,   /**< a programming port on a pin, FUNC SERVO PWM */
    RIO_BIND_PORT_OFF,  /**< a programming port without a pin */
    RIO_BIND_REGS,      /**< the windows of blk, in their order, each taken
                             or refused by itself; the first refused ends
                             the job (servo_node_prep.h) */
} rio_bind_kind_t;

#define RIO_BIND_BLK_REGS 4u /**< registers of a register job's window */
#define RIO_BIND_BLKS     4u /**< the most windows of one */
/** @brief One window: @p n registers of a page. */
typedef struct {
    uint8_t  page;                 /**< OUTPUTS, CHAN_CFG, their _HI, PROG */
    uint8_t  off;                  /**< its first register */
    uint8_t  n;                    /**< 1 to RIO_BIND_BLK_REGS */
    uint16_t v[RIO_BIND_BLK_REGS]; /**< the values */
} rio_bind_blk_t;

/** @brief One binding to write. */
typedef struct {
    uint32_t  seq;  /**< the screen's write number, 1 and up */
    outbind_t bind; /**< the binding, of board 4; a port job reads its board
                         alone */
    uint8_t   kind; /**< rio_bind_kind_t */
    uint8_t   port; /**< a port job's programming port, from 0 */
    uint8_t   gpio; /**< RIO_BIND_PORT_ON's pin */
    uint8_t   blks; /**< RIO_BIND_REGS' windows */
    rio_bind_blk_t blk[RIO_BIND_BLKS]; /**< they */
} rio_bind_job_t;

/** @brief What became of a job. */
typedef struct {
    uint32_t seq;    /**< the job's */
    uint8_t  result; /**< outputs_result_t: OK, NO LINK or REFUSED */
    uint8_t  gate;   /**< rio_bind_gate_t */
    uint8_t  why;    /**< link_bind_why_t the IOmcu gave, LINK_BW_NONE none */
    uint8_t  status; /**< srv_tun_status_t of the last tunnel job */
    uint32_t end_ms; /**< when it ended */
} rio_bind_res_t;

/**
 * @brief Write @p job's binding to the node's IOmcu on @p r, the checks of
 *        the table above first.
 *
 * A port job writes the PROG page instead: FUNC SERVO PWM, then PIN, so
 * the IOmcu judges the pin under the function it keeps; or its pulse bit
 * off where the snapshot shows it, then PIN none.  Both registers are kept
 * in the IOmcu's flash.
 * @param r      The context, on its own task.
 * @param job    The job.
 * @param min_us The throttle channels' low endpoint, µs
 *               (outbind_to_chan_cfg()).
 * @param max_us Their high endpoint, µs.
 * @param now_ms The clock when the job starts, ms.
 * @param out    Receives what became of it; its end_ms is the tunnel's
 *               clock when it ended, or @p now_ms for a job not sent.
 */
void rio_bind_run(rio_t *r, const rio_bind_job_t *job, uint16_t min_us,
                  uint16_t max_us, uint32_t now_ms, rio_bind_res_t *out);

#ifdef __cplusplus
}
#endif
