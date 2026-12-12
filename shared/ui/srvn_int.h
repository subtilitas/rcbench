/**
 * @file
 * @brief SERVO NODE's state, layout and the functions its files share:
 *        srvn_screen.c (state, touches, the screen's table), srvn_draw.c
 *        (the frame, the footer and the source list), srvn_tabs.c
 *        (CHANNELS, PASS, POWER and the channel view), srvn_graph_tab.c
 *        (GRAPH and the traces) and srvn_log_tab.c (LOG).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "srvn_model.h"
#include "srvn_screen.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief The frame. @{ */
#define SN_TAB_X   12   /**< the first tab's left edge, px */
#define SN_TAB_Y   4    /**< the tabs' top, px */
#define SN_TAB_W   144  /**< a tab's width, px: the full row's */
#define SN_TAB_H   40   /**< their height, px */
#define SN_TAB_GAP 4    /**< between two tabs, px */
#define SN_STRIP_Y 48   /**< the rail strip's top, px */
#define SN_STRIP_H 48   /**< its height, px: the RAIL button's */
#define SN_RAIL_W  160  /**< the RAIL button's width, px */
#define SN_BODY_Y  102  /**< the tabs' bodies' top, px */
#define SN_FLOOR   436  /**< their foot: UI_FOOTER_FLOOR, px */
#define SN_X0      8    /**< the body's left edge, px */
#define SN_X1      1016 /**< its right edge, px */
/** @} */

/** @brief CHANNELS. @{ */
#define SN_HEAD_H  16   /**< the column heads' line, px */
#define SN_ROW_Y   120  /**< the first row's top, px */
#define SN_ROW_P   35   /**< the rows' pitch, px */
#define SN_ROW_H   33   /**< a row's height, px */
#define SN_SRC_X   60   /**< the source tag's left edge, px */
#define SN_SRC_W   150  /**< its width, px */
/** @} */

/** @brief PASS. @{ */
#define SN_PROW_P  29   /**< the rows' pitch, px */
#define SN_PROW_H  27   /**< a row's height, px */
#define SN_BTN_Y   388  /**< the buttons' top on PASS and POWER, px */
#define SN_BTN_H   48   /**< their height, px */
/** @} */

/** @brief POWER. @{ */
#define SN_CARD_W  392  /**< the rail's card's width, px */
#define SN_TILE_X  408  /**< the first tile's left edge, px */
#define SN_TILE_W  200  /**< a tile's width, px */
#define SN_TILE_H  88   /**< its height, px */
#define SN_TILE_GX 4    /**< between two tiles across, px */
#define SN_TILE_GY 6    /**< between two tiles down, px */
#define SN_KEY_W   88   /**< -0.1 and +0.1, px */
#define SN_KEYS_Y  238  /**< their top, px */
/** @} */

/** @brief The channel view. @{ */
#define SN_CV_W    496  /**< its left card's width, px */
#define SN_CV_RX   512  /**< its right card's left edge, px */
#define SN_CV_BY   380  /**< its buttons' top, px */
/** @} */

/** @brief GRAPH. @{ */
#define SN_GT_W    332  /**< a tile's width, px */
#define SN_GT_H    90   /**< its height, px */
#define SN_GT_GAP  6    /**< between two tiles, px */
/** @} */

/** @brief LOG. @{ */
#define SN_LOG_W   500  /**< the file's card's width, px */
#define SN_LOG_RX  516  /**< the rows' card's left edge, px */
#define SN_LOG_ROWS 8   /**< rows the rows' card shows */
/** @} */

/** @brief The source list. @{ */
#define SN_LIST_X  262  /**< its left edge, px */
#define SN_LIST_Y  110  /**< its top, px */
#define SN_LIST_W  500  /**< its width, px */
#define SN_LIST_HEAD 44 /**< its title's line, px */
#define SN_LIST_RP 60   /**< its rows' pitch, px */
/** @} */

/** @brief The requests the screen keeps until the panel takes them. */
#define SN_QUEUE 16

