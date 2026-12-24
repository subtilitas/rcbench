/**
 * @file
 * @brief Binding a protocol to pins.
 *
 * See out_bind.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_bind.h"

#include <stdatomic.h>
#include <stddef.h>
#include <string.h>

#include "board_fix.h"
#include "link_pages.h"
#include "out_board_rbmod.h"
#include "out_board_rsn.h"
#include "out_board_rsn9.h"
#include "out_pwm_map.h"
#include "outputs_pages.h"

/** @brief The module's header pins: 26. */
#define PICO_PIN_COUNT 26u

/**
 * @brief The header, in GPIO order.
 *
 * GP23 to GP25 and GP29 are missing because the Pico form factor does not bring
 * them out: on the module GP23 is the MODE pin of the MP28164 power converter,
 * GP24 senses VBUS, GP25 drives LED1 and GP29 senses VSYS.
 * outbind_reserved_mask() reserves every pin the catalogue leaves out, so those
 * four and every number from GP30 up are refused.  The pad numbers are the ones
 * printed on the board so an operator counting pads and an operator reading
 * GPIOs arrive at the same pin.
 *
 * The reserved six are the IOmcu's: GP3 carries the safety heartbeat
 * in from the panel, and GP8 to GP12 are the CAN (Controller Area Network)
 * controller's interrupt and its SPI (Serial Peripheral Interface) bus.
 * firmware/iomcu/include/iomcu_pins.h assigns the same pins for the drivers
 * that use them; the IOmcu reserves the union of both, so the two
 * disagreeing costs a pin rather than the safety line.
 */
static const outbind_pin_t k_pico_pins[PICO_PIN_COUNT] = {
    {  0,  1, false, OUTBIND_HOLD_NONE, NULL },
    {  1,  2, false, OUTBIND_HOLD_NONE, NULL },
    {  2,  4, false, OUTBIND_HOLD_NONE, NULL },
    {  3,  5, true,  OUTBIND_HOLD_HEARTBEAT, "heartbeat" },
    {  4,  6, false, OUTBIND_HOLD_NONE, NULL },
    {  5,  7, false, OUTBIND_HOLD_NONE, NULL },
    {  6,  9, false, OUTBIND_HOLD_NONE, NULL },
    {  7, 10, false, OUTBIND_HOLD_NONE, NULL },
    {  8, 11, true,  OUTBIND_HOLD_CAN, "CAN INT" },
    {  9, 12, true,  OUTBIND_HOLD_CAN, "CAN CS" },
    { 10, 14, true,  OUTBIND_HOLD_CAN, "CAN SCK" },
    { 11, 15, true,  OUTBIND_HOLD_CAN, "CAN MOSI" },
    { 12, 16, true,  OUTBIND_HOLD_CAN, "CAN MISO" },
    { 13, 17, false, OUTBIND_HOLD_NONE, NULL },
    { 14, 19, false, OUTBIND_HOLD_NONE, NULL },
    { 15, 20, false, OUTBIND_HOLD_NONE, NULL },
    { 16, 21, false, OUTBIND_HOLD_NONE, NULL },
    { 17, 22, false, OUTBIND_HOLD_NONE, NULL },
    { 18, 24, false, OUTBIND_HOLD_NONE, NULL },
    { 19, 25, false, OUTBIND_HOLD_NONE, NULL },
    { 20, 26, false, OUTBIND_HOLD_NONE, NULL },
    { 21, 27, false, OUTBIND_HOLD_NONE, NULL },
    { 22, 29, false, OUTBIND_HOLD_NONE, NULL },
    { 26, 31, false, OUTBIND_HOLD_NONE, NULL },
    { 27, 32, false, OUTBIND_HOLD_NONE, NULL },
    { 28, 34, false, OUTBIND_HOLD_NONE, NULL },
};

/**
 * @brief The Pico form factor: 51.00 x 21.00mm, forty pads on 2.54mm, twenty
 *        a side, pad 1 at the bottom left with the numbers running away from
 *        it.
 *
 * The outline's own numbers.  The board drawing the IOmcu serves
 * places its pads on the same grid, and the picker refuses a drawing that
 * does not (board_drawing_agrees()).
 */
static const outbind_shape_t k_pico_shape = {
    5100u, 2100u, 254u, 161u, 20u, (uint8_t)LINK_SH_BOTTOM_LEFT,
};

/**
 * @brief The pads that are not pins, in pad order.
 *
 * VSYS carries no voltage here because it does not have one: it is the input
 * rail and follows whatever feeds it, which on the bring-up module is USB
 * and on a bench could be anything. A number that is only sometimes true is
 * worse on this screen than no number.
 */
static const outbind_pad_t k_pico_pads[] = {
    {  3, LINK_PAD_GROUND, 0  },
    {  8, LINK_PAD_GROUND, 0  },
    { 13, LINK_PAD_GROUND, 0  },
    { 18, LINK_PAD_GROUND, 0  },
    { 23, LINK_PAD_GROUND, 0  },
    { 28, LINK_PAD_GROUND, 0  },
    { 30, LINK_PAD_OTHER,  0  },   /* RUN */
    { 33, LINK_PAD_GROUND, 0  },
    { 35, LINK_PAD_POWER,  33 },   /* VREF, the ADC reference */
    { 36, LINK_PAD_POWER,  33 },   /* 3V3 */
    { 37, LINK_PAD_OTHER,  0  },   /* 3V3_EN */
    { 38, LINK_PAD_GROUND, 0  },
    { 39, LINK_PAD_POWER,  0  },   /* VSYS: an input, not a fixed rail */
    { 40, LINK_PAD_POWER,  50 },   /* VBUS */
};

/**
 * @brief Every board this build knows.
 *
 * A new one appends a row here and a catalogue above it or in a file of its
 * own (out_board_rbmod.c); nothing else in this file is per-board.  The
 * carrier holds the same module, so it has the module's outline and pads.
 */
static const outbind_board_t k_boards[] = {
    { OUTBIND_BOARD_PICO_HEADER, "RP2350-CAN", k_pico_pins, PICO_PIN_COUNT,
      false, &k_pico_shape, k_pico_pads,
      (uint8_t)(sizeof(k_pico_pads) / sizeof(k_pico_pads[0])), NULL },
    { OUTBIND_BOARD_RBMOD, "RBMOD", outbind_rbmod_pins,
      OUTBIND_RBMOD_PIN_COUNT, true, &k_pico_shape, k_pico_pads,
      (uint8_t)(sizeof(k_pico_pads) / sizeof(k_pico_pads[0])),
      &outbind_rbmod_roles },
    /* Pads on 4 edges: no two-row shape and no pad list (out_board_rsn.c). */
    { OUTBIND_BOARD_RSN, "RSN", outbind_rsn_pins, OUTBIND_RSN_PIN_COUNT, true,
      NULL, NULL, 0u, &outbind_rsn_roles },
    /* An RP2354B on the carrier: no header shape either (out_board_rsn9.c). */
    { OUTBIND_BOARD_RSN9, "RSN9", outbind_rsn9_pins, OUTBIND_RSN9_PIN_COUNT,
      true, NULL, NULL, 0u, &outbind_rsn9_roles },
};

_Static_assert(OUTBIND_RBMOD_PIN_COUNT <= OUTBIND_PINS,
               "the carrier's catalogue fits OUTBIND_PINS");
