/**
 * @file node_srv_view.h
 * @brief The servo node's screen without hardware: its model, built from
 *        the node's view of the IOmcu (node_srv.h), the 10s current traces
 *        and peaks, the layout of the overview and the channel view, and
 *        the texts.  Pure C, under the host suite (test_node_srv_view,
 *        tools/render_node.py); node_srv_draw.c draws it, node_srv_disp.c
 *        runs it.
 *
 * The boot splash (node_srv_spl.h) shows for 10s after every start; the
 * overview follows.  The screen is 320 x 240, landscape (PLAN 3.4, from the
 * approved mock-up):
 *
 * | Part | Box | Content |
 * | --- | --- | --- |
 * | band | 0, 0, 320, 22 | `REMOTE SERVO` from x 8; the link dot at x 180 and its word from x 187; the state pill at x 256, 60 x 14; no button |
 * | graph | 4, 26, 312, to 4px above the tiles | the rail strip on top (RAIL button, the rail's state, why, VIN, the total current), under it each active channel's current over 10s |
 * | tiles, 1 to 3 active | one row, 62px high, (312 - 3(n - 1)) / n wide: 312, 154 or 155, 102 | label, voltage, pulse out, current, PK |
 * | tiles, 4 to 9 active | 3 a row, 40px high, 102px wide, 3px gaps | label, voltage, pulse out, current |
 *
 * The tiles end 4px above the screen's foot.  The graph is 144px high
 * with 0 to 3 active channels (y 26 to 170), 123px with 4 to 6 (y 26 to
 * 149) and 80px with 7 to 9 (y 26 to 106).  Two tiles in a row are 154 and
 * 155px wide: the 0.5px of the mock-up go to the second.
 *
 * Active, as the IOmcu decides it for the rail (active_ports() of
 * iomcu_rsn.c, rsn9_glue_active()): PASS-THROUGH on PASS (board 3, board
 * 4 from protocol 4.46), a slot
 * of OUTPUTS bound to the output's pin, or a programming port of PROG with
 * a function on it (`S3 PG`).  SOURCE BENCH, every channel's at the
 * IOmcu's start, is not active by itself.  Nothing is drawn until every
 * page the screen reads has been read since the last IDENTITY.  Only active
 * channels have a tile and a trace; the tiles close up.  A port whose
 * PORT_ON bit is clear shows `PWR OFF` in place of its voltage.  A throttle
 * (node_srv_bind.h) has no trace; its tile's label carries the protocol
 * (`S3 D600`), the pulse's place the throttle (`42%`) and the current's
 * place the speed from BENCH (`12340rpm`).  With no active channel the tile
 * area reads `NO ACTIVE OUTPUT` in amber; before the IOmcu is taken or
 * while it is lost it names that.
 *
 * The channel view, a tap on a tile: the band, then the output's name and
 * GPIO (`S3 GP20`), its source, and pulse in, pulse out, frame rate,
 * missed frames, current, peak, voltage and port power.  Its foot row, 48px
 * high, holds BACK (x 8, 96 wide), RAIL (x 112) and PORT (x 216), each 96
 * wide.
 *
 * The rail (node_srv_rail.h): the RAIL button at the graph's top left in
 * the overview and at the channel view's foot, and the channel view's PORT
 * button for an output with a port switch (FITTED).  An ON is a 2s hold
 * on its button (`HOLD 2s: RAIL ON`, `HOLD 2s: PORT ON`); an OFF acts on
 * the press (`RAIL OFF`, `PORT OFF`).  The node judges and sends it
 * (node_srv_post_power()); a refused ON shows in the band for
 * NSS_NOTE_MS.
 *
 * Board 3, and board 4 from protocol 4.46, measure each output's pulse
 * (PASS OUT_US); board 4 before 4.46 shows the pulse its PWM slot is
 * commanded to while ARMED (nsb_pulse_us()) and nothing for pulse in,
 * frame rate and missed frames.
 *
 * The ARM card: an ARM from a central (node_srv_ask.h) covers the screen
 * under the band with `ARM REQUEST`, the central's address, what it arms,
 * `HOLD 2s: ARM` with the hold's bar, and the seconds left.  A 2s hold
 * anywhere on it arms; a press that ends before closes it; nothing under
 * it takes a touch while it shows.  An ACCEPT from a central
 * (RCNODE_OP_SRV_ACCEPT) shows the same card as `ACCEPT THIS PANEL`,
 * `ARMS NOTHING` and `HOLD 2s: ACCEPT`: its hold accepts the link and ends
 * a latch.
 *
 * Texts are English unless a linked panel wrote LANG German.  SAFE,
 * ARMED, FAILSAFE, STANDALONE, PASS-THROUGH and BENCH stay English.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "node_srv.h"
#include "node_srv_bind.h"
#include "node_srv_bond.h"
#include "node_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The screen and its parts, px. @{ */
#define NSS_W          320  /**< width */
#define NSS_H          240  /**< height */
#define NSS_BAND_H      22  /**< the band */
#define NSS_TITLE_X      8  /**< the title's left edge */
#define NSS_DOT_X      180  /**< the link dot's center */
#define NSS_LINK_X     187  /**< the link word's left edge */
#define NSS_PILL_X     256  /**< the state pill's left edge */
#define NSS_PILL_Y       4  /**< its top */
#define NSS_PILL_W      60  /**< its width */
#define NSS_PILL_H      14  /**< its height */
#define NSS_GX           4  /**< the graph's left edge */
#define NSS_GY          26  /**< its top */
#define NSS_GW         312  /**< its width */
#define NSS_GAP          3  /**< between tiles */
#define NSS_FOOT         4  /**< under the tiles, and between graph and tiles */
#define NSS_TILE_BIG    62  /**< a tile's height with 1 to 3 active */
#define NSS_TILE_SMALL  40  /**< with 4 to 9 */
#define NSS_PLOT_X      32  /**< the traces' first column */
#define NSS_PLOT_R     308  /**< the column after their last */
#define NSS_PLOT_TOP    34  /**< the traces' top under the graph's top */
#define NSS_STRIP_X    116  /**< the rail strip's texts' left edge */
#define NSS_RAIL_X       6  /**< the RAIL button's left edge in the overview */
#define NSS_RAIL_Y      28  /**< its top */
#define NSS_RAIL_W     104  /**< its width */
#define NSS_RAIL_H      24  /**< its height */
#define NSS_CV_ROW_Y    54  /**< the channel view's first row */
#define NSS_CV_PITCH    33  /**< its rows' pitch */
#define NSS_FOOT_H      48  /**< the foot row's buttons' height: BACK, and the channel view's RAIL and PORT */
#define NSS_CV_BTN_Y   (NUI_FOOT_BOTTOM - NSS_FOOT_H) /**< the channel view's buttons' top */
#define NSS_CV_BTN_H   NSS_FOOT_H /**< their height */
#define NSS_CV_BTN_W   NUI_FOOT_W /**< their width */
#define NSS_CV_RAIL_X  (NUI_FOOT_X + NUI_FOOT_P) /**< its RAIL button's left edge: slot 1 */
#define NSS_CV_PORT_X  (NUI_FOOT_X + 2 * NUI_FOOT_P) /**< its PORT button's left edge: slot 2 */
#define NSS_ZONE_PAD     4  /**< a button's touch zone past its edges */
#define NSS_TAP_MIN     48  /**< the smallest touch target, px: the panel's UI_TAP_MIN */
#define NSS_PLOT_FOOT    6  /**< their foot over the graph's foot */
/** @} */

