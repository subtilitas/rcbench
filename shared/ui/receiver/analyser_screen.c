/**
 * @file
 * @brief The RECEIVER screen (analyser_*: the code's name for it).
 *
 * A receiver in failsafe sends sixteen well-formed channel values, so the
 * state block (NO SIGNAL, FAILSAFE, FRAME LOST, LIVE) is the largest element
 * on the screen and the channels are small.
 *
 * SPDX-License-Identifier: MIT
 */

#include "analyser_screen.h"

#include <stdio.h>
#include <string.h>

#include "analyser_help_int.h"
#include "analyser_lanes_int.h"
#include "analyser_map_int.h"
#include "analyser_pass.h"
#include "analyser_raw_int.h"
#include "analyser_supply_int.h"
#include "analyser_why_int.h"
#include "link_pages_prog.h"
#include "port_name.h"
#include "port_view.h"
#include "prog_choice.h"
#include "rx_link.h"
#include "rx_pass_map.h"
#include "rx_pick.h"
#include "rxbus_auto.h"
#include "settings.h"
#include "supply_refusal.h"
#include "ui_footer.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "ui_wrap.h"

#define W UI_PANEL_W /**< The panel's width, px. */
#define H UI_BODY_H  /**< The body's height under the band, px. */

#define PAD     UI_MARGIN /**< The screen's outer margin, px. */

/**
 * @brief The pane tabs, CHANNELS | RAW DATA | MAPPING: three tabs of
 *        98 x 48px, 4px apart, from x 11 and y 8, a finger tall.
 */
#define TAB_X   (PAD + 3)
#define TAB_Y   8                       /**< The tabs' top, px. */
#define TAB_H   UI_TAP_MIN              /**< A tab's height: 48px. */
#define TAB_W   98                      /**< A tab's width, px. */
#define TAB_ROW_W 304                   /**< The row: 3 tabs and 2 gaps. */
#define LCARD_Y ANL_LCARD_Y             /**< The left card's top, px. */

/**
 * @brief The cards' foot, on the screen's footer (ui_footer.h), and the
 *        lowest row a line of text or a lane may reach, 8px above it:
 *        body y 428.
 */
#define CARD_B     UI_FOOTER_FLOOR
#define TEXT_FLOOR (CARD_B - 8) /**< The text floor: body y 428. */

/**
 * @brief The state card's width, px: the word KEIN SIGNAL in the 20 x 36
 *        face is 220px, inside the card's 12px margins.  The rest of the
 *        width goes to the traces.
 */
#define RCARD_W 260
#define RCARD_X (W - PAD - RCARD_W)            /**< x 756. */
#define LCARD_W (RCARD_X - 8 - PAD)            /**< 740px. */
#define LCARD_H (CARD_B - LCARD_Y)             /**< 372px, to y 436. */

/**
 * @brief The faces of the 1024 x 600 type scale this screen draws in:
 *        AN_FONT_LABEL (10 x 20) for the channel names, rows and labels,
 *        AN_FONT_FINE (8 x 16) for the channel values and RAW DATA's bytes
 *        and counts, AN_FONT_BODY (12 x 24) for the state's line and
 *        AN_FONT_HEAD (20 x 36) for the state word.
 */
#define AN_FONT_BODY  UI_FONT_BODY       /**< 12 x 24. */
#define AN_FONT_HEAD  (&gfx_font_20x36)  /**< 20 x 36. */

/** @brief The rate's window: frames are counted over at least this, ms. */
#define RATE_WINDOW_MS 1000u

_Static_assert(TAB_H >= UI_TAP_MIN, "a tab is a finger tall");
_Static_assert(TAB_W == (TAB_ROW_W - 2 * 4) / 3, "ui_tabs.c divides the row so");
_Static_assert(TAB_X + TAB_ROW_W + 3 <= RCARD_X, "the tabs end left of the state card");
_Static_assert(TAB_Y + TAB_H + 3 < LCARD_Y, "the tabs end above the lanes' card");

/*
 * The state card, top down: the state word in its box, its line in up to
 * three wrapped lines, the counters in rows of 26px, and the two digital
 * channels.
 */
#define BADGE_Y   20                  /**< The state box's top, px. */
#define BADGE_H   56                  /**< Its height, px. */
#define WHY_Y     (BADGE_Y + BADGE_H + 8)   /**< The state's line: y 84. */
#define WHY_PITCH 26                  /**< A wrapped line under the last. */
#define WHY_LINES 3                   /**< The most lines it takes. */
#define RULE1_Y   (WHY_Y + WHY_LINES * WHY_PITCH + 4)  /**< y 166. */
#define ROW_Y0    (RULE1_Y + 8)       /**< The first counter row: y 174. */
#define ROW_H     26                  /**< A counter row, px. */
#define ROW_N     6                   /**< Counter rows. */
#define RULE2_Y   (ROW_Y0 + ROW_N * ROW_H + 4)          /**< y 334. */
#define DIG_Y     (RULE2_Y + 10)      /**< DIGITAL's line: y 344. */
#define CHN_Y     (DIG_Y + 28)        /**< CH17 and CH18's top: y 372. */
#define CHN_H     36                  /**< CH17 and CH18, px. */
#define CHN_GAP   6                   /**< Between them, px. */
#define CHN_INSET 36                  /**< A lamp's label from its left, px. */
_Static_assert(CHN_Y + CHN_H <= TEXT_FLOOR,
               "CH17 and CH18 end above the cards' foot");

/*
 * The controls.  The bus and the port are two choice faces right of the
 * tabs, 48px tall like them; a list opens under its face.  The supplies
 * (analyser_supply_int.h) are the left card's last row, under the lanes.
 */
#define FACE_Y     TAB_Y                       /**< The faces' top: y 8. */
#define FACE_H     TAB_H                       /**< 48px. */
#define BUS_X      (TAB_X + TAB_ROW_W + 10)    /**< The bus face: x 325. */
#define BUS_W      130                         /**< Its width, px. */
#define PORT_X     (BUS_X + BUS_W + 8)         /**< The port face: x 463. */
#define PORT_W     (RCARD_X - 8 - PORT_X)      /**< Its width: 285px. */
#define LIST_ROW_H FACE_H                      /**< A list row, px. */
#define LIST_MAX   LINK_PG_PORTS_MAX           /**< Entries a list holds. */
#define SCALE_COL_W 170                        /**< The scale column of the bus
                                                    list, px: RADIOLINK in
                                                    12 x 24 and its margins. */
_Static_assert(ANR_P5_Y + PROG5V_BOX_H <= TEXT_FLOOR,
               "the supplies end above the cards' foot");
_Static_assert(LCARD_W == ANL_LCARD_W, "the lanes know the left card's width");
_Static_assert(PORT_W >= 240, "the port face holds GPIO 13 PROG PORT 1");

