/**
 * @file
 * @brief One receiver bus behind one interface: bytes in, frames out.
 *
 * rx_link.h reads the bytes of a receiver's bus from the IOmcu (RX_DATA,
 * docs/LinkRx.md) and feeds them, one at a time with the time each arrived,
 * to the rxbus_t of the bus in use.  A bus is a decoder with a character
 * time and a silence timeout; it reports each complete frame as an
 * rxbus_frame_t.  The S.BUS decoder (shared/rxbus/rxbus_sbus.c, on
 * protocols/sbus) is one bus behind it; SUMD (shared/rxbus/rxbus_sumd.c, on
 * protocols/sumd) and CRSF (shared/rxbus/rxbus_crsf.c, on protocols/crsf) are
 * others; EX Bus (shared/rxbus/rxbus_exbus.c, on protocols/exbus) is two buses,
 * one for each of its bauds.  PPM (shared/rxbus/rxbus_ppm.c, on
 * protocols/ppmin) is the one bus that is not a UART: its bytes are the
 * edges of the pin, 2 bytes each.  The wire numbers of the other buses are
 * fixed here, so a bus is added without a change to the link pages or the
 * setting.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RXBUS_H
#define RCBENCH_RXBUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Channels one frame holds at most. */
#define RXBUS_CH_MAX 16u
/** @brief Bytes of the newest frame a decoder keeps for the raw view: the
 *         longest SUMD frame is 69 bytes. */
#define RXBUS_RAW_MAX 72u

/**
 * @brief The buses, numbered as RX_CTL's OPEN takes them (docs/LinkRx.md).
 */
typedef enum {
    RXBUS_SBUS = 0,       /**< S.BUS, 100000 baud, 8E2, inverted            */
    RXBUS_IBUS,           /**< iBUS, 115200 baud                            */
    RXBUS_SUMD,           /**< SUMD, 115200 baud                            */
    RXBUS_CRSF,           /**< CRSF, 416666 baud                            */
    RXBUS_SRXL2,          /**< SRXL2, 115200 baud, receive only             */
    RXBUS_EXBUS,          /**< EX Bus, 125000 baud                          */
    RXBUS_EXBUS_FAST,     /**< EX Bus, 250000 baud                          */
    RXBUS_PPM,            /**< PPM sum signal, the pin's edges (IOmcu 4.57) */
    RXBUS_COUNT           /**< buses on the wire                            */
} rxbus_id_t;

/**
 * @brief The values of the rx_bus setting: 0 lets the panel find the bus,
 *        a bus's id plus 1 chooses it.  AUTO is stored and shown; until the
 *        panel can find a bus it opens S.BUS (rxbus_resolve()).
 */
#define RXBUS_CHOICE_AUTO 0u

/** @brief One decoded frame. */
typedef struct {
    uint16_t us[RXBUS_CH_MAX]; /**< the channels, as pulse widths, us      */
    uint16_t raw[RXBUS_CH_MAX]; /**< the channels as the bus carries them
                                     (S.BUS: 0 to 2047); only if has_raw  */
    bool     has_raw;          /**< raw holds the bus's own values: S.BUS  */
    uint8_t  n;                /**< channels held in us, 0 to 16           */
    uint8_t  n_sent;           /**< channels the frame carries: more than n
                                    on a SUMD frame of over 16 channels   */
    bool     ch17;             /**< the digital channel 17                 */
    bool     ch18;             /**< the digital channel 18                 */
    bool     failsafe;         /**< the receiver sends its failsafe values */
    bool     frame_lost;       /**< the receiver lost a frame              */
} rxbus_frame_t;

/** @brief The receiver's own report of its radio link, where the bus has one. */
typedef struct {
    int16_t rssi_dbm; /**< received signal strength, dBm, 0 to -255      */
    uint8_t lq;       /**< link quality, %                               */
    int8_t  snr;      /**< signal to noise ratio, dB                     */
} rxbus_link_t;

/** @brief What a decoder counted. */
typedef struct {
    uint32_t frames;   /**< complete frames                                */
    uint32_t resyncs;  /**< bytes dropped looking for a frame start; for
                            S.BUS a frame a gap cut counts 1, for PPM each
                            edge refused and each frame cut               */
    uint32_t bad_tail; /**< right header and length, wrong tail            */
    uint32_t cut;      /**< frames cut by a lost or dropped record: PPM only,
                            0 on the other buses                            */
} rxbus_stats_t;

/** @brief A receiver bus: an id and its decoder's operations. */
typedef struct rxbus rxbus_t;

/** @brief What a bus implements. */
typedef struct {
    /**
     * @brief Takes one byte.
     * @param b      The bus.
     * @param byte   The byte.
     * @param now_us The 32-bit microsecond time it arrived, wrapping.
     * @param out    Receives the frame when one completes.
     * @return true when @p out holds a frame.
     */
    bool (*byte)(rxbus_t *b, uint8_t byte, uint32_t now_us,
                 rxbus_frame_t *out);
    /** @brief Forgets the half-collected frame; the counters stay. */
    void (*resync)(rxbus_t *b);
    /** @brief Forgets everything, the counters included. */
    void (*reset)(rxbus_t *b);
    /** @brief Reads the counters. */
    void (*stats)(const rxbus_t *b, rxbus_stats_t *out);
    /**
     * @brief Copies the newest complete frame's bytes.
     * @return Bytes copied, 0 to @p max.
     */
    unsigned (*raw)(const rxbus_t *b, uint8_t *out, unsigned max);
    /**
     * @brief Reads the newest link report the bus carries beside its
     *        channels.  NULL for a bus that has none.  The bus does not age
     *        the report: it has no clock but the line's stamps, which stop
     *        with the bytes; the caller counts the time since @p seq changed.
     * @param b   The bus.
     * @param out Receives the report; left alone while none came.
     * @param seq Receives a number that changes with every report and is 0
     *            while none came since the reset.
     * @return true when a report came since the reset.
     */
    bool (*link)(const rxbus_t *b, rxbus_link_t *out, uint32_t *seq);
} rxbus_ops_t;