/** @brief The screen's state, the frame task's. */
typedef struct {
    srv_view_t  view;        /**< the node as last handed in */
    uint32_t    view_ms;     /**< the clock it was taken at */
    srvn_tab_t  tab;         /**< the tab shown */
    int         chan;        /**< the channel view's channel, -1 closed */
    int         list;        /**< the source list's channel, -1 closed */
    srvn_part_t press;       /**< the part the press began on */
    int         press_k;     /**< its index */
    uint8_t     press_id;    /**< the press's contact */
    bool        have_press;  /**< a press is on a part */
    bool        press_hold;  /**< it began a hold */
    float       key_held_s;  /**< a set point key's time held */
    ui_hold_t   hold;        /**< the one hold of the screen */
    uint16_t    mv;          /**< the keys' set point, mV; 0 unread */
    bool        mv_raise;    /**< mv waits for the raise's hold */
    bool        mv_pend;     /**< mv is written and not yet read back */
    uint32_t    mv_pend_ms;  /**< the write's view time (view_ms) */
    srvn_req_t  q[SN_QUEUE]; /**< the requests but the OFFs, oldest first */
    int         qn;          /**< their count */
    bool        off_safe;    /**< SAFE owed to the panel */
    bool        off_rail;    /**< the rail's OFF owed */
    uint16_t    off_ports;   /**< port OFFs owed, bit k port k */
    uint16_t    off_src;     /**< SOURCE OFF owed, bit k channel k */
    bool        arm_asked;   /**< an ARM went out since the screen was entered
                                  and no SAFE after it */
    bool        seq_known;   /**< op_seq and seq_end hold this link's */
    uint8_t     op_seq;      /**< the window packet's op_seq last seen */
    uint8_t     seq_end;     /**< the rail packet's seq_end last seen */
    uint32_t    trips;       /**< the trips last seen */
    srv_win_cursor_t cur;    /**< the packets taken from the view's ring */
    srvn_graph_t graph;      /**< the traces */
    srvn_span_t span;        /**< GRAPH's span */
    srvn_gq_t   gq;          /**< GRAPH's quantity */
    bool        shared;      /**< GRAPH's scale: one for all 9 */
    srv_log_t   log;         /**< RSRVnnn.CSV */
    srv_log_io_t log_io;     /**< where its rows go */
    void      (*log_card)(void *ctx, srv_log_card_t *out); /**< the
                                  logger's word; NULL none */
    void       *log_ctx;     /**< log_card's */
    srv_log_card_t last;     /**< the logger's word on the last log that
                                  has a file: GRAPH opens it */
    srv_win_rec_t rows[SN_LOG_ROWS]; /**< the last packets, for LOG */
    int         rows_n;      /**< packets in rows, the newest last */
    int         log_k;       /**< the channel LOG's rows show */
    unsigned    drawn_mask;  /**< the buffers that hold the frame */
} srvn_t;

/** @brief The screen's state (srvn_screen.c). */
extern srvn_t sn;

/**
 * @brief Whether a press on @p p at @p k acts on the press now: an OFF in
 *        its OFF state (RAIL OFF, DISARM, a port's OFF, ALL PORTS OFF).
 * @param p The part.  @param k Its index.  @return true when it does.
 */
bool sn_is_off(srvn_part_t p, int k);

/**
 * @brief Whether a part is a 2s hold now.
 * @param p The part.  @param k Its index.  @return true when it is.
 */
bool sn_is_hold(srvn_part_t p, int k);

/**
 * @brief Why a part takes no press now.
 * @param p The part.  @param k Its index.
 * @return SRVN_WHY_OK when it takes one.
 */
srvn_why_t sn_why(srvn_part_t p, int k);

/**
 * @brief Whether the press is on part @p p at @p k.
 * @param p The part.  @param k Its index.  @return true when it is.
 */
bool sn_pressed(srvn_part_t p, int k);

/** @brief The frame: tabs, rail strip, footer.  @param c The canvas. */
void sn_draw_frame(gfx_canvas_t *c);

/** @brief The source list over the body.  @param c The canvas. */
void sn_draw_list(gfx_canvas_t *c);

/**
 * @brief A source tag: PASS-THROUGH cyan, BENCH amber, OFF grey, "--".
 * @param c The canvas.  @param r Its box.  @param k The channel.
 * @param tappable It takes a tap now: drawn raised.
 */
void sn_draw_src(gfx_canvas_t *c, gfx_rect_t r, unsigned k, bool tappable);

/** @brief CHANNELS.  @param c The canvas. */
void sn_draw_channels(gfx_canvas_t *c);

/** @brief PASS.  @param c The canvas. */
void sn_draw_pass(gfx_canvas_t *c);

/** @brief POWER.  @param c The canvas. */
void sn_draw_power(gfx_canvas_t *c);

/** @brief The channel view.  @param c The canvas. */
void sn_draw_channel(gfx_canvas_t *c);

/** @brief GRAPH.  @param c The canvas. */
void sn_draw_graph(gfx_canvas_t *c);

/** @brief LOG.  @param c The canvas. */
void sn_draw_log(gfx_canvas_t *c);

/**
 * @brief A trace of one bucket span into a box: a line between joined
 *        buckets with values, a point for one alone, nothing over a gap.
 * @param c The canvas.  @param r The box.  @param s The span.
 * @param k The channel.  @param q The quantity.
 * @param lo The box's bottom value.  @param hi Its top value.
 * @param ink The trace's colour.
 */
void sn_draw_trace(gfx_canvas_t *c, gfx_rect_t r, srvn_span_t s, unsigned k,
                   srvn_q_t q, int lo, int hi, gfx_color_t ink);

/**
 * @brief Where a GRAPH or LOG part is, in body coordinates.
 * @param p The part.  @param k Its index.
 * @return Its box; an empty one for a part of neither tab.
 */
gfx_rect_t sn_gl_rect(srvn_part_t p, int k);

/**
 * @brief The line the LOG tab's state says, and its colour.
 * @param buf Receives it.  @param n Its size.  @param ink Receives the colour.
 * @return buf.
 */
const char *sn_log_state(char *buf, size_t n, gfx_color_t *ink);

/**
 * @brief A text left in a box, vertically centered.
 * @param c The canvas.  @param r The box.  @param t The text.
 * @param f The face.  @param ink Its colour.  @param align GFX_ALIGN_*.
 */
void sn_text(gfx_canvas_t *c, gfx_rect_t r, const char *t,
             const gfx_font_t *f, gfx_color_t ink, gfx_align_t align);