/** @brief The pane tabs' labels, CHANNELS, RAW DATA and MAPPING. */
static const ui_text_id_t k_tab_labels[] = { TX_AN_TAB_CHANNELS,
                                              TX_AN_TAB_RAW,
                                              TX_AN_TAB_MAP };
_Static_assert(sizeof(k_tab_labels) / sizeof(k_tab_labels[0])
                   == ANALYSER_PANE_COUNT, "a label for every pane");

static struct {
    ui_tabs_t tabs;  /**< the pane tabs */

    rxbus_frame_t  frame;  /**< the newest frame */
    rxbus_stats_t  stats;  /**< the decoder's counters */
    uint8_t        raw[RXBUS_RAW_MAX];  /**< the newest frame's bytes */
    unsigned       raw_len;  /**< how many bytes raw holds */
    bool           have;  /**< a frame was decoded */
    bool           silent;  /**< the receiver is silent */

    /* Frames per second, measured rather than assumed: a receiver that has
     * quietly dropped to half rate is still sending valid frames. */
    /** @brief A ring of recent positions per channel, in tenths of a percent of
     * travel -- enough for a lane sixteen pixels tall, and half the memory
     * of keeping microseconds. */
    int16_t  hist[SBUS_CHANNELS][HIST];
    unsigned head;  /**< where the next position goes */
    unsigned filled;  /**< how many positions are valid */

    uint8_t  status;  /**< the link's rx_link_status_t */
    uint8_t  refusal;  /**< the last OPEN's link_rx_ref_t */
    bool     no_beat;  /**< supply_refusal_no_beat() as drawn */
    uint8_t  bus;  /**< the bus the feed names, an rxbus_id_t */
    uint8_t       auto_state;  /**< the bus search, an rxbus_auto_state_t */
    bool          ppm;  /**< the IOmcu takes PPM (link 4.57 or later) */
    bool          behind;  /**< the IOmcu drops frames of SUMD or CRSF */
    bool          link_have;  /**< the bus's link report is fresh */
    rxbus_link_t  link;  /**< that report */
    bool     fed;  /**< a feed was taken since the screen was reset */
    uint32_t seen_gen;  /**< frames decoded as last taken */
    analyser_line_t line;  /**< the line counters RAW DATA lists apart */
    bool     list_open;  /**< a list shows */
    bool     list_port;  /**< it is the port list, else the bus list */
    unsigned names;     /**< port_name_moved()'s number: what names it */
    uint32_t ports_rev; /**< port_view_revision() the port face shows */
    int      press;  /**< what a press is on, PR_* */
    uint8_t  press_id;  /**< its touch id */
    int      press_row;  /**< the list row under it, or -1 */

    uint32_t last_ms;  /**< when the newest frame came, ms */
    uint32_t window_ms;  /**< when the rate window began, ms */
    uint32_t window_frames;  /**< the frames since the window's first */
    unsigned rate_hz;  /**< the frames a second, Hz */
    bool     rate_known;  /**< a window closed since the last silence */

    uint32_t rev;  /**< a count of the screen's look */
    uint32_t look;      /**< settings_look() as last drawn */
    uint32_t drawn[2];  /**< rev as each buffer drew it */
    unsigned drawn_mask;  /**< the parts drawn into each buffer, a bit a part */
} s; /**< The screen's state. */

/** @brief What a press is on. */
enum {
    PR_NONE = 0,  /**< no press is held, or it acts on nothing */
    PR_TABS,      /**< the left card's tabs */
    PR_BUS,       /**< the bus face, which opens the bus list */
    PR_PORT,      /**< the port face, which opens the port list */
    PR_LIST,      /**< a row of the open list, s.press_row */
    PR_STATE,     /**< the state word, which asks the line again */
    PR_SUPPLY,    /**< a button of the supply boxes (analyser_supply.c) */
    PR_MAP        /**< the outputs of the pass-through (analyser_map.c) */
};

void analyser_invalidate(void)
{
    s.drawn_mask = 0;
    s.drawn[0] = UINT32_MAX;
    s.drawn[1] = UINT32_MAX;
}

/**
 * @brief The screen's state cleared: CHANNELS shown, nothing decoded, the
 *        tabs laid out.
 */
static void reset(void)
{
    memset(&s, 0, sizeof(s));
    s.drawn[0] = UINT32_MAX;
    s.drawn[1] = UINT32_MAX;
    s.silent   = true;
    s.press_row = -1;
    analyser_supply_reset();
    analyser_map_reset();
    ui_tabs_init_text(&s.tabs, k_tab_labels, ANALYSER_PANE_COUNT,
                      (gfx_rect_t){ TAB_X, TAB_Y, TAB_ROW_W, TAB_H });
}

/**
 * @brief Takes a decoded frame in: the newest values, the counters, one
 *        sample of history and the rate.
 * @param frame    The frame.
 * @param stats    The decoder's counters.
 * @param raw      The frame's bytes, or NULL.
 * @param raw_len  How many.
 * @param now_ms   When the frame count was read, ms.
 * @param frames   Frames this call stands for, 1 or more: the count now less
 *                 the count of the call before.
 */
static void ingest(const rxbus_frame_t *frame, const rxbus_stats_t *stats,
                   const uint8_t *raw, unsigned raw_len, uint32_t now_ms,
                   uint32_t frames)
{
    const bool first = s.silent;

    s.frame  = *frame;
    s.stats  = *stats;
    s.have   = true;
    s.silent = false;

    if (raw != NULL) {
        s.raw_len = (raw_len > RXBUS_RAW_MAX) ? RXBUS_RAW_MAX : raw_len;
        memcpy(s.raw, raw, s.raw_len);
    }

    /* A whole second of frames, then divide by the window's own length:
     * timing the gap between two frames reports the jitter of one pair as if
     * it were the rate.  The window starts at the first frame after a
     * silence, so no count from before the silence closes it. */
    if (first) {
        s.window_ms = now_ms;
        s.window_frames = 0;
    } else {
        const uint32_t elapsed = (uint32_t)(now_ms - s.window_ms);

        s.window_frames += frames;
        if (elapsed >= RATE_WINDOW_MS) {
            s.rate_hz = (unsigned)(((uint64_t)s.window_frames * 1000u
                                    + elapsed / 2u) / elapsed);
            s.rate_known = true;
            s.window_frames = 0;
            s.window_ms = now_ms;
        }
    }
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        s.hist[i][s.head] = analyser_lanes_position(s.frame.us[i]);
    }
    s.head = (s.head + 1u) % HIST;
    if (s.filled < HIST) {
        ++s.filled;
    }

    s.last_ms = now_ms;
    ++s.rev;
}

/**
 * @brief The bus the setting opens.
 * @return the bus; S.BUS while the setting asks for the search
 */
static rxbus_id_t bus_id(void)
{
    return rxbus_resolve((unsigned)settings_get_int(SET_RX_BUS));
}

/**
 * @brief The bus the screen shows: the one the control task's feed names
 *        once there is a feed, else the one the setting opens.
 * @return The bus.
 */
