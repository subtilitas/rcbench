/**
 * @file
 * @brief One request at a time on an ESC session's link page: what the
 *        panel's halves of ESC_WIRE (esc_link.h) and YGE_PROG (yge_link.h)
 *        have in common.
 *
 * Both pages take a command as one frame of 4 registers with a SEQ (sequence
 * number), say what became of it in the same first 8 registers, and show the
 * ESC's settings in blocks of 32 registers on a data page.  page_req_kind_t
 * holds what the two differ in.
 *
 * A request goes out in this order:
 *
 *   1. the blocks page_req_block() took, each its choice and 8 frames;
 *   2. the staged registers of an operation that has some;
 *   3. the command with SEQ one above the page's, sent again as it was up to
 *      PAGE_REQ_RETRIES times without an answer: the page takes it once.  The
 *      key goes with the operations of page_req_kind_t.keyed only;
 *   4. the page's registers every PAGE_REQ_POLL_MS until the page has left a
 *      state that runs.
 *
 * page_req_stop() and page_req_abort() go ahead of everything: a request whose
 * command has not gone is dropped, and the operation goes as soon as the page
 * is known and holds a pin.  A BAD_VALUE, a SEQ another writer moved, is
 * followed by a read and the operation again, PAGE_REQ_URGENT_TRIES times at
 * most.  It is dropped on a free page only after a read answered since the
 * ask.  It stays over a lost link.
 *
 * PAGE_REQ_STATUS_FAILS failed reads of the page in a row end a request.  With
 * a hold in the last read that is an error, and the STOP goes.
 *
 * **After a panel restart** the page may hold a pin nobody here knows of: the
 * first read that shows one is followed by CLOSE, again every
 * PAGE_REQ_CLOSE_RETRY_MS while the page answers WRITING or NOT_BACK.  No
 * request is taken until it is free.  A NOT_BACK after any CLOSE retries the
 * same way.  A link that came back without a restart closes nothing.
 *
 * **Errors.** page_req_faults() counts each rising FAULT flag, each arrival at
 * NOT_BACK and each request given up over a hold.  A FAULT that stands on the
 * first read after the link came up is not counted: the IOmcu has switched
 * everything off, and no error happens now.
 *
 * **The read copy.** Between requests the page is read every PAGE_REQ_HELD_MS
 * while it holds a pin and every PAGE_REQ_IDLE_MS while it holds none.  A read
 * copy that changed is fetched by itself.  This module asks for its blocks,
 * tells one copy from another by READS, CRC and amount, and gives a copy with
 * another CRC up after PAGE_REQ_FETCH_TRIES fetches until the page names
 * another; the kind's module holds the bytes and checks their CRC.
 *
 * Pure C, no link of its own: the caller makes each exchange and reports how
 * it went.  One caller only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PAGE_REQ_H
#define RCBENCH_PAGE_REQ_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The page is due this long after the last read while a request runs:
 *         one 5ms pass of the panel's control task. */
#define PAGE_REQ_POLL_MS 5u
/** @brief And this long after it while the page holds a pin. */
#define PAGE_REQ_HELD_MS 100u
/** @brief And this long after it while the page holds none. */
#define PAGE_REQ_IDLE_MS 500u
/** @brief Exchanges without an answer, in a row, after which a request is
 *         given up. */
#define PAGE_REQ_RETRIES 3u
/** @brief Exchanges a kind's service call makes at most. */
#define PAGE_REQ_PASS_MAX 4u
/** @brief A STOP or ABORT is sent again this many times after a BAD_VALUE. */
#define PAGE_REQ_URGENT_TRIES 6u
/** @brief The CLOSE after a panel restart goes again this long after the page
 *         did not free its pin, ms. */
#define PAGE_REQ_CLOSE_RETRY_MS 1000u
/** @brief Failed reads of the page in a row after which a request is given up:
 *         50ms at PAGE_REQ_POLL_MS. */
#define PAGE_REQ_STATUS_FAILS 10u
/** @brief Fetches of a read copy, the first included, before one with the
 *         wrong CRC is given up. */
#define PAGE_REQ_FETCH_TRIES 3u
/** @brief Registers of a block of the data page. */
#define PAGE_REQ_BLOCK_REGS 32u
/** @brief Blocks a request sends at most: a backup's identity and 4 of a
 *         draft. */
#define PAGE_REQ_OUT_MAX 5u
/** @brief Registers of a page at most. */
#define PAGE_REQ_STATUS_MAX 23u
/** @brief Staged registers at most. */
#define PAGE_REQ_STAGED_MAX 10u

