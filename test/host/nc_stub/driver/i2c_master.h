/* A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 * SPDX-License-Identifier: MIT */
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
int i2c_master_bus_add_device(i2c_master_bus_handle_t bus,
                              const i2c_device_config_t *c,
                              i2c_master_dev_handle_t *dev);
int i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t addr, int ms);
int i2c_master_transmit_receive(i2c_master_dev_handle_t dev,
                                const uint8_t *w, size_t wn, uint8_t *r,
                                size_t rn, int ms);
