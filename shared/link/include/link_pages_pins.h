/**
 * @file
 * @brief The CATALOGUE, SHAPE and PADS pages (0x24, 0x25, 0x28): the board's
 *        pins, where they are and its pads that are no pins.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_PINS_H
#define RCBENCH_LINK_PAGES_PINS_H

#include <stdint.h>

/**
 * @brief The board's own pins: which GPIOs it brings out, the pad number
 * printed beside each, and what already holds the ones an output may not have.
 *
 * A board describes itself so a panel that has never heard of it can still
 * offer the right pins.  What it cannot do is make a pin safe: the
 * IOmcu reserves its own set at its own end whatever it says here, so
 * a page that lies costs a pin rather than the safety line.
 *
 * One register per pin and no count register.  A count would have to live in
 * the identity page, and lengthening that page breaks every IOmcu
 * built before it: the panel asks for LINK_ID_COUNT registers, and a device
 * whose identity page is shorter refuses the read rather than returning what
 * it has -- which would leave the link down instead of degraded.  Instead a
 * pad number of zero means there is no pin in that slot, since pads are
 * numbered from one.
 *
 * An IOmcu built before this page answers NACK with LINK_NACK_BAD_PAGE,
 * which is the panel's cue to use the catalogue compiled into it.
 */
#define LINK_CAT_PINS  32u
#define LINK_CAT_COUNT LINK_CAT_PINS  /**< registers of the catalogue page: one a pin */

/** @brief gpio in 6 bits, pad in 6, and what holds it in 4. */
#define LINK_CAT_OF(gpio, pad, hold) \
    ((uint16_t)((((unsigned)(gpio) & 0x3Fu) << 10) \
                | (((unsigned)(pad) & 0x3Fu) << 4) \
                | ((unsigned)(hold) & 0x0Fu)))
#define LINK_CAT_GPIO(r) ((uint8_t)(((r) >> 10) & 0x3Fu))  /**< the GPIO of a catalogue register: bits 15..10 */
#define LINK_CAT_PAD(r)  ((uint8_t)(((r) >> 4) & 0x3Fu))  /**< the pad number: bits 9..4 */
#define LINK_CAT_HOLD(r) ((uint8_t)((r) & 0x0Fu))  /**< what holds the pin: bits 3..0 */

/**
 * @brief What holds a pin the bench may not drive.
 *
 * A code rather than a name: a name is a string and a register is sixteen
 * bits.  The panel prints its own words for these, so a board it knows shows
 * the exact signal -- "CAN CS" rather than "CAN" -- and a board it has only
 * been told about shows the group.
 */
typedef enum {
    LINK_PIN_FREE      = 0,  /**< an output may have it                    */
    LINK_PIN_HEARTBEAT = 1,  /**< the safety line                          */
    LINK_PIN_CAN       = 2,  /**< the link to the panel                    */
    LINK_PIN_FLASH     = 3,  /**< the flash chip */
    LINK_PIN_DEBUG     = 4,  /**< a debug connection */
    LINK_PIN_SENSOR    = 5,  /**< the sensor bus */
    LINK_PIN_OTHER     = 15, /**< spoken for, and this build has no word   */
} link_pin_hold_t;

/* ------------------------------------------------------------------- shape */

/**
 * @brief Where the pins are, as opposed to which they are.
 *
 * The catalogue page names a pad and the pin on it; it does not say where
 * that pad sits.  A picture of the board is the one place a pin number has
 * to become a position, and a picture drawn from a guessed shape points at
 * the wrong pad with the same confidence as the right one -- so the board
 * says its shape rather than the panel assuming one.
 *
 * An IOmcu that does not serve this page gets no drawn board.  That is
 * a screen the operator does not get, not a bench that does not work: the
 * outputs grid offers the same pins from the catalogue alone.
 *
 * Two rows on one pitch, which is every 0.1-inch header board.  Pad 1 sits
 * at LINK_SH_CORNER and the numbers run away from it along that edge, then
 * back along the opposite one -- the DIP (dual in-line package) convention,
 * and the one the Pico form factor follows.
 *
 * Hundredths of a millimetre throughout: a register is sixteen bits, which
 * reaches 655.35mm, and 0.01mm is finer than any board is placed to.
 */
