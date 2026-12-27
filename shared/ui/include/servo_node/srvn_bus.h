/**
 * @file
 * @brief SERVO NODE > BUS: what each of the node's 9 wires carries, and
 *        READ ALL 9, which reads the servo on each port through the KST
 *        and HITEC programmers' sessions, one port after the other.  Pure
 *        C, under the host suite (test_srvn_bus).
 *
 * A row (snb_row()) names what drives port S<k>'s GPIO on the node's
 * IOmcu, from the page tunnel's snapshot (rio.h): an OUTPUTS slot (SERVO
 * PWM, MOTOR PWM, PPM, DSHOT150 to DSHOT600, bidirectional DShot), else a
 * programming port whose PIN is that GPIO (PROG PORT, a DShot one a
 * throttle), else NONE.  A programmer session that holds the port names
 * its programmer instead: KST, HITEC D, ESC WIRE or YGE.
 *
 * READ ALL 9 (snb_t) runs the existing sessions; it writes nothing to a
 * servo.  Per port, in the order S1 to S9:
 *
 * 1. skipped, and the row says why (snb_skip()), with a BEC on the port or
 *    its BEC state not known (no SRV_PW packet in 500ms), a throttle on it
 *    (an OUTPUTS slot of the throttle role or a DShot driver, a DShot
 *    programming port), no switch fitted, or no programming port on its
 *    pin;
 * 2. SERVO's target goes to `NODE S<k>`; the programmer's feed names the
 *    port's pin within SNB_SETTLE_MS (2000ms), else NOT READY.  A refusal
 *    that may pass (the tunnel's snapshot is renewed only once the session
 *    before let the tunnel go) is waited out up to SNB_SNAP_MS (3500ms)
 *    from the step's start; one still standing then is REFUSED;
 * 3. KST CONNECT with its read; no servo answering, HITEC D CONNECT with
 *    its read (the walk connects as D series; a classic servo is
 *    programmed from SERVO > PROGRAM, prog_node.h);
 * 4. LEAVE, then the port's OFF; the next port starts only once this one
 *    reads off, within SNB_OFF_MS (1000ms).
 *
 * One port is on at a time: at the start every node port that reads on
 * is switched off and the first CONNECT waits until all 9 read off.  A
 * step (CONNECT with its read, LEAVE) that has not ended in SNB_STEP_MS
 * (30000ms) ends the sequence.  The end restores SERVO's target.
 *
 * Ends: LEAVE (snb_leave(), on the press): the session open is left (an
 * operation on its way aborted) and the port switched off; leaving SERVO
 * NODE the same.  The panel's STOP or an error (the view stopped), the
 * node's link or state gone, a port not off in 1000ms, a step over
 * 30000ms and a second node port reading on beside the one read (POWER's
 * own ON, say): the operation aborted and every node port switched off.
 *
 * The UI task's alone.  Times are unsigned differences of a 32-bit ms
 * clock, so a wrap of the clock changes nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rio.h"
#include "srv_node.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times. @{ */
#define SNB_SETTLE_MS 2000u  /**< the programmer's feed names the port */
#define SNB_OFF_MS    1000u  /**< a port reads off after its OFF */
#define SNB_STEP_MS   30000u /**< a CONNECT with its read, or a LEAVE */
#define SNB_SNAP_MS   3500u  /**< a refusal that may pass (the tunnel's
                                  snapshot renewed after a session held
                                  it, RIO_SNAP_MS 1000ms + RIO_SNAP_STALE_MS
                                  2500ms) is waited out this long */
/** @} */

/** @brief The node's ports. */
#define SNB_PORTS 9u
/** @brief Their mask, bit k - 1 for S<k>. */
#define SNB_ALL ((uint16_t)0x01FFu)
/** @brief A result's servo line, bytes. */
#define SNB_IDENT 24u

/** @brief What drives a port's wire. */
typedef enum {
    SNB_WIRE_UNKNOWN = 0, /**< the snapshot is not read */
    SNB_WIRE_NONE,        /**< nothing on the pin */
    SNB_WIRE_SERVO_PWM,   /**< a PWM slot, surface role */
    SNB_WIRE_MOTOR_PWM,   /**< a PWM slot, throttle role */
    SNB_WIRE_PPM,         /**< a PPM slot */
    SNB_WIRE_DSHOT,       /**< a DShot slot */
    SNB_WIRE_DSHOT_BIDIR, /**< a bidirectional DShot slot */
    SNB_WIRE_PROG,        /**< a programming port, no session */
    SNB_WIRE_PROG_DSHOT,  /**< a programming port rendering DShot */
    SNB_WIRE_KST,         /**< a KST session holds it */
    SNB_WIRE_HITEC,       /**< a HITEC session holds it */
    SNB_WIRE_ESC,         /**< an ESC wire session holds it */
    SNB_WIRE_YGE,         /**< a YGE session holds it */
} snb_wire_t;

