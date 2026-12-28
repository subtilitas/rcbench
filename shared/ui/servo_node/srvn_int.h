/**
 * @file
 * @brief SERVO NODE's state, layout and the functions its files share:
 *        srvn_screen.c (state, touches, the screen's table), srvn_gate.c
 *        (what is an OFF, a hold or refused), srvn_draw.c (the frame, the
 *        footer and the source list), srvn_tabs.c
 *        (CHANNELS, PASS, POWER and the channel view), srvn_graph_tab.c
 *        (GRAPH and the traces), srvn_log_tab.c (LOG) and srvn_bus_tab.c
 *        with srvn_bus_draw.c (BUS).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_cache.h"
#include "ui_text.h"
#include "srvn_bus.h"
#include "srvn_model.h"
#include "srvn_screen.h"
#include "srvn_test_run.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief The frame. @{ */
#define SN_TAB_X   12   /**< the first tab's left edge, px */
#define SN_TAB_Y   4    /**< the tabs' top, px */
#define SN_TAB_W   140  /**< a tab's width, px: 7 fill the row */
#define SN_TAB_H   40   /**< their height, px */
#define SN_TAB_TAP 48   /**< what takes a tab's press, px, from the body's top */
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
#define SN_CARD_KEY_UP 6 /**< a key at a card's foot is drawn so much over it, px */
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

/** @brief TEST. @{ */
#define SN_T_W     492  /**< the run's card's width, px */
#define SN_T_RX    508  /**< the channels' card's left edge, px */
#define SN_T_TAG_X 196  /**< a choice's tag's left edge, px */
#define SN_T_TAG_Y 146  /**< the first tag's top, px */
#define SN_T_TAG_P 54   /**< the tags' pitch, px */
#define SN_T_ROW_Y 146  /**< the first channel row's top, px */
#define SN_T_ROW_P 32   /**< the rows' pitch, px */
#define SN_T_ROW_H 30   /**< a row's height, px */
#define SN_T_LIST_RP 30 /**< the CHANNELS list's rows' pitch, px */
/** @} */

/** @brief BUS. @{ */
#define SN_B_ROW_Y  120 /**< the first row's top, px */
#define SN_B_FOOT_X 208 /**< the foot row's first button's left edge, px */
#define SN_B_PROG_W 120 /**< a programmer's button's width, px */
#define SN_B_ASK_X  162 /**< the question's card's left edge, px */
#define SN_B_ASK_Y  116 /**< its top, px */
#define SN_B_ASK_W  700 /**< its width, px */
#define SN_B_ASK_H  312 /**< its height, px */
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
    bool        off_any;     /**< an OFF was pressed on the node, within SRVN_OFF_HOLD_MS */
    uint32_t    off_ms;      /**< when its count came (view_ms) */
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
    struct {
        bool     known;      /**< a frame came on this link */
        bool     arm;        /**< ARMED, or its card waits */
        uint16_t fitted;     /**< the ports with a switch, all nine when it
                                  named none */
    } seen;                  /**< the node's last frame on this link, for the
                                  OFFs and leaving while no frame comes */
    ui_cache_t  drawn;       /**< the picture */
    unsigned    steps_drawn; /**< sn_test_steps_look() as last drawn */
} srvn_t;

/** @brief The screen's state (srvn_screen.c). */
extern srvn_t sn;

/**
 * @brief Whether a press on @p p at @p k acts on the press now: an OFF in
 *        its OFF state (RAIL OFF, DISARM, a port's OFF, ALL PORTS OFF).
 *        Linked without a current frame, every OFF is one: what is on is
 *        not known.
 * @param p The part.  @param k Its index.
 * @return true when a press on @p p at @p k acts on the press now.
 */
bool sn_is_off(srvn_part_t p, int k);

/**
 * @brief Whether a part is a 2s hold now.
 * @param p The part.  @param k Its index.
 * @return true when a part is a 2s hold now.
 */
bool sn_is_hold(srvn_part_t p, int k);

/**
 * @brief Why a part takes no press now.
 * @param p The part.  @param k Its index.
 * @return SRVN_WHY_OK when it takes one.
 */
srvn_why_t sn_why(srvn_part_t p, int k);

/**
 * @brief Whether the rail is on or on its way.
 * @return true for ON and STARTING.
 */
bool sn_rail_up(void);

/**
 * @brief The port a part names: k on POWER, the channel view's own.
 * @param p The part.  @param k Its index.  @return 0 to 8, or -1.
 */
int sn_port_of(srvn_part_t p, int k);

/**
 * @brief What counts while no frame comes, from the last frame of this
 *        link: the ports that may have a switch, all nine when the frame
 *        named none (the node had no word of its IOmcu), and whether leaving
 *        owes a SAFE.  Forgotten with the link.
 * @param v The new view.
 */