enum {
    LINK_SH_WIDTH_CMM  = 0, /**< outline, along the pad rows              */
    LINK_SH_HEIGHT_CMM = 1, /**< outline, across them                     */
    LINK_SH_LAYOUT     = 2, /**< (corner << 8) | pads in one row          */
    LINK_SH_PITCH_CMM  = 3, /**< center to center, 254 for 0.1 inch       */
    /**
     * @brief Edge to the center of the pad row, from the outline's own edge.
     *
     * A board drawing (LINK_ART_DRAWING) places its pads on the same grid.
     */
    LINK_SH_INSET_CMM  = 4,
    LINK_SH_COUNT      = 5,
};

/** @brief The LAYOUT register: @p corner in bits 15..8, @p per_side pads in bits 7..0. */
#define LINK_SH_LAYOUT_OF(corner, per_side) \
    ((uint16_t)((((unsigned)(corner) & 0xFFu) << 8) \
                | ((unsigned)(per_side) & 0xFFu)))
#define LINK_SH_CORNER(r)   ((uint8_t)(((r) >> 8) & 0xFFu))  /**< the corner of a LAYOUT register: bits 15..8 */
#define LINK_SH_PER_SIDE(r) ((uint8_t)((r) & 0xFFu))  /**< the pads in one row: bits 7..0 */

/**
 * @brief Which corner of the outline pad 1 sits at, seen with the board as
 * drawn.
 */
typedef enum {
    LINK_SH_BOTTOM_LEFT  = 0, /**< pad 1 at the bottom left */
    LINK_SH_BOTTOM_RIGHT = 1, /**< at the bottom right */
    LINK_SH_TOP_LEFT     = 2, /**< at the top left */
    LINK_SH_TOP_RIGHT    = 3, /**< at the top right */
} link_shape_corner_t;

/* -------------------------------------------------------------------- pads */

/**
 * @brief The pads that are not pins: grounds, rails, and the few that are
 * neither.
 *
 * A servo lead has three wires and the catalogue describes one of them. An
 * operator who has found where the signal goes still has to find a ground for
 * the return and a rail for the positive, and counting pads on a board to do
 * it is how a lead goes to the wrong place.
 *
 * Separate from the catalogue because they do not fit in it: a page is
 * thirty-two registers, the catalogue is one per pin an output may have, and
 * a forty-pad board has more pads than that between the two of them.
 *
 * An IOmcu that does not serve this page has its grounds and rails
 * unmarked, which is where the picker started. It is a lead placed by
 * reading the board instead of the screen, not a bench that does not work.
 */
#define LINK_PAD_SLOTS 32u
#define LINK_PAD_COUNT LINK_PAD_SLOTS  /**< registers of the pads page: one a pad */

/**
 * @brief pad in 6 bits, what it is in 2, and its rail in 8 tenths of a volt.
 */
#define LINK_PAD_OF(pad, kind, dv) \
    ((uint16_t)((((unsigned)(pad) & 0x3Fu) << 10) \
                | (((unsigned)(kind) & 0x03u) << 8) \
                | ((unsigned)(dv) & 0xFFu)))
#define LINK_PAD_NUM(r)  ((uint8_t)(((r) >> 10) & 0x3Fu))  /**< the pad number of a pad register: bits 15..10 */
#define LINK_PAD_KIND(r) ((uint8_t)(((r) >> 8) & 0x03u))  /**< what the pad is: bits 9..8 */
#define LINK_PAD_DV(r)   ((uint8_t)((r) & 0xFFu))  /**< the rail in tenths of a volt: bits 7..0 */

/**
 * @brief What a pad that is not a pin is.
 *
 * Tenths of a volt reach 25.5V, which covers every rail a logic board
 * brings to a header. Zero on a power pad means the rail is not a fixed
 * voltage -- an input like VSYS follows whatever feeds it -- and the screen
 * says so rather than printing a number that is only sometimes true.
 */
typedef enum {
    LINK_PAD_NONE   = 0, /**< no pad in this slot; the list ends here      */
    LINK_PAD_GROUND = 1, /**< 0V, and what a servo lead returns through    */
    LINK_PAD_POWER  = 2, /**< a rail, at LINK_PAD_DV tenths of a volt      */
    LINK_PAD_OTHER  = 3, /**< neither: a RUN or an enable                  */
} link_pad_kind_t;

#endif /* RCBENCH_LINK_PAGES_PINS_H */