_Static_assert(OUTBIND_RSN_PIN_COUNT <= OUTBIND_PINS
                   && OUTBIND_RSN_PIN_COUNT <= LINK_CAT_PINS,
               "the node's catalogue fits OUTBIND_PINS and the page");
_Static_assert(OUTBIND_RSN9_PIN_COUNT <= OUTBIND_PINS
                   && OUTBIND_RSN9_PIN_COUNT <= LINK_CAT_PINS,
               "the rsn9 catalogue fits OUTBIND_PINS and the page");

/**
 * @brief One board learned over the link, for an IOmcu this build ships no
 *        catalogue for.
 *
 * The name is formatted rather than carried: a name is a string and the page is
 * registers, and the identity is what the operator needs to match against the
 * board in front of them.
 */
typedef struct {
    outbind_pin_t   pins[LINK_CAT_PINS];  /**< the pins board.pins points at */
    outbind_pad_t   pads[LINK_PAD_SLOTS]; /**< the pads board.pads points at */
    outbind_shape_t shape;                /**< the shape board.shape points at */
    char            name[16];             /**< the name board.name points at */
    outbind_board_t board;                /**< the board as outbind_board() returns it */
    bool            have;                 /**< board holds a learned board */
} learned_t;

/**
 * @brief The board learned last.
 *
 * Written by outbind_learn_board(), outbind_learn_shape(),
 * outbind_learn_pads() and outbind_forget_learned(); the panel calls them
 * from the control task (panel_poll.c).  Read by outbind_board(), which the
 * control task and the screens (shared/ui/picker_screen.c,
 * outputs_view.c, picker_geometry.c) call.  No lock or atomic guards it.
 */
static learned_t s_learn;

const outbind_board_t *outbind_board(uint16_t id)
{
    for (unsigned i = 0; i < sizeof(k_boards) / sizeof(k_boards[0]); ++i) {
        if (k_boards[i].id == id) {
            return &k_boards[i];
        }
    }
    /* Only after the table: a board this build describes uses its own
     * description, whatever the wire says about it. */
    if (s_learn.have && id != (uint16_t)OUTBIND_BOARD_UNKNOWN
        && s_learn.board.id == id) {
        return &s_learn.board;
    }
    return NULL;                 /* including OUTBIND_BOARD_UNKNOWN */
}

const outbind_roles_t *outbind_roles(uint16_t id)
{
    const outbind_board_t *b = outbind_board(id);
    return (b != NULL) ? b->roles : NULL;
}

uint8_t outbind_out_count(const outbind_roles_t *r)
{
    uint8_t n = 0u;
    while (r != NULL && n < OUTBIND_FIXED_OUTS
           && r->out[n] != OUTBIND_NO_GPIO) {
        ++n;
    }
    return n;
}

/**
 * @brief The kind of holder a catalogue page's code stands for.  A code this
 *        build has no kind for is a pin in use.
 *
 * @param hold  The code from the page, any but LINK_PIN_FREE.
 * @return      The kind.
 */
static outbind_holder_t hold_kind(uint8_t hold)
{
    switch (hold) {
    case LINK_PIN_HEARTBEAT: return OUTBIND_HOLD_HEARTBEAT;
    case LINK_PIN_CAN:       return OUTBIND_HOLD_CAN;
    case LINK_PIN_FLASH:     return OUTBIND_HOLD_FLASH;
    case LINK_PIN_DEBUG:     return OUTBIND_HOLD_DEBUG;
    case LINK_PIN_SENSOR:    return OUTBIND_HOLD_SENSOR;
    default:                 return OUTBIND_HOLD_IN_USE;
    }
}

/**
 * @brief The catalogue page's code for a held pin's kind of holder.  The
 *        page has no name for a signal: a named one reads LINK_PIN_OTHER.
 *
 * @param holder  The kind.
 * @return        The code, never LINK_PIN_FREE.
 */
static uint8_t hold_code(outbind_holder_t holder)
{
    switch (holder) {
    case OUTBIND_HOLD_HEARTBEAT: return (uint8_t)LINK_PIN_HEARTBEAT;
    case OUTBIND_HOLD_CAN:       return (uint8_t)LINK_PIN_CAN;
    case OUTBIND_HOLD_FLASH:     return (uint8_t)LINK_PIN_FLASH;
    case OUTBIND_HOLD_DEBUG:     return (uint8_t)LINK_PIN_DEBUG;
    case OUTBIND_HOLD_SENSOR:    return (uint8_t)LINK_PIN_SENSOR;
    case OUTBIND_HOLD_NONE:
    case OUTBIND_HOLD_NAMED:
    case OUTBIND_HOLD_IN_USE:
        break;
    }
    return (uint8_t)LINK_PIN_OTHER;
}

/**
 * @brief The words for what the wire can only number, for held_by.  The
 *        screens show outputs_holder_name(), in the language showing.
 *
 * @param hold  A LINK_PIN_* value from the catalogue page.
 * @return      The word for @p hold, or "in use" for any other value.
 */
static const char *hold_name(uint8_t hold)
{
    switch (hold) {
    case LINK_PIN_HEARTBEAT: return "heartbeat";
    case LINK_PIN_CAN:       return "CAN";
    case LINK_PIN_FLASH:     return "flash";
    case LINK_PIN_DEBUG:     return "debug";
    case LINK_PIN_SENSOR:    return "sensor";
    default:                 return "in use";
    }
}

void outbind_board_to_regs(const outbind_board_t *board, uint16_t *regs)
{
    if (regs == NULL) {
        return;
    }
    /* Cleared first, so a slot past the board's pins carries pad 0 and says
     * there is no pin there. */
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) {
        regs[i] = 0u;
    }
    if (board == NULL) {
        return;
    }
    for (uint8_t i = 0; i < board->count && i < LINK_CAT_PINS; ++i) {
        /*
         * The group, not the signal.  "CAN CS" and "CAN MOSI" are both the
         * link to the panel as far as an operator choosing an output pin is
         * concerned, and the wire has four bits.
         */
        uint8_t hold = LINK_PIN_FREE;
        if (board->pins[i].reserved) {
            hold = hold_code((outbind_holder_t)board->pins[i].holder);
        }
        regs[i] = LINK_CAT_OF(board->pins[i].gpio, board->pins[i].pad, hold);
    }
}

