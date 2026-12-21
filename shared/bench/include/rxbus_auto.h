/**
 * @file
 * @brief AUTO: finds the receiver's bus by trying each bus in a fixed order.
 *
 * The line is opened at one bus's baud, character format and input level, and
 * the decoder of that bus is fed the bytes.  A bus is found when its decoder
 * takes RXBUS_AUTO_FRAMES frames within RXBUS_AUTO_DWELL_MS of the line being
 * open on it and the frames that failed their tail are few; frames count only
 * when their header and checksum are the bus's own, so SUMD and iBUS, which share 115200 baud 8N1, are told apart by their
 * frames and not by the baud.  A bus that gives no such frames in the dwell
 * is left for the next one in the order.
 *
 * The order is S.BUS, SUMD, CRSF, EX Bus at 250000 baud, EX Bus at 125000
 * baud, PPM: the buses the panel decodes (rxbus_decoded()), in that order, so a
 * bus that is added takes its place without a change here.  PPM is in the
 * order only while the IOmcu takes it (rx_link_has_ppm(), link 4.57 or later).
 * After the last the order starts again at the first.  A bus that is found is
 * kept until its decoder's silence has lasted RXBUS_AUTO_LOSS_MS; the search
 * then starts again at the first bus of the order.
 *
 * Evidence is counted for each trial: the decoder's frame and bad-tail counts
 * are noted when the line is first seen open on the bus tried, and only the
 * frames after that count.  A return to the bus that was found before, with
 * the line still open on it, starts from zero as any other trial does.
 *
 * The machine runs on the panel's clock.  It asks for a bus; the line takes
 * its own time to close and open, and the dwell counts from the moment the
 * IOmcu reports the line open on the bus asked.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RXBUS_AUTO_H
#define RCBENCH_RXBUS_AUTO_H

#include <stdbool.h>
#include <stdint.h>

#include "rxbus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The bus byte of the screen's ask that stands for AUTO. */
#define RXBUS_AUTO_ASK 0xFFu
/** @brief How long one bus is tried, from the line open on it, ms. */
#define RXBUS_AUTO_DWELL_MS 600u
/** @brief Frames of its own a bus must give within the dwell to be found. */
#define RXBUS_AUTO_FRAMES 3u
/** @brief A bus is found only while its frames outnumber the frames with a
 *         wrong tail or checksum by this factor or more: S.BUS carries no
 *         checksum, and a line read at the wrong baud gives a frame with a
 *         right start and a wrong tail much more often than a right one. */
#define RXBUS_AUTO_BAD_RATIO 8u
/** @brief Silence of a found bus after which the search starts again, ms,
 *         counted from the decoder's own silence timeout. */
#define RXBUS_AUTO_LOSS_MS 2000u

/** @brief What the machine is doing. */
typedef enum {
    RXBUS_AUTO_OFF = 0,  /**< not asked for                                  */
    RXBUS_AUTO_TRYING,   /**< looking: the bus asked is on trial             */
    RXBUS_AUTO_FOUND     /**< a bus gave its frames and is kept              */
} rxbus_auto_state_t;

/** @brief What the machine is told every pass. */
typedef struct {
    uint32_t now_ms;   /**< the panel's clock, ms, wrapping                  */
    bool     running;  /**< the IOmcu reports the line open on the bus asked */
    uint32_t frames;   /**< frames the decoder took since the line opened    */
    uint32_t bad;      /**< frames with a right start and a wrong tail or
                            checksum since the line opened                  */
    bool     silent;   /**< the decoder's silence timeout has passed         */
    bool     ppm;      /**< the IOmcu takes PPM (rx_link_has_ppm()): PPM is
                            the last bus of the order                       */
} rxbus_auto_in_t;

/** @brief The machine. */
typedef struct {
    uint8_t  state;      /**< a rxbus_auto_state_t                           */
    uint8_t  idx;        /**< the place in the order of the bus asked        */
    bool     counting;   /**< the dwell's clock runs                         */
    uint32_t start_ms;   /**< when the line was first seen open on this bus  */
    uint32_t base_frames; /**< the decoder's frame count when this trial began */
    uint32_t base_bad;   /**< its count of bad tails then                     */
    bool     silent_on;  /**< a found bus is silent                          */
    uint32_t silent_ms;  /**< since when                                     */
    uint32_t tried;      /**< buses given up on since the reset              */
    bool     ppm;        /**< the order holds PPM, as of the last step       */
} rxbus_auto_t;

/**
 * @brief Buses in the order.
 * @param ppm The IOmcu takes PPM.
 * @return The buses the panel decodes: 5 with S.BUS, SUMD, CRSF and the two
 *         EX Bus rates, 6 with PPM.
 */
unsigned rxbus_auto_count(bool ppm);

/**
 * @brief A place in the order.
 * @param i   0 to rxbus_auto_count() - 1.
 * @param ppm The IOmcu takes PPM.
 * @return The bus; S.BUS past the end.
 */
rxbus_id_t rxbus_auto_at(unsigned i, bool ppm);

/**
 * @brief Starts afresh: the first bus of the order, on trial.  The state is
 *        OFF until the first step.
 * @param a The machine.
 */
void rxbus_auto_reset(rxbus_auto_t *a);

/**
 * @brief Stands still: the line is parked.  No time counts and no bus is
 *        given up while it is; the state and the bus asked stay as they are.
 * @param a The machine.
 */
void rxbus_auto_hold(rxbus_auto_t *a);

/**
 * @brief The bus to ask for now.
 * @param a The machine.
 * @return A bus of the order.
 */
rxbus_id_t rxbus_auto_bus(const rxbus_auto_t *a);

/**
 * @brief One pass.
 * @param a  The machine.
 * @param in What the pass saw.
 * @return The bus to ask for after the pass.
 */
rxbus_id_t rxbus_auto_step(rxbus_auto_t *a, const rxbus_auto_in_t *in);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RXBUS_AUTO_H */