/** @brief An exchange without an answer. */
#define PAGE_REQ_NO_ANSWER (-1)
/** @brief An exchange answered with ACK or DATA; a NACK's reason is above 0. */
#define PAGE_REQ_ACK 0

/** @brief The registers both pages start with; the kinds' modules hold their
 *         page's numbers to them. */
enum {
    PAGE_REQ_R_STATE = 0, /**< the state                                      */
    PAGE_REQ_R_SEQ,       /**< the last SEQ taken                             */
    PAGE_REQ_R_OP,        /**< the last operation                             */
    PAGE_REQ_R_RESULT,    /**< low byte its result, high byte the last
                               command's refusal                              */
    PAGE_REQ_R_FLAGS,     /**< the flags                                      */
    PAGE_REQ_R_LINE,      /**< the line and its GPIO                          */
    PAGE_REQ_R_PLACE,     /**< the target or port held                        */
    PAGE_REQ_R_SES,       /**< low byte the session's last result, high byte
                               the guard's last refusal                       */
};

/** @brief The operations with one number on both pages. */
enum {
    PAGE_REQ_OP_OPEN = 1,  /**< take the pin                                  */
    PAGE_REQ_OP_CLOSE = 2, /**< give it back                                  */
    PAGE_REQ_OP_ABORT = 3, /**< cut at once                                   */
    PAGE_REQ_OP_STOP = 4,  /**< a stop of the panel's                         */
    PAGE_REQ_OP_CLEAR = 5, /**< clear a stop or a fault                       */
    PAGE_REQ_OP_ENTER = 6, /**< the power, then the ESC                       */
    PAGE_REQ_OP_HAND = 7,  /**< BY HAND: the ESC has its power                */
    PAGE_REQ_OP_READ = 8,  /**< read the settings                             */
    PAGE_REQ_OP_WRITE = 9, /**< write the draft                               */
};

/** @brief The states with one number on both pages. */
enum {
    PAGE_REQ_ST_FREE = 0,      /**< no pin held                               */
    PAGE_REQ_ST_OPEN = 2,      /**< the pin held, no ESC                      */
    PAGE_REQ_ST_HAND_WAIT = 5, /**< waits for the operator's battery          */
    PAGE_REQ_ST_RUN = 6,       /**< an operation runs                         */
    PAGE_REQ_ST_READY = 7,     /**< the ESC answered; nothing runs            */
};

/** @brief The flags with one bit on both pages. */
enum {
    PAGE_REQ_F_STOPPED = 1u << 0, /**< a stop stands                          */
    PAGE_REQ_F_FAULT = 1u << 1,   /**< an error switched line and supply off  */
};

/** @brief What the two pages differ in. */
typedef struct {
    uint8_t  page;       /**< the page                                        */
    uint8_t  data_page;  /**< its data page                                   */
    uint8_t  regs;       /**< the page's registers                            */
    uint8_t  staged;     /**< its staged registers, from the command's on;
                              the choice of the block follows them            */
    uint8_t  r_reads;    /**< the register of READS                           */
    uint8_t  r_crc;      /**< of the read copy's CRC                          */
    uint8_t  r_amount;   /**< of its amount: bytes, or entries                */
    uint8_t  st_not_back; /**< the state NOT_BACK                             */
    uint16_t f_have_read; /**< the flag of a whole read                       */
    uint32_t st_runs;    /**< bit n: state n moves by itself                  */
    uint32_t op_staged;  /**< bit n: operation n has staged registers         */
    uint32_t op_keyed;   /**< bit n: operation n carries the key              */
    uint16_t key;        /**< the key                                         */
    uint16_t minor;      /**< the protocol minor whose IOmcu has the page     */
    uint32_t run_max_ms; /**< a request running this long is cut with ABORT   */
    uint16_t amount_min; /**< a copy of less is none                          */
    uint16_t amount_max; /**< a copy of more is none                          */
    uint8_t  per_block;  /**< the amount a block holds                        */
    uint8_t  blocks_max; /**< blocks of the copy at most, from block 0 on     */
    uint8_t  more_first; /**< the first block a fetch reads after them        */
    uint8_t  more;       /**< and how many of those                           */
} page_req_kind_t;

/** @brief Where the module is. */
typedef enum {
    PAGE_REQ_DOWN = 0,   /**< no IOmcu answers                                */
    PAGE_REQ_NO_PAGE,    /**< the IOmcu does not have the page                */
    PAGE_REQ_SYNC,       /**< the page has not been read yet, or the CLOSE
                              after a panel restart is under way              */
    PAGE_REQ_READY,      /**< a request is taken                              */
    PAGE_REQ_SENDING,    /**< the draft, the staged registers and the command
                              go out                                          */
    PAGE_REQ_RUNNING,    /**< the page runs the request                       */
    PAGE_REQ_FETCHING,   /**< the read copy comes                             */
} page_req_phase_t;

