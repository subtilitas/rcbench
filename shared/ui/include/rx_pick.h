/**
 * @file
 * @brief The list for an output of the receiver pass-through, on OUTPUTS and
 *        on RECEIVER's MAPPING tab: which channel of the
 *        receiver it follows, REVERSE, or REMOVE.
 *
 * It opens on a tap on a PWM output in OUTPUTS' overview (protocol OFF) and
 * on a tap on an output of the MAPPING tab, one at a time on either.  The
 * title names the output; CH 1 to CH 16 sit in four rows of four, REVERSE and
 * REMOVE under them.  A press on a channel maps the output to it and keeps
 * its reverse bit; REVERSE flips the bit of a mapped output; REMOVE gives the
 * output back to the bench.  The rows take presses only while the bench is
 * SAFE and no ARM is on its way (rxp_map_locked()); else the title says why and every press closes
 * the list.  A press off the list closes it and is spent, as is a second tap
 * in its former box for RX_PICK_GUARD_MS, so a double tap reaches no cell
 * under it.  Every change is rxp_map_set(): kept in the settings and sent to
 * the IOmcu by the control task.  UI task only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_PICK_H
#define RCBENCH_RX_PICK_H

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "touch_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long a press inside the box of a list that closed is spent, ms. */
#define RX_PICK_GUARD_MS 400

/** @brief Rows of the list: CH 1 to CH 16, REVERSE and REMOVE. */
#define RX_PICK_ROWS 18u
/** @brief The row of REVERSE. */
#define RX_PICK_REVERSE 16u
/** @brief The row of REMOVE. */
#define RX_PICK_REMOVE 17u

/** @brief What a touch event did on the list. */
typedef enum {
    RX_PICK_PASS = 0, /**< no list is open: the view takes the event   */
    RX_PICK_TAKEN,    /**< the list took it                             */
    RX_PICK_WRITE,    /**< the map changed: the view repaints           */
} rx_pick_act_t;

/** @brief Closes the list and forgets the guard: the screen is reset. */
void rx_pick_reset(void);

/**
 * @brief Opens the list for bank channel @p k.
 *
 * The box goes under @p anchor where it fits inside @p bounds, else above it,
 * else against the nearer edge of @p bounds.
 *
 * @param k      The bank channel, 0 to RXP_UI_CHANNELS - 1.
 * @param index  The pin's catalogue entry, for the cell it belongs to.
 * @param anchor The cell.
 * @param bounds Where the list may stand.
 * @return true when it opened; false for a channel past the list.
 */
bool rx_pick_open(unsigned k, uint8_t index, gfx_rect_t anchor,
                  gfx_rect_t bounds);

/**
 * @brief Whether the list is open.
 * @return true while it is open.
 */
bool rx_pick_is_open(void);

/**
 * @brief The catalogue entry the list belongs to.
 * @return The entry; -1 while none is open.
 */
int rx_pick_index(void);

/** @brief Closes the list; nothing is written. */
void rx_pick_close(void);

/**
 * @brief Once a frame: runs down the guard time of a closed list's box.
 * @param dt_s Seconds since the last call.
 */
void rx_pick_tick(float dt_s);

/**
 * @brief Whether a press is spent on the box of a list closed less than
 *        RX_PICK_GUARD_MS ago.
 * @param evt The event.
 * @return true for a DOWN inside that box.
 */
bool rx_pick_spends(const touch_event_t *evt);

/** @brief Drops a press on a row: touch events were lost. */
void rx_pick_cancel(void);

/**
 * @brief A touch event while the list may be open.
 * @param evt The event.
 * @return What it did.
 */
rx_pick_act_t rx_pick_event(const touch_event_t *evt);

/**
 * @brief The list's box.
 * @return The box; empty while none is open.
 */
gfx_rect_t rx_pick_rect(void);

/**
 * @brief Row @p row of the open list.
 * @param row 0 to 15 for CH 1 to CH 16, RX_PICK_REVERSE or RX_PICK_REMOVE.
 * @return Its box; empty while none is open or past the rows.
 */
gfx_rect_t rx_pick_row(unsigned row);

/**
 * @brief Draws the open list; nothing while none is open.
 * @param c The view's canvas.
 */
void rx_pick_draw(gfx_canvas_t *c);

/**
 * @brief The count of changes of what the list draws.
 * @return The count; it grows by 1 with every change.
 */
uint32_t rx_pick_revision(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_PICK_H */
