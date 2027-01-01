/**
 * @file
 * @brief The BUSTEL_CTL and BUSTEL_DATA pages (0x4C, 0x4D, since 4.63): a
 *        telemetry sensor of a model on a programming port, polled by the
 *        IOmcu, and its current and voltage.
 *
 * docs/LinkTelemetry.md holds the rules; the rules in code are
 * shared/outputs/include/bustel_port.h.  An IOmcu that serves the pages
 * reports LINK_CAP_BUSTEL.
 *
 * BUSTEL_CTL, read: see the LINK_BTC_* registers.  Counts stop at 65535.
 *
 * BUSTEL_CTL, write: registers 0 to 3 are one frame, a command: CMD, SEQ, the
 * programming port, and the bus with the sensor's ID.  A command with SEQ one more
 * than LINK_BTC_SEQ is taken; the frame last taken, sent again, is
 * acknowledged and done once; any other SEQ is refused with
 * LINK_NACK_BAD_VALUE.  A command that is taken and starts nothing says why
 * in RESULT's high byte and is acknowledged.
 *
 * BUSTEL_DATA is read only.  A value whose flag is clear is unknown, and its
 * register reads 0.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_PAGES_BUSTEL_H
#define LINK_PAGES_BUSTEL_H

/** @brief The first minor with BUSTEL_CTL and BUSTEL_DATA.  An older IOmcu
 *         refuses both with LINK_NACK_BAD_PAGE and does not report
 *         LINK_CAP_BUSTEL. */
#define LINK_MINOR_BUSTEL 63u

/** @brief Sensor IDs of S.Port: 0 to 27, one bit each in FOUND. */
#define LINK_BT_SPORT_IDS 28u
/** @brief LINK_BTC_ID while the page polls no sensor. */
#define LINK_BT_NO_ID 0xFFu
/** @brief Longest age of a value that is still measured, ms.  An older one is
 *         unknown: its flag is clear. */
#define LINK_BT_FRESH_MS 300u

/** @brief Read registers of BUSTEL_CTL. */
enum {
    LINK_BTC_STATE = 0,  /**< a link_bt_state_t                              */
    LINK_BTC_SEQ,        /**< the last SEQ taken                             */
    LINK_BTC_OP,         /**< the last operation, a link_bt_op_t             */
    LINK_BTC_RESULT,     /**< low byte link_bt_result_t of that operation,
                              high byte link_bt_ref_t of the last command    */
    LINK_BTC_PIN,        /**< the GPIO held; 0xFF while none is              */
    LINK_BTC_PORT,       /**< the programming port held; 0xFF when free      */
    LINK_BTC_BUS,        /**< the bus, a link_bt_bus_t; 0xFF when free       */
    LINK_BTC_ID,         /**< the sensor polled; LINK_BT_NO_ID for none      */
    LINK_BTC_FOUND_LO,   /**< the last search: bit n for ID n, IDs 0 to 15   */
    LINK_BTC_FOUND_HI,   /**< IDs 16 to 27                                   */
    LINK_BTC_POLLS,      /**< polls since OPEN or SEARCH                     */
    LINK_BTC_ANSWERS,    /**< whole answers with a right check byte          */
    LINK_BTC_BAD,        /**< answers with a wrong check byte, parity, stop
                              bit, stuffing or length                        */
    LINK_BTC_SILENT,     /**< polls nothing answered                         */
    LINK_BTC_T_MS,       /**< ms in this state                               */
    LINK_BTC_ERR_PPM,    /**< the line's bit time error, ppm                 */
    LINK_BTC_COUNT       /**< registers                                      */
};

/** @brief Write registers of BUSTEL_CTL: one frame, a command. */
enum {
    LINK_BTC_W_CMD = 0,  /**< a link_bt_op_t                                 */
    LINK_BTC_W_SEQ,      /**< LINK_BTC_SEQ + 1 modulo 65536                  */
    LINK_BTC_W_PORT,     /**< OPEN, SEARCH: the programming port, 0 to 3     */
    LINK_BTC_W_SENSOR,   /**< OPEN, SEARCH: high byte a link_bt_bus_t; OPEN:
                              low byte the sensor's ID                       */
    LINK_BTC_W_COUNT     /**< registers that take a write                    */
};

