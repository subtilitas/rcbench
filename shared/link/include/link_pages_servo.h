/**
 * @file
 * @brief The SERVO page (0x29): the frame rate and the sweep of the servo
 *        tester's target.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_SERVO_H
#define RCBENCH_LINK_PAGES_SERVO_H

/**
 * @brief The first minor whose SERVO rate is the tester's target's alone: the
 * surfaces of the standard servo ports with them as PROG's TARGET, else the
 * TARGET port's pin, the slots at their own rates and the other ports at 50Hz.
 *
 * A TARGET change returns the rate to 0.  An older minor runs every PWM surface
 * and every programming port at the one SERVO rate, whatever the TARGET.
 */
#define LINK_MINOR_SERVO_TARGET_RATE 19u

/* --- the SERVO screen's page: the target's frame rate (protocol 4.1) and
 *     the sweep that drives it through a curve (4.2).
 *
 *     FRAME_HZ is the frame rate, in Hz, of the tester's target (PROG's
 *     LINK_PG_TARGET), or 0 for its own rate.  With the standard servo
 *     ports as target it is every PWM output whose first channel is a
 *     surface, 0 meaning each slot's own rate from the OUTPUTS page.  One
 *     register for all of them, so a write is whole: a servo screen that
 *     moved some surfaces to 560Hz and not their slice-mates would leave a
 *     slice asked for two rates.  A rate that would do that against the
 *     binding in force -- a surface and a throttle on one slice -- is
 *     refused with BAD_VALUE and nothing changes.  With a programming port
 *     as target (since 4.19) it is that port's pin alone, 0 meaning 50Hz;
 *     the slots run at their own rates.  A port pin that shares its PWM
 *     slice with another port's pin takes only 0 or 50 (BAD_VALUE).  Every
 *     port that is not the target runs at 50Hz, and a TARGET change sets
 *     FRAME_HZ to 0.  An IOmcu before 4.19 runs every surface and
 *     every port at FRAME_HZ, whatever the target.
 *
 *     SWEEP to SWEEP_DWELL_MS are a sweep (servo_sweep.h), four registers so
 *     a start fits one frame.  SWEEP is the curve, 0 stopped, 1 square,
 *     2 sine, 3 triangle; MHZ thousandths of a cycle a second, 50 to 5000;
 *     SPAN command units either side of the center, 0 to 500; DWELL_MS the
 *     hold at each end, 0 to 5000.  A sweep needs the bench armed
 *     (NOT_ARMED) and stops after 500ms unwritten, on a disarm, or after
 *     SWEEP_MOVES ends (0 for no end), read back in SWEEP_DONE.
 *
 *     SWEEP = 4 (LINK_SV_HOLD), one register, holds every surface where
 *     its output is -- a sweep stopped part way, exactly where it got to,
 *     slew and all -- for as long as it is written, on the same 500ms and
 *     disarm rules.  A sweep that was running when the hold began keeps its
 *     phase: how far into the curve it was, so its point, its dwell and its
 *     movements reached.  One that had made its movements is held at the
 *     center it ended on.  A write is judged against the page as a pass at
 *     the same moment leaves it: a sweep past its last movement, unwritten
 *     for 500ms or disarmed has ended, even before the pass that ends it.
 *
 *     SWEEP = 5 (LINK_SV_RESUME, since 4.6), one register, carries that
 *     sweep on from the kept phase.  The surfaces are commanded along the
 *     curve again at once and slew there from where they were held, at
 *     their own rate.  Refused with BAD_VALUE when no phase is kept -- no
 *     sweep was running when the hold began, or the hold has ended by a
 *     write of 0, a curve written over it, a disarm, 500ms unwritten or
 *     a restart -- and when
 *     SWEEP_MHZ, SPAN, DWELL_MS or MOVES no longer read what the paused
 *     sweep runs; NOT_ARMED on a disarmed bench.  A 4.5 IOmcu refuses
 *     5 with BAD_VALUE, as any curve not written whole.
 *
 *     Not kept: an IOmcu restart drives every slot at its own rate
 *     again, which is the binding's 50Hz for a servo, and runs no sweep. */
enum {
    LINK_SV_FRAME_HZ       = 0,   /**< the target's frame rate; 0 each
                                       slot's own */
    LINK_SV_SWEEP          = 1,   /**< 0 off, 1 to 3 a curve, 4 HOLD, 5
                                       RESUME */
    LINK_SV_SWEEP_MHZ      = 2,   /**< 0.001 cycles a second, 50 to 5000 */
    LINK_SV_SWEEP_SPAN     = 3,   /**< command units either side, 0 to 500 */
    LINK_SV_SWEEP_DWELL_MS = 4,   /**< the hold at each end, 0 to 5000ms */
    LINK_SV_SWEEP_MOVES    = 5,   /**< ends to reach; 0 for no end */
    LINK_SV_SWEEP_DONE     = 6,   /**< read only */
    LINK_SV_COUNT          = 7,
};
/** @brief SWEEP's value for holding the surfaces where their outputs are. */
#define LINK_SV_HOLD 4u
/** @brief SWEEP's value for carrying a held sweep on from its phase (4.6). */
#define LINK_SV_RESUME 5u

#endif /* RCBENCH_LINK_PAGES_SERVO_H */
