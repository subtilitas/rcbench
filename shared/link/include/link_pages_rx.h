/**
 * @file link_pages_rx.h
 * @brief The RX_CTL and RX_DATA pages (0x48, 0x49, since 4.51): a receiver's
 *        signal wire on a programming port, received as bytes, and the bytes
 *        carried to the panel in blocks of 62 bytes.
 *
 * Included by link_pages.h.  docs/LinkRx.md holds the rules; the rules in
 * code are shared/outputs/rx_port.h and protocols/rxuart.  An IOmcu that
 * serves them reports LINK_CAP_RECEIVER.
 *
 * RX_CTL, read: see the LINK_RC_* registers.  Registers 8 and 9 are one
 * 32-bit count, the low word first; the other counts stop at 65535.
 *
 * RX_CTL, write: registers 0 to 3 are one frame, a command: CMD, SEQ, and for
 * OPEN the programming port and the bus.  A command with SEQ one more than
 * LINK_RC_SEQ is taken; the frame last taken, sent again, is acknowledged and
 * done once; any other SEQ is refused with LINK_NACK_BAD_VALUE.  A command
 * that is taken and starts nothing says why in RESULT's high byte and is
 * acknowledged.  Register 4 is a single write: the SEQ of the block the panel
 * has read, which releases it.
 *
 * RX_DATA is read only: register 0 is the sequence number of the oldest block
 * that has not been acknowledged, registers 1 to 31 its 62 bytes, the low byte
 * of a register first.  A read consumes nothing.  With no block waiting
 * register 0 reads 0 and the bytes read 0.  The layout of the bytes is
 * protocols/rxuart/include/rxu_block.h.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_PAGES_RX_H
#define LINK_PAGES_RX_H

/** @brief The first minor with RX_CTL and RX_DATA.  An older IOmcu refuses
 *         both with LINK_NACK_BAD_PAGE and does not report
 *         LINK_CAP_RECEIVER. */
#define LINK_MINOR_RX 51u

/** @brief The first minor with the operation REFORMAT.  An older IOmcu
 *         refuses the command with LINK_NACK_BAD_VALUE; the panel then closes
 *         and opens the line to change its bus. */
#define LINK_MINOR_RX_REFORMAT 54u

/** @brief Read registers of RX_CTL. */
enum {
    LINK_RC_STATE = 0,   /**< a link_rx_state_t                              */
    LINK_RC_SEQ,         /**< the last SEQ taken                             */
    LINK_RC_OP,          /**< the last operation, a link_rx_op_t             */
    LINK_RC_RESULT,      /**< low byte link_rx_result_t of that operation,
                              high byte link_rx_ref_t of the last command    */
    LINK_RC_FLAGS,       /**< LINK_RC_F_*                                    */
    LINK_RC_LINE,        /**< low byte link_rx_line_t, high byte the GPIO,
                              0xFF while the page holds no pin               */
    LINK_RC_PORT,        /**< the programming port held; 0xFF when free      */
    LINK_RC_BUS,         /**< the bus opened (an rxu_bus_t); 0xFF when free  */
    LINK_RC_BYTES_LO,    /**< bytes received since OPEN, low word            */
    LINK_RC_BYTES_HI,    /**< high word                                      */
    LINK_RC_BURSTS,      /**< bursts started since OPEN                      */
    LINK_RC_BLOCKS,      /**< blocks sealed since OPEN                       */
    LINK_RC_PARITY,      /**< bytes with a parity error since OPEN           */
    LINK_RC_FRAMING,     /**< bytes with a low stop bit since OPEN           */
    LINK_RC_LOST,        /**< losses on the line since OPEN: a ring filled
                              ahead of the reader, a stalled FIFO, a DMA
                              error                                          */
    LINK_RC_DROPPED,     /**< records not stored for a full queue            */
    LINK_RC_STALE_ACKS,  /**< acknowledgements of no block waiting           */
    LINK_RC_T_MS,        /**< ms in this state; stops at 65535               */
    LINK_RC_ERR_PPM,     /**< the line's bit time error, ppm                 */
    LINK_RC_COUNT        /**< registers                                      */
};

