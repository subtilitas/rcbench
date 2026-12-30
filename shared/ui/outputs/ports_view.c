/**
 * @file
 * @brief The rbmod carrier's ports in the bench case.  See ports_view.h.
 *
 * The wall's numbers are hundredths of a millimetre in the operator's
 * frame: u from the case's left edge as the operator faces the display, z
 * from the display's glass into the case.  They are the bottom wall of
 * rcbench_case_body.stl, the carrier placed by its six mounting holes on
 * the six holes of the case's back (0.05mm).
 *
 * SPDX-License-Identifier: MIT
 */

#include "ports_view.h"
#include "ports_view_test.h"

#include <stdio.h>
#include <string.h>

#include "out_bind.h"
#include "outputs_screen.h"
#include "port_name.h"
#include "prog_choice.h"
#include "settings_sensors.h"
#include "ui_board.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* ----------------------------------------------------------- the wall */

#define CASE_W   17128   /**< the case's width                       */
#define BAND_Z0  400     /**< the band's top: 4mm from the glass      */
#define BAND_Z1  2300    /**< its bottom: 23mm                        */
#define XT60_U0  1944    /**< the XT60's opening, square end          */
#define XT60_U1  3884    /**< its rounded end                         */
#define XT60_Z0  820     /**< its top                                 */
#define XT60_Z1  2080    /**< its bottom                              */
#define XT60_CUT 150     /**< the rounded end's corners               */
#define XT60_H0  1644    /**< its left screw hole                     */
#define XT60_H1  4214 /**< its right screw hole */
#define XT60_HZ  1450 /**< the screw holes' z */
#define XT60_HR  190 /**< their radius */
#define USB_R0   5064    /**< the USB-C socket's recess               */
#define USB_R1   7664 /**< the recess's right edge */
#define USB_RZ0  (-100) /**< its top, above the band */
#define USB_RZ1  1900 /**< its bottom */
#define USB_U0   5884    /**< its slot                                */
#define USB_U1   6844 /**< the slot's right edge */
#define USB_Z0   730 /**< its top */
#define USB_Z1   990 /**< its bottom */
#define USB_H0   5514    /**< its left screw hole                     */
#define USB_H1   7264 /**< its right screw hole */
#define USB_HZ   860 /**< the screw holes' z */
#define USB_HR   240 /**< their radius */
#define J2_U0    11973   /**< J2's window, left edge                 */
#define J2_U1    13089 /**< its right edge */
#define J1_U0    13883   /**< J1's window, left edge                 */
#define J1_U1    14999 /**< its right edge */
#define WIN_Z0   1252    /**< both windows' top                      */
#define WIN_Z1   2152 /**< the windows' bottom */
#define J2_PIN_L 12150   /**< J2's leftmost pins; the next 2.54mm      */
#define J1_PIN_L 14061   /**< J1's leftmost pins      to the right     */
#define PITCH    254 /**< the header pitch, 2.54mm */
#define PIN_W    100     /**< a pin's square                          */

/** @brief The three rows of a position from the glass back. */
static const int k_row_z[3] = { 1448, 1702, 1956 };
/** @brief The tag of each kind of pin: S, +, GND in this order. */
static const char *const k_row_tag[3] = { "S", "+", "-" };

/**
 * @brief What pin stands in a row: S, + and GND from the top on V2, GND, +
 *        and S on V1.
 * @param row the row, 0 on top
 * @return 0 for S, 1 for +, 2 for GND
 */
static int row_kind(int row)
{
    const outbind_roles_t *r = ui_board_roles();
    return (r != NULL && r->gnd_top) ? 2 - row : row;
}

/**
 * @brief A row's colour.
 * @param row the row, 0 on top
 * @param on lit
 * @param known the order of the rows is known: without it every row is one
 *        colour
 * @return the colour
 */
static gfx_color_t row_color(int row, bool on, bool known)
{
    if (!known) {
        return on ? UI_ACCENT : UI_TEXT_DIM;
    }
    const int kind = row_kind(row);
    if (kind == 0) {
        return on ? UI_ACCENT : UI_TEXT;
    }
    return (kind == 1) ? UI_DANGER : UI_TEXT_FAINT;
}

