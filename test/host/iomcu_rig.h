/**
 * @file
 * @brief The IOmcu's page files on the host: iomcu_pages.c, iomcu_bind.c,
 *        iomcu_ports.c, iomcu_sense.c and outputs_hw.c of
 *        firmware/iomcu/src, compiled as they stand with iomcu.h, over fake
 *        pins, a fake flash store and a fake UART (universal asynchronous
 *        receiver-transmitter) of the PD mini.
 *
 * A case writes the link pages as the panel does (rig_write()), several
 * writes before one pass of the main loop make a batch, and rig_pass() is
 * the pass: the gate, the arm, the ports and the pins, in main.c's order.
 * The board is the one the suite is compiled for (IOMCU_BOARD_RBMOD).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef IOMCU_RIG_H
#define IOMCU_RIG_H

#include <stdbool.h>
#include <stdint.h>

#include "iomcu.h"

/** @brief What the fakes hold and count. */
typedef struct {
    uint64_t bound;     /**< the pins a driver has, bit n for GPIO n        */
    uint64_t parked;    /**< the pins parked as inputs                      */
    uint64_t refuse;    /**< the pins no driver binds                       */
    uint16_t rate[64];  /**< the rate of each pin's last bind               */
    uint16_t pulse[64]; /**< the last pulse of a PWM pin, us; 0 for none    */
    unsigned binds;     /**< binds that were taken                          */
    unsigned releases;  /**< pins given back                                */
    unsigned dshot;     /**< DShot frames sent                              */
    unsigned saves;     /**< out_store_save() calls                         */
    out_store_t saved;  /**< the record of the last one                     */
    bool     store_failed;  /**< the last save did not reach the flash      */
    bool     store_holds;   /**< the flash holds the SUPPLY page's wiring   */
    bool     uart_refused;  /**< no PIO block has room for the UART         */
    bool     uart_open;     /**< the UART has its pins                      */
    unsigned uart_tries;    /**< opens asked for                            */
    uint16_t rail_lock;     /**< rsn_lock()'s answer                        */
    bool     update_refuses; /**< an update refuses an ARM                  */
    unsigned throttle_holds; /**< rsn_throttle_hold() calls                 */
} rig_t;

extern rig_t rig;

/** @brief Start the IOmcu as main() does with nothing in flash, and run it
 *         until the heartbeat is trusted and a CLEAR has lifted the latch. */
void rig_boot(void);

/**
 * @brief Write registers of a link page, as a frame of the panel.
 * @param page the page, LINK_PAGE_*
 * @param off  the first register
 * @param n    how many
 * @param in   their values
 * @return 0 when it was taken, else the LINK_NACK_* reason
 */
uint8_t rig_write(uint8_t page, uint8_t off, uint8_t n, const uint16_t *in);

/**
 * @brief Write one register of a link page.
 * @param page  the page, LINK_PAGE_*
 * @param off   the register
 * @param value its value
 * @return as rig_write()
 */
uint8_t rig_put(uint8_t page, uint8_t off, uint16_t value);

/**
 * @brief Read one register of a link page.
 * @param page the page, LINK_PAGE_*
 * @param off  the register
 * @return its value
 */
uint16_t rig_get(uint8_t page, uint8_t off);

/** @brief One pass of the main loop, 1ms later. */
void rig_pass(void);

/**
 * @brief Bind one output on its page.
 * @param slot   the output, 0 to 7
 * @param driver LINK_DRIVER_*
 * @param pin    the GPIO
 * @param ch     the channel it renders
 * @param rate   Hz, or kbit/s for DShot
 * @return as rig_write()
 */
uint8_t rig_slot(uint8_t slot, uint16_t driver, uint16_t pin, uint8_t ch,
                 uint16_t rate);

/**
 * @brief Whether a driver has a pin.
 * @param pin the GPIO
 * @return true while one has
 */
bool rig_bound(uint8_t pin);

/** @brief What a refused write must leave as it was. */
typedef struct {
    iomcu_state_t  state;
    out_slot_t     slot[OUT_MAX_SLOTS];
    out_channel_t  channel[OUT_MAX_CHANNELS];
    uint64_t       reserved;
    prog_port_t    prog;
    uint64_t       bound;
    uint64_t       parked;
    uint16_t       rate[64];
    uint16_t       slots;
    uint16_t       servo_hz;
    unsigned       saves;
} rig_shot_t;

/**
 * @brief Take the pages, the bank and the pins as they stand.
 * @param s receives them
 */
void rig_shot(rig_shot_t *s);

/**
 * @brief Whether nothing of a shot has changed since.
 * @param s the shot
 * @return NULL when nothing has, else the name of the first part that did
 */
const char *rig_changed(const rig_shot_t *s);

/** @brief Nothing of a shot changed, or the case fails with what did (greatest.h). */
#define CHECK_SAME(shot)                                    \
    do {                                                    \
        const char *what_ = rig_changed(shot);              \
        if (what_ != NULL) {                                \
            T_FAIL("changed: %s", what_);                   \
        }                                                   \
    } while (0)

#endif /* IOMCU_RIG_H */