void sn_remember(const srv_view_t *v);

/**
 * @brief Whether leaving the screen sends SAFE: the node is ARMED, asks, or
 *        an ARM went out from this screen without a SAFE after it.  While it
 *        is linked and sends no frame its last one counts, and with none on
 *        this link a SAFE is owed.  A last frame that read SAFE owes none:
 *        the node arms only on an ARM of this link, and a SAFE takes the
 *        panel's own bench to SAFE too (srv_pair.h).
 * @return true when a SAFE goes out.
 */
bool sn_leave_owes_safe(void);

/**
 * @brief Whether the press is on part @p p at @p k.
 * @param p The part.  @param k Its index.
 * @return true when the press is on part @p p at @p k.
 */
bool sn_pressed(srvn_part_t p, int k);

/** @brief Whether TEST has steps of a run to show for a channel: its rows
 *         take a press.  @return true with one or more */
bool sn_test_steps(void);

/**
 * @brief The drawn key of a button at a card's foot: its press area less
 *        SN_CARD_KEY_UP px at the foot, clear of the card's edge and its cut
 *        corner.
 * @param p The part.
 * @return The key.
 */
gfx_rect_t sn_card_key(srvn_part_t p);

/** @brief The frame: tabs, rail strip, footer.  @param c The canvas. */
void sn_draw_frame(gfx_canvas_t *c);

/**
 * @brief A hold that switches on, arms or starts: ui_action_hold() with the
 *        screen's hold while the press is its own, an idle one else.
 * @param c The canvas.  @param p The part.  @param k Its index.
 * @param label Its label.  @param next What it holds once it has fired.
 */
void sn_draw_hold(gfx_canvas_t *c, srvn_part_t p, int k, const char *label,
                  ui_action_t next);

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
 * @brief A request into the screen's queue, as a control's: STALL with
 *        its threshold @p b; the rail's or a port's ON or a set point by
 *        a person's completed hold with its number; the others with 0.
 * @param kind srvn_req_kind_t.  @param on Its on.  @param a Its a.
 * @param b Its b.
 */
void sn_ask(srvn_req_kind_t kind, uint8_t on, uint16_t a, uint16_t b);

/**
 * @brief TEST's parts (srvn_test_tab.c): on the glass now.
 * @param p The part.  @return true while @p p is on the glass.
 */
bool sn_test_shown(srvn_part_t p);

/**
 * @brief How many of a TEST part there are now.
 * @param p The part.  @return Its count.
 */
int sn_test_count(srvn_part_t p);

/**
 * @brief Where a TEST part is (srvn_test_draw.c).
 * @param p The part.  @param k Its index.
 * @return Its box; an empty one for another part.
 */
gfx_rect_t sn_test_rect(srvn_part_t p, int k);

/**
 * @brief Whether a point is in the box of TEST's open list, its title and the
 *        gaps between its rows included: what the box covers takes no press.
 * @param x The point's x.  @param y Its y.  @return false with no list open.
 */
bool sn_test_list_at(int x, int y);

/**
 * @brief Whether a TEST part acts on the press now, with a list open as well:
 *        STOP TEST, HV SERVO's OFF.
 * @param p The part.  @param k Its index.
 * @return true when a TEST part acts on the press now, with a list open as
 *         well.
 */
bool sn_test_is_off(srvn_part_t p, int k);

/**
 * @brief Whether a TEST part is a 2s hold now.
 * @param p The part.  @param k Its index.
 * @return true when a TEST part is a 2s hold now.
 */
bool sn_test_is_hold(srvn_part_t p, int k);

/**
 * @brief Whether a TEST part takes its press now.
 * @param p The part.  @param k Its index.
 * @return SRVN_WHY_OK, else SRVN_WHY_NO_STATE (sn_test_refused() names it).
 */
srvn_why_t sn_test_why(srvn_part_t p, int k);

/**
 * @brief A refused TEST part's reason, in the band.
 * @param p The part.  @param k Its index.
 */
void sn_test_refused(srvn_part_t p, int k);

/**
 * @brief A hold's hint for a TEST part released before 2s.
 * @param p The part.  @return The text's id.
 */
int sn_test_hint(srvn_part_t p);

/** @brief A TEST part's OFF on its press.  @param p The part.  @param k Its index. */
void sn_test_off(srvn_part_t p, int k);

/** @brief A TEST part's hold fired.  @param p The part.  @param k Its index. */
void sn_test_hold(srvn_part_t p, int k);

/** @brief A TEST part's tap.  @param p The part.  @param k Its index. */
void sn_test_tap(srvn_part_t p, int k);

