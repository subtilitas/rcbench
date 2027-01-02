/**
 * @file
 * @brief The board the IOmcu reports.  See ui_board.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ui_board.h"

#include <stdatomic.h>
#include <stddef.h>

#include "link_pages_outputs.h"
#include "link_pages_sense_map.h"
#include "prog_choice.h"
#include "rbmod_order.h"
#include "settings_sensors.h"

/** @brief The board's record, one instance per image. */
typedef struct {
    atomic_uint_least16_t board;    /**< the board last recorded */
    /** @brief The board ui_board_apply_pins() applied last; 0xFFFF before
     *         any */
    uint16_t              applied;
} board_state_t;

/** @brief The record's one instance. */
static board_state_t ub = { .applied = 0xFFFFu };

void ui_board_set(uint16_t board)
{
    atomic_store(&ub.board, board);
}

uint16_t ui_board(void)
{
    return (uint16_t)atomic_load(&ub.board);
}

const outbind_roles_t *ui_board_roles(void)
{
    return outbind_roles(ui_board());
}

/**
 * @brief Hold the soldered INA3221's rows: its part FITTED and its
 *        channels' WATCHES at the board's rails; let every SENSORS FITTED
 *        and WATCHES row go on a board without one.
 *
 * @param r        The board's roles, or NULL.
 * @param changed  Called for each setting whose value moved, or NULL.
 */
static void apply_ina(const outbind_roles_t *r, ui_board_changed_fn changed)
{
    const bool on = r != NULL && r->ina.on && r->ina.part < SET_INA_PARTS;
    for (int a = 0; a < SET_INA_PARTS; ++a) {
        const bool mine = on && a == (int)r->ina.part;
        const setting_id_t fit = SET_INA_FIT(a);
        if ((mine ? settings_fix(fit, 1) : settings_unfix(fit))
            && changed != NULL) {
            changed(fit);
        }
        for (int k = 0; k < (int)OUTBIND_INA_CHANNELS; ++k) {
            const setting_id_t w = SET_INA_W(3 * a + k);
            const bool moved =
                mine ? settings_fix(w, settings_sensors_watch_option(
                                           r->ina.watch[k]))
                     : settings_unfix(w);
            if (moved && changed != NULL) {
                changed(w);
            }
        }
    }
}

/**
 * @brief Port n of the order before link 4.48, port number after it: the
 *        old ports 1 to 4 were GPIO 13, 14, 15 and 0, now ports 2, 3, 4
 *        and 1.
 */
static const uint8_t k_old_port_now[4] = { 2u, 3u, 4u, 1u };

/**
 * @brief Move a stored programming port number of the order before 4.48 to
 *        the order of the rbmod carrier's J1, once.
 *
 * SET_RBMOD_PORTS 0 says the numbers are in the old order.  On the carrier
 * SET_SERVO_TARGET 1 to 4 and every SENSORS WATCHES row at PORT 1 to PORT 4
 * move to the same GPIO's new number; any other board keeps the numbers,
 * since only the carrier's ports changed order.  Either way the key goes to
 * 1 and a save is asked for.  An unknown board moves nothing yet.
 *
 * On the carrier the numbers move only once its IOmcu speaks 4.48 or later
 * (prog_choice_offered()): an IOmcu of 4.36 to 4.47 numbers its ports in
 * the old order, and every port number the panel sends it -- SERVO TESTER's
 * TARGET and the SENSE_MAP watches -- is right for it as stored.  Until
 * then the key stays 0 and each frame asks again.
 *
 * @param board    The board recorded.
 * @param changed  Called for each setting whose value moved, or NULL.
 * @return true when the key was 0 and the numbers were taken.
 */
static bool port_order(uint16_t board, ui_board_changed_fn changed)
{
    if (board == (uint16_t)OUTBIND_BOARD_UNKNOWN
        || settings_get_int(SET_RBMOD_PORTS) != 0
        || settings_held(SET_SERVO_TARGET)) {
        return false;               /* held or lent: the next frame asks */
    }
    if (board == (uint16_t)OUTBIND_BOARD_RBMOD) {
        if (!prog_choice_offered()) {
            return false;           /* no IOmcu of 4.48 linked yet */
        }
        const int t = settings_get_int(SET_SERVO_TARGET);
        if (t >= 1 && t <= 4) {
            settings_set(SET_SERVO_TARGET, (float)k_old_port_now[t - 1]);
            if (changed != NULL) {
                changed(SET_SERVO_TARGET);
            }
        }
        for (int c = 0; c < SET_INA_CHANNELS; ++c) {
            const setting_id_t w = SET_INA_W(c);
            const int o = settings_get_int(w) - SENS_W_PORT_1;
            if (o >= 0 && o < 4) {
                settings_set(w, (float)(SENS_W_PORT_1 + k_old_port_now[o] - 1));
                if (changed != NULL) {
                    changed(w);
                }
            }
        }
    }
    /* Off the carrier no output channel moves either. */
    settings_set(SET_RBMOD_PORTS,
                 (board == (uint16_t)OUTBIND_BOARD_RBMOD) ? 1.0f : 2.0f);
    settings_request_save();
    return true;
}

/**
 * @brief Set @p id to @p v and tell it.
 * @param id       The setting.
 * @param v        Its value.
 * @param changed  Called when the value moved, or NULL.
 */
static void put(setting_id_t id, int v, ui_board_changed_fn changed)
{
    if (settings_get_int(id) == v) {
        return;
    }
    settings_set(id, (float)v);
    if (changed != NULL) {
        changed(id);
    }
}

