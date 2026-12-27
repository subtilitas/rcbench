/**
 * @file
 * @brief The remote IOmcu context ("rio"): the servo node's IOmcu as the
 *        panel reads and writes it through the page tunnel (srv_tun.h), with
 *        the link code the local IOmcu uses (link_host.h, link_port.h), on
 *        a task of its own and never on the control task.  Pure C, under
 *        the host suite (test_rio); firmware/panel/main/panel_rio.c runs one
 *        on its task `rio`.
 *
 * What it holds:
 *
 * - A link_host_t and a batch port (link_batch_port()): bind_link.h,
 *   kst_link.h and the other link code run on rio_host() and rio_port() as
 *   they run on the local host, each call one tunnel job.  The tunnel
 *   (rio_tunnel_t) is blocking: the panel's hands the job to the `blec`
 *   task and waits for its end.
 * - Requests (rio_req_t): up to RIO_OPS_MAX reads or writes of one window
 *   each, run in order to the first refusal or failure, the result to the
 *   request's callback on rio's task.  At most RIO_Q_MAX wait; a session's
 *   go before a snapshot's.
 * - Two modes.  RIO_SESSION: a programmer session, a bind write or a power
 *   write depends on the exchange.  A job that ends SRV_TUN_TIMEOUT,
 *   SRV_TUN_NO_ANSWER, SRV_TUN_LINK_END or SRV_TUN_BUSY then counts one
 *   error (rio_errors()), which the panel takes as every other: its STOP
 *   latched, both IOmcus SAFE, every output off.  RIO_SNAPSHOT: the same
 *   ends count none; the snapshot goes stale and its readers show `--`.
 *   DROPPED, CLOSED, REFUSED and NOT SENT count no error in either mode:
 *   a stop that caused the first is its own event, the others ran
 *   nothing.  Nothing is sent again by rio: a write that was DROPPED may
 *   have landed.
 * - The snapshot (rio_snap_t) of the node's IOmcu, a pass every RIO_SNAP_MS
 *   (1000ms) while the link stands and no session holds the tunnel:
 *   IDENTITY; CATALOGUE once a link and again when IDENTITY changes (an
 *   IOmcu swapped); OUTPUTS and CHAN_CFG, their _HI pages from protocol
 *   4.41; PROG.  One page a step, so a request waits for one page at most.
 *   A pass that fails keeps what it read and names the failure.
 *
 * Every function of one context is called from one task.  Times are
 * unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "link_host.h"
#include "link_msg.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pins.h"
#include "link_pages_prog.h"
#include "link_port.h"
#include "srv_tun.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and limits. @{ */
#define RIO_SNAP_MS       1000u /**< a snapshot pass this often */
#define RIO_SNAP_STALE_MS 2500u /**< a snapshot older than this is stale:
                                     two passes and 500ms */
#define RIO_Q_MAX            4u /**< requests waiting at most */
#define RIO_OPS_MAX          4u /**< reads or writes of one request */
/** @} */

/** @brief What an exchange depends on. */
typedef enum {
    RIO_SNAPSHOT = 0, /**< a read of the snapshot: a failure is no error */
    RIO_SESSION,      /**< a session, a bind or a power write: a timeout
                           is an error */
} rio_mode_t;

/** @brief One read or write of a window. */
typedef struct {
    bool     write;                /**< a write, else a read */
    uint8_t  page;                 /**< the page */
    uint8_t  offset;               /**< its first register */
    uint8_t  count;                /**< 1 to LINK_MAX_REGS */
    uint16_t regs[LINK_MAX_REGS];  /**< a write's values */
} rio_op_t;

/** @brief A request's result. */
typedef struct {
    uint8_t    status;   /**< srv_tun_status_t of the job that ended it;
                              SRV_TUN_DONE when every op was answered */
    uint8_t    done;     /**< ops answered, a refused one included */
    bool       error;    /**< it counted an error (RIO_SESSION) */
    link_msg_t reply[RIO_OPS_MAX]; /**< each answered op's DATA, ACK or NACK */
} rio_res_t;

/** @brief A request (struct rio_req, below). */
typedef struct rio_req rio_req_t;

/**
 * @brief A request's end, on rio's task.
 * @param ctx The request's ctx.
 * @param req The request.
 * @param res Its result.
 */
typedef void (*rio_done_fn)(void *ctx, const rio_req_t *req,
                            const rio_res_t *res);