static rxbus_id_t shown_bus(void)
{
    return (s.fed && s.bus < (uint8_t)RXBUS_COUNT) ? (rxbus_id_t)s.bus
                                                   : bus_id();
}

/**
 * @brief Whether the setting asks the control task to search for the bus.
 * @return true for AUTO
 */
static bool auto_chosen(void)
{
    return settings_get_int(SET_RX_BUS) == (int)RXBUS_CHOICE_AUTO;
}

/**
 * @brief The bus an ON of the pass-through asks for: the one chosen, with AUTO
 *        the one the search has found.
 * @return An rxbus_id_t; RXBUS_AUTO_ASK while AUTO has found none.
 */
static uint8_t pass_bus(void)
{
    if (!auto_chosen()) {
        return (uint8_t)bus_id();
    }
    return s.fed && s.auto_state == (uint8_t)RXBUS_AUTO_FOUND
               ? (uint8_t)shown_bus() : (uint8_t)RXBUS_AUTO_ASK;
}

/**
 * @brief The S.BUS scale chosen, an sbus_scale_t.
 * @return the scale; SBUS_SCALE_DEFAULT for a setting out of range
 */
static sbus_scale_t scale_id(void)
{
    const int v = settings_get_int(SET_SBUS_IN_SCALE);

    return (v < 0 || v >= (int)SBUS_SCALE_COUNT) ? SBUS_SCALE_DEFAULT
                                                 : (sbus_scale_t)v;
}

/**
 * @brief The settings the screen shows, as one number: the port, the bus and
 *        the S.BUS scale, whoever set them.
 * @return the number
 */
static uint32_t settings_look(void)
{
    return ((uint32_t)settings_get_int(SET_RX_PORT) << 16)
           ^ ((uint32_t)settings_get_int(SET_RX_BUS) << 8)
           ^ (uint32_t)settings_get_int(SET_SBUS_IN_SCALE);
}

/**
 * @brief Whether PPM may be chosen: the IOmcu takes it, or the link has not
 *        said otherwise (no feed yet, or no IOmcu answering).
 * @return false while an IOmcu that answers is before link 4.57.
 */
static bool ppm_offered(void)
{
    return !s.fed || s.status == (uint8_t)RX_LINK_S_DOWN || s.ppm;
}

/**
 * @brief Whether the bus list offers the scale: the bus shown is S.BUS.
 * @return true when the bus list offers the scale
 */
static bool scale_rows(void);

/**
 * @brief What the screen asks: a bus, or RXBUS_AUTO_ASK for the search.
 * @return the rxbus_id_t, or RXBUS_AUTO_ASK
 */
static uint8_t ask_bus(void)
{
    return auto_chosen() ? (uint8_t)RXBUS_AUTO_ASK : (uint8_t)bus_id();
}

/**
 * @brief The programming port chosen, 0 to LINK_PG_PORTS_MAX - 1.
 * @return the port; 0 for a setting out of range
 */
static uint8_t port_id(void)
{
    const int v = settings_get_int(SET_RX_PORT);

    return (uint8_t)((v < 0 || v >= (int)LINK_PG_PORTS_MAX) ? 0 : v);
}

/**
 * @brief The buses the bus list offers: the ones the panel decodes.
 * @param ids Receives their ids, RXBUS_COUNT room.
 * @return How many.
 */
static int bus_entries(rxbus_id_t *ids)
{
    int n = 0;

    for (unsigned i = 0; i < (unsigned)RXBUS_COUNT; ++i) {
        if (rxbus_decoded((rxbus_id_t)i)) {
            ids[n++] = (rxbus_id_t)i;
        }
    }
    return n;
}

static bool scale_rows(void)
{
    return shown_bus() == RXBUS_SBUS;
}

/**
 * @brief The bus as the BUS row shows it: its name, and for S.BUS the scale
 *        in force.
 * @param buf Takes the text.
 * @param n   Its size.
 */
static void bus_label(char *buf, size_t n)
{
    if (scale_rows()) {
        snprintf(buf, n, "%s %s", rxbus_name(shown_bus()),
                 sbus_scale_name(scale_id()));
    } else {
        snprintf(buf, n, "%s", rxbus_name(shown_bus()));
    }
}

/**
 * @brief Tells the control task what the screen asks.
 * @param open true while the screen wants the receiver's line read
 */
static void want_post(bool open)
{
    rx_want_post(open, port_id(), ask_bus());
}

/**
 * @brief A port's name as the SERVO page gives it, `J1-2 PROG PORT`; a
 *        module `GPIO 14 PROG PORT 2`, `PROG PORT 2` while its pin is not known.
 * @param port 0 to LINK_PG_PORTS_MAX - 1
 * @param buf  Takes the name.
 * @param n    Its size.
 */
static void port_text(uint8_t port, char *buf, size_t n)
{
    port_name_listed((unsigned)port + 1u, buf, n);
}

/**
 * @brief The bus face.
 * @return its box, body pixels
 */
static gfx_rect_t bus_face(void)
{
    return (gfx_rect_t){ BUS_X, FACE_Y, BUS_W, FACE_H };
}

/**
 * @brief The port face.
 * @return its box, body pixels
 */
static gfx_rect_t port_face(void)
{
    return (gfx_rect_t){ PORT_X, FACE_Y, PORT_W, FACE_H };
}

/**
 * @brief The state word's box, the control that asks the line again.
 * @return the box, body pixels
 */
static gfx_rect_t state_box(void)
{
    return (gfx_rect_t){ RCARD_X + 12, BADGE_Y, RCARD_W - 24, BADGE_H };
}

/**
 * @brief Entries of the open list.
 * @return how many: AUTO, the buses and S.BUS' scales, or the ports
 */
static int list_count(void)
{
    rxbus_id_t ids[RXBUS_COUNT];

    if (s.list_port) {
        return (int)LINK_PG_PORTS_MAX;
    }
    return bus_entries(ids) + 1 + (scale_rows() ? (int)SBUS_SCALE_COUNT : 0);
}

/**
 * @brief The first row of the scale choice in the bus list; the list's
 *        count when it has none.
 * @return the row, from 0
 */
static int scale_first(void)
{
    rxbus_id_t ids[RXBUS_COUNT];

    return bus_entries(ids) + 1;
}

/**
 * @brief The open list's box, under its face.  The bus list of S.BUS has a
 *        second column right of the buses, the scale's rows; AUTO and the
 *        buses are the taller column.
 * @return the box, body pixels
 */
static gfx_rect_t list_box(void)
{
    const gfx_rect_t f = s.list_port ? port_face() : bus_face();
    const int rows = s.list_port ? list_count() : scale_first();

    return (gfx_rect_t){ f.x, (int16_t)(f.y + f.h + 4),
                         (int16_t)(f.w + ((!s.list_port && scale_rows())
                                              ? SCALE_COL_W : 0)),
                         (int16_t)(rows * LIST_ROW_H + 8) };
}