bool outbind_learn_board(uint16_t id, const uint16_t *regs)
{
    if (regs == NULL || id == (uint16_t)OUTBIND_BOARD_UNKNOWN) {
        return false;
    }
    /* A board the table describes is not the wire's to redescribe. */
    for (unsigned i = 0; i < sizeof(k_boards) / sizeof(k_boards[0]); ++i) {
        if (k_boards[i].id == id) {
            return false;
        }
    }

    /*
     * Read twice: once to decide, once to keep.
     *
     * The pins live in a static slot, so writing as it parsed would leave a
     * board that failed half way over the one already learned -- and the
     * failure returns false while outbind_board() goes on answering with a
     * count from the old board and pins from two.  Nothing is written until
     * the whole page is known to be a board.
     */
    uint8_t n = 0u;
    int16_t last = -1;
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) {
        const uint8_t pad = LINK_CAT_PAD(regs[i]);
        if (pad == 0u) {
            break;              /* no pin in this slot, and none after it */
        }
        /*
         * No range check on the GPIO: the field is six bits and OUT_MAX_PIN
         * is 63, so the page cannot name a pin that is not one.  A guard
         * here would be a branch no page can take.
         */
        const uint8_t gpio = LINK_CAT_GPIO(regs[i]);
        if ((int16_t)gpio <= last) {
            return false;       /* out of order, or the same pin twice */
        }
        last = (int16_t)gpio;
        ++n;
    }
    if (n == 0u) {
        return false;           /* a board that brings out nothing is not one */
    }

    /* Decided.  From here nothing can refuse it, so the slot is safe to
     * overwrite. */
    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t hold = LINK_CAT_HOLD(regs[i]);
        s_learn.pins[i].gpio     = LINK_CAT_GPIO(regs[i]);
        s_learn.pins[i].pad      = LINK_CAT_PAD(regs[i]);
        s_learn.pins[i].reserved = (hold != LINK_PIN_FREE);
        s_learn.pins[i].holder   = (uint8_t)((hold != LINK_PIN_FREE)
                                         ? hold_kind(hold)
                                         : OUTBIND_HOLD_NONE);
        s_learn.pins[i].held_by  = (hold != LINK_PIN_FREE)
                                         ? hold_name(hold) : NULL;
    }

    /*
     * Formatted by hand rather than with snprintf().  out_bind.c is linked
     * into the IOmcu too, and it has no other reason to pull in the
     * printf machinery for a name only the panel ever draws.
     */
    {
        static const char k_pre[] = "BOARD ";
        unsigned at = sizeof(k_pre) - 1u;
        for (unsigned i = 0; i < at; ++i) { s_learn.name[i] = k_pre[i]; }
        char digits[6];
        unsigned d = 0u, v = id;
        do { digits[d++] = (char)('0' + (v % 10u)); v /= 10u; } while (v != 0u);
        while (d > 0u) { s_learn.name[at++] = digits[--d]; }
        s_learn.name[at] = '\0';
    }
    s_learn.board.id    = id;
    s_learn.board.name  = s_learn.name;
    s_learn.board.pins  = s_learn.pins;
    s_learn.board.count = n;
    /*
     * Never soldered.  `fixed` says the outputs are wired and the screen may
     * only show them, and nothing on the wire says that yet; assuming it
     * would make a board that describes itself unusable rather than usable.
     */
    s_learn.board.fixed = false;
    s_learn.board.roles = NULL;
    /*
     * A shape belongs to the board it came with.  Learning a board drops it,
     * so a new IOmcu is not drawn with the last one's outline while
     * its own shape page has yet to be read.
     */
    s_learn.board.shape     = NULL;
    s_learn.board.pads      = NULL;
    s_learn.board.pad_count = 0u;
    s_learn.have            = true;
    return true;
}

const outbind_pad_t *outbind_pads(uint16_t board)
{
    const outbind_board_t *b = outbind_board(board);
    return (b != NULL) ? b->pads : NULL;
}

uint8_t outbind_pad_count(uint16_t board)
{
    const outbind_board_t *b = outbind_board(board);
    return (b != NULL) ? b->pad_count : 0u;
}

void outbind_pads_to_regs(const outbind_board_t *board, uint16_t *regs)
{
    if (regs == NULL) {
        return;
    }
    for (unsigned i = 0; i < LINK_PAD_COUNT; ++i) {
        regs[i] = 0u;
    }
    if (board == NULL || board->pads == NULL) {
        return;
    }
    for (uint8_t i = 0; i < board->pad_count && i < LINK_PAD_SLOTS; ++i) {
        regs[i] = LINK_PAD_OF(board->pads[i].pad, board->pads[i].kind,
                              board->pads[i].decivolts);
    }
}

bool outbind_learn_pads(uint16_t id, const uint16_t *regs)
{
    if (regs == NULL || !s_learn.have || s_learn.board.id != id) {
        return false;      /* pads for a board that is not the one here */
    }

    /*
     * Decided before anything is written, as the catalogue is: the pads live
     * in a static slot, and a list refused half way would leave half of
     * itself over the board already there.
     */
    uint8_t n = 0u;
    int16_t last = -1;
    for (unsigned i = 0; i < LINK_PAD_COUNT; ++i) {
        const uint8_t kind = LINK_PAD_KIND(regs[i]);
        if (kind == (uint8_t)LINK_PAD_NONE) {
            break;         /* no pad in this slot, and none after it */
        }
        const uint8_t pad = LINK_PAD_NUM(regs[i]);
        if (pad == 0u || (int16_t)pad <= last) {
            return false;  /* pads are numbered from one, and in order */
        }
        /*
         * And a pad the catalogue calls a pin is not also a ground. One pad
         * cannot be both, and a page saying so is describing something other
         * than this board.
         */
        for (uint8_t k = 0; k < s_learn.board.count; ++k) {
            if (s_learn.pins[k].pad == pad) {
                return false;
            }
        }
        last = (int16_t)pad;
        ++n;
    }
    if (n == 0u) {
        return false;
    }

    for (uint8_t i = 0; i < n; ++i) {
        s_learn.pads[i].pad       = LINK_PAD_NUM(regs[i]);
        s_learn.pads[i].kind      = LINK_PAD_KIND(regs[i]);
        s_learn.pads[i].decivolts = LINK_PAD_DV(regs[i]);
    }
    s_learn.board.pads      = s_learn.pads;
    s_learn.board.pad_count = n;
    return true;
}

void outbind_shape_to_regs(const outbind_board_t *board, uint16_t *regs)
{
    if (regs == NULL) {
        return;
    }
    for (unsigned i = 0; i < LINK_SH_COUNT; ++i) {
        regs[i] = 0u;
    }
    if (board == NULL || board->shape == NULL) {
        return;             /* a board with no shape says so with zeroes */
    }
    const outbind_shape_t *sh = board->shape;
    regs[LINK_SH_WIDTH_CMM]  = sh->width_cmm;
    regs[LINK_SH_HEIGHT_CMM] = sh->height_cmm;
    regs[LINK_SH_LAYOUT]     = LINK_SH_LAYOUT_OF(sh->corner, sh->per_side);
    regs[LINK_SH_PITCH_CMM]  = sh->pitch_cmm;
    regs[LINK_SH_INSET_CMM]  = sh->inset_cmm;
}

bool outbind_learn_shape(uint16_t id, const uint16_t *regs)
{
    if (regs == NULL || !s_learn.have || s_learn.board.id != id) {
        return false;       /* a shape for a board that is not the one here */
    }
    outbind_shape_t sh;
    sh.width_cmm  = regs[LINK_SH_WIDTH_CMM];
    sh.height_cmm = regs[LINK_SH_HEIGHT_CMM];
    sh.pitch_cmm  = regs[LINK_SH_PITCH_CMM];
    sh.inset_cmm  = regs[LINK_SH_INSET_CMM];
    sh.per_side   = LINK_SH_PER_SIDE(regs[LINK_SH_LAYOUT]);
    sh.corner     = LINK_SH_CORNER(regs[LINK_SH_LAYOUT]);

    if (sh.per_side == 0u || sh.pitch_cmm == 0u
        || sh.corner > (uint8_t)LINK_SH_TOP_RIGHT) {
        return false;
    }
    /* The row has to fit the outline it claims, and the two rows have to fit
     * across it. */
    if ((uint32_t)(sh.per_side - 1u) * sh.pitch_cmm > sh.width_cmm
        || (uint32_t)sh.inset_cmm * 2u >= sh.height_cmm) {
        return false;
    }
    /*
     * And it has to place every pad the catalogue named.  The two pages
     * describe one board; a pad with nowhere to sit would be drawn off the
     * outline, which is the failure a drawn board exists to avoid.
     */
    const unsigned pads = (unsigned)sh.per_side * 2u;
    for (uint8_t i = 0; i < s_learn.board.count; ++i) {
        if (s_learn.pins[i].pad == 0u || s_learn.pins[i].pad > pads) {
            return false;
        }
    }

    s_learn.shape = sh;
    s_learn.board.shape = &s_learn.shape;
    return true;
}

