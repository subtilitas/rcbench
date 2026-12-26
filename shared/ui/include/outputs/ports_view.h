/**
 * @file
 * @brief The rbmod carrier's ports as the operator sees them in the bench
 *        case: J2 and J1 on the case's bottom wall, the other connectors on
 *        the carrier, drawn beside the controls that set or pick an IO.
 *
 * The view is the case in front of the operator, display towards them.
 * The connector wall is the bottom wall; left to right it holds the XT60,
 * the USB-C input, J2 and J1.  Each connector's positions run 4, 3, 2, 1
 * left to right, and a position's three pins stand signal on top (the
 * display side), + in the middle and GND at the bottom on V2, GND on top and
 * the signal at the bottom on V1 (outbind_roles_t::gnd_top).  A position is
 * named J2-n or J1-n (port_name.h).
 *
 * The wall's openings come from the case model
 * (hardware/mechanical/models/casing/rcbench_case_body.stl); the carrier's
 * headers sit in its two windows.  Only the rbmod carrier is drawn: on any
 * other board ports_view_on() is false and the screens draw as before.
 *
 * While the carrier's version is not known (port_name_j1_known()), J1 lights
 * nothing and has no GPIO and no name, neither connector says which row is S,
 * + or GND, and a line sends to LAYOUT.  LAYOUT's own wall, drawn with its
 * notes, shows the version chosen there.
 *
 * Highlights are a mask: PORTS_J2(n) and PORTS_J1(n) for position n.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PORTS_VIEW_H
#define RCBENCH_PORTS_VIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "settings.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief J2 position @p n (1 to 4) in a highlight mask. */
#define PORTS_J2(n) ((uint8_t)(1u << ((unsigned)(n) - 1u)))
/** @brief J1 position @p n (1 to 4) in a highlight mask. */
#define PORTS_J1(n) ((uint8_t)(1u << ((unsigned)(n) + 3u)))
/** @brief Every J2 position. */
#define PORTS_J2_ALL ((uint8_t)0x0Fu)
/** @brief Every J1 position. */
#define PORTS_J1_ALL ((uint8_t)0xF0u)

/** @brief Height of ports_view_conn()'s drawing, px. */
#define PORTS_CONN_H 142
/** @brief Height of ports_view_card()'s content, px. */
#define PORTS_CARD_H 380

/**
 * @brief Whether the recorded board (ui_board()) is the rbmod carrier,
 *        whose case this view draws.
 * @return true on the carrier
 */
bool ports_view_on(void);

/**
 * @brief The positions whose signal pin is one of @p gpios.
 * @param gpios bit g for GPIO g
 * @return the mask; 0 off the carrier
 */
uint8_t ports_view_lit_gpios(uint64_t gpios);

/**
 * @brief The OUTPUTS card: J2 and J1 large, the bottom wall at 2.75px/mm
 *        and three lines on the orientation and the rails, on a panel.
 * @param c the canvas
 * @param r the card; PORTS_CARD_H tall or more, 500px wide or more
 * @param lit the positions to light
 */
void ports_view_card(gfx_canvas_t *c, gfx_rect_t r, uint8_t lit);

/**
 * @brief One connector, compact, for a port list: its name, its 4 x 3 pins
 *        and under each position its number, signal name and GPIO.
 * @param c the canvas
 * @param x left edge
 * @param y top edge
 * @param j1 true for J1, false for J2
 * @param pitch a position's width, px; 270px wide in all at 64
 * @param lit the positions to light
 * @return the bottom, y + PORTS_CONN_H; y off the carrier
 */
int ports_view_conn(gfx_canvas_t *c, int x, int y, bool j1, int pitch,
                    uint8_t lit);

/**
 * @brief The bottom wall's outside face from 4mm to 23mm deep, to scale:
 *        the XT60, the USB-C input, J2 and J1 with their pins.
 * @param c the canvas
 * @param x left edge
 * @param y top edge
 * @param px100 the scale, px per mm times 100; 171.28mm wide
 * @param notes the position numbers, the names and the S/+/- tags too
 * @param lit the positions to light
 */
void ports_view_band(gfx_canvas_t *c, int x, int y, int px100, bool notes,
                     uint8_t lit);

/**
 * @brief The band's size at @p px100.
 * @param px100 the scale, px per mm times 100
 * @param w takes the width, or NULL
 * @param h takes the height, or NULL
 */
void ports_view_band_size(int px100, int *w, int *h);

/**
 * @brief J2's positions 4 to 1 in a row of cells, those on servo rail
 *        @p rail framed and underlined in red: what a SENSORS channel on a
 *        rail watches.
 * @param c the canvas
 * @param box where it may go; drawn at its left, 28px tall
 * @param rail 'A' or 'B'
 * @return true when it fit
 */
bool ports_view_rail(gfx_canvas_t *c, gfx_rect_t box, char rail);

/**
 * @brief A connector on the carrier in a row of cells, its pins 1 to @p n
 *        with their names, pin @p lit framed: J5 on Sensor SDA, J6 on PD
 *        mini TX.
 * @param c the canvas
 * @param box where it may go; drawn at its left, 30px tall
 * @param ref "J6"
 * @param pins the pins' names, pin 1 first
 * @param n how many, at most 4
 * @param lit the pin lit, 0 for pin 1, -1 for none
 * @return true when it fit
 */
bool ports_view_jst(gfx_canvas_t *c, gfx_rect_t box, const char *ref,
                    const char *const *pins, int n, int lit);

/**
 * @brief An entry of a port list beside J1 and J2: a key with its label in
 *        10 x 20 where it fits within 10px of either end, otherwise in
 *        8 x 16 broken at spaces over as many lines as it takes, centered
 *        in the key's height.  A refusal (J1-1 SHARES PWM SLICE 0 WITH
 *        J2-4 (GPIO 1)) keeps its port's name in the half-width key.
 * @param c the canvas, or NULL to measure only
 * @param r the key
 * @param label its label
 * @param fill the key's fill
 * @param ink the label's colour
 * @param pressed the key is held
 * @return the label's lines: 1, or those of the 8 x 16 face
 */
int ports_view_entry(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                     gfx_color_t fill, gfx_color_t ink, bool pressed);

/**
 * @brief The connector a setting's row names on the carrier, drawn in its
 *        gap (ui_setlist_host_t::decor): J6 on PD mini TX and RX, J5 on
 *        Sensor SDA and SCL, J2's rail on a 0x40 WATCHES row at SERVO RAIL
 *        A or B.  Nothing for any other row or board.
 * @param c the canvas
 * @param id the row's setting
 * @param box the gap between the row's name and its value
 */
void ports_view_decor(gfx_canvas_t *c, setting_id_t id, gfx_rect_t box);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PORTS_VIEW_H */
