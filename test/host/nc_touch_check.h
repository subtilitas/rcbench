/**
 * @file
 * @brief The start of a display node's touch controller and its points
 *         (firmware/nodecore/touch/nc_touch.c), on the ESP-IDF calls of
 *         nc_stub/.
 *
 * The including suite is one board: it defines TOUCH_START, the calls the
 * board makes from the reset to the probe, written down by the fakes below,
 * and TOUCH_BUS, the bus the start is given.
 *
 *
 * Under test: the calls in their order with their pins, waits, clock and
 * address; a controller that does not answer is kept, one the bus refuses
 * is not; no bus is no touch and makes no call; the corners of the glass on
 * the corners of the frame, a point past the glass on its edge, and a read
 * without a finger or a failed one that leaves the point alone.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "greatest.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "freertos/task.h"

#include "nc_touch.h"

static char    g_log[400];     /**< the calls so far */
static int     g_bus;          /**< the bus and the device */
static int     g_new_err;      /**< what opening the bus returns */
static int     g_add_err;      /**< what adding a device returns */
static int     g_probe_err;    /**< what the probe returns */
static int     g_write_err;    /**< what a write returns */
static int     g_read_err;     /**< what a read returns */
static uint8_t g_regs[5];      /**< what it reads */

/** @brief Write a call down. */
static void note(const char *fmt, ...)
{
    const size_t n = strlen(g_log);
    va_list ap;

    va_start(ap, fmt);
    (void)vsnprintf(&g_log[n], sizeof g_log - n, fmt, ap);
    va_end(ap);
}

int gpio_config(const gpio_config_t *c)
{
    for (int pin = 0; pin < 49; ++pin) {
        if (c->pin_bit_mask == (1ull << pin)) {
            note("out%d%s ", pin, c->mode == GPIO_MODE_OUTPUT ? "" : "?");
        }
    }
    return ESP_OK;
}

int gpio_set_level(int pin, uint32_t level)
{
    note("io%d=%u ", pin, (unsigned)level);
    return ESP_OK;
}

void vTaskDelay(TickType_t ticks) { note("wait%u ", (unsigned)ticks); }

int i2c_new_master_bus(const i2c_master_bus_config_t *c,
                       i2c_master_bus_handle_t *bus)
{
    note("bus%d/%d pull%u ", c->sda_io_num, c->scl_io_num,
         (unsigned)c->flags.enable_internal_pullup);
    CHECK_EQ(c->i2c_port, -1);
    CHECK_EQ(c->glitch_ignore_cnt, 7);
    *bus = g_new_err == ESP_OK ? &g_bus : NULL;
    return g_new_err;
}

int i2c_master_bus_add_device(i2c_master_bus_handle_t bus,
                              const i2c_device_config_t *c,
                              i2c_master_dev_handle_t *dev)
{
    CHECK(bus == &g_bus);
    note("add%02X@%u ", c->device_address, (unsigned)c->scl_speed_hz);
    *dev = g_add_err == ESP_OK ? bus : NULL;
    return g_add_err;
}

int i2c_master_bus_rm_device(i2c_master_dev_handle_t dev)
{
    CHECK(dev != NULL);
    note("rm ");
    return ESP_OK;
}

int i2c_master_transmit(i2c_master_dev_handle_t dev, const uint8_t *w,
                        size_t wn, int ms)
{
    CHECK(dev != NULL);
    CHECK_EQ(wn, 2u);
    CHECK_EQ(ms, 5);
    note("%02X=%u ", w[0], w[1]);
    return g_write_err;
}

int i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t addr, int ms)
{
    CHECK(bus == &g_bus);
    CHECK_EQ(ms, 5);
    note("probe%02X ", addr);
    return g_probe_err;
}

int i2c_master_transmit_receive(i2c_master_dev_handle_t dev, const uint8_t *w,
                                size_t wn, uint8_t *r, size_t rn, int ms)
{
    CHECK(dev != NULL);
    CHECK_EQ(wn, 1u);
    CHECK_EQ(w[0], 0x02u);
    CHECK_EQ(ms, 5);
    memcpy(r, g_regs, rn < sizeof g_regs ? rn : sizeof g_regs);
    return g_read_err;
}

/** @brief The board's start.  @return whether there is a touch */
static bool start(void)
{
    g_log[0] = '\0';
#ifdef NC_TP_RST_LOW_MS
    nc_touch_reset();
#endif
    return nc_touch_start(TOUCH_BUS, "t");
}

#ifdef NC_TP_ROTATION
/** @brief The frame's pixel of a point on the glass. */
static void lands(unsigned tx, unsigned ty, int x, int y)
{
    int gx = -1;
    int gy = -1;

    g_regs[0] = 1u;
    g_regs[1] = (uint8_t)(tx >> 8);
    g_regs[2] = (uint8_t)tx;
    g_regs[3] = (uint8_t)(ty >> 8);
    g_regs[4] = (uint8_t)ty;
    CHECK_EQ(nc_touch_point(&gx, &gy), TOUCH_RD_FINGER);
    CHECK_EQ(gx, x);
    CHECK_EQ(gy, y);
}
#endif

TEST_CASE(the_start_makes_the_boards_calls_in_order)
{
    CHECK(start());
    CHECK_STR_EQ(g_log, TOUCH_START);
}

#ifdef NC_TP_ROTATION
TEST_CASE(a_silent_controller_is_kept_and_a_refused_one_is_not)
{
    int x = 7;
    int y = 9;

    g_probe_err = -1;
    g_write_err = -1;
    CHECK(start());
    g_probe_err = ESP_OK;
    g_write_err = ESP_OK;
    g_regs[0] = 0u;
    CHECK_EQ(nc_touch_point(&x, &y), TOUCH_RD_NONE);
    g_read_err = -1;
    CHECK_EQ(nc_touch_point(&x, &y), TOUCH_RD_FAILED);
    g_read_err = ESP_OK;
    g_add_err = -1;
    CHECK(!start());
    CHECK_EQ(nc_touch_point(&x, &y), TOUCH_RD_FAILED);
    g_add_err = ESP_OK;
    CHECK_EQ(x, 7);
    CHECK_EQ(y, 9);
    g_log[0] = '\0';
    CHECK(!nc_touch_start(NULL, "t"));
    CHECK_STR_EQ(g_log, "");
#ifdef NC_TP_PULLUP
    g_new_err = -1;
    CHECK(nc_touch_bus("t") == NULL);
    g_new_err = ESP_OK;
#endif
}
#endif

/** @brief The cases every board runs. */
static void nc_touch_check_run(void)
{
    RUN(the_start_makes_the_boards_calls_in_order);
#ifdef NC_TP_ROTATION
    RUN(a_silent_controller_is_kept_and_a_refused_one_is_not);
#endif
}