bool outbind_pad_xy(const outbind_shape_t *shape, uint8_t pad,
                    uint16_t *x_cmm, uint16_t *y_cmm)
{
    if (shape == NULL || x_cmm == NULL || y_cmm == NULL
        || shape->per_side == 0u || pad == 0u
        || pad > (unsigned)shape->per_side * 2u) {
        return false;
    }
    /*
     * The row pad 1 is in, then the other one coming back: pads run away
     * from their corner along one edge and return along the opposite edge,
     * so the second row's numbers ascend in the direction the first row's
     * descend.
     */
    const uint8_t idx = (uint8_t)(pad - 1u);
    const bool    far = (idx >= shape->per_side);
    const uint8_t in_row = far ? (uint8_t)(idx - shape->per_side) : idx;
    uint8_t along = far ? (uint8_t)(shape->per_side - 1u - in_row) : in_row;

    /*
     * A corner on the right numbers the row the other way, which is a step
     * along the row and not a mirror across the outline.  Mirroring would
     * put the pads at width - x, and the centering leaves an odd half
     * millimetre on one side when (width - span) is odd -- so the whole row
     * would shift by that much rather than simply reverse.
     */
    if (shape->corner == (uint8_t)LINK_SH_BOTTOM_RIGHT
        || shape->corner == (uint8_t)LINK_SH_TOP_RIGHT) {
        along = (uint8_t)(shape->per_side - 1u - along);
    }

    /* Centered, so the margin either end of a row is the same. */
    const uint32_t span = (uint32_t)(shape->per_side - 1u) * shape->pitch_cmm;
    const uint32_t lead = ((uint32_t)shape->width_cmm - span) / 2u;
    const uint32_t x = lead + (uint32_t)along * shape->pitch_cmm;

    /* Pad 1's own row sits at its corner's edge; the other row opposite. */
    const bool starts_top = (shape->corner == (uint8_t)LINK_SH_TOP_LEFT
                             || shape->corner == (uint8_t)LINK_SH_TOP_RIGHT);
    const bool on_top = far ? !starts_top : starts_top;
    const uint32_t y = on_top ? shape->inset_cmm
                              : ((uint32_t)shape->height_cmm
                                 - shape->inset_cmm);

    *x_cmm = (uint16_t)x;
    *y_cmm = (uint16_t)y;
    return true;
}

void outbind_forget_learned(void)
{
    s_learn.have            = false;
    s_learn.board.shape     = NULL;
    s_learn.board.pads      = NULL;
    s_learn.board.pad_count = 0u;
}

uint8_t outbind_board_count(void)
{
    return (uint8_t)(sizeof(k_boards) / sizeof(k_boards[0]));
}

const outbind_board_t *outbind_board_at(uint8_t index)
{
    return (index < outbind_board_count()) ? &k_boards[index] : NULL;
}

/**
 * @brief Which bits of a selection can mean anything on this board.
 *
 * @param bd  The board, or NULL.
 * @return    One bit per catalogue entry, from bit 0. 0 for NULL, all 32 bits
 *            for a catalogue of 32 or more entries.
 */
static uint32_t board_mask(const outbind_board_t *bd)
{
    if (bd == NULL) {
        return 0u;
    }
    return (bd->count >= 32u) ? ~(uint32_t)0u
                              : (((uint32_t)1u << bd->count) - 1u);
}

/**
 * @brief Whether a protocol may hold catalogue pin @p i of @p bd: on a board
 *        with roles one of its servo outputs, else any pin not reserved.
 *
 * @param bd  The board. Not NULL.
 * @param i   Catalogue index, below the board's count.
 * @return    true when a protocol may hold the pin.
 */
static bool bindable(const outbind_board_t *bd, uint8_t i)
{
    if (bd->roles != NULL) {
        return board_fix_out_index(bd->roles, bd->pins[i].gpio) >= 0;
    }
    return !bd->pins[i].reserved;
}

uint8_t outbind_cell_count(uint16_t board)
{
    const outbind_board_t *bd = outbind_board(board);
    if (bd == NULL) {
        return 0u;
    }
    return (bd->roles != NULL) ? outbind_out_count(bd->roles) : bd->count;
}

uint8_t outbind_cell_index(uint16_t board, uint8_t cell)
{
    const outbind_board_t *bd = outbind_board(board);
    if (bd == NULL) {
        return 0u;
    }
    if (bd->roles == NULL) {
        return (cell < bd->count) ? cell : bd->count;
    }
    if (cell >= outbind_out_count(bd->roles)) {
        return bd->count;
    }
    return outbind_index_of(board, bd->roles->out[cell]);
}

bool outbind_pin_selectable(const outbind_board_t *board, uint8_t index)
{
    if (board == NULL || index >= board->count) {
        return false;
    }
    /* Soldered with no roles: there is nothing here to choose.  With roles,
     * the servo outputs take a protocol and nothing else does. */
    if (board->fixed && board->roles == NULL) {
        return false;
    }
    return bindable(board, index);
}

const outbind_pin_t *outbind_pins(uint16_t board)
{
    const outbind_board_t *b = outbind_board(board);
    return (b != NULL) ? b->pins : NULL;
}

uint8_t outbind_pin_count(uint16_t board)
{
    const outbind_board_t *b = outbind_board(board);
    return (b != NULL) ? b->count : 0u;
}

uint8_t outbind_index_of(uint16_t board, uint8_t gpio)
{
    const outbind_board_t *b = outbind_board(board);
    if (b == NULL) {
        return 0u;               /* no catalogue, so no index into one */
    }
    for (uint8_t i = 0; i < b->count; ++i) {
        if (b->pins[i].gpio == gpio) {
            return i;
        }
    }
    return b->count;
}

uint64_t outbind_reserved_mask(uint16_t board)
{
    const outbind_board_t *b = outbind_board(board);
    if (b == NULL) {
        /* A build that cannot say which pins are safe hands none of them
         * out.  Refusing everything is the failure that shows; reserving
         * nothing is the one that drives the heartbeat line. */
        return ~(uint64_t)0u;
    }
    /*
     * Start from every pin and give back the ones the catalogue lists as
     * free.  What is left is the reserved pins, the pins the board uses
     * without bringing them out (GP23, GP24, GP25 and GP29 on the RP2350-CAN)
     * and every number the part does not have.  The mask does not depend on
     * the SDK's board file, so a build for an RP2350B refuses GP30 and up on
     * the module too.
     */
    uint64_t m = ~(uint64_t)0u;
    for (uint8_t i = 0; i < b->count; ++i) {
        if (!b->pins[i].reserved) {
            m &= ~((uint64_t)1u << b->pins[i].gpio);
        }
    }
    return m;
}

/* ------------------------------------------------------------- protocols */

