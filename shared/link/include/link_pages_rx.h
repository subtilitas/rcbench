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

/** @brief The first minor with RX_PASS.  An older IOmcu refuses the page with
 *         LINK_NACK_BAD_PAGE. */
#define LINK_MINOR_RX_PASS 55u

/** @brief The first minor with the S.BUS scale: RX_PASS ENABLE bits 1 to 2
 *         and SBUS_CTL FLAGS bits 2 to 3.  An IOmcu before it refuses a
 *         scale bit with LINK_NACK_BAD_VALUE and reads S.BUS in the FUTABA
 *         scale. */
#define LINK_MINOR_SBUS_SCALE 56u

/** @brief The first minor that takes RX_CTL bus LINK_RX_BUS_PPM.  An IOmcu
 *         before it refuses the bus with LINK_RX_REF_BUS; the panel sends the
 *         number to an IOmcu of this minor or later only (rx_link.c). */
#define LINK_MINOR_RX_PPM 57u

/** @brief The first minor whose RX_PASS decodes bus LINK_RX_BUS_PPM: ENABLE 1
 *         with RX_CTL open on bus 7 is taken.  An IOmcu before it refuses
 *         that ENABLE with LINK_NACK_BAD_VALUE; the panel asks an IOmcu of
 *         this minor or later only (rx_pass_link.c). */
#define LINK_MINOR_RX_PASS_PPM 58u

/** @brief The first minor with RX_FRAME, RX_FRAW and LINK_RX_BUS_FRAMES.  An
 *         older IOmcu refuses the pages with LINK_NACK_BAD_PAGE and the bit
 *         with LINK_RX_REF_BUS.  An IOmcu that serves them reports
 *         LINK_CAP_RX_FRAMES: the SENSE_TRACE debug image speaks this minor
 *         without them. */
#define LINK_MINOR_RX_FRAMES 59u

/** @brief The first minor whose RX_PASS decodes CRSF: ENABLE 1 with RX_CTL
 *         open on bus 3 is taken.  An IOmcu before it refuses that ENABLE with
 *         LINK_NACK_BAD_VALUE; the panel asks an IOmcu of this minor or later
 *         only (rx_pass_link.c). */
#define LINK_MINOR_RX_PASS_CRSF 60u

/** @brief Bit 8 of RX_CTL's write register BUS (since 4.59), with the bus SUMD
 *         or CRSF in the low byte: the IOmcu decodes the frames, RX_FRAME and
 *         RX_FRAW hold the newest, and no block is stored for RX_DATA.  With
 *         another bus the command is refused with LINK_RX_REF_BUS.  RX_CTL
 *         reads BUS without the bit and says LINK_RC_F_FRAMES. */
#define LINK_RX_BUS_FRAMES 0x0100u

/** @brief RX_CTL's bus number of the PPM (pulse-position modulation) sum
 *         signal, the first bus that is not a UART: the line carries the
 *         pin's edges, 2 bytes each, low byte first (rxu_edge.h), and a
 *         record holds whole edges, an even number of bytes.  PARITY, FRAMING
 *         and ERR_PPM read 0 on it.  RXU_BUS_PPM has the same value. */
#define LINK_RX_BUS_PPM 7u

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
    LINK_RC_W_BUS,       /**< OPEN, REFORMAT: the bus, an rxu_bus_t, 0 to 6;
                              7 (LINK_RX_BUS_PPM) from 4.57; plus
                              LINK_RX_BUS_FRAMES from 4.59; else 0            */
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
    LINK_RC_F_FRAMES  = 1u << 2, /**< the line was opened with
                                      LINK_RX_BUS_FRAMES (4.59)            */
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

/**
 * @brief The RX_PASS page (0x4B, since 4.55): a bus receiver's channels on the
 *        PWM outputs.
 *
 * The IOmcu decodes the bytes of the line RX_CTL holds (S.BUS, SUMD, PPM since
 * 4.58 and CRSF since 4.60) and
 * commands the bank's channels from the receiver's channels, in the pass that
 * takes the bytes.  Registers 0 to 8 are read only
 * (LINK_NACK_READ_ONLY).  A write window lies inside registers 9 to 25: ENABLE
 * and MAP, alone or together; it is taken whole or not at all.  docs/LinkRx.md
 * holds the rules; shared/outputs/rx_pass.h is the code.
 */
