/**
 * @file
 * @brief The KST page (0x32): the programming port for KST and Chaservo servos.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_KST_H
#define RCBENCH_LINK_PAGES_KST_H

#include <stdint.h>

/** @brief The first minor that serves KST. */
#define LINK_MINOR_KST 12u

/**
 * @brief The first minor whose KST page plans a WRITE and a RESTORE over
 * several passes: LINK_KST_RESULT_PLANNING while it does,
 * LINK_KST_RESULT_NO_PATH and LINK_KST_RESULT_TOO_COMPLEX as results.
 *
 * Minor 13 plans inside the command's frame and refuses with
 * LINK_KST_REF_PLAN_NO_PATH.
 */
#define LINK_MINOR_KST_PLAN 14u

/**
 * @brief The first minor whose KST page takes LINK_KST_OP_LEAVE and the
 * register LINK_KS_W_LEAVE_MS: PROGRAMMING back to PWM with the supply
 * untouched.
 *
 * Minor 14 refuses the operation with LINK_NACK_BAD_VALUE and the register with
 * LINK_NACK_READ_ONLY.
 */
#define LINK_MINOR_KST_LEAVE 15u

/**
 * @brief The first minor whose KST page takes LINK_KS_W_CMD_LEAVE: a REBOOT
 * from PROGRAMMING that ends in LEAVING, the line low for LINK_KS_W_LEAVE_MS
 * after the cycle's KST_PORT_RAIL_WAIT_MS, then PWM.
 *
 * An older minor refuses a command with the bit with LINK_NACK_BAD_VALUE; its
 * REBOOT returns the port to PWM at the end of the cycle.
 */
#define LINK_MINOR_KST_CYCLE_WAIT 30u

/**
 * @brief The servo programming page (KST, 0x32, since 4.12): the programming
 * port for KST and Chaservo servos.
 *
 * One programming port (the PROG page) at a time leaves PWM (pulse-width
 * modulation) and carries the servo's programming protocol (protocols/kst).
 * The session runs at the IOmcu: the panel writes an operation and the images
 * it needs, and reads the state, the result and the servo's 32 registers.
 * shared/outputs/kst_port.h holds the rules.
 *
 * A read and a write of the page see different registers.  A read gives
 * the 32 registers LINK_KS_*.  A write takes LINK_KS_W_*: the command in
 * registers 0 to 3, which is one frame and taken whole or not at all, and
 * the staged registers 4 to 24, written in any windows before the command
 * that names their CRC (cyclic redundancy check).  Nothing is kept in
 * flash.
 */
enum {
    LINK_KS_STATE = 0,   /**< bits 0-2 link_kst_state_t, bits 3-11 the
                              LINK_KS_F_* flags, bits 12-15 the port */
    LINK_KS_SEQ   = 1,   /**< the SEQ of the last command taken; 0 at start */
    LINK_KS_OP    = 2,   /**< bits 12-15 the last operation started
                              (link_kst_op_t), bits 0-11 the frames it has
                              sent, held at 4095 */
    LINK_KS_RESULT = 3,  /**< low byte the result of that operation
                              (kst_ses_t or a LINK_KST_RESULT_*; 1 while it
                              runs, LINK_KST_RESULT_PLANNING while it
                              plans), high byte why the last command taken
                              started nothing (link_kst_refusal_t; 0: it
                              started) */
    LINK_KS_FAIL  = 4,   /**< low byte the register the result names, 0xFF
                              none; high byte the writes of the plan done */
    LINK_KS_DIFF_LO = 5, /**< bit n: register n differs from what the
                              operation expected; registers 0 to 15 */
    LINK_KS_DIFF_HI = 6, /**< registers 16 to 31 */
    LINK_KS_BAD_LO  = 7, /**< bit n: register n has no 3 equal reads */
    LINK_KS_BAD_HI  = 8,     /**< registers 16 to 31 */
    LINK_KS_FP_RULES = 9,    /**< bit n: fingerprint rule n is broken */
    LINK_KS_FP_REGS_LO = 10, /**< bit n: register n deviates from the
                                  fingerprint */
    LINK_KS_FP_REGS_HI = 11,  /**< registers 16 to 31 */
    LINK_KS_HALF_MIN_NS = 12, /**< the servo's half-cell as measured on its
                                   replies since the port took the channel,
                                   ns; 0 before the first reply */
    LINK_KS_HALF_MAX_NS = 13,  /**< the longest of them; HALF_MIN is the
                                    shortest */
    LINK_KS_DELAY_MIN_US = 14, /**< last edge of a read frame to the reply's
                                    first edge, us; 0 before the first */
    LINK_KS_DELAY_MAX_US = 15, /**< the longest of them; DELAY_MIN is the
                                    shortest */
    LINK_KS_IMAGE = 16,  /**< 16 registers: servo register 2 k in the low
                              byte of register 16 + k, 2 k + 1 in the high
                              byte.  The image last read, or the backup
                              (LINK_KS_W_VIEW); 0 while there is none */
    LINK_KS_COUNT = 32,
};

