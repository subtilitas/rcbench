/**
 * @file
 * @brief A plane's batch: one kind of run over its servos, one after the
 *        other, as steps a person goes through.  It says what comes next
 *        and takes what happened; it knows no screen, no card, no clock and
 *        no run.
 *
 * The order (plane_batch_order()): the positions with a port the target has,
 * then those without, each in the plane's order; positions on a vertical
 * hinge come after all others where the run needs the plane on its side
 * (RUDDER AUTO: the angle node measures by gravity).
 *
 * The steps (plane_step_t):
 *
 *  - CENTER: no angle node is clipped on; every servo still to be centered
 *    waits for one hold.  CENTERING drives the first of them; its answer
 *    takes the next, until none is left.
 *  - LOOK: a servo was not seen, is loaded or stalled.  A person repeats it,
 *    skips the position, or goes on after a look.  The servos after it wait
 *    for a new hold.
 *  - PLUG: the servo of the position is on no port.  Everything is off, a
 *    person chooses the port and plugs it in; CENTER for this servo follows.
 *  - SIDE: the plane is laid on its side, once; back upright where a person
 *    goes back to a surface that is no rudder.
 *  - FINE: a servo of plane_batch_fine() holds its center while a person sets
 *    its linkage (servo_fine.h), the angle node off.  It comes right before
 *    the position's own READY; a servo plugged in later has it in place of
 *    CENTER, since its hold brings the servo there.  FINING is its run.
 *  - WIRE: a servo was plugged in elsewhere than the plane says
 *    (plane_batch_rewire()): a person plugs in as drawn what stands at the
 *    ports driven next, before anything is driven.  CENTER's row asks for
 *    its ports at once, a single position for its own.
 *  - READY: the position waits for GO.  RUNNING is its run.
 *  - RESULT: how it ended.  Nothing goes on by itself from here.
 *  - END: no position is open.
 *
 * PASSED, FAILED, FREE and BINDS are results of the servo; FREE and BINDS are
 * a search's findings.  A run that a person stopped,
 * an error ended or a wrong surface kept back leaves the position open.
 * After anything but a PASS, FREE or BINDS the servo counts as not centered,
 * and the angle node comes off first (plane_batch_t's node_off): its next GO has a CENTER
 * before it.
 *
 * What a batch keeps over a power loss is the plane's (plane.h) and the
 * batch file's (plane_batch_file.h).  plane_batch_open() goes on from there;
 * every servo is centered anew.
 *
 * Pure C, no heap; the caller holds the plane and the batch.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "plane.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Where a batch stands. */
typedef enum {
    PLANE_STEP_NONE = 0,  /**< no batch                                  */
    PLANE_STEP_CENTER,    /**< waits for the hold that centers           */
    PLANE_STEP_CENTERING, /**< a servo goes to PULSE CENTER              */
    PLANE_STEP_LOOK,      /**< a servo to look at                        */
    PLANE_STEP_PLUG,      /**< a servo to plug in                        */
    PLANE_STEP_SIDE,      /**< the plane to lay on its side              */
    PLANE_STEP_READY,     /**< waits for GO                              */
    PLANE_STEP_RUNNING,   /**< the run                                   */
    PLANE_STEP_RESULT,    /**< the run is over                           */
    PLANE_STEP_END,       /**< no position is open                       */
    PLANE_STEP_WIRE,      /**< the servos to plug in as the plane says    */
    PLANE_STEP_FINE,      /**< FINE CENTER waits for its hold             */
    PLANE_STEP_FINING,    /**< the servo holds, a person sets the linkage */
} plane_step_t;

/** @brief How a run, or a servo's way to PULSE CENTER, ended. */
typedef enum {
    PLANE_ENDED_PASS = 0, /**< passed; centered                          */
    PLANE_ENDED_FAIL,     /**< the servo failed; not seen or loaded      */
    PLANE_ENDED_STOP,     /**< a person ended it                         */
    PLANE_ENDED_ERROR,    /**< an error ended it, or it did not start    */
    PLANE_ENDED_MOVE,     /**< the first move is not the one stored      */
    PLANE_ENDED_FREE,     /**< a search: neither end binds               */
    PLANE_ENDED_BINDS,    /**< a search: an end binds                    */
} plane_ended_t;

