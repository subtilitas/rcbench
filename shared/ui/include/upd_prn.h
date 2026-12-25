/**
 * @file upd_prn.h
 * @brief SETUP > UPDATES > SINGLE UPDATES > WIRELESS DEVICE FIRMWARE's
 *        PRINTER FILES row: the label printer files of the release the
 *        panel runs, fetched as one signed bundle and written to the SD
 *        card (shared/prnfiles/include/prn_bundle.h).
 *
 * The row sits under the three device rows of the devices' page
 * (upd_dev.h), at body y UPD_PRN_Y: its heading and line in the left half,
 * 496px from x 16, and HOLD 2s TO FETCH PRINTER FILES, 480 x 56px, from
 * x 528.  The line names the release, or after a fetch the files written,
 * kept and failed, or why the last fetch wrote nothing, in the warning
 * colour.  While the fetch runs the hold reads DOWNLOADING 43% or CHECKING
 * THE FILES and is grey; it is grey too while another update or image is
 * on its way, and when Wi-Fi did not start with the panel.  A tap on the grey hold says why on the band.
 *
 * upd_dev.c hands this module the page's touch events, ticks and draw;
 * the application hands the row what to show (upd_prn_set()) and drains
 * its completed hold (upd_prn_take()).  The row commands nothing.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_UPD_PRN_H
#define RCBENCH_UPD_PRN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fw_image.h"
#include "gfx.h"
#include "touch_types.h"
#include "upd_dev.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The row's top on the devices' page: under the device rows. */
#define UPD_PRN_Y (UPD_DEVP_Y0 + UPD_DEV_COUNT * UPD_DEVP_PITCH)

/** @brief Where the fetch stands. */
typedef enum {
    UPD_PRN_IDLE = 0, /**< none since the panel's start */
    UPD_PRN_FETCH,    /**< the bundle downloads: percent */
    UPD_PRN_CHECK,    /**< the bundle is checked and the card written */
    UPD_PRN_DONE,     /**< the last fetch ended: written, kept, failed */
    UPD_PRN_FAILED,   /**< the last fetch wrote nothing: code and why */
} upd_prn_phase_t;

/** @brief What the row shows. */
typedef struct {
    uint8_t      phase;    /**< upd_prn_phase_t */
    uint8_t      percent;  /**< UPD_PRN_FETCH: the share, 0-100 */
    bool         other;    /**< another update or image is on its way */
    bool         no_wifi;  /**< Wi-Fi did not start with the panel: no
                                download can run */
    fw_version_t rel;      /**< the release the panel runs */
    uint8_t      written;  /**< UPD_PRN_DONE: files written */
    uint8_t      kept;     /**< UPD_PRN_DONE: files kept as the card had
                                them */
    uint8_t      failed;   /**< UPD_PRN_DONE: files the card refused */
    char         code[4];  /**< UPD_PRN_FAILED: B01-B14, or Dnn for the
                                download's wa_got_t */
    char         why[80];  /**< UPD_PRN_FAILED: the reason */
} upd_prn_view_t;

/**
 * @brief Hand the row what to show; a hold the new state no longer allows
 *        ends unfired.  A change repaints UPDATES.
 * @param v the view; NULL does nothing
 */
void upd_prn_set(const upd_prn_view_t *v);

/** @brief What the row shows, for the tests. @return the view */
const upd_prn_view_t *upd_prn_view(void);

/** @brief Whether the hold completed, once. @return true once after it */
bool upd_prn_take(void);

/** @brief Whether the hold may run now. @return false while grey */
bool upd_prn_live(void);

/**
 * @brief The band's line for the grey hold.
 * @return the text, or NULL while the hold is live
 */
const char *upd_prn_reason(void);

/** @brief What a completed hold finds, for upd_prn_refusal(). */
typedef struct {
    bool running;  /**< a fetch of the printer files runs           */
    bool wifi;     /**< Wi-Fi started with the panel                */
    bool other;    /**< another device's update runs                */
    bool card;     /**< a card is mounted                           */
    bool name;     /**< the bundle's name was formed (prnb_asset_name()) */
} upd_prn_ask_t;

/**
 * @brief The band's line for a completed hold that starts no fetch.
 * @param a what the hold finds
 * @return the first reason, in the struct's order; NULL when the fetch may
 *         start
 */
const char *upd_prn_refusal(const upd_prn_ask_t *a);

/**
 * @brief The row's line.
 * @param out takes the line
 * @param n   bytes of @p out
 * @return true when the line is a failure: the warning colour
 */
bool upd_prn_line(char *out, size_t n);

/**
 * @brief The hold's label.
 * @param out takes the label
 * @param n   bytes of @p out
 */
void upd_prn_label(char *out, size_t n);

/** @brief The hold, in UPDATES' body. @return the rectangle */
gfx_rect_t upd_prn_rect(void);

/**
 * @brief A touch event on the open devices' page.
 * @param evt   the event, body coordinates
 * @param other another control of the page holds a press: a DOWN is not
 *              taken
 * @return true when the row took it
 */
bool upd_prn_event(const touch_event_t *evt, bool other);

/** @brief Whether a press is on the hold. @return true while one is */
bool upd_prn_pressed(void);

/**
 * @brief Time passed for the hold and its flash.
 * @param dt_s the time, s
 * @return true while a fill or a flash changes the row
 */
bool upd_prn_tick(float dt_s);

/** @brief Whether the hold's flash runs. @return true while it does */
bool upd_prn_flashing(void);

/** @brief The press ends unfired. */
void upd_prn_drop(void);

/**
 * @brief Draw the row.
 * @param c canvas, UPDATES' body
 */
void upd_prn_render(gfx_canvas_t *c);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_UPD_PRN_H */
