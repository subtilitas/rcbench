/**
 * @file
 * @brief The FT3267 touch controller at I2C address 0x38 on the internal
 *        bus (SDA GPIO11, SCL GPIO12, 400kHz).
 *
 * The FT3267 answers the FT5x06 family's registers, as the board support
 * package drives it: 0x02 the number of touch points (low 4 bits), then
 * the first point's X high (low 4 bits), X low, Y high, Y low; the node
 * core reads and decodes them (nc_touch.h, shared/touch/ft5x06.h).  The
 * read is polled; the interrupt line (GPIO14) is not used in this slice.  Its reset
 * is the display's (GPIO8): dial_lcd_init() resets both, so this runs
 * after it.  The bus also carries the RTC (real-time clock) at 0x51 and
 * the RFID reader at 0x28, which the Dial does not use.
 *
 * SPDX-License-Identifier: MIT
 */
#include "dial.h"

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "nc_touch.h"

/** @brief The controller's bus clock and one read's timeout. @{ */
#define TOUCH_HZ         400000u
#define TOUCH_TIMEOUT_MS 10 /**< one read's timeout, ms */
/** @} */

/** @brief The log's tag. */
static const char *TAG = "touch";
/** @brief The bus. */
static i2c_master_bus_handle_t s_bus;

bool dial_touch_init(void)
{
    const i2c_master_bus_config_t bus = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = DIAL_PIN_I2C_SDA,
        .scl_io_num = DIAL_PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    uint8_t x;
    uint8_t y;
    if (i2c_new_master_bus(&bus, &s_bus) != ESP_OK) {
        ESP_LOGE(TAG, "the I2C bus did not start");
        return false;
    }
    switch (nc_touch_add(s_bus, TOUCH_HZ, TOUCH_TIMEOUT_MS)) {
    case NC_TOUCH_OK:
        break;
    case NC_TOUCH_SILENT:
        ESP_LOGW(TAG, "no answer at 0x%02X", (unsigned)nc_touch_addr());
        return false;
    default:
        ESP_LOGE(TAG, "the I2C bus did not start");
        return false;
    }
    (void)dial_touch_read(&x, &y);
    return true;
}

bool dial_touch_read(uint8_t *x, uint8_t *y)
{
    uint16_t px;
    uint16_t py;
    if (!nc_touch_read(&px, &py)) {
        return false;   /* no point, a count the part does not give, or no read */
    }
    *x = (uint8_t)(px > DK_TOUCH_MAX ? DK_TOUCH_MAX : px);
    *y = (uint8_t)(py > DK_TOUCH_MAX ? DK_TOUCH_MAX : py);
    return true;
}
