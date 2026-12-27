/**
 * @file
 * @brief The node core's calls of ESP-IDF for the cell and the touch controller
 *         (firmware/nodecore, nc_power.c and nc_touch.c), on the calls of
 *         nc_stub/ and the 1.69's board header.
 *
 * The failures this is about: two tasks in the ADC at once, where the
 * second one's adc_oneshot_read() times out and STATUS carries no cell for
 * 1s; a mutex a failed sample leaves taken, which stops both tasks; a
 * failed touch read that reads as no finger.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "nc_power.h"
#include "nc_touch.h"
#include "ncore_policy.h"

static SemaphoreHandle_t g_mx; /**< the mutex made, NULL before */
static int g_takes;            /**< times it was taken */
static int g_bare;             /**< samples read without it */
static int g_reads;            /**< samples read */
static int g_fail_at;          /**< the sample that fails, 1 up; 0 none */
static int g_no_chan;          /**< the pin has no ADC channel */
static int g_no_unit;          /**< the ADC unit is taken */
static int g_units;            /**< units opened */
static char g_pins[16];        /**< the HOLD pin's calls: H high, L low, C set up */
static int g_i2c_err;          /**< what the I2C read returns */
static uint8_t g_regs[5];      /**< what it reads */
static uint8_t g_wrote[2];     /**< the last I2C write: register, value */

SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t *m)
{
    m->taken = 0;
    g_mx = m;
    return m;
}

int xSemaphoreTake(SemaphoreHandle_t m, TickType_t wait)
{
    CHECK_EQ(m->taken, 0);
    CHECK_EQ(wait, portMAX_DELAY);
    m->taken = 1;
    ++g_takes;
    return 1;
}

int xSemaphoreGive(SemaphoreHandle_t m)
{
    CHECK_EQ(m->taken, 1);
    m->taken = 0;
    return 1;
}

int gpio_config(const gpio_config_t *c)
{
    CHECK_EQ(c->pin_bit_mask, 1ull << NC_PIN_HOLD);
    CHECK_EQ(c->mode, GPIO_MODE_OUTPUT);
    strncat(g_pins, "C", sizeof g_pins - strlen(g_pins) - 1u);
    return ESP_OK;
}

int gpio_set_level(int pin, uint32_t level)
{
    CHECK_EQ(pin, NC_PIN_HOLD);
    strncat(g_pins, level != 0u ? "H" : "L", sizeof g_pins - strlen(g_pins) - 1u);
    return ESP_OK;
}

int adc_oneshot_io_to_channel(int io, adc_unit_t *unit, adc_channel_t *ch)
{
    *unit = 0;
    *ch = io - 1;
    return g_no_chan ? -1 : ESP_OK;
}

int adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t *c,
                         adc_oneshot_unit_handle_t *u)
{
    static int unit;
    (void)c;
    *u = &unit;
    if (g_no_unit) {
        return -1;
    }
    ++g_units;
    return ESP_OK;
}

int adc_oneshot_config_channel(adc_oneshot_unit_handle_t u, adc_channel_t ch,
                               const adc_oneshot_chan_cfg_t *c)
{
    (void)u;
    (void)ch;
    (void)c;
    return ESP_OK;
}

int adc_oneshot_read(adc_oneshot_unit_handle_t u, adc_channel_t ch, int *raw)
{
    (void)u;
    (void)ch;
    g_bare += g_mx == NULL || g_mx->taken == 0;
    *raw = 1300;
    return ++g_reads == g_fail_at ? -1 : ESP_OK;
}

int adc_cali_raw_to_voltage(adc_cali_handle_t c, int raw, int *mv)
{
    (void)c;
    *mv = raw;
    return ESP_OK;
}

int adc_cali_create_scheme_curve_fitting(
    const adc_cali_curve_fitting_config_t *k, adc_cali_handle_t *c)
{
    static int cali;
    (void)k;
    *c = &cali;
    return ESP_OK;
}

int i2c_master_bus_add_device(i2c_master_bus_handle_t bus,
                              const i2c_device_config_t *c,
                              i2c_master_dev_handle_t *dev)
{
    (void)c;
    *dev = bus;
    return ESP_OK;
}

int i2c_master_bus_rm_device(i2c_master_dev_handle_t dev)
{
    (void)dev;
    return ESP_OK;
}

int i2c_master_transmit(i2c_master_dev_handle_t dev, const uint8_t *w,
                        size_t wn, int ms)
{
    (void)dev;
    (void)ms;
    CHECK_EQ(wn, 2u);
    g_wrote[0] = w[0];
    g_wrote[1] = w[1];
    return g_i2c_err;
}

