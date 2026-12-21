/**
 * @file link_pages_sbus.h
 * @brief The SBUS_CTL page (0x4A, since 4.52): the two digital channels of
 *        the S.BUS frame and the frame counts of the S.BUS output.
 *
 * Included by link_pages.h.  An OUTPUTS slot with LINK_DRIVER_SBUS binds the
 * output; this page holds what the frame carries besides the channels and
 * says how many frames went out.  An IOmcu that serves it reports
 * LINK_CAP_SBUS_OUT.  The rules in code are shared/outputs/sbus_page.h;
 * docs/Link.md describes the page.
 *
 * SBUS_CTL, read: FLAGS, FRAMES, NOT_SENT, SERVO.  FRAMES and NOT_SENT count
 * modulo 65536 from the bind of the S.BUS slot and read 0 while none is
 * bound.
 *
 * SERVO is the S.BUS channel, 1 to 16, that the SERVO page's sweep and hold
 * command while the tester's target is the standard servo ports and an
 * S.BUS slot is bound: the one bank channel first + SERVO - 1 of the slot,
 * and no other.  With an S.BUS slot bound, 0 or a channel the slot does not
 * have leaves the page no target: a sweep, a hold and a resume are refused
 * with LINK_NACK_BAD_VALUE.  With no S.BUS slot the target is the standard
 * servo ports.  A programming port as the tester's target takes precedence.
 * It reads 0 at every start.
 *
 * FLAGS bits 2 to 3 (since 4.56) hold the scale the output turns a pulse
 * into a count with, an sbus_scale_t (protocols/sbus): 0 FUTABA, 1 FRSKY,
 * 2 RADIOLINK; it applies from the next frame.  3 is refused.  A write that
 * changes it while the bank is ARMED is refused with LINK_NACK_BUSY and
 * changes nothing: a scale change moves every servo on the line without a
 * command.  The digital channels, and the scale written as it stands, are
 * taken while ARMED.
 *
 * SBUS_CTL, write: register 0 or register 3, one at a time.
 * A FLAGS value with a bit above LINK_SB_F_ALL, and a SERVO above 16, is
 * refused with LINK_NACK_BAD_VALUE, a window that reaches register 1 or 2
 * with LINK_NACK_READ_ONLY and one that runs past register 3 with
 * LINK_NACK_BAD_RANGE; none changes the page.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_PAGES_SBUS_H
#define LINK_PAGES_SBUS_H

/** @brief The first minor with SBUS_CTL.  An older IOmcu refuses it with
 *         LINK_NACK_BAD_PAGE and does not report LINK_CAP_SBUS_OUT. */
#define LINK_MINOR_SBUS 52u

/** @brief Registers of SBUS_CTL. */
enum {
    LINK_SB_FLAGS = 0,   /**< LINK_SB_F_*; 0 at every start                  */
    LINK_SB_FRAMES,      /**< frames started since the bind, modulo 65536    */
    LINK_SB_NOT_SENT,     /**< due times that found the pin still sending a
                              frame, modulo 65536                            */
    LINK_SB_SERVO,       /**< the S.BUS channel the sweep and hold command,
                              1 to LINK_SB_SERVO_MAX, 0 for every surface   */
    LINK_SB_COUNT        /**< registers                                      */
};

/** @brief The highest S.BUS channel SERVO names. */
#define LINK_SB_SERVO_MAX 16u

/** @brief FLAGS of SBUS_CTL: the digital channels of the frame's flag byte. */
enum {
    LINK_SB_F_CH17 = 1u << 0,   /**< digital channel 17, flag byte bit 0     */
    LINK_SB_F_CH18 = 1u << 1,   /**< digital channel 18, flag byte bit 1     */
    LINK_SB_F_DIGITAL = LINK_SB_F_CH17 | LINK_SB_F_CH18, /**< the two channels */
    LINK_SB_F_SCALE = 3u << 2,  /**< (4.56) the scale, an sbus_scale_t, 0 to 2 */
    LINK_SB_F_ALL  = LINK_SB_F_DIGITAL | LINK_SB_F_SCALE /**< the bits that exist */
};
/** @brief Where the scale sits in FLAGS. */
#define LINK_SB_F_SCALE_SHIFT 2u

#endif /* LINK_PAGES_SBUS_H */
