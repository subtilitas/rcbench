/**
 * @file
 * @brief The test seam of picker_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "picker_screen.h"

/**
 * @brief The GPIO the IOmcu's programming port is bound to, as its page reads
 * it, or PICKER_NO_PIN (the start value): picker_screen_set_prog_ports()
 * with that one port.  While no protocol holds that pin its button is
 * drawn held, a tap on it does nothing, and IN USE lists it first under
 * PROG PORT.  A pin a slot holds is that slot's: the IOmcu gives the port
 * no pin then.  It stays across a reset of the screen.
 *
 * @param gpio the GPIO, or PICKER_NO_PIN
 */
void picker_screen_set_prog_pin(uint8_t gpio);

/**
 * @brief The port picked, 0 for port 1, or -1 for a protocol.
 *
 * @return the port, from 0 for port 1; -1 for a protocol
 */
int picker_screen_port_shown(void);

/**
 * @brief The rectangle of the button of catalogue entry @p index; false for a pin
 *  with none.
 *
 * @param index the catalogue entry
 * @param out receives the rectangle
 * @return true when the entry has a button
 */
bool picker_screen_button_rect(uint8_t index, gfx_rect_t *out);

/**
 * @brief The round marker of entry @p entry of the board's pad list
 * (outbind_pads()), with its dark ring: a G for a ground, the voltage for a
 * rail.  False for a pad with no marker.
 *
 * @param entry the pad list entry
 * @param out receives the rectangle
 * @return true when the pad has a marker
 */
bool picker_screen_marker_rect(uint8_t entry, gfx_rect_t *out);

/**
 * @brief Where one of the text areas stands.
 * @param area the area; an unknown one counts as PICKER_AREA_HEAD
 * @return its box, in the screen's own coordinates
 */
gfx_rect_t picker_screen_area(picker_area_t area);

/**
 * @brief Whether the protocol list is open.
 * @return true while it is
 */
bool picker_screen_list_open(void);

/**
 * @brief Where LAST WRITE stands on this board.
 * @return the box
 */
gfx_rect_t picker_screen_last_rect(void);

/**
 * @brief Whether a tap on a button can change the binding.
 *
 * @return true when it can
 */
bool picker_screen_editable(void);

/**
 * @brief The size in pixels a board outline draws at.
 *
 * 600 wide and the height its aspect gives, or, when that is taller than
 * 240, 240 high and the width its aspect gives.  A zero side gives 600 x 240.
 * @param ow The outline's width, any unit.
 * @param oh Its height, in the same unit.
 * @param w  The width drawn, px.
 * @param h  The height drawn, px.
 */
void picker_board_fit(uint16_t ow, uint16_t oh, int *w, int *h);

/**
 * @brief The cat the last frame drew (picker_cat.c): one pose, picked at
 *        random on a visit's first frame among the ones with a clear spot,
 *        bottom left or bottom right.  It takes no touch.
 * @param box the box it covers, empty for none; may be NULL
 * @param pose its index into ui_cat_poses[], UI_CAT_NONE for none; may
 *        be NULL
 * @return true when a cat is drawn
 */
bool picker_screen_cat(gfx_rect_t *box, int *pose);

/**
 * @brief Whether the board is drawn from the IOmcu's drawing.
 *
 * @return true when the board is drawn from the IOmcu's drawing
 */
bool picker_screen_has_drawing(void);
