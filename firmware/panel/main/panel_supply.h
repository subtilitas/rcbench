/**
 * @file panel_supply.h
 * @brief panel_supply.c: the supply in the control task, the PD mini, the
 *        ports' own 5V, and the errors found.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "arming.h"
#include "log_event.h"
#include "panel_bench.h"
#include "panel_cmd.h"
#include "panel_supply_ask.h"
#include "prog5v_lost.h"
#include "prog_supply_link.h"
#include "supply.h"
#include "supply_link.h"

/**
 * @brief The PD mini's output is on, as its page last read, while a
 *        programming port holds it: an OFF asked meanwhile is owed and
 *        s_supply_live is false already.
 *
 * Written by the control task, every pass, read by the render loop, the
 * control task, `blec` and the Bluetooth host task; atomic.
 */
extern atomic_bool s_supply_port_on;

/**
 * @brief Errors found (error_act()), counted, also with every output off.  The
 *        servo node takes each new one as a STOP, and an ON, an ARM or a drive
 *        asked before one is not applied.
 *
 * Written by the control task, read by the control task, the render loop and
 * the `rio` task; atomic.
 */
extern atomic_uint s_errors_found;

/**
 * @brief The OFFs asked at the panel of every supply a programmer's session
 *        can switch on: the PD mini's output, PROG 5V, a servo node's port
 *        and rail.  A session started before one is not carried on.
 * @return Their count, modulo 2^32; it moves before the OFF goes out.
 */
uint32_t prog_offs_asked(void);

/** @brief The counts that end a programmer's start, as last seen by one
 *         link's pass; control task only. */
typedef struct {
    uint32_t errors; /**< s_errors_found      */
    uint32_t offs;   /**< prog_offs_asked()   */
} prog_cuts_t;

/**
 * @brief Whether an error or an OFF came since the last call.
 * @param c The counts last seen; they are the ones now afterwards.
 * @return true then: a start the IOmcu has not taken is dropped.
 */
bool prog_cuts_moved(prog_cuts_t *c);

/** @brief The panel's model of the supply.  Control task only. */
extern supply_sim_t s_supply_sim;

/** @brief The PD mini's link, the SUPPLY page's module.  Control task only. */
extern supply_link_t s_supply_link;

/**
 * @brief A set point the supply reported, mV, for the screen to adopt.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_supply_adopt_mv;

/**
 * @brief A set point the supply reported, mA, for the screen to adopt.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_supply_adopt_ma;

/**
 * @brief Number of the report, raised with each.
 *
 * Written by the control task, read by the render loop and the control task;
 * atomic.
 */
extern atomic_uint s_supply_adopt_gen;

/**
 * @brief The report the render loop has put on the screen.
 *
 * Written by the render loop, read by the control task and the render loop;
 * atomic.
 */
extern atomic_uint s_supply_adopt_done;

/**
 * @brief The last read of the supply: no port holds it and its output is off
 *        (supply_link_port_free_off()).
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_bool s_supply_free_off;

/**
 * @brief The profile of the ESC (electronic speed controller) a stick run
 *        programs, as a pointer.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uintptr_t s_escsim_profile;

/**
 * @brief Runs the stick screen has started, counted.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_escsim_runs;

/**
 * @brief Whether the IOmcu speaks protocol 4.3, the SUPPLY page.
 *
 * Control task only.
 */
extern bool s_supply_page;

/**
 * @brief Whether the IOmcu speaks protocol 4.4, AUTO baud and BAUD_FOUND.
 *
 * Control task only.
 */
extern bool s_supply_auto;

/**
 * @brief Whether the PD mini, not the model, is the supply.
 *
 * Control task only.
 */
extern bool s_supply_is_real;

/** @brief The supply's last reading.  Control task only. */
extern supply_state_t s_supply;

/**
 * @brief When the supply's totals last counted, now_ms().
 *
 * Control task only.
 */
extern uint32_t s_supply_ms;

/** @brief The stop count the supply has answered.  Control task only. */
extern uint32_t s_supply_stops_served;

/** @brief When the supply was last stepped, now_ms().  Control task only. */
extern uint32_t s_supply_step_ms;

/**
 * @brief Number of the ONs applied; the snapshot carries it.
 *
 * Control task only.
 */
extern uint32_t s_supply_gen;

/**
 * @brief Count the interval since the last step into the totals and write it
 *        as a supply run's last row.
 */
void supply_log_tail(void);

/**
 * @brief Switch the supply's output.
 * @param on true for on, false for off
 */
void supply_switch(bool on);

/**
 * @brief The OFF a screen asked: the output switched off here, and an OFF
 *        written to the SUPPLY page whatever its last read says
 *        (supply_link_ask_off()): in a programming port's power cycle the
 *        output is on again before the panel reads so.
 */
