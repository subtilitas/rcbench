/**
 * @file
 * @brief The HITEC page (0x34): raw transactions of the Hitec servo wire.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_HITEC_H
#define RCBENCH_LINK_PAGES_HITEC_H

#include <stdint.h>

/**
 * @brief The first minor that serves HITEC.
 *
 * An older minor refuses it with LINK_NACK_BAD_PAGE, and its KST page knows no
 * other holder of the programming port.
 */
#define LINK_MINOR_HITEC 23u

/**
 * @brief The first minor whose HITEC page takes LINK_HT_W_RX_MODE.
 *
 * Minor 23 refuses the write with LINK_NACK_READ_ONLY and receives with the
 * pull-up.
 */
#define LINK_MINOR_HITEC_RX 24u

/**
 * @brief The first minor whose HITEC page holds SUPPLY for its whole session:
 * LINK_SP_PORT is set from the OPEN that takes a port to the CLOSE that gives
 * it back, a stopped port included.
 *
 * An older minor holds SUPPLY from a POWER's OFF to the end of its listen
 * only, and takes the panel's set points between two POWERs.
 */
#define LINK_MINOR_HITEC_HOLD 29u

/**
 * @brief The first minor whose HITEC page takes LINK_HITEC_DEC_ENTRY: a
 * POWER or LISTEN of a classic line that receives 2 bytes and answers the
 * first takes both `+` of the classic entry in one transaction, and the page
 * checks their spacing (hitec_entry_decode()).
 *
 * The entry then needs no second LISTEN from the panel, so its timing does
 * not depend on the link's round trip: the classic entry runs on a servo
 * node port through the page tunnel.  An older minor refuses DECODE bit 2
 * with LINK_HITEC_REF_RANGE; the panel sends it to a 4.47 or later IOmcu
 * only and runs the entry with 2 transactions otherwise.
 */
#define LINK_MINOR_HITEC_ENTRY 47u

/**
 * @brief The HITEC page (0x34, since 4.23): raw transactions of the Hitec servo
 * wire (protocols/hitec) on a programming port.
 *
 * The page holds no Hitec session: the panel, or a bench console, writes one
 * transaction at a time and reads what came back.  shared/outputs/hitec_port.h
 * holds the rules.
 *
 * A read and a write see different registers.  A read gives the 32
 * registers LINK_HT_*: 16 fixed ones and 16 that LINK_HT_W_VIEW selects.
 * A write takes LINK_HT_W_*: the command in registers 0 to 3, one frame
 * taken whole or not at all, and the staged registers 4 to 21, written in
 * any windows before the command that names their CRC (cyclic redundancy
 * check, link_regs_crc()).  Nothing is kept in flash.
 *
 * From 4.29 (LINK_MINOR_HITEC_HOLD) a held port holds SUPPLY as well, from
 * its OPEN to its CLOSE: SUPPLY sets LINK_SP_PORT and takes an OFF of the
 * panel's and no other change of OUTPUT, SET_MV or SET_MA.  From 4.31
 * (LINK_MINOR_PORT_CUT) the writer marks the steps of a write that more
 * steps follow (LINK_HT_W_CMD_MORE), and SUPPLY holds the panel's OFF back
 * from the module until the write ends.
 */
enum {
    LINK_HT_STATE  = 0,  /**< bits 0-2 link_hitec_state_t, bits 3-11 the
                              LINK_HT_F_* flags, bits 12-15 the port */
    LINK_HT_SEQ    = 1,  /**< the SEQ of the last command taken; 0 at start */
    LINK_HT_OP     = 2,  /**< bits 12-15 the last operation started
                              (link_hitec_op_t), bits 0-11 the transactions
                              started since the port was taken, held at
                              4095 */
    LINK_HT_RESULT = 3,  /**< low byte link_hitec_result_t of that
                              operation, high byte why the last command
                              taken started nothing
                              (link_hitec_refusal_t; 0: it started) */
    LINK_HT_CAP    = 4,  /**< the last capture: bits 0-4 the bytes held,
                              bits 8-11 LINK_HT_CAP_*, bits 12-14 the
                              decoder (link_hitec_dec_t) */
    LINK_HT_DEC    = 5,  /**< low byte the decoder's hitec_rx_t, high byte
                              the reply's id (D series) */
    LINK_HT_VALUE  = 6,  /**< the decoded value */
    LINK_HT_VIEW   = 7,  /**< what registers 16 to 31 show
                              (link_hitec_view_t) */
    LINK_HT_BYTES  = 8,  /**< 8 registers: byte 2 k of the capture in the
                              low byte of register 8 + k, 2 k + 1 in the
                              high byte; 0 past the bytes held */
    LINK_HT_DATA   = 16, /**< 16 registers, as LINK_HT_W_VIEW selects */
    LINK_HT_COUNT  = 32,
};