/* --------------------------------------------------------- the carrier */

bool ports_view_on(void)
{
    const outbind_roles_t *r = ui_board_roles();
    return ui_board() == (uint16_t)OUTBIND_BOARD_RBMOD && r != NULL
           && r->conn_count >= 2u;
}

/**
 * @brief J1 or J2.
 * @param j1 true for J1
 * @return the connector, NULL off the carrier
 */
static const outbind_conn_t *conn(bool j1)
{
    if (!ports_view_on()) {
        return NULL;
    }
    const outbind_roles_t *r = ui_board_roles();
    const uint8_t kind = j1 ? (uint8_t)OUTBIND_CONN_PROG
                            : (uint8_t)OUTBIND_CONN_OUT;
    for (uint8_t k = 0; k < r->conn_count; ++k) {
        if (r->conns[k].kind == kind && r->conns[k].count == 4u) {
            return &r->conns[k];
        }
    }
    return NULL;
}

/**
 * @brief A position's bit.
 * @param j1 true for J1
 * @param pos 1 to 4
 * @return its bit in a mask
 */
static uint8_t bit(bool j1, int pos)
{
    return j1 ? PORTS_J1(pos) : PORTS_J2(pos);
}

uint8_t ports_view_lit_gpios(uint64_t gpios)
{
    uint8_t m = 0u;
    for (int k = 0; k < 2; ++k) {
        const outbind_conn_t *cn = conn(k == 1);
        for (int p = 0; cn != NULL && p < 4; ++p) {
            if (cn->gpio[p] < 64u && ((gpios >> cn->gpio[p]) & 1u) != 0u) {
                m = (uint8_t)(m | bit(k == 1, p + 1));
            }
        }
    }
    return m;
}

uint8_t ports_view_lit_port(int port)
{
    if (port == 0) {
        return PORTS_J2_ALL;
    }
    const uint8_t gpio = (port > 0) ? prog_choice_gpio((unsigned)port)
                                    : PORT_NAME_NO_PIN;
    return (gpio < 64u) ? ports_view_lit_gpios((uint64_t)1u << gpio) : 0u;
}

/**
 * @brief A position's name, "J2-1", or "GPIO 5" without one.
 * @param gpio its pin
 * @param buf at least 12 bytes
 * @param cap its size
 */
static void name_of(uint8_t gpio, char *buf, size_t cap)
{
    if (!port_name_position(ui_board(), gpio, buf, cap)) {
        (void)snprintf(buf, cap, "GPIO %u", (unsigned)gpio);
    }
}

/**
 * @brief The positions a connector may light: none of J1 while its version is
 *        not known.
 * @param lit the positions asked for
 * @return those to light
 */
static uint8_t lit_known(uint8_t lit)
{
    return port_name_j1_known() ? lit : (uint8_t)(lit & PORTS_J2_ALL);
}

/* ------------------------------------------------------ the large pair */

/** @brief The pair's geometry. */
#define PAIR_PITCH 58   /**< a position's width                      */
#define PAIR_TAGS  22   /**< the S/+/- column                        */
#define PAIR_GAP   12   /**< between J2 and J1                       */
#define PAIR_HEAD  32   /**< the heading's height                    */
#define PAIR_ROWP  30   /**< pin row pitch                           */
#define PAIR_WIN   92   /**< the window's height                     */

/**
 * @brief One connector of the pair: heading, window, pins, numbers,
 *        names, GPIOs and the bracket of its + rail.
 * @param c the canvas
 * @param x left edge
 * @param y top edge
 * @param j1 true for J1
 * @param lit the positions to light
 */
