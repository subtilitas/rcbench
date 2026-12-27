/**
 * @file
 * @brief The map of up to 4 INA3221 parts: the SENSE_MAP, SENSE_WIN_A,
 *        SENSE_WIN_B and SENSE_LIMIT pages (0x35, 0x37, 0x38, 0x36).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_SENSE_MAP_H
#define RCBENCH_LINK_PAGES_SENSE_MAP_H

/**
 * @brief The first minor that serves SENSE_MAP, SENSE_WIN_A and SENSE_WIN_B: up
 * to 4 INA3221 parts, 12 channels.
 *
 * An older minor refuses the three pages with LINK_NACK_BAD_PAGE and reads one
 * INA3221 from SENSE registers 8 to 10.
 */
#define LINK_MINOR_SENSE_MAP 25u

/**
 * @brief The first minor that serves SENSE_LIMIT.
 *
 * An older minor refuses the page with LINK_NACK_BAD_PAGE and checks no limit.
 */
#define LINK_MINOR_SENSE_LIMIT 27u

/**
 * @brief The first minor whose SENSE_MAP page takes the WATCH values of a
 * board's own supply rails: LINK_SM_WATCH_RAIL_A, LINK_SM_WATCH_RAIL_B and
 * LINK_SM_WATCH_PROG_5V, the three channels the rbmod carrier solders.  On
 * that carrier the page refuses any other value for them, and a map without
 * the carrier's INA3221 (board_fix.h).
 *
 * An older minor refuses a map with those values with LINK_NACK_BAD_VALUE.
 */
#define LINK_MINOR_SENSE_RAILS 33u

/* --- the SENSE_MAP page (protocol 4.25): up to four INA3221 parts on the
 *     sensor bus, at 0x40 to 0x43, three channels each.  Channel c is
 *     part a's channel ch for c = 3 a + ch - 1, so 0 to 11.
 *
 *     ENABLE bit a: the part at 0x40 + a is fitted.  FAST: the channel
 *     read every 1ms, whose last four windows SERVO_WIN carries and
 *     on which SERVO_SENSE times a move; 0xFF (LINK_SM_FAST_NONE) none.
 *     SHUNT[c]: channel c's shunt in 0.1mOhm, 50 to 10000, 0 = the
 *     channel is off and never read.  WATCH[c]: what channel c measures,
 *     for the panel's screens and logs; the IOmcu keeps it, and sets
 *     IDENTITY's SERVO_SENSE capability while a channel it reads watches
 *     an output, a programming port or a rail.  On a board that solders
 *     an INA3221 (the rbmod carrier) its part is fitted and its channels'
 *     WATCH are the board's: a write that changes either is refused with
 *     BAD_VALUE (4.33).
 *
 *     Registers 0 to 25 are kept in the IOmcu's flash.  A write lies
 *     within them: one that reaches register 26 is refused with
 *     READ_ONLY.  The registers written are merged into the map and the
 *     whole map judged; a map refused leaves every register as it was.
 *     Refused with BAD_VALUE: ENABLE above 15; FAST not 0xFF and past 11,
 *     on a part not fitted or on a channel whose SHUNT is 0; a SHUNT not 0
 *     outside 50 to 10000; a WATCH value outside the list below; a fitted
 *     part with all three SHUNT 0; a fitted part on the address of the
 *     INA228 while SENSE enables it; any change while the bank drives.
 *     A part not fitted keeps the values written for it, judged by range
 *     alone.
 *
 *     ID[a] (read only): the die ID part a answered at its last probe, 0
 *     before one.  FLAGS (read only): bit a part a online; bit 4 + a part
 *     a answered with another identity; bit 8 (LINK_SM_IN_FORCE) the map
 *     has been written and is kept; bit 9 (LINK_SM_DERIVED) it has never
 *     been written and is SENSE's one part (below).
 *
 *     SENSE and the map.  Until the map is first written it is derived
 *     from SENSE: ENABLE bit 1 fits the part at SENSE's I3221_ADDR, each
 *     channel in I3221_CHANNELS has SENSE's shunt, FAST is that part's
 *     CH1 when it is read, and nothing is watched.  Once written, SENSE's
 *     ENABLE bit 1 and registers 8 to 10 mirror the map: bit 1 set while
 *     a part is fitted; I3221_ADDR the mirror part -- FAST's part, or
 *     the lowest fitted part while FAST is 0xFF; I3221_SHUNT_DMOHM that
 *     part's CH1 shunt, or its first one not 0; I3221_CHANNELS its
 *     channels with a shunt.  A SENSE write that would change bit 1 or
 *     registers 8 to 10 is then refused with BAD_VALUE.  SERVO_SENSE's
 *     registers 0 to 11 are the mirror part's three channels, and a
 *     capture's channel 1 (LINK_SS_CAP_CH) is FAST. */
