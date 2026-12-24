/**
 * @file
 * @brief Whether an IOmcu that runs the generic image sits on the rbmod
 *        carrier, from what the panel reads over the link.
 *
 * The generic image (rcbench-iomcu) reports board 1 in IDENTITY register 5
 * (LINK_ID_HARDWARE) whatever it is soldered to.  On the rbmod carrier it
 * drives none of the carrier's fixed pins as the carrier needs, and the
 * panel offers it only the generic image.  Two of the carrier's fixed parts
 * answer the generic image all the same, once the panel's settings name
 * their pins:
 *
 * - the INA3221 (M5) at 0x40 on the sensor bus, SDA GPIO 16 and SCL
 *   GPIO 17: the SENSE page holds those pins, INA3221 address 0x40, FLAGS
 *   with ONLINE and ID_OK and without ID_WRONG, and the die ID 0x3220;
 * - the PD mini on J8, TX GPIO 7 and RX GPIO 6: the SUPPLY page holds those
 *   pins and the module answers (FLAGS bit 0, ONLINE).
 *
 * Both signals together, on a board-1 IOmcu that runs the normal image, are
 * the carrier.  One alone is not: an INA3221 module at 0x40 on GPIO 16/17
 * is the default wiring of a bench built by hand, and a PD mini on GPIO 7/6
 * is a pin choice open to any bench.
 *
 * The operator's YES to IS THE MODULE ON THE RBMOD CARRIER? (board_ask.h)
 * stands for both signals: a bench on the default settings names neither
 * part, so neither answers.
 *
 * Pure C, no ESP-IDF: the panel gathers the facts (panel_cu_images.c), the
 * host suite runs the rule at each boundary (test_cu_carrier).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_FW_CARRIER_H
#define RCBENCH_FW_CARRIER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The board the generic image reports: OUTBIND_BOARD_PICO_HEADER. */
#define FW_CARRIER_GENERIC_BOARD 1u
/** @brief The board the carrier's image reports: OUTBIND_BOARD_RBMOD. */
#define FW_CARRIER_RBMOD_BOARD   2u
/** @brief The carrier's sensor bus SDA, GPIO. */
#define FW_CARRIER_SDA      16
/** @brief The carrier's sensor bus SCL, GPIO. */
#define FW_CARRIER_SCL      17
/** @brief The carrier's INA3221 address. */
#define FW_CARRIER_I3221    0x40u
/** @brief The INA3221's die ID (INA3221_DIE, datasheet 8.2.20). */
#define FW_CARRIER_I3221_ID 0x3220u
/** @brief The carrier's PD mini TX, GPIO. */
#define FW_CARRIER_PD_TX    7
/** @brief The carrier's PD mini RX, GPIO. */
#define FW_CARRIER_PD_RX    6

/** @brief Signal bit: the INA3221 answers at 0x40 on GPIO 16/17. */
#define FW_CARRIER_SIG_I3221  0x01u
/** @brief Signal bit: the PD mini answers on GPIO 7/6. */
#define FW_CARRIER_SIG_PDMINI 0x02u
/** @brief Both signals: the carrier. */
#define FW_CARRIER_SIG_ALL    (FW_CARRIER_SIG_I3221 | FW_CARRIER_SIG_PDMINI)

/** @brief What the panel reads over the link, as the rule takes it. */
typedef struct {
    uint16_t board;        /**< IDENTITY register 5 (LINK_ID_HARDWARE)     */
    bool     la_image;     /**< it runs the logic analyser image           */
    bool     said;         /**< YES is stored                             */
    bool     sense_known;  /**< a SENSE read holds the pins below          */
    int      sda;          /**< the SENSE page's SDA pin, -1 none          */
    int      scl;          /**< the SENSE page's SCL pin, -1 none          */
    uint8_t  i3221_addr;   /**< the SENSE page's INA3221 address, 0 none   */
    uint16_t sense_flags;  /**< SENSE FLAGS (link_sense_flag_t)            */
    uint16_t i3221_id;     /**< the die ID the INA3221 gave                */
    bool     supply_known; /**< a SUPPLY read holds the pins below         */
    int      pd_tx;        /**< the SUPPLY page's TX pin, -1 none          */
    int      pd_rx;        /**< the SUPPLY page's RX pin, -1 none          */
    bool     pd_online;    /**< the PD mini answers, read fresh            */
} fw_carrier_facts_t;

/**
 * @brief The carrier's signals that stand in @p f.
 *
 * @param f The facts; NULL has none.
 * @return FW_CARRIER_SIG_I3221 and FW_CARRIER_SIG_PDMINI, each when it
 *         stands; 0 for none.
 */
unsigned fw_carrier_signals(const fw_carrier_facts_t *f);

/**
 * @brief Whether the rbmod image is to be offered: a board-1 IOmcu on its
 *        normal image (not the logic analyser image) with both signals or
 *        the operator's YES.
 *
 * @param f The facts; NULL is no.
 * @return true for the generic image on the rbmod carrier.
 */
bool fw_carrier_generic_on_rbmod(const fw_carrier_facts_t *f);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_FW_CARRIER_H */
