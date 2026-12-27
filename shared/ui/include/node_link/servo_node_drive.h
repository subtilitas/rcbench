/**
 * @file
 * @brief What LIVE, SWEEP, RUDDER, LIMIT RUN and RUDDER AUTO need of a
 *        servo node port before ARM drives it, the port's readings, and the
 *        rules a node port adds:
 *        the sweep's rate and SYNC across boards.  The UI task's; pure C
 *        under the host suite (test_servo_node_drive).
 *
 * A node port S<k> takes the screen's commands when, in this order:
 *
 * 1. the node's channel stream (RCNODE_T_SRV_WIN) runs and its last packet
 *    is younger than SRV_WIN_STALE_MS (300ms);
 * 2. the node IOmcu's OUTPUTS and CHAN_CFG are read: the page tunnel's
 *    snapshot (rio.h) is current (RIO_SNAP_STALE_MS, 2500ms);
 * 3. a PWM slot drives S<k>'s GPIO (board 4: S1 to S9 = GPIO 20, 16, 18,
 *    24, 22, 26, 28, 30, 32), its first channel
 * 4. a surface (CHAN_CFG ROLE 1), not a throttle;
 * 5. the channel's SOURCE is BENCH, where the IOmcu serves PASS
 *    (RCNODE_SWF_PASS; without PASS every bound channel takes BENCH
 *    commands);
 * 6. the node's rail is on (RCNODE_SF_RAIL), and
 * 7. port S<k> is on where it has a switch (FITTED).
 *
 * LIMIT RUN and RUDDER AUTO (the _run_ functions) program the servo on the
 * same wire, and the IOmcu gives a pin to one owner: a slot or a
 * programming port (prog_port.h).  Steps 3 and 4 then ask a programming
 * port of the node's IOmcu whose PIN is S<k>'s GPIO, with FUNC SERVO PWM:
 * it takes the run's sessions and renders the run's pulses (rio_pulse.h).
 * Step 2 asks its PROG page as well.
 *
 * ARM switches neither the rail nor a port on: the SERVO NODE screen's
 * POWER tab does, with its own 2s holds.  A tap on the PORT row while
 * step 5 fails asks SOURCE BENCH for the channel
 * (servo_node_drive_source()); the panel carries it to the node.
 *
 * The node's view is the one the frame task hands the SERVO NODE screen
 * each frame (srvn_screen_view()), the stream's fields included.
 * Readings of S<k> from the last RCNODE_T_SRV_WIN: mean current, mean
 * voltage and OUT, the pulse at the pin (board 4 before 4.46: the
 * commanded one).  Each reads `--` once the packet is SRV_WIN_STALE_MS
 * (300ms) old, and current and voltage without samples in the window.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "port_ref.h"
#include "rio.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Why a node port does not take the screen's commands yet, in the
 *         order of the checks. */
typedef enum {
    SND_OK = 0,     /**< it does */
    SND_NO_STREAM,  /**< no channel stream, or its packet 300ms old */
    SND_NOT_READ,   /**< OUTPUTS and CHAN_CFG not read */
    SND_NO_SLOT,    /**< no PWM slot on the port's GPIO */
    SND_THROTTLE,   /**< its channel is a throttle */
    SND_SOURCE,     /**< its SOURCE is not BENCH */
    SND_RAIL_OFF,   /**< the node's rail is off */
    SND_PORT_OFF,   /**< the port's switch is off */
    SND_PROG,       /**< a programming port holds the pin, no slot */
    SND_NO_PROG,    /**< a run: nothing on the pin, no programming port */
    SND_SLOT,       /**< a run: an OUTPUTS slot holds the pin */
    SND_PROG_NONE,  /**< a run: the programming port has FUNC NONE */
} snd_why_t;

/** @brief The slot and channel that drive a node port, or a run's
 *         programming port. */
typedef struct {
    uint8_t  pport;   /**< 1 + the programming port; 0 a slot */
    uint8_t  slot;    /**< the OUTPUTS slot, 0 to 15 */
    uint8_t  ch;      /**< its first channel, 0 to 15 */
    uint8_t  role;    /**< CHAN_CFG ROLE */
    uint16_t min_us;  /**< CHAN_CFG MIN_US */
    uint16_t max_us;  /**< CHAN_CFG MAX_US */
    uint16_t rate_hz; /**< the slot's OUTPUTS RATE_HZ; a programming
                           port's 50 (PROG_PORT_RATE_HZ) */
    uint16_t slew;    /**< CHAN_CFG SLEW, thousandths of the span a second; 0 at once */
} snd_chan_t;

/** @brief A node port's readings. */
typedef struct {
    bool     fresh;   /**< the packet is younger than 300ms */
    bool     i_ok;    /**< ma holds a mean */
    bool     v_ok;    /**< mv holds a mean */
    int32_t  ma;      /**< mean current, mA, signed */
    uint16_t mv;      /**< mean voltage, mV */
    uint16_t out_us;  /**< OUT, µs; 0 none */
} snd_reading_t;

/**
 * @brief The page tunnel's snapshot of the node's IOmcu, each frame.
 * @param snap   The snapshot; NULL is none.
 * @param now_ms The clock, ms.
 */
void servo_node_drive_set_snap(const rio_snap_t *snap, uint32_t now_ms);

/**
 * @brief The snapshot last handed in.
 * @return It; NULL while none is current.
 */
const rio_snap_t *servo_node_drive_snap(void);

/**
 * @brief The slot and channel driving node port @p k, from the snapshot.
 * @param k   1 to 9.
 * @param out Receives them; NULL is allowed.
 * @return SND_OK, SND_NOT_READ, SND_NO_SLOT, SND_PROG or SND_THROTTLE.
 */
snd_why_t servo_node_drive_chan(unsigned k, snd_chan_t *out);