static void pair_conn(gfx_canvas_t *c, int x, int y, bool j1, uint8_t lit)
{
    const outbind_conn_t *cn = conn(j1);
    if (cn == NULL) {
        return;
    }
    const bool known = port_name_j1_known();
    lit = lit_known(lit);
    const int w = 4 * PAIR_PITCH;
    const int hw = gfx_text(c, x, y, cn->name, &gfx_font_16x28, UI_ACCENT, 1);
    (void)gfx_text(c, x + hw + 8, y + 8, j1 ? TR(LAYOUT_PROG) : TR(LAYOUT_OUT),
                   &gfx_font_8x16, UI_TEXT_DIM, 1);
    const int top = y + PAIR_HEAD;
    const bool any = (lit & (j1 ? PORTS_J1_ALL : PORTS_J2_ALL)) != 0u;
    gfx_fill_round_rect(c, x, top, w, PAIR_WIN, 4, UI_PANEL_SUNK);
    gfx_draw_round_rect(c, x, top, w, PAIR_WIN, 4, any ? UI_ACCENT : UI_EDGE);
    for (int i = 0; i < 4; ++i) {
        const int pos = ports_view_pos(i);
        const int px = x + i * PAIR_PITCH;
        const int cx = px + PAIR_PITCH / 2;
        const bool on = (lit & bit(j1, pos)) != 0u;
        if (on) {
            gfx_fill_round_rect(c, px + 3, top + 3, PAIR_PITCH - 6,
                                PAIR_WIN - 6, 3, UI_PANEL_HI);
            gfx_draw_round_rect(c, px + 3, top + 3, PAIR_PITCH - 6,
                                PAIR_WIN - 6, 3, UI_ACCENT);
        }
        for (int row = 0; row < 3; ++row) {
            gfx_fill_rect(c, cx - 7, top + 9 + row * PAIR_ROWP, 14, 14,
                          row_color(row, on, known));
        }
        char s[12];
        (void)snprintf(s, sizeof(s), "%d", pos);
        const int ny = top + PAIR_WIN + 6;
        (void)gfx_text(c, cx - gfx_text_width(&gfx_font_16x28, s, 1) / 2, ny,
                       s, &gfx_font_16x28, on ? UI_ACCENT : UI_TEXT, 1);
        if (j1 && !known) {
            continue;           /* its pin and so its name follow the version */
        }
        /* A name wider than its position takes the 6 x 12 face. */
        name_of(cn->gpio[pos - 1], s, sizeof(s));
        const gfx_font_t *nf = &gfx_font_8x16;
        if (gfx_text_width(nf, s, 1) > PAIR_PITCH - 6) {
            nf = &gfx_font_6x12;
        }
        (void)gfx_text(c, cx - gfx_text_width(nf, s, 1) / 2,
                       ny + 32 + (nf == &gfx_font_6x12 ? 2 : 0), s, nf,
                       on ? UI_ACCENT : UI_TEXT, 1);
        (void)snprintf(s, sizeof(s), "GPIO %u", (unsigned)cn->gpio[pos - 1]);
        (void)gfx_text(c, cx - gfx_text_width(&gfx_font_8x16, s, 1) / 2,
                       ny + 50, s, &gfx_font_8x16, UI_TEXT_DIM, 1);
    }
    const int by = top + PAIR_WIN + 76;
    if (j1) {
        const outbind_roles_t *r = ui_board_roles();
        char line[32];
        gfx_fill_rect(c, x + 4, by, w - 8, 2, UI_DANGER);
        (void)snprintf(line, sizeof(line), TR(PV_PROG_5V),
                       (unsigned)r->prog_5v_en);
        (void)gfx_text(c, x + (w - gfx_text_width(&gfx_font_8x16, line, 1)) / 2,
                       by + 6, line, &gfx_font_8x16, UI_TEXT_DIM, 1);
        return;
    }
    /* The left two positions on one rail, the right two on the other, as
     * J2's nets say. */
    for (int half = 0; half < 2; ++half) {
        const char *rail = cn->rail[ports_view_pos(2 * half) - 1];
        const size_t n = strlen(rail);
        const bool a = n > 0u && rail[n - 1u] == 'A';
        const int bx = x + half * 2 * PAIR_PITCH + 4;
        const int bw = 2 * PAIR_PITCH - 8;
        gfx_fill_rect(c, bx, by, bw, 2, UI_DANGER);
        const char *t = a ? TR(PV_RAIL_A) : TR(PV_RAIL_B);
        (void)gfx_text(c, bx + (bw - gfx_text_width(&gfx_font_8x16, t, 1)) / 2,
                       by + 6, t, &gfx_font_8x16, UI_TEXT_DIM, 1);
    }
}

