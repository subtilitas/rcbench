/**
 * @file nc_touch.c
 * @brief The node core's touch controller on the caller's I2C bus
 *        (nc_touch.h): the FT5x06 map of the ES3C28P's FT6336G and the M5
 *        Dial's FT3267, the CST816 of the Guition JC3636K518C and the
 *        Waveshare 1.85 and 1.69.
 *
 * The FT5x06 and CST816 maps start the point at register 0x02 and take
 * one 5-byte read; the decoders differ in what counts as a touch
 * (ft5x06.h, cst816.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_touch.h"

#if NC_BOARD_TOUCH != NC_TOUCH_NONE

#include <stddef.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "touch_map.h"

_Static_assert(pdMS_TO_TICKS(NC_TOUCH_TIMEOUT_MS) >= 1,
               "an I2C timeout under one tick ends every read");

#if NC_BOARD_TOUCH == NC_TOUCH_FT5X06
#include "ft5x06.h"
/** @brief The address, the first register and the read's bytes. @{ */
#define TP_ADDR FT5X06_ADDR
#define TP_REG  FT5X06_REG_STATUS  /**< the first register */
#define TP_LEN  FT5X06_READ_LEN    /**< the bytes of one read */
/** @} */
/** @brief The decoder. */
#define TP_DECODE ft5x06_decode
/** @brief A read without a point says that no finger is there. */
#define TP_LIFTED(d) true
#else
#include "cst816.h"
/** @brief The address, the first register and the read's bytes. @{ */
#define TP_ADDR CST816_ADDR
#define TP_REG  CST816_REG_FINGERS  /**< the first register */
#define TP_LEN  CST816_READ_LEN     /**< the bytes of one read */
/** @} */
/** @brief The decoder. */
#define TP_DECODE cst816_decode
/** @brief A read without a point says that no finger is there. */
#define TP_LIFTED(d) cst816_lifted(d)
#ifdef NC_TP_NO_SLEEP
/** @brief The auto-sleep register; 1 keeps the part awake. */
#define TP_REG_NO_SLEEP 0xFEu
#ifdef NC_TP_LONG_TOUCH
/** @brief The part's own reset during a touch, in seconds, 0 for none
 *         ("CST816S register declaration", Waveshare's copy): during a
 *         touch without a gesture, its value at reset not named there, and
 *         during a long press, 10 at reset. @{ */
#define TP_REG_AUTO_RESET 0xFBu
#define TP_REG_LONG_PRESS 0xFCu /**< during a long press */
/** @} */
#endif
/** @brief The sleep register; 3 is deep sleep until a reset. */
#define TP_REG_SLEEP 0xA5u
#endif
#endif

/** @brief The controller on its bus; NULL until added. */
static i2c_master_dev_handle_t s_dev;
/** @brief One transaction's timeout, ms. */
static int s_timeout_ms;

nc_touch_add_t nc_touch_add(i2c_master_bus_handle_t bus, uint32_t hz,
                            int timeout_ms)
{
    const i2c_device_config_t dev = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = TP_ADDR,
        .scl_speed_hz = hz,
    };
    if (bus == NULL || i2c_master_bus_add_device(bus, &dev, &s_dev) != ESP_OK) {
        s_dev = NULL;
        return NC_TOUCH_FAILED;
    }
    s_timeout_ms = timeout_ms;
    return i2c_master_probe(bus, TP_ADDR, timeout_ms) == ESP_OK
               ? NC_TOUCH_OK : NC_TOUCH_SILENT;
}

#ifdef NC_TP_RST_LOW_MS
void nc_touch_reset(void)
{
    const gpio_config_t rst = {
        .pin_bit_mask = 1ull << NC_PIN_TP_RST,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_config(&rst);
    (void)gpio_set_level(NC_PIN_TP_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(NC_TP_RST_LOW_MS));
    (void)gpio_set_level(NC_PIN_TP_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(NC_TP_RST_WAIT_MS));
}
#endif

#ifdef NC_TP_PULLUP
i2c_master_bus_handle_t nc_touch_bus(const char *tag)
{
    i2c_master_bus_config_t bc;
    memset(&bc, 0, sizeof bc);
    bc.i2c_port = -1;
    bc.sda_io_num = NC_PIN_TP_SDA;
    bc.scl_io_num = NC_PIN_TP_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    bc.flags.enable_internal_pullup = NC_TP_PULLUP;
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_new_master_bus(&bc, &bus) != ESP_OK) {
        ESP_LOGE(tag, "touch: the I2C bus on IO%d/IO%d did not start",
                 NC_PIN_TP_SDA, NC_PIN_TP_SCL);
        return NULL;
    }
    return bus;
}
#endif