/**
 * @brief The view to TEST's run, every view.
 * @param v The view.  @param now_ms The clock, ms.
 */
void sn_test_view(const srv_view_t *v, uint32_t now_ms);

/** @brief TEST at the start: no run, no figures, the choices' defaults. */
void sn_test_reset(void);

/** @brief SERVO NODE left: a TEST run ends. */
void sn_test_leave(void);

/**
 * @brief The home tag on TEST: its list closes, then a channel's steps.
 * @return true when a level closed.
 */
bool sn_test_back(void);

/** @brief TEST's list covers the body.  @return true while it is open. */
bool sn_test_covered(void);

/** @brief SERVO > TEST's steps the tab names, a bit each and one over them.
 *  @return them; never 0 */
unsigned sn_test_steps_look(void);

/** @brief TEST.  @param c The canvas. */
void sn_draw_test(gfx_canvas_t *c);

/**
 * @brief TEST's state for the drawing.
 * @param chans Receives the channels a run takes now.
 * @param move Receives MOVE.  @param sag_mv Receives SAG LIMIT, mV.
 * @param hv Receives HV SERVO.  @param list Receives the open list: 0
 *        none, 1 CHANNELS, 2 MOVE, 3 SAG LIMIT.
 * @param steps_of Receives the channel whose steps show, -1 none.
 * @return The run.
 */
const snt_t *sn_test_state(uint16_t *chans, uint8_t *move, uint16_t *sag_mv,
                           bool *hv, uint8_t *list, int *steps_of);

/**
 * @brief The channels of TEST's table: the last run's while it runs or
 *        after its end, the choice before a run.
 * @return Bit k channel k.
 */
uint16_t sn_test_rows(void);

/**
 * @brief SAG LIMIT's value @p k, mV.
 * @param k The list's row.  @return It; 0 is OFF and past the list.
 */
uint16_t sn_test_sag(int k);

/**
 * @brief Whether START would be refused now.
 * @return true when START would be refused now.
 */
bool sn_test_start_refused(void);

/**
 * @brief BUS's inputs for its rows and READ ALL 9 (srvn_bus_tab.c).
 * @param in Receives them.  @param v The node's view.
 */
void sn_bus_in(snb_in_t *in, const srv_view_t *v);

/** @brief READ ALL 9.  @return It; never NULL. */
const snb_t *sn_bus_run(void);

/** @brief BUS's selected row, 0 to 8.  @return 0 to 8. */
int sn_bus_sel(void);

/** @brief BUS's question covers the body.  @return true while open. */
bool sn_bus_asking(void);

/**
 * @brief The question's line: `READ ALL 9 AT 5.00V SWITCHES S1,S2 OFF`.
 * @param buf Receives it.  @param n Its size.  @return buf.
 */
const char *sn_bus_ask_line(char *buf, size_t n);

/**
 * @brief Where a BUS part is (srvn_bus_draw.c).
 * @param p The part.  @param k Its index.
 * @return Its box; an empty one for another part.
 */
gfx_rect_t sn_bus_rect(srvn_part_t p, int k);

/** @brief BUS.  @param c The canvas. */
void sn_draw_bus(gfx_canvas_t *c);

/**
 * @brief The parts past CHANNELS' (TEST's and BUS's), each handed to its
 *        tab's own: sn_test_*() for TEST's, srvn_bus_tab.c's for BUS's.
 */

/** @brief Whether a part is on the glass now.  @param p The part.
 *  @return true when a part is on the glass now. */
bool sn_ext_shown(srvn_part_t p);

/**
 * @brief Whether the rail and every port are known to be off, the one state
 *        in which the guide may cover ALL PORTS OFF.  All of: the view
 *        fresh, the IOmcu there and not lost, the rail's STATE read and
 *        OFF, no RAIL and no RAIL_BUSY, no port on or wanted, no ON and no
 *        OFF open or late, no request queued, no part pressed, and neither
 *        TEST nor READ ALL 9.  What is not known counts as on: a node with
 *        board 3 or an IOmcu before protocol 4.44 gives no STATE.
 * @return true when all of it holds.
 */
bool sn_known_off(void);

/** @brief How many of a part there are.  @param p The part.  @return Its count. */
int sn_ext_count(srvn_part_t p);

/** @brief Where a part is.  @param p The part.  @param k Its index.  @return Its box. */
gfx_rect_t sn_ext_rect(srvn_part_t p, int k);

/** @brief Whether a part acts on the press now.  @param p The part.  @param k Its index.
 *  @return true when a part acts on the press now. */
bool sn_ext_is_off(srvn_part_t p, int k);

/** @brief Whether a part is a 2s hold now.  @param p The part.  @param k Its index.
 *  @return true when a part is a 2s hold now. */