void ports_view_card(gfx_canvas_t *c, gfx_rect_t r, uint8_t lit)
{
    if (!ports_view_on()) {
        return;
    }
    ui_card(c, r, UI_PANEL);
    const int x = r.x + 6;
    const int y = r.y + 8;
    const int top = y + PAIR_HEAD;
    const bool known = port_name_j1_known();
    for (int row = 0; known && row < 3; ++row) {
        (void)gfx_text(c, x + 4, top + 4 + row * PAIR_ROWP, k_row_tag[row_kind(row)],
                       &gfx_font_12x24, row_color(row, false, true), 1);
    }
    pair_conn(c, x + PAIR_TAGS, y, false, lit);
    pair_conn(c, x + PAIR_TAGS + 4 * PAIR_PITCH + PAIR_GAP, y, true, lit);
    int bw = 0, bh = 0;
    ports_view_band_size(275, &bw, &bh);
    const int band_y = top + PAIR_WIN + 108;
    ports_view_band(c, r.x + (r.w - bw) / 2, band_y, 275, false, lit);
    const int ly = band_y + bh + 12;
    const char *orient = !known                      ? TR(PV_UNREAD)
                         : ui_board_roles()->gnd_top ? TR(PV_ORIENT_V1)
                                                     : TR(PV_ORIENT);
    (void)gfx_text(c, x + 4, ly, orient, &gfx_font_8x16,
                   known ? UI_TEXT_DIM : UI_WARN, 1);
    (void)gfx_text(c, x + 4, ly + 20, TR(PV_WHERE), &gfx_font_8x16,
                   UI_TEXT_DIM, 1);
    (void)gfx_text(c, x + 4, ly + 40, TR(PV_RAILS), &gfx_font_8x16,
                   UI_TEXT_DIM, 1);
}

/* ----------------------------------------------------- one, compact */