/** @brief What registers 16 to 31 show. */
typedef enum {
    /**
     * @brief The start bits of bytes 0 to 7, ns from the receiver's start, 32
     * bits each, low half first; 0 past the bytes held.
     */
    LINK_HITEC_VIEW_TIMES_LO = 0,
    /** @brief Bytes 8 to 15, the same way. */
    LINK_HITEC_VIEW_TIMES_HI = 1,
    /** @brief The run: LINK_HT_I_*. */
    LINK_HITEC_VIEW_RUN = 2,
    LINK_HITEC_VIEW_COUNT
} link_hitec_view_t;

/** @brief Registers 16 and up in LINK_HITEC_VIEW_RUN. */
enum {
    LINK_HT_I_DELAY_LO = 16, /**< the decoder's delay_ns, low half */
    LINK_HT_I_DELAY_HI = 17, /**< its high half */
    LINK_HT_I_LEAD_LO  = 18, /**< lead's first edge to the release, ns */
    LINK_HT_I_LEAD_HI  = 19, /**< its high half */
    LINK_HT_I_T_LO     = 20, /**< start to the capture, us */
    LINK_HT_I_T_HI     = 21, /**< its high half */
    LINK_HT_I_SPAN_LO  = 22, /**< the longest the run could take, us */
    LINK_HT_I_SPAN_HI  = 23, /**< its high half */
    LINK_HT_I_BIT_NS   = 24, /**< the bit time of the open line, ns; 0
                                  while none is open */
    LINK_HT_I_LINE     = 25, /**< the open line, as LINK_HT_W_LINE, and
                                  LINK_HT_LINE_PRECHARGE */
    LINK_HT_I_PIN      = 26, /**< the port's pin, 0xFFFF while none */
    LINK_HT_I_WINDOW_LO = 27, /**< the window the capture asked, us */
    LINK_HT_I_WINDOW_HI = 28, /**< its high half */
    LINK_HT_I_FRAMING  = 29, /**< bit k: byte k's stop bit was sampled at
                                  the start level */
};