/** @brief A batch.  Write it with the functions below only. */
typedef struct {
    plane_t    *p;        /**< the plane                                 */
    uint8_t     step;     /**< a plane_step_t                            */
    plane_key_t key;      /**< the position the step is about            */
    uint8_t     ports;    /**< ports there are now                       */
    uint8_t     ended;    /**< RESULT, LOOK, CENTER: a plane_ended_t      */
    bool        said;     /**< @c ended is the last end's                */
    bool        node_off; /**< the angle node comes off first            */
    bool        side;     /**< the plane lies on its side                */
    bool        all;      /**< CENTER is the one before the first servo  */
    plane_key_t at[PLANE_NODE_PORTS]; /**< the position whose servo is
                               plugged in at each port, from port 1       */
    bool        centered[PLANE_KEYS]; /**< at PULSE CENTER               */
    bool        waits[PLANE_KEYS];    /**< in CENTER's row               */
    bool        fine[PLANE_KEYS];     /**< FINE CENTER is still to come  */
    uint16_t    wire;     /**< the ports to look at before they are
                               driven, bit 0 port 1                      */
    uint16_t    due;      /**< WIRE: those of them driven next, which the
                               step asks for                             */
} plane_batch_t;

/**
 * @brief Whether a position takes part in a kind of run: RUDDER AUTO needs a
 *        hinge the angle node measures at.
 * @param p   The plane.
 * @param key The position.
 * @param run The kind.
 * @return false for a position the plane does not have too.
 */
bool plane_batch_takes(const plane_t *p, plane_key_t key, plane_run_t run);

/**
 * @brief The positions with a servo in the order of the batch, the skipped
 *        ones too.
 * @param p     The plane.
 * @param run   The kind of run.
 * @param ports Ports there are now, 1 to @p ports.
 * @param keys  Receives them; NULL to count.
 * @return How many.
 */
size_t plane_batch_order(const plane_t *p, plane_run_t run, unsigned ports,
                         plane_key_t keys[PLANE_SHOWN_MAX]);

/**
 * @brief Start a batch (plane_start_batch()): every position open, those
 *        that do not take part skipped, every servo to be centered.
 * @param b      The batch.
 * @param p      The plane, which stays the caller's and in place.
 * @param run    The kind of run.
 * @param number The batch's number.
 * @param ports  Ports there are now.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_BATCH, or PLANE_ERR_NO_SERVO
 *         for a plane without a servo that takes part.
 */
plane_err_t plane_batch_start(plane_batch_t *b, plane_t *p, plane_run_t run,
                              unsigned number, unsigned ports);

/**
 * @brief Go on with the plane's batch, every servo to be centered again.
 * @param b     The batch.
 * @param p     The plane.
 * @param ports Ports there are now.
 * @return As plane_batch_start(); PLANE_ERR_NO_BATCH for a plane without.
 */
plane_err_t plane_batch_open(plane_batch_t *b, plane_t *p, unsigned ports);

/**
 * @brief Before the first servo: on some ports another servo may be plugged
 *        in than the plane says, so a person plugs them in first (WIRE).
 * @param b     The batch, just started or opened.
 * @param ports The ports, bit 0 port 1; those without a servo in the plane do
 *              not count.  Each is asked for before it is driven and not
 *              earlier; a batch at its END stays there.
 */
void plane_batch_rewire(plane_batch_t *b, uint16_t ports);

/**
 * @brief WIRE is done: at the ports it asked for (due) the servos are plugged
 *        in as the plane says.
 * @param b The batch.
 * @return false in another step.
 */
bool plane_batch_wired(plane_batch_t *b);

/** @brief Leave the batch: its steps go, the plane keeps its results.
 *  @param b The batch. */
void plane_batch_close(plane_batch_t *b);

/**
 * @brief The port of the position the step is about.
 * @param b The batch.
 * @return The port its servo is plugged in at; PLANE_PORT_NONE for none.
 */
unsigned plane_batch_port(const plane_batch_t *b);

/**
 * @brief The port a position's servo is plugged in at now.
 * @param b   The batch.
 * @param key The position.
 * @return It; PLANE_PORT_NONE for none.
 */
unsigned plane_batch_port_of(const plane_batch_t *b, plane_key_t key);

/**
 * @brief The position plane_batch_next() goes to.
 * @param b The batch.
 * @return It; PLANE_K_NONE for the END and without a batch.
 */
plane_key_t plane_batch_after(const plane_batch_t *b);

/**
 * @brief Whether the angle node goes straight from this surface to the next:
 *        the next servo is plugged in and centered, and has no FINE CENTER to
 *        come, which is done without it.
 * @param b The batch.
 * @return false too where no next one is.
 */
bool plane_batch_moves_on(const plane_batch_t *b);

/**
 * @brief How far the batch is.
 * @param b    The batch.
 * @param at   Receives the position's place, from 1; may be NULL.
 * @param left Receives how many are open; may be NULL.
 * @return How many positions take part.
 */
unsigned plane_batch_count(const plane_batch_t *b, unsigned *at,
                           unsigned *left);

/** @brief Servos in CENTER's row, the one under way too.
 *  @param b The batch.  @return How many. */