/** @brief What a write of the page takes. */
enum {
    LINK_KS_W_CMD = 0,   /**< bits 0-3 link_kst_op_t, bit 5
                              LINK_KS_W_CMD_LEAVE (4.30), bit 6
                              LINK_KS_W_CMD_PORT, bit 7 the confirmation
                              of an unchecked restore, bits 8-11 the
                              programming port; every other bit 0 */
    LINK_KS_W_SEQ = 1,   /**< LINK_KS_SEQ + 1 modulo 65536 */
    LINK_KS_W_KEY = 2,   /**< LINK_KST_WRITE_KEY for an operation that
                              writes to the servo, else 0 */
    LINK_KS_W_CRC = 3,   /**< link_regs_crc() of registers 4 to 24 for a
                              write, a restore, a release and a verify,
                              else not looked at */
    LINK_KS_W_IMAGE = 4, /**< 16 registers, packed as LINK_KS_IMAGE: the
                              target of a write, the backup of a restore,
                              the image a verify expects */
    LINK_KS_W_UNLOCK = 20,    /**< 4 registers, low word first: the fields
                                   an edit may change beyond the editable
                                   class, bit n for kst_field_id_t n */
    LINK_KS_W_START_CRC = 24, /**< link_regs_crc() of the 16 registers of
                                   the image the panel planned from, as
                                   LINK_KS_IMAGE gave them */
    LINK_KS_W_VIEW = 25,      /**< what LINK_KS_IMAGE shows: 0 the image
                                   last read, 1 the backup.  Not staged:
                                   in force when written */
    LINK_KS_W_SUPPLY_MV = 26, /**< 4.13: the supply voltage of an ENTER,
                                   in mV.  Not covered by the CRC */
    LINK_KS_W_SUPPLY_MA = 27, /**< 4.13: and its current limit, in mA */
    LINK_KS_W_LEAVE_MS = 28,  /**< 4.15: how long a LEAVE keeps the line low
                                   before the port is in PWM, and (4.30) a
                                   REBOOT with LINK_KS_W_CMD_LEAVE after its
                                   cycle, in ms, 0 to
                                   LINK_KST_LEAVE_MS_MAX;
                                   LINK_KST_LEAVE_MS_DEFAULT until written.
                                   Taken as written: a LEAVE with a value
                                   above the range is refused.  Not covered
                                   by the CRC */
    LINK_KS_W_COUNT = 29,
};

/** @brief Registers of the command, from LINK_KS_W_CMD: one frame. */
#define LINK_KS_W_CMD_FRAME 4u
/** @brief The staged registers a command's CRC covers, from LINK_KS_W_IMAGE. */
#define LINK_KS_W_STAGED 21u
/** @brief Registers a servo image takes on the page. */
#define LINK_KS_IMAGE_REGS 16u

/**
 * @brief LINK_KS_W_KEY of an operation that writes to the servo.
 *
 * The panel sends it only while its write gate is open.
 */
#define LINK_KST_WRITE_KEY 0x57A5u

#define LINK_KS_STATE_OF(r)   ((uint8_t)((r) & 0x7u))  /**< the state of a STATE register: bits 2..0 */
#define LINK_KS_PORT_OF(r)    ((uint8_t)(((r) >> 12) & 0xFu))  /**< the port of a STATE register: bits 15..12 */
#define LINK_KS_OP_OF(r)      ((uint8_t)(((r) >> 12) & 0xFu))  /**< the operation of an OP register: bits 15..12 */
#define LINK_KS_FRAMES_OF(r)  ((uint16_t)((r) & 0xFFFu))  /**< the frames of an OP register: bits 11..0 */
#define LINK_KS_W_CMD_CONFIRM 0x0080u  /**< CMD bit 7: the confirmation of an unchecked restore */
/**
 * @brief Bits 8-11 of the command name a programming port (4.13).
 *
 * Every command but ABORT carries it; one without it names an output channel,
 * which is no programming port, and is refused with LINK_KST_REF_PORT.
 */