/** @brief What a write of the page takes. */
enum {
    LINK_HT_W_CMD  = 0,  /**< bits 0-3 link_hitec_op_t, bit 4
                              LINK_HT_W_CMD_MORE (4.31), bits 8-11 the
                              programming port; every other bit 0 */
    LINK_HT_W_SEQ  = 1,  /**< LINK_HT_SEQ + 1 modulo 65536 */
    LINK_HT_W_KEY  = 2,  /**< LINK_HITEC_WRITE_KEY for an operation that
                              puts a byte on the wire, else 0 */
    LINK_HT_W_CRC  = 3,  /**< link_regs_crc() of the LINK_HT_W_STAGED
                              registers from LINK_HT_W_LINE, for every
                              operation but ABORT, CLOSE and CLEAR */
    LINK_HT_W_LINE = 4,  /**< bit 0 the family (hitec_family_t), bit 4 the
                              drive (hitec_drive_t): OPEN */
    LINK_HT_W_NTX  = 5,  /**< low byte the bytes to send, 1 to 8; high
                              byte the idle bit times between two, 0 to 6:
                              SEND */
    LINK_HT_W_TX   = 6,  /**< 4 registers: byte 2 k in the low byte of
                              register 6 + k, 2 k + 1 in the high byte */
    LINK_HT_W_LEAD_LO   = 10, /**< SEND: the lead, us, 0 to 4 000 000 */
    LINK_HT_W_LEAD_HI   = 11, /**< its high half */
    LINK_HT_W_WINDOW_LO = 12, /**< SEND, LISTEN, POWER: the window, us */
    LINK_HT_W_WINDOW_HI = 13, /**< its high half */
    LINK_HT_W_RX   = 14, /**< low byte the bytes to receive, 0 to 16; bit 8
                              answer the first byte (LISTEN, POWER) */
    LINK_HT_W_ANSWER = 15, /**< low byte the answer; bit 8 the level of a
                                LEVEL */
    LINK_HT_W_LEVEL_LO = 16, /**< LEVEL: how long, us, 1 to 4 000 000 */
    LINK_HT_W_LEVEL_HI = 17, /**< its high half */
    LINK_HT_W_DECODE = 18,   /**< bits 0-2 link_hitec_dec_t (bit 2 from
                                  4.47), bits 8-15 its
                                  argument: the classic command whose reply
                                  is expected, the D series register read,
                                  or the byte a listen or an entry wants */
    LINK_HT_W_SUPPLY_MV = 19, /**< POWER: the supply voltage, mV,
                                   LINK_HITEC_SUPPLY_MIN_MV to
                                   LINK_HITEC_SUPPLY_MAX_MV */
    LINK_HT_W_SUPPLY_MA = 20, /**< POWER: its current limit, mA, 1 to the
                                   PD mini's 3000 */
    LINK_HT_W_OFF_MS = 21,    /**< POWER: how long the supply stays off,
                                   ms, 0 to LINK_HITEC_OFF_MS_MAX */
    LINK_HT_W_VIEW = 22,      /**< what LINK_HT_DATA shows
                                   (link_hitec_view_t).  Not staged: in
                                   force when written */
    LINK_HT_W_RX_MODE = 23,   /**< (4.24) how a D series line receives
                                   (link_hitec_rx_t), for every OPEN from
                                   the next on; a classic OPEN ignores it.
                                   Not staged; LINK_HITEC_RX_PULL_UP at
                                   start */
    LINK_HT_W_COUNT = 24,
};

/** @brief LINK_HT_W_RX_MODE. */
typedef enum {
    /**
     * @brief Released for the answer; a pull-up on the board lifts the line.
     */
    LINK_HITEC_RX_PULL_UP = 0,
    /**
     * @brief No pull-up: the IOmcu precharges the line and samples it
     * (protocols/hitec/include/hitec_pre.h).
     */
    LINK_HITEC_RX_PRECHARGE = 1,
    LINK_HITEC_RX_COUNT
} link_hitec_rx_t;

/** @brief LINK_HT_I_LINE: the open line receives by PRECHARGE. */
#define LINK_HT_LINE_PRECHARGE 0x0100u

/** @brief Registers of the command, from LINK_HT_W_CMD: one frame. */
#define LINK_HT_W_CMD_FRAME 4u
/** @brief The staged registers a command's CRC covers, from LINK_HT_W_LINE. */
#define LINK_HT_W_STAGED 18u

/**
 * @brief LINK_HT_W_KEY of an operation that puts a byte on the wire: every
 * SEND, and a LISTEN or a POWER that answers.
 */
#define LINK_HITEC_WRITE_KEY 0x48A5u
/**
 * @brief The supply voltage a POWER takes: until a session knows the servo
 * model, 4800 to 6000mV.
 */
#define LINK_HITEC_SUPPLY_MIN_MV 4800u
#define LINK_HITEC_SUPPLY_MAX_MV 6000u  /**< the highest voltage a POWER takes, mV */
/** @brief The longest off time of a POWER, ms. */
#define LINK_HITEC_OFF_MS_MAX 10000u