/** @brief What READ ALL 9 found on a port. */
typedef enum {
    SNB_RES_NONE = 0,     /**< not read */
    SNB_RES_KST,          /**< a KST servo read */
    SNB_RES_HITEC,        /**< a Hitec D servo read */
    SNB_RES_NO_SERVO,     /**< no servo answered KST or HITEC D */
    SNB_RES_FAILED,       /**< a CONNECT failed otherwise */
    SNB_RES_REFUSED,      /**< the programmer refused CONNECT */
    SNB_RES_NOT_READY,    /**< its feed did not name the port in 2000ms */
    SNB_RES_SKIP_BEC,     /**< skipped: a BEC on the port */
    SNB_RES_SKIP_BEC_UNKNOWN, /**< skipped: no SRV_PW in 500ms */
    SNB_RES_SKIP_THROTTLE, /**< skipped: a throttle on the port */
    SNB_RES_SKIP_NO_SWITCH, /**< skipped: no switch fitted */
    SNB_RES_SKIP_NO_PORT, /**< skipped: no programming port on the pin */
    SNB_RES_CUT,          /**< the sequence ended on this port */
} snb_res_t;

/** @brief How READ ALL 9 ended. */
typedef enum {
    SNB_END_NONE = 0, /**< it has not run, or runs */
    SNB_END_DONE,     /**< every port's turn came */
    SNB_END_LEFT,     /**< LEAVE */
    SNB_END_SCREEN,   /**< SERVO NODE left */
    SNB_END_STOP,     /**< the panel's STOP or an error */
    SNB_END_LINK,     /**< the node's link or state gone */
    SNB_END_OFF_LATE, /**< a port not off in 1000ms */
    SNB_END_STEP_LATE, /**< a step over 30000ms */
    SNB_END_SECOND,   /**< a second node port read on */
} snb_end_t;

/** @brief The programmers. */
typedef enum {
    SNB_FAM_KST = 0, /**< KST and Chaservo */
    SNB_FAM_HITEC,   /**< Hitec D series */
} snb_fam_t;

/** @brief How a step of a programmer stands (kst_panel_run_t's values). */
typedef enum {
    SNB_POLL_NONE = 0, /**< no step asked */
    SNB_POLL_BUSY,     /**< it runs */
    SNB_POLL_OK,       /**< it ended as asked */
    SNB_POLL_FAILED,   /**< it did not */
} snb_poll_t;

/** @brief What the rows and the skips read. */
typedef struct {
    const srv_view_t *v;   /**< the node's view; NULL none */
    const rio_snap_t *snap; /**< the snapshot; NULL none */
    bool snap_ok;          /**< it is current, or the sequence runs on it */
    unsigned sess_k;       /**< the node port a session holds, 1 to 9; 0 */
    uint8_t sess_wire;     /**< snb_wire_t of that session */
} snb_in_t;

/** @brief A row. */
typedef struct {
    uint8_t  wire;     /**< snb_wire_t */
    bool     throttle; /**< a throttle drives the pin */
    bool     prog;     /**< a programming port is on the pin */
    uint8_t  pport;    /**< its number, from 0, when prog */
    uint16_t rate;     /**< frames a second, kbit/s for DShot; 0 */
    uint16_t min_us;   /**< a PWM slot's channel range, µs; 0 */
    uint16_t max_us;   /**< and its top */
} snb_row_t;

/**
 * @brief Port S @p k's row.
 * @param in What it reads.  @param k 1 to 9.
 * @param out Receives it; UNKNOWN for another @p k or no current snapshot.
 */
void snb_row(const snb_in_t *in, unsigned k, snb_row_t *out);

/**
 * @brief Whether READ ALL 9 skips port S @p k, and why: a BEC or its state
 *        not known, a throttle, no switch, no programming port, in this
 *        order.
 * @param in What it reads.  @param k 1 to 9.
 * @return SNB_RES_SKIP_*; SNB_RES_NONE when it reads the port.
 */
uint8_t snb_skip(const snb_in_t *in, unsigned k);