/** @brief The traces: 200 windows of 50ms, 10s. */
#define NSS_TRACE_N 200u
/** @brief A frame of the screen, ms: 10 a second. */
#define NSS_FRAME_MS 100u
/** @brief How long a refused ON shows in the band, ms. */
#define NSS_NOTE_MS 3000u

/** @brief What a press that runs into a hold does at 2s. */
typedef enum {
    NSS_HOLD_PEAKS = 0, /**< resets the peaks: the MENU's RESET PEAKS */
    NSS_HOLD_RAIL,      /**< RAIL 1: the RAIL button's bar */
    NSS_HOLD_PORT,      /**< the port's PORT_WANT bit: the PORT button's bar */
    NSS_HOLD_NONE,      /**< nothing: an OFF button, or one that cannot act */
    NSS_HOLD_ASK,       /**< the ARM card's ARM: its bar */
    NSS_HOLD_B_PAIR,    /**< the BOND screen's PAIR */
    NSS_HOLD_B_FORGET,  /**< its FORGET ALL */
    NSS_HOLD_B_APP,     /**< its APP MODE switch */
    NSS_HOLD_B_SAME,    /**< its SAME NUMBER in the comparison */
    NSS_HOLD_RESTART,   /**< the MENU's RESTART */
} nss_hold_t;