#define LINK_HT_STATE_OF(r) ((uint8_t)((r) & 0x7u))  /**< the state of a STATE register: bits 2..0 */
#define LINK_HT_PORT_OF(r)  ((uint8_t)(((r) >> 12) & 0xFu))  /**< the port of a STATE register: bits 15..12 */
#define LINK_HT_OP_OF(r)    ((uint8_t)(((r) >> 12) & 0xFu))  /**< the operation of an OP register: bits 15..12 */
/** @brief The CMD register of @p op on programming port @p port: the op in bits 3..0, the port in bits 11..8. */
#define LINK_HT_W_CMD_OF(op, port) \
    ((uint16_t)((unsigned)(op) | (((unsigned)(port) & 0xFu) << 8)))
/** @brief The LINE register: bit 0 the @p family, bit 4 the @p drive. */
#define LINK_HT_LINE_OF(family, drive) \
    ((uint16_t)(((unsigned)(family) & 1u) | (((unsigned)(drive) & 1u) << 4)))

/** @brief Where the port is. */
typedef enum {
    LINK_HITEC_FREE = 0,     /**< the port's pin is the PWM generator's */
    LINK_HITEC_STOPPING = 1, /**< PWM renders no pulse; the running one
                                  ends */
    LINK_HITEC_OPEN = 2,     /**< the pin is the wire driver's, released */
    LINK_HITEC_BUSY = 3,     /**< a transaction runs */
    LINK_HITEC_POWER_OFF = 4, /**< a POWER: the supply is switched off;
                                   the ON and its listen follow */
} link_hitec_state_t;

/**
 * @brief Bits of the HITEC flags register.
 */
enum {
    LINK_HT_F_STOPPED = 0x0008u, /**< a stop cut the port; no transaction
                                      until CLEAR */
    LINK_HT_F_RAIL    = 0x0010u, /**< a PD mini answers: POWER is taken */
    LINK_HT_F_CAPTURE = 0x0020u, /**< the page holds a capture */
    LINK_HT_F_KEY     = 0x0040u, /**< the last transaction put a byte on
                                      the wire */
    LINK_HT_F_PRECHARGE = 0x0080u, /**< (4.24) LINK_HT_W_RX_MODE holds
                                        LINK_HITEC_RX_PRECHARGE */
    LINK_HT_F_MORE = 0x0100u,      /**< (4.31) the last command taken
                                        carried LINK_HT_W_CMD_MORE and
                                        started its transaction */
};

/**
 * @brief Bit 4 of a SEND, LISTEN, LEVEL or POWER command (4.31): more steps
 *        of the write this transaction belongs to follow it.
 *
 * The writer sets it on every step of a write to the servo's memory but
 * the last.  While it stands (LINK_HT_F_MORE), while a SEND whose frame
 * writes runs and for HITEC_PORT_WRITE_TAIL_MS after it, the SUPPLY page
 * counts a write as running (LINK_MINOR_PORT_CUT).  The page tells a
 * writing frame from its bytes, with or without the bit; a read and a
 * LISTEN write nothing.  Any other
 * command, one refused included, and a stop clear it.  A 4.30 IOmcu
 * refuses a command with the bit with LINK_NACK_BAD_VALUE; on OPEN, CLOSE,
 * ABORT and CLEAR it is refused with LINK_NACK_BAD_VALUE as well.
 */
#define LINK_HT_W_CMD_MORE 0x0010u

/** @brief LINK_HT_CAP bits 8-11, as hitec_capture_t has them. */
enum {
    LINK_HT_CAP_FULL     = 0x0100u, /**< the bytes asked came and ended
                                         the receive */
    LINK_HT_CAP_ANSWERED = 0x0200u, /**< the answer went out whole after
                                         byte 0 */
    LINK_HT_CAP_OVERFLOW = 0x0400u, /**< a stamp no count gives, or a
                                         receiver past its time */
    LINK_HT_CAP_ABORTED  = 0x0800u, /**< cut before its end */
};

/** @brief How the page decodes a capture. */
typedef enum {
    LINK_HITEC_DEC_NONE = 0,    /**< not decoded */
    LINK_HITEC_DEC_C = 1,       /**< hitec_c_decode() */
    LINK_HITEC_DEC_D = 2,       /**< hitec_d_decode() */
    LINK_HITEC_DEC_LISTEN = 3,  /**< hitec_listen_decode() */
    LINK_HITEC_DEC_ENTRY = 4,   /**< (4.47) hitec_entry_decode(): the
                                     classic entry's two `+`; classic
                                     only */
} link_hitec_dec_t;