void supply_ask_off(void);

/**
 * @brief Apply the screen's set points, limits and trips to the supply; every
 *        pass.
 */
void supply_follow_set(void);

/**
 * @brief Every stop switches the output off: STOP, touch that died, an arm
 *        the watch undid, the far end's refusal.  Called from control_pump(),
 *        which runs inside every exchange's wait, and again wherever the
 *        supply is stepped or switched, so a stop counted anywhere cuts the
 *        output before the next reading is taken or logged.
 */
static inline void supply_follow_stops(void)
{
    const uint32_t stops = arming_stop_count(&s_arm);
    if (stops != s_supply_stops_served) {
        s_supply_stops_served = stops;
        supply_switch(false);
    }
}

/**
 * @brief A PROG 5V OFF asked (s_prog5v_off_request), taken before the
 *        queue's drain: the OFF owed on the PROG_SUPPLY page.  Control
 *        task.
 */
void prog5v_off_service(void);

/**
 * @brief An OFF asked for, whether or not its queue entry survived; applying
 *        it twice costs nothing.  Called before the drain, so an OFF is never
 *        left waiting behind the queue's backlog.  And the set points, every
 *        pass.
 */
static inline void supply_service(void)
{
    if (atomic_exchange(&s_supply_off_request, false)) {
        supply_ask_off();
    }
    prog5v_off_service();
    supply_follow_set();
}

/**
 * @brief Apply a supply command a screen queued: the switch and the set
 *        points; control task.
 * @param pc the command
 */
void apply_supply_cmd(const panel_cmd_t *pc);

/**
 * @brief An error of the bench (error_sites_stop()): the bench to SAFE
 *        when it is ARMED or a switch to ARMED waits, and the supply's
 *        output off; with an IOmcu older than link 4.31, not when a
 *        programming port holds it.  Control task, in the pump as well.
 * @param site Where the error was found, for the run's `event` column
 *             (log_event.h).
 */
void bench_error_stop(log_site_t site);

/** @brief The card faults the logger counted, each an error once
 *         (bench_error_stop()); from the pump. */
void card_faults_follow(void);

/** @brief The programmers' session faults (prog_faults()), each an error
 *         once; from the pump. */
void prog_faults_follow(void);

/** @brief The supply's service, from control_pump(). */
void supply_pump(void);

/**
 * @brief Serve the SUPPLY page: write what is owed, read the page; from
 *        poll_bench().
 */
void supply_link_service(void);

/**
 * @brief The PROG_SUPPLY page (link 4.32) on a board that switches the
 *        programming ports' own supply: its state read, and the OFF an error
 *        owes written.
 *
 * Control task only.
 */
extern prog_supply_link_t s_psup_link;

/** @brief The PROG_SUPPLY page's service: the owed OFF written, the page
 *         read every PROG_SUPPLY_LINK_READ_MS, its state published to
 *         SUPPLY; from poll_bench(), after supply_link_service(). */
void prog_supply_service(void);

/**
 * @brief The ports' own supply is the programmers' supply
 *        (prog_supply_link_owns()), as the control task last published.
 *
 * Written by the control task, read by the render loop and the control task;
 * atomic.
 */
extern atomic_bool s_psup_owns;

/**
 * @brief The ports' own supply counts as live for the install and flash gates
 *        (prog_supply_link_live()), as last published.
 *
 * Written by the control task, read by the render loop, the control task,
 * `blec` and the Bluetooth host task; atomic.
 */
extern atomic_bool s_psup_live;

/** @brief Publish s_psup_owns and s_psup_live from s_psup_link, the board
 *         and s_prog_taken; control task only. */
void prog_supply_publish(void);

/**
 * @brief The PROG 5V box's command (PANEL_CMD_PROG5V): its OFF owed at once;
 *        its ON under the PD mini's OUTPUT ON rules -- no programmer holding
 *        a port, no stop, no OFF and no touch loss since it was queued --
 *        then owed to the page and watched until a whole frame has seen it.
 *        Control task only.
 * @param pc the command
 */
void apply_prog5v_cmd(const panel_cmd_t *pc);

/** @brief An ON of the ports' 5V taken across lost touch events is an
 *         error (the PD mini's rule); from the pump. */
void prog_supply_watch_service(void);

/**
 * @brief The ON of the ports' 5V for the PROG 5V watch: the page reads it
 *        on or acknowledged the panel's ON, and the heartbeat edges (a
 *        withheld heartbeat switches it off at the IOmcu before the page
 *        reads so); whether a programming port holds it, the cuts and the
 *        page's reads that showed it on.  Control task only.
 * @param out receives it
 */
void prog5v_watch_on(prog5v_on_t *out);
