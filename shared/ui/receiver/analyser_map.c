/**
 * @file
 * @brief RECEIVER's MAPPING tab.  See analyser_map_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "analyser_map_int.h"

#include <stdio.h>
#include <string.h>

#include "analyser_pass.h"
#include "link_pages_rx.h"
#include "outputs_screen.h"
#include "port_order.h"
#include "rx_pick.h"
#include "settings.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_widgets.h"

/** @brief No bank channel. */
#define NO_CH (-1)
/** @brief The press is on OPEN OUTPUTS. */
#define ON_OPEN (-2)

/** @brief The outputs shown, in the order of outs(). */
typedef struct {
    uint16_t board;                  /**< the binding's board            */
    unsigned n;                      /**< how many                       */
    uint8_t  ch[RXP_UI_CHANNELS];    /**< the bank channel of each       */
    uint8_t  index[RXP_UI_CHANNELS]; /**< its pin's catalogue entry      */
} outs_t;

static struct {
    int      press; /**< the bank channel pressed, ON_OPEN, NO_CH        */
    int      open;  /**< the bank channel of the open list, NO_CH        */
    uint32_t rev;   /**< the list's and the map's changes at the last tick */
    uint32_t look;  /**< settings_look() at the last tick */
    bind_read_t read; /**< the reading's state then                      */
    outs_t   outs;  /**< the outputs shown then                          */
} m = { .press = NO_CH, .open = NO_CH }; /**< The tab's state. */

/**
 * @brief Whether the panel has the outputs' binding from the IOmcu.
 * @return true when it has, and it names a board
 */
static bool binding_read(void)
{
    const outbind_t *b = outputs_screen_binding();

    return b != NULL && b->board != 0u
           && outputs_screen_read_state() == BIND_READ_OK;
}

/**
 * @brief Whether the last read gave pages no binding describes.
 * @return true when it did
 */
static bool binding_odd(void)
{
    return outputs_screen_read_state() == BIND_READ_ODD;
}

/**
 * @brief Where a catalogue pin stands among the board's output positions.
 * @param board the board
 * @param index the pin's catalogue entry
 * @return port_order_rank()'s
 */
static uint8_t rank_of(uint16_t board, uint8_t index)
{
    return port_order_rank(board, outbind_pins(board)[index].gpio);
}

/**
 * @brief The servo PWM outputs of the binding read.
 * @return the outputs by their positions on a board with connectors
 *         (port_order.h), else by rising bank channel; none while the binding
 *         is not read
 */
static outs_t outs(void)
{
    const outbind_t *b = outputs_screen_binding();
    int index[RXP_UI_CHANNELS];
    outs_t o;

    memset(&o, 0, sizeof(o));
    if (!binding_read()) {
        return o;
    }
    o.board = b->board;
    for (unsigned k = 0u; k < RXP_UI_CHANNELS; ++k) {
        index[k] = -1;
    }
    for (unsigned i = outbind_pin_count(b->board); i > 0u; --i) {
        const int k = rxp_cell_channel(b, (uint8_t)(i - 1u));

        if (k >= 0) {
            index[k] = (int)(i - 1u);
        }
    }
    for (unsigned k = 0u; k < RXP_UI_CHANNELS; ++k) {
        if (index[k] < 0) {
            continue;
        }
        /* Before the outputs that stand further along. */
        const uint8_t rank = rank_of(b->board, (uint8_t)index[k]);
        unsigned at = o.n;
        while (at > 0u && rank_of(b->board, o.index[at - 1u]) > rank) {
            o.ch[at] = o.ch[at - 1u];
            o.index[at] = o.index[at - 1u];
            --at;
        }
        o.ch[at] = (uint8_t)k;
        o.index[at] = (uint8_t)index[k];
        ++o.n;
    }
    return o;
}

/**
 * @brief Whether @p a and @p b show the same outputs of one board.
 * @param a the outputs of one look
 * @param b those of another
 * @return true when they do
 */
static bool same_outs(const outs_t *a, const outs_t *b)
{
    return a->board == b->board && a->n == b->n
           && memcmp(a->ch, b->ch, sizeof(a->ch)) == 0
           && memcmp(a->index, b->index, sizeof(a->index)) == 0;
}

/**
 * @brief Face @p i's place, whether an output stands there or not.
 * @param i the face, from 0, row by row
 * @return its box, body pixels
 */
static gfx_rect_t face(unsigned i)
{
    return gfx_rect_make(ANM_X + (int)(i % ANM_COLS) * (ANM_W + ANM_COL_GAP),
                         ANM_Y + (int)(i / ANM_COLS) * (ANM_H + ANM_GAP),
                         ANM_W, ANM_H);
}