/** @brief What a request answers. */
typedef enum {
    PAGE_REQ_START_OK = 0,
    PAGE_REQ_START_DOWN,    /**< no IOmcu answers                             */
    PAGE_REQ_START_NO_PAGE, /**< the IOmcu does not have the page             */
    PAGE_REQ_START_BUSY,    /**< the phase is not PAGE_REQ_READY, or an
                                 exchange is still out                        */
    PAGE_REQ_START_ARG,     /**< a NULL, or a draft of no length that fits    */
    PAGE_REQ_START_ERROR,   /**< an error since the hold that asked it: nothing
                                 starts                                       */
    PAGE_REQ_START_MOVED,   /**< the port the session was asked for is not the
                                 one picked any more: nothing starts          */
} page_req_start_t;

/** @brief How a request went. */
typedef enum {
    PAGE_REQ_OUT_NONE = 0,  /**< no outcome yet */
    PAGE_REQ_OUT_DONE,      /**< it ran; result says how it ended             */
    PAGE_REQ_OUT_REFUSED,   /**< the page took the command and started
                                 nothing; refusal says why                    */
    PAGE_REQ_OUT_NACK,      /**< the page refused a frame; nack says why      */
    PAGE_REQ_OUT_NO_ANSWER, /**< PAGE_REQ_RETRIES exchanges unanswered, or the
                                 link went                                    */
    PAGE_REQ_OUT_RESTARTED, /**< the page's SEQ is not the panel's: the IOmcu
                                 started again, or another writer sent a
                                 command                                      */
    PAGE_REQ_OUT_DROPPED,   /**< a stop or abort before the page took the
                                 command; nothing of it ran                   */
} page_req_out_t;

/** @brief The outcome of a request that ended.  Its codes are the page's own:
 *         a link_esc_... or a link_yge_... of the same name. */
typedef struct {
    page_req_out_t kind; /**< how it went                                     */
    uint8_t  op;      /**< the operation                                      */
    uint32_t id;      /**< the caller's number of the request                 */
    uint8_t  result;  /**< PAGE_REQ_OUT_DONE: its result                      */
    uint8_t  refusal; /**< PAGE_REQ_OUT_REFUSED: why                          */
    uint8_t  nack;    /**< PAGE_REQ_OUT_NACK: a link_nack_t                   */
    uint8_t  state;   /**< the page's state at the end                        */
    uint8_t  ses;     /**< the session's last result                          */
    uint8_t  guard;   /**< the guard's last refusal                           */
    bool     taken;   /**< the page took the command: it may have run         */
    bool     error;   /**< PAGE_REQ_OUT_DROPPED: by page_req_error()          */
} page_req_outcome_t;

/** @brief One exchange for the caller to make. */
typedef struct {
    bool     write;   /**< a write of regs; otherwise a read                  */
    uint8_t  page;    /**< the page, or its data page                         */
    uint8_t  off;     /**< first register of the page                         */
    uint8_t  n;       /**< registers, 1 to 32; a write 1 to 4                 */
    uint16_t regs[4]; /**< a write's registers                                */
} page_req_xfer_t;

/**
 * @brief The caller's exchange: makes @p x and fills @p regs with the x->n
 *        registers of a read that was answered with DATA.
 *
 * @param ctx  The caller's context.
 * @param x    The exchange to make.
 * @param regs Receives a read's registers, 32 at most; NULL for a write.
 * @return PAGE_REQ_ACK, a NACK's reason, or PAGE_REQ_NO_ANSWER.
 */
typedef int (*page_req_xchg_fn)(void *ctx, const page_req_xfer_t *x,
                                uint16_t *regs);

/** @brief A read copy as the page names it. */
typedef struct {
    uint16_t reads;  /**< its READS                                           */
    uint16_t crc;    /**< its CRC                                             */
    uint16_t amount; /**< its bytes or entries                                */
} page_req_mark_t;

