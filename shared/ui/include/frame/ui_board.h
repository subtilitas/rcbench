/**
 * @file
 * @brief The board the IOmcu that answered last reports (IDENTITY register
 *        5), for the screens that show a board with soldered pins
 *        differently.
 *
 * Written by the task that polls the link, read by the screens: one 16-bit
 * value, held atomically.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_UI_BOARD_H
#define RCBENCH_UI_BOARD_H

#include <stdint.h>

#include "out_bind.h"
#include "settings.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Record the board an IOmcu reported.
 *
 * @param board  An outbind_board_id_t value, OUTBIND_BOARD_UNKNOWN for none.
 */
void ui_board_set(uint16_t board);

/**
 * @brief The board last recorded, OUTBIND_BOARD_UNKNOWN before any.
 *
 * @return The board's identity.
 */
uint16_t ui_board(void);

/**
 * @brief The roles of the board last recorded: its soldered pins.
 *
 * @return outbind_roles() of ui_board(): NULL for a board whose pins are
 *         chosen and for an unknown one.
 */
const outbind_roles_t *ui_board_roles(void);

/**
 * @brief The pin that switches the programming ports' own fixed supply on
 *        the recorded board (the rbmod carrier's 5V buck: GPIO 21).  The
 *        KST and Hitec programmers show its 5V as fixed there and offer no
 *        voltage or current.
 *
 * @return The GPIO; -1 on a board without it.
 */
int ui_board_prog_5v_pin(void);

/**
 * @brief The rail the servo tester's outputs are on, on a board that
 *        solders an INA3221 on its servo rails (the rbmod carrier):
 *        settings_sensors_set_tester_rail()'s argument.
 *
 * @param pins  The GPIOs bound as SERVO PWM in the binding the tester
 *              drives, bit g for GPIO g.
 * @return LINK_SM_WATCH_RAIL_A or LINK_SM_WATCH_RAIL_B: the rail of the
 *         channel that feeds the lowest of @p pins; LINK_SM_WATCH_NONE on
 *         another board, with no pin, or with that pin on no rail.
 */
uint16_t ui_board_tester_rail(uint64_t pins);

/** @brief Called for each setting whose value ui_board_apply_pins() moved. */
typedef void (*ui_board_changed_fn)(setting_id_t id);

/**
 * @brief Hold the interface pin settings at the pins the recorded board
 *        solders, or let them go on a board whose pins are chosen.
 *
 * Sensor SDA and SCL, Tap pin, PD mini TX and RX: settings_fix() at the
 * roles' pins on a board with roles, settings_unfix() on any other.  On a
 * board that solders an INA3221, SETUP > SENSORS' FITTED row of its part
 * at ON and its three WATCHES rows at the board's rails; every FITTED and
 * WATCHES row let go on any other board.  Before that, once, the stored
 * programming port numbers of the order before link 4.48 move to J1's
 * position order on the rbmod carrier once its IOmcu speaks 4.48
 * (SET_RBMOD_PORTS); the same again
 * whenever the key reads 0 while the board stays, after settings loaded
 * or restored from a file without it.  Nothing else while the board is
 * the one applied last.  Once a frame, on the task that owns the
 * settings.
 *
 * @param changed  Called for each setting whose value moved, or NULL.
 * @return true when the board differed from the one applied last, or the
 *         port numbers moved.
 */
bool ui_board_apply_pins(ui_board_changed_fn changed);

/**
 * @brief Follow the rbmod carrier's version the IOmcu read back: the port
 *        numbers the panel keeps move to the numbers their GPIOs have on it,
 *        and outbind_roles() answers with its pins and rows.
 *
 * SET_RBMOD_REV says which version the kept numbers are of.  Where @p rev
 * differs, SET_SERVO_TARGET at 1 to 4, every SENSORS WATCHES row at PORT 1 to
 * PORT 4, SET_RX_PORT and SET_BTEL_PORT move (rbmod_order_port()), the key takes @p rev and
 * a save is asked for; the numbers of a store or file of the order before
 * link 4.48 move first (SET_RBMOD_PORTS), and the two ports named last,
 * which are younger than that order, then stay.  With @p rev 0, or off the carrier, the
 * version is the key's.  Nothing moves while SET_SERVO_TARGET is held, by a
 * session or by a run it is lent to: the next frame asks again.
 *
 * Once a frame on the task that owns the settings, before anything reads a
 * port number and after prog_choice_set_far_minor().
 *
 * @param rev      The version read back, OUTBIND_RBMOD_*; 0 for not known.
 * @param changed  Called for each setting whose value moved, or NULL.
 * @return true when a number moved or the version in force changed.
 */
bool ui_board_rev_step(uint8_t rev, ui_board_changed_fn changed);

/**
 * @brief While SET_RBMOD_PORTS is 1, with the rbmod carrier's binding read
 *        from an IOmcu of link 4.48 or later: SETUP > SENSORS' WATCHES rows
 *        at OUT n move to the channel the same lead has in J2's position
 *        order (rbmod_order_channels()), and SET_RBMOD_PORTS goes to 2.
 *
 * The IOmcu has put its kept binding in that order at its start; the rows
 * of the panel name channels of the order before it.
 *
 * @param b         The binding read, BIND_READ_OK.
 * @param ports_48  The IOmcu speaks 4.48 or later (prog_choice_offered()).
 * @param changed   Called for each setting whose value moved, or NULL.
 * @return true when the rows were taken.
 */
bool ui_board_order_outputs(const outbind_t *b, bool ports_48,
                            ui_board_changed_fn changed);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_UI_BOARD_H */
