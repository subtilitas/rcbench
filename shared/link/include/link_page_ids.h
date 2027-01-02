/**
 * @file
 * @brief The page numbers of the link: what the panel can ask the IOmcu for,
 *        and set.
 *
 * A page is a window of up to LINK_MAX_REGS 16-bit registers with one
 * function.  Adding a capability adds a page, not a message type, which
 * keeps the wire format stable while the bench grows.
 *
 * Pages are numbered with room between the groups.  A page number is part of
 * the contract between two firmwares that are flashed separately and can
 * disagree about their versions, so renumbering an existing page is a
 * breaking change; the gaps let a new page land beside related ones.
 *
 * The registers of a page are in the page's own header, link_pages_*.h,
 * with the first minor that serves them; the protocol's version is in
 * link_version.h and the reasons a NACK carries in link_msg.h.  A file
 * includes the headers of the pages it names and no others, so a new
 * register rebuilds the users of its page (tools/check_link_pages.py).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGE_IDS_H
#define RCBENCH_LINK_PAGE_IDS_H

/**
 * @brief The page numbers of the link protocol.
 */
typedef enum {
    LINK_PAGE_IDENTITY = 0x00, /**< who and what, read-only      */
    LINK_PAGE_STATUS   = 0x01, /**< how it is, read-only         */
    LINK_PAGE_CONTROL  = 0x10, /**< what to do                   */
    LINK_PAGE_LIMITS   = 0x11, /**< when to stop without asking  */
    LINK_PAGE_FAILSAFE = 0x12, /**< where to go when nobody asks */
    LINK_PAGE_CHANNELS = 0x13, /**< what every output is asked for */
    LINK_PAGE_BENCH    = 0x20, /**< the numbers, read-only       */
    /*
     * 0x21 is reserved and not assigned.  A page number is part of the
     * contract between two firmwares flashed separately; a number that
     * changes meaning lets an old panel write into a page the IOmcu
     * interprets differently, and be acknowledged.
     */
    LINK_PAGE_OUTPUTS  = 0x22, /**< which driver drives what, on which pin */
    LINK_PAGE_CHAN_CFG = 0x23, /**< what each channel is and how it moves  */
    LINK_PAGE_CATALOGUE = 0x24, /**< the board's own pins, read-only       */
    LINK_PAGE_SHAPE     = 0x25, /**< where those pins are, read-only       */
    LINK_PAGE_ARTWORK   = 0x26, /**< what the board's drawing is           */
    LINK_PAGE_ART_DATA  = 0x27, /**< and the drawing itself, a block at a time */
    LINK_PAGE_PADS      = 0x28, /**< the pads that are not pins, read-only  */
    LINK_PAGE_SERVO     = 0x29, /**< the target's frame rate, not kept      */
    LINK_PAGE_SUPPLY    = 0x2A, /**< the PD mini on a PIO UART; wiring kept */
    LINK_PAGE_SENSE     = 0x2B, /**< the current monitors' bus; set-up kept */
    LINK_PAGE_SERVO_SENSE = 0x2C, /**< the servo rail's channels, a move timed */
    LINK_PAGE_TONE      = 0x2D, /**< ESC tones from one motor phase; set-up kept */
    LINK_PAGE_BIND_CFG  = 0x2E, /**< a CHAN_CFG page prepared, not in force  */
    LINK_PAGE_BIND_OUT  = 0x2F, /**< an OUTPUTS page prepared, not in force  */
    LINK_PAGE_BIND      = 0x30, /**< takes the two prepared pages as one     */
    LINK_PAGE_SERVO_WIN = 0x31, /**< the servo rail's last CH1 windows, read-only */
    LINK_PAGE_KST       = 0x32, /**< the KST servo programming port          */
    LINK_PAGE_PROG      = 0x33, /**< the programming ports: pin, pulse, target */
    LINK_PAGE_HITEC     = 0x34, /**< raw Hitec wire transactions on a port   */
    LINK_PAGE_SENSE_MAP = 0x35, /**< up to 4 INA3221 parts: fitted, shunts,
                                     what each channel watches; kept     */
    LINK_PAGE_SENSE_LIMIT = 0x36, /**< a current limit per channel, kept,
                                       and the windows over them        */
    LINK_PAGE_SENSE_WIN_A = 0x37, /**< channels 0 to 5's last window, read-only */
    LINK_PAGE_SENSE_WIN_B = 0x38, /**< channels 6 to 11's, read-only         */
    LINK_PAGE_ESC_WIRE  = 0x3A, /**< an ESC's settings over its signal wire  */
    LINK_PAGE_ESC_DATA  = 0x3B, /**< its page, as blocks                     */
    LINK_PAGE_PROG_SUPPLY = 0x39, /**< the programming ports' own supply, on
                                       a board that switches one        */
    LINK_PAGE_CHANNELS_HI = 0x3C, /**< CHANNELS for channels 9 to 16 (4.41) */
    LINK_PAGE_CHAN_CFG_HI = 0x3D, /**< CHAN_CFG for channels 9 to 16 (4.41) */
    LINK_PAGE_OUTPUTS_HI  = 0x3E, /**< OUTPUTS for slots 9 to 16 (4.41)     */
    LINK_PAGE_BIND_CFG_HI = 0x3F, /**< CHAN_CFG_HI prepared (4.41)          */
    LINK_PAGE_BIND_OUT_HI = 0x40, /**< OUTPUTS_HI prepared (4.41)           */
    LINK_PAGE_PASS        = 0x41, /**< pass-through and its capture, board 3 (4.41), board 4 (4.46) */
    LINK_PAGE_PASS_STAT   = 0x42, /**< the capture's counts, board 3 (4.41), board 4 (4.46) */
    LINK_PAGE_POWER       = 0x43, /**< the servo rail's switches, board 3 (4.41) */
    LINK_PAGE_YGE_PROG    = 0x44, /**< programming for YGE ESCs (4.42)      */
    LINK_PAGE_YGE_DATA    = 0x45, /**< its table, as blocks (4.42)          */
    LINK_PAGE_LA_CTL      = 0x46, /**< the logic analyser's state (4.43)    */
    LINK_PAGE_LA_DATA     = 0x47, /**< its capture, as blocks (4.43)        */
    LINK_PAGE_RX_CTL      = 0x48, /**< a receiver's bytes on a programming port (4.51) */
    LINK_PAGE_RX_DATA     = 0x49, /**< those bytes, as blocks (4.51)        */
    LINK_PAGE_SBUS_CTL    = 0x4A, /**< S.BUS out: CH17, CH18, frame counts (4.52) */
    LINK_PAGE_RX_PASS     = 0x4B, /**< a bus receiver's channels on the PWM outputs (4.55) */
    LINK_PAGE_BUSTEL_CTL  = 0x4C, /**< a telemetry sensor on a programming port (4.62) */
    LINK_PAGE_BUSTEL_DATA = 0x4D, /**< its current and voltage (4.62)       */
    LINK_PAGE_RX_FRAME    = 0x4E, /**< the newest frame decoded on the IOmcu (4.59) */
    LINK_PAGE_RX_FRAW     = 0x4F, /**< that frame's bytes (4.59)            */
    LINK_PAGE_BOARD       = 0x50, /**< which version of its board it is on, board 2; kept (4.61) */
    /* Frozen: the same numbers, layout and meaning under every major. */
    LINK_PAGE_UPDATE_CTL  = 0xF0, /**< the IOmcu's own firmware update */
    LINK_PAGE_UPDATE_DATA = 0xF1, /**< and the 64 bytes of the block in hand */
} link_page_id_t;

#endif /* RCBENCH_LINK_PAGE_IDS_H */
