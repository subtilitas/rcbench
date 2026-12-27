/**
 * @file
 * @brief The CONTROL page (0x10): arm, throttle, pole count and clear.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_CONTROL_H
#define RCBENCH_LINK_PAGES_CONTROL_H

/**
 * @brief The first minor whose CONTROL ARM arms only the roles it names:
 * LINK_ARM_THROTTLE, LINK_ARM_SURFACE or both.
 *
 * It refuses any other non-zero value but LINK_ARM_ALL with
 * LINK_NACK_BAD_VALUE.  An older minor arms every output on any non-zero ARM.
 */
#define LINK_MINOR_ARM_ROLE 18u

/**
 * @brief ARM, THROTTLE and MOTOR_POLES are registers 0 to 2 so that the write
 * that arms carries all three in one CAN (Controller Area Network) frame.
 *
 * The count is the divisor the far end starts sampling with; a run begun on a
 * stale one puts a wrong speed into the bench page's sticky rpm_max, and a
 * frame is all-or-nothing at the far end, so the run starts on the count that
 * was sent or does not start.  CLEAR sits behind them: the far end checks ARM
 * against its failsafe before it applies a CLEAR from the same frame, so the
 * clear is its own transaction ahead of the arm.
 */
enum {
    LINK_CT_ARM        = 0, /**< 0 disarms; LINK_ARM_* asks for ARMED       */
    LINK_CT_THROTTLE   = 1, /**< 0..10000, hundredths of a percent          */
    /*
     * The magnet count of the motor under test, so an electrical speed can
     * be turned into a mechanical one.  It is the one number bidirectional
     * DShot cannot carry: an ESC (electronic speed controller) reports
     * electrical periods and has no idea what it is bolted to.  Zero means
     * nobody has said, and rpm (revolutions per minute) is then not reported
     * rather than reported wrong.
     */
    LINK_CT_MOTOR_POLES = 2, /**< magnets, not pole pairs; 0 not known */
    LINK_CT_CLEAR      = 3, /**< write LINK_CLEAR_MAGIC to leave FAILSAFE   */
    LINK_CT_COUNT      = 4,
};

/** @brief The registers the frame that arms carries, from LINK_CT_ARM. */
#define LINK_CT_ARM_FRAME 3u

/**
 * @brief Even, and between these; zero is the fourth legal value, meaning
 * unknown.
 */
#define LINK_POLES_MIN  2u
#define LINK_POLES_MAX 42u  /**< the highest pole count */

/**
 * @brief Leaving failsafe takes this value written to LINK_CT_CLEAR, not any
 * write and not the link coming back: a link that recovers must not re-arm a
 * bench on its own.
 */
#define LINK_CLEAR_MAGIC 0x5AFEu

/**
 * @brief What a non-zero ARM arms, from LINK_MINOR_ARM_ROLE.
 *
 * An arm is limited to the roles it names.  A channel of another role stays
 * at no pulse, and a programming port is a surface.  LINK_ARM_ALL is every
 * role, which is what a panel older than LINK_MINOR_ARM_ROLE writes as 1.
 * Any other value is refused with LINK_NACK_BAD_VALUE, ahead of the failsafe
 * check, so a refused value never latches anything.
 *
 * The roles of an arm change only through a disarm: a non-zero ARM that
 * differs from the non-zero ARM in force is refused with LINK_NACK_BAD_VALUE.
 * Writing the value in force again is not a change.
 */
#define LINK_ARM_ALL       0x0001u /**< every role                          */
#define LINK_ARM_THROTTLE  0x0002u /**< outputs bound as a motor            */
#define LINK_ARM_SURFACE   0x0004u /**< outputs bound as a servo, and ports */
/** @brief Both roles an ARM can name: throttle and surface outputs. */
#define LINK_ARM_ROLES     (LINK_ARM_THROTTLE | LINK_ARM_SURFACE)

/** @brief Throttle is hundredths of a percent: 0..10000 inclusive. */
#define LINK_THROTTLE_MAX 10000u

#endif /* RCBENCH_LINK_PAGES_CONTROL_H */
