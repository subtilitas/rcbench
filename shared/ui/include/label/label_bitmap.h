/**
 * @file label_bitmap.h
 * @brief The 1-bit canvas of a label in the label printer's own layout, drawn
 *        in reading coordinates.
 *
 * The printer for Supvan T50M Pro labels takes its image column by column:
 * 48 bytes a column for the 384 dots across its 48mm head, least significant
 * bit first, 1 = black.  Dot `row` of column `col` is bit `row % 8` of byte
 * `col * 48 + row / 8`.  A column runs across the label; the columns follow
 * each other along the feed.
 *
 * A label of `w_mm` x `h_mm` (8 dots/mm) is `W = w_mm * 8` dots across the
 * head, centered at head row `(384 - W) / 2`, and `h_mm * 8 - 16` image
 * columns long: the print buffer's header adds a top and a bottom margin of
 * 8 dots each.  40 x 30mm is W 320 at row 32 and 224 columns.
 *
 * Reading coordinates: x from the label's left edge, y from its top edge,
 * as the label is read.  Head row 0 is the label's right edge and column 0
 * its top edge (station report 2026-11-25, confirmed on paper), so
 *
 *     column = y,   row = (384 - W) / 2 + (W - 1 - x).
 *
 * label_px() is the one place that knows it.  A dot outside the label is
 * dropped, so no drawing call reaches a head row outside W.
 *
 * Those are the T50M Pro's facts (label_geom_t50m).  A label_geom_t names
 * them for any printer file (protocols/printers/README.md, "Head and label
 * geometry"): the head's dots and a line's bytes, the bit and the black
 * level of a dot, the byte order, the label edge that leaves the head
 * first, the edge at head dot 0, where the label sits across the head, its
 * margins and its roll limits.  A bitmap whose geom is NULL takes
 * label_geom_t50m, so the T50M Pro's bytes stay the ones described above.
 * In every geometry, `cols` is the label's height and `w` its width as it
 * is read; `lines` head lines of `line_bytes` bytes hold it.
 *
 * Pure C: no heap, no clock, no vendor header.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @name The print head and the label limits
 *  @{ */
#define LABEL_HEAD_DOTS   384u  /**< dots across the 48mm head             */
#define LABEL_COL_BYTES   48u   /**< bytes a column: 384 / 8              */
#define LABEL_DOTS_MM     8u    /**< dots a millimetre, both directions   */
#define LABEL_MARGIN      8u    /**< top and bottom margin, dots: the
                                     buffer header's, not in the image     */
#define LABEL_W_MIN_MM    15u   /**< narrowest roll of the T50M Pro, and
                                     the narrow layout's bound, mm        */
#define LABEL_W_MIN_DOTS  75u   /**< narrowest label any printer prints,
                                     dots: a version 1 code at 3 dots a
                                     module with its quiet zone            */
#define LABEL_W_MAX_MM    48u   /**< widest roll: the head, mm            */
#define LABEL_H_MIN_MM    20u   /**< shortest label printed, mm           */
#define LABEL_H_MAX_MM    100u  /**< longest label printed, mm            */
/** @brief Image columns of the longest label: 100 * 8 - 16. */
#define LABEL_COLS_MAX    (LABEL_H_MAX_MM * LABEL_DOTS_MM - 2u * LABEL_MARGIN)
/** @brief Bitmap bytes of the longest label: 784 columns, 37,632 bytes. */
#define LABEL_BMP_MAX     ((size_t)LABEL_COLS_MAX * LABEL_COL_BYTES)
/** @} */

/** @brief Why a label is not drawn. */
typedef enum {
    LABEL_OK = 0,      /**< drawn                                          */
    LABEL_NO_LABEL,    /**< the roll's record is zeroed: no label loaded   */
    LABEL_TOO_SMALL,   /**< under the printer's limits, under 75 dots
                            wide or 20mm long, or a QR code that does not
                            fit at its module                              */
    LABEL_TOO_LARGE,   /**< wider than 48mm or longer than 100mm           */
    LABEL_MEMORY,      /**< the caller's buffer holds less than the label  */
    LABEL_QR           /**< the text does not fit a QR code of version 3   */
} label_err_t;