/**
 * @brief PWM runs at 50Hz, which every analogue and digital servo takes.
 *
 * PPM runs at 40Hz because eight channels do not fit in a 50Hz frame.  A
 * channel is at most OUT_CEILING_US (2500us), and the frame also carries
 * the mark and a sync gap of at least PPM_SYNC_MIN_US, so eight of them need
 * 8 x 2500 + 300 + 3000 = 23,300us and 50Hz gives 20,000.  The IOmcu
 * refuses the bind and leaves the slot unbound, having acknowledged the page
 * that asked for it, so the screen shows a binding the bench does not have.
 * 40Hz gives 25,000us and binds.
 *
 * The DShot rates are bit rates and the two bidirectional entries are the
 * same wire asking for telemetry back.
 *
 * SERVO PWM and MOTOR PWM are the same signal at the same rate and differ
 * only in what the channel is for.  A servo centers when nothing commands
 * it; a motor stops.  Nothing in the pulse says which is on the pin, so the
 * two are separate entries and the operator picks the one that is wired.
 */
static const outbind_proto_t k_protos[OUTBIND_PROTOS] = {
    { "OFF",            OUT_DRIVER_NONE,        0,   0, 0, OUT_ROLE_SURFACE  },
    { "SERVO PWM",      OUT_DRIVER_PWM,        50,   8, 1, OUT_ROLE_SURFACE  },
    { "MOTOR PWM",      OUT_DRIVER_PWM,        50,   8, 1, OUT_ROLE_THROTTLE },
    { "PPM",            OUT_DRIVER_PPM,        40,   1, 8, OUT_ROLE_SURFACE  },
    { "DSHOT300",       OUT_DRIVER_DSHOT,     300,   8, 1, OUT_ROLE_THROTTLE },
    { "DSHOT600",       OUT_DRIVER_DSHOT,     600,   8, 1, OUT_ROLE_THROTTLE },
    { "DSHOT300 BIDIR", OUT_DRIVER_DSHOT_BIDIR, 300, 8, 1, OUT_ROLE_THROTTLE },
    { "DSHOT600 BIDIR", OUT_DRIVER_DSHOT_BIDIR, 600, 8, 1, OUT_ROLE_THROTTLE },
    /* S.BUS: one pin renders the bank's channels 1 to 8 as S.BUS channels 1
     * to 8, like PPM.  The frame period is the rate: 14000us at 71Hz, 7000us
     * at 143Hz. */
    { "S.BUS",          OUT_DRIVER_SBUS,       71,   1, 8, OUT_ROLE_SURFACE  },
    { "S.BUS FAST",     OUT_DRIVER_SBUS,      143,   1, 8, OUT_ROLE_SURFACE  },
    /* COPY S.BUS: a PWM pin that carries one channel of the S.BUS line.  It
     * renders no channel of its own: its slot lies inside the S.BUS slot's
     * run (outbind_to_slots()).  One S.BUS slot and up to 7 copies fill the
     * page's 8 slots. */
    { "COPY S.BUS",     OUT_DRIVER_PWM,        50,   7, 0, OUT_ROLE_SURFACE  },
};

_Static_assert(OUTBIND_PROTO_SBUS + 2u == OUTBIND_PROTO_COPY
                   && OUTBIND_PROTO_COPY + 1u == OUTBIND_PROTOS,
               "the S.BUS entries and COPY S.BUS end the table");

const outbind_proto_t *outbind_protos(void) { return k_protos; }

/**
 * @brief Whether the IOmcu reports S.BUS output; false until it does.
 *
 * Written by outbind_set_sbus(), which sbus_link.c calls on the control
 * task; read by outbind_proto_offered() and outbind_list_cols().  Atomic.
 */
static atomic_bool s_sbus_offered;

void outbind_set_sbus(bool offered)
{
    atomic_store(&s_sbus_offered, offered);
}

bool outbind_proto_offered(uint8_t proto)
{
    if (proto >= OUTBIND_PROTOS) {
        return false;
    }
    return proto < OUTBIND_PROTO_SBUS || atomic_load(&s_sbus_offered);
}

uint8_t outbind_list_cols(void)
{
    return atomic_load(&s_sbus_offered) ? 2u : 1u;
}

/* --------------------------------------------------------- the selection */

void outbind_init(outbind_t *b)
{
    if (b == NULL) {
        return;
    }
    b->board = (uint16_t)OUTBIND_BOARD_UNKNOWN;
    b->proto = 0u;      /* OFF: nothing drives until somebody says so */
    for (uint8_t g = 0; g < OUTBIND_PROTOS; ++g) {
        b->pins[g] = 0u;
    }
    memset(b->copy_ch, 0, sizeof(b->copy_ch));
}

void outbind_set_board(outbind_t *b, uint16_t board)
{
    if (b == NULL || b->board == board) {
        return;
    }
    b->board = board;
    /* A pin index belongs to one catalogue.  Keeping the selection across a
     * change of board would bind whatever sits at that index on the board
     * that is actually connected -- and that is true of every protocol's
     * set, not only the one being edited. */
    for (uint8_t g = 0; g < OUTBIND_PROTOS; ++g) {
        b->pins[g] = 0u;
    }
    memset(b->copy_ch, 0, sizeof(b->copy_ch));
    b->proto = 0u;
}

/**
 * @brief How many bits are set in one protocol's pin set.
 *
 * @param pins   The pin set, one bit per catalogue index.
 * @param width  How many low bits to count, 0 to 32.
 * @return       The number of set bits among the first @p width.
 */
static uint8_t count_pins(uint32_t pins, uint8_t width)
{
    uint8_t n = 0u;
    for (uint8_t i = 0; i < width; ++i) {
        if ((pins & ((uint32_t)1u << i)) != 0u) {
            ++n;
        }
    }
    return n;
}

/**
 * @brief What a protocol may take: its own cap, and never more slots than the
 *        page has.
 *
 * @param p  The protocol entry.
 * @return   The lower of @p p's max_pins and LINK_OUT_SLOTS, the slots of
 *           the OUTPUTS page the binding model fills.
 */
static uint8_t cap_of(const outbind_proto_t *p)
{
    return (p->max_pins < LINK_OUT_SLOTS) ? p->max_pins
                                          : (uint8_t)LINK_OUT_SLOTS;
}

uint8_t outbind_chosen(const outbind_t *b)
{
    if (b == NULL) {
        return 0u;
    }
    const uint8_t proto = (b->proto < OUTBIND_PROTOS) ? b->proto : 0u;
    return count_pins(b->pins[proto], outbind_pin_count(b->board));
}

uint8_t outbind_wire_proto(const outbind_t *b)
{
    if (b == NULL) {
        return 0u;
    }
    for (uint8_t g = 1; g < OUTBIND_PROTOS; ++g) {
        if (b->pins[g] != 0u) {
            return g;
        }
    }
    return 0u;
}

uint8_t outbind_chosen_total(const outbind_t *b)
{
    if (b == NULL) {
        return 0u;
    }
    const uint8_t cnt = outbind_pin_count(b->board);
    uint8_t n = 0u;
    for (uint8_t g = 1; g < OUTBIND_PROTOS; ++g) {
        n = (uint8_t)(n + count_pins(b->pins[g], cnt));
    }
    return n;
}

uint8_t outbind_channels_used(const outbind_t *b)
{
    if (b == NULL) {
        return 0u;
    }
    const uint8_t cnt = outbind_pin_count(b->board);
    unsigned n = 0u;
    for (uint8_t g = 1; g < OUTBIND_PROTOS; ++g) {
        n += (unsigned)count_pins(b->pins[g], cnt) * k_protos[g].channels;
    }
    return (uint8_t)((n > 0xFFu) ? 0xFFu : n);
}

