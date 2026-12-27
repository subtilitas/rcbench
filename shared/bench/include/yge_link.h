/**
 * @file
 * @brief The panel's half of the YGE_PROG and YGE_DATA link pages, protocol
 *        4.42 on: one operation of a session with a YGE ESC (electronic speed
 *        controller) on its telemetry wire, asked and followed.
 *
 * The session and its rules run on the IOmcu (shared/outputs/yge_port.h,
 * docs/LinkYge.md).  A panel names an operation and hands over a draft; there
 * is no raw transaction.  One request goes at a time.  How it goes out, STOP
 * and ABORT ahead of it, the CLOSE after a panel restart, the errors counted
 * and the fetch of the read copy are page_req.h's, on the @c req of
 * yge_link_t.  Here is what is YGE's own:
 *
 *   - WRITE sends block LINK_YD_DRAFT and, for a table of more than 32
 *     entries, the one after it;
 *   - OPEN, ENTER and WRITE stage 8 registers, 2 frames;
 *   - the key goes with ENTER and WRITE.  A caller asks them only at the end
 *     of the operator's 2s hold (yge_prog.h);
 *   - HAND_DONE, READ, LEAVE, CLEAR and CLOSE are page_req_plain()'s;
 *   - the read copy is 1 to 64 entries in 1 or 2 blocks, and its
 *     oy_guard_table_crc() is held against LINK_YP_READ_CRC.
 *
 * The caller makes each exchange of page_req_next() and reports how it went to
 * yge_link_done(), or calls yge_link_service().  One caller only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_YGE_LINK_H
#define RCBENCH_YGE_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_yge.h"
#include "openyge.h"
#include "page_req.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A request running this long after its command was taken is cut from
 *         here with ABORT, ms.  The longest is a WRITE: a read of 10000ms at
 *         most, 31 writes of 3 tries of 400ms, and a read of 10000ms after,
 *         57200ms; an ENTER is 3000ms + 3000ms + 20000ms + 3000ms and its
 *         requests. */
#define YGE_LINK_RUN_MAX_MS 90000u
/** @brief Values of the read copy and the draft at most: 2 blocks. */
#define YGE_LINK_VALUES_MAX (2u * LINK_YD_COUNT)

_Static_assert(YGE_LINK_VALUES_MAX == OPENYGE_MAX_PARAMS,
               "two blocks hold the largest table");

/** @brief The caller's copy of the page: a plain value. */
typedef struct {
    page_req_phase_t phase; /**< where the module is                          */
    uint16_t minor;     /**< the IOmcu's protocol minor; 0 while none answers */
    bool     known;     /**< the fields below were read                       */
    uint8_t  state;     /**< a link_yge_state_t                               */
    uint16_t flags;     /**< LINK_YP_F_*                                      */
    bool     held;      /**< the page holds a pin, or takes one: not FREE     */
    bool     ours;      /**< this module opened it since the link came up     */
    uint8_t  port;      /**< the programming port held, 0xFF when free        */
    uint8_t  line;      /**< a link_yge_line_t                                */
    uint8_t  gpio;      /**< the GPIO; 0xFF for none                          */
    uint8_t  op;        /**< the last operation                               */
    uint8_t  result;    /**< its link_yge_result_t                            */
    uint8_t  refusal;   /**< the last command's link_yge_ref_t                */
    uint8_t  ses;       /**< the session's last result                        */
    uint8_t  guard;     /**< the guard's last refusal                         */
    uint16_t bad_index; /**< the index the guard refused                      */
    uint16_t type;      /**< the read copy's type code, index 11              */
    uint32_t firmware;  /**< its firmware, 103555 for V1.03555                */
    uint32_t serial;    /**< its serial number                                */
    uint16_t entries;   /**< entries of the read copy; 0 before a read        */
    uint16_t reads;     /**< LINK_YP_READS                                    */
    uint16_t read_crc;  /**< LINK_YP_READ_CRC                                 */
    uint8_t  seen;      /**< indices of the table being read seen so far      */
    uint8_t  writing;   /**< the index being written, 0xFF none               */
    uint16_t t_ms;      /**< ms in this state, stops at 65535                 */
    uint8_t  ses_state; /**< the session's state, an oy_state_t               */
    uint8_t  ro_why;    /**< why the read copy is read-only, an oy_ref_t      */
    uint16_t misses;    /**< requests and writes not answered in time         */
    uint16_t dropped;   /**< frames dropped                                   */
} yge_link_readout_t;

