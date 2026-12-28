/**
 * @file
 * @brief The Guition JC3636K518C's supply reading and its soft OFF
 *        (dial.h).
 *
 * The reading: the node core's (nc_bat_read()): GPIO1, ADC1 channel 0, 12dB
 * attenuation, ESP-IDF's curve-fitting calibration, 16 samples averaged,
 * times 2 for the 10k/10k divider.  Once a second (DK518_READ_MS)
 * dk518_supply_step() turns one reading of the rail into USB, the cell's
 * voltage, LOW and EMPTY (shared/dial/dial_batt.h).  A test build's
 * `batt <mV>` stands for the rail, with no USB host, so LOW and EMPTY run
 * on the console.  The face task and the console both read the supply;
 * a mutex keeps the reading whole.
 *
 * The power: no latch.  The slide switch cuts the power.  The switch-off's
 * OFF, and an EMPTY cell after BATTERY EMPTY has stood DIAL_EMPTY_SHOW_MS
 * (dial_main.c), put the K518 into deep sleep: the display asleep with its
 * backlight's pin held low, the touch controller and the haptic driver in
 * their own sleep, and a wake on either encoder line going low (ext1 on
 * GPIO7 and GPIO8, their RTC pull-ups on), so a turn wakes it into a new
 * start, which gives both lines back to the digital GPIO matrix
 * (rtc_gpio_deinit()) before the input task's edge interrupt takes them.  A
 * line that is low already is waited out for up to 200ms
 * (DK518_WAKE_WAIT_MS), at first and again right before the lines are read
 * for the wake.  The deep sleep current is not measured; the
 * divider alone draws about 190µA from a 3.8V cell.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "dial.h"
#include "dial_batt.h"

#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nc_power.h"
#include "ncore_policy.h"

/** @brief The reading's period, ms. */
#define DK518_READ_MS 1000u
/** @brief The longest wait for both encoder lines to be high, ms. */
#define DK518_WAKE_WAIT_MS 200u
/** @brief The log's tag. */
static const char *TAG = "power";

/** @brief Guards the supply's state. */
static SemaphoreHandle_t s_lock;
/** @brief The supply as the last reading left it. */
static dk518_supply_t s_sup;
/** @brief A reading was taken since start. */
static bool s_read_any;
/** @brief When the last reading was taken, ms. */
static uint32_t s_read_ms;
/** @brief A test build's injected rail, mV; 0 none.  One aligned 16-bit
 *         store from the console task. */
static volatile uint16_t s_inject_mv;

/** @brief One reading of the rail.
 *  @return mV; 0 when the reading failed */
static uint16_t rail_read(void)
{
    const uint16_t mv = nc_bat_read();
    return mv == NCORE_BAT_ERR ? 0u : mv;
}

void dial_power_hold(void)
{
    /* A wake from the soft OFF: the backlight's pin is still held low, and
     * the encoder's lines are still RTC IO for the ext1 wake.  Their edge
     * interrupt sees them as digital GPIO only once their RTC mux is
     * cleared. */
    gpio_deep_sleep_hold_dis();
    gpio_hold_dis(DIAL_PIN_LCD_BL);
    (void)rtc_gpio_deinit(DIAL_PIN_ENC_CW);
    (void)rtc_gpio_deinit(DIAL_PIN_ENC_CCW);
    dk518_supply_init(&s_sup);
    s_lock = xSemaphoreCreateMutex();
    nc_bat_init();
}

/** @brief Both encoder lines now.
 *  @return (GPIO8 << 1) | GPIO7, 1 for high */
static uint8_t enc_levels(void)
{
    return (uint8_t)((gpio_get_level(DIAL_PIN_ENC_CW) != 0 ? 2u : 0u)
                     | (gpio_get_level(DIAL_PIN_ENC_CCW) != 0 ? 1u : 0u));
}

/** @brief Let other tasks run. @param ms how long */
static void wait_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void dial_power_off(void)
{
    static const uint8_t k_pin[DK518_LINES] = {
        [DK518_LINE_CCW] = DIAL_PIN_ENC_CCW, [DK518_LINE_CW] = DIAL_PIN_ENC_CW,
    };
    ESP_LOGI(TAG, "soft OFF: deep sleep, a turn wakes the K518");
    (void)dk518_enc_rest(enc_levels, wait_ms, DK518_WAKE_WAIT_MS);
    dial_k518_io_sleep();
    dial_k518_lcd_sleep();
    /* The display's sleep takes up to 2120ms: a detent begun in it ends
     * here, or its line would be left out of the wake. */
    const uint8_t wake = dk518_enc_wake(
        dk518_enc_rest(enc_levels, wait_ms, DK518_WAKE_WAIT_MS));
    uint64_t lines = 0u;
    for (unsigned i = 0u; i < DK518_LINES; ++i) {
        rtc_gpio_pullup_en(k_pin[i]);
        rtc_gpio_pulldown_dis(k_pin[i]);
        lines |= ((wake >> i) & 1u) != 0u ? 1ULL << k_pin[i] : 0u;
    }
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    if (wake == 0u) {
        ESP_LOGW(TAG, "both encoder lines are low: the slide switch wakes it");
    } else if (esp_sleep_enable_ext1_wakeup_io(lines, ESP_EXT1_WAKEUP_ANY_LOW)
               != ESP_OK) {
        ESP_LOGE(TAG, "no wake on the encoder: the slide switch wakes it");
    }
    esp_deep_sleep_start();
}

void dial_supply_read(dial_supply_t *out)
{
    const uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
    memset(out, 0, sizeof *out);
    if (s_lock == NULL) {
        return;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (!s_read_any || now - s_read_ms >= DK518_READ_MS) {
        const uint16_t inj = s_inject_mv;
        const uint16_t rail = inj != 0u ? inj : rail_read();
        const bool host = inj == 0u && usb_serial_jtag_is_connected();
        if (rail != 0u || host) {
            dk518_supply_step(&s_sup, rail, host);
        }
        s_read_any = true;
        s_read_ms = now;
    }
    out->mv = s_sup.mv;
    out->known = s_sup.known;
    out->usb = s_sup.usb;
    out->low = s_sup.low.on;
    out->empty = s_sup.empty.on;
    xSemaphoreGive(s_lock);
}

void dial_supply_inject(uint16_t mv)
{
    s_inject_mv = mv;
}