/** @brief Write registers of RX_CTL.  0 to 3 are one frame, a command. */
enum {
    LINK_RC_W_CMD = 0,   /**< a link_rx_op_t                                 */
    LINK_RC_W_SEQ,       /**< LINK_RC_SEQ + 1 modulo 65536                   */
    LINK_RC_W_PORT,      /**< OPEN: the programming port, 0 to 3; else 0     */
    LINK_RC_W_BUS,       /**< OPEN: the bus, an rxu_bus_t; else 0            */
    LINK_RC_W_ACK,       /**< the sequence number of the block read          */
    LINK_RC_W_COUNT      /**< registers that take a write                    */
};

/** @brief Registers a command frame has. */
#define LINK_RC_W_CMD_FRAME 4u

/** @brief Registers of RX_DATA: the sequence number and the bytes. */
enum {
    LINK_RD_SEQ = 0,     /**< the oldest block waiting; 0 when none          */
    LINK_RD_DATA = 1,    /**< the block's bytes start here                   */
    LINK_RD_COUNT = 32   /**< registers                                      */
};
/** @brief Bytes a block of RX_DATA holds. */
#define LINK_RD_BYTES ((LINK_RD_COUNT - LINK_RD_DATA) * 2u)

/** @brief FLAGS of RX_CTL. */
enum {
    LINK_RC_F_STOPPED = 1u << 0, /**< a stop, an ABORT or a lost link parked
                                      the line; CLOSE ends it              */
    LINK_RC_F_READY   = 1u << 1, /**< a block waits for its acknowledgement  */
};

/** @brief Where the page is. */
typedef enum {
    LINK_RX_FREE = 0,    /**< the port is its own                            */
    LINK_RX_RUN,         /**< the pin is the page's and the line listens     */
    LINK_RX_STOPPED,     /**< the pin is the page's, the line parked         */
    LINK_RX_NOT_BACK,    /**< the port did not take the pin back; CLOSE tries
                              again                                          */
    LINK_RX_STATE_COUNT  /**< states                                         */
} link_rx_state_t;

/** @brief What a command asks. */
typedef enum {
    LINK_RX_OP_NONE = 0, /**< never written                                  */
    LINK_RX_OP_OPEN,     /**< take the port's pin and listen on it           */
    LINK_RX_OP_CLOSE,    /**< give the pin back                              */
    LINK_RX_OP_ABORT,    /**< park the line at once; the page stays held     */
    LINK_RX_OP_STOP,     /**< as ABORT, and the page says STOPPED            */
    LINK_RX_OP_REFORMAT, /**< (4.54) the held port's line takes another
                              bus's baud, character format and input level
                              and listens: the pin stays the page's and the
                              port's PWM stays off; the frame names the port
                              held and the new bus                           */
    LINK_RX_OP_COUNT     /**< operations                                     */
} link_rx_op_t;

/** @brief What became of the last operation. */
typedef enum {
    LINK_RX_RESULT_NONE = 0, /**< none since the start                       */
    LINK_RX_RESULT_DONE,     /**< it ended as asked                          */
    LINK_RX_RESULT_NO_LINE,  /**< OPEN: no state machine, program space,
                                  DMA (direct memory access) channel or
                                  divider; the pin went back                 */
    LINK_RX_RESULT_CUT,      /**< ABORT, STOP, a lost link or a stop edge
                                  parked the line                            */
    LINK_RX_RESULT_NOT_BACK  /**< CLOSE: the port did not take the pin back  */
} link_rx_result_t;

/** @brief Why a command started nothing. */
typedef enum {
    LINK_RX_REF_NONE = 0,    /**< it started                                 */
    LINK_RX_REF_BUSY,        /**< the page is held                           */
    LINK_RX_REF_TARGET,      /**< no such port                               */
    LINK_RX_REF_HELD,        /**< KST, HITEC, ESC_WIRE, YGE_PROG or a
                                  firmware update has the bench; or the
                                  rail refuses the port                      */
    LINK_RX_REF_UNSAFE,      /**< the heartbeat is not trusted, or the link
                                  is silent                                  */
    LINK_RX_REF_NOT_OPEN,    /**< CLOSE with the page free                   */
    LINK_RX_REF_NO_PIN,      /**< the port has no pin to hand over           */
    LINK_RX_REF_BUS          /**< no such bus                                */
} link_rx_ref_t;

/** @brief What the line does. */
typedef enum {
    LINK_RX_LINE_PARK = 0,   /**< an input with its pull-down, not read      */
    LINK_RX_LINE_LISTEN      /**< receiving                                  */
} link_rx_line_t;

#endif /* LINK_PAGES_RX_H */
