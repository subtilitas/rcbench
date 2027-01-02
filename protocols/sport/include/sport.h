/**
 * @file
 * @brief S.Port (FrSky Smart Port): the poll of a master and the answer of a
 *        sensor.
 *
 * The master sends 0x7E and the ID byte of one sensor.  The sensor with that
 * ID answers with a frame of 8 bytes: the type, a data ID of 2 bytes, a value
 * of 4 bytes, both low byte first, and a check byte.  Behind the type a byte
 * 0x7E goes out as 0x7D 0x5E and 0x7D as 0x7D 0x5D.  One frame carries one
 * value.
 *
 * The module has no clock and no pin.  The README names the sources.  FrSky
 * and S.Port are names of their owner, used here only to say which sensors
 * the module reads.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef SPORT_H
#define SPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bits a second, 8 data bits, no parity, 1 stop bit, inverted. */
#define SPORT_BAUD 57600u
/** @brief The sensor IDs: 0 to 27. */
#define SPORT_IDS 28u
/** @brief Bytes of a poll. */
#define SPORT_POLL_BYTES 2u
/** @brief Bytes of a frame before stuffing. */
#define SPORT_FRAME_BYTES 8u
/** @brief Bytes of the longest answer: every byte behind the type stuffed. */
#define SPORT_ANSWER_MAX 15u
/** @brief Time from one poll to the next, ms, as a FrSky receiver keeps it. */
#define SPORT_POLL_MS 12u

/** @brief The byte that starts a poll. */
#define SPORT_START 0x7Eu
/** @brief The byte that marks a stuffed byte. */
#define SPORT_STUFF 0x7Du
/** @brief What a stuffed byte is changed by (exclusive or). */
#define SPORT_STUFF_XOR 0x20u
/** @brief Frame type: a value. */
#define SPORT_TYPE_VALUE 0x10u
/** @brief Frame type: the sensor has no new value. */
#define SPORT_TYPE_EMPTY 0x00u

/** @brief The first data ID of a current; 16 follow each other. */
#define SPORT_DATA_CURRENT 0x0200u
/** @brief The first data ID of a pack voltage; 16 follow each other. */
#define SPORT_DATA_VOLTAGE 0x0210u
/** @brief The part of a data ID that numbers the sensors of one kind. */
#define SPORT_DATA_INSTANCE 0x000Fu

/** @brief What the bytes of an answer come to. */
typedef enum {
    SPORT_MORE = 0,  /**< the frame is not whole yet                        */
    SPORT_VALUE,     /**< a value with a right check byte                   */
    SPORT_EMPTY,     /**< the sensor answers and has no new value           */
    SPORT_OTHER,     /**< a whole frame of a type this module does not read */
    SPORT_BAD_SUM,   /**< 8 bytes whose check byte is wrong                 */
    SPORT_BAD_FORM,  /**< a byte 0x7E or a broken stuffing inside the frame */
} sport_result_t;

/** @brief One value. */
typedef struct {
    uint16_t id;     /**< the data ID                                       */
    uint32_t value;  /**< the 32 bits as sent                               */
} sport_value_t;

/** @brief What a value measures. */
typedef enum {
    SPORT_KIND_OTHER = 0, /**< neither of the two                           */
    SPORT_KIND_CURRENT,   /**< a current                                    */
    SPORT_KIND_VOLTAGE,   /**< a pack voltage                               */
} sport_kind_t;

/** @brief The frame being received. */
typedef struct {
    uint8_t byte[SPORT_FRAME_BYTES]; /**< the bytes, stuffing removed       */
    uint8_t n;                       /**< how many                          */
    bool    stuffed;                 /**< the last byte was 0x7D            */
    bool    over;                    /**< the frame has ended               */
} sport_rx_t;

/**
 * @brief The ID byte of a sensor: the ID in bits 0 to 4 and 3 check bits.
 * @param id  0 to SPORT_IDS - 1
 * @param out takes the byte
 * @return false for an ID past the last one or a NULL
 */
bool sport_id_byte(uint8_t id, uint8_t *out);

/**
 * @brief The ID in an ID byte.
 * @param byte the byte on the wire
 * @param id   takes 0 to SPORT_IDS - 1
 * @return false for wrong check bits, an ID past the last one or a NULL
 */
bool sport_id_of(uint8_t byte, uint8_t *id);

/**
 * @brief The poll of one sensor.
 * @param id  0 to SPORT_IDS - 1
 * @param out takes SPORT_POLL_BYTES bytes
 * @return false for an ID past the last one or a NULL
 */
bool sport_poll(uint8_t id, uint8_t out[SPORT_POLL_BYTES]);

/**
 * @brief Start to receive the answer of a poll.
 * @param rx the frame
 */
void sport_rx_start(sport_rx_t *rx);

/**
 * @brief One byte of the answer.
 * @param rx   the frame, started with sport_rx_start()
 * @param byte the byte as received
 * @param out  takes the value of a SPORT_VALUE; left alone otherwise
 * @return SPORT_MORE until the frame ends, then what it is, once; SPORT_MORE
 *         for every byte after the end
 */
sport_result_t sport_rx_feed(sport_rx_t *rx, uint8_t byte, sport_value_t *out);

/**
 * @brief What a data ID measures.
 * @param id the data ID
 * @return the kind
 */
sport_kind_t sport_kind(uint16_t id);

/**
 * @brief A current in 10mA; the wire counts 0.1A, signed.
 * @param v  the answer of a sensor, as decoded
 * @param ca takes the current
 * @return false for another kind, or a current that 16 bits do not hold
 *         (past 327.6A)
 */
bool sport_current_ca(const sport_value_t *v, int16_t *ca);

/**
 * @brief A voltage in 10mV, the count of the wire.
 * @param v  the answer of a sensor, as decoded
 * @param cv takes the voltage
 * @return false for another kind, or a voltage past 655.35V
 */
bool sport_voltage_cv(const sport_value_t *v, uint16_t *cv);

/**
 * @brief An answer as a sensor sends it: for tests and for a simulated
 *        sensor.
 * @param type the frame type
 * @param id   the data ID
 * @param value the 32 bits
 * @param out  takes up to SPORT_ANSWER_MAX bytes
 * @return the bytes written
 */
size_t sport_answer(uint8_t type, uint16_t id, uint32_t value,
                    uint8_t out[SPORT_ANSWER_MAX]);

#ifdef __cplusplus
}
#endif

#endif /* SPORT_H */
