/**
 * @file
 * @brief The panel's half of the ESC_WIRE and ESC_DATA link pages, protocol 4.34
 *        on: one operation of a session with an ESC (electronic speed
 *        controller) on its signal wire, asked and followed.
 *
 * The session and its rules run on the IOmcu (shared/outputs/esc_port.h,
 * docs/LinkEsc.md).  A panel names an operation and hands over a draft; there is
 * no raw transaction.  One request goes at a time.  How it goes out, STOP and
 * ABORT ahead of it, the CLOSE after a panel restart, the errors counted and the
 * fetch of the read copy are page_req.h's, on the @c req of esc_link_t.  Here
 * is what is the ESC wire's own:
 *
 *   - RESTORE sends the backup's identity, block LINK_ED_BACKUP, ahead of the
 *     draft's blocks;
 *   - OPEN, ENTER, WRITE and RESTORE stage 10 registers, 3 frames;
 *   - the key goes with WRITE and RESTORE;
 *   - DONE, READ, LEAVE, CLEAR and CLOSE are page_req_plain()'s;
 *   - the read copy is up to 4 blocks of the page, then the name, `info` and
 *     `music`, and link_crc() of LINK_EW_LEN bytes is held against
 *     LINK_EW_READ_CRC.
 *
 * The caller makes each exchange of page_req_next() and reports how it went to
 * esc_link_done(), or calls esc_link_service().  One caller only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ESC_LINK_H
#define RCBENCH_ESC_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_esc.h"
#include "page_req.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A request running this long after its command was taken is cut from
 *         here, ms: the longest hold 120000ms, its supply 3000ms + 10000ms + 3000ms
 *         and an identification under 10000ms. */
#define ESC_LINK_RUN_MAX_MS 150000u
/** @brief Bytes of the read copy and the draft at most: 4 blocks. */
#define ESC_LINK_PAGE_MAX (4u * LINK_ED_BLOCK_BYTES)

/** @brief The caller's copy of the page: a plain value. */
typedef struct {
    page_req_phase_t phase; /**< where the module is                          */
    uint16_t minor;     /**< the IOmcu's protocol minor; 0 while none answers */
    bool     known;     /**< the fields below were read                       */
    uint8_t  state;     /**< a link_esc_state_t                               */
    uint16_t flags;     /**< LINK_EW_F_*                                      */
    bool     held;      /**< the page holds a pin, or takes one: not FREE     */
    bool     ours;      /**< this module opened it since the link came up     */
    uint16_t target;    /**< LINK_EW_TARGET                                   */
    uint8_t  line;      /**< a link_esc_line_t                                */
    uint8_t  gpio;      /**< the GPIO; 0xFF for none                          */
    uint8_t  op;        /**< the last operation                               */
    uint8_t  result;    /**< its link_esc_result_t                            */
    uint8_t  refusal;   /**< the last command's link_esc_ref_t                */
    uint8_t  ses;       /**< the session's last result                        */
    uint8_t  guard;     /**< the guard's last refusal                         */
    uint8_t  fw;        /**< the firmware                                     */
    uint8_t  layout;    /**< the layout or revision                           */
    uint8_t  why;       /**< why it is not written                            */
    uint8_t  cpu;       /**< the processor the first contact named            */
    uint16_t signature; /**< an EFM8's                                        */
    uint16_t len;       /**< bytes of the page                                */
    uint16_t bad_off;   /**< LINK_EW_BAD_OFF                                  */
    uint16_t clipped;   /**< LINK_EW_CLIPPED                                  */
    uint16_t tries;     /**< LINK_EW_TRIES                                    */
    uint16_t reads;     /**< LINK_EW_READS                                    */
    uint16_t read_crc;  /**< LINK_EW_READ_CRC                                 */
    uint16_t t_ms;      /**< ms in this state, stops at 65535                 */
    uint8_t  pin_code;  /**< ARM: the pin code                                */
    uint8_t  flash_code; /**< ARM: the flash code                             */
    uint8_t  protocol;  /**< ARM: the bootloader's protocol                   */
} esc_link_readout_t;

/** @brief The ESC's page as the IOmcu holds it. */
typedef struct {
    uint32_t gen;      /**< counts the copies; 0 for none yet                 */
    uint16_t reads;    /**< LINK_EW_READS it belongs to                       */
    uint16_t read_crc; /**< LINK_EW_READ_CRC it has                           */
    uint16_t len;      /**< bytes of @c page                                  */
    uint8_t  page[ESC_LINK_PAGE_MAX];     /**< the page as read               */
    char     name[LINK_ED_BLOCK_BYTES];   /**< the name or text target        */
    uint8_t  info[2u * LINK_ED_BLOCK_BYTES]; /**< `info`'s revision and values */
    char     music[4u * LINK_ED_BLOCK_BYTES]; /**< `music`, ends in 0         */
} esc_link_image_t;