/** @brief Edges of the label as it is read (prn_edge_t's order). */
typedef enum {
    LABEL_EDGE_TOP = 0, /**< the top edge    */
    LABEL_EDGE_BOTTOM,  /**< the bottom edge */
    LABEL_EDGE_LEFT,    /**< the left edge   */
    LABEL_EDGE_RIGHT    /**< the right edge  */
} label_edge_t;

/** @brief Bytes of the longest head line a geometry takes. */
#define LABEL_LINE_BYTES_MAX 128u

/** @brief How a printer takes the label: its head, its line packing, the
 *         label's place on the head and the rolls it prints.  All lengths
 *         in dots but the roll limits, in mm; 8 dots a mm both ways. */
typedef struct {
    uint16_t head_dots;  /**< dots across the head, 8 to 1,024           */
    uint8_t  line_bytes; /**< bytes a head line, head_dots / 8 to 128    */
    bool     msb;        /**< head dot 0 in bit 7 of its byte, else bit 0 */
    bool     black0;     /**< a 0 bit is black, else a 1 bit             */
    bool     reverse;    /**< a line's byte order turned around           */
    uint8_t  feed;       /**< label_edge_t that leaves the head first:
                              head line 0 runs along it                  */
    uint8_t  dot0;       /**< label_edge_t at head dot 0, at right angles
                              to feed                                     */
    bool     center;     /**< the label centered across the head          */
    uint16_t align;      /**< else the head dot of its dot0 edge          */
    uint8_t  mlead;      /**< lines of the label before the image         */
    uint8_t  mtrail;     /**< lines after it                              */
    uint8_t  w_min;      /**< narrowest roll the printer takes, mm        */
    uint8_t  w_max;      /**< widest, mm                                  */
    uint8_t  h_min;      /**< shortest along the feed, mm                 */
    uint8_t  h_max;      /**< longest, mm                                 */
} label_geom_t;

/** @brief The Supvan T50M Pro: 384 dots, 48 bytes a line, LSB first, 1
 *         black, top edge first, dot 0 at the right edge, centered, 8 and
 *         8 margin lines, rolls of 15 to 48mm by 20 to 100mm. */
extern const label_geom_t label_geom_t50m;

/** @brief The loaded roll as the printer's material record gives it. */
typedef struct {
    uint8_t w_mm;   /**< label width across the head, mm; 0 unknown      */
    uint8_t h_mm;   /**< label length along the feed, mm; 0 unknown      */
} label_roll_t;

/** @brief A label's bitmap in the printer's layout. */
typedef struct {
    uint8_t *bits;  /**< the caller's buffer, @c lines * line_bytes bytes
                         used (cols * 48 on the T50M Pro)                  */
    size_t   cap;   /**< its size, bytes                                   */
    uint16_t cols;  /**< the label's height in dots, y; on the T50M Pro
                         its image columns                                 */
    uint16_t w;     /**< dots across the label: its width, x               */
    uint16_t off;   /**< head dot of the label's dot0 edge: on the T50M Pro
                         the right edge's row, (384 - w) / 2               */
    uint16_t lines; /**< head lines of the image                           */
    const label_geom_t *geom; /**< the geometry label_bmp_init_geom() set,
                                   NULL the T50M Pro's                     */
} label_bmp_t;

/**
 * @brief Whether a roll can be printed, and its size in dots.
 * @param roll  the roll
 * @param w     out: dots across, or NULL
 * @param cols  out: image columns, or NULL
 * @return LABEL_OK, LABEL_NO_LABEL (a zero in the record), LABEL_TOO_SMALL
 *         or LABEL_TOO_LARGE
 */
label_err_t label_roll_check(const label_roll_t *roll, uint16_t *w,
                             uint16_t *cols);

