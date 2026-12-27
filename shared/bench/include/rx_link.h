/**
 * @file
 * @brief The panel's end of RX_CTL and RX_DATA (docs/LinkRx.md): the page
 *        opened on a programming port, the receiver's bytes read in blocks,
 *        and the frames decoded from them.
 *
 * rx_link_want() says what the screen asks: the line open on a port with a
 * bus, or closed.  rx_link_service() runs every pass of the control task
 * and, in at most RX_LINK_PASS_MAX exchanges, reads the page's status,
 * sends the CLOSE that gives the line back, the OPEN or REFORMAT that an ask
 * of the user owes, reads RX_DATA while the page holds the line, and
 * acknowledges each block it took.  One call reads the blocks that wait,
 * up to RX_LINK_DRAIN_MAX: it reads again after each block it took and
 * acknowledged, and stops at a read that finds no new block, at an
 * exchange without an ACK, and when the halt hook (rx_link_set_halt())
 * reports a stop.
 *
 * An OPEN or REFORMAT goes only to serve a token.  A token is given by an
 * ask of the user (a screen ask that changes, a pick, a tap) and by a step of
 * the bus search on a line that runs and is not parked; it is spent when the
 * command is answered, and a stop, from this end or the page's own, cancels
 * it.  A page that reads STOPPED and has no token stays STOPPED, whatever
 * stopped it.
 *
 * Each record of a block is fed to the bus's decoder byte by byte, byte i
 * stamped with the record's stamp plus i character times.  A record that
 * continues a burst (RX_LINK_F_CONT) takes its first stamp from the byte
 * before it plus one character time, not from its own arrival: the bytes of
 * a burst are less than 4 character times apart, the record before it was
 * stamped at exactly one character time a byte, and the real idle between
 * the bytes would otherwise show as a gap at the record boundary.  A gap of
 * 4 character times or more always starts a burst, so a decoder's frame gap
 * still sees every real gap between bursts.  A record with a
 * parity or framing error drops its whole burst and the decoder starts the
 * next frame afresh; so does a record that follows lost bytes or dropped
 * records.  None of these switches an output off: they are counted.
 *
 * SUMD and CRSF are decoded on the IOmcu where it can (link 4.59 and
 * LINK_CAP_RX_FRAMES): OPEN and REFORMAT carry LINK_RX_BUS_FRAMES, RX_DATA is
 * not read, and rx_frame_link.h reads the newest frame and the counters from
 * RX_FRAME and RX_FRAW.  The halt hook is asked between the two.  With an
 * older IOmcu the bytes come through RX_DATA as on any bus.
 *
 * Exchanges that go unanswered RX_LINK_RETRIES times in a row take the link
 * as down.  The page parks the line by itself on a stop, an abort, a stop
 * edge and a silent link; rx_link_stop() carries the panel's own stop to it
 * as a STOP operation.
 *
 * Frame time is judged from the bytes: while the line is open, no frame for
 * the bus's silence timeout (rxbus_silent_ms()) is silence.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_LINK_H
#define RCBENCH_RX_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_rx.h"
#include "rx_frame_link.h"
#include "rxbus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The protocol minor whose IOmcu serves the receiver pages the
 *         panel uses: the one with REFORMAT.  An older IOmcu is taken for one
 *         without the pages. */
#define RX_LINK_MINOR LINK_MINOR_RX_REFORMAT
/** @brief RX_DATA is read this often while the page holds the line, ms. */
#define RX_LINK_POLL_MS 5u
/** @brief RX_CTL is read this often while the page holds the line, ms. */
#define RX_LINK_STATUS_MS 100u
/** @brief RX_CTL is read this often while the page is free, ms. */
#define RX_LINK_IDLE_MS 500u
/** @brief Exchanges without an answer, in a row, that take the link down. */
#define RX_LINK_RETRIES 3u
/** @brief Blocks one rx_link_service() call reads at most.  A block is a
 *         read of 32 registers (2 exchanges, 10 CAN frames) and its
 *         acknowledgement (2 frames): 12 frames, 1.86ms of bus time at
 *         0.155ms a frame, so 4 blocks are 7.4ms. */
#define RX_LINK_DRAIN_MAX 4u
/** @brief Status reads and commands one rx_link_service() call makes at
 *         most. */