#define LINK_KS_W_CMD_PORT    0x0040u
/**
 * @brief Bit 5 of a REBOOT from PROGRAMMING (4.30): the cycle ends in LEAVING.
 *
 * After KST_PORT_RAIL_WAIT_MS with the supply read on, the line stays low and
 * no frame goes out for LINK_KS_W_LEAVE_MS more, as read at the command; then
 * the port is in PWM.  The bit on any other operation is refused with
 * LINK_NACK_BAD_VALUE, a REBOOT with it in PWM with LINK_KST_REF_NOT_PROGRAMMING
 * and one with LINK_KS_W_LEAVE_MS above LINK_KST_LEAVE_MS_MAX with
 * LINK_KST_REF_LEAVE_MS.
 */
#define LINK_KS_W_CMD_LEAVE   0x0020u
/** @brief The CMD register of @p op on programming port @p port: the op in bits 3..0, LINK_KS_W_CMD_PORT, the port in bits 11..8. */
#define LINK_KS_W_CMD_OF(op, port) \
    ((uint16_t)((unsigned)(op) | LINK_KS_W_CMD_PORT \
                | (((unsigned)(port) & 0xFu) << 8)))
/**
 * @brief LINK_KS_RESULT's low byte when the supply did not switch in time.
 *
 * Above every kst_ses_t.
 */
#define LINK_KST_RESULT_SUPPLY 32u
/**
 * @brief 4.14: a WRITE or a RESTORE has no order of writes in which every image
 * in between is valid.
 *
 * Nothing was sent.
 */
#define LINK_KST_RESULT_NO_PATH 33u
/**
 * @brief 4.14: the planner spent its work (KST_PLAN_WORK_CAP units) before it
 * had a plan or knew there is none.
 *
 * Nothing was sent.
 */
#define LINK_KST_RESULT_TOO_COMPLEX 34u
/**
 * @brief 4.14: LINK_KS_RESULT's low byte while a WRITE or a RESTORE plans:
 * LINK_KS_F_BUSY is set and no frame has gone out.
 *
 * 1 follows when the plan is there.  Never the result of an operation that has
 * ended.
 */
#define LINK_KST_RESULT_PLANNING 35u

/**
 * @brief 4.15: the longest wait LINK_KS_W_LEAVE_MS takes for a LEAVE, in ms.
 */
#define LINK_KST_LEAVE_MS_MAX 10000u
/**
 * @brief 4.15: the wait of a LEAVE while LINK_KS_W_LEAVE_MS was never written,
 * in ms.
 *
 * The wait a KST servo needs is not measured.
 */
#define LINK_KST_LEAVE_MS_DEFAULT 100u

/** @brief Where the programming port is. */
typedef enum {
    LINK_KST_PWM = 0,      /**< the port's pin is the PWM generator's */
    LINK_KST_STOPPING = 1, /**< PWM renders no pulse; the running one ends */
    LINK_KST_LOW = 2,      /**< the pin is the driver's and held low; the
                                supply is set */
    LINK_KST_PROGRAMMING = 3, /**< the pin carries frames and no PWM */
    LINK_KST_RAIL_OFF = 4, /**< the servo's supply is switched off */
    LINK_KST_RAIL_WAIT = 5, /**< the supply is on again; the servo starts */
    LINK_KST_LEAVING = 6,  /**< 4.15: a LEAVE waits: the pin is the driver's
                                and low, no frame goes out, the supply is
                                untouched; PWM follows.  4.30: also a REBOOT
                                with LINK_KS_W_CMD_LEAVE after its cycle */
} link_kst_state_t;

/**
 * @brief Bits of the KST flags register.
 */
enum {
    LINK_KS_F_BUSY      = 0x0008u, /**< an operation runs */
    LINK_KS_F_IN_MODE   = 0x0010u, /**< a frame was sent since the servo
                                        was last without power: it may be
                                        in programming mode */
    LINK_KS_F_MUST_READ = 0x0020u, /**< a stop or an abort cut the
                                        session: read all before anything
                                        else */
    LINK_KS_F_IMAGE     = 0x0040u, /**< an image was read */
    LINK_KS_F_BACKUP    = 0x0080u, /**< the session holds a backup */
    LINK_KS_F_FP_OK     = 0x0100u, /**< the image has the known layout */
    LINK_KS_F_LOCKED    = 0x0200u, /**< only a restore is accepted */
    LINK_KS_F_RAIL      = 0x0400u, /**< a PD mini answers: the port
                                        switches the servo's supply, and a
                                        power cycle is one the port makes */
    LINK_KS_F_VIEW_BACKUP = 0x0800u, /**< LINK_KS_IMAGE shows the backup */
};