/** @brief The page over the overview and the channel view. */
typedef enum {
    NSS_PG_MAIN = 0,  /**< the overview, or the channel view of `view` */
    NSS_PG_MENU,      /**< MENU (node_srv_menu.h) */
    NSS_PG_BOND,      /**< BOND (node_srv_bscr.h) */
    NSS_PG_INFO,      /**< NODE INFO */
    NSS_PG_LANG,      /**< LANGUAGE */
    NSS_PG_BRIGHT,    /**< BRIGHTNESS */
    NSS_PG_SPLASH,    /**< the boot splash (node_srv_spl.h) */
    NSS_PG_COUNT,     /**< the count */
} nss_page_t;

/** @brief The node's own screen settings (node_srv_uiset.h). */
typedef enum {
    NSS_LANG_PANEL = 0, /**< the linked panel's language, English without one */
    NSS_LANG_EN,        /**< English */
    NSS_LANG_DE,        /**< German */
    NSS_LANG_COUNT,     /**< the count */
} nss_lang_set_t;

/** @brief What the screen keeps across nss_build(): the page, the settings
 *  and the node's own identity. */
typedef struct {
    uint8_t page;        /**< nss_page_t */
    bool    back_down;   /**< a press on the BACK button runs: it shows pressed */
    uint32_t t_splash;   /**< when the splash started, ms */
    int16_t  splash_w;   /**< the splash's bar, px; see nsp_step() */
    uint8_t lang_set;    /**< nss_lang_set_t */
    uint8_t bright;      /**< the backlight, percent: 25, 50, 75 or 100 */
    char    name[24];    /**< the node's advertised name, "" not known */
    char    fw[24];      /**< the node's firmware, RCBENCH_VERSION_STRING */
    bool    addr_ok;     /**< addr is known */
    uint8_t addr[6];     /**< the node's own address, least significant byte first */
} nss_ui_t;

/** @brief What drives an active channel. */
typedef enum {
    NSS_SRC_PASS = 0, /**< PASS-THROUGH: the receiver's pulse, boards 3 and 4 */
    NSS_SRC_BENCH,    /**< BENCH: the bank's output */
    NSS_SRC_THROTTLE, /**< a throttle of the bank */
    NSS_SRC_PROG,     /**< a programming port's pin: a session or its pulse */
} nss_src_t;

/** @brief The band's word for the link. */
typedef enum {
    NSS_LINK_STANDALONE = 0, /**< no panel since the start */
    NSS_LINK_LINKED,         /**< a panel */
    NSS_LINK_PANEL_LOST,     /**< latched: the keep-alive or the BLE link lost */
    NSS_LINK_STOP,           /**< latched: STOP */
    NSS_LINK_IOMCU_LOST,     /**< no answer from the IOmcu for 1000ms */
} nss_link_t;

/** @brief The state pill. */
typedef enum {
    NSS_PILL_SAFE = 0, /**< SAFE */
    NSS_PILL_ARMED,    /**< ARMED, in red: an output drives */
    NSS_PILL_FAILSAFE, /**< FAILSAFE: the IOmcu acted on its own */
} nss_pill_t;

/** @brief Why the tile area holds no tile. */
typedef enum {
    NSS_DATA_OK = 0,   /**< the IOmcu taken: tiles, or NO ACTIVE OUTPUT */
    NSS_DATA_WAIT,     /**< no IOmcu taken since the start */
    NSS_DATA_LOST,     /**< the IOmcu lost */
} nss_data_t;

/** @brief One active channel as the screen shows it. */
typedef struct {
    uint8_t  k;          /**< the output, 0 to 8 (S1 to S9) */
    uint8_t  src;        /**< nss_src_t */
    uint8_t  gpio;       /**< its GPIO; 0xFF not known */
    bool     pwr_off;    /**< PORT_ON's bit clear: `PWR OFF` */
    bool     rx_lost;    /**< PASS-THROUGH with the input lost: `RX LOST` */
    bool     have_i;     /**< a window with current samples */
    bool     have_v;     /**< a window with voltage samples */
    int32_t  ma;         /**< the window's mean current, mA */
    int32_t  peak_ma;    /**< the highest since the last reset, mA */
    uint16_t mv;         /**< the window's mean bus voltage, mV */
    uint16_t out_us;     /**< pulse out, µs; 0 none */
    uint16_t in_us;      /**< pulse in, µs; 0 none */
    uint16_t period_us;  /**< the input's frame period, µs; 0 not known */
    uint16_t missed;     /**< frames missed since PASS_STAT's reset */
    char     proto[8];   /**< a throttle's protocol, `D600` */
    bool     sw;         /**< a port switch (FITTED): the PORT button acts */
    bool     want;       /**< its PORT_WANT bit */
    uint8_t  thr_pct;    /**< a throttle's THROTTLE, 0 to 100% */
    bool     rpm_ok;     /**< BENCH has a speed */
    uint32_t rpm;        /**< it */
} nss_chan_t;

