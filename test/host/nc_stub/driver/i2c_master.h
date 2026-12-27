/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_nc_glue and nc_touch_check.h
 *         need it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include <stddef.h>
#include <stdint.h>
#define ESP_OK 0
#define I2C_ADDR_BIT_LEN_7 0
typedef void *i2c_master_bus_handle_t;
typedef void *i2c_master_dev_handle_t;
typedef struct {
    int      dev_addr_length;
    uint16_t device_address;
    uint32_t scl_speed_hz;
} i2c_device_config_t;
typedef struct {
    int     i2c_port;
    int     sda_io_num;
    int     scl_io_num;
    int     clk_source;
    uint8_t glitch_ignore_cnt;
    struct {
        uint32_t enable_internal_pullup : 1;
    } flags;
} i2c_master_bus_config_t;
#define I2C_CLK_SRC_DEFAULT 4
int i2c_new_master_bus(const i2c_master_bus_config_t *c,
                       i2c_master_bus_handle_t *bus);
int i2c_master_bus_rm_device(i2c_master_dev_handle_t dev);
int i2c_master_transmit(i2c_master_dev_handle_t dev, const uint8_t *w,
                        size_t wn, int ms);
int i2c_master_bus_add_device(i2c_master_bus_handle_t bus,
                              const i2c_device_config_t *c,
                              i2c_master_dev_handle_t *dev);
int i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t addr, int ms);
int i2c_master_transmit_receive(i2c_master_dev_handle_t dev,
                                const uint8_t *w, size_t wn, uint8_t *r,
                                size_t rn, int ms);
