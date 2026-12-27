/**
 * @file
 * @brief The ARTWORK and ART_DATA pages (0x26, 0x27): the board's drawing.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_ARTWORK_H
#define RCBENCH_LINK_PAGES_ARTWORK_H

#include "link_msg.h"

/**
 * @brief The first minor whose ARTWORK page serves the board's drawing
 * (LINK_ART_DRAWING) and the hash of its payload in LINK_AW_HASH_LO and
 * LINK_AW_HASH_HI.
 *
 * An older minor serves a photograph (LINK_ART_RGB565) in seven registers,
 * which this panel does not read.
 */
#define LINK_MINOR_DRAWING 20u

/**
 * @brief The board's drawing: its outline, its parts as flat shapes, and every
 * pad with what it is, so the picker shows the board in the operator's hands
 * and not only its outline.
 *
 * The IOmcu carries the drawing of its own board; a new board brings its
 * drawing in its own firmware image, and the panel needs no change for it.
 *
 * Two pages because a page is thirty-two registers and no more.  Metadata
 * here, payload next door, and a block stays sixty-two bytes.  The drawing
 * of the RP2350-CAN is under 2kB, at most 33 blocks: at 1Mbit/s a block
 * is a write to say which one and a read to fetch it, about 1.4ms the pair.
 *
 * LINK_AW_BLOCKS of zero means this IOmcu carries no drawing of
 * itself.  That is the ordinary answer, not a fault: the board is then drawn
 * from its shape page, and used from its catalogue when there is no shape.
 *
 * The panel keeps a drawing in its flash under the IOmcu's board ID
 * together with every register of this page from LINK_AW_WIDTH on, and
 * shows the kept one only while all of them still match: an IOmcu
 * flashed with another drawing for the same board ID fetches the new one.
 */
enum {
    LINK_AW_BLOCKS   = 0, /**< blocks of payload; 0 when there is none    */
    LINK_AW_WIDTH    = 1, /**< the outline along the pad rows, 0.01mm     */
    LINK_AW_HEIGHT   = 2, /**< the outline across them, 0.01mm            */
    LINK_AW_FORMAT   = 3, /**< a link_art_format_t                        */
    LINK_AW_BYTES_LO = 4, /**< payload length, low half                   */
    LINK_AW_BYTES_HI = 5, /**< its high half */
    /**
     * @brief link_crc() over the whole payload, seeded zero.
     *
     * A block lost and silently skipped would otherwise be cached in flash and
     * shown until somebody wired a lead by it.
     */
    LINK_AW_CRC      = 6,
    /**
     * @brief link_fnv1a32() over the whole payload, low half then high half.
     *
     * The content key of the panel's cache, next to the CRC: two drawings that
     * share a sixteen-bit CRC and a length differ here.
     */
    LINK_AW_HASH_LO  = 7,
    LINK_AW_HASH_HI  = 8, /**< its high half */
    LINK_AW_COUNT    = 9,
};

/**
 * @brief The formats an ARTWORK drawing can have.
 */
typedef enum {
    LINK_ART_NONE    = 0, /**< the board has no drawing */
    /**
     * @brief A photograph, two bytes a pixel.
     *
     * Minor 19 and older serve it; this panel does not read it.
     */
    LINK_ART_RGB565  = 1,
    /** @brief The board drawing laid out below (LINK_DRAW_*). */
    LINK_ART_DRAWING = 2,
} link_art_format_t;