uint8_t outbind_group_of(const outbind_t *b, uint8_t index)
{
    if (b == NULL || index >= outbind_pin_count(b->board)) {
        return 0u;
    }
    const uint32_t bit = (uint32_t)1u << index;
    for (uint8_t g = 1; g < OUTBIND_PROTOS; ++g) {
        if ((b->pins[g] & bit) != 0u) {
            return g;
        }
    }
    return 0u;
}

void outbind_trim(outbind_t *b)
{
    if (b == NULL) {
        return;
    }
    const outbind_board_t *bd = outbind_board(b->board);
    if (b->proto >= OUTBIND_PROTOS) {
        b->proto = 0u;
    }
    b->pins[0] = 0u;         /* OFF holds nothing, whatever arrived saying so */
    if (bd == NULL) {
        /* No catalogue to read the bits against, so none of them mean a pin. */
        for (uint8_t g = 0; g < OUTBIND_PROTOS; ++g) {
            b->pins[g] = 0u;
        }
        memset(b->copy_ch, 0, sizeof(b->copy_ch));
        return;
    }
    /*
     * Anything above the board's own width first.  The walk below only covers
     * that width, so a stray high bit would survive every trim and leave
     * outbind_chosen() and the mask disagreeing about what is selected.
     */
    const uint32_t mask = board_mask(bd);
    uint32_t taken = 0u;
    for (uint8_t g = 1; g < OUTBIND_PROTOS; ++g) {
        b->pins[g] &= mask;
        const uint8_t cap = cap_of(&k_protos[g]);
        uint8_t kept = 0u;
        for (uint8_t i = 0; i < bd->count; ++i) {
            const uint32_t bit = (uint32_t)1u << i;
            if ((b->pins[g] & bit) == 0u) {
                continue;
            }
            /*
             * One pin, one protocol.  A pin claimed twice is a page or a
             * restored struct that cannot be rendered, and the lower-numbered
             * protocol keeps it so the result does not depend on walk order.
             */
            if (kept < cap && bindable(bd, i) && (taken & bit) == 0u) {
                ++kept;
                taken |= bit;
            } else {
                b->pins[g] &= ~bit;
            }
        }
    }

    /*
     * Then the page's own budgets, walked exactly as outbind_to_slots()
     * fills it -- pin order across every protocol, stopping at the first pin
     * there is no room for.  A pin left ticked past that point is one the
     * screen offers and the page never carries, which is the failure the far
     * end cannot report: nothing refuses it, it simply does not drive.
     */
    uint8_t slot = 0u, channel = 0u;
    bool room = true;
    const uint8_t cells = outbind_cell_count(b->board);
    for (uint8_t c = 0; c < cells; ++c) {
        const uint8_t i = outbind_cell_index(b->board, c);
        if (i >= bd->count) {
            continue;
        }
        const uint32_t bit = (uint32_t)1u << i;
        uint8_t g = 0u;
        for (uint8_t k = 1; k < OUTBIND_PROTOS; ++k) {
            if ((b->pins[k] & bit) != 0u) {
                g = k;
                break;
            }
        }
        if (g == 0u) {
            continue;
        }
        const uint8_t ch = k_protos[g].channels;
        if (room && slot < LINK_OUT_SLOTS
            && (unsigned)channel + ch <= LINK_OUT_CHANNELS) {
            channel = (uint8_t)(channel + ch);
            ++slot;
        } else {
            /* outbind_to_slots() stops at this pin rather than skipping it, so
             * nothing beyond it is written either. */
            room = false;
            b->pins[g] &= ~bit;
        }
    }
    /* The copies' channels last: a pin dropped above takes its channel with
     * it, and a copy without an S.BUS pin goes. */
    outbind_copy_settle(b);
    if (b->proto == OUTBIND_PROTO_COPY && !outbind_has_sbus(b)) {
        b->proto = 0u;
    }
}

bool outbind_can_add(const outbind_t *b, uint8_t index)
{
    if (b == NULL) {
        return false;
    }
    const outbind_board_t *bd = outbind_board(b->board);
    if (!outbind_pin_selectable(bd, index)) {
        return false;
    }
    const uint8_t proto = (b->proto < OUTBIND_PROTOS) ? b->proto : 0u;
    const outbind_proto_t *p = &k_protos[proto];
    if (p->max_pins == 0u) {
        return false;                 /* OFF takes no pins */
    }
    if (!outbind_proto_offered(proto)) {
        return false;                 /* the IOmcu has no S.BUS */
    }
    if (proto == OUTBIND_PROTO_COPY && !outbind_has_sbus(b)) {
        return false;                 /* a copy needs the line to copy */
    }
    /* A pin another protocol holds is that protocol's to give up. */
    const uint8_t held = outbind_group_of(b, index);
    if (held != 0u && held != proto) {
        return false;
    }
    if (outbind_chosen(b) >= cap_of(p)) {
        return false;
    }
    /* A compare register drives one pulse width, and the IOmcu binds
     * it to one pin. */
    if (outbind_pwm_clash(b, index, OUTBIND_NO_GPIO, NULL)
        != OUTBIND_CLASH_NONE) {
        return false;
    }
    /*
     * The page's own budgets, shared by every protocol: eight slots and eight
     * channels.  PPM renders eight channels on its one pin, so it fills the
     * channel budget by itself and nothing else fits beside it.
     */
    if (outbind_chosen_total(b) >= LINK_OUT_SLOTS) {
        return false;
    }
    return (unsigned)outbind_channels_used(b) + p->channels
           <= LINK_OUT_CHANNELS;
}

outbind_clash_t outbind_pwm_clash(const outbind_t *b, uint8_t index,
                                  uint8_t prog_gpio, uint8_t *with)
{
    return outbind_pwm_clash_ports(b, index, &prog_gpio, 1u, with);
}

outbind_clash_t outbind_pwm_clash_ports(const outbind_t *b, uint8_t index,
                                        const uint8_t *ports, uint8_t count,
                                        uint8_t *with)
{
    if (with != NULL) {
        *with = OUTBIND_NO_GPIO;
    }
    if (b == NULL) {
        return OUTBIND_CLASH_NONE;
    }
    const outbind_board_t *bd = outbind_board(b->board);
    const uint8_t proto = (b->proto < OUTBIND_PROTOS) ? b->proto : 0u;
    if (bd == NULL || index >= bd->count || bd->pins[index].reserved
        || k_protos[proto].driver != OUT_DRIVER_PWM
        || outbind_group_of(b, index) != 0u) {
        return OUTBIND_CLASH_NONE;
    }
    const uint8_t gpio = bd->pins[index].gpio;
    /*
     * The port's own pin is the port's, which is a different refusal and
     * the screens draw it as the port.  A slot on the port's pin leaves the
     * port without one, and then its slice is free.
     */
    /* A board with roles: its programming ports carry no PWM, so their
     * slices are free (board_fix.h). */
    for (uint8_t n = 0; bd->roles == NULL && ports != NULL && n < count;
         ++n) {
        const uint8_t prog_gpio = ports[n];
        if (prog_gpio <= OUT_MAX_PIN && prog_gpio != gpio
            && outbind_group_of(b, outbind_index_of(b->board, prog_gpio))
                   == 0u
            && out_pwm_same_slice(gpio, prog_gpio)) {
            if (with != NULL) {
                *with = prog_gpio;
            }
            return OUTBIND_CLASH_PROG_SLICE;
        }
    }
    for (uint8_t i = 0; i < bd->count; ++i) {
        const uint8_t g = outbind_group_of(b, i);
        if (i != index && g != 0u && k_protos[g].driver == OUT_DRIVER_PWM
            && out_pwm_same_compare(bd->pins[i].gpio, gpio)) {
            if (with != NULL) {
                *with = bd->pins[i].gpio;
            }
            return OUTBIND_CLASH_COMPARE;
        }
    }
    /*
     * On a board with roles, two servo outputs on one slice run at one
     * frame rate, and the SERVO page moves a surface's rate.  A PWM output
     * of the other role -- a surface beside a throttle -- is refused
     * (outputs_slots_rate_check()), so it is not offered.
     */
    for (uint8_t i = 0; bd->roles != NULL && i < bd->count; ++i) {
        const uint8_t g = outbind_group_of(b, i);
        if (i != index && g != 0u && k_protos[g].driver == OUT_DRIVER_PWM
            && k_protos[g].role != k_protos[proto].role
            && out_pwm_same_slice(bd->pins[i].gpio, gpio)) {
            if (with != NULL) {
                *with = bd->pins[i].gpio;
            }
            return OUTBIND_CLASH_OUT_SLICE;
        }
    }
    return OUTBIND_CLASH_NONE;
}