bool ui_board_rev_step(uint8_t rev, ui_board_changed_fn changed)
{
    const uint16_t board = ui_board();
    const bool ordered = port_order(board, changed);
    const uint8_t was = outbind_rbmod_rev();
    const uint8_t kept = (uint8_t)settings_get_int(SET_RBMOD_REV);
    if (rev == 0u || rev == kept || board != (uint16_t)OUTBIND_BOARD_RBMOD
        || settings_get_int(SET_RBMOD_PORTS) == 0
        || settings_held(SET_SERVO_TARGET)) {
        outbind_rbmod_rev_set(kept);
        return ordered || was != kept;
    }
    const int t = settings_get_int(SET_SERVO_TARGET);
    if (t >= 1 && t <= (int)OUTBIND_FIXED_PROGS) {
        put(SET_SERVO_TARGET,
            1 + (int)rbmod_order_port((unsigned)t - 1u, kept, rev), changed);
    }
    for (int c = 0; c < SET_INA_CHANNELS; ++c) {
        const int o = settings_get_int(SET_INA_W(c)) - SENS_W_PORT_1;
        if (o >= 0 && o < (int)OUTBIND_FIXED_PROGS) {
            put(SET_INA_W(c),
                SENS_W_PORT_1 + (int)rbmod_order_port((unsigned)o, kept, rev),
                changed);
        }
    }
    if (!ordered) {
        put(SET_RX_PORT,
            (int)rbmod_order_port((unsigned)settings_get_int(SET_RX_PORT),
                                  kept, rev), changed);
        put(SET_BTEL_PORT,
            (int)rbmod_order_port((unsigned)settings_get_int(SET_BTEL_PORT),
                                  kept, rev), changed);
    }
    settings_set(SET_RBMOD_REV, (float)rev);
    settings_request_save();
    outbind_rbmod_rev_set(rev);
    return true;
}

bool ui_board_order_outputs(const outbind_t *b, bool ports_48,
                            ui_board_changed_fn changed)
{
    uint8_t map[LINK_OUT_CHANNELS];
    if (!ports_48 || settings_held(SET_RBMOD_PORTS)
        || settings_get_int(SET_RBMOD_PORTS) != 1
        || !rbmod_order_channels(b, map)) {
        return false;
    }
    /* SENSORS' WATCHES rows at OUT 1 to OUT 8: to the channel the same lead
     * has now. */
    for (int c = 0; c < SET_INA_CHANNELS; ++c) {
        const setting_id_t w = SET_INA_W(c);
        const int o = settings_get_int(w) - SENS_W_OUT_1;
        if (o >= 0 && o < (int)LINK_OUT_CHANNELS
            && map[o] != RBMOD_ORDER_NONE && map[o] != (uint8_t)o) {
            settings_set(w, (float)(SENS_W_OUT_1 + map[o]));
            if (changed != NULL) {
                changed(w);
            }
        }
    }
    settings_set(SET_RBMOD_PORTS, 2.0f);
    settings_request_save();
    return true;
}

bool ui_board_apply_pins(ui_board_changed_fn changed)
{
    const uint16_t board = ui_board();
    if (board == ub.applied) {
        /* Settings loaded or restored from a file without the key, while
         * the board stays: their port numbers move as at the first link. */
        return port_order(board, changed);
    }
    ub.applied = board;
    (void)port_order(board, changed);
    const outbind_roles_t *r = outbind_roles(board);
    static const setting_id_t k_ids[] = {
        SET_SENSE_SDA, SET_SENSE_SCL, SET_TONE_PIN, SET_PDMINI_TX,
        SET_PDMINI_RX,
    };
    for (size_t i = 0; i < sizeof(k_ids) / sizeof(k_ids[0]); ++i) {
        bool moved;
        if (r == NULL) {
            moved = settings_unfix(k_ids[i]);
        } else {
            const uint8_t pin = (i == 0u) ? r->sda
                              : (i == 1u) ? r->scl
                              : (i == 2u) ? r->tap
                              : (i == 3u) ? r->pd_tx : r->pd_rx;
            moved = settings_fix(k_ids[i], (int)pin);
        }
        if (moved && changed != NULL) {
            changed(k_ids[i]);
        }
    }
    apply_ina(r, changed);
    return true;
}

uint16_t ui_board_tester_rail(uint64_t pins)
{
    const outbind_roles_t *r = ui_board_roles();
    if (r == NULL || !r->ina.on || pins == 0u) {
        return (uint16_t)LINK_SM_WATCH_NONE;
    }
    /* The lowest GPIO among the pins decides. */
    unsigned g = 0u;
    while (((pins >> g) & 1u) == 0u) {
        ++g;
    }
    for (unsigned k = 0; k < OUTBIND_INA_CHANNELS && g < 32u; ++k) {
        const uint16_t w = r->ina.watch[k];
        if ((w == (uint16_t)LINK_SM_WATCH_RAIL_A
             || w == (uint16_t)LINK_SM_WATCH_RAIL_B)
            && ((r->ina.feeds[k] >> g) & 1u) != 0u) {
            return w;
        }
    }
    return (uint16_t)LINK_SM_WATCH_NONE;
}

int ui_board_prog_5v_pin(void)
{
    const outbind_roles_t *r = ui_board_roles();
    return (r != NULL) ? (int)r->prog_5v_en : -1;
}