/** @brief A request: its ops run in order and stop at the first NACK
 *         (negative acknowledge) or failure. */
struct rio_req {
    rio_op_t    op[RIO_OPS_MAX]; /**< the ops */
    uint8_t     n;               /**< 1 to RIO_OPS_MAX */
    uint8_t     mode;            /**< rio_mode_t */
    rio_done_fn done;            /**< called at its end, NULL none */
    void       *ctx;             /**< passed to done */
};

/**
 * @brief The tunnel as rio uses it: one job carried to its end.
 */
typedef struct {
    /**
     * @brief Carry @p n frames to the node's IOmcu and wait for the job's
     *        end (srv_tun.h's rules).
     * @return srv_tun_status_t; *got the answers in @p ans.
     */
    uint8_t  (*run)(void *ctx, const rcnode_tun_frame_t *f, uint16_t n,
                    rcnode_tun_frame_t *ans, uint16_t *got);
    uint32_t (*now_ms)(void *ctx);  /**< the ms clock */
    void      *ctx;                 /**< passed to both */
} rio_tunnel_t;

/** @brief The snapshot of the node's IOmcu. */
typedef struct {
    uint32_t gen;        /**< the link it belongs to (rio_link()) */
    uint32_t id_gen;     /**< IDENTITY changes on this link, counted */
    bool     have_id;    /**< id read on this link */
    bool     have_cat;   /**< cat read for this IDENTITY */
    bool     have_out;   /**< out read on this link */
    bool     have_cfg;   /**< cfg read on this link */
    bool     have_prog;  /**< prog read on this link */
    uint16_t id[LINK_ID_COUNT];      /**< IDENTITY */
    uint16_t cat[LINK_CAT_COUNT];    /**< CATALOGUE */
    uint16_t out[LINK_OS_ALL];       /**< OUTPUTS, then OUTPUTS_HI */
    uint16_t cfg[LINK_CC_ALL];       /**< CHAN_CFG, then CHAN_CFG_HI */
    uint16_t prog[LINK_PG_REGS];     /**< PROG */
    bool     complete;   /**< a pass completed on this link */
    uint32_t at_ms;      /**< when the last one did */
    uint32_t from_ms;    /**< when that pass started: a page read before a
                              write the caller made shows in a pass that
                              started before the write ended */
    uint8_t  status;     /**< the last pass's end: SRV_TUN_DONE, or the
                              status of the job that failed it */
} rio_snap_t;

/** @brief The context.  Its members are private but for the tests. */
typedef struct {
    link_host_t  host;      /**< the node's IOmcu as a far end */
    link_port_t  port;      /**< rio_carry() through the tunnel */
    link_batch_t batch;     /**< the port's transport */
    rio_tunnel_t tun;       /**< the tunnel */
    uint8_t      mode;      /**< rio_mode_t of the exchange under way */
    bool         held;      /**< a session holds the tunnel (rio_hold()) */
    uint8_t      last;      /**< srv_tun_status_t of the last job */
    bool         up;        /**< the tunnel stands */
    uint32_t     gen;       /**< the link's generation */
    rio_req_t    q[RIO_Q_MAX]; /**< requests waiting, sessions first */
    uint8_t      qn;        /**< how many */
    rio_snap_t   snap;      /**< the snapshot */
    uint8_t      step;      /**< the snapshot pass's next page, 0 none */
    uint32_t     pass_ms;   /**< when the last pass started */
    bool         pass_any;  /**< a pass started on this link */
    uint32_t     errors;    /**< session failures, counted */
    uint32_t     jobs;      /**< jobs carried */
    uint32_t     ends[SRV_TUN_STATUS_COUNT]; /**< jobs ended, by status */
} rio_t;

/**
 * @brief Set up: no link, an empty snapshot; @p tun copied.
 * @param r   The context; NULL does nothing.
 * @param tun The tunnel; NULL leaves none (every job SRV_TUN_NOT_SENT).
 */
void rio_init(rio_t *r, const rio_tunnel_t *tun);

/**
 * @brief The tunnel's state, every step: a new @p gen or a link down clears
 *        the snapshot; down, every request waiting ends SRV_TUN_NOT_SENT.
 * @param r   The context; NULL does nothing.
 * @param up  The tunnel stands: a node linked with the stream, and SRV_TUN
 *            not refused.
 * @param gen The link's generation: one more for each new link.
 */