#ifdef NC_TP_NO_SLEEP
/**
 * @brief The CST816's settings, gone with each reset of the part: its auto
 *        sleep off, and with NC_TP_LONG_TOUCH its own resets off.
 * @param dev the part
 * @param ms  one write's timeout, ms
 * @return true when it took every write
 */
static bool settings(i2c_master_dev_handle_t dev, int ms)
{
    static const uint8_t k_set[][2] = {
        { TP_REG_NO_SLEEP, 1u },
#ifdef NC_TP_LONG_TOUCH
        { TP_REG_AUTO_RESET, 0u },
        { TP_REG_LONG_PRESS, 0u },
#endif
    };
    bool ok = true;
    for (size_t i = 0; i < sizeof k_set / sizeof k_set[0]; ++i) {
        ok = i2c_master_transmit(dev, k_set[i], sizeof k_set[i], ms) == ESP_OK
             && ok;
    }
    return ok;
}

/**
 * @brief The CST816's settings, through a device of its own.
 * @param bus the bus
 * @param tag the caller's log tag
 */
static void set_up(i2c_master_bus_handle_t bus, const char *tag)
{
    const i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = TP_ADDR,
        .scl_speed_hz = NC_TOUCH_HZ,
    };
    i2c_master_dev_handle_t dev = NULL;
    if (i2c_master_bus_add_device(bus, &dc, &dev) == ESP_OK) {
        if (!settings(dev, NC_TOUCH_TIMEOUT_MS)) {
            ESP_LOGW(tag, "touch: auto sleep not switched off");
        }
        (void)i2c_master_bus_rm_device(dev);
    }
}
#endif

bool nc_touch_start(i2c_master_bus_handle_t bus, const char *tag)
{
    if (bus == NULL) {
        return false;
    }
#ifdef NC_TP_NO_SLEEP
    set_up(bus, tag);
#endif
    switch (nc_touch_add(bus, NC_TOUCH_HZ, NC_TOUCH_TIMEOUT_MS)) {
    case NC_TOUCH_OK:
        return true;
    case NC_TOUCH_SILENT:
        ESP_LOGW(tag, "touch: no answer at 0x%02X", (unsigned)TP_ADDR);
        return true;
    default:
        ESP_LOGE(tag, "touch: device not added");
        return false;
    }
}

#if defined(NC_TP_RST_LOW_MS) && defined(NC_TP_NO_SLEEP)
bool nc_touch_again(i2c_master_bus_handle_t bus, const char *tag)
{
    nc_touch_reset();
    return s_dev != NULL ? settings(s_dev, s_timeout_ms)
                         : nc_touch_start(bus, tag);
}
#endif

touch_rd_t nc_touch_poll(uint16_t *x, uint16_t *y)
{
    const uint8_t reg = TP_REG;
    uint8_t d[TP_LEN];
    if (s_dev == NULL
        || i2c_master_transmit_receive(s_dev, &reg, 1, d, sizeof d,
                                       s_timeout_ms) != ESP_OK) {
        return TOUCH_RD_FAILED;
    }
    if (TP_DECODE(d, x, y)) {
        return TOUCH_RD_FINGER;
    }
    return TP_LIFTED(d) ? TOUCH_RD_NONE : TOUCH_RD_FAILED;
}

bool nc_touch_read(uint16_t *x, uint16_t *y)
{
    return nc_touch_poll(x, y) == TOUCH_RD_FINGER;
}

#ifdef NC_TP_ROTATION
touch_rd_t nc_touch_point(int *x, int *y)
{
    static const touch_map_t k_map = {
        .src_w = NC_TP_W,
        .src_h = NC_TP_H,
        .rotation = NC_TP_ROTATION,
    };
    int16_t mx = 0;
    int16_t my = 0;
    uint16_t tx;
    uint16_t ty;
    const touch_rd_t rd = nc_touch_poll(&tx, &ty);
    if (rd != TOUCH_RD_FINGER) {
        return rd;
    }
    touch_map_apply(&k_map, (int16_t)tx, (int16_t)ty, &mx, &my);
    *x = mx;
    *y = my;
    return rd;
}
#endif

#ifdef NC_TP_NO_SLEEP
bool nc_touch_sleep(void)
{
    const uint8_t b[2] = { TP_REG_SLEEP, 3u };
    return s_dev != NULL
           && i2c_master_transmit(s_dev, b, sizeof b, s_timeout_ms) == ESP_OK;
}
#endif

uint8_t nc_touch_addr(void)
{
    return (uint8_t)TP_ADDR;
}

#endif /* NC_BOARD_TOUCH != NC_TOUCH_NONE */