int ports_view_conn(gfx_canvas_t *c, int x, int y, bool j1, int pitch,
                    uint8_t lit)
{
    const outbind_conn_t *cn = conn(j1);
    if (cn == NULL || pitch < 44) {
        return y;
    }
    const bool known = port_name_j1_known();
    lit = lit_known(lit);
    const int hw = gfx_text(c, x, y, cn->name, &gfx_font_10x20, UI_ACCENT, 1);
    (void)gfx_text(c, x + hw + 8, y + 6, j1 ? TR(LAYOUT_PROG) : TR(LAYOUT_OUT),
                   &gfx_font_6x12, UI_TEXT_DIM, 1);
    const int cx0 = x + 18;
    const int top = y + 24;
    const int wh = 3 * 18 + 6;
    const bool any = (lit & (j1 ? PORTS_J1_ALL : PORTS_J2_ALL)) != 0u;
    for (int row = 0; known && row < 3; ++row) {
        (void)gfx_text(c, x + 2, top + 2 + row * 18, k_row_tag[row_kind(row)],
                       &gfx_font_8x16, row_color(row, false, true), 1);
    }
    gfx_fill_round_rect(c, cx0, top - 2, 4 * pitch, wh, 3, UI_PANEL_SUNK);
    gfx_draw_round_rect(c, cx0, top - 2, 4 * pitch, wh, 3,
                        any ? UI_ACCENT : UI_EDGE);
    for (int i = 0; i < 4; ++i) {
        const int pos = ports_view_pos(i);
        const int px = cx0 + i * pitch;
        const int cx = px + pitch / 2;
        const bool on = (lit & bit(j1, pos)) != 0u;
        if (on) {
            gfx_fill_round_rect(c, px + 2, top, pitch - 4, wh - 4, 2,
                                UI_PANEL_HI);
            gfx_draw_round_rect(c, px + 2, top, pitch - 4, wh - 4, 2,
                                UI_ACCENT);
        }
        for (int row = 0; row < 3; ++row) {
            gfx_fill_rect(c, cx - 5, top + 5 + row * 18, 10, 10,
                          row_color(row, on, known));
        }
        char s[12];
        (void)snprintf(s, sizeof(s), "%d", pos);
        const int ny = top + wh + 2;
        (void)gfx_text(c, cx - gfx_text_width(&gfx_font_10x20, s, 1) / 2, ny,
                       s, &gfx_font_10x20, on ? UI_ACCENT : UI_TEXT, 1);
        if (j1 && !known) {
            continue;
        }
        name_of(cn->gpio[pos - 1], s, sizeof(s));
        (void)gfx_text(c, cx - gfx_text_width(&gfx_font_6x12, s, 1) / 2,
                       ny + 24, s, &gfx_font_6x12, on ? UI_ACCENT : UI_TEXT, 1);
        (void)snprintf(s, sizeof(s), "GPIO %u", (unsigned)cn->gpio[pos - 1]);
        (void)gfx_text(c, cx - gfx_text_width(&gfx_font_6x12, s, 1) / 2,
                       ny + 38, s, &gfx_font_6x12, UI_TEXT_DIM, 1);
    }
    if (j1 && !known) {
        /* Where J1's names and GPIOs stand once the version is read. */
        (void)ui_text_wrap(c, gfx_rect_make(cx0, top + wh + 24, 4 * pitch, 16),
                           16, TR(PV_UNREAD), &gfx_font_8x16, UI_WARN);
    }
    return y + PORTS_CONN_H;
}

/* ------------------------------------------------------------ the band */

void ports_view_band_size(int px100, int *w, int *h)
{
    if (w != NULL) {
        *w = CASE_W * px100 / 10000;
    }
    if (h != NULL) {
        *h = (BAND_Z1 - BAND_Z0) * px100 / 10000;
    }
}

/** @brief The band being drawn: where it is and its scale. */
typedef struct {
    gfx_canvas_t *c;   /**< the canvas                    */
    int x;             /**< its left edge                 */
    int y;             /**< its top                       */
    int s;             /**< px per mm times 100           */
} band_t;

/**
 * @brief u in px.
 * @param b the band
 * @param u hundredths of a mm from the case's left edge
 * @return px
 */
static int bx(const band_t *b, int u) { return b->x + u * b->s / 10000; }

/**
 * @brief z in px, held to the band.
 * @param b the band
 * @param z hundredths of a mm from the glass
 * @return px
 */
static int by(const band_t *b, int z)
{
    const int zz = (z < BAND_Z0) ? BAND_Z0 : (z > BAND_Z1) ? BAND_Z1 : z;
    return b->y + (zz - BAND_Z0) * b->s / 10000;
}

/**
 * @brief A screw hole.
 * @param b the band
 * @param u its center
 * @param z its center
 * @param r its radius
 */
static void hole(const band_t *b, int u, int z, int r)
{
    const int rp = r * b->s / 10000;
    gfx_fill_circle(b->c, bx(b, u), by(b, z), rp, UI_PANEL_SUNK);
    gfx_draw_circle(b->c, bx(b, u), by(b, z), rp, UI_EDGE);
}

/**
 * @brief A header's window, its pins and, with @p notes, its numbers and
 *        name.
 * @param b the band
 * @param j1 true for J1
 * @param notes the position numbers and the name
 * @param lit the positions to light
 * @param known the order of the rows is known; LAYOUT, with @p notes, shows
 *        the version chosen there
 */
