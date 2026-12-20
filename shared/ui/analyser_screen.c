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

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "prog5v_box.h"
#include "prog_choice.h"
#include "rx_link.h"
#include "rxbus_auto.h"
#include "settings.h"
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
 * @brief The pane tabs, CHANNELS | RAW DATA: two tabs of 150 x 48px, 4px
 *        apart, from x 11 and y 8, a finger tall.
 */
#define TAB_X   (PAD + 3)
#define TAB_Y   8                       /**< The tabs' top, px. */
#define TAB_H   UI_TAP_MIN              /**< A tab's height: 48px. */
#define TAB_W   150                     /**< A tab's width, px. */
#define TAB_ROW_W (2 * TAB_W + 4)       /**< The row: 304px. */
#define LCARD_Y 64                      /**< The left card's top, px. */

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
#define AN_FONT_LABEL (&gfx_font_10x20)
#define AN_FONT_FINE  UI_FONT_FINE       /**< 8 x 16. */
#define AN_FONT_BODY  UI_FONT_BODY       /**< 12 x 24. */
#define AN_FONT_HEAD  (&gfx_font_20x36)  /**< 20 x 36. */

/*
 * Sixteen lanes of recent history, one per channel.
 *
 * A lane keeps the last 200 samples, so the channel that moved is the one
 * with a step in its trace.  A glitch is a spike in one lane; a dropout is a
 * mark across all sixteen at the same instant: the silence puts one HIST_GAP
 * sample into every lane, drawn as a line over the trough's height with the
 * trace broken on both sides.
 *
 * A lane is history, then the current value: the trace answers which
 * channel moved, the bar answers how far it is from neutral.
 */
/** @brief Samples a lane keeps: one pixel a sample, about 2.8s of S.BUS
 *         frames 14ms apart. */
#define HIST      200
#define PITCH     1                  /**< Pixels a sample. */
/** @brief A sample that is no position: the receiver fell silent here. */
#define HIST_GAP  INT16_MIN
/** @brief The rate's window: frames are counted over at least this, ms. */
#define RATE_WINDOW_MS 1000u

/* Eight rows of two. */
#define COLS      2                  /**< Lane columns. */
#define ROWS      8                  /**< Lanes a column. */
#define COL_W     ((LCARD_W - 16) / COLS)  /**< A column's pitch: 362px. */
#define LANE_H    38                 /**< A lane's height, px. */
#define LANE_TOP  (LCARD_Y + 8)      /**< The first lane's top: y 72. */

#define LAB_W     48   /**< The channel's name, CH01 at 10 x 20, and a gap. */
#define TRACE_W   (HIST * PITCH)     /**< The trace: 200px. */
#define BAR_GAP   8                  /**< Between the trace and the bar. */
#define BAR_W     56                 /**< The bar, px. */
#define VAL_GAP   6                  /**< Between the bar and the value. */
#define VAL_W     32                 /**< The value: 4 cells of 8 x 16. */
/** @brief A lane's width from its column's left edge: 350px. */
#define LANE_W    (LAB_W + TRACE_W + BAR_GAP + BAR_W + VAL_GAP + VAL_W)

_Static_assert(LANE_W + 12 <= COL_W, "a lane leaves 12px to the next column");
_Static_assert(LANE_TOP + ROWS * LANE_H <= TEXT_FLOOR,
               "the last lane ends above the cards' foot");
_Static_assert(TAB_H >= UI_TAP_MIN, "a tab is a finger tall");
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
 * tabs, 48px tall like them; a list opens under its face.  The PROG 5V box
 * (prog5v_box.h) is the left card's last row, under the lanes.
 */
