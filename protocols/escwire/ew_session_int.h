/**
 * @file ew_session_int.h
 * @brief What the session's two source files share: its phases, operations and
 *        actions, and the moves both make.  Not for callers of the module.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef EW_SESSION_INT_H
#define EW_SESSION_INT_H

#include "ew_session.h"

/** @brief The session's phases. */
enum {
    PH_IDLE = 0,  /**< no operation; the last result stands         */
    PH_HELD,      /**< the line high, waiting for ew_session_enter() */
    PH_HOLD,      /**< a hold before a first contact or `info` runs  */
    PH_XFER,      /**< a transaction runs                            */
    PH_LEAVE_IDLE, /**< the line idle after a leave frame            */
    PH_LOW,       /**< the line low after a leave                    */
};

/** @brief The operations. */
enum {
    OP_NONE = 0, /**< none; the last result stands */
    OP_ENTER,    /**< the first contact and what identifies the ESC */
    OP_READ,     /**< the whole page, or the text interface's keys */
    OP_WRITE,    /**< a write with the reads before and after it */
    OP_LEAVE     /**< the ESC back to its application */
};

/** @brief The actions.  Every list ends in one that ends the operation. */
enum {
    A_CONTACT = 0,  /**< the first contact, up to EW_A_CONTACT_TRIES times */
    A_SET_BASE,     /**< the address of the settings page */
    A_SET_NAME,     /**< EW_AM_ADDR_NAME, AM32's firmware name */
    A_SET_RECORD,   /**< EW_AM_ADDR_RECORD, AM32's record */
    A_READ_ID,      /**< the start of the page, which names the firmware */
    A_READ_NAME,    /**< the region with the firmware name */
    A_READ_RECORD,  /**< the record */
    A_READ_PAGE,    /**< the whole page */
    A_CHECK_BEFORE, /**< the page just read against the one the write starts
                         from */
    A_ERASE,        /**< the page erased */
    A_DATA,         /**< the new page into the ESC's buffer */
    A_PROGRAM,      /**< the buffer written to the flash */
    A_CHECK_AFTER,  /**< the page read back against the new one */
    A_LEAVE,        /**< the leave frame, which no answer follows */
    A_FINISH_ID,    /**< the end of an enter: the ESC identified or refused */
    A_FINISH_READ,  /**< the end of a read */
    A_TEXT_INFO,    /**< `info` */
    A_TEXT_SHOW,    /**< `show`: every key and its value */
    A_TEXT_SET,     /**< one `set` for each key that changes */
    A_TEXT_SAVE,    /**< `save` */
};

/**
 * @brief An operation ends.  A stop that waited for it parks the line now.
 * @param s the session
 * @param r the result
 */
void ew_ses_finish(ew_session_t *s, ew_ses_t r);

/**
 * @brief The guard refused what the session built: the session stops.
 * @param s the session
 * @param r the refusal
 */
void ew_ses_refused(ew_session_t *s, ew_refuse_t r);

/**
 * @brief Hand @c x to the driver and start its clock.
 * @param s the session
 */
void ew_ses_launch(ew_session_t *s);

/**
 * @brief A try of the running action failed.
 * @param s the session
 * @param a the action
 */
void ew_ses_try_failed(ew_session_t *s, uint8_t a);

/**
 * @brief Send the line of `info`, `show` or `save`, guarded.
 * @param s the session
 * @param a the action
 */
void ew_ses_text_act(ew_session_t *s, uint8_t a);

/**
 * @brief Send the `set` of the first key that differs, guarded.
 * @param s the session
 * @return false when no key differs and nothing was sent
 */
bool ew_ses_text_set(ew_session_t *s);

/**
 * @brief A transaction of the text interface ended: judge its reply.
 * @param s the session
 * @param a the action
 * @param c its capture
 */
void ew_ses_text_done(ew_session_t *s, uint8_t a, const ew_capture_t *c);

#endif /* EW_SESSION_INT_H */