/** @brief What the screen shows. */
typedef struct {
    uint8_t    lang;       /**< RCNODE_LANG_* */
    uint8_t    link;       /**< nss_link_t */
    uint8_t    pill;       /**< nss_pill_t */
    uint8_t    data;       /**< nss_data_t */
    uint8_t    board;      /**< IDENTITY's board, 0 none */
    bool       measured;   /**< the IOmcu serves PASS (node_srv_view_pass()):
                                the pulses are measured */
    uint8_t    n;          /**< active channels */
    nss_chan_t ch[NSB_OUTS]; /**< them, S1 first */
    bool       top_ok;     /**< the rail's voltage is known */
    uint16_t   top_mv;     /**< it: board 3 the PD mini's, board 4 RAIL_V */
    int32_t    top_ma;     /**< the active channels' current together, mA */
    uint32_t   skipped;    /**< sense windows not read since the last peak reset */
    int8_t     view;       /**< -1 the overview, else the output (0 to 8) of the
                                channel view; nss_build() sets -1 when that
                                output is no longer active */
    uint16_t   hold_pm;    /**< the hold's progress, per mille */
    uint8_t    hold_on;    /**< nss_hold_t of the press running */
    int8_t     hold_k;     /**< the output of the press's PORT hold, -1 none */
    uint8_t    hold_seq;   /**< the ARM card the press's NSS_HOLD_ASK started on */
    uint8_t    rail;       /**< nsr_state_t */
    bool       rail_asked; /**< RAIL reads 1, the screen's RAIL ON is under way, or board 3's
                                PD mini the screen switched on is on: the RAIL button
                                switches it off.  While data is not NSS_DATA_OK also when
                                POWER is unread; else the button has no action */
    bool       rail_mv_ok; /**< rail_mv is known */
    uint16_t   rail_mv;    /**< board 4 RAIL_V, board 3 the PD mini's output, mV */
    bool       vin_ok;     /**< vin_mv is known */
    uint16_t   vin_mv;     /**< board 4 VIN, board 3 the PD mini's input, mV */
    bool       on_ok;      /**< a panel linked and the IOmcu taken: the ON
                                buttons are lit (the node still judges) */
    char       rail_why[32]; /**< why off or failed (nsr_why()), or `PD MINI OFF` */
    char       note[48];   /**< a refused ON (nsr_note_text()); "" none */
    bool       ask;        /**< the ARM card covers the screen under the band */
    uint8_t    ask_seq;    /**< its number, for the hold's post */
    uint16_t   ask_roles;  /**< the ARM value it asks for */
    bool       ask_accept; /**< an ACCEPT card: accepts the link, arms nothing */
    bool       ask_run;    /**< a RUN card: its hold arms for the whole run (node_srv_grant.h) */
    uint8_t    ask_addr[6]; /**< the asking central, least significant byte first */
    uint8_t    ask_left_s; /**< its seconds left */
    bool       run_free;   /**< an SRV_RUN begin of a bonded link in APP MODE
                                takes no card (nsg_free()) */
    bool       ask_bonded; /**< the asking central's link is a bond */
    bool       ports_on;   /**< POWER's PORT_ON has a port on: the BOND screen's
                                ALL OFF shows (with rail_asked) */
    bool       power_live; /**< POWER is read and reports the rail or a port on, or a RAIL
                                ON is under way, whatever the other pages hold: the splash
                                ends (node_srv_spl.h) */
    nss_ui_t   ui;         /**< the page, the settings, the node's name and address */
    uint8_t    lang_panel; /**< the linked panel's language, RCNODE_LANG_* */
    uint8_t    io_major;   /**< IDENTITY's protocol major, 0 none */
    uint8_t    io_minor;   /**< its minor */
    uint8_t    io_fw[3];   /**< IDENTITY's firmware: major, minor, patch */
    uint16_t   io_rc;      /**< its rc: 0 final, 1 to 255, NODE_SRV_RC_UNKNOWN when not reported */
    uint8_t    io_hb;      /**< node_srv_hb_t: whether the IOmcu's STATUS shows the heartbeat line alive */
    node_bond_view_t bond; /**< the bond as the BOND screen and the band show it */
} nss_model_t;