#define RX_LINK_CTL_MAX 4u
/** @brief Exchanges one rx_link_service() call makes at most: a status
 *         read, a command, and RX_LINK_DRAIN_MAX reads with their
 *         acknowledgements.  With RX_LINK_CTL_MAX status reads and commands
 *         made, 3 blocks are left room. */
#define RX_LINK_PASS_MAX (2u + 2u * RX_LINK_DRAIN_MAX)
/** @brief A bus's link report (RSSI, link quality) is shown this long after
 *         it arrived, ms; the age is counted on the panel's clock. */
#define RX_LINK_REPORT_FRESH_MS 3000u
/** @brief The feed's @c behind holds this long after the last record the
 *         IOmcu's queue dropped, ms. */
#define RX_LINK_BEHIND_MS 3000u
/** @brief A refused OPEN is tried again after this long, ms. */
#define RX_LINK_REFUSED_MS 1000u
/** @brief An OPEN or REFORMAT that gets no usable answer is sent again, this
 *         many sends in all. */
#define RX_LINK_CMD_TRIES 4u
/** @brief A STOP is sent again this many times after a BAD_VALUE. */
#define RX_LINK_URGENT_TRIES 6u
/** @brief The feed's @c refusal when the IOmcu did not answer an OPEN or
 *         REFORMAT in RX_LINK_CMD_TRIES sends; not a link_rx_ref_t. */
#define RX_LINK_REF_NO_REPLY 0xFFu
/** @brief An exchange without an answer. */
#define RX_LINK_NO_ANSWER (-1)
/** @brief An exchange answered with ACK or DATA; a NACK's reason is above 0. */
#define RX_LINK_ACK 0

/** @brief The record flags of RX_DATA, as protocols/rxuart's RXU_F_*. */
#define RX_LINK_F_PARITY  0x01u
#define RX_LINK_F_FRAMING 0x02u  /**< a low stop bit                         */
#define RX_LINK_F_LOST    0x04u  /**< bytes before the record were lost      */
#define RX_LINK_F_CONT    0x08u  /**< the burst of the record before goes on */
#define RX_LINK_F_DROP    0x10u  /**< records before it were dropped         */

/** @brief One exchange, as the control task's link carries it. */
typedef struct {
    bool     write;   /**< a write of regs; otherwise a read              */
    uint8_t  page;    /**< a LINK_PAGE_* the module that asks names       */
    uint8_t  off;     /**< first register of the page                     */
    uint8_t  n;       /**< registers, 1 to 32 and off + n at most 32: a
                           wider window is never sent (link_host.c); a
                           write 1 to 4                                   */
    uint16_t regs[4]; /**< a write's registers                            */
} rx_link_xfer_t;

/**
 * @brief Carries out one exchange.
 * @param ctx  The caller's.
 * @param x    The exchange.
 * @param regs Receives a read's registers.
 * @return RX_LINK_ACK, a NACK's reason, or RX_LINK_NO_ANSWER.
 */
typedef int (*rx_link_xchg_fn)(void *ctx, const rx_link_xfer_t *x,
                               uint16_t *regs);

/** @brief Where the page and the link stand, as the screen tells them. */
typedef enum {
    RX_LINK_S_DOWN = 0, /**< no IOmcu answers                              */
    RX_LINK_S_NO_PAGE,  /**< the IOmcu has no receiver pages               */
    RX_LINK_S_IDLE,     /**< the line is not asked for and the page is free */
    RX_LINK_S_OPENING,  /**< the line is asked for; the page is not open   */
    RX_LINK_S_REFUSED,  /**< the last OPEN was refused; refusal says why   */
    RX_LINK_S_RUN,      /**< the page holds the line and it listens        */
    RX_LINK_S_STOPPED,  /**< the page holds the line, parked               */
    RX_LINK_S_NOT_BACK, /**< a CLOSE left the pin with the page            */
} rx_link_status_t;

