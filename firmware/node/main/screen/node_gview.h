/**
 * @file
 * @brief The display node's graph screen (SETUP SCREEN GRAPH) without
 *        hardware: its layout, its texts and its drawing onto a gfx
 *        canvas.  Pure C, under the host suite (test_node_gview,
 *        tools/render_node.py).
 *
 * The screen is 320 x 240, landscape:
 *
 * | Area        | Box (x, y, w, h)   | Content |
 * |-------------|--------------------|---------|
 * | top bar     | 0, 0, 320, 20      | NAME or "RPN", the LIGHT chip, the run clock, the link mark, the pack's cells |
 * | value cards | 4, 24 + 38k, 116, 34 | volts, amperes, watts, the means of the last frame |
 * | graph       | 126, 24, 190, 112  | 5.00s: current filled and as a line, power, voltage, grid, PEAK, legend |
 * | tiles       | 4 + 39k, 144, 36, 28 | the 8 temperatures (node_temp.h) on their heat colour; "--" without a reading |
 * | totals      | 8, 188, 200, 48    | the run's Wh and Ah on the first line, MAX: the hottest reading on the second |
 * | RESET       | 216, 188, 96, 48   | the foot row's slot 2 (node_ui.h): resets the run and the extremes |
 *
 * The graph (node_graph.h, decision D2): a column per 1.34 windows; the
 * current axis from -15% of its top to its top, gridlines at 0 and each
 * step of the top's scale; power on the same height, its top the current
 * top times the voltage top, so the W line meets the A line at the top;
 * voltage on its own scale, 20% of its top.  A value off an axis is drawn
 * at the axis' end.  The PEAK mark shows from 5A up.
 *
 * The foot row: the totals left of RESET.  A tap on RESET is the screen's
 * only touch function (nv_hit_reset(), node_view.h).
 *
 * The top bar (decision D13): the node's NAME, else "RPN"; a NAME wider than
 * 112px at 8 x 16 is written at 6 x 12.  The link mark is a filled dot while
 * a panel is linked, a ring without.  The cells show after the first run.
 * The LIGHT chip, NGV_CHIP_*, shows what the LED strip follows
 * (node_light.h); its place stays empty while the model's chip is not set
 * (ngv_chip_t).
 *
 * Drawing: a part is drawn when its text or its picture changes; the graph
 * when its columns, axes or PEAK change.  A render with the same model
 * draws nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "node_graph.h"
#include "node_view.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The boxes, px. @{ */
#define NGV_BAR_H     20   /**< the top bar */
#define NGV_NAME_X     6   /**< the name's left edge */
#define NGV_NAME_W   112   /**< its room, to the chip */
#define NGV_CHIP_X   122   /**< the LIGHT chip's left edge */
#define NGV_CHIP_Y     4   /**< its top */
#define NGV_CHIP_W    60   /**< its width */
#define NGV_CHIP_H    12   /**< its height */
#define NGV_CLOCK_X  190   /**< the run clock's left edge */
#define NGV_LINK_X   250   /**< the link mark's left edge */
#define NGV_CELLS_R  314   /**< the cells' right edge */
#define NGV_CARD_X     4   /**< the value cards' left edge */
#define NGV_CARD_Y    24   /**< the first card's top */
#define NGV_CARD_P    38   /**< their pitch */
#define NGV_CARD_W   116   /**< a card's width */
#define NGV_CARD_H    34   /**< its height */
#define NGV_VAL_R    100   /**< a card's value ends here */
#define NGV_GX       126   /**< the graph box's left edge */
#define NGV_GY        24   /**< its top */
#define NGV_GW       190   /**< its width */
#define NGV_GH       112   /**< its height */
#define NGV_COLS     186   /**< the graph's inner columns */
#define NGV_PX0      128   /**< the first column */
#define NGV_PY0       40   /**< the plot's top: the axis' top */
#define NGV_PY1      132   /**< the plot's foot: the axis' bottom */
#define NGV_TILE_X     4   /**< the first tile's left edge */
#define NGV_TILE_Y   144   /**< the tiles' top */
#define NGV_TILE_P    39   /**< their pitch */
#define NGV_TILE_W    36   /**< a tile's width */
#define NGV_TILE_H    28   /**< its height */
#define NGV_TILES      8   /**< the tiles */
#define NGV_TOT_Y    188   /**< the totals' top: the foot row's */
#define NGV_TOT_H     48   /**< their height */
#define NGV_TOT_W    212   /**< their width: left of RESET */
#define NGV_WH_X       8   /**< Wh's left edge */
#define NGV_AH_X     110   /**< Ah's left edge */
#define NGV_MAX_X      8   /**< MAX's left edge, on the second line */
/** @} */

/** @brief The graph frame's period, ms (decision D3: 10 frames a second). */
#define NGV_FRAME_MS 100u
/** @brief The PEAK mark shows from this current, mA. */
#define NGV_PEAK_MIN_MA 5000

/** @brief The LIGHT chip's slot in the top bar (node_light.h fills it). */
typedef struct {
    bool        show;      /**< the chip is drawn */
    gfx_color_t face;      /**< its fill */
    gfx_color_t ink;       /**< its text's colour */
    char        text[12];  /**< "LIGHT:PWR" and the like, 6 x 12 */
} ngv_chip_t;

/** @brief One temperature tile. */
typedef struct {
    bool    ok;    /**< a reading holds */
    int32_t mdeg;  /**< m°C */
} ngv_temp_t;