/**
 * @brief The face of @p o under a point, or -1.
 * @param o the outputs shown
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return the face, from 0
 */
static int face_at(const outs_t *o, int x, int y)
{
    for (unsigned i = 0u; i < o->n; ++i) {
        if (gfx_rect_contains(face(i), x, y)) {
            return (int)i;
        }
    }
    return -1;
}

/**
 * @brief The text of bank channel @p k's face.
 * @param k the bank channel, from 0
 * @param buf takes the text
 * @param n the size of @p buf, bytes
 */
static void text_of(unsigned k, char *buf, size_t n)
{
    const uint16_t e = rxp_map_get(k);
    char name[8];

    rxp_out_name(k, name, sizeof(name));
    if ((e & LINK_RP_MAP_CH) == 0u) {
        (void)snprintf(buf, n, TR(RXP_MAP_NONE), name);
        return;
    }
    (void)snprintf(buf, n, TR(RXP_LIST_ROW), name,
                   (unsigned)(e & LINK_RP_MAP_CH),
                   (e & LINK_RP_MAP_REVERSE) != 0u ? TR(RXP_LIST_REV) : "");
    /* The row's third field is empty here: no space at the end. */
    const size_t len = strlen(buf);

    if (len != 0u && buf[len - 1u] == ' ') {
        buf[len - 1u] = '\0';
    }
}

void analyser_map_reset(void)
{
    m.press = NO_CH;
    m.open = NO_CH;
    rx_pick_reset();
}

void analyser_map_leave(void)
{
    m.press = NO_CH;
    m.open = NO_CH;
    rx_pick_reset();
}

void analyser_map_cancel(void)
{
    m.press = NO_CH;
    rx_pick_cancel();
}

/**
 * @brief The settings RECEIVER shows, as one number: the port, the bus and
 *        the S.BUS scale, whoever set them.
 * @return the number
 */
static uint32_t settings_look(void)
{
    return ((uint32_t)settings_get_int(SET_RX_PORT) << 16)
           ^ ((uint32_t)settings_get_int(SET_RX_BUS) << 8)
           ^ (uint32_t)settings_get_int(SET_SBUS_IN_SCALE);
}

anm_gap_t analyser_map_gap(void)
{
    if (!binding_read()) {
        return binding_odd() ? ANM_GAP_ODD : ANM_GAP_UNREAD;
    }
    const outs_t o = outs();
    for (unsigned i = 0u; i < o.n; ++i) {
        if ((rxp_map_get(o.ch[i]) & LINK_RP_MAP_CH) != 0u) {
            return ANM_GAP_NONE;
        }
    }
    return ANM_GAP_EMPTY;
}

bool analyser_map_tick(float dt_s)
{
    rx_pick_tick(dt_s);
    if (rx_pick_is_open()) {
        const int index = rx_pick_index();

        /* An ARM on its way fixes the map: the list closes under it. */
        if (!binding_read() || analyser_pass_arming()
            || rxp_cell_channel(outputs_screen_binding(), (uint8_t)index)
                   != m.open) {
            rx_pick_close();
        }
    }
    const uint32_t rev = rx_pick_revision() + rxp_map_revision();
    const outs_t o = outs();
    const bind_read_t read = outputs_screen_read_state();
    const uint32_t look = settings_look();
    const bool moved = rev != m.rev || look != m.look || read != m.read
                       || !same_outs(&o, &m.outs);

    m.rev = rev;
    m.look = look;
    m.read = read;
    m.outs = o;
    return moved;
}

bool analyser_map_list_event(const touch_event_t *evt)
{
    return rx_pick_spends(evt) || rx_pick_event(evt) != RX_PICK_PASS;
}

bool analyser_map_press(int x, int y)
{
    const outs_t o = outs();
    const int i = face_at(&o, x, y);

    m.press = i >= 0 ? (int)o.ch[i]
              : gfx_rect_contains(analyser_map_open_rect(), x, y) ? ON_OPEN
                                                                  : NO_CH;
    return m.press != NO_CH;
}

/** @brief Opens OUTPUTS on SERVO PWM, where the pins are bound. */
static void open_outputs(void)
{
    const outbind_proto_t *p = outbind_protos();

    for (uint8_t i = 0u; i < OUTBIND_PROTOS; ++i) {
        if (p[i].driver == OUT_DRIVER_PWM && p[i].role == OUT_ROLE_SURFACE) {
            outputs_screen_open_on(i);
            break;
        }
    }
    ui_router_goto(SCREEN_OUTPUTS);
}