/** @brief What the screen draws. */
typedef struct {
    uint8_t       status;   /**< a rx_link_status_t                          */
    uint8_t       refusal;  /**< the last command's link_rx_ref_t            */
    uint8_t       result;   /**< the last operation's link_rx_result_t       */
    uint8_t       port;     /**< the programming port asked for, 0 to 3      */
    uint8_t       bus;      /**< the bus asked for, an rxbus_id_t            */
    uint8_t       open_bus; /**< the bus the page reports open, 0xFF while it
                                 holds no line                              */
    uint8_t       auto_state; /**< the bus search, an rxbus_auto_state_t;
                                 filled by the control task's pass          */
    bool          silent;   /**< RUN and no frame within the bus's timeout   */
    bool          ppm;      /**< the IOmcu takes PPM (rx_link_has_ppm())     */
    bool          have;     /**< a frame was decoded since the OPEN          */
    uint32_t      gen;      /**< frames decoded since the module started; it
                                 never goes back, so a new session's first
                                 frame is a new generation to the screen    */
    uint32_t      read_ms;  /**< when gen was last read from the IOmcu        */
    bool          behind;   /**< SUMD or CRSF, an IOmcu that does not decode
                                 them, and its queue dropped a record in the
                                 last RX_LINK_BEHIND_MS                      */
    rxbus_frame_t frame;    /**< the newest frame                            */
    rxbus_stats_t stats;    /**< the decoder's counters                      */
    bool          link_have; /**< the bus's own link report is fresh        */
    rxbus_link_t  link;     /**< that report: RSSI, link quality, SNR        */
    uint8_t       raw[RXBUS_RAW_MAX]; /**< the newest frame's bytes          */
    uint8_t       raw_len;  /**< bytes of raw held                           */
    uint32_t      bytes;    /**< bytes the page received since the OPEN      */
    uint32_t      parity;   /**< bytes with a parity error                   */
    uint32_t      framing;  /**< bytes with a low stop bit                   */
    uint32_t      lost;     /**< losses on the line                          */
    uint32_t      dropped;  /**< records the page's queue did not hold       */
    uint32_t      bursts;   /**< bursts started since the OPEN, to 65535     */
    uint32_t      bursts_cut; /**< bursts this end dropped for an error      */
    uint32_t      now_ms;   /**< the time of this reading                    */
} rx_link_feed_t;

/** @brief The module's state.  Control task only. */
typedef struct {
    rxbus_t *bus;          /**< the decoder of the bus asked for            */
    bool     up;           /**< an IOmcu answers                            */
    bool     has_page;     /**< it has the pages                            */
    bool     has_ppm;      /**< and takes RX_CTL's bus 7, the PPM sum signal
                                (4.57)                                      */
    bool     has_frames;   /**< and decodes SUMD and CRSF itself (4.59,
                                LINK_CAP_RX_FRAMES)                         */
    bool     known;        /**< RX_CTL was read and no exchange has failed
                                since                                       */
    bool     seen;         /**< RX_CTL was read since the link came up: regs
                                hold a page's state, however many exchanges
                                have failed since                           */
    bool     want_open;    /**< the screen asks for the line                */
    uint8_t  want_port;    /**< its port                                    */
    uint8_t  want_bus;     /**< its bus                                     */
    bool     refused;      /**< the last OPEN was refused                   */
    bool     open_sent;    /**< an OPEN or REFORMAT went and its answer is
                                not read                                    */
    bool     sent_reformat; /**< it was a REFORMAT                           */
    uint32_t refused_ms;   /**< when the refusal was read                   */
    bool     stop_owed;    /**< a STOP is to be sent                        */
    bool     tok;          /**< a token: an ask of the user is owed one OPEN
                                or REFORMAT; spent when the command is
                                answered, cancelled by a stop               */
    bool     tok_force;    /**< the REFORMAT goes although the page runs the
                                bus asked                                   */
    uint8_t  tok_tries;    /**< sends of the command without a usable answer */
    bool     gave_up;      /**< the last token ran out of sends unanswered; the
                                line is parked until the user asks          */
    bool     parked;       /**< a stop, from this end or the page's, and no
                                ask of the user since                       */
    uint8_t  stop_tries;   /**< BAD_VALUE answers to it so far              */
    bool     poll_now;     /**< a status read is owed at once               */
    uint8_t  tries;        /**< exchanges unanswered in a row               */
    bool     polled;       /**< status_ms and data_ms mean something        */
    uint32_t status_ms;    /**< when RX_CTL was last read                   */
    uint32_t data_ms;      /**< when RX_DATA was last read                  */
    uint16_t regs[LINK_RC_COUNT]; /**< RX_CTL as last read                  */
    uint16_t last_seq;     /**< the sequence of the block last taken        */
    bool     ack_owed;     /**< that block's acknowledgement did not go     */
    bool     skip;         /**< the rest of a burst with an error           */
    bool     cont_ok;      /**< next_us says where the burst goes on        */
    uint32_t link_seq;     /**< the bus's report number last seen, 0: none  */
    uint32_t link_ms;      /**< when that number changed                    */
    rxbus_link_t link;     /**< the report                                  */
    uint32_t next_us;      /**< the stamp the next byte of the burst gets   */
    bool     have;         /**< a frame was decoded since the OPEN          */
    uint32_t gen;          /**< frames decoded since the module started     */
    uint32_t read_ms;      /**< when RX_DATA or RX_FRAME last answered      */
    bool     behind;       /**< a record came after dropped ones, and
                                RX_LINK_BEHIND_MS have not passed           */
    uint32_t drop_ms;      /**< when that record came                       */
    uint32_t frame_ms;     /**< when the newest frame came                  */
    uint32_t open_ms;      /**< when the line was last seen to open         */
    uint32_t bursts_cut;   /**< bursts dropped for an error                 */
    rxbus_frame_t frame;   /**< the newest frame                            */
    rx_frame_link_t fr;    /**< the pages of the frames decoded on the IOmcu */
    uint32_t now_ms;       /**< the time of the last service call           */
    bool   (*halt)(void *ctx); /**< a stop came in: the drain ends; NULL none */
    void    *halt_ctx;     /**< the hook's context                          */
} rx_link_t;