enum {
    LINK_RP_STATE = 0,   /**< a link_rxp_state_t                             */
    LINK_RP_FLAGS,       /**< LINK_RP_F_*                                    */
    LINK_RP_BUS,         /**< the bus decoded, an rxu_bus_t; 0xFF when off   */
    LINK_RP_FRAMES,      /**< good frames since ENABLE, modulo 65536         */
    LINK_RP_BAD,         /**< frames dropped for a CRC, a footer, a parity or
                              framing error or a loss since ENABLE; on PPM
                              also for a glitch, a missed edge, a slot out of
                              range or a channel count the lock does not
                              hold; stops at 65535                           */
    LINK_RP_AGE_MS,      /**< ms since the last good frame; 65535 for none or
                              65535 or more                                  */
    LINK_RP_NCH,         /**< channels in the newest good frame, 0 for none  */
    LINK_RP_FED,         /**< bit k: bank channel k is mapped (MAP not 0)    */
    LINK_RP_PULSING,     /**< bit k: bank channel k is mapped and carries the
                              receiver's value (not muted)                   */
    LINK_RP_ENABLE,      /**< LINK_RP_EN_ON while the pass-through runs, with
                              the S.BUS scale in LINK_RP_EN_SCALE (since
                              4.56); read as written; written               */
    LINK_RP_MAP,         /**< 16 registers, one per bank channel 1 to 16:
                              LINK_RP_MAP_CH, plus LINK_RP_MAP_REVERSE;
                              written                                        */
    LINK_RP_COUNT = LINK_RP_MAP + 16 /**< registers                         */
};

/** @brief ENABLE bit 0: the pass-through runs. */
#define LINK_RP_EN_ON 0x0001u
/** @brief ENABLE bits 1 to 2 (since 4.56): the S.BUS scale, an sbus_scale_t
 *         (protocols/sbus), 0 to 2.  Refused with LINK_NACK_BAD_VALUE: 3, a
 *         scale with ON clear, and a scale other than 0 with a bus other
 *         than S.BUS. */
#define LINK_RP_EN_SCALE 0x0006u
/** @brief Where the scale sits in ENABLE. */
#define LINK_RP_EN_SCALE_SHIFT 1u

/** @brief Bank channels MAP covers. */
#define LINK_RP_CHANNELS 16u
/** @brief A MAP register: the receiver channel, 1 to 16; 0 leaves the bank
 *         channel to the bench. */
#define LINK_RP_MAP_CH 0x00FFu
/** @brief A MAP register: the value is 1000 minus the command. */
#define LINK_RP_MAP_REVERSE 0x0100u

/** @brief The state of the pass-through. */
typedef enum {
    LINK_RXP_OFF = 0,    /**< not enabled                                    */
    LINK_RXP_WAIT,       /**< enabled, fewer than 3 good frames: no pulse    */
    LINK_RXP_LIVE,       /**< the mapped outputs follow the frame            */
    LINK_RXP_HOLD,       /**< a frame was lost or dropped: the last value    */
    LINK_RXP_FAILSAFE,   /**< the receiver sends its failsafe: no pulse      */
    LINK_RXP_SILENT,     /**< no good frame within the bus's timeout: no pulse */
    LINK_RXP_STATE_COUNT /**< states                                         */
} link_rxp_state_t;