static void header(const band_t *b, bool j1, bool notes, uint8_t lit,
                   bool known)
{
    const int u0 = j1 ? J1_U0 : J2_U0;
    const int u1 = j1 ? J1_U1 : J2_U1;
    const int x0 = bx(b, u0), y0 = by(b, WIN_Z0);
    const int w = bx(b, u1) - x0, h = by(b, WIN_Z1) - y0;
    gfx_fill_rect(b->c, x0, y0, w, h, UI_PANEL_SUNK);
    gfx_draw_rect(b->c, x0, y0, w, h, UI_EDGE_HI);
    const int pw = (PIN_W * b->s / 10000 < 2) ? 2 : PIN_W * b->s / 10000;
    for (int i = 0; i < 4; ++i) {
        const int pos = ports_view_pos(i);
        const int u = (j1 ? J1_PIN_L : J2_PIN_L) + i * PITCH;
        const bool on = (lit & bit(j1, pos)) != 0u;
        for (int row = 0; row < 3; ++row) {
            gfx_fill_rect(b->c, bx(b, u) - pw / 2, by(b, k_row_z[row]) - pw / 2,
                          pw, pw, row_color(row, on, known));
        }
        if (notes) {
            char s[4];
            (void)snprintf(s, sizeof(s), "%d", pos);
            (void)gfx_text(b->c, bx(b, u) - 3, y0 - 14, s, &gfx_font_6x12,
                           on ? UI_ACCENT : UI_TEXT_DIM, 1);
        }
    }
    const char *name = j1 ? "J1" : "J2";
    const int ty = y0 + (h - 20) / 2;
    if (!notes && j1) {
        (void)gfx_text(b->c, x0 + w + 6, ty, name, &gfx_font_10x20, UI_ACCENT,
                       1);
    } else {
        (void)gfx_text(b->c, x0 - 6 - gfx_text_width(&gfx_font_10x20, name, 1),
                       ty, name, &gfx_font_10x20, UI_ACCENT, 1);
    }
}

void ports_view_band(gfx_canvas_t *c, int x, int y, int px100, bool notes,
                     uint8_t lit)
{
    if (!ports_view_on() || px100 <= 0) {
        return;
    }
    const band_t b = { c, x, y, px100 };
    int w = 0, h = 0;
    ports_view_band_size(px100, &w, &h);
    gfx_fill_round_rect(c, x, y, w, h, 4, UI_PANEL);
    gfx_draw_round_rect(c, x, y, w, h, 4, UI_EDGE);
    /* The XT60: square at its left end, its corners cut at the right. */
    const int cut = XT60_CUT * px100 / 10000;
    const int xx = bx(&b, XT60_U0), xy = by(&b, XT60_Z0);
    const int xw = bx(&b, XT60_U1) - xx, xh = by(&b, XT60_Z1) - xy;
    gfx_fill_chamfer_rect_ex(c, xx, xy, xw, xh, 0, cut, cut, 0, UI_PANEL_SUNK);
    gfx_draw_chamfer_rect_ex(c, xx, xy, xw, xh, 0, cut, cut, 0, UI_EDGE_HI);
    hole(&b, XT60_H0, XT60_HZ, XT60_HR);
    hole(&b, XT60_H1, XT60_HZ, XT60_HR);
    /* The USB-C socket in its recess, cut at the band's top. */
    const int rx = bx(&b, USB_R0), ry = by(&b, USB_RZ0);
    gfx_fill_round_rect(c, rx, ry, bx(&b, USB_R1) - rx, by(&b, USB_RZ1) - ry,
                        4 * px100 / 100, UI_PANEL_HI);
    gfx_draw_round_rect(c, rx, ry, bx(&b, USB_R1) - rx, by(&b, USB_RZ1) - ry,
                        4 * px100 / 100, UI_GRID);
    const int ux = bx(&b, USB_U0), uy = by(&b, USB_Z0);
    gfx_fill_round_rect(c, ux, uy, bx(&b, USB_U1) - ux, by(&b, USB_Z1) - uy,
                        px100 / 100, UI_PANEL_SUNK);
    gfx_draw_round_rect(c, ux, uy, bx(&b, USB_U1) - ux, by(&b, USB_Z1) - uy,
                        px100 / 100, UI_EDGE_HI);
    hole(&b, USB_H0, USB_HZ, USB_HR);
    hole(&b, USB_H1, USB_HZ, USB_HR);
    const bool known = notes || port_name_j1_known();
    lit = notes ? lit : lit_known(lit);
    header(&b, false, notes, lit, known);
    header(&b, true, notes, lit, known);
    if (!notes) {
        return;
    }
    const gfx_font_t *f = &gfx_font_6x12;
    const char *xt = "XT60";
    (void)gfx_text(c, (xx + xx + xw - gfx_text_width(f, xt, 1)) / 2, y + 3, xt,
                   f, UI_TEXT, 1);
    const char *usb = TR(PV_USBC);
    (void)gfx_text(c, (rx + bx(&b, USB_R1) - gfx_text_width(f, usb, 1)) / 2,
                   y + h - 14, usb, f, UI_TEXT, 1);
    const int tx = bx(&b, J1_U1) + 8;
    for (int row = 0; row < 3; ++row) {
        (void)gfx_text(c, tx, by(&b, k_row_z[row]) - 6, k_row_tag[row_kind(row)], f,
                       row_color(row, false, true), 1);
    }
    const int nx = bx(&b, 8100);
    (void)gfx_text(c, nx, y + 6, TR(PV_WALL), f, UI_TEXT_DIM, 1);
    (void)gfx_text(c, nx, y + 20, TR(PV_WALL_UP), f, UI_TEXT_DIM, 1);
}