/**
 * @brief Clears the module and hands it its decoder.
 * @param l   The module.
 * @param bus The decoder of the bus first asked for; NULL is ignored.
 */
void rx_link_init(rx_link_t *l, rxbus_t *bus);

/**
 * @brief Hands it the hook a drain of RX_DATA asks between two blocks: true
 *        ends the drain, so a stop applied inside the drain's exchanges is
 *        served by the caller after one block at most.
 * @param l    The module.
 * @param halt The hook; NULL for none.
 * @param ctx  Its context.
 */
void rx_link_set_halt(rx_link_t *l, bool (*halt)(void *ctx), void *ctx);

/**
 * @brief Says what the screen asks.
 *
 * A change of the open flag, the port or the bus is an ask of the user and
 * gives the module one token, which owes the page one OPEN (page free) or
 * REFORMAT (the same port held, the bus changes) or, when the page holds
 * another port, a CLOSE and then the OPEN.  The same ask again gives none.
 * Open false cancels a token and gives the line back.
 *
 * @param l    The module.
 * @param open true to hold the line, false to give it back.
 * @param port The programming port, 0 to 3.
 * @param bus  The decoder to feed, matching the bus; its id is the bus asked.
 */
void rx_link_want(rx_link_t *l, bool open, uint8_t port, rxbus_t *bus);

/**
 * @brief The bus search moves the held line to another bus.  It gives a
 *        token only while the page runs, no stop is pending or parked and no
 *        token is out; otherwise the bus asked changes and nothing is sent.
 *        A step never ends a park.
 * @param l   The module.
 * @param bus The decoder of the bus to try.
 */
void rx_link_step(rx_link_t *l, rxbus_t *bus);

/**
 * @brief Tells it an IOmcu answered the identity read.
 * @param l     The module.
 * @param minor The IOmcu's protocol minor.
 * @param caps  Its IDENTITY capability bitmap; the pages need
 *              LINK_CAP_RECEIVER, which boards 3 and 4 do not report, and
 *              the frames decoded on the IOmcu LINK_CAP_RX_FRAMES, which the
 *              SENSE_TRACE image does not.
 */
void rx_link_came_up(rx_link_t *l, uint16_t minor, uint16_t caps);