enum {
    LINK_SM_ENABLE   = 0,    /**< bit a: the part at 0x40 + a is fitted */
    LINK_SM_FAST     = 1,    /**< the 1kHz channel, or LINK_SM_FAST_NONE */
    LINK_SM_SHUNT_0  = 2,    /**< SHUNT[c] at 2 + c                      */
    LINK_SM_WATCH_0  = 14,   /**< WATCH[c] at 14 + c                     */
    LINK_SM_KEPT     = 26,   /**< registers 0 to 25 are kept; read only
                                  from here                              */
    LINK_SM_ID_0     = 26,   /**< ID[a] at 26 + a                        */
    LINK_SM_FLAGS    = 30,   /**< online, other identity, map's origin */
    LINK_SM_RESERVED_31 = 31, /**< reads 0 */
    LINK_SM_COUNT    = 32,
};
#define LINK_SM_PARTS        4u  /**< INA3221 parts, 0x40 to 0x43 */
#define LINK_SM_CHANNELS    12u  /**< channels, three a part */
/** @brief Channel @p c's SHUNT register. */
#define LINK_SM_SHUNT(c)    ((unsigned)LINK_SM_SHUNT_0 + (unsigned)(c))
/** @brief Channel @p c's WATCH register. */
#define LINK_SM_WATCH(c)    ((unsigned)LINK_SM_WATCH_0 + (unsigned)(c))
/** @brief Part @p a's ID register. */
#define LINK_SM_ID(a)       ((unsigned)LINK_SM_ID_0 + (unsigned)(a))
#define LINK_SM_FIT_ALL     0x000Fu  /**< every part fitted */
#define LINK_SM_FAST_NONE   0x00FFu  /**< FAST: no channel */
#define LINK_SM_DMOHM_MIN   50u  /**< a shunt not 0, 0.1mOhm, lowest */
#define LINK_SM_DMOHM_MAX   10000u  /**< a shunt, 0.1mOhm, highest */
/** @brief WATCH values. */
#define LINK_SM_WATCH_NONE    0x00u
/**
 * @brief Output channel n, 0..15: 0x01 to 0x08 for channels 1 to 8, and
 *        (protocol 4.41) 0x40 to 0x47 for channels 9 to 16.
 *
 * 0x09 to 0x0F are free and 0x10 is LINK_SM_WATCH_PORT(0), so the second
 * half starts a range of its own.  An IOmcu older than 4.41 refuses 0x40
 * to 0x47 with BAD_VALUE.
 */
#define LINK_SM_WATCH_OUT(n) \
    (((unsigned)(n) < 8u) ? (0x01u + (unsigned)(n)) \
                          : (LINK_SM_WATCH_OUT_HI + (unsigned)(n) - 8u))
/** @brief WATCH value of output channel 9 (4.41); 16 is 7 above it. */
#define LINK_SM_WATCH_OUT_HI  0x40u
/** @brief Programming port n, 0..3. */
#define LINK_SM_WATCH_PORT(n) (0x10u + (unsigned)(n))
#define LINK_SM_WATCH_SUPPLY  0x20u     /**< WATCH value: the supply */
/** @brief WATCH value (4.33): servo rail A of a board that solders an
 *         INA3221 on its rails; the rbmod carrier's VCC_SERVOPORT_A, PWM03
 *         and PWM04. */
#define LINK_SM_WATCH_RAIL_A  0x30u
/** @brief WATCH value (4.33): servo rail B; the carrier's
 *         VCC_SERVOPORT_B, PWM01 and PWM02. */
#define LINK_SM_WATCH_RAIL_B  0x31u
/** @brief WATCH value (4.33): the programming ports' own 5V; the
 *         carrier's VCC_PROGPORT, PROGP01 to PROGP04. */
#define LINK_SM_WATCH_PROG_5V 0x32u
/** @brief FLAGS' bits. */
#define LINK_SM_ONLINE(a)    (1u << (unsigned)(a))
/** @brief FLAGS: part @p a answered with another identity. */
#define LINK_SM_ID_WRONG(a)  (1u << (4u + (unsigned)(a)))
/** @brief FLAGS: the map has been written and is kept. */
#define LINK_SM_IN_FORCE     0x0100u
#define LINK_SM_DERIVED      0x0200u  /**< FLAGS: the map is SENSE's one part */

/**
 * @brief The output channel a WATCH value names, 0..15, or -1 for a value
 *        that names none.
 *
 * @param w A WATCH value.
 * @return The output channel, 0 to 15, or -1.
 */
static inline int link_sm_watch_out_of(unsigned w)
{
    if (w >= LINK_SM_WATCH_OUT(0u) && w <= LINK_SM_WATCH_OUT(7u)) {
        return (int)(w - LINK_SM_WATCH_OUT(0u));
    }
    if (w >= LINK_SM_WATCH_OUT(8u) && w <= LINK_SM_WATCH_OUT(15u)) {
        return (int)(w - LINK_SM_WATCH_OUT(8u)) + 8;
    }
    return -1;
}

