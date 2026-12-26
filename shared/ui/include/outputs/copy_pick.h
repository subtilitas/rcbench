/**
 * @file
 * @brief OUTPUTS' channel list for a COPY S.BUS pin: which channel of the S.BUS
 *        line the pin copies, or REMOVE.
 *
 * A pin bound as COPY S.BUS carries the pulse of one of the line's channels
 * 1 to 8.  The list opens right after the pin is ticked and on a tap on a
 * ticked COPY S.BUS pin: the title names the GPIO, CH 1 to CH 8 sit in two
 * rows of four, and REMOVE under them unbinds the pin.  A channel another
 * COPY S.BUS pin copies is drawn dim and takes no press: the IOmcu refuses
 * a second copy of one channel.  A press on a channel writes the binding with
 * that channel; a press on the channel the pin has closes the list and
 * writes nothing.  A press off the list closes it and is spent.
 *
 * One list serves both views of OUTPUTS, the board view (picker_screen.c) and
 * the grid view (outputs_screen.c), as pin_take.h does.  It belongs to the
 * view that opened it and closes, writing nothing, when that view's binding
 * changes under it.  For COPY_PICK_GUARD_MS after it closes, a press inside
 * its former box is spent, so the second tap of a double tap reaches no cell
 * under it.
 *
 * UI task only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_COPY_PICK_H
#define RCBENCH_COPY_PICK_H

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "out_bind.h"
#include "touch_types.h"
#include "ui_focus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long a press inside the box of a list that closed is spent, ms. */
#define COPY_PICK_GUARD_MS 400

/** @brief Rows of the list: CH 1 to CH 8 and REMOVE. */
#define COPY_PICK_ROWS (OUTBIND_COPY_CHANNELS + 1u)

/** @brief The row of REMOVE. */
#define COPY_PICK_REMOVE OUTBIND_COPY_CHANNELS

/** @brief The view a list belongs to. */
typedef enum {
    COPY_PICK_BOARD = 0, /**< the board view, picker_screen.c */
    COPY_PICK_GRID,      /**< the grid view, outputs_screen.c */
} copy_pick_view_t;

/** @brief What a touch event did on an open list. */
typedef enum {
    COPY_PICK_PASS = 0, /**< no list is open: the view takes the event   */
    COPY_PICK_TAKEN,    /**< the list took it; nothing to write          */
    COPY_PICK_WRITE,    /**< a choice stands: write the binding returned */
} copy_pick_act_t;

/** @brief Close the list and forget the guard: the screen is reset. */
void copy_pick_reset(void);

/**
 * @brief Open the list for pin @p index of binding @p b in view @p view.
 *
 * The box goes under @p anchor where it fits inside @p bounds, else above
 * it, else against the nearer edge of @p bounds.
 *
 * @param view   The view.
 * @param b      Its binding.
 * @param index  The pin's catalogue entry; it has to be a COPY S.BUS pin.
 * @param anchor The cell or key the list belongs to.
 * @param bounds Where the list may stand.
 * @return true when it opened; false for a pin that is no COPY S.BUS pin.
 */
bool copy_pick_open(copy_pick_view_t view, const outbind_t *b, uint8_t index,
                    gfx_rect_t anchor, gfx_rect_t bounds);

/**
 * @brief Whether the list is open in view @p view.
 * @param view The view.
 * @return true while it is.
 */
bool copy_pick_open_in(copy_pick_view_t view);

/**
 * @brief The catalogue entry the list is for.
 * @return The entry, or -1 while no list is open.
 */
int copy_pick_index(void);

/** @brief Close the list without writing. */
void copy_pick_close(void);

/**
 * @brief Once a frame: runs down the time a closed list's box spends presses.
 * @param dt_s Seconds since the last call.
 */
void copy_pick_tick(float dt_s);

/**
 * @brief Whether a press is spent on the box of a list closed in view
 *        @p view less than COPY_PICK_GUARD_MS ago.
 * @param view The view the event is for.
 * @param evt  The event.
 * @return true for a DOWN inside that box.
 */
bool copy_pick_spends(copy_pick_view_t view, const touch_event_t *evt);

/** @brief Drop a press on a row: touch events were lost.  The list stays. */
void copy_pick_cancel(void);

/**
 * @brief View @p view's binding as it stands now: the list it opened closes,
 *        writing nothing, when @p b is not read, names another board or
 *        protocol, or the pin no longer copies the channel it did.
 * @param view The view.
 * @param b    Its binding.
 * @param read Whether a read confirmed it.
 */
void copy_pick_follow(copy_pick_view_t view, const outbind_t *b, bool read);

/**
 * @brief A touch event while the list may be open.
 *
 * Every press is the list's while it is open.  A release by the contact that
 * pressed a row, as a tap on the same row, acts: a free channel fills
 * @p out with @p b and that channel for the pin; REMOVE fills it with @p b
 * and the pin unbound; the channel the pin has writes nothing.  The list
 * closes on each.
 *
 * @param evt The event.
 * @param b   The view's binding as it stands.
 * @param out Takes the binding to write on COPY_PICK_WRITE.
 * @return What the event did.
 */
copy_pick_act_t copy_pick_event(const touch_event_t *evt, const outbind_t *b,
                                outbind_t *out);

/**
 * @brief The list's box.
 * @return The box, empty while no list is open.
 */
gfx_rect_t copy_pick_rect(void);

/**
 * @brief Row @p row of the open list.
 * @param row 0 to OUTBIND_COPY_CHANNELS - 1 for CH 1 to CH 8, COPY_PICK_REMOVE
 *            for REMOVE.
 * @return Its box, empty while no list is open or past the rows.
 */
gfx_rect_t copy_pick_row(unsigned row);

/**
 * @brief Draw the open list; nothing while none is open.
 * @param c The view's canvas.
 * @param b The view's binding, for the channel the pin has and the others'.
 */
void copy_pick_draw(gfx_canvas_t *c, const outbind_t *b);

/**
 * @brief The Dial's list while the list is open: the free channels and
 *        REMOVE, starting on the pin's channel.
 * @param out Takes the list.
 * @param b   The view's binding.
 * @return false while no list is open.
 */
bool copy_pick_focus(ui_focus_list_t *out, const outbind_t *b);

/**
 * @brief Bumped by every change of what the list draws; both views repaint on
 *        a change of it.
 * @return The count.
 */
uint32_t copy_pick_revision(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_COPY_PICK_H */
