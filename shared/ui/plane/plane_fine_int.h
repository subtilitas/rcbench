/**
 * @file
 * @brief FINE CENTER drawn: what its pages show, as one struct, their
 *        controls and their words.  Private to shared/ui/plane.
 *
 * The pages stand in the batch's card in place of the step's own while
 * plane_fine_view_t's page is not PLANE_FINE_NONE.  They show the struct and
 * nothing else; plane_batch_fine.c fills it from the run.
 *
 *  - ON: every output is off; what the hold switches on.
 *  - LINKAGE: the servo holds its pulse.  A person sets the linkage by hand
 *    and the rest with `-` and `+`.
 *  - WRITE: the new center goes into the servo and is read back.
 *  - CHECK: the servo holds PULSE CENTER with its new center.
 *  - OVER: the run is over, its outputs go off or are, and the port goes
 *    back.  No control: nothing holds any more.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "plane_int.h"
#include "ui_widgets.h"

/** @brief The page over the batch's card. */
typedef enum {
    PLANE_FINE_NONE = 0, /**< none: the step's own card      */
    PLANE_FINE_ON,       /**< all off, before the hold       */
    PLANE_FINE_LINKAGE,  /**< it holds, `-` and `+` move it  */
    PLANE_FINE_WRITE,    /**< it writes                      */
    PLANE_FINE_CHECK,    /**< it holds with its new center   */
    PLANE_FINE_OVER,     /**< it is over, nothing holds      */
} plane_fine_page_t;

/** @brief Why ON shows again. */
typedef enum {
    PLANE_FINE_WHY_NONE = 0, /**< it shows the first time         */
    PLANE_FINE_WHY_NO_TOUCH, /**< the time without a touch ran out */
    PLANE_FINE_WHY_PUSHED,   /**< the current switched it off     */
    PLANE_FINE_WHY_ENDED,    /**< another end: the batch's result has its
                                  reason                          */
} plane_fine_why_t;

/** @brief ON after a session of the programmer: the center in the servo. */
typedef enum {
    PLANE_FINE_HELD_SAME = 0, /**< there was none                  */
    PLANE_FINE_HELD_OLD,      /**< the one before the run          */
    PLANE_FINE_HELD_NEW,      /**< the new one                     */
    PLANE_FINE_HELD_UNKNOWN,  /**< not known                       */
} plane_fine_held_t;

/** @brief What the pages show. */
typedef struct {
    uint8_t     page;     /**< a plane_fine_page_t                       */
    uint8_t     why;      /**< ON and OVER: a plane_fine_why_t           */
    uint8_t     held;     /**< ON: a plane_fine_held_t                   */
    int8_t      us;       /**< the pulse less PULSE CENTER; CHECK: what
                               was written, us; 0 after the old center
                               went back                                 */
    uint8_t     step_us;  /**< what a tap adds, us                       */
    uint8_t     most_us;  /**< @c us at most, either way, us             */
    uint8_t     left_s;   /**< the last minute without a touch: what is
                               left of it, s; 0 before it                */
    uint8_t     power;    /**< ON and OVER: a servo_run_power_t          */
    const char *phase;    /**< WRITE: what it does; NULL for none        */
    uint8_t     at;       /**< WRITE: its step, from 1                   */
    uint8_t     of;       /**< WRITE: of how many                        */
    ui_hold_t   hold;     /**< the hold that writes, or the old center's */
} plane_fine_view_t;

/** @brief The controls of a page.
 *  @param f What shows.  @param out Receives them.
 *  @param n Entries in it.  @param max Its room.  @return Entries now. */
int pf_parts(const plane_fine_view_t *f, plane_part_t *out, int n, int max);
/** @brief A control's words.  @param id The control.
 *  @return The text; "" for another page's. */
const char *pf_label(plane_ctl_id_t id);
/** @brief What the pages show, as one number: a change repaints.
 *  @param f What shows.  @return It; 0 for no page. */
uint32_t pf_signature(const plane_fine_view_t *f);
/** @brief The card of a run that is over: SWITCHING OFF, then EVERYTHING IS
 *         OFF once it was read off, or what stays on.
 *  @param c The canvas of the body.  @param f What shows: its power, and in
 *         FINE CENTER why it is over. */
void pf_draw_over(gfx_canvas_t *c, const plane_fine_view_t *f);
/** @brief The page, in the batch's card and footer.
 *  @param c The canvas of the body.
 *  @param f What shows: the one of pb, whose hold is drawn. */
void pf_draw(gfx_canvas_t *c, const plane_fine_view_t *f);