/** @brief What the graph screen shows. */
typedef struct {
    uint8_t    lang;                          /**< RCNODE_LANG_* */
    bool       linked;                        /**< a panel is linked */
    char       name[RCNODE_UNAME_MAX + 1u];   /**< the node's NAME, "" for none */
    uint8_t    unread;                        /**< nst_unread(): stands in the name's place */
    nv_frame_t f;                             /**< the cards' values, the last frame's means */
    uint32_t   clock_ds;                      /**< the run clock, 0.1s */
    int        cells;                         /**< the pack's cells, 0 before the first run */
    ng_axes_t  ax;                            /**< the axes */
    ng_col_t   col[NGV_COLS];                 /**< the columns */
    bool       peak;                          /**< a PEAK holds */
    int32_t    peak_ma;                       /**< it, mA */
    int        peak_col;                      /**< its column */
    bool       totals;                        /**< Wh and Ah hold */
    int64_t    mwh;                           /**< the run's energy, mWh */
    int64_t    mah;                           /**< the run's charge, mAh */
    ngv_temp_t temp[NGV_TILES];               /**< the tiles */
    ngv_chip_t chip;                          /**< the LIGHT chip */
} ngv_model_t;

/** @brief The drawing's memory: what each part shows now. */
typedef struct {
    bool        drawn;             /**< the frame holds a full draw */
    char        name[24];          /**< the name drawn, or what cannot be read */
    ngv_chip_t  chip;              /**< the chip drawn */
    char        clock[12];         /**< the clock drawn */
    int8_t      link;              /**< the link mark drawn, -1 none */
    char        cells[8];          /**< the cells drawn */
    char        reset[12];         /**< RESET's label drawn */
    char        card[NV_Q_N][12];  /**< each card's value */
    uint32_t    graph;             /**< the graph's checksum */
    char        tile[NGV_TILES][8];/**< each tile's text */
    gfx_color_t tile_face[NGV_TILES]; /**< each tile's face */
    char        tot[3][16];        /**< Wh, Ah, MAX */
} ngv_view_t;

/**
 * @brief Fill the model's graph parts from the graph model: the columns,
 *        the axes, the PEAK, the clock, the cells and the totals.
 * @param m The model; NULL does nothing.
 * @param g The graph model; NULL does nothing.
 */
void ngv_fill(ngv_model_t *m, const ng_t *g);

/**
 * @brief A card's value as the screen writes it, without its unit:
 *        voltage "34.45" (0.00 to 99.99), current "-25.0" with one
 *        decimal under 100A and "196" from 100A (-9999 to 9999), power
 *        "6367" (-9999 to 99999), each rounded half away from zero and
 *        clamped.
 * @param q   NV_Q_*.
 * @param v   mV, mA or mW.
 * @param buf Receives the text.
 * @param n   Its size, 8 or more.
 * @return The length; 0 for an unknown quantity or a small buffer.
 */
size_t ngv_fmt_card(int q, int32_t v, char *buf, size_t n);

/**
 * @brief Energy as the totals line writes it: "0.00Wh" to "9999.99Wh".
 * @param mwh mWh; below 0 is 0.
 * @param buf Receives the text.  @param n Its size, 12 or more.
 * @return The length; 0 for a small buffer.
 */
size_t ngv_fmt_wh(int64_t mwh, char *buf, size_t n);

/**
 * @brief Charge as the totals line writes it: "0.000Ah", "-0.005Ah",
 *        clamped to ±999.999Ah.
 * @param mah mAh.
 * @param buf Receives the text.  @param n Its size, 12 or more.
 * @return The length; 0 for a small buffer.
 */
size_t ngv_fmt_ah(int64_t mah, char *buf, size_t n);

/**
 * @brief A tile's face for a temperature: blue (40, 110, 220) at 24C and
 *        below, green (25, 200, 120) at 35C, yellow (255, 200, 61) at 50C,
 *        red (255, 45, 85) at 70C and above, linear between the stops.
 * @param mdeg m°C.
 * @return The colour.
 */
gfx_color_t ngv_heat(int32_t mdeg);

/**
 * @brief A temperature as a tile writes it: "24C", "-5C", "105C", whole
 *        degrees rounded half away from zero, clamped to ±999C.
 * @param mdeg m°C.
 * @param buf Receives the text.  @param n Its size, 8 or more.
 * @return The length; 0 for a small buffer.
 */
size_t ngv_fmt_temp(int32_t mdeg, char *buf, size_t n);

/**
 * @brief The face a tile writes its reading at: 10 x 20 when it fits the
 *        tile, else 8 x 16, else 6 x 12 ("-128C").
 * @param t The text.
 * @return The face.
 */
const gfx_font_t *ngv_tile_font(const char *t);

/**
 * @brief The top bar's left text.
 * @param m The model.
 * @return The NAME; "RPN" without one or for NULL.
 */
const char *ngv_title(const ngv_model_t *m);

/**
 * @brief The current axis' gridline step for its top.
 * @param a_top The top, mA.
 * @return mA: 10A at 50A, 25A at 100A, 50A at 200A, 100A at 300A and 500A.
 */
int32_t ngv_grid_step(int32_t a_top);

/**
 * @brief Forget what the frame holds: the next ngv_render() draws all.
 * @param v The drawing's memory; NULL does nothing.
 */
void ngv_view_init(ngv_view_t *v);

/**
 * @brief Draw the parts of @p m that changed since the last call; all of
 *        it after ngv_view_init().
 * @param v The drawing's memory.
 * @param c The canvas, 320 x 240.
 * @param m The model.
 * @return The parts drawn; 0 when nothing changed or an argument is NULL.
 */
int ngv_render(ngv_view_t *v, gfx_canvas_t *c, const ngv_model_t *m);

#ifdef __cplusplus
}
#endif