bool sn_ext_is_hold(srvn_part_t p, int k);

/** @brief Whether a part takes its press.  @param p The part.  @param k Its index.  @return SRVN_WHY_OK, else SRVN_WHY_NO_STATE. */
srvn_why_t sn_ext_why(srvn_part_t p, int k);

/** @brief A refused part's reason in the band.  @param p The part.  @param k Its index. */
void sn_ext_refused(srvn_part_t p, int k);

/** @brief A hold's hint for a release before 2s.  @param p The part.  @return The text's id. */
int sn_ext_hint(srvn_part_t p);

/** @brief A part's OFF on its press.  @param p The part.  @param k Its index. */
void sn_ext_off(srvn_part_t p, int k);

/** @brief A part's hold fired.  @param p The part.  @param k Its index. */
void sn_ext_hold(srvn_part_t p, int k);

/** @brief A part's tap.  @param p The part.  @param k Its index. */
void sn_ext_tap(srvn_part_t p, int k);

/** @brief The view to TEST and BUS, every view.  @param v The view.  @param now_ms The clock, ms. */
void sn_ext_view(const srv_view_t *v, uint32_t now_ms);

/**
 * @brief An OFF of the frame or POWER taken on its press: RAIL OFF, ALL
 *        PORTS OFF or a port's OFF ends READ ALL 9 as LEAVE does.
 * @param p The part.
 */
void sn_ext_user_off(srvn_part_t p);

/** @brief TEST and BUS at the start. */
void sn_ext_reset(void);

/** @brief SERVO NODE left: a TEST run and READ ALL 9 end. */
void sn_ext_leave(void);

/** @brief The home tag: BUS's question, then TEST's levels close.  @return true when a level closed. */
bool sn_ext_back(void);

/** @brief Whether a list or the question covers the body.
 *  @return true when a list or the question covers the body. */
bool sn_ext_covered(void);

/** @brief A column of CHANNELS, PASS or BUS that the guide marks. */
typedef enum {
    SN_COL_IN = 0,   /**< CHANNELS: IN us and OUT us                   */
    SN_COL_CURRENT,  /**< CHANNELS: CURRENT, its bar and value         */
    SN_COL_PEAK,     /**< CHANNELS: PEAK                               */
    SN_COL_VOLT,     /**< CHANNELS: VOLT                               */
    SN_COL_DIFF,     /**< PASS: DIFF                                   */
    SN_COL_RATE,     /**< PASS: FRAME RATE                             */
    SN_COL_MISSED,   /**< PASS: MISSED and FRAMES                      */
    SN_COL_WIRE,     /**< BUS: ON THE WIRE                             */
    SN_COL_SESSION,  /**< BUS: SESSION / SERVO                         */
    SN_COL_BUS_PORT, /**< BUS: PORT                                    */
} sn_col_t;

/**
 * @brief Where a column's 9 rows are (srvn_tabs.c).
 * @param col The column.
 * @return Their box, in body coordinates.
 */
gfx_rect_t sn_col_rect(sn_col_t col);

/**
 * @brief Where a column of BUS is (srvn_bus_draw.c).
 * @param col SN_COL_WIRE, SN_COL_SESSION or SN_COL_BUS_PORT.
 * @return Its 9 rows' box, in body coordinates.
 */
gfx_rect_t sn_bus_col_rect(sn_col_t col);

/* --- help_srvn.c: the screen guide's pages (ui_help.h) ------------------ */

struct ui_help_page;

/**
 * @brief Whether a part is on the glass now: the tab's own, the frame's,
 *        the list's while it is open, and an OFF beside it.
 * @param p The part.  @return true when it is (srvn_screen.c).
 */
bool sn_shown(srvn_part_t p);

/**
 * @brief How many of a part there are.
 * @param p The part.  @return Its count (srvn_tabs.c).
 */
int sn_part_count(srvn_part_t p);

/**
 * @brief The guide's pages for the tab or the channel view shown: 0 while a
 *        list or the question of BUS is open, and without a page whose dock
 *        covers a part that stops.
 * @return The count.
 */
int srvn_help_count(void);

/**
 * @brief Page @p i of those srvn_help_count() counts.
 * @param i   The page, from 0.
 * @param out The page, filled.
 * @return False past the last page.
 */
bool srvn_help_page(int i, struct ui_help_page *out);

/**
 * @brief A text left in a box, vertically centered.
 * @param c The canvas.  @param r The box.  @param t The text.
 * @param f The face.  @param ink Its colour.  @param align GFX_ALIGN_*.
 */
void sn_text(gfx_canvas_t *c, gfx_rect_t r, const char *t,
             const gfx_font_t *f, gfx_color_t ink, gfx_align_t align);
