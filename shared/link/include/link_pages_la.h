/**
 * @file link_pages_la.h
 * @brief The LA_CTL and LA_DATA pages (0x46, 0x47, since 4.43): the bench
 *        logic analyser (LA) on the IOmcu, its capture's state and the
 *        capture itself, a block of 62 bytes at a time.
 *
 * Included by link_pages.h.  The rules in code are shared/outputs/
 * la_page.h, the panel's side shared/outputs/la_xfer.h; docs/Link.md
 * describes the pages.  The LA image (rcbench-iomcu-la, LINK_CAP_LA_IMAGE)
 * serves both pages; the normal images refuse both with LINK_NACK_BAD_PAGE.
 * Pages without a capture source read LINK_LA_IDLE with LINK_LC_F_SOURCE
 * clear and refuse ARM with LINK_LA_REF_NO_SOURCE.
 *
 * LA_CTL, read:
 *
 *   STATE     a link_la_state_t.
 *   SEQ       the SEQ of the last command taken.
 *   REF       a link_la_ref_t: why the last command started nothing.
 *   CFG       low byte the la_err_t of the last ARM the configuration
 *             check refused (LINK_LA_REF_CONFIG), high byte the GPIO it
 *             names, 0xFF none.
 *   END       a link_la_end_t: why the capture held ended.
 *   FORMAT    a link_la_format_t: the layout LA_DATA serves.
 *   SPAN      low byte the GPIO of state bit 0, high byte the span's width.
 *   MASK      the selected pins' bits in a state, 32 bits.
 *   RATE      raw mode the sample rate, edge mode the stamp clock, Hz, 32
 *             bits.
 *   COUNT     events (edge) or samples (raw) held, 32 bits.
 *   TRIG      the event or sample of the trigger, 32 bits;
 *             LINK_LA_NO_TRIG while none fired.
 *   BYTES     the capture's length in bytes, 32 bits.
 *   CRC       CRC-32 of ZIP over those bytes, 32 bits: la_crc32() on the
 *             IOmcu, base_crc32_small() on the panel.
 *   BLOCKS    blocks of LINK_LD_BYTES the capture takes.
 *   GEN       the capture's number: 1 more for every capture started,
 *             modulo 65536, never 0 once one started.
 *   FLAGS     LINK_LC_F_*.
 *
 * Every 32-bit value is two registers, the low word first.  FORMAT to
 * BLOCKS describe the capture held while STATE is LINK_LA_DONE and are 0
 * otherwise, except FORMAT, SPAN, MASK and RATE, which hold the capture
 * that waits or runs.
 *
 * LA_CTL, write: registers 0 to 3 are one frame, a command.  ARM takes the
 * staged registers 4 to 19 when LINK_LC_W_CRC holds link_regs_crc() of them.
 * A command with SEQ one more than LINK_LC_SEQ is taken; with SEQ equal to
 * it and the same operation it is a repeat, acknowledged and not done
 * again; anything else is refused with LINK_NACK_BAD_VALUE.  A command
 * taken that starts nothing says why in REF and is acknowledged.
 *
 * LA_DATA: register 0 names the block, registers 1 to 31 hold its 62 bytes,
 * the low byte of a register first.  A write of register 0 names the next
 * block; it is refused with LINK_NACK_BUSY while no capture is held and
 * with LINK_NACK_BAD_VALUE past BLOCKS.  While no capture is held register
 * 0 reads LINK_LD_NONE and the data reads 0.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_PAGES_LA_H
#define LINK_PAGES_LA_H

/** @brief The first minor with LA_CTL and LA_DATA.  An older IOmcu refuses
 *         both with LINK_NACK_BAD_PAGE. */
#define LINK_MINOR_LA 43u