#define FACE_Y     TAB_Y                       /**< The faces' top: y 8. */
#define FACE_H     TAB_H                       /**< 48px. */
#define BUS_X      (TAB_X + TAB_ROW_W + 10)    /**< The bus face: x 325. */
#define BUS_W      130                         /**< Its width, px. */
#define PORT_X     (BUS_X + BUS_W + 8)         /**< The port face: x 463. */
#define PORT_W     (RCARD_X - 8 - PORT_X)      /**< Its width: 285px. */
#define LIST_ROW_H FACE_H                      /**< A list row, px. */
#define LIST_MAX   LINK_PG_PORTS_MAX           /**< Entries a list holds. */
#define P5_Y       (LANE_TOP + ROWS * LANE_H + 4)   /**< The box: y 380. */
_Static_assert(P5_Y + PROG5V_BOX_H <= TEXT_FLOOR,
               "the PROG 5V box ends above the cards' foot");
_Static_assert(LCARD_W >= PROG5V_BOX_MIN_W, "the box fits the left card");
_Static_assert(PORT_W >= 240, "the port face holds PROGP01  GPIO 13");

/** @brief RAW DATA's bytes: the first row's top, px. */
#define RAW_Y       (LCARD_Y + 48)
#define RAW_PITCH_X 32   /**< A byte's column, 4 cells of 8 x 16, px. */
#define RAW_PITCH_Y 24   /**< A row of eight bytes, px. */

/** @brief The pane tabs' labels, CHANNELS and RAW DATA. */
static const ui_text_id_t k_tab_labels[] = { TX_AN_TAB_CHANNELS,
                                              TX_AN_TAB_RAW };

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
    uint8_t  bus;  /**< the bus the feed names, an rxbus_id_t */
    uint8_t       auto_state;  /**< the bus search, an rxbus_auto_state_t */
    bool          old_iomcu;   /**< the IOmcu is before 4.54: no AUTO */
    uint8_t       held_refused; /**< an RX_LINK_HELD_*: an ask refused on an old IOmcu */
    bool          link_have;  /**< the bus's link report is fresh */
    rxbus_link_t  link;  /**< that report */
    bool     fed;  /**< a feed was taken since the screen was reset */
    uint32_t seen_gen;  /**< frames decoded as last taken */
    uint32_t line_err;  /**< LINE ERR: line errors, summed */
    bool     list_open;  /**< a list shows */
    bool     list_port;  /**< it is the port list, else the bus list */
    int      press;  /**< what a press is on, PR_* */
    uint8_t  press_id;  /**< its touch id */
    int      press_row;  /**< the list row under it, or -1 */
    prog5v_box_t p5;  /**< the PROG 5V box */
    uint32_t p5_rev;  /**< its rev as last drawn */
    bool     p5_shown;  /**< it showed as last drawn */

    uint32_t last_ms;  /**< when the newest frame came, ms */
    uint32_t window_ms;  /**< when the rate window began, ms */
    unsigned window_frames;  /**< the frames since the window's first */
    unsigned rate_hz;  /**< the frames a second, Hz */
    bool     rate_known;  /**< a window closed since the last silence */

    uint32_t rev;  /**< a count of the screen's look */
    uint32_t drawn[2];  /**< rev as each buffer drew it */
    unsigned drawn_mask;  /**< the parts drawn into each buffer, a bit a part */
} s; /**< The screen's state. */

/** @brief What a press is on. */
enum { PR_NONE = 0, PR_TABS, PR_BUS, PR_PORT, PR_LIST, PR_STATE, PR_P5 };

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
    prog5v_box_init(&s.p5, (gfx_rect_t){ PAD, P5_Y, LCARD_W, PROG5V_BOX_H },
                    PROG5V_BY_RECEIVER);
    ui_tabs_init_text(&s.tabs, k_tab_labels, ANALYSER_PANE_COUNT,
                      (gfx_rect_t){ TAB_X, TAB_Y, TAB_ROW_W, TAB_H });
}

/**
 * @brief A channel's position in the newest frame, in tenths of a percent
 *        of travel.
 * @param ch The channel, 0 to 15.
 * @return -1000 to 1000.
 */
static int16_t position(unsigned ch)
{
    float f = ((float)s.frame.us[ch] - 1500.0f) / 500.0f;

    if (f < -1.0f) { f = -1.0f; }
    if (f >  1.0f) { f =  1.0f; }
    return (int16_t)(f * 1000.0f);
}

