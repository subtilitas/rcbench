/**
 * @file
 * @brief How a format of the SD (Secure Digital) card ended, as the panel's
 *        storage component answers and the screen FORMAT CARD says it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief How a format ended.  The values are shown as the code of a message
 *         and stay as they are. */
typedef enum {
    CARD_FMT_OK = 0,        /**< formatted, mounted and named            */
    CARD_FMT_IN_USE = 1,    /**< something has a file or folder of the card
                                 open: nothing written                   */
    CARD_FMT_REFUSED = 2,   /**< the bench does not allow it any more: nothing
                                 written                                 */
    CARD_FMT_GONE = 3,      /**< no card answers: nothing written        */
    CARD_FMT_CHANGED = 4,   /**< another card than at the press: nothing
                                 written                                 */
    CARD_FMT_SIZE = 5,      /**< under 32MiB, 2TiB and more, or another
                                 sector than 512 bytes: nothing written  */
    CARD_FMT_MEMORY = 6,    /**< no memory: nothing written              */
    CARD_FMT_PROTECTED = 7, /**< the card did not take the first write and
                                 holds what it held                      */
    CARD_FMT_WRITE = 8,     /**< a write failed or the card was taken out:
                                 it reads as not formatted               */
    CARD_FMT_MOUNT = 9,     /**< every write was taken, and the new volume
                                 does not mount                          */
    CARD_FMT_FOLDERS = 10,  /**< the new volume mounts and does not take the
                                 bench's folders                         */
} card_fmt_code_t;