/**
 * @brief The programming port a run on node port @p k drives, from the
 *        snapshot: min_us and max_us are its MIN_US and MAX_US as they
 *        stand, which a run sets to its own pulses.
 * @param k   1 to 9.
 * @param out Receives it; NULL is allowed.
 * @return SND_OK, SND_NOT_READ, SND_NO_PROG, SND_SLOT, SND_PROG_NONE or
 *         SND_THROTTLE (a DShot port, or a slot of the throttle's role).
 */
snd_why_t servo_node_drive_run_chan(unsigned k, snd_chan_t *out);

/**
 * @brief A LIMIT RUN or RUDDER AUTO holds node port @p k: its channel as
 *        START validated it stands for servo_node_drive_chan() until the
 *        run ends, also while a programmer session lets the snapshot
 *        expire (RIO_SNAP_STALE_MS, 2500ms).  OUTPUTS writes no node
 *        binding meanwhile (outputs_node.c), so the channel cannot change.
 * @param k The port, 1 to 9; 0 or a NULL @p c releases it.
 * @param c The channel.
 */
void servo_node_drive_hold(unsigned k, const snd_chan_t *c);

/**
 * @brief The port a run holds.
 * @return 1 to 9; 0 none.
 */
unsigned servo_node_drive_held(void);

/**
 * @brief Whether node port @p k takes the screen's commands now: the first
 *        check that fails (see the file's head).
 * @param k 1 to 9; another value is SND_NO_SLOT.
 * @return SND_OK or the reason.
 */
snd_why_t servo_node_drive_check(unsigned k);

/**
 * @brief servo_node_drive_check() for a run: its programming port in place
 *        of the slot.
 * @param k 1 to 9; another value is SND_NO_PROG.
 * @return SND_OK or the reason.
 */
snd_why_t servo_node_drive_run_check(unsigned k);

/**
 * @brief The band's line for servo_node_drive_check()'s reason.
 * @param k   The port, 1 to 9.
 * @param buf Receives the line.
 * @param n   Its size.
 * @return @p buf, or NULL when the port takes commands (SND_OK).
 */
const char *servo_node_drive_refusal(unsigned k, char *buf, size_t n);

/**
 * @brief Whether the channel of node port @p k has a SOURCE other than
 *        BENCH: the node drives its pin, and the IOmcu refuses a slot and a
 *        programming port on it.
 * @param k 1 to 9.
 * @return true then; false while the stream is not current.
 */
bool servo_node_drive_not_bench(unsigned k);

/**
 * @brief The band's line for servo_node_drive_run_check()'s reason.
 * @param k   The port, 1 to 9.
 * @param buf Receives the line.
 * @param n   Its size.
 * @return @p buf, or NULL when the run may drive the port (SND_OK).
 */
const char *servo_node_drive_run_refusal(unsigned k, char *buf, size_t n);

/**
 * @brief The READY row's tag for a reason.
 * @param why The reason.
 * @return At most 20 cells; NULL for one a row shows by itself.
 */
const char *servo_node_drive_tag(snd_why_t why);

/**
 * @brief Node port @p k's readings.
 * @param k   1 to 9.
 * @param out Receives them; cleared when stale.
 * @return out->fresh.
 */
bool servo_node_drive_reading(unsigned k, snd_reading_t *out);

/**
 * @brief The node's channel packets taken (srv_win_t's wins) while the
 *        stream is current: a change is a new reading of every port.
 * @return The count; 0 without a current stream.
 */
uint32_t servo_node_drive_wins(void);

/**
 * @brief The node channel stream's period while it is current: its steps
 *        (1 or 2) of RCNODE_SRV_WIN_MS (50ms).
 * @return 50 or 100, ms; 0 without a current stream.
 */
uint16_t servo_node_drive_period_ms(void);

/**
 * @brief The band's line refusing a sweep of @p mhz on a node port.
 * @param mhz Cycles a second, thousandths.
 * @return The line, or NULL for a rate the node port takes.
 */
const char *servo_node_drive_sweep_refusal(uint16_t mhz);

/**
 * @brief The band's line refusing a SYNC of two servos on two boards.
 * @param a One servo's port.
 * @param b The other's.
 * @return The line, or NULL when both are on one IOmcu.
 */
const char *servo_node_drive_sync_refusal(const port_ref_t *a,
                                          const port_ref_t *b);

/**
 * @brief Whether the SERVO screen's target has a surface to drive and
 *        sweep: for a node target its port's slot and channel or its
 *        programming port (servo_node_drive_chan() or
 *        servo_node_drive_run_chan() SND_OK); for a local target @p local,
 *        the local IOmcu's answer.
 * @param local The local IOmcu's answer (servo_link_surfaces() or
 *              servo_link_sweep_able()).
 * @return The answer for the target in force.
 */
bool servo_node_drive_surfaces(bool local);

/**
 * @brief The rail line's and the plot legend's meter for a node target:
 *        the port's compact name (`NODE S3`, `MODUL S3`), a measurement
 *        of the node's, never the panel's model.
 * @param buf Receives it; "" for a local target.
 * @param n   Its size.
 * @return false for a local target.
 */
bool servo_node_drive_feed_name(char *buf, size_t n);

/**
 * @brief SOURCE BENCH for node port @p k, a tap on the PORT row: owed
 *        until the panel takes it (servo_node_drive_take_source()).
 * @param k 1 to 9.
 * @return false out of range or while neither check is SND_SOURCE.
 */
bool servo_node_drive_source(unsigned k);

/**
 * @brief The panel's side: the ports SOURCE BENCH is owed for, taken.
 * @return Bit k-1 for port k; 0 none.
 */
uint16_t servo_node_drive_take_source(void);

#ifdef __cplusplus
}
#endif
