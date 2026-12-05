/**
 * @file ncore_policy.h
 * @brief The node core's power decisions that need no hardware: the cell
 *        from its divider, the cell's state, when a node sleeps or
 *        switches itself off, and what switching off does on a board.
 *        Pure C, under the host suite (test_ncore_policy, and
 *        test_node_policy through the node's wrapper node_policy.c).
 *
 * The rules are the C6 power node's (docs/Nodes.md, "Sleep and wake"),
 * with the values in a configuration so each board takes its own:
 *
 * - The node sleeps when no link stands, nothing the role watches holds it
 *   (the power role's pack), the console does not hold it and no update
 *   runs for idle_ms; idle_ms 0 never sleeps.
 * - A cell under off_mv for off_reads readings in a row switches the node
 *   off.  The count runs on across timer wakes (the caller keeps
 *   low_reads), so one low reading at a wake switches nothing off.
 * - A reading under NCORE_BAT_NONE_MV is no cell (the board on USB alone)
 *   and switches nothing off; a failed read (NCORE_BAT_ERR) neither counts
 *   nor clears the count.
 * - While an update runs the node does not sleep and switches off only
 *   under upd_off_mv.
 * - With usb_holds, a board whose USB-C carries power neither sleeps nor
 *   switches off while USB is present: switching off would leave it
 *   running from USB (ncore_off_effect()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A failed cell read; a reading is at most one below it. */
#define NCORE_BAT_ERR 0xFFFFu
/** @brief A cell reading under this, mV, is no cell. */
#define NCORE_BAT_NONE_MV 1000u
/** @brief A cell under this, mV, is low. */
#define NCORE_BAT_LOW_MV 3500u
/** @brief A cell under this, mV, for NCORE_OFF_READS readings switches the
 *         node off. */
#define NCORE_BAT_OFF_MV 3300u
/** @brief Readings in a row under the threshold before the node switches
 *         off. */
#define NCORE_OFF_READS 3u
/** @brief While an update runs, the switch-off threshold, mV. */
#define NCORE_UPD_OFF_MV 3000u
/** @brief The C6 node's idle time before it sleeps, ms. */
#define NCORE_IDLE_MS_C6 120000u

/** @brief What the node does next. */
typedef enum {
    NCORE_RUN = 0,  /**< stay awake */
    NCORE_SLEEP,    /**< deep sleep, wake on the board's timer */
    NCORE_OFF,      /**< switch off: deep sleep without a wake source, or
                         the latch released */
} ncore_act_t;

/** @brief A board's values for the policy. */
typedef struct {
    uint32_t idle_ms;     /**< no hold this long: sleep; 0 never sleeps */
    uint16_t off_mv;      /**< the switch-off threshold, mV */
    uint16_t upd_off_mv;  /**< the threshold while an update runs, mV */
    uint8_t  off_reads;   /**< low readings in a row before switching off */
    bool     usb_holds;   /**< USB present holds the node on */
} ncore_policy_cfg_t;

/** @brief What the policy sees once a second. */
typedef struct {
    uint32_t now_ms;  /**< the node's ms clock; wraps are handled */
    bool     link;    /**< a central is connected */
    bool     pack;    /**< the role holds the node (the power role: a pack on the XT60) */
    bool     stay;    /**< the console holds the node awake */
    uint16_t bat_mv;  /**< the cell, mV, or NCORE_BAT_ERR */
    bool     update;  /**< a firmware update's transfer or install runs */
    bool     usb;     /**< USB power is present, where the board can tell */
} ncore_inputs_t;

/** @brief The policy's memory. */
typedef struct {
    uint32_t busy_ms;    /**< the last time something held the node */
    uint8_t  low_reads;  /**< readings in a row under the threshold */
} ncore_policy_t;

/** @brief The cell's state. */
typedef enum {
    NCORE_CELL_OK = 0,  /**< at NCORE_BAT_LOW_MV or above */
    NCORE_CELL_LOW,     /**< under NCORE_BAT_LOW_MV */
    NCORE_CELL_NONE,    /**< under NCORE_BAT_NONE_MV: no cell */
    NCORE_CELL_ERR,     /**< the read failed */
} ncore_cell_t;

/** @brief What switching off does on a board. */
typedef enum {
    NCORE_OFF_SLEEP = 0,  /**< no latch: deep sleep without a wake source */
    NCORE_OFF_DARK,       /**< the latch released: the board goes dark */
    NCORE_OFF_STAYS_ON,   /**< the latch released on USB: it runs on */
} ncore_off_t;

/** @brief The C6 power and balance node's values: 120,000ms idle, 3.30V
 *         three times, 3.00V during an update. */
extern const ncore_policy_cfg_t ncore_policy_c6;

/**
 * @brief A policy that counts the idle time from @p now_ms.
 * @param p         the policy
 * @param now_ms    the node's ms clock
 * @param low_reads low readings in a row before this start, 0 after a
 *                  power-on
 */
void ncore_policy_init(ncore_policy_t *p, uint32_t now_ms, uint8_t low_reads);

/**
 * @brief One step, once a second.
 * @param p   the policy
 * @param cfg the board's values
 * @param in  what the node sees
 * @return NCORE_OFF after off_reads low readings in a row, NCORE_SLEEP
 *         after idle_ms without a hold, NCORE_RUN otherwise
 */
ncore_act_t ncore_policy_step(ncore_policy_t *p, const ncore_policy_cfg_t *cfg,
                              const ncore_inputs_t *in);

/**
 * @brief The decision at a timer wake; the reading counts as in
 *        ncore_policy_step().
 * @param p      the policy, with low_reads as kept through the sleep
 * @param cfg    the board's values
 * @param held   the role holds the node (a pack present)
 * @param bat_mv the cell, mV, or NCORE_BAT_ERR
 * @return NCORE_OFF at the off_reads-th low reading, NCORE_RUN when held,
 *         NCORE_SLEEP otherwise
 */
ncore_act_t ncore_policy_wake(ncore_policy_t *p, const ncore_policy_cfg_t *cfg,
                              bool held, uint16_t bat_mv);

/**
 * @brief The cell's voltage from the ADC pin's through a divider of
 *        num / den.
 * @param pin_mv the pin's voltage, mV
 * @param num    the divider's numerator: (top + bottom) resistance
 * @param den    its denominator: the bottom resistance; 0 gives
 *               NCORE_BAT_ERR
 * @return the cell, mV, clamped to NCORE_BAT_ERR - 1
 */
uint16_t ncore_bat_mv(uint32_t pin_mv, uint32_t num, uint32_t den);

/**
 * @brief The cell's state.
 * @param bat_mv the cell, mV, or NCORE_BAT_ERR
 * @return NCORE_CELL_*
 */
ncore_cell_t ncore_cell(uint16_t bat_mv);

/**
 * @brief What switching off does.
 * @param latch the board holds its power with a GPIO latch
 * @param usb   USB power is present
 * @return NCORE_OFF_SLEEP without a latch, NCORE_OFF_STAYS_ON with a latch
 *         on USB, NCORE_OFF_DARK otherwise
 */
ncore_off_t ncore_off_effect(bool latch, bool usb);

#ifdef __cplusplus
}
#endif