/** @brief The state of the module. */
typedef struct {
    const page_req_kind_t *kind; /**< the page                                */
    uint8_t  up;         /**< an IOmcu answers                                */
    uint8_t  has_page;   /**< it has the page                                 */
    uint16_t minor;      /**< its protocol minor                              */
    uint8_t  known;      /**< status was read since the link came up          */
    uint8_t  polled;     /**< status_ms is meaningful                         */
    uint8_t  poll_now;   /**< a status read is owed at once                   */
    uint8_t  pending;    /**< the exchange in flight                          */
    uint8_t  tries;      /**< exchanges unanswered in a row                   */
    uint8_t  status_fails; /**< reads of the page failed in a row             */
    uint32_t status_ms;  /**< when status was last asked                      */
    uint32_t now_ms;     /**< the time page_req_next() last had               */
    uint16_t status[PAGE_REQ_STATUS_MAX]; /**< the page as last read          */
    uint8_t  ours;       /**< this module opened the pin held                 */
    uint32_t faults;     /**< errors counted, modulo 2^32                     */
    uint8_t  not_back;   /**< a NOT_BACK not handed out                       */
    uint16_t not_back_place; /**< its PAGE_REQ_R_PLACE                        */

    /* The CLOSE after a restart. */
    uint8_t  close_owed; /**< the first read is to free what it finds         */
    uint8_t  close_timed; /**< close_at is meaningful                         */
    uint32_t close_at;   /**< when it goes again                              */
    uint8_t  internal;   /**< the request is that CLOSE: no outcome           */

    /* The request. */
    uint8_t  active;     /**< a request is on its way                         */
    bool     errored;    /**< page_req_error() took it back                   */
    uint8_t  op;         /**< its operation                                   */
    uint32_t id;         /**< the caller's number of it                       */
    uint16_t send_at;    /**< frames of it gone                               */
    uint16_t staged[PAGE_REQ_STAGED_MAX]; /**< its staged registers           */
    uint8_t  out_n;      /**< the blocks it sends                             */
    uint8_t  out_no[PAGE_REQ_OUT_MAX]; /**< their numbers                     */
    uint16_t out[PAGE_REQ_OUT_MAX][PAGE_REQ_BLOCK_REGS]; /**< and registers   */
    uint8_t  cmd_gone;   /**< the command went, answered or not               */
    uint8_t  verdict;    /**< acknowledged; the status that says what became
                              of it is owed                                   */
    uint8_t  doubt;      /**< no answer PAGE_REQ_RETRIES times: a read says
                              whether the page took it                        */
    uint8_t  taken;      /**< the page took it                                */
    uint32_t taken_ms;   /**< when                                            */
    uint8_t  limit_cut;  /**< the kind's run_max_ms asked an ABORT            */

    /* STOP or ABORT. */
    uint8_t  urgent;     /**< the op owed, 0 for none                         */
    uint8_t  urgent_tries; /**< tries of it                                   */
    uint8_t  urgent_read; /**< a read of the page was answered since the ask */
    uint32_t stops_seen; /**< the stop count page_req_stop_follow() served    */
    uint16_t last_seq;   /**< the SEQ of the last command sent                */

    /* The read copy. */
    uint32_t copy_gen;   /**< counts the copies; 0 while none is held         */
    page_req_mark_t copy; /**< the one held                                   */
    uint8_t  fetching;   /**< another comes                                   */
    page_req_mark_t fetch; /**< which                                         */
    uint8_t  fetch_at;   /**< blocks of it done                               */
    uint8_t  fetch_tries; /**< fetches of it that ended with the wrong CRC    */
    uint8_t  fetch_given_up; /**< it is given up                              */
    uint8_t  block_set;  /**< the data page shows fetch_at's block            */

    uint8_t  outcome_new; /**< outcome is not handed out yet                  */
    page_req_outcome_t outcome; /**< how the last request went                */
} page_req_t;

/* ---------------------------------------------- for the kinds' modules only */

/**
 * @brief Sets up the module at a panel's start: no IOmcu, and a CLOSE owed for
 *        a pin the first read finds held.
 * @param r    The module.
 * @param kind The page.
 */
void page_req_init(page_req_t *r, const page_req_kind_t *kind);

/**
 * @brief The link went: a request on its way ends as PAGE_REQ_OUT_NO_ANSWER,
 *        no copy is held, and nothing is read or written until it comes up
 *        again.
 * @param r The module.
 */
void page_req_lost(page_req_t *r);

/**
 * @brief A request taken: what goes ahead of its command is set up by the
 *        kind's module afterwards, in @c staged and by page_req_block().
 * @param r  The module.
 * @param op The operation, by its number on the page.
 * @param id The caller's number of the request.
 * @return PAGE_REQ_START_OK, else why not; nothing is sent then.
 */
page_req_start_t page_req_begin(page_req_t *r, uint8_t op, uint32_t id);

/**
 * @brief The registers of the next block the request just taken sends, to
 *        fill: 0 each, PAGE_REQ_BLOCK_REGS of them.
 * @param r     The module.
 * @param block Its number on the data page.
 * @return The registers; the last ones again past PAGE_REQ_OUT_MAX.
 */