void rio_link(rio_t *r, bool up, uint32_t gen);

/**
 * @brief Whether a request is well formed: n 1 to RIO_OPS_MAX, a mode of
 *        rio_mode_t, each op's window 1 to LINK_MAX_REGS registers within a
 *        page.
 * @param req The request; NULL is not.
 * @return true when rio_submit() takes it on a queue with room.
 */
bool rio_req_ok(const rio_req_t *req);

/**
 * @brief Queue a request; a RIO_SESSION one before every RIO_SNAPSHOT one.
 * @param r   The context.
 * @param req The request: n 1 to RIO_OPS_MAX, each op's window within a
 *            page.  Copied.
 * @return false for NULL, a bad request or a full queue.
 */
bool rio_submit(rio_t *r, const rio_req_t *req);

/**
 * @brief One step: the first request waiting, else one page of a snapshot
 *        pass when one is due.
 * @param r      The context; NULL does nothing.
 * @param now_ms The clock, ms.
 * @return true when it carried a job or ended a request.
 */
bool rio_step(rio_t *r, uint32_t now_ms);

/**
 * @brief A session holds the tunnel: no snapshot pass, and the exchanges
 *        on rio_host() count their failures as errors.
 * @param r    The context; NULL does nothing.
 * @param hold Held, or let go.
 */
void rio_hold(rio_t *r, bool hold);

/**
 * @brief Carry @p n frames as one job in the current mode, for a session
 *        that packs frames itself (18 a write).  Counts as rio_step()'s
 *        jobs do.
 * @param r   The context.
 * @param f   The frames, 1 to SRV_TUN_JOB_MAX.
 * @param n   Their count.
 * @param ans Receives the answers.
 * @param got Receives their count.
 * @return srv_tun_status_t; SRV_TUN_NOT_SENT without the link or for a
 *         NULL argument.
 */
uint8_t rio_frames(rio_t *r, const rcnode_tun_frame_t *f, uint16_t n,
                   rcnode_tun_frame_t *ans, uint16_t *got);

/**
 * @brief The host state for link code run on rio's task.
 * @param r The context.  @return Its host, NULL for NULL.
 */
link_host_t *rio_host(rio_t *r);

/**
 * @brief The batch port for link code run on rio's task.
 * @param r The context.  @return Its port, NULL for NULL.
 */
const link_port_t *rio_port(const rio_t *r);

/**
 * @brief The last job's end, for a caller of rio_host()'s link code whose
 *        call returned false.
 * @param r The context.  @return srv_tun_status_t; SRV_TUN_NOT_SENT for NULL.
 */
uint8_t rio_last(const rio_t *r);

/**
 * @brief Whether a session holds the tunnel (rio_hold()).
 * @param r The context.  @return true while held; false for NULL.
 */
bool rio_held(const rio_t *r);

/**
 * @brief Session failures, counted: each new one is an error.
 * @param r The context.  @return The count; 0 for NULL.
 */
uint32_t rio_errors(const rio_t *r);

/**
 * @brief Whether a snapshot is current: a pass completed on this link
 *        within RIO_SNAP_STALE_MS.
 * @param s      The snapshot; NULL is not.
 * @param now_ms The clock, ms.
 * @return true when a snapshot is current.
 */
bool rio_snap_fresh(const rio_snap_t *s, uint32_t now_ms);

/** @brief No programming port on a pin (rio_snap_pport()). */
#define RIO_NO_PPORT 0xFFu

/**
 * @brief The programming port whose PIN is @p gpio, as the snapshot's PROG
 *        page reads it.
 * @param s    The snapshot; NULL has none.
 * @param gpio The pin.
 * @return 0 to LINK_PG_PORTS_MAX - 1; RIO_NO_PPORT for none, one whose pin
 *         the IOmcu refused, or a page not read.
 */
uint8_t rio_snap_pport(const rio_snap_t *s, uint8_t gpio);

/**
 * @brief Whether a job's end counts as an error in @p mode.
 * @param mode   rio_mode_t.
 * @param status srv_tun_status_t.
 * @return true for RIO_SESSION and TIMEOUT, NO ANSWER, LINK END or BUSY.
 */
bool rio_is_error(uint8_t mode, uint8_t status);

#ifdef __cplusplus
}
#endif
