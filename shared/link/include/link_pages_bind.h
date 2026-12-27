/**
 * @file
 * @brief The BIND page (0x30): takes the prepared pages BIND_CFG and BIND_OUT
 *        (0x2E, 0x2F) and their _HI halves (0x3F, 0x40) as one.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_BIND_H
#define RCBENCH_LINK_PAGES_BIND_H

/** @brief The first minor that serves BIND_CFG, BIND_OUT and BIND. */
#define LINK_MINOR_BIND 10u

/**
 * @brief The first minor whose BIND page has LINK_BD_WHY, the cause of the
 *        last refused CHAN_CFG, OUTPUTS, BIND_CFG, BIND_OUT or BIND write.
 *
 * An older minor's BIND page has 1 register and refuses a read of
 * register 1 with LINK_NACK_BAD_RANGE, so the panel reads the cause from a
 * 4.38 or later IOmcu only and shows a refusal without one otherwise.
 */
#define LINK_MINOR_BIND_WHY 38u

/**
 * @brief A binding taken whole (protocol 4.10).
 *
 * A binding is two pages of 32 registers, 16 frames, and a write to CHAN_CFG
 * or OUTPUTS is in force frame by frame: a sequence that stops part way
 * leaves the first frames of one binding and the rest of another.  BIND_CFG
 * and BIND_OUT hold a CHAN_CFG and an OUTPUTS page that are not in force.
 * They take the registers and the windows of the pages they prepare, check
 * each frame by those pages' value rules, and change no output.
 *
 * BIND has one register.  A write of LINK_BD_COMMIT carries the CRC (cyclic
 * redundancy check, out_stage_crc()) of the 64 prepared registers.  The
 * IOmcu compares it with the CRC of what it holds prepared and refuses
 * a difference with BAD_VALUE; on a match it judges the two pages by every
 * rule a CHAN_CFG and an OUTPUTS write is judged by, CHAN_CFG first, and
 * puts both in force or neither.  The register reads the CRC of what is
 * prepared.
 *
 * What is prepared starts as the pages in force at boot and is not kept in
 * flash.  CHAN_CFG and OUTPUTS stay writable, one entry a frame.
 *
 * LINK_BD_WHY (protocol 4.38) is read only: a link_bind_why_t, the cause of
 * the last write to CHAN_CFG, OUTPUTS, BIND_CFG, BIND_OUT or BIND that was
 * refused, and LINK_BW_NONE once a later CHAN_CFG, OUTPUTS or BIND write is
 * taken.  A write to it is refused with LINK_NACK_BAD_RANGE.  The _HI pages
 * count with the pages they extend.
 *
 * From protocol 4.41 BIND_CFG_HI and BIND_OUT_HI prepare CHAN_CFG_HI and
 * OUTPUTS_HI, and a write of LINK_BD_COMMIT_ALL carries the CRC of all
 * four prepared pages, 128 registers in the order BIND_CFG, BIND_OUT,
 * BIND_CFG_HI, BIND_OUT_HI (out_stage_crc_all()).  It judges and takes the
 * 16 channels and the 16 slots as one, by the same rules as COMMIT.  A
 * write of LINK_BD_COMMIT takes BIND_CFG and BIND_OUT alone, as before
 * 4.41: channels 9 to 16 and slots 9 to 16 stay as they are in force, and
 * the whole is judged.  LINK_BD_COMMIT_ALL reads the CRC of the four.
 */
enum {
    LINK_BD_COMMIT = 0, /**< write: the prepared pages' CRC; read: the same */
    LINK_BD_WHY    = 1, /**< read: a link_bind_why_t (4.38)                 */
    LINK_BD_COMMIT_ALL = 2, /**< write: the four prepared pages' CRC; read:
                                 the same (4.41)                         */
    LINK_BD_COUNT  = 3,
};
/** @brief BIND's registers before 4.41: COMMIT and WHY. */
#define LINK_BD_COUNT_V440 2u

/** @brief Why the IOmcu refused a binding write (LINK_BD_WHY). */
typedef enum {
    LINK_BW_NONE     = 0,  /**< no refusal stands                           */
    LINK_BW_VALUE    = 1,  /**< a register value outside its page's rules   */
    LINK_BW_PREPARED = 2,  /**< COMMIT's CRC is not the prepared pages'     */
    LINK_BW_ESC_WIRE = 3,  /**< the ESC_WIRE page holds an output           */
    LINK_BW_ARMED    = 4,  /**< a role, a throttle channel or a slot changes
                                while ARMED                                 */
    LINK_BW_BOARD    = 5,  /**< soldered pins: a slot off the servo outputs */
    LINK_BW_PORT     = 6,  /**< a programming port's pin, bank channel or
                                PWM slice                                   */
    LINK_BW_SUPPLY   = 7,  /**< a pin the supply's PD mini holds            */
    LINK_BW_SENSE    = 8,  /**< a pin the sensor bus holds                  */
    LINK_BW_TONE     = 9,  /**< the phase tap's pin                         */
    LINK_BW_RATE     = 10, /**< a PWM slice shared with a surface at
                                another frame rate                          */
    LINK_BW_PULSE    = 11, /**< a channel's endpoint longer than its PWM
                                slot's frame; from 4.52 also an S.BUS slot
                                with a rate other than 71 and 143, a second
                                S.BUS slot, or a throttle channel in one    */
    LINK_BW_SILICON  = 12, /**< a driver did not bind: no PIO state machine,
                                instruction memory, DMA channel or PWM slice
                                free, or the pin refused                    */
    LINK_BW_PD_UART  = 13, /**< the slots leave the supply's UART no PIO
                                block                                       */
    LINK_BW_COUNT    = 14,
} link_bind_why_t;

#endif /* RCBENCH_LINK_PAGES_BIND_H */
