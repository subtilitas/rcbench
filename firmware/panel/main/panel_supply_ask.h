/**
 * @file panel_supply_ask.h
 * @brief main.c: what the render loop asks of the supply and of the
 *        programming ports' 5V, and what the control task answers.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdint.h>

#include "supply_link.h"

/**
 * @brief The PD mini's input, mV, as its page last read; 0 while not known.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_supply_vin_mv;

/**
 * @brief The PD mini's UART rate, baud, as the IOmcu last reported it; 0 while
 *        not known.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_supply_baud;

/**
 * @brief Where the PD mini is wired, from SUPPLY's PD MINI tab, in one word;
 *        wiring_of() names its bits.
 *
 * Written by the render loop, read by the control task and the render loop;
 * atomic.
 */
extern atomic_uint s_pdmini_wiring;

/**
 * @brief Unpack a PD mini wiring word (s_pdmini_wiring).
 * @param word bit 24 enabled, bits 23 to 16 the TX GPIO plus 1, bits 15 to 8
 *        the RX GPIO plus 1, bits 7 to 0 the baud setting
 * @return the wiring; a GPIO of -1 is unset
 */
static inline supply_wiring_t wiring_of(unsigned word)
{
    const supply_wiring_t w = {
        .en   = (word & (1u << 24)) != 0u,
        .tx   = (int8_t)((int)((word >> 16) & 0xFFu) - 1),
        .rx   = (int8_t)((int)((word >> 8) & 0xFFu) - 1),
        .baud = (uint8_t)(word & 0xFFu),
    };
    return w;
}

/**
 * @brief The PD mini's wiring as SUPPLY's PD MINI tab left it.
 * @return the unpacked s_pdmini_wiring
 */
static inline supply_wiring_t pdmini_wiring(void)
{
    return wiring_of(atomic_load(&s_pdmini_wiring));
}

/**
 * @brief An OFF of the supply's output asked for, as a flag a full queue
 *        cannot lose.
 *
 * Set by the render loop, taken by the control task; atomic.
 */
extern atomic_bool s_supply_off_request;

/**
 * @brief OFFs of the supply's output asked for, counted.
 *
 * Written by the render loop, read by the render loop, the control task,
 * `blec` and the `rio` task; atomic.
 */
extern atomic_uint s_supply_offs;

/**
 * @brief The supply's voltage set point, mV, as the screen holds it.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_supply_set_mv;

/**
 * @brief The supply's current set point, mA, as the screen holds it.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_supply_set_ma;

/**
 * @brief The operator's cap on the voltage set point, mV.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_supply_vmax_mv;

/**
 * @brief The operator's cap on the current set point, mA.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_supply_imax_ma;

/**
 * @brief The overcurrent trip, mA; 0 is off.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_supply_trip_ma;

/**
 * @brief The voltage trip, mV; 0 is off.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_supply_trip_mv;

/**
 * @brief The time over a trip threshold before it cuts, ms.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_supply_trip_ms;

/**
 * @brief The newest ON the render loop has seen applied, from a frame that
 *        found the touch stream whole.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_supply_ack;

/**
 * @brief The ports' 5V asked off from the PROG 5V box, counted.
 *
 * Written by the render loop, read by the render loop, the control task,
 * `blec` and the `rio` task; atomic.
 */
extern atomic_uint s_prog5v_offs;

/**
 * @brief A PROG 5V OFF asked, whether or not its queue entry survives a full
 *        queue.
 *
 * Set by the render loop, taken by the control task (prog5v_off_service());
 * atomic.
 */
extern atomic_bool s_prog5v_off_request;

/**
 * @brief The PROG 5V ONs queued; with s_psup_ons_taken the gates count an ON
 *        still in the queue as live (supplies_live_or_coming()).
 *
 * Written by the render loop, read by the render loop, the control task,
 * `blec` and the Bluetooth host task; atomic.
 */
extern atomic_uint s_psup_ons_sent;

/**
 * @brief The PROG 5V ONs refused, dropped from a full queue, or taken and
 *        published in s_psup_live.
 *
 * Written by the control task, and by the render loop for an ON a full queue
 * drops, read by the render loop, the control task, `blec` and the Bluetooth
 * host task; atomic.
 */
extern atomic_uint s_psup_ons_taken;

/**
 * @brief The PROG 5V ONs applied, numbered; see prog_supply_watch_service().
 *
 * Written by the control task, read by the render loop and the control task;
 * atomic.
 */
extern atomic_uint s_psup_gen;

/**
 * @brief The newest PROG 5V ON a whole frame has seen on; see
 *        prog_supply_watch_service().
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_psup_ack;

/**
 * @brief Whether the supply's output is on, stored when it switches.
 *
 * Written by the control task, read by the render loop, the control task,
 * `blec` and the Bluetooth host task; atomic.
 */
extern atomic_bool s_supply_live;

/**
 * @brief ONs of the supply taken, applied or dropped; s_supply_ons_sent
 *        (panel_render.c) counts the ones queued.
 *
 * Written by the control task, and by the render loop for an ON a full queue
 * drops, read by the render loop, the control task, `blec` and the Bluetooth
 * host task; atomic.
 */
extern atomic_uint s_supply_ons_taken;

/**
 * @brief SUPPLY ONs not carried out, counted (apply_supply_cmd()).
 *
 * Written by the control task, and by the render loop for an ON a full queue
 * drops, read by the render loop; atomic.
 */
extern atomic_uint s_supply_ons_refused;

/**
 * @brief Edits of the PD mini's wiring, counted.
 *
 * Written by the render loop, read by the control task and the render loop;
 * atomic.
 */
extern atomic_uint s_pdmini_edits;

/**
 * @brief How many times SAVE, or a write of the settings, asked the IOmcu for
 *        a save its flash had failed.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_store_again;

/**
 * @brief Whether the SUPPLY screen drives the PD mini rather than the panel's
 *        model.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_bool s_supply_real;
