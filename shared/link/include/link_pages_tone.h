/**
 * @file
 * @brief The TONE page (0x2D): the beeps of an ESC (electronic speed
 *        controller), heard on one motor phase.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_TONE_H
#define RCBENCH_LINK_PAGES_TONE_H

/**
 * @brief The first minor whose TONE page refuses a tap on a busy pin with
 * LINK_NACK_BUSY: a pin SUPPLY, SENSE, PROG or an output holds, or a capture
 * the wiring cannot start for now.
 *
 * BAD_VALUE is left for a set-up no freed pin makes good.  Minor 16 and older
 * refuse both with LINK_NACK_BAD_VALUE.
 */
#define LINK_MINOR_TONE_BUSY 17u

/* --- the TONE page (protocol 4.8): the beeps of an ESC (electronic speed
 *     controller), heard on one motor phase.  One GPIO reads the phase
 *     through a series resistor and a zener clamp; a PIO (programmable
 *     input/output) state machine stamps its edges at 26.7ns, and
 *     protocols/phase_tap/tone.c turns them into beeps and their pitch.
 *
 *     ENABLE to F_MAX_HZ are one frame and SPLIT_PCT to register 7 the
 *     next.  ENABLE bit 0 runs the tap.  PIN is the GPIO.  F_MIN_HZ and
 *     F_MAX_HZ bound the tones heard: 50 to 2000Hz, and F_MIN_HZ + 1 to
 *     6900Hz (EVT_FREQ_DHZ holds 0.1Hz in 16 bits, to 6553.5Hz).
 *     SPLIT_PCT is how far a pitch moves, in percent, to start a new beep
 *     without a silence: 0 splits on silence only, 50 at most.  GAP_MS is
 *     the silence that ends a beep, 1 to 100ms and at least the period of
 *     F_MIN_HZ.  MIN_PERIODS is how many tone periods make a beep, 1 to
 *     64.  Register 7 reads 0 and takes only 0.
 *
 *     Refused with BAD_VALUE: a value out of its range, a combination the
 *     detector refuses (tone_init()), and, while the tap is enabled, a pin
 *     past the bank, one the board reserves, or an ADC (analog to digital
 *     converter) pin: GP26 to GP29 on the RP2350A and GP40 to GP47 on the
 *     RP2354B, rated IOVDD + 0.5V and not fault tolerant, and any pin on
 *     an IOmcu whose core 1 did not start at boot: no capture runs
 *     before a restart.  Refused with
 *     BUSY (since 4.17, BAD_VALUE before): while the tap is enabled, a pin
 *     bound to an output or held by the SENSE, SUPPLY or PROG page, and a
 *     capture the wiring cannot start for now -- core 1 in a pass, or no
 *     PIO state machine or DMA channel left.  Freed, the same write is
 *     taken.  The pin is no output's while the tap
 *     is enabled, and an OUTPUTS write that binds it is refused, as are a
 *     SENSE or SUPPLY write that takes it.  A change is taken armed or
 *     not: the tap is an input and drives nothing.
 *
 *     FLAGS onwards are read only: FLAGS (link_tone_flag_t); WINDOW, the
 *     detector's 8ms windows counted modulo 65536; WIN_FREQ_DHZ, the last
 *     window's tone in 0.1Hz, 0 with no tone; WIN_PERIODS, the periods in
 *     it.
 *
 *     The IOmcu keeps the last LINK_TN_RING beeps and numbers them
 *     from 1 to 65535, then from 1 again.  BEEP_HEAD is the newest number,
 *     0 before the first beep.  EVT_SEL names the beep that EVT_SEQ to
 *     EVT_FLAGS show.  It is the one writable register after register 7,
 *     it is not kept, and a read does not consume a beep, so a reply lost
 *     on the link loses nothing.  EVT_SEQ equals EVT_SEL while that beep is
 *     in the ring; when it has left the ring, or has not happened yet,
 *     EVT_SEQ and registers 15 to 21 read 0.  EVT_START_MS is the beep's
 *     first rise in ms since the capture started (ENABLE written 1, or PIN
 *     changed while enabled), 32 bit, low register first (49.7 days);
 *     EVT_LEN_DMS its length to its last edge in 0.1ms, to 6553.5ms;
 *     EVT_FREQ_DHZ its mean pitch in 0.1Hz; EVT_BURSTS its bursts, to
 *     65535; EVT_CARRIER_HHZ the carrier it was chopped at in 100Hz
 *     steps, 0 unchopped.  A length, pitch, burst count or carrier past its
 *     register reads as the largest it holds.  EVT_FLAGS bit 0: the beep
 *     began at a pitch change with no silence before it; bit 1: it ended
 *     at one.
 *     LOST counts beeps dropped, modulo 65536: the detector's queue full,
 *     or the hand-over between the cores full.  GLITCHES counts lows the
 *     detector ignored as shorter than 500ns, modulo 65536.  The
 *     capture's 8us hold-off removes every low shorter than 8us before
 *     the detector sees it, so the register reads 0 on the tap.
 *
 *     The capture starts when the tap is enabled or its pin changes, and
 *     then empties the ring; the numbers go on.  Registers 0 to 6 are kept
 *     in the IOmcu's flash beside the SENSE set-up, and the tap starts
 *     at boot.  Nothing else is kept.
 *
 *     While the tap is disabled the pin is an input with its pull-down on,
 *     so a wire connected to nothing reads low.  The panel's read at
 *     20Hz is registers 8 to 23: a request and 4 data frames. */
