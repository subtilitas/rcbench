/**
 * @file
 * @brief FORMAT CARD's rules: what is on the card, why it cannot be formatted
 *        now, what it becomes, and the work around the format itself, which
 *        keeps the count of the servo labels.
 *
 * The screen (fmt_screen.h) fills a card_fmt_req_t and hands it to the card's
 * task, which runs card_fmt_count() or card_fmt_run() over the card's table
 * of functions (fm_io.h) and hands it back.
 *
 * A servo's id ends in a serial the bench counts up over the card's folders in
 * `Servos` (servo_id.h).  An empty card would start that count at 0 and give
 * out ids that are on servos already, so the folder of the highest id is made
 * again, empty.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_fmt_code.h"
#include "card_state.h"
#include "card_tree.h"
#include "fm_io.h"
#include "servo_id.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes the count of a card works in: the paths of the folders it has
 *         still to read, about 2,700 of `Servos/<id>`. */
#define CARD_FMT_WORK 65536u
/** @brief The sectors from which a card becomes exFAT: a 32GiB volume behind
 *         FatFs's partition table of 63 sectors. */
#define CARD_FMT_EXFAT_SECTORS 67108927u

/** @brief What is on the card. */
typedef struct {
    uint32_t servos;    /**< folders of labelled servos in `Servos`        */
    uint32_t planes;    /**< folders in `Planes`                           */
    uint32_t logs;      /**< .CSV files outside `Planes`: runs             */
    uint32_t backups;   /**< files in the programmers' folders: servos and
                             ESCs (electronic speed controllers)           */
    uint32_t printers;  /**< printer description files                     */
    uint32_t files;     /**< every file, and entries the walk cannot name  */
    uint64_t bytes;     /**< their bytes                                   */
    char     top[SERVO_ID_SIZE]; /**< the servo with the highest serial, ""
                                      for none                             */
    bool     partial;   /**< not everything was read: a folder failed, or more
                             folders than CARD_FMT_WORK holds              */
} card_fmt_count_t;

/** @brief What a request asks for. */
typedef enum {
    CARD_FMT_COUNT = 0,  /**< look at the slot and count the card          */
    CARD_FMT_FORMAT,     /**< format it                                    */
} card_fmt_ask_t;

/** @brief One request of the screen and its answer. */
typedef struct {
    card_fmt_ask_t ask;      /**< what is asked                            */
    uint32_t key;            /**< FORMAT: the card of the press; COUNT: takes
                                  the card counted, 0 for none             */
    unsigned mount;          /**< FORMAT: its mount number; COUNT: takes it */
    char user_logs[CARD_DIR_MAX]; /**< the User log folder in force        */
    char auto_logs[CARD_DIR_MAX]; /**< the Auto log folder in force        */
    card_fmt_count_t count;  /**< COUNT: takes what is on the card         */
    /** @brief FORMAT: the highest servo id as known, for a card that no
     *         longer reads; takes the id whose folder was made again. */
    char keep[SERVO_ID_SIZE];
    card_fmt_code_t code;    /**< FORMAT: how it ended                     */
    uint8_t  fs_type;        /**< FORMAT: the new format, FatFs's FS_*     */
    uint32_t sectors;        /**< FORMAT: the card's sectors               */
} card_fmt_req_t;

/** @brief What holds the card or the bench now; the panel fills it for the
 *         screen each frame and for the card's task before the first write. */
typedef struct {
    bool armed;       /**< ARMED, an arm waiting, or a servo that is driven */
    bool supply;      /**< a supply is on or switching on                  */
    bool run;         /**< a run is being logged                           */
    bool programmer;  /**< a servo or ESC programmer holds a port          */
    bool update;      /**< an update runs or fetches a file                */
    bool job;         /**< another card job runs or waits: a file operation, a
                           browser write, a screenshot, a backup, a label  */
    bool held;        /**< a file of the card is open, as in a download    */
} card_fmt_busy_t;

/** @brief Why the hold takes no press, in the order they are checked. */
typedef enum {
    CARD_FMT_WHY_NONE = 0,    /**< it takes one                            */
    CARD_FMT_WHY_NO_CARD,     /**< no card                                 */
    CARD_FMT_WHY_NO_START,    /**< a card that does not start              */
    CARD_FMT_WHY_ARMED,       /**< card_fmt_busy_t @c armed                */
    CARD_FMT_WHY_SUPPLY,      /**< ... @c supply                           */
    CARD_FMT_WHY_RUN,         /**< ... @c run                              */
    CARD_FMT_WHY_PROGRAMMER,  /**< ... @c programmer                       */
    CARD_FMT_WHY_UPDATE,      /**< ... @c update                           */
    CARD_FMT_WHY_JOB,         /**< ... @c job                              */
    CARD_FMT_WHY_HELD,        /**< ... @c held                             */
} card_fmt_why_t;

/**
 * @brief Why the card cannot be formatted now.
 * @param state what the slot holds
 * @param key   which card it is; 0 for one that did not start
 * @param busy  what holds the card or the bench
 * @return the first reason; CARD_FMT_WHY_NONE for none
 */
card_fmt_why_t card_fmt_why(card_state_t state, uint32_t key,
                            const card_fmt_busy_t *busy);

/**
 * @brief The format a card of @p sectors gets, as storage_format() makes it.
 * @param sectors its sectors of 512 bytes, over 4,194,304 (2GiB)
 * @return "exFAT" from 32GiB, "FAT32" below
 */
const char *card_fmt_becomes(uint32_t sectors);

/**
 * @brief A volume's format by FatFs's number.
 * @param fs_type FS_FAT12 (1) to FS_EXFAT (4)
 * @return its name; "" for another number
 */
const char *card_fmt_name(uint8_t fs_type);

/**
 * @brief Count what is on the card, folder by folder.
 * @param io        the card
 * @param mount     the mount that is counted
 * @param out       takes the counts
 * @param work      the room for the paths
 * @param work_size its bytes, FM_PATH_SIZE or more
 * @param stop      asked before each folder; true ends the count
 * @param ctx       handed to @p stop
 * @return FM_OK, with @p out->partial where not all was read;
 *         FM_ERR_CANCELLED for @p stop; FM_ERR_CARD_GONE for a card that is
 *         not that mount's any more; FM_ERR_ARG for too little room
 */
fm_err_t card_fmt_count(const fm_io_t *io, unsigned mount,
                        card_fmt_count_t *out, char *work, size_t work_size,
                        bool (*stop)(void *ctx), void *ctx);

/**
 * @brief The format itself, as the panel gives it.
 * @param req takes the new format and the size
 * @param ctx the caller's context
 * @return how it ended
 */
typedef card_fmt_code_t (*card_fmt_fn)(card_fmt_req_t *req, void *ctx);

/**
 * @brief Format the card of @p req: the highest servo id read, @p format
 *        called, the two log folders and that servo's folder made.
 * @param io     the card
 * @param req    the request; takes the answer
 * @param format the format
 * @param ctx    handed to @p format
 */
void card_fmt_run(const fm_io_t *io, card_fmt_req_t *req, card_fmt_fn format,
                  void *ctx);

#ifdef __cplusplus
}
#endif
