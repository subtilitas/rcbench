/**
 * @file
 * @brief The question IS THE MODULE ON THE RBMOD CARRIER?
 *        (SCREEN_BOARD_ASK): when it opens, its two answers and what each
 *        leads to.
 *
 * The generic image reports board 1 whatever the module is soldered to, and
 * the panel sees the rbmod carrier by itself only when SETUP names two of
 * the carrier's parts (fw_carrier.h).  So the panel asks, once, at the first
 * link to an IOmcu that reports board 1 on its normal image.
 *
 * YES opens UPDATES, where the carrier's image is offered as every other
 * IOmcu image: installed by the 2s hold there and by nothing else.  YES is
 * stored (SET_RBMOD_SAID) until an IOmcu reports the carrier's board, so the
 * offer stands after a restart of the panel too, an install of the panel's
 * own image among them.  NO is stored and ends the question.  Either counts
 * for every board-1 IOmcu on this panel: IDENTITY carries no number that
 * tells one module from another.  X, or the home tag, closes the question
 * until the next start.  SETUP > IOMCU's ASK AGAIN opens it at any answer
 * and takes a stored YES back.
 *
 * The question reads and sends nothing on the link: it drives no pin and
 * switches no output.  It stands only while the bench is idle and SAFE, no
 * STOP is latched and no alert is up; when that ends it takes no answer, and
 * it goes with the last contact off the glass and comes back unanswered.
 * A contact older than UI_GLASS_OLD_MS counts as none (shot_hold.h).
 * It never changes the screen under a younger one, so the 2s hold that resets a
 * STOP runs through.  It opens by itself after BOARD_ASK_QUIET_MS without a
 * press, and its buttons are grey for UI_GUARD_MS (ui_router_guard()): a
 * tap meant for the menu answers nothing.  It is a screen under the band, so STOP stays
 * live.
 *
 * Pure C, no ESP-IDF.  Render task only, as the router.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "coproc_update_screen.h"
#include "gfx.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long the IOmcu's build check has stood before the question
 *         opens by itself, ms: the SENSE and SUPPLY pages are read in that
 *         time, and a carrier they show needs no question. */
#define BOARD_ASK_SETTLE_MS 3000u

/** @brief How long no press came before the question opens by itself, ms. */
#define BOARD_ASK_QUIET_MS 1000u

/** @brief The stored answer, SET_RBMOD_SAID's values. */
typedef enum {
    BOARD_ASK_SAID_NONE = 0, /**< none                                    */
    BOARD_ASK_SAID_NO,       /**< NO                                      */
    BOARD_ASK_SAID_YES,      /**< YES, until the carrier's board is seen  */
} board_ask_said_t;

/** @brief What the panel knows, once a frame.  The latched STOP comes from
 *         the band's status (ui_router_status()). */
typedef struct {
    uint32_t   now_ms;     /**< the clock                                 */
    bool       link_up;    /**< the IOmcu answers                         */
    uint16_t   board;      /**< IDENTITY register 5 (LINK_ID_HARDWARE)    */
    bool       la_image;   /**< it runs the logic analyser image          */
    cu_check_t check;      /**< its last build check                      */
    bool       carried;    /**< this build carries the rbmod image        */
    bool       update_run; /**< an update run stands (upd_run.h)          */
    bool       idle;       /**< screen_dim_idle(), no arm on its way and
                                no update of a wireless device            */
} board_ask_feed_t;

/** @brief What SETUP > IOMCU shows of the question. */
typedef enum {
    BOARD_ASK_ROW_NONE = 0, /**< nothing: this IOmcu is not asked about   */
    BOARD_ASK_ROW_OPEN,     /**< no answer                                */
    BOARD_ASK_ROW_NO,       /**< NO is stored                             */
    BOARD_ASK_ROW_YES,      /**< YES is stored                            */
    BOARD_ASK_ROW_OFFERED,  /**< no answer needed: the panel sees the
                                 carrier's parts, and UPDATES offers its
                                 image                                    */
} board_ask_row_t;

/** @brief The question's controls, for board_ask_part(). */
typedef enum {
    BOARD_ASK_YES = 0, /**< YES                                           */
    BOARD_ASK_NO,      /**< NO                                            */
    BOARD_ASK_CLOSE,   /**< X                                             */
    BOARD_ASK_PARTS    /**< the number of controls */
} board_ask_part_t;

/**
 * @brief Open or close the question, once a frame, before the reminder and
 *        the IOmcu's offer are served.
 * @param f What the panel knows; NULL does nothing.
 */
void board_ask_drive(const board_ask_feed_t *f);

/**
 * @brief Whether the IOmcu's offer waits for the question: it stands, or
 *        opens as soon as the menu shows and the alert has gone.  The
 *        generic image is then not offered to a carrier first.  Once it was
 *        open, a bench at work does not end the wait: an answer or a close
 *        does.
 * @return true while the offer neither speaks nor opens UPDATES
 */
bool board_ask_holds_offer(void);

/**
 * @brief The stored answer.
 * @return the answer; NONE for a value outside the enum
 */
board_ask_said_t board_ask_said(void);

/**
 * @brief YES, once.
 * @return true on the first call after it
 */
bool board_ask_take_yes(void);

/**
 * @brief What SETUP > IOMCU shows.
 * @return the row
 */
board_ask_row_t board_ask_row(void);

/**
 * @brief Whether ASK AGAIN takes a press: the bench is idle and SAFE, no
 *        STOP is latched, no alert is up, and an answer changes something.
 * @return true when ASK AGAIN takes a press
 */
bool board_ask_ready(void);

/**
 * @brief ASK AGAIN: the question opens now, over the screen showing.  A
 *        stored YES goes; a stored NO stays until another answer.  Refused
 *        while board_ask_ready() is false or a contact is on the glass, with
 *        the reason as a notice; nothing is kept for later.
 */
void board_ask_again(void);

/**
 * @brief Where a control lies, in the body's coordinates.
 * @param part The control.
 * @return its rectangle; an empty one outside the enum
 */
gfx_rect_t board_ask_part(board_ask_part_t part);

/** @brief Draw the question whole at its next render. */
void board_ask_invalidate(void);

/**
 * @brief The question's table, for the router.
 * @return the table
 */
const ui_screen_t *board_ask_screen(void);

#ifdef __cplusplus
}
#endif