unsigned plane_batch_waiting(const plane_batch_t *b);

/**
 * @brief CENTER, its hold done: CENTERING for the first servo.
 * @param b The batch.
 * @return false in another step.
 */
bool plane_batch_center(plane_batch_t *b);

/**
 * @brief The row before the first servo: leave a servo out before its first
 *        pulse, its position skipped, or take one left out in again.
 * @param b   The batch.
 * @param key The position.
 * @return false in another step, for a position that takes no part or has no
 *         servo, and for one that is centered or has a result.
 */
bool plane_batch_leave_out(plane_batch_t *b, plane_key_t key);

/**
 * @brief The row before the first servo: run one servo alone, every other
 *        open position skipped.
 * @param b    The batch.
 * @param only Its position, open or left out before.
 * @return false in another step, for a position that takes no part, and for
 *         one that has a result.
 */
bool plane_batch_only(plane_batch_t *b, plane_key_t only);

/**
 * @brief CENTERING's servo is done.  After a PASS the next one is under way,
 *        or the batch goes on to its position; after a FAIL LOOK; after a
 *        stop or an error CENTER with the servos that are left.
 * @param b     The batch.
 * @param ended How.
 * @return true when the next servo is to be driven now.
 */
bool plane_batch_centered(plane_batch_t *b, plane_ended_t ended);

/**
 * @brief The positions that have a FINE CENTER still to come.  Asked before
 *        each way on; the step that shows stays.
 * @param b    The batch.
 * @param want By plane_key_t.
 */
void plane_batch_fine(plane_batch_t *b, const bool want[PLANE_KEYS]);

/** @brief FINE, its hold done: FINING.
 *  @param b The batch.  @return false in another step. */
bool plane_batch_fining(plane_batch_t *b);

/**
 * @brief FINING is over.  PASS: the surface stands straight, the servo is
 *        centered, and the batch goes on.  Any other: FINE again, the servo
 *        to be centered, which its hold does.
 * @param b     The batch.
 * @param ended How.
 * @return false in another step.
 */
bool plane_batch_fined(plane_batch_t *b, plane_ended_t ended);

/** @brief FINE: a person says that the surface stands straight, everything
 *         off.  @param b The batch.  @return false in another step. */
bool plane_batch_straight(plane_batch_t *b);

/** @brief LOOK: the servo is driven again, with a new hold.
 *  @param b The batch.  @return false in another step. */
bool plane_batch_look_again(plane_batch_t *b);

/** @brief LOOK: a person looked, the servo counts as centered.
 *  @param b The batch.  @return false in another step. */
bool plane_batch_look_on(plane_batch_t *b);

/**
 * @brief PLUG: the servo is plugged in.  The servo that was at the port is
 *        on none now.
 * @param b    The batch.
 * @param port The port, 1 to the ports there are.
 * @return false in another step and for no such port.
 */
bool plane_batch_plugged(plane_batch_t *b, unsigned port);

/** @brief SIDE: the plane lies on its side, or stands upright again.
 *  @param b The batch.  @return false in another step. */
bool plane_batch_laid(plane_batch_t *b);

/**
 * @brief READY, GO's hold done: the run is under way.  A result the position
 *        had is gone.
 * @param b The batch.
 * @return false in another step.
 */
bool plane_batch_go(plane_batch_t *b);

/**
 * @brief The run is over.
 * @param b     The batch.
 * @param ended How.
 * @param run   Its CSV, "" for none (plane_set_result()).
 * @return false in another step.
 */
bool plane_batch_done(plane_batch_t *b, plane_ended_t ended, const char *run);

/**
 * @brief RESULT: the run was cut on its way back, its result stands, and the
 *        servo is not at PULSE CENTER.  It is centered before its next GO,
 *        the angle node off.
 * @param b The batch.
 */
void plane_batch_adrift(plane_batch_t *b);

/**
 * @brief The next open position: behind this one, else from the start, this
 *        one last.  END without one.  Not while something is driven.
 * @param b The batch.
 * @return false while something is driven and without a batch.
 */
bool plane_batch_next(plane_batch_t *b);

/**
 * @brief Skip the position the step is about, and go to the next.  One with
 *        a result keeps it.
 * @param b The batch.
 * @return false while CENTERING or RUNNING, at the END and without a batch.
 */
bool plane_batch_skip(plane_batch_t *b);

/**
 * @brief Go to a position: one with a result is run again by its GO.
 *        RESULT's REPEAT is this with its own position.
 * @param b   The batch.
 * @param key The position.
 * @return false while CENTERING or RUNNING, for one without a servo, one
 *         that does not take part, and without a batch.
 */
bool plane_batch_to(plane_batch_t *b, plane_key_t key);

#ifdef __cplusplus
}
#endif