/**
 * @brief Takes a decoded frame in: the newest values, the counters, one
 *        sample of history and the rate.
 * @param frame    The frame.
 * @param stats    The decoder's counters.
 * @param raw      The frame's bytes, or NULL.
 * @param raw_len  How many.
 * @param now_ms   The time, ms.
 * @param frames   Frames this call stands for, 1 or more.
 */
static void ingest(const rxbus_frame_t *frame, const rxbus_stats_t *stats,
                   const uint8_t *raw, unsigned raw_len, uint32_t now_ms,
                   unsigned frames)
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
        s.hist[i][s.head] = position(i);
    }
    s.head = (s.head + 1u) % HIST;
    if (s.filled < HIST) {
        ++s.filled;
    }

    s.last_ms = now_ms;
    ++s.rev;
}

/** @brief The bus the setting opens. */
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

/** @brief Whether the setting asks the control task to search for the bus. */
static bool auto_chosen(void)
{
    return settings_get_int(SET_RX_BUS) == (int)RXBUS_CHOICE_AUTO;
}

/** @brief What the screen asks: a bus, or RXBUS_AUTO_ASK for the search. */
static uint8_t ask_bus(void)
{
    return auto_chosen() ? (uint8_t)RXBUS_AUTO_ASK : (uint8_t)bus_id();
}

/** @brief The programming port chosen, 0 to LINK_PG_PORTS_MAX - 1. */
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

/** @brief Tells the control task what the screen asks. */
static void want_post(bool open)
{
    rx_want_post(open, port_id(), ask_bus());
}

/**
 * @brief A port's name as the SERVO page gives it, `PROGP02  GPIO 13`; a
 *        board whose pins are not known names it `PROG PORT n`.
 * @param port 0 to LINK_PG_PORTS_MAX - 1
 * @param buf  Takes the name.
 * @param n    Its size.
 */
static void port_text(uint8_t port, char *buf, size_t n)
{
    prog_choice_entry((uint8_t)(port + 1u), buf, n);
    if (buf[0] == '\0') {
        snprintf(buf, n, TR(OUT_PROG_PORT_N), (unsigned)port + 1u);
    }
}

/** @brief The bus face. */
static gfx_rect_t bus_face(void)
{
    return (gfx_rect_t){ BUS_X, FACE_Y, BUS_W, FACE_H };
}

/** @brief The port face. */
static gfx_rect_t port_face(void)
{
    return (gfx_rect_t){ PORT_X, FACE_Y, PORT_W, FACE_H };
}

/** @brief The state word's box, the control that asks the line again. */
static gfx_rect_t state_box(void)
{
    return (gfx_rect_t){ RCARD_X + 12, BADGE_Y, RCARD_W - 24, BADGE_H };
}

/** @brief Rows of the bus list before the buses: 1 for AUTO, none when the
 *         IOmcu is before 4.54 and AUTO is not offered. */
#define AUTO_ROWS (s.old_iomcu ? 0 : 1)

/** @brief Entries of the open list. */
static int list_count(void)
{
    rxbus_id_t ids[RXBUS_COUNT];

    return s.list_port ? (int)LINK_PG_PORTS_MAX
                       : bus_entries(ids) + AUTO_ROWS;
}

/** @brief The open list's box, under its face. */
static gfx_rect_t list_box(void)
{
    const gfx_rect_t f = s.list_port ? port_face() : bus_face();

    return (gfx_rect_t){ f.x, (int16_t)(f.y + f.h + 4), f.w,
                         (int16_t)(list_count() * LIST_ROW_H + 8) };
}

/** @brief Row @p i of the open list. */
static gfx_rect_t list_row(int i)
{
    const gfx_rect_t b = list_box();

    return (gfx_rect_t){ (int16_t)(b.x + 4), (int16_t)(b.y + 4 + i * LIST_ROW_H),
                         (int16_t)(b.w - 8), LIST_ROW_H };
}