bool outbind_toggle(outbind_t *b, uint8_t index)
{
    if (b == NULL) {
        return false;
    }
    const outbind_board_t *bd = outbind_board(b->board);
    if (bd == NULL || index >= bd->count) {
        return false;
    }
    /*
     * A soldered board refuses both directions.  Only refusing additions
     * would let an operator untick an output that is physically wired, and
     * the page written from that would take away a driver the board still
     * has a connector for.
     */
    if (bd->fixed && bd->roles == NULL) {
        return false;
    }
    if (bd->roles != NULL && !bindable(bd, index)) {
        return false;     /* only a servo output takes a protocol */
    }
    const uint8_t proto = (b->proto < OUTBIND_PROTOS) ? b->proto : 0u;
    const uint32_t bit = (uint32_t)1u << index;
    if ((b->pins[proto] & bit) != 0u) {
        b->pins[proto] &= ~bit;       /* undoing is allowed; adding may not be */
        /* The line goes and its copies with it. */
        outbind_copy_settle(b);
        return true;
    }
    if (!outbind_can_add(b, index)) {
        return false;
    }
    b->pins[proto] |= bit;
    outbind_copy_settle(b);           /* a new copy takes a free channel */
    return true;
}

void outbind_set_proto(outbind_t *b, uint8_t proto)
{
    if (b == NULL || proto >= OUTBIND_PROTOS) {
        return;
    }
    /*
     * Switching says which set is being edited.  The pins of the protocol
     * being left stay bound: binding a second protocol is not a way of
     * unbinding the first, and an operator who has wired four servos and now
     * wants an ESC has not changed their mind about the servos.
     */
    b->proto = proto;
    outbind_trim(b);
}

/* ------------------------------------------------------------- the pages */

uint8_t outbind_to_slots(const outbind_t *b, uint16_t *regs)
{
    if (regs == NULL) {
        return 0u;
    }
    /* Cleared first: a page written from a selection says what every slot is,
     * not only the ones this selection happens to use. */
    outputs_slots_defaults(regs);
    if (b == NULL) {
        return 0u;
    }
    const outbind_board_t *bd = outbind_board(b->board);
    if (bd == NULL) {
        return 0u;
    }
    /*
     * Pin order across every protocol, not one protocol's pins and then the
     * next.  A slot's channels follow the pin it drives, so the operator
     * reads the grid top to bottom and the channels count up with it however
     * the protocols are mixed.
     */
    uint8_t slot = 0u, channel = 0u;
    const uint8_t sbus_first = outbind_sbus_first(b);
    const uint8_t cells = outbind_cell_count(b->board);
    for (uint8_t c = 0; c < cells && slot < LINK_OUT_SLOTS; ++c) {
        const uint8_t i = outbind_cell_index(b->board, c);
        if (i >= bd->count) {
            continue;
        }
        const uint8_t g = outbind_group_of(b, i);
        if (g == 0u) {
            continue;
        }
        const outbind_proto_t *p = &k_protos[g];
        uint16_t *r = &regs[(size_t)slot * LINK_OS_STRIDE];
        if (g == OUTBIND_PROTO_COPY) {
            /* A PWM slot of one channel inside the S.BUS slot's run: the
             * channel it copies, and no channel of its own. */
            const uint8_t ch = outbind_copy_ch(b, i);
            if (sbus_first == 0xFFu || ch == 0u) {
                continue;
            }
            r[LINK_OS_DRIVER]  = (uint16_t)link_driver_of(p->driver);
            r[LINK_OS_PIN]     = bd->pins[i].gpio;
            r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(sbus_first + ch - 1u, 1u);
            r[LINK_OS_RATE_HZ] = p->rate;
            ++slot;
            continue;
        }
        if ((unsigned)channel + p->channels > LINK_OUT_CHANNELS) {
            break;                    /* no channels left to render into */
        }
        r[LINK_OS_DRIVER]  = (uint16_t)link_driver_of(p->driver);
        r[LINK_OS_PIN]     = bd->pins[i].gpio;
        r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(channel, p->channels);
        r[LINK_OS_RATE_HZ] = p->rate;
        channel = (uint8_t)(channel + p->channels);
        ++slot;
    }
    return slot;
}

/**
 * @brief What the CHAN_CFG page says the channels of this slot are for.
 *
 * The slot's first channel answers for the run: outbind_to_chan_cfg() writes
 * one role across every channel a slot renders, so no page this end produced
 * can disagree with itself.  A page that does -- which nothing here writes --
 * is read by its first channel rather than refused, and a first channel past
 * the page reads as a surface, which is where an unconfigured channel
 * already rests.
 *
 * @param chan_cfg  The CHAN_CFG page, or NULL.
 * @param r         The slot's OUTPUTS registers.
 * @return          OUT_ROLE_THROTTLE or OUT_ROLE_SURFACE.
 */
static out_role_t role_of_slot(const uint16_t *chan_cfg, const uint16_t *r)
{
    if (chan_cfg == NULL) {
        return OUT_ROLE_SURFACE;
    }
    const uint8_t first = LINK_OS_FIRST(r[LINK_OS_RANGE]);
    if ((unsigned)first >= LINK_OUT_CHANNELS) {
        return OUT_ROLE_SURFACE;
    }
    return (chan_cfg[(size_t)first * LINK_CC_STRIDE + LINK_CC_ROLE]
            == LINK_CC_ROLE_THROTTLE) ? OUT_ROLE_THROTTLE : OUT_ROLE_SURFACE;
}

uint8_t outbind_role_proto(const uint16_t *regs, const uint16_t *chan_cfg,
                           out_role_t role)
{
    if (regs == NULL || chan_cfg == NULL) {
        return 0u;
    }
    uint8_t found = 0u;
    bool unknown = false;
    uint8_t bus_first = 0u, bus_count = 0u;
    if (!outbind_page_sbus_run(regs, &bus_first, &bus_count)) {
        bus_count = 0u;
    }
    for (uint8_t slot = 0; slot < LINK_OUT_SLOTS; ++slot) {
        const uint16_t *r = &regs[(size_t)slot * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE
            || role_of_slot(chan_cfg, r) != role
            || outbind_slot_is_copy(r, bus_first, bus_count)) {
            continue;                 /* a copy is the S.BUS line's own */
        }
        uint8_t entry = 0u;
        for (uint8_t i = 1; i < OUTBIND_PROTOS; ++i) {
            if (link_driver_of(k_protos[i].driver) == r[LINK_OS_DRIVER]
                && k_protos[i].rate == r[LINK_OS_RATE_HZ]
                && k_protos[i].role == role) {
                entry = i;
                break;
            }
        }
        if (entry == 0u) {
            unknown = true;
        } else if (found == 0u) {
            found = entry;
        } else if (found != entry) {
            return OUTBIND_PROTO_MIXED;
        }
    }
    /* A slot no entry describes beside one an entry does: not one
     * protocol. */
    return (unknown && found != 0u) ? OUTBIND_PROTO_MIXED : found;
}