/* ------------------------------------------------ rows of SETUP, SUPPLY */

bool ports_view_rail(gfx_canvas_t *c, gfx_rect_t box, char rail)
{
    const outbind_conn_t *cn = conn(false);
    const int cell = 30;
    const int w = 28 + 4 * cell;
    if (cn == NULL || box.w < w || box.h < 28) {
        return false;
    }
    const int x = box.x, y = box.y;
    (void)gfx_text(c, x, y + 1, "J2", &gfx_font_10x20, UI_ACCENT, 1);
    const int x0 = x + 28;
    gfx_fill_round_rect(c, x0, y, 4 * cell, 22, 3, UI_PANEL_SUNK);
    gfx_draw_round_rect(c, x0, y, 4 * cell, 22, 3, UI_EDGE);
    int first = -1;
    for (int i = 0; i < 4; ++i) {
        const int pos = ports_view_pos(i);
        const char *net = cn->rail[pos - 1];
        const size_t n = strlen(net);
        const bool on = n > 0u && net[n - 1u] == rail;
        const int px = x0 + i * cell;
        if (on) {
            gfx_fill_round_rect(c, px + 2, y + 2, cell - 4, 18, 2, UI_PANEL_HI);
            gfx_draw_round_rect(c, px + 2, y + 2, cell - 4, 18, 2, UI_ACCENT);
            first = (first < 0) ? i : first;
        }
        char s[4];
        (void)snprintf(s, sizeof(s), "%d", pos);
        (void)gfx_text(c, px + (cell - 8) / 2, y + 3, s, &gfx_font_8x16,
                       on ? UI_ACCENT : UI_TEXT_DIM, 1);
    }
    if (first >= 0) {
        gfx_fill_rect(c, x0 + first * cell + 3, y + 25, 2 * cell - 6, 2,
                      UI_DANGER);
    }
    return true;
}