/**
 * @brief Row @p i of the open list.
 * @param i the row, from 0
 * @return its box, body pixels
 */
static gfx_rect_t list_row(int i)
{
    const gfx_rect_t b = list_box();
    const int face_w = s.list_port ? port_face().w : bus_face().w;

    if (!s.list_port && scale_rows() && i >= scale_first()) {
        return (gfx_rect_t){
            (int16_t)(b.x + face_w + 4),
            (int16_t)(b.y + 4 + (i - scale_first()) * LIST_ROW_H),
            (int16_t)(SCALE_COL_W - 8), LIST_ROW_H };
    }
    return (gfx_rect_t){ (int16_t)(b.x + 4), (int16_t)(b.y + 4 + i * LIST_ROW_H),
                         (int16_t)(face_w - 8), LIST_ROW_H };
}

/**
 * @brief The text of entry @p i of the open list.
 * @param i the entry, from 0
 * @param buf room for a port's name
 * @param n the size of @p buf, bytes
 * @return the text: @p buf for a port, else a string that stays
 */
static const char *list_text(int i, char *buf, size_t n)
{
    rxbus_id_t ids[RXBUS_COUNT];

    if (s.list_port) {
        port_text((uint8_t)i, buf, n);
        return buf;
    }
    if (i == 0) {
        return TR(AN_BUS_AUTO);
    }
    if (i >= scale_first()) {
        return sbus_scale_name((sbus_scale_t)(i - scale_first()));
    }
    (void)bus_entries(ids);
    return rxbus_name(ids[i - 1]);
}

/**
 * @brief Whether entry @p i of the open bus list is PPM.
 * @param i the entry, from 0
 * @return true when entry @p i of the open bus list is PPM
 */
static bool list_is_ppm(int i)
{
    rxbus_id_t ids[RXBUS_COUNT];

    return i > 0 && i <= bus_entries(ids) && ids[i - 1] == RXBUS_PPM;
}

/**
 * @brief Whether entry @p i of the open list is the choice in force.
 * @param i the entry, from 0
 * @return true when entry @p i of the open list is the choice in force
 */
static bool list_chosen(int i)
{
    rxbus_id_t ids[RXBUS_COUNT];

    if (s.list_port) {
        return i == (int)port_id();
    }
    if (i == 0) {
        return auto_chosen();
    }
    if (i >= scale_first()) {
        return (int)scale_id() == i - scale_first();
    }
    (void)bus_entries(ids);
    return !auto_chosen() && ids[i - 1] == bus_id();
}

/**
 * @brief Opens or closes a list, and repaints what it covers.
 * @param open true to open it
 * @param port true for the port list, false for the bus list
 */
static void list_set(bool open, bool port)
{
    s.list_open = open;
    s.list_port = port;
    s.press_row = -1;
    if (open) {
        analyser_pass_drop_press();
    }
    analyser_invalidate();
    ++s.rev;
}

/**
 * @brief Takes entry @p i of the open list.
 * @param i the entry, from 0
 */
static void list_pick(int i)
{
    rxbus_id_t ids[RXBUS_COUNT];

    /* A pick is the user's choice, kept over a restart: each asks for a
     * save, as the picks of the SERVO screen do. */
    if (s.list_port) {
        settings_set(SET_RX_PORT, (float)i);
    } else if (i >= scale_first() && i < list_count()) {
        /* The scale changes how counts read, not the line: nothing is
         * asked of the control task, which reads the setting. */
        settings_set(SET_SBUS_IN_SCALE, (float)(i - scale_first()));
        settings_request_save();
        list_set(false, false);
        return;
    } else if (i == 0) {
        settings_set(SET_RX_BUS, (float)RXBUS_CHOICE_AUTO);
    } else if (i > 0 && i <= bus_entries(ids)) {
        if (list_is_ppm(i) && !ppm_offered()) {
            /* An IOmcu before 4.57 refuses bus 7: nothing is chosen. */
            ui_action_refused(TR(AN_PPM_NOT_OFFERED));
            list_set(false, false);
            return;
        }
        settings_set(SET_RX_BUS, (float)((unsigned)ids[i - 1] + 1u));
    }
    settings_request_save();
    list_set(false, false);
    want_post(true);
    rx_want_choose();
}

void analyser_screen_push(const sbus_frame_t *frame,
                          const sbus_decoder_t *dec,
                          const uint8_t *raw, unsigned raw_len,
                          uint32_t now_ms)
{
    rxbus_frame_t f;
    rxbus_stats_t st;

    if (frame == NULL || dec == NULL) {
        return;
    }
    memset(&f, 0, sizeof(f));
    memset(&st, 0, sizeof(st));
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        f.us[i] = sbus_to_us(scale_id(), frame->channel[i]);
        f.raw[i] = frame->channel[i];
    }
    f.has_raw = true;
    f.n = (uint8_t)SBUS_CHANNELS;
    f.ch17 = frame->ch17;
    f.ch18 = frame->ch18;
    f.failsafe = frame->failsafe;
    f.frame_lost = frame->frame_lost;
    st.frames = dec->frames;
    st.resyncs = dec->resyncs;
    st.bad_tail = dec->bad_footer;
    s.status = (uint8_t)RX_LINK_S_RUN;
    ingest(&f, &st, raw, raw_len, now_ms, 1u);
}

/**
 * @brief Forgets what the bus before it left: the newest frame and its
 *        bytes, the history and the rate, and the decoder's counters.
 */
static void forget_bus(void)
{
    memset(&s.frame, 0, sizeof(s.frame));
    memset(&s.stats, 0, sizeof(s.stats));
    memset(s.raw, 0, sizeof(s.raw));
    s.raw_len = 0u;
    s.have = false;
    s.silent = true;
    s.head = 0u;
    s.filled = 0u;
    s.rate_hz = 0u;
    s.rate_known = false;
    s.window_frames = 0u;
    ++s.rev;
}