/** @brief The operations of a command. */
typedef enum {
    LINK_KST_OP_NONE = 0,     /**< never written; LINK_KS_OP at start */
    LINK_KST_OP_ENTER = 1,    /**< take the port's pin out of PWM, set the
                                   supply and enter programming mode */
    LINK_KST_OP_READ_ALL = 2, /**< all 32 registers into LINK_KS_IMAGE */
    LINK_KST_OP_WRITE = 3,    /**< an edit from the image read to the staged
                                   image; needs the key */
    LINK_KST_OP_RESTORE = 4,  /**< back to the staged backup; needs the key */
    LINK_KST_OP_RELEASE = 5,  /**< release pairing; needs the key */
    LINK_KST_OP_VERIFY = 6,   /**< read all and compare with the staged
                                   image */
    LINK_KST_OP_ABORT = 7,    /**< ends the running operation; never the
                                   operation LINK_KS_OP names */
    LINK_KST_OP_POWER_CYCLED = 8, /**< the servo was without power, or the
                                       port is to switch the supply */
    LINK_KST_OP_REBOOT = 9,   /**< 4.13: switch the supply off and on, from
                                   PROGRAMMING or from PWM; with
                                   LINK_KS_W_CMD_LEAVE (4.30) a wait in
                                   LEAVING follows */
    LINK_KST_OP_LEAVE = 10,   /**< 4.15: from PROGRAMMING back to PWM after
                                   LINK_KS_W_LEAVE_MS with the line low; the
                                   supply is not switched and not read */
    LINK_KST_OP_COUNT
} link_kst_op_t;

/**
 * @brief Why a command that was taken did nothing: the high byte of
 * LINK_KS_RESULT.
 */
typedef enum {
    LINK_KST_REF_NONE = 0,       /**< it was not refused */
    LINK_KST_REF_BUSY = 1,       /**< an operation runs or the port moves;
                                      the bank is armed; or (4.23) the HITEC
                                      page holds the port, or another wire
                                      page or a firmware update the bench,
                                      or the rail refuses it */
    LINK_KST_REF_PORT = 2,       /**< no such programming port, a command
                                      without LINK_KS_W_CMD_PORT, or not
                                      the port that is held.  3 and 4 are
                                      not used */
    LINK_KST_REF_UNSAFE = 5,     /**< heartbeat not trusted or link silent */
    LINK_KST_REF_NOT_PROGRAMMING = 6, /**< the port is in PWM */
    LINK_KST_REF_NO_ENABLE = 7,  /**< a write without the key */
    LINK_KST_REF_STAGED = 8,     /**< the staged registers do not have the
                                      CRC the command names */
    LINK_KST_REF_START = 9,      /**< the image read is not the one the
                                      panel planned from */
    LINK_KST_REF_MUST_READ = 10, /**< after a stop or an abort: read all
                                      first */
    LINK_KST_REF_NO_IMAGE = 11,  /**< no image read to plan from */
    LINK_KST_REF_PLAN_RULES = 12,   /**< the target breaks a hard rule */
    LINK_KST_REF_PLAN_R00 = 13,     /**< the target differs in register 0 */
    LINK_KST_REF_PLAN_PAIRING = 14, /**< an edit differs in register 0x1D */
    LINK_KST_REF_PLAN_NO_PATH = 15, /**< 4.12 and 4.13 only: no order of
                                         writes with valid images in
                                         between.  From 4.14 that is the
                                         result LINK_KST_RESULT_NO_PATH */
    LINK_KST_REF_NO_PIN = 16,    /**< 4.13: the port has no bound pin */
    LINK_KST_REF_SUPPLY_RANGE = 17, /**< 4.13: the staged supply voltage or
                                         current is not one the PD mini
                                         gives a servo */
    LINK_KST_REF_NO_SUPPLY = 18, /**< 4.13: a REBOOT with no PD mini
                                      answering, or from PWM with its
                                      output off */
    LINK_KST_REF_LEAVE_MS = 19,  /**< 4.15: a LEAVE, and (4.30) a REBOOT
                                      with LINK_KS_W_CMD_LEAVE, with
                                      LINK_KS_W_LEAVE_MS above
                                      LINK_KST_LEAVE_MS_MAX */
    LINK_KST_REF_LOCKED = 20,    /**< 4.15: a LEAVE while LINK_KS_F_LOCKED
                                      is set: a write left the servo in
                                      doubt */
    LINK_KST_REF_SUPPLY_LOW = 21, /**< 4.15: an ENTER whose supply voltage,
                                       or the lower one of a PD mini output
                                       that is on, is under
                                       KST_PORT_SUPPLY_MIN_MV */
} link_kst_refusal_t;

#endif /* RCBENCH_LINK_PAGES_KST_H */