/** @brief Read registers of LA_CTL. */
enum {
    LINK_LC_STATE = 0,  /**< a link_la_state_t                           */
    LINK_LC_SEQ,        /**< the SEQ of the last command taken           */
    LINK_LC_REF,        /**< a link_la_ref_t of the last command         */
    LINK_LC_CFG,        /**< low byte la_err_t, high byte its GPIO        */
    LINK_LC_END,        /**< a link_la_end_t                             */
    LINK_LC_FORMAT,     /**< a link_la_format_t                          */
    LINK_LC_SPAN,       /**< low byte the base GPIO, high byte the width */
    LINK_LC_MASK_LO,    /**< the selected pins' bits, low word           */
    LINK_LC_MASK_HI,    /**< high word                                   */
    LINK_LC_RATE_LO,    /**< samples or stamps a second, low word        */
    LINK_LC_RATE_HI,    /**< high word                                   */
    LINK_LC_COUNT_LO,   /**< events or samples held, low word            */
    LINK_LC_COUNT_HI,   /**< high word                                   */
    LINK_LC_TRIG_LO,    /**< the trigger's event or sample, low word     */
    LINK_LC_TRIG_HI,    /**< high word                                   */
    LINK_LC_BYTES_LO,   /**< the capture's length in bytes, low word     */
    LINK_LC_BYTES_HI,   /**< high word                                   */
    LINK_LC_CRC_LO,     /**< CRC-32 of the capture, low */
    LINK_LC_CRC_HI,     /**< high word                                   */
    LINK_LC_BLOCKS,     /**< blocks of LINK_LD_BYTES                     */
    LINK_LC_GEN,        /**< the capture's number                        */
    LINK_LC_FLAGS,      /**< LINK_LC_F_*                                 */
    LINK_LC_COUNT       /**< registers                                   */
};

/** @brief Write registers of LA_CTL.  0 to 3 are one frame, a command. */
enum {
    LINK_LC_W_CMD = 0,   /**< a link_la_op_t                             */
    LINK_LC_W_SEQ,       /**< LINK_LC_SEQ + 1 modulo 65536               */
    LINK_LC_W_CRC,       /**< ARM: link_regs_crc() of registers 4 to 19   */
    LINK_LC_W_ZERO,      /**< 0                                          */
    LINK_LC_W_PINS01,    /**< staged: GPIO of pin 0 low byte, pin 1 high
                              byte; 0xFF none                            */
    LINK_LC_W_PINS23,    /**< staged: pins 2 and 3 the same way          */
    LINK_LC_W_MODE,      /**< staged: low byte la_mode_t, high byte
                              la_pull_t                                  */
    LINK_LC_W_RATE_LO,   /**< staged: raw rate asked for, Hz, low word   */
    LINK_LC_W_RATE_HI,   /**< staged: high word                          */
    LINK_LC_W_TRIG,      /**< staged: low byte la_trig_kind_t, high byte
                              its GPIO                                   */
    LINK_LC_W_LEVEL,     /**< staged: low byte the level, high byte the
                              share before the trigger in percent        */
    LINK_LC_W_TIMEOUT_LO, /**< staged: the timeout, ms, low word         */
    LINK_LC_W_TIMEOUT_HI, /**< staged: high word                         */
    LINK_LC_W_BAUD_LO,   /**< staged: the UART trigger's baud, low word  */
    LINK_LC_W_BAUD_HI,   /**< staged: high word                          */
    LINK_LC_W_PAT_LEN,   /**< staged: bytes of the pattern, 0 to 8       */
    LINK_LC_W_PAT0,      /**< staged: pattern bytes 0 and 1, the first in
                              the low byte; 4 registers to byte 7        */
    LINK_LC_W_COUNT = LINK_LC_W_PAT0 + 4 /**< registers that take a write */
};

/** @brief The first staged register. */
#define LINK_LC_W_STAGED0 4u
/** @brief Staged registers, which LINK_LC_W_CRC covers. */
#define LINK_LC_W_STAGED 16u
/** @brief Registers a command frame has. */
#define LINK_LC_W_CMD_FRAME 4u

/** @brief LINK_LC_TRIG while no trigger fired. */
#define LINK_LA_NO_TRIG 0xFFFFFFFFu