uint16_t *page_req_block(page_req_t *r, uint8_t block);

/**
 * @brief The next exchange owed at @p now_ms, into @p x; false for none.
 * @param r      The module.
 * @param now_ms The time, ms.
 * @param x      Receives the exchange.
 * @return true when one is owed.
 */
bool page_req_next(page_req_t *r, uint32_t now_ms, page_req_xfer_t *x);

/**
 * @brief How the exchange page_req_next() gave went.
 * @param r      The module.
 * @param result PAGE_REQ_ACK, a NACK's reason or PAGE_REQ_NO_ANSWER.
 * @param regs   A read's registers, x.n of them; NULL for a write.
 * @return true when @p regs is a block of the read copy: the caller keeps it,
 *         by page_req_fetch_block(), and says so with page_req_fetch_took().
 */
bool page_req_done(page_req_t *r, int result, const uint16_t *regs);

/**
 * @brief The block of the data page the fetch is at.
 * @param r The module.
 * @return Its number.
 */
uint8_t page_req_fetch_block(const page_req_t *r);

/**
 * @brief The block is kept.
 * @param r The module.
 * @return true when it was the last: the caller checks the copy's CRC against
 *         @c fetch.crc and says so with page_req_fetch_end().
 */
bool page_req_fetch_took(page_req_t *r);

/**
 * @brief The last block is in and the CRC checked.
 * @param r  The module.
 * @param ok The copy has the CRC the page named: it is the one held now, under
 *           the next @c copy_gen.
 */
void page_req_fetch_end(page_req_t *r, bool ok);

/* ------------------------------------------------------ for every caller */

/**
 * @brief An IOmcu answered with protocol minor @p minor.
 * @param r     The module.
 * @param minor The IOmcu's protocol minor.
 */
void page_req_came_up(page_req_t *r, uint16_t minor);

/**
 * @brief Whether the IOmcu has the page.
 * @param r The module.
 * @return true while an IOmcu answers and has it.
 */
bool page_req_has_page(const page_req_t *r);

/**
 * @brief A request with nothing but its command: BY HAND's word, READ, LEAVE,
 *        CLEAR or CLOSE.
 * @param r  The module.
 * @param op The operation, by its number on the page.  One with staged
 *           registers is refused with PAGE_REQ_START_ARG: ENTER and a write go
 *           by the kind's own call only.
 * @param id The caller's number of the request.
 * @return PAGE_REQ_START_OK when it is on its way, else why not; nothing is
 *         sent then.
 */
page_req_start_t page_req_plain(page_req_t *r, uint8_t op, uint32_t id);

/**
 * @brief The STOP key, or any stop of the panel's: the STOP operation.
 * @param r The module.
 */
void page_req_stop(page_req_t *r);

/**
 * @brief The panel's stop count: a new one is page_req_stop().  Taken only
 *        while the IOmcu has the page, so a stop in a gap of the link reaches
 *        it after.
 * @param r     The module.
 * @param stops The stops counted so far.
 */
void page_req_stop_follow(page_req_t *r, uint32_t stops);

/**
 * @brief The ABORT operation: cut at once, also in a write.
 * @param r The module.
 */
void page_req_abort(page_req_t *r);

/**
 * @brief An error of the panel: a session's start the page has not taken is
 *        dropped as by page_req_abort(), so it switches no supply on after
 *        the error's OFF.  One the page took holds the supply there, and the
 *        IOmcu refuses its ON after that OFF; every other request goes on.
 * @param r The module; NULL does nothing.
 */
void page_req_error(page_req_t *r);

/**
 * @brief Where the module is.
 * @param r The module.
 * @return The phase; PAGE_REQ_DOWN for NULL.
 */
page_req_phase_t page_req_phase(const page_req_t *r);

/**
 * @brief Whether the page as last read holds a pin, or takes one.
 * @param r The module.
 * @return true then; false before the first read since the link came up.
 */
bool page_req_holds(const page_req_t *r);

/**
 * @brief How the last request went, once.
 * @param r   The module.
 * @param out Receives it.
 * @return true when a new outcome was written.
 */
bool page_req_outcome(page_req_t *r, page_req_outcome_t *out);

/**
 * @brief The errors the page reported: each counts as an error of the bench.
 * @param r The module.
 * @return The count, modulo 2^32.
 */
uint32_t page_req_faults(const page_req_t *r);

/**
 * @brief That a pin did not come back, once.
 * @param r     The module.
 * @param place Receives its PAGE_REQ_R_PLACE: the target or the port.
 * @return true when one is new.
 */
bool page_req_not_back(page_req_t *r, uint16_t *place);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PAGE_REQ_H */