/**
 * @brief Whether a printer of geometry @p g can print a roll, and the
 *        label's size in dots as it is read.
 *
 * A zero in the record is LABEL_NO_LABEL; a roll over the geometry's
 * limits, or wider than the head from where the label sits, is
 * LABEL_TOO_LARGE; under its limits or under the layout's own floor of
 * 75 dots across (LABEL_W_MIN_DOTS) by 20mm, LABEL_TOO_SMALL.
 *
 * @param g     the geometry, NULL the T50M Pro's
 * @param roll  the roll
 * @param w     out: the label's width as read, dots, or NULL
 * @param cols  out: its height as read, dots, or NULL
 * @param lines out: head lines of the image, or NULL
 * @return LABEL_OK or the refusal
 */
label_err_t label_roll_check_geom(const label_geom_t *g,
                                  const label_roll_t *roll, uint16_t *w,
                                  uint16_t *cols, uint16_t *lines);

/**
 * @brief Bytes the bitmap of @p roll takes on a printer of geometry @p g.
 * @param g     the geometry, NULL the T50M Pro's
 * @param roll  the roll
 * @return lines * line_bytes, 0 for a roll that is refused
 */
size_t label_bmp_bytes_geom(const label_geom_t *g, const label_roll_t *roll);

/**
 * @brief Size the bitmap for @p roll in the buffer @c b->bits of
 *        @c b->cap bytes and clear it to white, in the T50M Pro's
 *        geometry.
 * @param b     the bitmap; @c bits and @c cap set by the caller
 * @param roll  the roll
 * @return LABEL_OK, a refusal of label_roll_check(), or LABEL_MEMORY
 */
label_err_t label_bmp_init(label_bmp_t *b, const label_roll_t *roll);

/**
 * @brief label_bmp_init() in geometry @p g, which the bitmap keeps by
 *        pointer.
 * @param b     the bitmap; @c bits and @c cap set by the caller
 * @param g     the geometry, NULL the T50M Pro's; it outlives the bitmap
 * @param roll  the roll
 * @return LABEL_OK, a refusal of label_roll_check_geom(), or LABEL_MEMORY
 */
label_err_t label_bmp_init_geom(label_bmp_t *b, const label_geom_t *g,
                                const label_roll_t *roll);

/**
 * @brief Bytes the bitmap of @p roll takes, 0 for a roll that is refused.
 * @param roll  the roll
 * @return @c cols * 48
 */
size_t label_bmp_bytes(const label_roll_t *roll);

/**
 * @brief Set the dot at reading (x, y) black; a dot outside the label is
 *        dropped.
 * @param b  the bitmap
 * @param x  from the left edge, dots
 * @param y  from the top edge, dots
 */
void label_px(label_bmp_t *b, int x, int y);

/**
 * @brief Whether the dot at reading (x, y) is black.
 * @param b  the bitmap
 * @param x  from the left edge, dots
 * @param y  from the top edge, dots
 * @return false outside the label
 */
bool label_px_at(const label_bmp_t *b, int x, int y);

/**
 * @brief Fill a rectangle black, cut to the label.
 * @param b  the bitmap
 * @param x  left edge, dots
 * @param y  top edge, dots
 * @param w  width, dots
 * @param h  height, dots
 */
void label_fill(label_bmp_t *b, int x, int y, int w, int h);

/**
 * @brief Whether @p font leaves a mark for every character of @p s but the
 *        space.
 *
 * A glyph without a pixel of ink at the label's threshold would print as a
 * gap, `KST_X10-` as `KST X10-`.  The layout skips such a face.
 *
 * @param font  the face
 * @param s     UTF-8 text
 * @return false when a character other than the space draws no dot
 */
bool label_face_draws(const gfx_font_t *font, const char *s);

/**
 * @brief Draw UTF-8 text in a panel face at scale 1, black on white.
 *
 * A 1-bit face is drawn as it is; an 8-bit face is black where a glyph
 * pixel's coverage is 128 or above.  A code point the face does not hold is
 * drawn as '?'.  Only whole cells left of @p x_end are drawn.
 *
 * @param b      the bitmap
 * @param x      left edge of the first cell, dots
 * @param y      top edge of the cells, dots
 * @param font   the face
 * @param s      the text
 * @param x_end  first x no cell may reach
 * @return the cells drawn
 */
int label_text(label_bmp_t *b, int x, int y, const gfx_font_t *font,
               const char *s, int x_end);

#ifdef __cplusplus
}
#endif
