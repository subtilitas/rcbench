/**
 * @file
 * @brief FORMAT CARD (SCREEN_SET_FMT), which SETUP > SD CARD's last row opens:
 *        what is on the card, the way to download it first, and the 2s hold
 *        that erases it; then the bar, and how it ended.
 *
 * The screen makes no card call.  It hands one request at a time
 * (card_fmt.h) to the card's task through fmt_io_t and reads the answer once
 * the task has it:
 *
 * | state     | shows                         | leaves it                   |
 * |-----------|-------------------------------|-----------------------------|
 * | COUNTING  | the card is being read        | the count's answer          |
 * | READY     | what is erased, the hold      | 2s on the hold; another card or RESCAN counts again |
 * | RUNNING   | the bar                       | the format's answer         |
 * | RESULT    | how it ended, RESCAN      | RESCAN, or the screen left |
 *
 * The hold takes a press only while card_fmt_why() names no reason and the
 * card in the slot is the one shown.  It stands in red while it fills: it
 * erases.  While the format runs the home tag and BACK do not leave the
 * screen; STOP acts as everywhere, and a format goes on behind a screen the
 * panel opens by itself.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "card_fmt.h"
#include "card_state.h"
#include "gfx.h"
#include "ui_screen.h"
#include "ui_setlist.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The slot and the bench as they are now. */
typedef struct {
    card_state_t state;    /**< what the slot holds                       */
    uint32_t key;          /**< which card; 0 for none that started       */
    unsigned mount;        /**< the mounts since the start                */
    uint32_t sectors;      /**< the card's sectors of 512 bytes           */
    uint8_t  fs_type;      /**< its format, FatFs's FS_*; 0 for none      */
    char     name[40];     /**< its label or product name; "" for none    */
    card_fmt_busy_t busy;  /**< what holds the card or the bench          */
} fmt_now_t;

/** @brief The card's task as the screen reaches it, every function called on
 *         the task that renders and none waiting for the card. */
typedef struct {
    /**
     * @brief Hand @p req over; the screen does not touch it until idle().
     * @param req the request
     * @param ctx @p ctx of the io
     * @return false when it cannot be taken now: another is under way
     */
    bool (*submit)(card_fmt_req_t *req, void *ctx);
    /**
     * @brief Whether the request handed over last is answered.
     * @param ctx @p ctx of the io
     * @return true with no request under way
     */
    bool (*idle)(void *ctx);
    /**
     * @brief How far the format is.
     * @param done  takes the sectors written
     * @param total takes the sectors it writes; 0 before the first
     * @param ctx   @p ctx of the io
     */
    void (*progress)(uint32_t *done, uint32_t *total, void *ctx);
    /**
     * @brief Ask a count under way to end.  A format does not end.
     * @param ctx @p ctx of the io
     */
    void (*cancel)(void *ctx);
    /**
     * @brief The slot and the bench now.
     * @param out takes them
     * @param ctx @p ctx of the io
     */
    void (*now)(fmt_now_t *out, void *ctx);
    void *ctx;  /**< handed to every function */
} fmt_io_t;

/** @brief The controls of the screen, for fmt_screen_part(). */
typedef enum {
    FMT_PART_HOLD = 0,  /**< HOLD 2s TO FORMAT                            */
    FMT_PART_BACK,      /**< BACK                                         */
    FMT_PART_AUX,       /**< WI-FI with a card that reads, else RESCAN */
} fmt_part_t;

/**
 * @brief Point the screen at the card's task.
 * @param io the io, copied; NULL for none: no card shows
 */
void fmt_screen_set_io(const fmt_io_t *io);

/**
 * @brief The screen's table, for the router.
 * @return the table
 */
const ui_screen_t *fmt_screen(void);

/**
 * @brief SETUP > SD CARD's row that opens the screen.
 * @return the row
 */
const ui_setlist_custom_t *fmt_setup_row(void);

/** @brief Draw the screen whole at its next render. */
void fmt_screen_invalidate(void);

/**
 * @brief Where a control lies, in the body's coordinates.
 * @param part the control
 * @return its rectangle
 */
gfx_rect_t fmt_screen_part(fmt_part_t part);

#ifdef __cplusplus
}
#endif