/** @brief A bus: its id and what it implements. */
struct rxbus {
    rxbus_id_t id;           /**< which bus                              */
    const rxbus_ops_t *ops;  /**< its decoder                            */
};

/**
 * @brief Milliseconds without a frame after which a bus is called silent.
 * @param id The bus.
 * @return 100 for S.BUS, iBUS, SUMD, SRXL2 and PPM, 250 for CRSF, 200 for
 *         EX Bus; 100 for an id past the table.
 */
uint32_t rxbus_silent_ms(rxbus_id_t id);

/**
 * @brief The time one character takes on a bus's line.
 * @param id The bus.
 * @return us, rounded up: 120 for S.BUS (12 bits at 100000 baud), 87 for
 *         iBUS (10 bits at 115200 baud); 0 for PPM, whose bytes are not
 *         characters and carry no time, and for an id past the table.
 */
uint32_t rxbus_char_us(rxbus_id_t id);

/**
 * @brief The silence inside one frame that ends it, if the bus has one.
 * @param id The bus.
 * @return us: 2000 for S.BUS, 1000 for SUMD; 0 for a bus that is framed by
 *         its length and CRC alone, for PPM (its sync slot frames it) and
 *         for an id past the table.
 */
uint32_t rxbus_gap_us(rxbus_id_t id);

/**
 * @brief Whether the decoder's last counter counts wrong CRCs.
 * @param id The bus.
 * @return true for SUMD; false for S.BUS, whose counter is wrong footers,
 *         and for an id past the table.
 */
bool rxbus_tail_is_crc(rxbus_id_t id);

/**
 * @brief Whether a bus's frames carry the two digital channels 17 and 18.
 * @param id The bus.
 * @return true for S.BUS; false for the others and for an id past the table.
 */
bool rxbus_digital(rxbus_id_t id);

/**
 * @brief Whether a bus carries a link report of its own (rxbus_ops_t::link).
 * @param id The bus.
 * @return true for CRSF; false for the others and for an id past the table.
 */
bool rxbus_has_link(rxbus_id_t id);

/**
 * @brief Whether a bus's raw view holds widths and not line bytes.
 * @param id The bus.
 * @return true for PPM: its raw bytes are, for each of the n slots, 2 bytes
 *         of width in us (low byte first), then 2 bytes of the sync slot's
 *         width, 2 bytes of the mark's width and 1 byte of polarity (1: the
 *         mark is the low level), 5 + 2 * n bytes; the screen prints them as
 *         numbers.  false for the others and for an id past the table.
 */
bool rxbus_raw_widths(rxbus_id_t id);

/**
 * @brief Whether an IOmcu of link 4.59 decodes the bus itself when the panel
 *        asks (LINK_RX_BUS_FRAMES): the buses whose frames can come faster
 *        than RX_DATA carries them.  Inline, so an image that only refuses
 *        the ask does not link the buses' table.
 * @param id The bus.
 * @return true for SUMD and CRSF; false for the others and for an id past the
 *         table.
 */
static inline bool rxbus_on_iomcu(rxbus_id_t id)
{
    return id == RXBUS_SUMD || id == RXBUS_CRSF;
}

/**
 * @brief Whether RX_PASS drives the PWM outputs from the bus: the one list the
 *        IOmcu's page, the panel's link module and the RECEIVER screen judge
 *        an ON by.  Inline, as rxbus_on_iomcu().
 * @param id The bus.
 * @return true for S.BUS, SUMD, PPM (IOmcu of link 4.58) and CRSF (4.60);
 *         false for the others and for an id past the table.
 */
static inline bool rxbus_on_outputs(rxbus_id_t id)
{
    return id == RXBUS_SBUS || id == RXBUS_SUMD || id == RXBUS_CRSF
           || id == RXBUS_PPM;
}

/**
 * @brief The name the screen shows.
 * @param id The bus.
 * @return "S.BUS", "IBUS" ..., "EX125" and "EX250" for the two EX Bus
 *         rates, "PPM", or "?" for an id past the table.
 */
const char *rxbus_name(rxbus_id_t id);

/**
 * @brief Whether the panel decodes a bus.
 * @param id The bus.
 * @return true for S.BUS, SUMD, CRSF, the two EX Bus rates and PPM; false for
 *         the others until their decoders exist.
 */
bool rxbus_decoded(rxbus_id_t id);

/**
 * @brief The bus an rx_bus setting value opens.
 * @param choice RXBUS_CHOICE_AUTO or a bus's id plus 1.
 * @return The bus; S.BUS for AUTO and for a value that is not a decoded bus.
 *         PPM is a decoded bus here; whether the IOmcu takes it is
 *         rx_link_has_ppm()'s to say.
 */
rxbus_id_t rxbus_resolve(unsigned choice);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RXBUS_H */