/** @brief What ENTER stages. */
typedef struct {
    uint8_t  power;   /**< a link_esc_power_t                                 */
    uint16_t mv;      /**< the supply's voltage, mV                           */
    uint16_t ma;      /**< the supply's limit, mA                             */
    uint32_t hold_ms; /**< the hold after ON, ms                              */
    uint16_t off_ms;  /**< the time off before ON, ms                         */
} esc_link_power_t;

/** @brief The state of the module. */
typedef struct {
    page_req_t req;         /**< the request, a STOP or ABORT, the link and the
                                 read copy on its way                         */
    esc_link_image_t image; /**< the read copy                                */
} esc_link_t;

/**
 * @brief Sets up the module at a panel's start: no IOmcu, and a CLOSE owed for a
 *        pin the first read finds held.
 * @param l The module.
 */
void esc_link_init(esc_link_t *l);

/**
 * @brief The link went: a request on its way ends as PAGE_REQ_OUT_NO_ANSWER, and
 *        nothing is read or written until it comes up again.
 * @param l The module.
 */
void esc_link_lost(esc_link_t *l);

/**
 * @brief An IOmcu answered with protocol minor @p minor.
 * @param l     The module.
 * @param minor The IOmcu's protocol minor.
 */
void esc_link_came_up(esc_link_t *l, uint16_t minor);

/**
 * @brief OPEN @p target: the outcome comes when the page has left STOPPING.
 * @param l      The module.
 * @param target LINK_EW_W_TARGET's value.
 * @param id     The caller's number of the request.
 * @return PAGE_REQ_START_OK when it is on its way, else why not; nothing is sent
 *         then.
 */
page_req_start_t esc_link_open(esc_link_t *l, uint16_t target, uint32_t id);

/**
 * @brief ENTER: the outcome comes at READY, at HAND_WAIT or at its end.
 * @param l  The module.
 * @param p  What it stages; the values are the page's to judge.
 * @param id The caller's number of the request.
 * @return As esc_link_open().
 */
page_req_start_t esc_link_enter(esc_link_t *l, const esc_link_power_t *p,
                                uint32_t id);

/**
 * @brief WRITE a draft made from the read copy READS and READ_CRC name.
 * @param l        The module.
 * @param draft    The draft.
 * @param len      Its bytes, LINK_EW_LEN's, 1 to ESC_LINK_PAGE_MAX.
 * @param reads    LINK_EW_READS it was made from.
 * @param read_crc LINK_EW_READ_CRC it was made from.
 * @param id       The caller's number of the request.
 * @return As esc_link_open().
 */
page_req_start_t esc_link_write(esc_link_t *l, const uint8_t *draft,
                                uint16_t len, uint16_t reads,
                                uint16_t read_crc, uint32_t id);

/**
 * @brief RESTORE a backup onto erased settings.
 * @param l        The module.
 * @param draft    The backup.
 * @param len      Its bytes, 1 to ESC_LINK_PAGE_MAX.
 * @param identity Block LINK_ED_BACKUP, LINK_ED_BLOCK_BYTES bytes.
 * @param reads    LINK_EW_READS as it stands.
 * @param read_crc LINK_EW_READ_CRC as it stands.
 * @param id       The caller's number of the request.
 * @return As esc_link_open().
 */
page_req_start_t esc_link_restore(esc_link_t *l, const uint8_t *draft,
                                  uint16_t len, const uint8_t *identity,
                                  uint16_t reads, uint16_t read_crc,
                                  uint32_t id);

/**
 * @brief How the exchange page_req_next() gave went.
 * @param l      The module.
 * @param result PAGE_REQ_ACK, a NACK's reason or PAGE_REQ_NO_ANSWER.
 * @param regs   A read's registers, x.n of them; NULL for a write.
 */
void esc_link_done(esc_link_t *l, int result, const uint16_t *regs);

/**
 * @brief Up to PAGE_REQ_PASS_MAX exchanges through @p xchg: one pass.  Stops after
 *        an exchange without an answer.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param xchg   The caller's exchange.
 * @param ctx    Its context.
 * @return The exchanges made.
 */
unsigned esc_link_service(esc_link_t *l, uint32_t now_ms, page_req_xchg_fn xchg,
                          void *ctx);

/**
 * @brief The caller's copy of the page.
 * @param l The module.
 * @param r Receives it.
 */
void esc_link_readout(const esc_link_t *l, esc_link_readout_t *r);

/**
 * @brief The read copy.
 * @param l The module.
 * @return It; gen 0 for none yet, NULL for a NULL module.
 */
const esc_link_image_t *esc_link_image(const esc_link_t *l);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_ESC_LINK_H */
