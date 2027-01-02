/**
 * @file
 * @brief What storage_list.c and storage_format.c need of storage.c: the
 *        drive of the mounted volume, the end of a read made under a hold,
 *        and the card taken from everyone for a format.
 *
 * Not for callers outside the component.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "sdmmc_cmd.h"
#include "storage_format.h"

/** @brief Bytes of a volume label in UTF-8 and its terminator: FatFs asks
 *         for 34 (ff.c, f_getlabel()). */
#define STORAGE_LABEL_SIZE 34
/** @brief The label of a formatted card that had none, or one its new
 *         format does not take. */
#define STORAGE_LABEL_NEW  "RCBENCH"

/**
 * @brief The FatFs drive of the mounted volume, "0:", or "" with none.  Read
 *         under a hold (storage_hold()), which keeps it from changing.
 * @return the drive string, empty with none
 */
const char *storage_drive(void);

/**
 * @brief The end of a read made under storage_hold(): the hold given back,
 *        and the read's FatFs answer @p fr (0 for one that worked) weighed.
 *        A failure that says the card is gone lets the volume go
 *        (storage_walk() says how); @p how names the read in the log line.
 *        With @p may_mount, a volume let go with nothing else holding it is
 *        mounted again once.
 *
 * @param fr the read's FatFs answer, 0 for one that worked
 * @param how names the read in the log line
 * @param may_mount whether a volume let go may be mounted again
 * @return whether a card in the slot was mounted again by this call.
 */
bool storage_read_end(int fr, const char *how, bool may_mount);

/**
 * @brief Which card this is: a hash of its CID (card identification
 *        register) and its size, never 0.
 * @param card a started card
 * @return the hash
 */
uint32_t storage_key_of(const sdmmc_card_t *card);

/**
 * @brief Take the card for a format: with no hold on it, the volume is let
 *        go, and no hold, no look and no mount works until
 *        storage_format_end().  The lock is not kept, so no caller waits.
 * @return CARD_FMT_OK; CARD_FMT_IN_USE with a hold or a format under
 *         way and CARD_FMT_MEMORY without the lock, both with the volume
 *         as it was and no storage_format_end() due
 */
card_fmt_code_t storage_format_begin(void);

/**
 * @brief Start slot 0 and its card afresh, for the format alone, between
 *        storage_format_begin() and storage_format_end().
 * @param card takes the started card
 * @return ESP_OK, matched by one storage_format_card_down(); ESP-IDF's code
 *         with the slot stopped again
 */
esp_err_t storage_format_card_up(sdmmc_card_t *card);

/** @brief Stop slot 0 after storage_format_card_up(). */
void storage_format_card_down(void);

/**
 * @brief The label of the card mounted last.
 * @param out takes it; "" for a card without a label and for one that did
 *            not mount
 */
void storage_format_label(char out[STORAGE_LABEL_SIZE]);

/**
 * @brief Give the card back to everyone and mount it.
 * @param label the new volume's label; "" for STORAGE_LABEL_NEW; NULL for a
 *              card that was not formatted, which keeps its own
 * @param out   takes the new volume's format, with a @p label
 * @return ESP_OK with a volume mounted and its label written; else why not,
 *         with storage_card_state() saying what the slot holds
 */
esp_err_t storage_format_end(const char *label, storage_fmt_info_t *out);
