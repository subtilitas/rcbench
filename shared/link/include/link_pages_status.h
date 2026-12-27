/**
 * @file
 * @brief The STATUS page (0x01): the state, the faults and the link counters of the IOmcu.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_STATUS_H
#define RCBENCH_LINK_PAGES_STATUS_H

/**
 * @brief The first minor whose STATUS page counts the CAN frames it refused to
 * decode, in LINK_ST_REFUSED_LO and LINK_ST_REFUSED_HI.
 *
 * An older minor's page has LINK_ST_COUNT_V420 registers and refuses a longer
 * read with LINK_NACK_BAD_RANGE.
 */
#define LINK_MINOR_REFUSED 21u

/**
 * @brief The first minor whose STATUS page sets fault bit 7,
 *        LINK_FAULT_WATCHDOG, after a restart by the IOmcu's own watchdog.
 *
 * An older IOmcu has no watchdog on its main loop and never sets the bit;
 * an older panel shows the bit as one it has no name for.
 */
#define LINK_MINOR_WATCHDOG 39u

/** @brief Registers of the STATUS page. */
enum {
    LINK_ST_STATE      = 0, /**< a link_dev_state_t                      */
    LINK_ST_FAULTS     = 1, /**< a bitmap of link_fault_t                */
    LINK_ST_UPTIME_MS_LO = 2, /**< ms since the IOmcu's start, low half */
    LINK_ST_UPTIME_MS_HI = 3, /**< its high half */
    LINK_ST_FRAMES_LO  = 4, /**< frames accepted, for a link that is only */
    LINK_ST_FRAMES_HI  = 5, /**<   sometimes wrong                        */
    LINK_ST_CRC_ERRORS = 6, /**< UART: frames refused for their CRC; CAN:
                                 receive error counter */
    LINK_ST_RESYNCS    = 7, /**< UART: resyncs; CAN: transmit error counter */
    /**
     * @brief Protocol 4.21: CAN frames received and refused since power-up, low
     * half first, modulo 2^32.
     *
     * A frame is refused when its receive buffer holds no frame the link
     * carries (an 11-bit identifier, a remote frame, a DLC above 8:
     * the MCP2515 receive decoder) or when link_can_decode() refuses it (an unknown op,
     * a count past a page, a DLC that disagrees with the count).  Self-test
     * frames are answered, not refused.  0 at power-up and at every restart;
     * nothing clears it over the link.
     */
    LINK_ST_REFUSED_LO = 8,
    LINK_ST_REFUSED_HI = 9, /**< its high half */
    LINK_ST_COUNT      = 10,
};
/** @brief The registers a 4.20 or older IOmcu's STATUS page has. */
#define LINK_ST_COUNT_V420 8u

/**
 * @brief What the IOmcu did on its own authority.
 *
 * Sticky until read and explicitly cleared: a fault that lasted 4ms is still
 * the reason the motor stopped.
 */
typedef enum {
    LINK_FAULT_NONE          = 0,       /**< no fault */
    LINK_FAULT_LINK_SILENT   = 1u << 0, /**< no frame from the panel in time */
    LINK_FAULT_OVERCURRENT   = 1u << 1, /**< boards 3 and 4: a critical
                                             alert or a SENSE_LIMIT trip cut
                                             the rail */
    LINK_FAULT_OVERTEMP      = 1u << 2, /**< board 4: a thermal shutdown cut
                                             the rail */
    LINK_FAULT_STALL         = 1u << 3, /**< no IOmcu sets it */
    LINK_FAULT_HEARTBEAT     = 1u << 4, /**< the safety line stopped edging */
    LINK_FAULT_VERSION       = 1u << 5, /**< the two ends disagree          */
    /**
     * @brief The IOmcu's flash store is off for this boot (protocol 4.7): its
     * second core did not register for the flash lock-out, so no erase or
     * program may run.
     *
     * Set-ups written over the link are taken and run from RAM, and are gone at
     * the next restart.  Set while it lasts, which is until a restart.
     *
     * Set as well after a save that failed: the flash did not hold what was
     * written, OUT_STORE_TRIES (3) times (out_store_verify.h).  The set-up
     * runs from RAM, a restart brings back the one saved before it, and the
     * bit goes with the next save that is good.
     */
    LINK_FAULT_STORE_OFF     = 1u << 6,
    /**
     * @brief The IOmcu's watchdog restarted it (protocol 4.39): core 0 did
     * not pass its main loop for 500ms (loop_watch.h).
     *
     * The restart released every output.  Set from the start after that
     * restart until a CLEAR is taken.
     */
    LINK_FAULT_WATCHDOG      = 1u << 7,
    /**
     * @brief The board 3 IOmcu runs on a chip before the RP2350 A4 stepping
     *        (protocol 4.41): IDENTITY's LINK_ID_CHIP_REV under 3 or its
     *        LINK_ID_ROM_VER under 4.
     *
     * It drives nothing: the rail and port switches stay off, no output is
     * bound, and ARM, POWER ON, SUPPLY ON and every programming page's
     * write are refused with LINK_NACK_NOT_ARMED.  Set from the start until
     * a restart on an A4 chip.
     */
    LINK_FAULT_CHIP_STEPPING = 1u << 8,
} link_fault_t;

/**
 * @brief The states of the IOmcu's link end.
 */
typedef enum {
    LINK_STATE_IDLE     = 0, /**< alive, outputs off            */
    LINK_STATE_ARMED    = 1, /**< outputs live                  */
    LINK_STATE_FAILSAFE = 2, /**< acted on its own authority    */
} link_dev_state_t;

#endif /* RCBENCH_LINK_PAGES_STATUS_H */
