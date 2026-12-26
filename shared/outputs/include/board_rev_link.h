/**
 * @file
 * @brief The panel's half of the BOARD page (link 4.61): the rbmod carrier's
 *        version read from the IOmcu, and a person's change of it.
 *
 * The control task reads the page once a link comes up and after every
 * write; the UI task asks for a change and reads how it stands.  What the UI
 * shows is what the IOmcu read back: an ACK alone changes nothing here.
 * An IOmcu from 4.48 to 4.60 has no page and numbers its ports as V2 does,
 * so its version is V2; before 4.48, on the logic analyser image and with no
 * link the version is not known (0).
 *
 * An ask is written once.  A link lost on the way ends it unanswered:
 * BOARD_REV_SILENT stands through the outage, and on after the read of the
 * next link unless that shows the version asked for, until the next ask or
 * the link-up after that one.
 *
 * board_rev_view_t::told says whether the version is known.  It stays true
 * through a loss of the link: the wires have not moved.  It ends when a link
 * comes up on another board or on an IOmcu without the page, and when the
 * first read of the page has no answer.
 *
 * Three atomic words cross between the tasks; every other field is the control
 * task's.  Pure C, no ESP-IDF.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_BOARD_REV_LINK_H
#define RCBENCH_BOARD_REV_LINK_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How the page stands. */
typedef enum {
    BOARD_REV_NONE = 0,  /**< no rbmod carrier answers, or it is not read  */
    BOARD_REV_OLD,       /**< its IOmcu is older than 4.61: V2, no change  */
    BOARD_REV_READY,     /**< read, nothing asked or the ask is in force   */
    BOARD_REV_WAITING,   /**< asked, not yet read back                     */
    BOARD_REV_BUSY,      /**< the last ask was refused with BUSY           */
    BOARD_REV_REFUSED,   /**< refused for another reason, or not in force
                              after an ACK                                 */
    BOARD_REV_SILENT,    /**< the last ask got no answer                   */
} board_rev_state_t;

/** @brief The page as the UI reads it. */
typedef struct {
    board_rev_state_t state; /**< how it stands                            */
    uint8_t           rev;   /**< the version in force, OUTBIND_RBMOD_*;
                                  0 not known                              */
    bool              told;  /**< a read has said the version, and no link
                                  since has made it doubtful               */
} board_rev_view_t;

/** @brief The panel's half of the page. */
typedef struct {
    atomic_uint view;    /**< state << 8 | rev                             */
    atomic_uint ask;     /**< the version the UI asks for, 0 for none      */
    atomic_bool told;    /**< board_rev_view_t::told                       */
    bool        page;    /**< the IOmcu serves the page                    */
    bool        read;    /**< a read is owed                               */
    uint8_t     wrote;   /**< the version written and not read back, or 0  */
} board_rev_link_t;

/**
 * @brief Nothing known, nothing asked.
 * @param l the state
 */
void board_rev_link_init(board_rev_link_t *l);

/**
 * @brief Control task: an IOmcu answered.  An ask made for the one before is
 *        dropped.
 * @param l the state
 * @param board its board, an outbind_board_id_t
 * @param minor its protocol minor
 * @param la it runs the logic analyser image, which has no BOARD page
 */
void board_rev_link_came_up(board_rev_link_t *l, uint16_t board,
                            uint16_t minor, bool la);

/**
 * @brief Control task: the link is lost.  The version is not known and an
 *        ask is ended.
 * @param l the state
 */
void board_rev_link_lost(board_rev_link_t *l);

/**
 * @brief Control task: the exchange owed now.
 * @param l the state
 * @param write takes true for a write of REV, false for a read
 * @param value takes the version to write
 * @return false when nothing is owed
 */
bool board_rev_link_next(board_rev_link_t *l, bool *write, uint16_t *value);

/**
 * @brief Control task: the write of board_rev_link_next() is over.
 * @param l the state
 * @param answered the IOmcu answered
 * @param nack its refusal, a link_nack_t; 0 for an ACK
 */
void board_rev_link_written(board_rev_link_t *l, bool answered, uint8_t nack);

/**
 * @brief Control task: the read of board_rev_link_next() is over.
 * @param l the state
 * @param answered the IOmcu answered with data
 * @param rev the register read
 * @return true when the version in force differs from the one known before:
 *         what the panel read of the ports is no longer right
 */
bool board_rev_link_read(board_rev_link_t *l, bool answered, uint16_t rev);

/**
 * @brief UI task: ask the IOmcu for version @p rev.
 * @param l the state
 * @param rev OUTBIND_RBMOD_V1 or OUTBIND_RBMOD_V2
 * @return false when the page takes no ask now or @p rev is in force
 */
bool board_rev_link_ask(board_rev_link_t *l, uint8_t rev);

/**
 * @brief Either task: how the page stands.
 * @param l the state
 * @return it; BOARD_REV_NONE and 0 for NULL
 */
board_rev_view_t board_rev_link_view(const board_rev_link_t *l);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_BOARD_REV_LINK_H */