/** @brief FLAGS of RX_PASS. */
enum {
    LINK_RP_F_MISSING = 1u << 0, /**< a mapped channel is not in the frame  */
    LINK_RP_F_DROPPED = 1u << 1, /**< a mapped channel went back to the bench
                                      because its channel became a throttle
                                      or a DShot or PPM output             */
    LINK_RP_F_CUT     = 1u << 2, /**< the line stopped (STOP, ABORT, CLOSE, a
                                      lost link): ENABLE went to 0         */
    LINK_RP_F_BUS     = 1u << 3, /**< the line's configuration changed (OPEN,
                                      CLOSE or REFORMAT of RX_CTL): ENABLE
                                      went to 0, and the decoder of the old
                                      bus is gone; ON asks again          */
};

/**
 * @brief The RX_FRAME page (0x4E, since 4.59): the newest frame of a line
 *        opened with LINK_RX_BUS_FRAMES, and the decoder's counters.
 *
 * Read only.  A read that starts at register 0 latches the frame, its bytes,
 * its flags and the counters; every other register of RX_FRAME and all of
 * RX_FRAW read from that latch until the next such read.  While the line is
 * free or carries records, BUS_NCH reads 0x00FF, the two ages 65535 and the
 * rest 0.  docs/LinkRx.md holds the rules; shared/outputs/rx_frame_page.h is
 * the code.
 */
enum {
    LINK_RF_FRAMES_LO = 0, /**< channel frames decoded since the line opened,
                                low word                                     */
    LINK_RF_FRAMES_HI,     /**< high word; the 32-bit count wraps            */
    LINK_RF_FLAGS,         /**< LINK_RF_F_*                                  */
    LINK_RF_BUS_NCH,       /**< low byte the bus, 0xFF none; high byte the
                                channels the frame carries, 0 to 32          */
    LINK_RF_RAW_LEN,       /**< bytes of the newest frame, 0 to 72           */
    LINK_RF_AGE_MS,        /**< ms since the newest frame; 65535 for none or
                                65535 or more                                */
    LINK_RF_RESYNC,        /**< bytes dropped looking for a frame start;
                                stops at 65535                               */
    LINK_RF_BAD,           /**< whole frames with a wrong CRC; stops at 65535 */
    LINK_RF_CUT,           /**< bytes with a parity or framing error and
                                losses, each ends the frame in progress;
                                stops at 65535                               */
    LINK_RF_RSSI,          /**< the link report's RSSI, dBm, signed          */
    LINK_RF_LQ_SNR,        /**< low byte its link quality, %; high byte its
                                SNR, dB, signed                              */
    LINK_RF_LINK_AGE_MS,   /**< ms since the link report; 65535 for none or
                                65535 or more                                */
    LINK_RF_US,            /**< 16 registers, channels 1 to 16, us; 0 for a
                                channel the frame lacks                      */
    LINK_RF_RAW_TAIL = LINK_RF_US + 16, /**< 4 registers, bytes 64 to 71 of
                                the newest frame, low byte first             */
    LINK_RF_COUNT = LINK_RF_RAW_TAIL + 4 /**< registers                      */
};

/** @brief Channels RX_FRAME holds. */
#define LINK_RF_CHANNELS 16u

/** @brief FLAGS of RX_FRAME. */
enum {
    LINK_RF_F_ON         = 1u << 0, /**< the line listens and its frames are
                                         decoded; a stop clears it          */
    LINK_RF_F_HAVE       = 1u << 1, /**< a frame came since the line opened */
    LINK_RF_F_FAILSAFE   = 1u << 2, /**< it carries the failsafe flag       */
    LINK_RF_F_FRAME_LOST = 1u << 3, /**< it carries the frame-lost flag     */
    LINK_RF_F_LINK       = 1u << 4, /**< a link report came since the line
                                         opened                             */
};

/** @brief Registers of RX_FRAW (0x4F, since 4.59), read only: bytes 0 to 63
 *         of the frame RX_FRAME latched, low byte first; 0 past its end. */
#define LINK_RFW_COUNT 32u
/** @brief Bytes RX_FRAW holds. */
#define LINK_RFW_BYTES 64u
/** @brief Bytes of a frame the two pages hold: RX_FRAW's and RAW_TAIL's. */
#define LINK_RF_RAW_BYTES 72u

#endif /* LINK_PAGES_RX_H */