/** @brief What READ ALL 9 does through: the programmers and the node. */
typedef struct {
    /** @brief SERVO's target to `NODE S<k>`; false refused. */
    bool (*pick)(void *ctx, unsigned k);
    /** @brief The programmer's feed names S<k>'s pin and it is in PWM. */
    bool (*settled)(void *ctx, unsigned fam, unsigned k);
    /** @brief Why CONNECT on the target is refused now, a line; NULL taken. */
    const char *(*why)(void *ctx);
    /** @brief The refusal why() names may pass by itself: the snapshot is
     *         not renewed yet. */
    bool (*passing)(void *ctx);
    /** @brief CONNECT with its read on the target; false refused. */
    bool (*connect)(void *ctx, unsigned fam);
    /** @brief How the step asked last stands, snb_poll_t; its end is taken. */
    uint8_t (*poll)(void *ctx, unsigned fam);
    /** @brief The CONNECT ended with no servo answering. */
    bool (*no_servo)(void *ctx, unsigned fam);
    /** @brief The servo read, a line of at most SNB_IDENT bytes. */
    void (*ident)(void *ctx, unsigned fam, char *out, size_t n);
    /** @brief LEAVE; false when no session is open to leave. */
    bool (*leave)(void *ctx, unsigned fam);
    /** @brief An operation on its way aborted. */
    void (*abort)(void *ctx, unsigned fam);
    /** @brief The run is over for this programmer (its supply put back). */
    void (*end)(void *ctx, unsigned fam);
    /** @brief The OFF of the node ports in the mask, on the press. */
    void (*ports_off)(void *ctx, uint16_t mask);
    /** @brief SERVO's target put back. */
    void (*target)(void *ctx, int target);
    void *ctx; /**< passed to each */
} snb_io_t;

/** @brief The sequence's steps. */
typedef enum {
    SNB_ST_IDLE = 0, /**< not running */
    SNB_ST_ALL_OFF,  /**< the ports that were on go off */
    SNB_ST_SETTLE,   /**< the feed names the port */
    SNB_ST_CONNECT,  /**< CONNECT and its read */
    SNB_ST_LEAVE,    /**< LEAVE */
    SNB_ST_OFF,      /**< the port goes off */
} snb_st_t;

/** @brief READ ALL 9.  Its members are private but for the tests. */
typedef struct {
    snb_io_t io;       /**< what it does through */
    uint8_t  st;       /**< snb_st_t */
    uint8_t  k;        /**< the port, 1 to 9; 0 none yet */
    uint8_t  fam;      /**< snb_fam_t of the session */
    bool     hitec_next; /**< HITEC D follows the LEAVE */
    uint32_t t0;       /**< the step's start */
    uint32_t stops;    /**< the view's stops and errors before the start */
    uint32_t offs;     /**< its OFFs pressed on the node before the start */
    int      target0;  /**< SERVO's target at the start */
    uint8_t  res[SNB_PORTS];        /**< snb_res_t per port */
    char     ident[SNB_PORTS][SNB_IDENT]; /**< the servo read per port */
    char     why[96];  /**< the last refusal's line */
    uint8_t  end;      /**< snb_end_t */
    uint8_t  end_k;    /**< the port it ended on, 0 none */
    uint32_t ends;     /**< ends, counted */
} snb_t;

/**
 * @brief Set up: idle, nothing read.
 * @param s The sequence; NULL does nothing.
 * @param io What it does through; copied; NULL none.
 */
void snb_init(snb_t *s, const snb_io_t *io);

/**
 * @brief Start, after the hold: the ports that read on go off first.
 * @param s The sequence.  @param target SERVO's target now.
 * @param on The node ports that read on, bit k - 1 for S<k>.
 * @param now The clock, ms.
 * @return false when it runs already or for NULL.
 */
bool snb_start(snb_t *s, int target, uint16_t on, uint32_t now);

/**
 * @brief A frame: the ends first, then the step.
 * @param s The sequence.  @param in What it reads.  @param now The clock, ms.
 */
void snb_step(snb_t *s, const snb_in_t *in, uint32_t now);

/**
 * @brief LEAVE on the press, or SERVO NODE left: the session open is
 *        left, the port switched off, the sequence ends.
 * @param s The sequence.  @param end SNB_END_LEFT or SNB_END_SCREEN.
 */
void snb_leave(snb_t *s, uint8_t end);

/**
 * @brief Whether it runs.
 * @param s The sequence.  @return true then; false for NULL.
 */
bool snb_running(const snb_t *s);

/**
 * @brief The ports a run's results read a servo on and the ports it
 *        skipped, for the band's line.
 * @param s The sequence.  @param read Receives the read count.
 * @param skipped Receives the skipped count.
 */
void snb_counts(const snb_t *s, unsigned *read, unsigned *skipped);

/**
 * @brief The page tunnel's snapshot of the node's IOmcu for BUS's rows,
 *        every frame (frame task).
 * @param snap   The snapshot; NULL none.
 * @param now_ms The clock, ms.
 */
void srvn_bus_set_snap(const rio_snap_t *snap, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