/** @brief The traces and the peaks, fed from the sense windows. */
typedef struct {
    int16_t  ma[NSB_OUTS][NSS_TRACE_N]; /**< each output's mean current, mA, a ring */
    uint16_t head;                      /**< the next sample's index */
    uint16_t count;                     /**< samples held, up to NSS_TRACE_N */
    bool     seen;                      /**< a window number was taken */
    uint16_t win;                       /**< the last window number taken */
    uint16_t id_gen;                    /**< the view's id_gen it was taken under */
    int32_t  peak[NSB_OUTS];            /**< each output's highest, mA */
    uint32_t skipped;                   /**< windows not read since the last peak reset */
} nss_trace_t;

/**
 * @brief No samples, no peaks.
 * @param t The traces.
 */
void nss_trace_init(nss_trace_t *t);

/**
 * @brief Take the sense windows of @p v when their number moved: each
 *        output's mean current into its ring, its highest into its peak.
 *        A window without current samples counts 0.  The windows between
 *        the last number taken and this one were not read: they count in
 *        skipped, their peaks are not seen, and the ring holds this sample
 *        for each of them.  After a new IDENTITY (the view's id_gen moved)
 *        the trace starts again empty: the IOmcu's window numbers start
 *        again too.
 * @param t The traces.
 * @param v The node's view.
 * @return true when a sample was taken.
 */
bool nss_trace_take(nss_trace_t *t, const node_srv_view_t *v);

/**
 * @brief Reset every peak; the traces stay.
 * @param t The traces.
 */
void nss_trace_reset_peaks(nss_trace_t *t);

/**
 * @brief Sample @p i of output @p k, oldest first.
 * @param t The traces.
 * @param k The output.
 * @param i 0 to count - 1.
 * @return mA.
 */
int32_t nss_trace_at(const nss_trace_t *t, unsigned k, unsigned i);

/**
 * @brief The link's state as one number: the panel, the IOmcu lost, taken,
 *        the STOP flag and the IDENTITYs taken.  A press running when it
 *        changes is ended (nss_touch_cancel()), so a hold that spans a
 *        loss or a new link never completes.
 * @param v The view.
 * @return The key.
 */
uint32_t nss_link_key(const node_srv_view_t *v);

/**
 * @brief The screen's language: the node's own choice, or with
 *        NSS_LANG_PANEL (and any value out of range) the linked panel's,
 *        English while no panel is linked.
 * @param set    nss_lang_set_t, the node's LANGUAGE.
 * @param linked A panel is linked.
 * @param panel  The panel's language, RCNODE_LANG_*.
 * @return RCNODE_LANG_EN or RCNODE_LANG_DE.
 */
uint8_t nss_lang_pick(uint8_t set, bool linked, uint8_t panel);

/** @brief Why RESTART is refused (nss_restart_check()). */
typedef enum {
    NSS_RS_OK = 0,   /**< it may restart */
    NSS_RS_NOT_SAFE, /**< not SAFE: ARMED or FAILSAFE */
    NSS_RS_DATA,     /**< the IOmcu's pages are not read, or the IOmcu is lost */
    NSS_RS_RAIL,     /**< the rail is on, asked or under way */
    NSS_RS_PORT,     /**< a port is on */
    NSS_RS_CARD,     /**< an ARM card is open */
} nss_rs_t;

/**
 * @brief Whether the node may restart now, from the view the control task
 *        owns: the same conditions as nsm_restart_ok() on the model, and
 *        no ARM card open.
 * @param v The view, as of the control task's last step.
 * @return NSS_RS_OK, else the first condition that fails.
 */
nss_rs_t nss_restart_check(const node_srv_view_t *v);

/**
 * @brief A refusal's words for the log.
 * @param r nss_restart_check()'s result.
 * @return The text.
 */
const char *nss_restart_why(nss_rs_t r);