enum {
    LINK_TN_ENABLE       = 0, /**< 1: the tap listens */
    LINK_TN_PIN          = 1, /**< the tap's GPIO */
    LINK_TN_F_MIN_HZ     = 2, /**< the lowest tone, Hz */
    LINK_TN_F_MAX_HZ     = 3, /**< the highest tone, Hz */
    LINK_TN_SPLIT_PCT    = 4, /**< the pitch change that splits a beep, % */
    LINK_TN_GAP_MS       = 5, /**< the silence that ends a beep, 1 to 100ms */
    LINK_TN_MIN_PERIODS  = 6,   /**< tone periods that make a beep, 1 to 64 */
    LINK_TN_RESERVED_7   = 7,   /**< reads 0; written 0                  */
    LINK_TN_FLAGS        = 8,   /**< read only from here                 */
    LINK_TN_WINDOW       = 9,   /**< 8ms windows, modulo 65536 */
    LINK_TN_WIN_FREQ_DHZ = 10,  /**< the last window's tone, 0.1Hz; 0 none */
    LINK_TN_WIN_PERIODS  = 11,  /**< the periods in it */
    LINK_TN_BEEP_HEAD    = 12,  /**< the newest beep's number; 0 none */
    LINK_TN_EVT_SEL      = 13,  /**< writable, not kept                  */
    LINK_TN_EVT_SEQ      = 14,  /**< EVT_SEL while the ring has it, else 0 */
    LINK_TN_EVT_START_LO = 15,  /**< ms since ENABLE, uint32_t, low first*/
    LINK_TN_EVT_START_HI = 16,  /**< its high half */
    LINK_TN_EVT_LEN_DMS  = 17,  /**< 0.1ms                               */
    LINK_TN_EVT_FREQ_DHZ = 18,  /**< 0.1Hz                               */
    LINK_TN_EVT_BURSTS   = 19,    /**< its bursts, 65535 at most */
    LINK_TN_EVT_CARRIER_HHZ = 20, /**< 100Hz steps; 0 unchopped          */
    LINK_TN_EVT_FLAGS    = 21,    /**< LINK_TN_EVT_ bits */
    LINK_TN_LOST         = 22,    /**< beeps dropped, modulo 65536 */
    LINK_TN_GLITCHES     = 23,    /**< lows under 500ns, modulo 65536 */
    LINK_TN_COUNT        = 24,
};
/**
 * @brief The set-up, ENABLE to register 6: what a write may change, and what
 * flash keeps.
 */
#define LINK_TN_CONFIG_COUNT 7u

/** @brief ENABLE's bit. */
#define LINK_TN_EN_TAP   0x01u

/** @brief The ranges a write is held to. */
#define LINK_TN_F_MIN_LO       50u
#define LINK_TN_F_MIN_HI     2000u  /**< F_MIN_HZ at most, Hz */
#define LINK_TN_F_MAX_HI     6900u  /**< F_MAX_HZ at most, Hz */
#define LINK_TN_SPLIT_MAX      50u  /**< SPLIT_PCT at most, percent */
#define LINK_TN_GAP_MS_MIN      1u  /**< GAP_MS at least, ms */
#define LINK_TN_GAP_MS_MAX    100u  /**< GAP_MS at most, ms */
#define LINK_TN_PERIODS_MIN     1u  /**< MIN_PERIODS at least */
#define LINK_TN_PERIODS_MAX    64u  /**< MIN_PERIODS at most */
/** @brief Beeps the IOmcu keeps. */
#define LINK_TN_RING           64u

/**
 * @brief The set-up before anything is written: the tap off, on GP22 (pad 29);
 * 400 to 6500Hz, 8% split, 3ms gap, 3 periods a beep.
 */
#define LINK_TN_DEFAULT_PIN        22u
#define LINK_TN_DEFAULT_F_MIN     400u  /**< F_MIN_HZ, Hz */
#define LINK_TN_DEFAULT_F_MAX    6500u  /**< F_MAX_HZ, Hz */
#define LINK_TN_DEFAULT_SPLIT       8u  /**< SPLIT_PCT, percent */
#define LINK_TN_DEFAULT_GAP_MS      3u  /**< GAP_MS, ms */
#define LINK_TN_DEFAULT_PERIODS     3u  /**< MIN_PERIODS */

/** @brief What the IOmcu says about the tap. */
typedef enum {
    /** @brief The PIO state machine and its DMA ring run on the pin. */
    LINK_TN_RUNNING     = 1u << 0,
    /**
     * @brief The tap is enabled and does not run: the pin is not free (a kept
     * set-up met a binding or a reservation at boot) or no PIO state machine
     * could take it.
     */
    LINK_TN_PIN_REFUSED = 1u << 1,
    /**
     * @brief The capture ring or the state machine's FIFO was overrun since the
     * capture started; the beep under way was cut at its last edge.
     *
     * Cleared when the capture starts again.
     */
    LINK_TN_OVERRUN     = 1u << 2,
    /** @brief A run of bursts is under way. */
    LINK_TN_BEEP        = 1u << 3,
    /** @brief The last window held a tone. */
    LINK_TN_TONE        = 1u << 4,
} link_tone_flag_t;

/** @brief EVT_FLAGS' bits, tone_beep_flag_t's. */
#define LINK_TN_EVT_AFTER_CHANGE  0x01u
#define LINK_TN_EVT_BEFORE_CHANGE 0x02u  /**< EVT_FLAGS bit 1 */

#endif /* RCBENCH_LINK_PAGES_TONE_H */
