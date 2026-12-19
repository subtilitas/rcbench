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
 * SBUS_CTL, read: FLAGS, FRAMES, NOT_SENT.  FRAMES and NOT_SENT count modulo
 * 65536 from the bind of the S.BUS slot and read 0 while none is bound.
 *
 * SBUS_CTL, write: register 0 only.  A value with a bit above
 * LINK_SB_F_ALL is refused with LINK_NACK_BAD_VALUE, a write that reaches
 * register 1 or 2 with LINK_NACK_READ_ONLY and one that runs past register 2
 * with LINK_NACK_BAD_RANGE; none changes the page.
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
    LINK_SB_COUNT        /**< registers                                      */
};

/** @brief Registers of SBUS_CTL that take a write: FLAGS. */
#define LINK_SB_W_COUNT 1u

/** @brief FLAGS of SBUS_CTL: the digital channels of the frame's flag byte. */
enum {
    LINK_SB_F_CH17 = 1u << 0,   /**< digital channel 17, flag byte bit 0     */
    LINK_SB_F_CH18 = 1u << 1,   /**< digital channel 18, flag byte bit 1     */
    LINK_SB_F_ALL  = LINK_SB_F_CH17 | LINK_SB_F_CH18 /**< the bits that exist */
};

#endif /* LINK_PAGES_SBUS_H */