/**
 * @brief Build the model from the node's view.
 * @param m     Receives the model; view, hold_pm, hold_on, hold_k, hold_seq, note,
 *              ui and bond are kept; ask_bonded follows bond; lang follows
 *              ui.lang_set and @p lang (nss_lang_pick()).
 * @param v     The node's view.
 * @param t     The traces and peaks.
 * @param lang  RCNODE_LANG_*, taken while a panel is linked.
 */
void nss_build(nss_model_t *m, const node_srv_view_t *v,
               const nss_trace_t *t, uint8_t lang);

/**
 * @brief A tile's box.
 * @param n The active channels, 1 to 9.
 * @param i The tile, 0 to n - 1.
 * @return The box; empty for an index out of range.
 */
gfx_rect_t nss_tile_rect(unsigned n, unsigned i);

/**
 * @brief The graph's box for @p n active channels, 0 to 9.
 * @param n The active channels.
 * @return The box.
 */
gfx_rect_t nss_graph_rect(unsigned n);

/**
 * @brief The tile area's box: from the graph's foot + 4 to the screen's
 *        foot - 4.
 * @param n The active channels.
 * @return The box.
 */
gfx_rect_t nss_tiles_rect(unsigned n);

/**
 * @brief The tile under a point.
 * @param n The active channels.
 * @param x Screen px.
 * @param y Screen px.
 * @return The tile's index, -1 for none.
 */
int nss_hit_tile(unsigned n, int x, int y);

/**
 * @brief The RAIL button's box: the overview's at the graph's top left,
 *        the channel view's at its foot.
 * @param chan The channel view.
 * @return The box.
 */
gfx_rect_t nss_rail_rect(bool chan);

/**
 * @brief The BACK button's box: slot 0 of the foot row, NSS_FOOT_H high, on
 *        the channel view and on every page of MENU.
 * @return The box.
 */
gfx_rect_t nss_back_rect(void);

/**
 * @brief The channel view's PORT button's box.
 * @return The box.
 */
gfx_rect_t nss_port_rect(void);

/**
 * @brief The ARM card's HOLD 2s: ARM box, which draws the hold's bar; the
 *        hold counts anywhere on the card but RAIL OFF.
 * @return The box.
 */
gfx_rect_t nss_ask_hold_rect(void);

/**
 * @brief The ARM card's RAIL OFF button, drawn while the rail is asked
 *        for (rail_asked): the card covers the overview's.
 * @return The box.
 */
gfx_rect_t nss_ask_rail_rect(void);

/**
 * @brief Whether a point is in a button's touch zone: its box and
 *        NSS_ZONE_PAD around it, below the band.
 * @param r The button's box.
 * @param x Screen px.
 * @param y Screen px.
 * @return true inside.
 */
bool nss_in_zone(gfx_rect_t r, int x, int y);

/**
 * @brief The graph's top for the largest current it shows: the first of
 *        1A, 2A, 3A, 5A, 10A, 20A, 30A at or above it, 30A at most.
 * @param ma The largest current, mA.
 * @return The top, mA.
 */
int32_t nss_scale_ma(int32_t ma);

/**
 * @brief A pulse as the screen writes it: "1497us"; "--" for 0.
 * @param us  µs.
 * @param buf Receives the text.  @param n Its size, 8 or more.
 * @return The length; 0 for a small buffer.
 */
size_t nss_fmt_us(uint16_t us, char *buf, size_t n);

/**
 * @brief A current: "0.42A" with two decimals under 10A, "12.4A" with
 *        one under 100A, "123A"; signed; ±999A at most.
 * @param ma  mA.
 * @param buf Receives the text.  @param n Its size, 8 or more.
 * @return The length; 0 for a small buffer.
 */
size_t nss_fmt_a(int32_t ma, char *buf, size_t n);

/**
 * @brief A voltage: "6.02V", two decimals, 0.00V to 99.99V.
 * @param mv  mV.
 * @param buf Receives the text.  @param n Its size, 8 or more.
 * @return The length; 0 for a small buffer.
 */
size_t nss_fmt_v(uint32_t mv, char *buf, size_t n);

