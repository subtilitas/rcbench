/**
 * @file
 * @brief FORMAT CARD's state and geometry, shared by fmt_screen.c (the state,
 *        the requests and the touches) and fmt_draw.c (the drawing).  Private
 *        to those two files and the host tests.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "card_fmt.h"
#include "fmt_screen.h"
#include "gfx.h"
#include "ui_cache.h"
#include "ui_layout.h"
#include "ui_press.h"
#include "ui_widgets.h"

/*
 * The body below the band, 1024 x 540px, in the two columns of BACKUP
 * (sbk_int.h).  Left, from x 16, 640px wide: the head line at y 12 in the
 * body face (12 x 24), 53 cells; up to 6 counts from y 52 at a 32px pitch,
 * the label left and the number right; the notes from y 264 in the label
 * face (10 x 20), 64 cells, 24px a line.  Right, from x 680, 328px wide: the
 * card's name at y 12, its size and format at y 48, why the hold takes no
 * press from y 92, WI-FI or RESCAN at y 264, the hold at y 336, BACK at
 * y 416.
 */
#define FMT_LX      16   /**< the left column's edge, px */
#define FMT_LW      640  /**< its width, px */
#define FMT_HEAD_Y  12   /**< the head line's top, px */
#define FMT_ROW_Y   52   /**< the first count's top, px */
#define FMT_ROW_P   32   /**< the counts' pitch, px */
#define FMT_ROWS    6    /**< the counts */
#define FMT_NOTE_Y  264  /**< the notes' top, px */
#define FMT_NOTE_P  24   /**< the notes' pitch, px */
#define FMT_NOTE_GAP 10  /**< the space between two notes, px */
#define FMT_BAR_Y   60   /**< the bar's top, px */
#define FMT_BAR_H   32   /**< its height, px */
#define FMT_SX      680  /**< the right column's edge, px */
#define FMT_SW      328  /**< its width, px */
#define FMT_NAME_Y  12   /**< the card's name's top, px */
#define FMT_SIZE_Y  48   /**< its size's top, px */
#define FMT_WHY_Y   92   /**< the hold's reason's top, px */
#define FMT_AUX_Y   264  /**< WI-FI's or RESCAN's top, px */
#define FMT_BTN_H   56   /**< its and BACK's height, px */
#define FMT_HOLD_Y  336  /**< the hold's top, px */
#define FMT_HOLD_H  64   /**< its height, px */
#define FMT_BACK_Y  416  /**< BACK's top, px */
/** @brief The body row 4px above the alert band. */
#define FMT_FLOOR   (UI_ALERT_Y - UI_BAND_H - 4)

_Static_assert(FMT_ROW_Y + FMT_ROWS * FMT_ROW_P <= FMT_NOTE_Y,
               "the notes start under the counts");
_Static_assert(FMT_AUX_Y + FMT_BTN_H < FMT_HOLD_Y
               && FMT_HOLD_Y + FMT_HOLD_H < FMT_BACK_Y
               && FMT_BACK_Y + FMT_BTN_H <= FMT_FLOOR,
               "the buttons stand apart and over the alert band");
_Static_assert(FMT_BTN_H >= UI_TAP_MIN, "each button is a tap target");

/** @brief What the screen is at. */
typedef enum {
    FMT_COUNTING = 0,  /**< the card is being read                       */
    FMT_READY,         /**< what is on it shows, the hold can be pressed */
    FMT_RUNNING,       /**< the format runs                              */
    FMT_RESULT,        /**< how it ended                                 */
} fmt_at_t;

/** @brief What a press landed on. */
enum {
    FMT_HIT_NONE = -1,  /**< nothing that takes a press */
    FMT_HIT_HOLD = 0,   /**< the hold                   */
    FMT_HIT_BACK,       /**< BACK                       */
    FMT_HIT_AUX,        /**< WI-FI or RESCAN        */
};

/** @brief The screen's state. */
typedef struct {
    fmt_io_t  io;        /**< the card's task                            */
    bool      have_io;   /**< fmt_screen_set_io() gave one               */
    fmt_at_t  at;        /**< the state                                  */
    bool      out;       /**< @c req is the card's task's                */
    bool      stale;     /**< the count under way was cancelled: its
                              answer is not shown                     */
    card_fmt_req_t req;  /**< the request and its answer                 */
    fmt_now_t now;       /**< the slot and the bench, this frame         */
    fmt_now_t shown;     /**< the card the counts are of                 */
    card_fmt_count_t count;  /**< what is on it                          */
    char      keep[SERVO_ID_SIZE]; /**< the highest servo id known       */
    uint32_t  keep_key;  /**< the card it is of                          */
    unsigned  percent;   /**< the bar                                    */
    ui_press_t press;    /**< the press, on an FMT_HIT_*                 */
    ui_hold_t hold;      /**< the hold                                   */
    ui_cache_t drawn;    /**< the picture                                */
} fmt_view_t;

/** @brief The screen's one instance, in fmt_screen.c. */
extern fmt_view_t fmt_v;

/**
 * @brief Draw the screen: whole, once per framebuffer and after each change.
 * @param c            the canvas, the body
 * @param buffer_index the framebuffer drawn into
 */
void fmt_render(gfx_canvas_t *c, int buffer_index);

/**
 * @brief Whether the button over the hold opens WI-FI; else it reads the card
 *        again.
 * @return true with a mounted card shown
 */
bool fmt_aux_wifi(void);

/**
 * @brief Whether the hold takes a press now.
 * @return true with the card counted and nothing against a format
 */
bool fmt_hold_ready(void);