void vTaskDelay(TickType_t ticks) { (void)ticks; }

int i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t addr, int ms)
{
    (void)bus;
    (void)addr;
    (void)ms;
    return ESP_OK;
}

int i2c_master_transmit_receive(i2c_master_dev_handle_t dev, const uint8_t *w,
                                size_t wn, uint8_t *r, size_t rn, int ms)
{
    (void)dev;
    (void)w;
    (void)wn;
    (void)ms;
    memcpy(r, g_regs, rn < sizeof g_regs ? rn : sizeof g_regs);
    return g_i2c_err;
}

TEST_CASE(a_cell_input_that_does_not_open_is_no_reading)
{
    g_no_chan = 1;
    nc_bat_init();
    CHECK_EQ(nc_bat_read(), NCORE_BAT_ERR);
    g_no_chan = 0;
    g_no_unit = 1;
    nc_bat_init();
    CHECK_EQ(nc_bat_read(), NCORE_BAT_ERR);
    g_no_unit = 0;
    CHECK_EQ(g_reads, 0);
}

TEST_CASE(the_latch_is_high_before_its_pin_drives)
{
    g_pins[0] = '\0';
    nc_power_hold();
    CHECK_STR_EQ(g_pins, "HCH");            /* no low level in between */
    nc_power_release();
    CHECK_STR_EQ(g_pins, "HCHL");
}

TEST_CASE(a_cell_reading_holds_the_mutex_and_gives_it_back)
{
    CHECK_EQ(nc_bat_read(), NCORE_BAT_ERR);   /* before the set-up */
    nc_bat_init();
    nc_bat_init();                            /* one unit on the pin */
    CHECK_EQ(g_units, 1);
    CHECK(g_mx != NULL);
    if (g_mx == NULL) {
        return;
    }
    CHECK_EQ(nc_bat_read(), 3900u);
    CHECK_EQ(g_takes, 1);
    CHECK_EQ(g_reads, NC_BAT_SAMPLES);
    CHECK_EQ(g_bare, 0);
    CHECK_EQ(g_mx->taken, 0);
    /* A failed sample gives it back too. */
    g_reads = 0;
    g_fail_at = 5;
    CHECK_EQ(nc_bat_read(), NCORE_BAT_ERR);
    CHECK_EQ(g_mx->taken, 0);
    g_fail_at = 0;
    CHECK_EQ(nc_bat_read(), 3900u);
    CHECK_EQ(g_bare, 0);
}

TEST_CASE(a_failed_touch_read_is_not_a_lifted_finger)
{
    static int bus;
    uint16_t x = 0u;
    uint16_t y = 0u;
    CHECK_EQ(nc_touch_poll(&x, &y), TOUCH_RD_FAILED);   /* not added */
    CHECK(!nc_touch_sleep());
    CHECK_EQ(nc_touch_add(&bus, 400000u, 5), NC_TOUCH_OK);
    static const uint8_t k_finger[5] = { 1u, 0u, 120u, 1u, 4u };
    memcpy(g_regs, k_finger, sizeof g_regs);
    CHECK_EQ(nc_touch_poll(&x, &y), TOUCH_RD_FINGER);
    CHECK_EQ(x, 120u);
    CHECK_EQ(y, 260u);
    g_i2c_err = -1;
    CHECK_EQ(nc_touch_poll(&x, &y), TOUCH_RD_FAILED);
    CHECK(!nc_touch_read(&x, &y));
    g_i2c_err = ESP_OK;
    g_regs[0] = 0u;
    CHECK_EQ(nc_touch_poll(&x, &y), TOUCH_RD_NONE);
    /* A finger count the part never sends is a damaged read. */
    g_regs[0] = 0xFFu;
    CHECK_EQ(nc_touch_poll(&x, &y), TOUCH_RD_FAILED);
}

TEST_CASE(the_touch_sleeps_by_its_register_and_a_failed_write_is_told)
{
    CHECK(nc_touch_sleep());
    CHECK_EQ(g_wrote[0], 0xA5u);
    CHECK_EQ(g_wrote[1], 3u);
    g_i2c_err = -1;
    CHECK(!nc_touch_sleep());
    g_i2c_err = ESP_OK;
}

int main(void)
{
    RUN(a_cell_input_that_does_not_open_is_no_reading);
    RUN(the_latch_is_high_before_its_pin_drives);
    RUN(a_cell_reading_holds_the_mutex_and_gives_it_back);
    RUN(a_failed_touch_read_is_not_a_lifted_finger);
    RUN(the_touch_sleeps_by_its_register_and_a_failed_write_is_told);
    return test_summary("nc_glue");
}