/** @brief The screen's words. */
typedef enum {
    NSS_T_TITLE = 0,    /**< REMOTE SERVO */
    NSS_T_LINKED,       /**< LINKED */
    NSS_T_STANDALONE,   /**< STANDALONE */
    NSS_T_PANEL_LOST,   /**< PANEL LOST */
    NSS_T_STOP,         /**< STOP */
    NSS_T_IOMCU_LOST,   /**< IOMCU LOST */
    NSS_T_SAFE,         /**< SAFE */
    NSS_T_ARMED,        /**< ARMED */
    NSS_T_FAILSAFE,     /**< FAILSAFE */
    NSS_T_NO_OUTPUT,    /**< NO ACTIVE OUTPUT */
    NSS_T_WAIT,         /**< WAITING FOR IOMCU */
    NSS_T_LOST_AREA,    /**< IOMCU LOST: NO READINGS */
    NSS_T_PWR_OFF,      /**< PWR OFF */
    NSS_T_PWR_OFF_SHORT, /**< OFF: PWR OFF where the label leaves no room */
    NSS_T_PROG,         /**< PROGRAMMING PORT */
    NSS_T_SKIPPED,      /**< SKIPPED: windows the poll did not read */
    NSS_T_RX_LOST,      /**< RX LOST */
    NSS_T_RESET_PEAKS,  /**< RESET PEAKS */
    NSS_T_PASS,         /**< PASS-THROUGH */
    NSS_T_BENCH,        /**< BENCH */
    NSS_T_PULSE_IN,     /**< PULSE IN */
    NSS_T_PULSE_OUT,    /**< PULSE OUT */
    NSS_T_FRAME_RATE,   /**< FRAME RATE */
    NSS_T_MISSED,       /**< MISSED */
    NSS_T_CURRENT,      /**< CURRENT */
    NSS_T_PEAK,         /**< PEAK */
    NSS_T_VOLTAGE,      /**< VOLTAGE */
    NSS_T_PORT,         /**< PORT POWER */
    NSS_T_ON,           /**< ON */
    NSS_T_OFF,          /**< OFF */
    NSS_T_THROTTLE,     /**< THROTTLE */
    NSS_T_SPEED,        /**< SPEED */
    NSS_T_RAIL_ON,      /**< HOLD 2s: RAIL ON */
    NSS_T_RAIL_OFF,     /**< RAIL OFF */
    NSS_T_PORT_ON,      /**< HOLD 2s: PORT ON */
    NSS_T_PORT_OFF,     /**< PORT OFF */
    NSS_T_NO_SWITCH,    /**< NO PORT SWITCH */
    NSS_T_R_OFF,        /**< RAIL OFF, the state */
    NSS_T_R_STARTING,   /**< RAIL STARTING */
    NSS_T_R_ON,         /**< RAIL ON */
    NSS_T_R_FAULT,      /**< RAIL FAULT */
    NSS_T_PD_OFF,       /**< PD MINI OFF */
    NSS_T_RAIL,         /**< RAIL: the button with no action */
    NSS_T_ASK_TITLE,    /**< ARM REQUEST */
    NSS_T_ASK_FROM,     /**< FROM */
    NSS_T_ASK_ALL,      /**< ARMS EVERY OUTPUT */
    NSS_T_ASK_THR,      /**< ARMS THE MOTOR OUTPUTS */
    NSS_T_ASK_SURF,     /**< ARMS THE SERVO OUTPUTS AND PORTS */
    NSS_T_ASK_BOTH,     /**< ARMS MOTOR AND SERVO OUTPUTS */
    NSS_T_ASK_HOLD,     /**< HOLD 2s: ARM */
    NSS_T_ASK_CANCEL,   /**< LET GO: CANCEL */
    NSS_T_ACC_TITLE,    /**< ACCEPT THIS PANEL: the ACCEPT card's title */
    NSS_T_ACC_WHAT,     /**< ARMS NOTHING */
    NSS_T_ACC_HOLD,     /**< HOLD 2s: ACCEPT */
    NSS_T_BONDED,       /**< BONDED: the band's word for a bonded link */
    NSS_T_APP_LINK,     /**< APP LINK: for an unbonded one */
    NSS_T_ASK_BONDED,   /**< BONDED PANEL: the ARM card's central */
    NSS_T_ASK_OPEN,     /**< UNBONDED CENTRAL */
    NSS_T_B_TITLE,      /**< BOND */
    NSS_T_B_BONDS,      /**< PANEL BONDS */
    NSS_T_B_LINK,       /**< THIS LINK */
    NSS_T_B_NONE,       /**< NONE */
    NSS_T_B_OPEN,       /**< UNBONDED */
    NSS_T_B_APP,        /**< APP MODE */
    NSS_T_B_APP_ON,     /**< ON: APP ARMS WITH THE CARD */
    NSS_T_B_APP_OFF,    /**< OFF: APP READS AND STOPS */
    NSS_T_B_PAIR,       /**< PAIR */
    NSS_T_B_FORGET,     /**< FORGET ALL */
    NSS_T_B_SW_OFF,     /**< APP MODE OFF: the switch */
    NSS_T_B_SW_ON,      /**< APP MODE ON: the switch */
    NSS_T_B_HOLD,       /**< HOLD 2s: under a button */
    NSS_T_B_WINDOW,     /**< PAIRING OPEN: START PAIR NODE ON THE PANEL */
    NSS_T_B_SAME_Q,     /**< SAME NUMBER ON THE PANEL? */
    NSS_T_B_SAME,       /**< SAME NUMBER: the button */
    NSS_T_B_NO,         /**< NO */
    NSS_T_B_WAIT,       /**< CONFIRMED: WAITING FOR THE PANEL */
    NSS_T_B_PAIRED,     /**< PAIRED */
    NSS_T_B_FAILED,     /**< PAIRING FAILED */
    NSS_T_B_FULL,       /**< BONDS FULL: FORGET ALL FIRST */
    NSS_T_MENU,         /**< MENU: the splash's button and the MENU's title */
    NSS_T_BACK,         /**< BACK: the foot button of every page but the overview */
    NSS_T_M_INFO,       /**< NODE INFO */
    NSS_T_M_LANG,       /**< LANGUAGE */
    NSS_T_M_BRIGHT,     /**< BRIGHTNESS */
    NSS_T_M_RESTART,    /**< RESTART */
    NSS_T_M_NO_RESTART, /**< SAFE, ALL OFF FIRST: RESTART's reason while it waits */
    NSS_T_L_PANEL,      /**< FROM THE PANEL */
    NSS_T_L_EN,         /**< ENGLISH */
    NSS_T_L_DE,         /**< DEUTSCH */
    NSS_T_L_NOW_DE,     /**< THE PANEL'S LANGUAGE: DEUTSCH */
    NSS_T_L_NOW_EN,     /**< THE PANEL'S LANGUAGE: ENGLISH */
    NSS_T_L_NO_PANEL,   /**< NO PANEL LINKED: ENGLISH */
    NSS_T_I_NAME,       /**< NAME */
    NSS_T_I_FW,         /**< FIRMWARE */
    NSS_T_I_BOARD,      /**< BOARD */
    NSS_T_I_ADDR,       /**< ADDRESS */
    NSS_T_I_IOMCU,      /**< IOMCU */
    NSS_T_I_LINK,       /**< LINK */
    NSS_T_I_PROTO,      /**< PROTOCOL */
    NSS_T_I_NONE,       /**< NOT KNOWN */
    NSS_T_I_HB,         /**< IOMCU HEARTBEAT: NODE INFO's label */
    NSS_T_I_HB_SEEN,    /**< SEEN: the IOmcu sees the heartbeat */
    NSS_T_I_HB_NOT,     /**< NOT SEEN: its STATUS carries the heartbeat fault */
    NSS_T_I_HB_NONE,    /**< ---: not read, or the IOmcu lost */
    NSS_T_B_ALL_OFF,    /**< ALL OFF: the BOND screen's rail and ports off */
    NSS_T_RUN_TITLE,    /**< ARM FOR ONE RUN: the RUN card's title */
    NSS_T_ROLE,         /**< SERVO NODE: the splash's role line */
    NSS_T_COUNT,        /**< the count */
} nss_text_t;

/**
 * @brief A word in a language.
 * @param id   nss_text_t.
 * @param lang RCNODE_LANG_*; another value is English.
 * @return The word; "" for an id out of range.
 */
const char *nss_text(int id, uint8_t lang);

/**
 * @brief The suffix of an IOmcu firmware version: "" for a final release,
 *        "-rcN" for a release candidate, "-rc?" when the rc is not reported.
 *
 * @param out receives the text, terminated; "-rc255" takes 7 bytes
 * @param n   bytes of @p out
 * @param rc  IDENTITY register 9 as the view holds it
 */
void node_srv_rc_text(char *out, size_t n, uint16_t rc);

#ifdef __cplusplus
}
#endif