/** @brief The ESC's table as the IOmcu holds it. */
typedef struct {
    uint32_t gen;      /**< counts the copies; 0 for none yet                 */
    uint16_t reads;    /**< LINK_YP_READS it belongs to                       */
    uint16_t read_crc; /**< LINK_YP_READ_CRC it has                           */
    uint16_t entries;  /**< values of @c value                                */
    uint16_t value[YGE_LINK_VALUES_MAX]; /**< the table, index 0 first; 0 past
                                              @c entries                      */
} yge_link_image_t;

/** @brief What ENTER stages. */
typedef struct {
    uint8_t  power;   /**< a link_yge_power_t                                 */
    uint16_t mv;      /**< the supply's voltage, mV                           */
    uint16_t ma;      /**< the supply's limit, mA                             */
    uint16_t boot_ms; /**< the boot wait, ms                                  */
} yge_link_power_t;

/** @brief The state of the module. */
typedef struct {
    page_req_t req;         /**< the request, a STOP or ABORT, the link and the
                                 read copy on its way                         */
    uint16_t fetch_buf[YGE_LINK_VALUES_MAX]; /**< its blocks as they come     */
    yge_link_image_t image; /**< the read copy                                */
} yge_link_t;

/**
 * @brief Sets up the module at a panel's start: no IOmcu, and a CLOSE owed for
 *        a pin the first read finds held.
 * @param l The module.
 */
void yge_link_init(yge_link_t *l);

/**
 * @brief The link went: a request on its way ends as PAGE_REQ_OUT_NO_ANSWER,
 *        and nothing is read or written until it comes up again.
 * @param l The module.
 */
void yge_link_lost(yge_link_t *l);

/**
 * @brief An IOmcu answered with protocol minor @p minor.
 * @param l     The module.
 * @param minor The IOmcu's protocol minor.
 */
void yge_link_came_up(yge_link_t *l, uint16_t minor);

/**
 * @brief OPEN the programming port @p port: the outcome comes when the page
 *        has left STOPPING.
 * @param l    The module.
 * @param port The port, 0 to 3; the page judges it.
 * @param id   The caller's number of the request.
 * @return PAGE_REQ_START_OK when it is on its way, else why not; nothing is
 *         sent then.
 */
page_req_start_t yge_link_open(yge_link_t *l, uint8_t port, uint32_t id);

/**
 * @brief ENTER, with the key: the outcome comes at READY, at HAND_WAIT or at
 *        its end.
 * @param l  The module.
 * @param p  What it stages; the values are the page's to judge.
 * @param id The caller's number of the request.
 * @return As yge_link_open().
 */
page_req_start_t yge_link_enter(yge_link_t *l, const yge_link_power_t *p,
                                uint32_t id);

/**
 * @brief WRITE, with the key, a draft made from the read copy READS and
 *        READ_CRC name.
 * @param l        The module.
 * @param draft    The draft, index 0 first.
 * @param n        Its values, LINK_YP_ENTRIES's, 1 to YGE_LINK_VALUES_MAX.
 * @param reads    LINK_YP_READS it was made from.
 * @param read_crc LINK_YP_READ_CRC it was made from.
 * @param id       The caller's number of the request.
 * @return As yge_link_open().
 */
page_req_start_t yge_link_write(yge_link_t *l, const uint16_t *draft,
                                uint16_t n, uint16_t reads, uint16_t read_crc,
                                uint32_t id);

/**
 * @brief How the exchange page_req_next() gave went.
 * @param l      The module.
 * @param result PAGE_REQ_ACK, a NACK's reason or PAGE_REQ_NO_ANSWER.
 * @param regs   A read's registers, x.n of them; NULL for a write.
 */
void yge_link_done(yge_link_t *l, int result, const uint16_t *regs);

/**
 * @brief Up to PAGE_REQ_PASS_MAX exchanges through @p xchg: one pass.  Stops
 *        after an exchange without an answer.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param xchg   The caller's exchange.
 * @param ctx    Its context.
 * @return The exchanges made.
 */
unsigned yge_link_service(yge_link_t *l, uint32_t now_ms, page_req_xchg_fn xchg,
                          void *ctx);

/**
 * @brief The caller's copy of the page.
 * @param l The module.
 * @param r Receives it.
 */
void yge_link_readout(const yge_link_t *l, yge_link_readout_t *r);

/**
 * @brief The read copy.
 * @param l The module.
 * @return It; gen 0 for none yet, NULL for a NULL module.
 */
const yge_link_image_t *yge_link_image(const yge_link_t *l);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_YGE_LINK_H */