/** @brief Registers of BUSTEL_DATA. */
enum {
    LINK_BTD_SEQ = 0,    /**< new readings, current and voltage both, modulo
                              65536                                          */
    LINK_BTD_FLAGS,      /**< LINK_BTD_F_*                                   */
    LINK_BTD_VOLT,       /**< 10mV                                           */
    LINK_BTD_CURR,       /**< 10mA, signed                                   */
    LINK_BTD_V_AGE,      /**< ms since the voltage came; 65535 when unknown     */
    LINK_BTD_A_AGE,      /**< ms since the current came; 65535 when unknown     */
    LINK_BTD_IV_MIN,     /**< shortest time between two readings, ms         */
    LINK_BTD_IV_MEAN,    /**< their mean                                     */
    LINK_BTD_IV_MAX,     /**< the longest, the time since the newest reading
                              included                                       */
    LINK_BTD_IV_N,       /**< how many intervals the three stand for: those
                              of the last 5s                                 */
    LINK_BTD_ID,         /**< the sensor; LINK_BT_NO_ID for none             */
    LINK_BTD_MAH,        /**< the sensor's own charge count, mAh             */
    LINK_BTD_COUNT = 16  /**< registers; 12 to 15 read 0                     */
};

/** @brief FLAGS of BUSTEL_DATA. */
enum {
    LINK_BTD_F_VOLT = 1u << 0, /**< VOLT is measured: LINK_BT_FRESH_MS old or
                                    younger                                  */
    LINK_BTD_F_CURR = 1u << 1, /**< CURR is measured                         */
    LINK_BTD_F_MAH  = 1u << 2, /**< MAH is measured; no bus sets it          */
};

/** @brief The buses. */
typedef enum {
    LINK_BT_BUS_SPORT = 0,   /**< FrSky S.Port                               */
    LINK_BT_BUS_COUNT        /**< how many there are                         */
} link_bt_bus_t;

/** @brief Where the page is. */
typedef enum {
    LINK_BT_FREE = 0,    /**< the port is its own                            */
    LINK_BT_RUN,         /**< one sensor is polled                           */
    LINK_BT_SEARCH,      /**< every ID is asked once                         */
    LINK_BT_IDLE,        /**< a search is over: the port is held, nothing is
                              sent                                           */
    LINK_BT_STOPPED,     /**< a stop ended the polling; the pin is an input
                              and the port held                              */
    LINK_BT_NOT_BACK,    /**< the port did not take the pin back; CLOSE tries
                              again                                          */
    LINK_BT_STATE_COUNT  /**< states                                         */
} link_bt_state_t;

/** @brief What a command asks. */
typedef enum {
    LINK_BT_OP_NONE = 0, /**< never written                                  */
    LINK_BT_OP_OPEN,     /**< take the port's pin and poll one sensor; on the
                              port held, another sensor                      */
    LINK_BT_OP_CLOSE,    /**< give the pin back                              */
    LINK_BT_OP_SEARCH,   /**< take the port's pin and ask every ID once; on
                              the port held, again                           */
    LINK_BT_OP_STOP,     /**< end the polling at once; the page stays held   */
    LINK_BT_OP_RESUME,   /**< STOPPED: poll the sensor again                 */
    LINK_BT_OP_COUNT     /**< operations                                     */
} link_bt_op_t;

/** @brief What became of the last operation. */
typedef enum {
    LINK_BT_RESULT_NONE = 0, /**< none since the start                       */
    LINK_BT_RESULT_DONE,     /**< it ended as asked                          */
    LINK_BT_RESULT_NO_ROOM,  /**< no state machine, program space or DMA
                                  (direct memory access) channel beside the
                                  outputs; the pin went back                 */
    LINK_BT_RESULT_CUT,      /**< STOP, a lost link, an update or a stop edge
                                  ended the polling                          */
    LINK_BT_RESULT_NOT_BACK  /**< CLOSE: the port did not take the pin back  */
} link_bt_result_t;

/** @brief Why a command started nothing. */
typedef enum {
    LINK_BT_REF_NONE = 0,    /**< it started                                 */
    LINK_BT_REF_BUSY,        /**< the page holds another port, or a pin that
                                  did not go back                            */
    LINK_BT_REF_TARGET,      /**< no such port                               */
    LINK_BT_REF_HELD,        /**< KST, HITEC, ESC_WIRE, YGE_PROG, RX_CTL or a
                                  firmware update has the bench              */
    LINK_BT_REF_UNSAFE,      /**< the heartbeat is not trusted, or the link is
                                  silent                                     */
    LINK_BT_REF_NOT_OPEN,    /**< CLOSE with the page free, RESUME outside
                                  STOPPED or with no sensor                  */
    LINK_BT_REF_NO_PIN,      /**< the port has no pin to hand over           */
    LINK_BT_REF_BUS,         /**< no such bus                                */
    LINK_BT_REF_ID           /**< no such sensor ID                          */
} link_bt_ref_t;

#endif /* LINK_PAGES_BUSTEL_H */