void analyser_screen_feed(const rx_link_feed_t *feed)
{
    analyser_line_t line;

    if (feed == NULL) {
        return;
    }
    line = (analyser_line_t){ .bytes = feed->bytes, .bursts = feed->bursts,
                              .parity = feed->parity,
                              .framing = feed->framing, .lost = feed->lost,
                              .dropped = feed->dropped };
    /* Another bus: the frame, its bytes, the history and the counters belong
     * to the bus before it.  The same bus keeps its last frame on silence. */
    if ((s.fed ? s.bus : (uint8_t)bus_id()) != feed->bus) {
        forget_bus();
    }
    if (s.status != feed->status || s.refusal != feed->refusal
        || memcmp(&s.line, &line, sizeof(line)) != 0
        || s.bus != feed->bus || !s.fed
        || s.no_beat != supply_refusal_no_beat()) {
        s.status = feed->status;
        s.refusal = feed->refusal;
        s.no_beat = supply_refusal_no_beat();
        s.line = line;
        s.bus = feed->bus;
        s.fed = true;
        ++s.rev;
    }
    if (s.auto_state != feed->auto_state || s.ppm != feed->ppm
        || s.behind != feed->behind) {
        s.auto_state = feed->auto_state;
        s.ppm = feed->ppm;
        s.behind = feed->behind;
        ++s.rev;
    }
    /* The link report arrives beside the frames and changes on its own. */
    if (feed->link_have != s.link_have
        || (feed->link_have && memcmp(&feed->link, &s.link, sizeof(s.link)) != 0)) {
        s.link_have = feed->link_have;
        if (feed->link_have) {
            s.link = feed->link;
        }
        ++s.rev;
    }
    /* The decoder's counters move without a valid frame: a bad tail or a
     * byte dropped in the search is shown at once. */
    if (feed->stats.frames != s.stats.frames
        || feed->stats.resyncs != s.stats.resyncs
        || feed->stats.bad_tail != s.stats.bad_tail
        || feed->stats.cut != s.stats.cut) {
        s.stats = feed->stats;
        ++s.rev;
    }
    if (feed->status == RX_LINK_S_RUN && feed->have
        && feed->gen != s.seen_gen) {
        const uint32_t d = (uint32_t)(feed->gen - s.seen_gen);

        s.seen_gen = feed->gen;
        ingest(&feed->frame, &feed->stats, feed->raw, feed->raw_len,
               feed->read_ms, d);
    }
    if (feed->gen == 0u) {
        s.seen_gen = 0u;
    }
    if (feed->status != RX_LINK_S_RUN || feed->silent || !feed->have) {
        analyser_screen_silent(feed->now_ms);
    }
}

void analyser_screen_silent(uint32_t now_ms)
{
    (void)now_ms;
    if (!s.silent) {
        s.silent = true;
        s.rate_hz = 0;
        s.rate_known = false;
        s.window_frames = 0;
        /* The dropout's mark, in every lane at the same sample. */
        for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
            s.hist[i][s.head] = HIST_GAP;
        }
        s.head = (s.head + 1u) % HIST;
        if (s.filled < HIST) {
            ++s.filled;
        }
        ++s.rev;
    }
}

void analyser_screen_line(analyser_line_t *out)
{
    if (out != NULL) {
        *out = s.line;
    }
}

void analyser_screen_stats(rxbus_stats_t *out)
{
    if (out != NULL) {
        *out = s.stats;
    }
}

bool analyser_screen_have(unsigned *raw_len)
{
    if (raw_len != NULL) {
        *raw_len = s.raw_len;
    }
    return s.have;
}

bool analyser_screen_rate(unsigned *hz)
{
    if (hz != NULL) {
        *hz = s.rate_known ? s.rate_hz : 0u;
    }
    return s.rate_known;
}

static bool state_retry(void);

/** @brief Ends a press. */
static void let_go(void)
{
    s.press = PR_NONE;
    s.press_row = -1;
    ++s.rev;
}

/**
 * @brief The list row under a point, or -1.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return the row, from 0
 */