/** @brief The text of entry @p i of the open list. */
static const char *list_text(int i, char *buf, size_t n)
{
    rxbus_id_t ids[RXBUS_COUNT];

    if (s.list_port) {
        port_text((uint8_t)i, buf, n);
        return buf;
    }
    const int first = AUTO_ROWS;

    if (i < first) {
        return TR(AN_BUS_AUTO);
    }
    (void)bus_entries(ids);
    return rxbus_name(ids[i - first]);
}

/** @brief Whether entry @p i of the open list is the choice in force. */
static bool list_chosen(int i)
{
    rxbus_id_t ids[RXBUS_COUNT];

    if (s.list_port) {
        return i == (int)port_id();
    }
    const int first = AUTO_ROWS;

    if (i < first) {
        return auto_chosen();
    }
    (void)bus_entries(ids);
    return !auto_chosen() && ids[i - first] == bus_id();
}

/** @brief Opens or closes a list, and repaints what it covers. */
static void list_set(bool open, bool port)
{
    s.list_open = open;
    s.list_port = port;
    s.press_row = -1;
    analyser_invalidate();
    ++s.rev;
}

/** @brief Takes entry @p i of the open list. */
static void list_pick(int i)
{
    rxbus_id_t ids[RXBUS_COUNT];
    const int first = AUTO_ROWS;

    if (s.list_port) {
        settings_set(SET_RX_PORT, (float)i);
    } else if (i >= 0 && i < first) {
        settings_set(SET_RX_BUS, (float)RXBUS_CHOICE_AUTO);
    } else if (i >= first && i < bus_entries(ids) + first) {
        settings_set(SET_RX_BUS, (float)((unsigned)ids[i - first] + 1u));
    }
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
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        f.us[i] = sbus_to_us(frame->channel[i]);
    }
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
    uint32_t err;

    if (feed == NULL) {
        return;
    }
    err = feed->parity + feed->framing + feed->lost + feed->dropped;
    /* Another bus: the frame, its bytes, the history and the counters belong
     * to the bus before it.  The same bus keeps its last frame on silence. */
    if ((s.fed ? s.bus : (uint8_t)bus_id()) != feed->bus) {
        forget_bus();
    }
    if (s.status != feed->status || s.refusal != feed->refusal
        || s.line_err != err || s.bus != feed->bus || !s.fed) {
        s.status = feed->status;
        s.refusal = feed->refusal;
        s.line_err = err;
        s.bus = feed->bus;
        s.fed = true;
        ++s.rev;
    }
    if (s.old_iomcu != feed->old_iomcu || s.held_refused != feed->held_refused
        || s.auto_state != feed->auto_state) {
        s.old_iomcu = feed->old_iomcu;
        s.held_refused = feed->held_refused;
        s.auto_state = feed->auto_state;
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
        || feed->stats.bad_tail != s.stats.bad_tail) {
        s.stats = feed->stats;
        ++s.rev;
    }
    if (feed->status == RX_LINK_S_RUN && feed->have
        && feed->gen != s.seen_gen) {
        const uint32_t d = (uint32_t)(feed->gen - s.seen_gen);

        s.seen_gen = feed->gen;
        ingest(&feed->frame, &feed->stats, feed->raw, feed->raw_len,
               feed->now_ms, d > 64u ? 64u : (unsigned)d);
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

/** @brief The list row under a point, or -1. */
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
 * @brief The screen's controls: the tabs, the two faces and their list,
 *        the state word (a tap asks the line again) and the PROG 5V box.
 *        One finger at a time; every control but the box's OFF and ON hold
 *        acts on the release.
 * @param evt The event.
 */
static void event(const touch_event_t *evt)
{
    const int x = evt->point.x;
    const int y = evt->point.y;
    const bool up = evt->type == TOUCH_EVENT_UP;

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
        if (prog5v_box_shown()
            && gfx_rect_contains(prog5v_box_button(&s.p5), x, y)) {
            if (prog5v_box_press(&s.p5)) {
                s.press = PR_P5;
            } else {
                ui_router_set_alert(TR(P5_LOCKED));
            }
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
    case PR_P5:
        if (!up) {
            if (prog5v_box_drag(&s.p5, x, y)) {
                let_go();
            }
            break;
        }
        prog5v_box_release(&s.p5, evt);
        let_go();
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
}

/**
 * @brief The screen goes: the line is given back, and a PROG 5V this screen
 *        switched on goes off.
 */
static void leave(void)
{
    rx_want_post(false, port_id(), ask_bus());
    prog5v_box_left(PROG5V_BY_RECEIVER);
    prog5v_box_cancel(&s.p5);
    s.list_open = false;
    s.press = PR_NONE;
}

/**
 * @brief Every frame: the PROG 5V box's hold, and a repaint when the box
 *        changes or comes or goes.
 * @param dt_s Seconds since the last call.
 */
static void tick(float dt_s)
{
    prog5v_box_tick(&s.p5, dt_s);
    if (s.press == PR_P5 && !s.p5.pressed) {
        let_go();
    }
    if (s.p5.rev != s.p5_rev || prog5v_box_shown() != s.p5_shown) {
        s.p5_rev = s.p5.rev;
        s.p5_shown = prog5v_box_shown();
        analyser_invalidate();
        ++s.rev;
    }
}

/* ----------------------------------------------------------------- drawing */

/**
 * @brief The traces' colour: faint while the receiver is silent, danger in
 *        failsafe, the accent otherwise.
 * @return The colour.
 */
static gfx_color_t live(void)
{
    if (s.silent) {
        return ui_theme_color(UI_C_TEXT_FAINT);
    }
    return (s.have && s.frame.failsafe) ? ui_theme_color(UI_C_DANGER)
                                        : ui_theme_color(UI_C_ACCENT);
}

/**
 * @brief One channel's lane: its name, its trace, and its current value.
 * @param c  The canvas.
 * @param ch The channel, 0 to 15: columns of eight, top down.
 */
static void draw_lane(gfx_canvas_t *c, int ch)
{
    const int col = ch / ROWS;
    const int row = ch % ROWS;
    const int x0  = PAD + 8 + col * COL_W;
    const int y   = LANE_TOP + row * LANE_H;
    const int mid = y + LANE_H / 2;

    const int tx = x0 + LAB_W;
    const int bx = tx + TRACE_W + BAR_GAP;
    const int vx = bx + BAR_W + VAL_GAP;

    const int gh   = LANE_H - 14;
    const int half = gh / 2 - 2;

    char lbl[16];
    snprintf(lbl, sizeof(lbl), "CH%02d", (ch + 1) & 0xFF);
    gfx_text(c, x0, mid - 10, lbl, AN_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);

    /*
     * The trace runs in a trough of the same sunk colour the bar sits in, so
     * the two halves of a lane read as one instrument.
     */
    gfx_fill_round_rect(c, tx, mid - gh / 2, TRACE_W, gh, 4,
                        ui_theme_color(UI_C_PANEL_SUNK));

    /*
     * The neutral line is the trace colour at 56/255 over the sunk panel
     * colour: the unlit-segment convention the numerals and the servo rings
     * use.
     */
    gfx_hline(c, tx, mid, TRACE_W,
              gfx_lerp(ui_theme_color(UI_C_PANEL_SUNK), live(), 56));

    /* A rule under the lane, so a trace that wanders near the edge of its
     * own row cannot be read as belonging to the next one. */
    if (row < ROWS - 1) {
        gfx_hline(c, x0, y + LANE_H - 1, LANE_W,
                  gfx_lerp(ui_theme_color(UI_C_PANEL),
                           ui_theme_color(UI_C_EDGE), 130));
    }

    const gfx_color_t ink = live();
    /* A frame of fewer channels leaves the lanes past it empty. */
    const bool used = s.have && (unsigned)ch < s.frame.n;
    const unsigned n = used ? s.filled : 0u;

    if (n > 0u) {
        /*
         * Clipped to the trough while the trace is drawn.  Three things put
         * ink outside it otherwise: the newest column starts at the right
         * edge and is a whole pitch wide, a span between two samples is drawn
         * 1px taller than it measures so a flat run stays visible, and the
         * trough's corners are rounded while the columns are not.
         */
        const gfx_rect_t trough = { (int16_t)tx, (int16_t)(mid - gh / 2),
                                    (int16_t)TRACE_W, (int16_t)gh };
        const gfx_rect_t was = c->clip;
        if (gfx_clip_set(c, trough)) {
            /*
             * Oldest at the left, newest at the right, so a change arrives at
             * the edge you are already looking at and walks away from it.
             */
            int prev_y = 0;
            bool joined = false;
            for (unsigned i = 0; i < n; ++i) {
                const unsigned idx = (s.head + HIST - n + i) % HIST;
                const int v  = s.hist[ch][idx];
                const int px = tx + TRACE_W - PITCH
                               - (int)((n - 1u - i) * PITCH);
                if (v == HIST_GAP) {
                    /* The dropout: the trough's height, and no span joins
                     * the samples on its two sides. */
                    gfx_fill_rect(c, px, mid - gh / 2, PITCH, gh,
                                  ui_theme_color(UI_C_TEXT_DIM));
                    joined = false;
                    continue;
                }
                const int py = mid - (v * half) / 1000;
                if (!joined) {
                    prev_y = py;
                    joined = true;
                }
                const int top = (py < prev_y) ? py : prev_y;
                const int bot = (py < prev_y) ? prev_y : py;
                gfx_fill_rect(c, px, top, PITCH, bot - top + 1, ink);
                prev_y = py;
            }
        }
        c->clip = was;
    }

    /*
     * The bar, filled from its own center.  A control channel's interesting
     * quantity is how far it is from neutral and which way, and a bar growing
     * from one end puts that sign in the number rather than in the picture.
     */
    const int bh = 16;
    gfx_fill_round_rect(c, bx, mid - bh / 2, BAR_W, bh, bh / 2,
                        ui_theme_color(UI_C_PANEL_SUNK));
    if (used) {
        const int bmid  = bx + BAR_W / 2;
        const int reach = BAR_W / 2 - 3;
        const int v     = position((unsigned)ch);
        int span = (v * reach) / 1000;
        if (span >= 0) {
            gfx_fill_round_rect(c, bmid, mid - bh / 2 + 2,
                                (span < 3) ? 3 : span, bh - 4, 2, ink);
        } else {
            gfx_fill_round_rect(c, bmid + span, mid - bh / 2 + 2,
                                (-span < 3) ? 3 : -span, bh - 4, 2, ink);
        }
        gfx_vline(c, bmid, mid - bh / 2, bh, ui_theme_color(UI_C_TEXT_DIM));
    }

    char val[16];
    if (used) {
        snprintf(val, sizeof(val), "%u", (unsigned)s.frame.us[ch]);
    } else {
        snprintf(val, sizeof(val), "---");
    }
    gfx_text_in(c, (gfx_rect_t){ (int16_t)vx, (int16_t)(mid - 8),
                                 (int16_t)VAL_W, 16 },
                val, AN_FONT_FINE,
                (used && !s.silent) ? ui_theme_color(UI_C_TEXT)
                                      : ui_theme_color(UI_C_TEXT_FAINT), 1,
                GFX_ALIGN_RIGHT);
}

/**
 * @brief CHANNELS: the sixteen lanes.
 * @param c The canvas.
 */
static void draw_channels(gfx_canvas_t *c)
{
    for (int i = 0; i < 16; ++i) {
        /* An open list covers the lanes under it: they are not drawn. */
        if (s.list_open) {
            const gfx_rect_t b = list_box();
            const int x0 = PAD + 8 + (i / ROWS) * COL_W;
            const int y = LANE_TOP + (i % ROWS) * LANE_H;

            if (x0 < b.x + b.w && x0 + LANE_W > b.x && y < b.y + b.h
                && y + LANE_H > b.y) {
                continue;
            }
        }
        draw_lane(c, i);
    }
}

/**
 * @brief The label of the decoder's last counter: wrong footers for S.BUS,
 *        wrong CRCs for the buses that carry one.
 * @return The label.
 */
static const char *tail_label(void)
{
    return rxbus_tail_is_crc(shown_bus()) ? TR(AN_STAT_BAD_CRC)
                                          : TR(AN_STAT_BAD_TAIL);
}

/**
 * @brief RAW DATA: the last frame's bytes, eight to a row, the header and
 *        footer in the accent colour, then the byte count and the decoder's
 *        counters.
 * @param c The canvas.
 */
static void draw_raw(gfx_canvas_t *c)
{
    const int x = PAD + 14;
    gfx_text(c, x, LCARD_Y + 14, TR(AN_LAST_FRAME), AN_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);

    if (!s.have) {
        gfx_text(c, x, LCARD_Y + 48, TR(AN_NOTHING_YET), AN_FONT_LABEL,
                 ui_theme_color(UI_C_TEXT_FAINT), 1);
        return;
    }

    /* Header and footer called out, because those are the two bytes that
     * decide whether the twenty-three between them meant anything. */
    for (unsigned i = 0; i < s.raw_len; ++i) {
        const int col = (int)(i % 8u), row = (int)(i / 8u);
        char hex[8];
        snprintf(hex, sizeof(hex), "%02X", s.raw[i]);
        const bool ends = (i == 0u) || (i + 1u == s.raw_len);
        gfx_text(c, x + col * RAW_PITCH_X, RAW_Y + row * RAW_PITCH_Y, hex,
                 AN_FONT_FINE,
                 ends ? ui_theme_color(UI_C_ACCENT)
                      : ui_theme_color(UI_C_TEXT), 1);
    }

    /* Four rows at least, so a 25-byte frame keeps its place; a longer one
     * pushes the lines under it down. */
    const int rows = (s.raw_len > 32u) ? (int)((s.raw_len + 7u) / 8u) : 4;
    const int y = RAW_Y + rows * RAW_PITCH_Y + 12;
    const uint32_t gap = rxbus_gap_us(shown_bus());
    char line[80];
    if (gap != 0u) {
        snprintf(line, sizeof(line), TR(AN_BYTES), s.raw_len, (unsigned)gap);
    } else {
        snprintf(line, sizeof(line), TR(AN_BYTES_LEN), s.raw_len);
    }
    gfx_text(c, x, y, line, AN_FONT_FINE,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    snprintf(line, sizeof(line), "%s %u   %s %u",
             TR(AN_STAT_RESYNC), (unsigned)s.stats.resyncs,
             tail_label(), (unsigned)s.stats.bad_tail);
    gfx_text(c, x, y + 24, line, AN_FONT_FINE,
             ui_theme_color(UI_C_TEXT_FAINT), 1);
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
    if (s.auto_state == (uint8_t)RXBUS_AUTO_REFUSED) {
        return TR(AN_WHY_AUTO_OLD);
    }
    if (s.held_refused != (uint8_t)RX_LINK_HELD_NONE) {
        return s.held_refused == (uint8_t)RX_LINK_HELD_BUS
                   ? TR(AN_WHY_BUS_HELD) : TR(AN_WHY_RESTART_OLD);
    }
    switch ((rx_link_status_t)s.status) {
    case RX_LINK_S_DOWN:     return TR(AN_WHY_DOWN);
    case RX_LINK_S_NO_PAGE:  return TR(AN_WHY_NO_PAGE);
    case RX_LINK_S_IDLE:
    case RX_LINK_S_OPENING:  return TR(AN_WHY_OPENING);
    case RX_LINK_S_STOPPED:  return TR(AN_WHY_STOPPED);
    case RX_LINK_S_NOT_BACK: return TR(AN_WHY_NOT_BACK);
    case RX_LINK_S_REFUSED:
        switch ((link_rx_ref_t)s.refusal) {
        case LINK_RX_REF_BUSY:
        case LINK_RX_REF_HELD:   return TR(AN_WHY_HELD);
        case LINK_RX_REF_UNSAFE: return TR(AN_WHY_UNSAFE);
        case LINK_RX_REF_NO_PIN: return TR(AN_WHY_NO_PIN);
        default:                 return TR(AN_WHY_REFUSED);
        }
    case RX_LINK_S_RUN:
    default:
        break;
    }
    if (s.silent && s.auto_state == (uint8_t)RXBUS_AUTO_TRYING) {
        static char why[64];

        snprintf(why, sizeof(why), TR(AN_WHY_AUTO), rxbus_name(shown_bus()));
        return why;
    }
    return s.silent        ? TR(AN_WHY_SILENT)
         : s.frame.failsafe   ? TR(AN_WHY_FAILSAFE)
         : s.frame.frame_lost ? TR(AN_WHY_LOST)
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
    gfx_text_in(c, (gfx_rect_t){ (int16_t)(x + 90), (int16_t)y,
                                 (int16_t)(RCARD_W - 24 - 90), 20 },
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
    if (s.auto_state == (uint8_t)RXBUS_AUTO_TRYING) {
        snprintf(buf, sizeof(buf), TR(AN_BUS_TRY), rxbus_name(shown_bus()));
    } else if (s.auto_state == (uint8_t)RXBUS_AUTO_FOUND) {
        snprintf(buf, sizeof(buf), TR(AN_BUS_FOUND), rxbus_name(shown_bus()));
    } else {
        snprintf(buf, sizeof(buf), "%s", rxbus_name(shown_bus()));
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

    snprintf(buf, sizeof(buf), "%u", (unsigned)s.line_err);
    stat_row(c, 5, TR(AN_STAT_LINE), s.status == (uint8_t)RX_LINK_S_RUN
                                         ? buf : "---");

    if (!rxbus_digital(shown_bus())) {
        if (rxbus_has_link(shown_bus())) {
            draw_link(c);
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
        ui_choice_row(c, list_row(i), list_text(i, buf, sizeof(buf)),
                      list_chosen(i),
                      s.press == PR_LIST && s.press_row == i);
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
        /* The footer: the screen's name; RECEIVER has no hold and no
         * list. */
        ui_footer_name(c, ui_footer_rect(UI_FOOTER_NAME), "RECEIVER", NULL,
                       false);
        s.drawn_mask |= bit;
    }

    if (s.drawn[buf] == s.rev) {
        return;
    }
    s.drawn[buf] = s.rev;

    ui_tabs_render(&s.tabs, c);
    draw_faces(c);
    gfx_fill_rect(c, PAD + 1, LCARD_Y + 1, LCARD_W - 2, LCARD_H - 2,
                  ui_theme_color(UI_C_PANEL));
    if (s.tabs.selected == ANALYSER_PANE_CHANNELS) {
        draw_channels(c);
    } else {
        draw_raw(c);
    }
    if (prog5v_box_shown()) {
        prog5v_box_render(&s.p5, c);
    }
    draw_right(c);
    draw_list(c);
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
    prog5v_box_cancel(&s.p5);
    s.press = PR_NONE;
    s.press_row = -1;
    /* The tab row may already be drawn pressed in both framebuffers; a
     * cleared press with the same revision would leave it painted held. */
    ++s.rev;
}

/** @brief The screen, as the router takes it. */
static const ui_screen_t k_screen = {
    .title  = "RECEIVER",
    .covered = ui_screen_not_covered,
    .reset  = reset,
    .enter  = enter,
    .leave  = leave,
    .tick   = tick,
    .event  = event,
    .cancel = cancel,
    .render = render,
};

/**
 * @brief The RECEIVER screen.
 * @return The screen.
 */
const ui_screen_t *analyser_screen(void) { return &k_screen; }