/**
 * @brief The board drawing, LINK_ART_DRAWING.
 *
 * Little-endian, 0.01mm throughout, origin the top-left corner of the outline
 * seen from the component side, x along the pad rows, y across them.  Every pad
 * ring and every shape lies inside the outline; a payload with anything else is
 * refused whole.
 *
 * Header, LINK_DRAW_HEAD_BYTES:
 *   0  u8   LINK_DRAW_VERSION
 *   1  u8   pads, 1 to LINK_DRAW_MAX_PADS
 *   2  u16  shapes, 0 to LINK_DRAW_MAX_SHAPES
 *   4  u16  outline width, the same as LINK_AW_WIDTH
 *   6  u16  outline height, the same as LINK_AW_HEIGHT
 *   8  u16  board colour, RGB565
 *   10 u16  pad ring colour, RGB565
 *   12 u8   corner radius of the outline
 *   13 u8   ring radius
 *   14 u8   hole radius, below the ring radius
 *   15 u8   0
 * Then the pads, LINK_DRAW_PAD_BYTES each, in ascending pad order:
 *   0  u8   pad, 1 to 63
 *   1  u8   kind: LINK_PAD_GROUND, LINK_PAD_POWER, LINK_PAD_OTHER or
 *           LINK_DRAW_PAD_GPIO
 *   2  u8   the GPIO of a LINK_DRAW_PAD_GPIO pad, the rail of a POWER pad in
 *           tenths of a volt (0: not a fixed voltage), else 0
 *   3  u8   flags: LINK_DRAW_PAD_SQUARE
 *   4  u16  x of the pad center
 *   6  u16  y of the pad center
 * Then the shapes, LINK_DRAW_SHAPE_BYTES each, drawn in order over the board
 * colour and under the rings:
 *   0  u8   kind: a link_draw_shape_kind_t
 *   1  u8   corner radius of an RRECT, width of a LINE, else 0
 *   2  u16  colour, RGB565
 *   4  u16  a   RECT, RRECT: left x;  DISC: center x;  LINE: x0
 *   6  u16  b   RECT, RRECT: top y;   DISC: center y;  LINE: y0
 *   8  u16  c   RECT, RRECT: width;   DISC: radius;    LINE: x1
 *   10 u16  d   RECT, RRECT: height;  DISC: 0;         LINE: y1
 * The length is exactly the header, the pads and the shapes.
 */
#define LINK_DRAW_VERSION      1u
#define LINK_DRAW_HEAD_BYTES   16u  /**< bytes of the header */
#define LINK_DRAW_PAD_BYTES    8u  /**< bytes of a pad record */
#define LINK_DRAW_SHAPE_BYTES  12u  /**< bytes of a shape record */
#define LINK_DRAW_MAX_PADS     64u  /**< pads at most */
#define LINK_DRAW_MAX_SHAPES   400u  /**< shapes at most */
/** @brief The longest drawing, bytes: the header, the most pads and the most shapes. */
#define LINK_DRAW_MAX_BYTES    (LINK_DRAW_HEAD_BYTES \
                                + LINK_DRAW_MAX_PADS * LINK_DRAW_PAD_BYTES \
                                + LINK_DRAW_MAX_SHAPES * LINK_DRAW_SHAPE_BYTES)
/**
 * @brief A pad that is a GPIO, the fourth kind next to link_pad_kind_t's three.
 */
#define LINK_DRAW_PAD_GPIO     4u
/** @brief The pad's ring is square: pad 1 of a header, by convention. */
#define LINK_DRAW_PAD_SQUARE   0x01u

/**
 * @brief The kinds of shape record a drawing holds.
 */
typedef enum {
    LINK_DRAW_RECT  = 1, /**< a rectangle */
    LINK_DRAW_RRECT = 2, /**< a rectangle with round corners */
    LINK_DRAW_DISC  = 3, /**< a filled circle */
    LINK_DRAW_LINE  = 4, /**< a line */
} link_draw_shape_kind_t;

/**
 * @brief The payload, a block at a time: write LINK_AD_BLOCK to say which, then
 * read the page.
 *
 * Two transactions rather than one because a block that advanced on being read
 * would resend nothing after a reply went missing, and the host would assemble
 * a drawing with a hole in it.
 *
 * Bytes little-endian within a register, the low byte first.  A final block
 * carrying an odd count leaves the high byte of its last register unused.
 */
enum {
    LINK_AD_BLOCK = 0,            /**< read and write: which block follows */
    LINK_AD_DATA  = 1,            /**< the payload starts here             */
    LINK_AD_COUNT = LINK_MAX_REGS,
};
#define LINK_AD_WORDS ((unsigned)(LINK_AD_COUNT - LINK_AD_DATA))  /**< registers of payload in a block */
#define LINK_AD_BYTES (LINK_AD_WORDS * 2u)  /**< bytes of payload in a block */

#endif /* RCBENCH_LINK_PAGES_ARTWORK_H */