/** @brief Registers of LA_DATA. */
enum {
    LINK_LD_BLOCK = 0,  /**< read and write: which block follows */
    LINK_LD_DATA  = 1,  /**< the block's bytes start here        */
    LINK_LD_COUNT = 32  /**< registers                           */
};
/** @brief Bytes a block of LA_DATA holds. */
#define LINK_LD_BYTES ((LINK_LD_COUNT - LINK_LD_DATA) * 2u)
/** @brief LINK_LD_BLOCK while no capture is held. */
#define LINK_LD_NONE 0xFFFFu
/** @brief The longest capture the pages carry: 65,535 blocks of 62 bytes. */
#define LINK_LA_BYTES_MAX (0xFFFFu * LINK_LD_BYTES)

/** @brief Where the LA is. */
typedef enum {
    LINK_LA_IDLE = 0,  /**< no capture held or running              */
    LINK_LA_WAIT,      /**< a capture runs and waits for its trigger */
    LINK_LA_RUN,       /**< the trigger fired; the capture records   */
    LINK_LA_DONE,      /**< a capture ended and is held              */
    LINK_LA_STATE_COUNT /**< states                                  */
} link_la_state_t;

/** @brief What a command asks. */
typedef enum {
    LINK_LA_OP_NONE = 0, /**< never written                          */
    LINK_LA_OP_ARM,      /**< start a capture with the staged request */
    LINK_LA_OP_STOP,     /**< end the capture that runs; keep its data */
    LINK_LA_OP_CLEAR,    /**< drop the capture held                   */
    LINK_LA_OP_COUNT     /**< operations                              */
} link_la_op_t;

/** @brief Why a command started nothing. */
typedef enum {
    LINK_LA_REF_NONE = 0,  /**< it started, or there was nothing to do  */
    LINK_LA_REF_ARMED,     /**< ARM: the bank is ARMED or asked to arm  */
    LINK_LA_REF_UPDATE,    /**< ARM: a firmware update holds the bench  */
    LINK_LA_REF_NO_SOURCE, /**< this build has no capture source        */
    LINK_LA_REF_RUNNING,   /**< ARM or CLEAR while a capture runs       */
    LINK_LA_REF_STAGED,    /**< ARM: the staged registers do not have
                                the CRC                                 */
    LINK_LA_REF_RANGE,     /**< ARM: a staged value out of range        */
    LINK_LA_REF_CONFIG,    /**< ARM: the configuration check refused;
                                LINK_LC_CFG says what                   */
    LINK_LA_REF_NO_ROOM,   /**< ARM: no PIO block, state machine or DMA
                                channel free                            */
} link_la_ref_t;

/** @brief Why the capture held ended. */
typedef enum {
    LINK_LA_END_NONE = 0, /**< none ended                              */
    LINK_LA_END_FULL,     /**< the buffer filled                       */
    LINK_LA_END_STOP,     /**< STOP, or `la stop`                      */
    LINK_LA_END_ARMED,    /**< the bank switched to ARMED              */
    LINK_LA_END_TIMEOUT,  /**< the timeout ran out                     */
    LINK_LA_END_PIN,      /**< a pin was found driving: another owner  */
} link_la_end_t;

/** @brief The layout LA_DATA serves (protocols/la/include/la_fmt.h), with
 *         event or sample 0 at offset 0 and a capacity of COUNT. */
typedef enum {
    LINK_LA_FMT_NONE = 0, /**< no capture                                  */
    LINK_LA_FMT_EDGE,     /**< edge layout, 5 bytes an event                */
    LINK_LA_FMT_WIDE,     /**< wide edge layout, 8 bytes an event           */
    LINK_LA_FMT_RAW4,     /**< raw, 4 bits a sample                         */
    LINK_LA_FMT_RAW8,     /**< raw, 1 byte a sample                         */
    LINK_LA_FMT_COUNT     /**< formats                                      */
} link_la_format_t;

/** @name Bits of LINK_LC_FLAGS. */
/** @{ */
#define LINK_LC_F_SOURCE   (1u << 0) /**< this build has a capture source  */
#define LINK_LC_F_OVERFLOW (1u << 1) /**< the capture dropped a state: its
                                          FIFO was full                    */
#define LINK_LC_F_WATCHED  (1u << 2) /**< a selected pin is one the bench
                                          holds: watched, not driven       */
/** @} */

#endif /* LINK_PAGES_LA_H */