bool outbind_from_slots(outbind_t *b, uint16_t board, const uint16_t *regs,
                        const uint16_t *chan_cfg)
{
    if (b == NULL || regs == NULL) {
        return false;
    }
    const outbind_board_t *bd = outbind_board(board);
    outbind_init(b);
    b->board = board;
    if (bd == NULL) {
        return false;      /* no catalogue to read the pins against */
    }

    uint8_t bus_first = 0u, bus_count = 0u;
    if (!outbind_page_sbus_run(regs, &bus_first, &bus_count)) {
        bus_count = 0u;
    }
    for (uint8_t slot = 0; slot < LINK_OUT_SLOTS; ++slot) {
        const uint16_t *r = &regs[(size_t)slot * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE) {
            continue;
        }
        const bool copy = outbind_slot_is_copy(r, bus_first, bus_count);
        /* Which entry describes this slot: driver and rate together, because
         * DShot300 and DShot600 are the same driver.  That pair is also what
         * names a set, so two slots matching the same entry are two pins of
         * one protocol rather than two protocols that happen to agree.
         *
         * SERVO PWM and MOTOR PWM agree on both, and the slots page holds
         * nothing else that separates them.  What the channel is for does,
         * and it is on the CHAN_CFG page that came back with this one, so
         * the role of the slot's first channel picks between them.  Without
         * that page the first match stands, which reads a motor back as a
         * servo.
         */
        const out_role_t want = role_of_slot(chan_cfg, r);
        /* A PWM slot of one channel inside the S.BUS slot's run is a copy of
         * that channel, whatever role the channel carries. */
        uint8_t found = copy ? (uint8_t)OUTBIND_PROTO_COPY : 0u;
        for (uint8_t i = 1; !copy && i < OUTBIND_PROTO_COPY; ++i) {
            if (link_driver_of(k_protos[i].driver) == r[LINK_OS_DRIVER]
                && k_protos[i].rate == r[LINK_OS_RATE_HZ]
                && (chan_cfg == NULL || k_protos[i].role == want)) {
                found = i;
                break;
            }
        }
        if (found == 0u) {
            outbind_init(b);
            b->board = board;
            return false;          /* a rate or driver no entry offers */
        }

        /*
         * Checked at its full width before it is narrowed.  The register is
         * sixteen bits and a pin is eight, so 0x0100 cast first becomes GP0
         * and a page naming a pin that does not exist would read back as a
         * binding on the first pin of the header.
         */
        const uint16_t pin = r[LINK_OS_PIN];
        if (pin > OUT_MAX_PIN) {
            outbind_init(b);
            b->board = board;
            return false;
        }
        const uint8_t idx = outbind_index_of(board, (uint8_t)pin);
        if (idx >= bd->count || !bindable(bd, idx)) {
            /*
             * A pin not on the header, or one that is spoken for.  The page
             * stores what was written and the bank refuses a reserved pin
             * only at apply, so a page can name one while nothing drives it.
             * Reading it back as ticked would show a binding the bank never
             * accepted, and one the screen would not let you tick again.
             */
            outbind_init(b);
            b->board = board;
            return false;
        }
        b->pins[found] |= (uint32_t)1u << idx;
        if (copy) {
            const uint8_t ch =
                (uint8_t)(LINK_OS_FIRST(r[LINK_OS_RANGE]) - bus_first + 1u);
            if (outbind_copy_user(b, ch) != OUTBIND_PINS) {
                /* Two pins copying one channel: the IOmcu refuses it, so no
                 * page that stands has it. */
                outbind_init(b);
                b->board = board;
                return false;
            }
            b->copy_ch[idx] = ch;
        }
    }

    /*
     * Opened on the lowest-numbered protocol the page uses.  A page with
     * anything on it opens on something the operator can see the pins of,
     * and the choice does not depend on which slot happened to be first.
     */
    b->proto = outbind_wire_proto(b);

    /*
     * The whole of "is this a page this screen can show": render the binding
     * back and require it to be the page it came from.
     *
     * Matching on driver and rate alone accepts pages this shape cannot
     * describe -- a PPM slot claiming one channel instead of eight, a
     * first-channel field that does not follow the slot order, a pin claimed
     * by two slots, more channels than the page has.  Each would draw a
     * binding the operator could not have made and could not reproduce.
     * Comparing against what this selection would write catches all of them,
     * including the ones not thought of.
     */
    uint16_t check[LINK_OS_COUNT];
    (void)outbind_to_slots(b, check);
    for (unsigned i = 0; i < LINK_OS_COUNT; ++i) {
        if (check[i] != regs[i]) {
            outbind_init(b);
            b->board = board;
            return false;
        }
    }
    return true;
}

void outbind_to_chan_cfg(const outbind_t *b, uint16_t *regs,
                         uint16_t min_us, uint16_t max_us)
{
    if (regs == NULL) {
        return;
    }
    outputs_chan_cfg_defaults(regs);
    if (b == NULL) {
        return;
    }
    const outbind_board_t *bd = outbind_board(b->board);
    if (bd == NULL) {
        return;
    }
    /*
     * The same walk outbind_to_slots() makes, cell by cell (a board with
     * soldered pins puts PWM01 first whatever its GPIO), so a channel takes
     * the role of the protocol whose pin renders it.  The role is not decoration: it
     * decides where the channel goes when it stops being commanded, and it
     * is what the throttle looks for when it drives the bound pins, so a
     * throttle that centers is a motor at half power.
     */
    uint8_t slot = 0u, channel = 0u;
    const uint8_t cells = outbind_cell_count(b->board);
    for (uint8_t cell = 0; cell < cells && slot < LINK_OUT_SLOTS; ++cell) {
        const uint8_t i = outbind_cell_index(b->board, cell);
        if (i >= bd->count) {
            continue;
        }
        const uint8_t g = outbind_group_of(b, i);
        if (g == 0u) {
            continue;
        }
        const outbind_proto_t *p = &k_protos[g];
        if ((unsigned)channel + p->channels > LINK_OUT_CHANNELS) {
            break;
        }
        const uint16_t role = (p->role == OUT_ROLE_THROTTLE)
                                  ? (uint16_t)LINK_CC_ROLE_THROTTLE
                                  : (uint16_t)LINK_CC_ROLE_SURFACE;
        for (uint8_t c = channel; c < channel + p->channels; ++c) {
            regs[(size_t)c * LINK_CC_STRIDE + LINK_CC_ROLE] = role;
        }
        channel = (uint8_t)(channel + p->channels);
        ++slot;
    }
    /* The endpoints are a throttle's; a surface keeps the schema's range.
     * One rule, shared with the panel's rewrite of a page read back. */
    (void)outputs_chan_cfg_set_throttle_range(regs, min_us, max_us);
}