/**
 * @brief Whether the IOmcu takes RX_CTL's bus 7, the PPM sum signal: it has the
 *        pages and speaks LINK_MINOR_RX_PPM or later.
 *
 * The panel sends bus 7 to such an IOmcu only.  With bus 7 asked of an older
 * one, no command goes: rx_link_service() sends no OPEN or REFORMAT, the feed
 * reads RX_LINK_S_REFUSED with the refusal LINK_RX_REF_BUS, and the bytes of
 * the line the page may still hold are not fed to the decoder.  The bus face
 * and the bus search offer PPM only while this is true.
 *
 * @param l The module.
 * @return true when bus 7 may be asked.
 */
bool rx_link_has_ppm(const rx_link_t *l);

/**
 * @brief The tap on a stopped or refused line: one token that sends a
 *        REFORMAT (an OPEN when the page is free) although the page runs the
 *        bus asked.  Ends a park.
 * @param l The module.
 */
void rx_link_restart(rx_link_t *l);

/**
 * @brief An explicit ask of the user (a pick of a bus or a port, the value in
 *        force or not): one token, and a park ends.  A line that runs the bus
 *        asked takes no command for it.
 * @param l The module.
 */
void rx_link_resume(rx_link_t *l);

/**
 * @brief Whether the line is parked: it was stopped, by this end, by the
 *        page's own park or by the page giving the line up, and the user has
 *        not asked since.  No OPEN or REFORMAT follows while it is, whatever
 *        the page reports; the bus search stands still.
 * @param l The module.
 * @return true while parked.
 */
bool rx_link_parked(const rx_link_t *l);

/**
 * @brief Tells it the link is gone.
 * @param l The module.
 */
void rx_link_lost(rx_link_t *l);

/**
 * @brief Carries the panel's stop to the page as a STOP operation, parks the
 *        line and cancels a token.
 * @param l The module.
 */
void rx_link_stop(rx_link_t *l);

/**
 * @brief The control task's call: up to RX_LINK_PASS_MAX exchanges.
 * @param l      The module.
 * @param now_ms The time, ms, wrapping.
 * @param xchg   The exchange.
 * @param ctx    Its context.
 * @return The exchanges made.
 */
unsigned rx_link_service(rx_link_t *l, uint32_t now_ms, rx_link_xchg_fn xchg,
                         void *ctx);

/**
 * @brief What the screen draws.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param out    Receives it.
 */
void rx_link_feed(const rx_link_t *l, uint32_t now_ms, rx_link_feed_t *out);

/**
 * @brief Whether the page holds a programming port for the receiver.
 * @param l    The module.
 * @param port Receives the port when it does, if not NULL.
 * @return true while the page is RUN, STOPPED or NOT_BACK.
 */
bool rx_link_held(const rx_link_t *l, uint8_t *port);

/**
 * @brief Whether the page holds the line and it listens on a port and bus.
 * @param l    The module.
 * @param port The programming port, 0 to 3.
 * @param bus  The bus, an rxbus_id_t.
 * @return true when RX_CTL was read as RUN on that port and bus.
 */
bool rx_link_running(const rx_link_t *l, uint8_t port, uint8_t bus);

/* --------------------------------------------- from the screen to the task */

/**
 * @brief The RECEIVER screen's ask, from the render loop to the control task.
 *
 * @param open true to hold the line, false to give it back.
 * @param port The programming port, 0 to 3.
 * @param bus  The bus, an rxbus_id_t.
 */
void rx_want_post(bool open, uint8_t port, uint8_t bus);

/**
 * @brief The screen asks the line again after a stop or a refusal: the
 *        control task closes it and opens it again.
 */
void rx_want_restart(void);

/**
 * @brief The control task's read of the ask.
 * @param open    Receives the ask's open flag.
 * @param port    Receives the port.
 * @param bus     Receives the bus.
 * @param restart Receives true once for each rx_want_restart() since the last
 *                call.
 */
void rx_want_poll(bool *open, uint8_t *port, uint8_t *bus, bool *restart);

/**
 * @brief The user chose a bus or a port in the screen's faces, whether or not
 *        the choice differs from the one in force.  A choice is an explicit
 *        request: it resumes a parked line and restarts the bus search.
 */
void rx_want_choose(void);

/**
 * @brief The control task's read of the choices.
 * @return true once for each rx_want_choose() since the last call.
 */
bool rx_want_choice_poll(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_LINK_H */