/** @brief The operations of a command. */
typedef enum {
    LINK_HITEC_OP_NONE = 0,   /**< never written; LINK_HT_OP at start */
    LINK_HITEC_OP_OPEN = 1,   /**< take the port's pin from PWM and open
                                   the line on it, released */
    LINK_HITEC_OP_CLOSE = 2,  /**< cut what runs, give the pin back */
    LINK_HITEC_OP_SEND = 3,   /**< bytes out, then the receiver; needs the
                                   key */
    LINK_HITEC_OP_LISTEN = 4, /**< the receiver; the key with an answer */
    LINK_HITEC_OP_LEVEL = 5,  /**< hold the line, then release it */
    LINK_HITEC_OP_ABORT = 6,  /**< cut the running transaction or POWER */
    LINK_HITEC_OP_POWER = 7,  /**< the supply off, on, and a listen from
                                   the ON; the key with an answer */
    LINK_HITEC_OP_CLEAR = 8,  /**< clear LINK_HT_F_STOPPED */
    LINK_HITEC_OP_COUNT
} link_hitec_op_t;

/** @brief LINK_HT_RESULT's low byte. */
typedef enum {
    LINK_HITEC_RESULT_NONE = 0,    /**< no operation since the start */
    LINK_HITEC_RESULT_RUNNING = 1, /**< the operation runs */
    LINK_HITEC_RESULT_DONE = 2,    /**< it ended; a transaction's capture
                                        is on the page */
    LINK_HITEC_RESULT_SUPPLY = 3,  /**< POWER: the supply did not read off
                                        within LINK_HITEC_SUPPLY_MS, or
                                        refused the ON */
    LINK_HITEC_RESULT_START = 4,   /**< the driver did not take the
                                        transaction */
    LINK_HITEC_RESULT_NO_LINE = 5, /**< OPEN: the driver got no state
                                        machine, program space or DMA
                                        channel; the port is free */
    LINK_HITEC_RESULT_CUT = 6,     /**< an ABORT, a CLOSE or a stop ended
                                        it; a transaction's capture holds
                                        the bytes so far, marked aborted */
} link_hitec_result_t;

/** @brief The time a POWER waits for the supply to read off, ms. */
#define LINK_HITEC_SUPPLY_MS 3000u

/**
 * @brief Why a command that was taken did nothing: LINK_HT_RESULT's high byte.
 */
typedef enum {
    LINK_HITEC_REF_NONE = 0,      /**< it was not refused */
    LINK_HITEC_REF_BUSY = 1,      /**< an operation runs, or the port is
                                       being taken */
    LINK_HITEC_REF_PORT = 2,      /**< no such programming port, or not
                                       the one held */
    LINK_HITEC_REF_HELD = 3,      /**< the KST page holds the port, or
                                       another wire page or a firmware
                                       update the bench, or the rail
                                       refuses it */
    LINK_HITEC_REF_ARMED = 4,     /**< the bank is armed */
    LINK_HITEC_REF_UNSAFE = 5,    /**< heartbeat not trusted or link
                                       silent */
    LINK_HITEC_REF_NOT_OPEN = 6,  /**< the port is not held */
    LINK_HITEC_REF_NO_KEY = 7,    /**< a byte on the wire without the key */
    LINK_HITEC_REF_STAGED = 8,    /**< the staged registers do not have the
                                       CRC the command names */
    LINK_HITEC_REF_STOPPED = 9,   /**< a stop since: CLEAR first */
    LINK_HITEC_REF_NO_PIN = 10,   /**< the port has no bound pin */
    LINK_HITEC_REF_RANGE = 11,    /**< the staged transaction is not one
                                       the line runs */
    LINK_HITEC_REF_SUPPLY_RANGE = 12, /**< POWER: a set point or an off
                                           time out of range */
    LINK_HITEC_REF_NO_SUPPLY = 13, /**< POWER: no PD mini answers */
} link_hitec_refusal_t;

#endif /* RCBENCH_LINK_PAGES_HITEC_H */