/* --- the SENSE_WIN_A and SENSE_WIN_B pages (protocol 4.25): every
 *     channel's last complete 50ms window, channels 0 to 5 on A and 6 to
 *     11 on B.  Read only: every write is refused with READ_ONLY.
 *
 *     WINDOW is the window's number, SERVO_SENSE's WINDOW.  FLAGS: bit a
 *     part a online, on both pages; bit 8 (LINK_SX_HAVE) a window has
 *     closed under the set-up in force.  Then six entries of five
 *     registers, entry k from register 2 + 5 k the page's channel k: mean
 *     and highest current in mA, signed; mean and lowest bus voltage in
 *     mV; the entry's flags -- bit 0 current samples, bit 1 voltage
 *     samples, bit 2 a current sample at the top of the range, bit 3 one
 *     at the bottom.  A clipped sample is left out of the figures, as on
 *     SERVO_SENSE.  A channel off, or of a part not online, reads 0
 *     throughout.  Rates: FAST every 1ms; every other channel with a
 *     shunt in turn, one a 1ms tick (1000 / n Hz for n of them, 90.9Hz
 *     with 11); each bus voltage every 24ms.  Not kept. */
enum {
    LINK_SX_WINDOW   = 0, /**< the window's number, as SERVO_SENSE's */
    LINK_SX_FLAGS    = 1, /**< bit a: part a online; LINK_SX_HAVE */
    LINK_SX_ENTRIES  = 2, /**< entry k's registers start at 2 + 5 k */
    LINK_SX_COUNT    = 32,
};
#define LINK_SX_PER_PAGE 6u  /**< channels a page carries */
/**
 * @brief Register offsets within one entry of the SENSE_WIN_A and SENSE_WIN_B
 * pages.
 */
enum {
    LINK_SX_E_MEAN_MA = 0,   /**< signed -- read as int16_t              */
    LINK_SX_E_MAX_MA  = 1,   /**< signed                                 */
    LINK_SX_E_MEAN_MV = 2,   /**< mean bus voltage, mV */
    LINK_SX_E_MIN_MV  = 3,   /**< lowest bus voltage, mV */
    LINK_SX_E_FLAGS   = 4,   /**< LINK_SX_E_ bits */
    LINK_SX_E_STRIDE  = 5,   /**< registers an entry */
};
/** @brief Register @p r of the page's entry @p k (channel 6 * page + k). */
#define LINK_SX_E(k, r) \
    ((unsigned)LINK_SX_ENTRIES + (unsigned)(k) * LINK_SX_E_STRIDE + (unsigned)(r))
/** @brief FLAGS: a window has closed under the set-up. */
#define LINK_SX_HAVE        0x0100u
#define LINK_SX_E_CURRENT   0x0001u  /**< the entry holds current samples */
#define LINK_SX_E_VOLTAGE   0x0002u  /**< the entry holds voltage samples */
/** @brief A current sample at the top of the range. */
#define LINK_SX_E_CLIP_HI   0x0004u
/** @brief A current sample at the bottom of the range. */
#define LINK_SX_E_CLIP_LO   0x0008u

/* --- the SENSE_LIMIT page (protocol 4.27): a current limit for each of
 *     SENSE_MAP's 12 channels, and the windows that passed them.  An
 *     alert only: a limit passed stops nothing and drives nothing.
 *
 *     LIMIT_MA[c] (registers 0 to 11): channel c's limit in mA, 1 to
 *     32767; 0 = none.  Kept in the IOmcu's flash.  A write lies within
 *     them: one that reaches register 12 is refused with READ_ONLY, a
 *     value above 32767 with BAD_VALUE, and a refused write stores none
 *     of its registers.  Taken in any bank state.
 *
 *     Core 1 judges each channel's window once, as it closes
 *     (sense_window_over()): over when its highest current, in mA as
 *     SENSE_WIN shows it, is above the limit, or when a sample read the
 *     top of the range and that top, unrounded, is above the limit.  A
 *     negative current is never over, nor a channel off or of a part not
 *     online at the close.  Core 0 adds what core 1 counted at each
 *     snapshot, so no window is missed however late it takes one.
 *
 *     OVER (register 12, read only): bit c set when a window of channel c
 *     was over since the last read of this register.  A read that covers
 *     register 12 clears it after the reply is filled; a reply lost on
 *     the link loses those bits, which OVER_COUNT still counts.
 *     OVER_COUNT (register 13, read only): channel windows over, modulo
 *     65536, since the IOmcu started.  Registers 14 and 15 are reserved:
 *     they read 0. */
enum {
    LINK_SL_LIMIT_0    = 0,     /**< LIMIT_MA[c] at c                    */
    LINK_SL_KEPT       = 12,    /**< registers 0 to 11 are kept          */
    LINK_SL_OVER       = 12,    /**< bit c: channel c over since the last
                                     read */
    LINK_SL_OVER_COUNT = 13,
    LINK_SL_COUNT      = 16,
};
#define LINK_SL_MA_MAX 32767u  /**< the highest LIMIT_MA */

#endif /* RCBENCH_LINK_PAGES_SENSE_MAP_H */
