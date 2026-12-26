/**
 * @file
 * @brief What a screen says of the SD (Secure Digital) card slot when no
 *        volume is mounted.
 *
 * It depends on what the slot holds (card_state.h) and where it is said: no
 * card, a card neither FAT32 nor exFAT, or a card that cannot be read.
 *
 * One table for every place, so each of them tells the three apart the
 * same way.  Implemented in ui_text.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "card_state.h"
#include "ui_text.h"

/** @brief The places that say what the card is doing. */
typedef enum {
    UI_CARD_AT_LOGS = 0,     /**< LOGS' empty list                        */
    UI_CARD_AT_SPLASH,       /**< the start-up line's SD card step         */
    UI_CARD_AT_RUN,          /**< the band, a run not recorded             */
    UI_CARD_AT_TEST,         /**< the band, a servo test not recorded      */
    UI_CARD_AT_KP_WRITE,     /**< KST programmer, a write's card note      */
    UI_CARD_AT_KP_NO_FILE,   /**< KST programmer, no backup file to come   */
    UI_CARD_AT_KP_NO_BACKUP, /**< KST programmer, no backup file was saved */
    UI_CARD_AT_KP_MSG,       /**< KST programmer, nothing saved or written */
    UI_CARD_AT_COUNT
} ui_card_at_t;

/**
 * @brief The text ID for @p state at @p at.  CARD_STATE_MOUNTED and a state out
 * of range take the place's no-card text: a caller asks when it found no
 * volume, and a mount since then changes nothing said.  A place out of
 * range takes LOGS' no-card text.
 *
 * @param state the card's state
 * @param at the place
 * @return the text's id
 */
ui_text_id_t ui_card_text_id(card_state_t state, ui_card_at_t at);

/**
 * @brief ui_card_text_id() in the language showing.
 *
 * @param state the card's state
 * @param at the place
 * @return the text
 */
const char *ui_card_text(card_state_t state, ui_card_at_t at);

/**
 * @brief The band's text at the END of a servo test's files.
 *
 * A report whose name came to the card since its CSV opened is no fault of
 * the card: storage_fopen_new() leaves that file as it is and says EEXIST.
 *
 * @param failed     a write or a close of the run's files failed
 * @param report_err the errno of the report's open, 0 for one that opened or
 *                   was not asked
 * @return the text; NULL when both files are whole
 */
const char *ui_card_test_end_text(bool failed, int report_err);
