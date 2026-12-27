/**
 * @file
 * @brief The Hitec programmer's record on the card: HITEC.TXT in the folder
 *        BENCH/HITEC/CONF, the values before a write (hitec_card.h).
 *
 * Hitec is a name or trademark of its owner; it is used here only to say
 * which servos this module works with.
 *
 * The render loop fills s_hitec_file, the logger task writes it
 * (hitec_record_write()) and says in s_hitec_file_ok whether the card took it
 * whole (panel_card_job.h).
 *
 * The text goes to HITEC.NEW and takes the name HITEC.TXT once the card
 * holds it whole (card_job_replace()); hitec_record_load() takes a whole
 * HITEC.NEW before HITEC.TXT.
 *
 * The record is read once, at the start, before the tasks run.  A card put
 * in later is not read for a record.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#include "esp_log.h"

#include "hitec_card.h"
#include "hitec_panel.h"
#include "hitec_record.h"
#include "storage.h"

/** @brief The log tag. */
static const char *TAG = "hitec";

/** @brief The record's name, HITEC.TXT. */
#define HITEC_FILE_NAME HITEC_CARD_RECORD ".TXT"
/** @brief The record's name while it is written, HITEC.NEW. */
#define HITEC_FILE_NEW  HITEC_CARD_RECORD ".NEW"

/** @brief The hand-over (hitec_record.h). */
card_job_t s_hitec_record = { .dir = CARD_HITEC_CONF };
/** @brief The record's text (hitec_record.h). */
char       s_hitec_file[HITEC_CARD_TEXT_MAX];
/** @brief The bytes of s_hitec_file to write (hitec_record.h). */
size_t     s_hitec_file_len;
/** @brief Whether the card took the last text whole (hitec_record.h). */
bool       s_hitec_file_ok;

/** @brief The record's path, for the start. */
static char s_path[96];
/** @brief The path of its new text. */
static char s_path_new[96];

/**
 * @brief Write the text the render loop handed over (hitec_record.h).
 */
void hitec_record_write(void)
{
    if (card_job_begin(&s_hitec_record)) {
        s_hitec_file_ok = card_job_replace(&s_hitec_record, HITEC_FILE_NEW,
                                           HITEC_FILE_NAME, s_hitec_file,
                                           s_hitec_file_len);
        card_job_end(&s_hitec_record);
    }
}

/**
 * @brief @p path into s_hitec_file.
 *
 * @param path The file.
 * @param len  Receives its length; 0 for a file that does not read.
 * @return false for no file.
 */
static bool record_read(const char *path, size_t *len)
{
    return card_job_read_text(path, s_hitec_file, sizeof(s_hitec_file), len);
}

/**
 * @brief Read the record from the card at the start (hitec_record.h).
 */
void hitec_record_load(void)
{
    size_t len = 0;

    if (!storage_hold()) {
        return;
    }
    card_job_path(&s_hitec_record, HITEC_FILE_NAME, s_path, sizeof(s_path));
    card_job_path(&s_hitec_record, HITEC_FILE_NEW, s_path_new,
                  sizeof(s_path_new));
    if (record_read(s_path_new, &len)) {
        hitec_card_record_t r;

        if (hitec_card_parse(s_hitec_file, len, &r) <= HITEC_CARD_NONE) {
            /* A whole text that did not reach its name: used, and named. */
            (void)hitec_panel_file_load(s_hitec_file, len);
            (void)unlink(s_path);
            if (rename(s_path_new, s_path) != 0) {
                ESP_LOGW(TAG, "%s keeps its name", HITEC_FILE_NEW);
            }
            storage_release();
            return;
        }
        (void)unlink(s_path_new);
    }
    if (record_read(s_path, &len) && !hitec_panel_file_load(s_hitec_file,
                                                             len)) {
        ESP_LOGW(TAG, "%s is not used", HITEC_FILE_NAME);
    }
    storage_release();
}