void analyser_map_lift(const touch_event_t *evt)
{
    const outs_t o = outs();
    const int i = face_at(&o, evt->point.x, evt->point.y);
    const int was = m.press;

    m.press = NO_CH;
    if (was == ON_OPEN) {
        if (gfx_rect_contains(analyser_map_open_rect(), evt->point.x,
                              evt->point.y) && touch_event_is_tap_up(evt)) {
            open_outputs();
        }
        return;
    }
    if (i < 0 || (int)o.ch[i] != was || !touch_event_is_tap_up(evt)) {
        return;
    }
    if (analyser_pass_arming()) {
        ui_action_refused(rxp_map_locked());
        return;
    }
    /* The list's shadow, 4px, stays inside the card and off the supplies. */
    if (rx_pick_open(o.ch[i], o.index[i], face((unsigned)i),
                     gfx_rect_make(UI_MARGIN + 4, ANL_LCARD_Y + 4,
                                   ANL_LCARD_W - 12,
                                   ANR_P5_Y - 4 - (ANL_LCARD_Y + 4)))) {
        m.open = was;
        analyser_pass_drop_press();
    }
}

unsigned analyser_map_count(void)
{
    return outs().n;
}

gfx_rect_t analyser_map_face(unsigned i)
{
    return i < outs().n ? face(i) : gfx_rect_make(0, 0, 0, 0);
}

gfx_rect_t analyser_map_open_rect(void)
{
    return binding_odd() || (binding_read() && outs().n == 0u)
               ? gfx_rect_make(ANM_X, ANM_OPEN_Y, ANM_OPEN_W, UI_TAP_MIN)
               : gfx_rect_make(0, 0, 0, 0);
}

void analyser_map_text(unsigned i, char *buf, size_t n)
{
    const outs_t o = outs();

    if (n != 0u) {
        buf[0] = '\0';
    }
    if (i < o.n) {
        text_of(o.ch[i], buf, n);
    }
}

/**
 * @brief Whether an open list reaches @p r.
 * @param r       The rectangle.
 * @param covered The open bus or port list's box, or NULL.
 * @return true when that one or the receiver list does.
 */
static bool under_list(gfx_rect_t r, const gfx_rect_t *covered)
{
    return (covered != NULL && gfx_rect_intersect(r, *covered, NULL))
           || (rx_pick_is_open()
               && gfx_rect_intersect(r, rx_pick_rect(), NULL));
}

/**
 * @brief A line of text at ANM_X, unless a list reaches it.
 * @param c the canvas
 * @param y the line's top, body pixels
 * @param text the text
 * @param ink its colour
 * @param covered the open list's box, NULL for none
 */
static void line_at(gfx_canvas_t *c, int y, const char *text,
                    ui_color_id_t ink, const gfx_rect_t *covered)
{
    const gfx_rect_t r = gfx_rect_make(
        ANM_X, y, gfx_text_width(AN_FONT_LABEL, text, 1),
        gfx_text_height(AN_FONT_LABEL, 1));

    if (!under_list(r, covered)) {
        gfx_text(c, r.x, r.y, text, AN_FONT_LABEL, ui_theme_color(ink), 1);
    }
}

void analyser_map_draw(gfx_canvas_t *c, const gfx_rect_t *covered)
{
    const outs_t o = outs();
    const gfx_rect_t btn = analyser_map_open_rect();

    line_at(c, ANM_HEAD_Y, TR(RXP_LIST_HEAD), UI_C_TEXT_DIM, covered);
    for (unsigned i = 0u; i < o.n; ++i) {
        if (!under_list(face(i), covered)) {
            char text[40];

            text_of(o.ch[i], text, sizeof(text));
            ui_choice_face(c, face(i), text, m.press == (int)o.ch[i], false);
        }
    }
    if (o.n != 0u) {
        const char *locked = rxp_map_locked();

        line_at(c, ANM_HINT_Y, locked == NULL ? TR(RXP_MAP_HINT) : locked,
                locked == NULL ? UI_C_TEXT_DIM : UI_C_WARN, covered);
        return;
    }
    line_at(c, ANM_Y, binding_read()  ? TR(RXP_MAP_EMPTY)
                        : binding_odd() ? TR(OUT_NOT_MAPPED)
                                        : TR(RXP_MAP_UNREAD),
            UI_C_TEXT_DIM, covered);
    if (btn.w != 0 && !under_list(btn, covered)) {
        ui_button_font(c, btn, TR(RXP_MAP_OPEN), ui_theme_color(UI_C_PANEL_HI),
                       m.press == ON_OPEN, true, UI_FONT_BODY);
    }
}

void analyser_map_draw_list(gfx_canvas_t *c)
{
    rx_pick_draw(c);
}