bool ports_view_jst(gfx_canvas_t *c, gfx_rect_t box, const char *ref,
                    const char *const *pins, int n, int lit)
{
    const int cell = 44;
    if (!ports_view_on() || ref == NULL || pins == NULL || n < 1 || n > 4) {
        return false;
    }
    const int rw = gfx_text_width(&gfx_font_10x20, ref, 1) + 8;
    if (box.w < rw + n * cell || box.h < 30) {
        return false;
    }
    const int x = box.x, y = box.y;
    (void)gfx_text(c, x, y + 5, ref, &gfx_font_10x20, UI_ACCENT, 1);
    const int x0 = x + rw;
    gfx_fill_round_rect(c, x0, y, n * cell, 30, 3, UI_PANEL_SUNK);
    gfx_draw_round_rect(c, x0, y, n * cell, 30, 3, UI_EDGE);
    for (int i = 0; i < n; ++i) {
        const int px = x0 + i * cell;
        const bool on = i == lit;
        if (on) {
            gfx_fill_round_rect(c, px + 2, y + 2, cell - 4, 26, 2, UI_PANEL_HI);
            gfx_draw_round_rect(c, px + 2, y + 2, cell - 4, 26, 2, UI_ACCENT);
        }
        const char *p = (pins[i] != NULL) ? pins[i] : "";
        const bool plus = p[0] == '+' || strcmp(p, "3V3") == 0
                          || strcmp(p, "5V") == 0;
        const gfx_color_t dot = on ? UI_ACCENT
                              : plus ? UI_DANGER
                              : (strcmp(p, "GND") == 0) ? UI_TEXT_FAINT
                                                        : UI_TEXT;
        gfx_fill_rect(c, px + 6, y + 11, 8, 8, dot);
        char s[4];
        (void)snprintf(s, sizeof(s), "%d", i + 1);
        (void)gfx_text(c, px + 18, y + 2, s, &gfx_font_6x12, UI_TEXT_DIM, 1);
        (void)gfx_text(c, px + 18, y + 15, p, &gfx_font_6x12,
                       on ? UI_ACCENT : UI_TEXT, 1);
    }
    return true;
}

/** @brief J5 pin by pin (the carrier's netlist). */
static const char *const k_j5[4] = { "3V3", "SCL", "SDA", "GND" };
/** @brief J6 pin by pin. */
static const char *const k_j6[4] = { "+15V", "TX", "RX", "GND" };

void ports_view_decor(gfx_canvas_t *c, setting_id_t id, gfx_rect_t box)
{
    if (!ports_view_on()) {
        return;
    }
    switch (id) {
    case SET_PDMINI_TX:
    case SET_PDMINI_RX:
        (void)ports_view_jst(c, box, "J6", k_j6, 4,
                             id == SET_PDMINI_TX ? 1 : 2);
        return;
    case SET_SENSE_SDA:
    case SET_SENSE_SCL:
        (void)ports_view_jst(c, box, "J5", k_j5, 4,
                             id == SET_SENSE_SDA ? 2 : 1);
        return;
    default:
        break;
    }
    for (int ch = 0; ch < 3; ++ch) {
        if (id == SET_INA_W(ch)) {
            const int w = settings_get_int(id);
            if (w == SENS_W_RAIL_A || w == SENS_W_RAIL_B) {
                (void)ports_view_rail(c, box, w == SENS_W_RAIL_A ? 'A' : 'B');
            }
        }
    }
}

/* ------------------------------------------------------ list entries */

/** @brief The 8 x 16 face's line pitch in a narrow entry, px. */
#define ENTRY_PITCH 18

int ports_view_entry(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                     gfx_color_t fill, gfx_color_t ink, bool pressed)
{
    const char *t = (label != NULL) ? label : "";
    if (gfx_text_width(&gfx_font_10x20, t, 1) <= r.w - 20) {
        if (c != NULL) {
            ui_button_ink(c, r, t, fill, ink, pressed, true,
                          &gfx_font_10x20);
        }
        return 1;
    }
    gfx_rect_t first = gfx_rect_make(r.x + 10, r.y, r.w - 20, 16);
    const int lines = ui_text_wrap(NULL, first, ENTRY_PITCH, t,
                                   &gfx_font_8x16, ink);
    if (c != NULL) {
        ui_button_ink(c, r, NULL, fill, ink, pressed, true, &gfx_font_10x20);
        first.y = (int16_t)(r.y + (r.h - (lines * ENTRY_PITCH - 2)) / 2);
        (void)ui_text_wrap(c, first, ENTRY_PITCH, t, &gfx_font_8x16, ink);
    }
    return lines;
}
