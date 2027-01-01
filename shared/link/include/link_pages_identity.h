/**
 * @file
 * @brief The IDENTITY page (0x00): the firmware, the board and what is fitted.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_IDENTITY_H
#define RCBENCH_LINK_PAGES_IDENTITY_H

/**
 * @brief The first minor whose IDENTITY page has register 9,
 * LINK_ID_FIRMWARE_RC.
 *
 * An older IOmcu's page ends at register 8 and refuses a read of 9 with
 * LINK_NACK_BAD_RANGE.
 */
#define LINK_MINOR_FW_RC 50u

/** @brief Registers of the IDENTITY page. */
enum {
    LINK_ID_PROTOCOL_MAJOR = 0, /**< another major: the link is refused */
    LINK_ID_PROTOCOL_MINOR = 1, /**< raised with every addition */
    LINK_ID_FIRMWARE_MAJOR = 2, /**< the IOmcu image's version */
    LINK_ID_FIRMWARE_MINOR = 3, /**< its second number */
    LINK_ID_FIRMWARE_PATCH = 4, /**< its third */
    LINK_ID_HARDWARE       = 5, /**< board revision                        */
    LINK_ID_CAPABILITIES   = 6, /**< bitmap: which optional pages are real */
    /** @brief The registers every IOmcu answers, frozen: what the panel
     *         reads first. */
    LINK_ID_COUNT          = 7,
    /**
     * @brief Protocol 4.41: SYSINFO CHIP_ID's REVISION field, bits 31 to 28
     *        (rp2350_chip_version()): 2 on an A2 chip, 3 on A3 and A4.
     *
     * 0 on a board that does not read it (boards 1 and 2).
     */
    LINK_ID_CHIP_REV       = 7,
    /**
     * @brief Protocol 4.41: the boot ROM's version byte at address 0x13
     *        (rp2350_rom_version()): 2 on A2, 3 on A3, 4 on A4.
     *
     * 0 on a board that does not read it (boards 1 and 2).
     */
    LINK_ID_ROM_VER        = 8,
    /**
     * @brief Protocol 4.50: N of the firmware's MAJOR.MINOR.PATCH-rcN
     *        (RCBENCH_VERSION_RC), 1 to 255; 0 for a final release.
     *
     * An IOmcu before 4.50 has no such register: a read of it is refused
     * with LINK_NACK_BAD_RANGE, and the panel counts the rc as unknown.
     */
    LINK_ID_FIRMWARE_RC    = 9,
    /** @brief The registers a 4.50 IOmcu's IDENTITY page has (a 4.41 IOmcu's
     *         has LINK_ID_ROM_VER + 1). */
    LINK_ID_ALL            = 10,
};

/**
 * @brief What the IOmcu has fitted, as opposed to what the panel has screens
 * for.
 *
 * The menu marks derive from this bitmap, so a mark disappears when the part is
 * fitted.
 *
 * Absent is not forbidden.  A screen whose capability is missing opens and
 * runs from the model, marked SIMULATED.
 */
typedef enum {
    LINK_CAP_ESC_DRIVE   = 1u << 0, /**< a signal line out to an ESC       */
    LINK_CAP_ESC_TELEM   = 1u << 1, /**< telemetry back from one           */
    LINK_CAP_SERVO_PWM   = 1u << 2, /**< pulses out to a servo             */
    LINK_CAP_SERVO_SENSE = 1u << 3, /**< current, per output               */
    LINK_CAP_PACK_SENSE  = 1u << 4, /**< pack volts and amps               */
    LINK_CAP_RECEIVER    = 1u << 5, /**< a receiver bus decoded in PIO     */
    LINK_CAP_VIBRATION   = 1u << 6, /**< accelerometer and an index pulse  */
    LINK_CAP_CELLS       = 1u << 7, /**< a cell monitor on the balance lead*/
    LINK_CAP_PROGRAM     = 1u << 8, /**< ESC_WIRE, ESC_DATA (4.34)         */
    LINK_CAP_YGE         = 1u << 9, /**< YGE_PROG, YGE_DATA (4.42)         */
    /**
     * @brief The logic analyser image (rcbench-iomcu-la) answers: no output,
     *        no programming port, the logic analyser's pages.  Set alone;
     *        LINK_ID_HARDWARE names the board, so the panel knows which
     *        normal image goes back.
     */
    LINK_CAP_LA_IMAGE    = 1u << 10,
    LINK_CAP_SBUS_OUT    = 1u << 11, /**< S.BUS out, SBUS_CTL (4.52)         */
    LINK_CAP_BUSTEL      = 1u << 12, /**< BUSTEL_CTL, BUSTEL_DATA (4.63)     */
    LINK_CAP_RX_FRAMES   = 1u << 13, /**< RX_FRAME, RX_FRAW (4.59)           */
} link_cap_t;

#endif /* RCBENCH_LINK_PAGES_IDENTITY_H */