static int list_hit(int x, int y)
{
    for (int i = 0; i < list_count(); ++i) {
        if (gfx_rect_contains(list_row(i), x, y)) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Whether a press at a point is a stop: the pass-through's OFF and
 *        DISARM, and the supplies' OFF where an open list leaves them
 *        visible.
 * @param x The press, px, in the screen's coordinates.
 * @param y The press, px.
 * @return true when it is one now.
 */
static bool safe_at(int x, int y)
{
    const gfx_rect_t box = list_box();

    return analyser_pass_safe_at(x, y)
           || analyser_supply_safe_at(x, y, s.list_open ? &box : NULL);
}

/**
 * @brief The screen's controls: the tabs, the two faces and their list,
 *        the state word (a tap asks the line again) and the supplies.
 *        One finger at a time; every control but the supplies' OFF and ON
 *        hold acts on the release.
 * @param evt The event.
 */
static void event(const touch_event_t *evt)
{
    const int x = evt->point.x, y = evt->point.y;
    const bool up = evt->type == TOUCH_EVENT_UP;
    const gfx_rect_t box = list_box();

    /* The pass-through's contacts: the hold's own, OFF and DISARM (on the
     * press, whatever else is open), the supplies' OFF the same way, the
     * open receiver list of MAPPING, and, with no list open, the
     * pass-through's switch. */
    if (analyser_pass_hold_event(evt) || analyser_pass_stop_press(evt)
        || analyser_supply_stop_press(evt, s.list_open ? &box : NULL)
        || analyser_map_list_event(evt)
        || ((evt->type != TOUCH_EVENT_DOWN
             || (!s.list_open && s.press == PR_NONE))
            && analyser_pass_event(evt, port_id(), pass_bus()))) {
        ++s.rev;
        return;
    }
    if (evt->type == TOUCH_EVENT_DOWN) {
        rxbus_id_t ids[RXBUS_COUNT];

        if (s.press != PR_NONE) {
            return;
        }
        s.press_id = evt->point.id;
        if (s.list_open) {
            const int row = list_hit(x, y);

            if (row >= 0) {
                s.press = PR_LIST;
                s.press_row = row;
                ++s.rev;
            } else {
                list_set(false, false);
            }
            return;
        }
        if (analyser_supply_press(x, y)) {
            s.press = analyser_supply_held() ? PR_SUPPLY : PR_NONE;
            ++s.rev;
        } else if (gfx_rect_contains(port_face(), x, y)) {
            s.press = PR_PORT;
            ++s.rev;
        } else if (bus_entries(ids) > 0
                   && gfx_rect_contains(bus_face(), x, y)) {
            s.press = PR_BUS;
            ++s.rev;
        } else if (state_retry() && gfx_rect_contains(state_box(), x, y)) {
            s.press = PR_STATE;
            ++s.rev;
        } else if (s.tabs.selected == ANALYSER_PANE_MAP
                   && analyser_map_press(x, y)) {
            s.press = PR_MAP;
            ++s.rev;
        } else if (gfx_rect_contains((gfx_rect_t){ TAB_X, TAB_Y, TAB_ROW_W, TAB_H }, x, y)) {
            s.press = PR_TABS;
            if (ui_tabs_event(&s.tabs, evt)) {
                ++s.rev;
            }
        }
        return;
    }
    if (evt->point.id != s.press_id || s.press == PR_NONE) {
        return;
    }
    switch (s.press) {
    case PR_TABS:
        if (ui_tabs_event(&s.tabs, evt)) {
            ++s.rev;
        }
        if (up) {
            s.press = PR_NONE;
        }
        break;
    case PR_SUPPLY:
        analyser_supply_move(evt);
        if (!analyser_supply_held()) {
            let_go();
        }
        break;
    case PR_LIST: {
        const int row = list_hit(x, y);

        if (!up) {
            if (row != s.press_row) {
                s.press_row = row;
                ++s.rev;
            }
            break;
        }
        if (row >= 0 && row == s.press_row && touch_event_is_tap_up(evt)) {
            list_pick(row);
        }
        let_go();
        break;
    }
    case PR_BUS:
    case PR_PORT:
        if (up) {
            const gfx_rect_t f = s.press == PR_PORT ? port_face() : bus_face();
            const bool port = s.press == PR_PORT;

            if (gfx_rect_contains(f, x, y) && touch_event_is_tap_up(evt)) {
                list_set(true, port);
            }
            let_go();
        }
        break;
    case PR_MAP:
        if (up) {
            analyser_map_lift(evt);
            let_go();
        }
        break;
    case PR_STATE:
        if (up) {
            if (gfx_rect_contains(state_box(), x, y)
                && touch_event_is_tap_up(evt)) {
                want_post(true);
                rx_want_restart();
            }
            let_go();
        }
        break;
    default:
        break;
    }
}

/**
 * @brief The screen comes on top: the line is asked for on the chosen port
 *        and bus.
 */
static void enter(void)
{
    want_post(true);
    analyser_supply_enter();
    analyser_pass_seed();
}

/**
 * @brief The screen goes: the line is given back, and the supplies this
 *        screen switched on go off.
 */
static void leave(void)
{
    rx_want_post(false, port_id(), ask_bus());
    analyser_supply_leave();
    analyser_pass_leave();
    analyser_pass_pulses(false);
    analyser_map_leave();
    s.list_open = false;
    s.press = PR_NONE;
}

/**
 * @brief Every frame: the supplies' and the pass-through's holds, and a
 *        repaint when either changes.
 * @param dt_s Seconds since the last call.
 */
static void tick(float dt_s)
{
    if (port_view_revision() != s.ports_rev || port_name_moved(&s.names)) {
        s.ports_rev = port_view_revision();
        ++s.rev;                    /* the port face names the port */
    }
    if (s.look != settings_look()) {
        ++s.rev;                    /* set from elsewhere */
    }
    if (analyser_supply_tick(dt_s,
                             s.status != (uint8_t)RX_LINK_S_NO_PAGE)) {
        ++s.rev;
    }
    analyser_pass_pulses(s.tabs.selected == ANALYSER_PANE_RAW);
    analyser_pass_tick(dt_s);
    s.rev += analyser_pass_changed() ? 1u : 0u;
    s.rev += analyser_map_tick(dt_s) ? 1u : 0u;
    if (s.press == PR_SUPPLY && !analyser_supply_held()) {
        let_go();
    }
}

/* ----------------------------------------------------------------- drawing */

/**
 * @brief The label of the decoder's last counter: wrong footers for S.BUS,
 *        wrong CRCs for the buses that carry one.
 * @return The label.
 */
static const char *tail_label(void)
{
    if (shown_bus() == RXBUS_PPM) {
        return TR(AN_STAT_BAD_SLOT);
    }
    return rxbus_tail_is_crc(shown_bus()) ? TR(AN_STAT_BAD_CRC)
                                          : TR(AN_STAT_BAD_TAIL);
}

/**
 * @brief RAW DATA: the blocks stand where analyser_screen_raw_layout()
 *        puts them (analyser_raw.c).
 * @param c The canvas.
 */
static void draw_raw(gfx_canvas_t *c)
{
    const analyser_raw_view_t v = {
        .bus = shown_bus(), .have = s.have, .raw = s.raw,
        .raw_len = s.raw_len, .stats = s.stats, .line = s.line,
        .run = s.status == (uint8_t)RX_LINK_S_RUN,
    };

    analyser_raw_draw(c, &v);
}

/**
 * @brief The state's line in the 12 x 24 face, broken after a space into
 *        lines as wide as the state card's inner column, each centered, at
 *        most WHY_LINES of them.
 * @param c    The canvas, or NULL to count the lines only.
 * @param why  The line.
 * @param ink  Its colour.
 * @return The lines @p why takes, drawn or not; past WHY_LINES none is
 *         drawn.
 */
static int why_wrap(gfx_canvas_t *c, const char *why, gfx_color_t ink)
{
    return ui_wrap_center(c, RCARD_X + 12, WHY_Y, RCARD_W - 24, WHY_PITCH,
                          WHY_LINES, why, AN_FONT_BODY, ink);
}

int analyser_screen_why_lines(const char *why)
{
    return why_wrap(NULL, why, 0);
}

/**
 * @brief The state's line.
 * @return The text for the link's state, the stream's state while it listens.
 */
static const char *why_text(void)
{
    const char *link = analyser_why_link(s.status, s.refusal, s.no_beat);
    if (link != NULL) {
        return link;
    }
    if (s.silent && s.auto_state == (uint8_t)RXBUS_AUTO_TRYING) {
        static char why[64];

        snprintf(why, sizeof(why), TR(AN_WHY_AUTO), rxbus_name(shown_bus()));
        return why;
    }
    return s.silent        ? TR(AN_WHY_SILENT)
         : s.frame.failsafe   ? TR(AN_WHY_FAILSAFE)
         : s.frame.frame_lost ? TR(AN_WHY_LOST)
         : s.behind           ? TR(AN_WHY_SKIPPED)
         : shown_bus() == RXBUS_PPM ? TR(AN_WHY_LIVE_PPM)
                              : TR(AN_WHY_LIVE);
}

/**
 * @brief Whether a tap on the state word asks the line again.
 * @return true while the line is parked, refused or not given back.
 */
static bool state_retry(void)
{
    return s.status == (uint8_t)RX_LINK_S_STOPPED
        || s.status == (uint8_t)RX_LINK_S_REFUSED
        || s.status == (uint8_t)RX_LINK_S_NOT_BACK;
}

/**
 * @brief The state block, sized to be the first thing read: the word in
 *        its box and its line under it.
 * @param c The canvas.
 */
static void draw_state(gfx_canvas_t *c)
{
    const int x = RCARD_X + 12;
    const int w = RCARD_W - 24;

    const char *word;
    gfx_color_t tone;
    const bool run = s.status == (uint8_t)RX_LINK_S_RUN;
    if (!run || s.silent || !s.have) {
        word = TR(AN_SILENT); tone = ui_theme_color(UI_C_TEXT_FAINT);
    } else if (s.frame.failsafe) {
        word = TR(AN_FAILSAFE); tone = ui_theme_color(UI_C_DANGER);
    } else if (s.frame.frame_lost) {
        word = TR(AN_FRAME_LOST); tone = ui_theme_color(UI_C_WARN);
    } else {
        word = TR(AN_LIVE);  tone = ui_theme_color(UI_C_OK);
    }

    gfx_fill_round_rect(c, x, BADGE_Y, w, BADGE_H, UI_R_CARD,
                        gfx_lerp(ui_theme_color(UI_C_PANEL), tone, 40));
    gfx_draw_round_rect(c, x, BADGE_Y, w, BADGE_H, UI_R_CARD, tone);
    gfx_text_in(c, (gfx_rect_t){ (int16_t)x, (int16_t)(BADGE_Y + 14),
                                 (int16_t)w, 36 },
                word, AN_FONT_HEAD, tone, 1, GFX_ALIGN_CENTER);

    /*
     * One line per state.  A receiver in failsafe is still sending sixteen
     * well-formed numbers, and the line says they are its failsafe values.
     * While the line is not listening the line says what is missing.
     */
    const char *why = why_text();
    (void)why_wrap(c, why, ui_theme_color(UI_C_TEXT_DIM));
}

/**
 * @brief One counter row at a pixel height: its label at the left, its value
 *        at the right.
 * @param c     The canvas.
 * @param y     The text's top, px.
 * @param label The label.
 * @param value The value.
 */
static void stat_at(gfx_canvas_t *c, int y, const char *label,
                    const char *value)
{
    const int x = RCARD_X + 12;

    gfx_text(c, x, y, label, AN_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    gfx_text_in(c, (gfx_rect_t){ (int16_t)(x + 34), (int16_t)y,
                                 (int16_t)(RCARD_W - 24 - 34), 20 },
                value, AN_FONT_LABEL, ui_theme_color(UI_C_TEXT), 1,
                GFX_ALIGN_RIGHT);
}

/**
 * @brief One counter row of the state card: its label at the left, its
 *        value at the right, in a row ROW_H tall.
 * @param c     The canvas.
 * @param i     The row, 0 for the first.
 * @param label The label.
 * @param value The value.
 */
static void stat_row(gfx_canvas_t *c, int i, const char *label,
                     const char *value)
{
    stat_at(c, ROW_Y0 + i * ROW_H + (ROW_H - 20) / 2, label, value);
}

/**
 * @brief The bus's own link report, in the place the digital channels take
 *        on S.BUS: RSSI, link quality and SNR, `---` while none is fresh.
 * @param c The canvas.
 */
static void draw_link(gfx_canvas_t *c)
{
    char buf[24];
    const int y0 = DIG_Y - 2;

    gfx_hline(c, RCARD_X + 12, RULE2_Y, RCARD_W - 24,
              ui_theme_color(UI_C_EDGE));
    if (s.link_have) {
        snprintf(buf, sizeof(buf), "%ddBm", (int)s.link.rssi_dbm);
    }
    stat_at(c, y0, TR(AN_STAT_RSSI), s.link_have ? buf : "---");
    if (s.link_have) {
        snprintf(buf, sizeof(buf), "%u%%", (unsigned)s.link.lq);
    }
    stat_at(c, y0 + ROW_H, TR(AN_STAT_LQ), s.link_have ? buf : "---");
    if (s.link_have) {
        snprintf(buf, sizeof(buf), "%ddB", (int)s.link.snr);
    }
    stat_at(c, y0 + 2 * ROW_H, TR(AN_STAT_SNR), s.link_have ? buf : "---");
}

/**
 * @brief PPM's own counter, in the place the digital channels take on S.BUS:
 *        the frames dropped because a record of edges was lost or dropped.
 * @param c The canvas.
 */
static void draw_cut(gfx_canvas_t *c)
{
    char buf[24];

    gfx_hline(c, RCARD_X + 12, RULE2_Y, RCARD_W - 24,
              ui_theme_color(UI_C_EDGE));
    snprintf(buf, sizeof(buf), "%u", (unsigned)s.stats.cut);
    stat_at(c, DIG_Y - 2, TR(AN_STAT_CUT),
            s.status == (uint8_t)RX_LINK_S_RUN ? buf : "---");
}

/**
 * @brief The state card: the state, the bus and its counters, and the two
 *        digital channels, lit while set.
 * @param c The canvas.
 */
static void draw_right(gfx_canvas_t *c)
{
    gfx_fill_rect(c, RCARD_X + 1, PAD + 1, RCARD_W - 2, CARD_B - PAD - 2,
                  ui_theme_color(UI_C_PANEL));
    draw_state(c);

    const int x = RCARD_X + 12;
    const int w = RCARD_W - 24;
    gfx_hline(c, x, RULE1_Y, w, ui_theme_color(UI_C_EDGE));

    char buf[24];
    char nm[24];

    bus_label(nm, sizeof(nm));
    if (s.auto_state == (uint8_t)RXBUS_AUTO_TRYING) {
        snprintf(buf, sizeof(buf), TR(AN_BUS_TRY), nm);
    } else if (s.auto_state == (uint8_t)RXBUS_AUTO_FOUND) {
        snprintf(buf, sizeof(buf), TR(AN_BUS_FOUND), nm);
    } else {
        snprintf(buf, sizeof(buf), "%s", nm);
    }
    stat_row(c, 0, TR(AN_STAT_BUS), buf);
    snprintf(buf, sizeof(buf), "%uHz", s.rate_hz);
    stat_row(c, 1, TR(AN_STAT_RATE), s.rate_known ? buf : "---");
    snprintf(buf, sizeof(buf), "%u", (unsigned)s.stats.frames);
    stat_row(c, 2, TR(AN_STAT_FRAMES), s.have ? buf : "---");
    snprintf(buf, sizeof(buf), "%u", (unsigned)s.stats.resyncs);
    stat_row(c, 3, TR(AN_STAT_RESYNC), s.have ? buf : "---");
    snprintf(buf, sizeof(buf), "%u", (unsigned)s.stats.bad_tail);
    stat_row(c, 4, tail_label(), s.have ? buf : "---");

    snprintf(buf, sizeof(buf), "%u",
             (unsigned)(s.line.parity + s.line.framing + s.line.lost
                        + s.line.dropped));
    stat_row(c, 5, TR(AN_STAT_LINE), s.status == (uint8_t)RX_LINK_S_RUN
                                         ? buf : "---");

    if (!rxbus_digital(shown_bus())) {
        if (rxbus_has_link(shown_bus())) {
            draw_link(c);
        } else if (shown_bus() == RXBUS_PPM) {
            draw_cut(c);
        }
        return;
    }
    gfx_hline(c, x, RULE2_Y, w, ui_theme_color(UI_C_EDGE));
    gfx_text(c, x, DIG_Y, TR(AN_DIGITAL), AN_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    /* Stacked, so the card stays 260px wide and the width goes to the
     * traces.  Lamps, not keys: a pill whose dot lights while the channel
     * is set, as the band's chips are drawn, so nothing invites a tap. */
    const int lw = (w - CHN_GAP) / 2;
    for (int i = 0; i < 2; ++i) {
        const bool on = s.have && ((i == 0) ? s.frame.ch17 : s.frame.ch18);
        const gfx_rect_t r = { (int16_t)(x + i * (lw + CHN_GAP)),
                               (int16_t)CHN_Y, (int16_t)lw, CHN_H };
        ui_pill_font(c, r, (i == 0) ? "CH17" : "CH18",
                     on ? ui_theme_color(UI_C_ACCENT)
                        : ui_theme_color(UI_C_TEXT_FAINT),
                     ui_theme_color(UI_C_PANEL_SUNK), CHN_INSET,
                     AN_FONT_LABEL);
    }
}

/**
 * @brief The bus and the port as faces: the bus locked while the panel
 *        decodes one bus, the port with its list.
 * @param c The canvas.
 */
static void draw_faces(gfx_canvas_t *c)
{
    char buf[48];
    rxbus_id_t ids[RXBUS_COUNT];
    const bool press_bus = s.press == PR_BUS;
    const bool press_port = s.press == PR_PORT;

    if (bus_entries(ids) > 0) {
        ui_choice_face(c, bus_face(),
                       auto_chosen() ? TR(AN_BUS_AUTO) : rxbus_name(bus_id()),
                       press_bus, s.list_open && !s.list_port);
    } else {
        ui_choice_face_locked(c, bus_face(), rxbus_name(bus_id()));
    }
    port_text(port_id(), buf, sizeof(buf));
    ui_choice_face(c, port_face(), buf, press_port,
                   s.list_open && s.list_port);
}

/**
 * @brief The open list, over everything else.
 * @param c The canvas.
 */
static void draw_list(gfx_canvas_t *c)
{
    char buf[48];

    if (!s.list_open) {
        return;
    }
    ui_choice_list(c, list_box());
    for (int i = 0; i < list_count(); ++i) {
        if (!s.list_port && !ppm_offered() && list_is_ppm(i)) {
            /* Not offered: the row is set sunk, its text dim. */
            const gfx_rect_t r = list_row(i);

            gfx_fill_rect(c, r.x, r.y, r.w, r.h,
                          ui_theme_color(UI_C_PANEL_SUNK));
            gfx_text(c, r.x + 12, r.y + (r.h - 24) / 2, rxbus_name(RXBUS_PPM),
                     AN_FONT_BODY, ui_theme_color(UI_C_TEXT_FAINT), 1);
            continue;
        }
        ui_choice_row(c, list_row(i), list_text(i, buf, sizeof(buf)),
                      list_chosen(i),
                      s.press == PR_LIST && s.press_row == i);
    }
    /* The scale rows stand in a column of their own, set off by a rule. */
    if (!s.list_port && scale_rows()) {
        const gfx_rect_t b = list_box();

        gfx_vline(c, b.x + bus_face().w, b.y + 6, b.h - 12,
                  ui_theme_color(UI_C_EDGE));
    }
}

/**
 * @brief The screen drawn on a revision not yet drawn: both cards once per
 *        framebuffer, then the tabs, the pane shown and the state card.
 * @param c The canvas.
 * @param buffer_index The framebuffer, whose revision it follows.
 */
static void render(gfx_canvas_t *c, int buffer_index)
{
    const unsigned bit = 1u << (buffer_index & 1);
    const int buf = buffer_index & 1;

    if ((s.drawn_mask & bit) == 0) {
        gfx_clear(c, ui_theme_color(UI_C_BG));
        ui_card(c, (gfx_rect_t){ PAD, LCARD_Y, LCARD_W, LCARD_H },
                ui_theme_color(UI_C_PANEL));
        ui_card(c, (gfx_rect_t){ RCARD_X, PAD, RCARD_W,
                                 (int16_t)(CARD_B - PAD) },
                ui_theme_color(UI_C_PANEL));
        /* The footer's name slot is drawn with the pass-through's part,
         * which puts the state under it (analyser_pass_draw_footer()). */
        s.drawn_mask |= bit;
    }

    if (s.drawn[buf] == s.rev) {
        return;
    }
    s.drawn[buf] = s.rev;
    s.look = settings_look();

    ui_tabs_render(&s.tabs, c);
    draw_faces(c);
    gfx_fill_rect(c, PAD + 1, LCARD_Y + 1, LCARD_W - 2, LCARD_H - 2,
                  ui_theme_color(UI_C_PANEL));
    if (s.tabs.selected == ANALYSER_PANE_CHANNELS) {
        const analyser_lanes_t lanes = {
            .hist = s.hist, .head = s.head, .filled = s.filled,
            .us = s.frame.us, .raw = s.frame.raw,
            .show_raw = s.frame.has_raw, .n = s.frame.n, .have = s.have,
            .silent = s.silent, .failsafe = s.frame.failsafe,
        };
        const gfx_rect_t box = list_box();

        analyser_lanes_draw(c, &lanes, s.list_open ? &box : NULL);
    } else if (s.tabs.selected == ANALYSER_PANE_RAW) {
        draw_raw(c);
    } else {
        const gfx_rect_t box = list_box();

        analyser_map_draw(c, s.list_open ? &box : NULL);
    }
    analyser_pass_draw_footer(c, pass_bus());
    analyser_supply_draw(c);
    draw_right(c);
    draw_list(c);
    analyser_map_draw_list(c);
    const gfx_rect_t box = list_box();

    analyser_supply_draw_button(c, s.list_open ? &box : NULL);
}

/**
 * @brief The panel could not hand over every touch event, so this screen's
 *        record of the glass is stale.
 *
 * The tab row is the one control here that holds state between a press
 * and its release: a press it kept would own a track id the controller
 * reuses, and a later contact that began elsewhere and lifts over the tab
 * would switch the pane on a tap nobody made.
 */
static void cancel(void)
{
    ui_tabs_cancel(&s.tabs);
    analyser_pass_cancel();
    analyser_supply_cancel();
    analyser_map_cancel();
    s.press = PR_NONE;
    s.press_row = -1;
    /* The tab row may already be drawn pressed in both framebuffers; a
     * cleared press with the same revision would leave it painted held. */
    ++s.rev;
}

void analyser_help_view(analyser_help_view_t *out)
{
    *out = (analyser_help_view_t){
        .pane = s.tabs.selected,
        .list = s.list_open || rx_pick_is_open(),
        .tab_map = { TAB_X + 2 * (TAB_W + 4), TAB_Y, TAB_W, TAB_H },
        .bus_at = bus_face(), .port = port_face(),
        .state = state_box(),
        .counts = { RCARD_X + 12, ROW_Y0, RCARD_W - 24, ROW_N * ROW_H },
    };
}

/** @brief The screen, as the router takes it. */
static const ui_screen_t k_screen = {
    .title  = "RECEIVER",
    .covered = rx_pick_is_open,
    .reset  = reset,
    .enter  = enter,
    .leave  = leave,
    .tick   = tick,
    .event  = event,
    .cancel = cancel,
    .safe_at = safe_at,
    .render = render,
    .help_count = receiver_help_count,
    .help_page  = receiver_help_page,
    .invalidate = analyser_invalidate,
};

/**
 * @brief The RECEIVER screen.
 * @return The screen.
 */
const ui_screen_t *analyser_screen(void) { return &k_screen; }
