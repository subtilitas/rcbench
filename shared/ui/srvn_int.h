/**
 * @file
 * @brief SERVO NODE's state, layout and the functions its files share:
 *        srvn_screen.c (state, touches, the screen's table), srvn_draw.c
 *        (the frame, the footer and the source list) and srvn_tabs.c
 *        (CHANNELS, PASS, POWER and the channel view).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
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
#define SN_PLOT_N  200  /**< windows a trace keeps: 10s at 20 a second */
#define SN_PLOT_MS 10000u /**< a trace's span, ms: older samples are not drawn */
#define SN_GAP_MS  250u   /**< samples further apart are not joined, ms */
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

/** @brief A trace sample of no window. */
#define SN_NO_SAMPLE INT16_MIN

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
    uint16_t    last_num;    /**< the window packet last traced */
    bool        have_num;    /**< last_num holds one */
    int16_t     t_ma[RCNODE_SRV_CH][SN_PLOT_N];  /**< current traces, mA */
    int16_t     t_in[RCNODE_SRV_CH][SN_PLOT_N];  /**< pulse in, µs */
    int16_t     t_out[RCNODE_SRV_CH][SN_PLOT_N]; /**< pulse out, µs */
    uint32_t    t_ms[SN_PLOT_N];  /**< each sample's view time, ms */
    int         t_head;      /**< the next sample's index */
    int         t_n;         /**< samples kept */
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
 * @brief A trace sample's x in a plot, by its age (srvn_screen_trace_x()).
 * @param i The sample, 0 the oldest kept.  @param x0 The plot's left edge.
 * @param w Its width, pixels.
 * @return The x; -1 for a sample not kept or older than SN_PLOT_MS.
 */
int sn_trace_x(int i, int x0, int w);

/**
 * @brief Whether sample @p i is joined to the one before it: at most
 *        SN_GAP_MS apart.
 * @param i The sample, 0 the oldest kept.
 * @return False for the oldest and across a gap.
 */
bool sn_trace_joined(int i);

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

/**
 * @brief A text left in a box, vertically centered.
 * @param c The canvas.  @param r The box.  @param t The text.
 * @param f The face.  @param ink Its colour.  @param align GFX_ALIGN_*.
 */
void sn_text(gfx_canvas_t *c, gfx_rect_t r, const char *t,
             const gfx_font_t *f, gfx_color_t ink, gfx_align_t align);
