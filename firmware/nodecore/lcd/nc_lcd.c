/**
 * @file nc_lcd.c
 * @brief The node core's display: the bounce buffer, the strip loop with
 *        its byte swap and its waits, and the backlight (nc_lcd.h).
 *
 * The strip loop is the one the ES3C28P's node_lcd.c, the M5 Dial's
 * dial_lcd.c and the K518's dial_k518_lcd.c each carried: a rectangle of
 * w columns goes as strips of (NC_LCD_W x NC_LCD_STRIP) / w rows, each
 * copied with its bytes swapped into the bounce buffer before it is sent.
 * The buffer is written only once the strip before it left: the
 * ILI9341V's window commands (nc_lcd_drv_begin()) wait for the queued
 * transfer, the other drivers' strips are waited for on their end.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_lcd.h"

#if NC_BOARD_LCD != NC_LCD_NONE

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "nc_lcd_drv.h"

/** @brief The backlight's LEDC (LED controller) timer and channel on the
 *         boards that dim it. @{ */
#define BL_TIMER   LEDC_TIMER_1
#define BL_CHANNEL LEDC_CHANNEL_1 /**< the LEDC channel */
/** @} */

/** @brief The log's tag. */
static const char *TAG = "lcd";
/** @brief The display took its set-up. */
static bool s_ready;
/** @brief The DMA bounce buffer. */
static uint16_t *s_strip;
/** @brief The frame's size in force, pixels: swapped in landscape. @{ */
static int s_w = NC_LCD_W;
static int s_h = NC_LCD_H; /**< height */
/** @} */
#if NC_LCD_DRV_WAITS
/** @brief Given when a strip's transfer ends. */
static SemaphoreHandle_t s_done;
/** @brief A strip's transfer was queued and its end not yet taken: the
 *         DMA may still read s_strip. */
static bool s_busy;

/**
 * @brief esp_lcd's callback at the end of a colour transfer, in the SPI
 *        interrupt.
 * @param io    unused
 * @param edata unused
 * @param ctx   unused
 * @return whether a higher-priority task woke
 */
static bool strip_done(esp_lcd_panel_io_handle_t io,
                       esp_lcd_panel_io_event_data_t *edata, void *ctx)
{
    BaseType_t woke = pdFALSE;
    (void)io;
    (void)edata;
    (void)ctx;
    xSemaphoreGiveFromISR(s_done, &woke);
    return woke == pdTRUE;
}
#endif

#if NC_BOARD_LCD == NC_LCD_ILI9341
/** @brief The ES3C28P's backlight: a GPIO, high on (Q4), set up low. */
static void backlight_init(void)
{
    const gpio_config_t bl = {
        .pin_bit_mask = 1ull << NC_PIN_LCD_BL,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_config(&bl);
    (void)gpio_set_level(NC_PIN_LCD_BL, 0);
}

void nc_lcd_backlight(unsigned pct)
{
    (void)gpio_set_level(NC_PIN_LCD_BL, pct > 0u ? 1u : 0u);
}
#else
/** @brief The backlight's PWM at 5kHz, 10 bits, off. */
static void backlight_init(void)
{
    const ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = BL_TIMER,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    const ledc_channel_config_t ch = {
        .gpio_num = NC_PIN_LCD_BL,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = BL_CHANNEL,
        .timer_sel = BL_TIMER,
        .duty = 0,
    };
    ledc_timer_config(&t);
    ledc_channel_config(&ch);
}

void nc_lcd_backlight(unsigned pct)
{
    if (pct > 100u) {
        pct = 100u;
    }
    ledc_set_duty(LEDC_LOW_SPEED_MODE, BL_CHANNEL, 1023u * pct / 100u);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BL_CHANNEL);
}
#endif

bool nc_lcd_init(const nc_lcd_cfg_t *cfg)
{
    const size_t strip_bytes = (size_t)NC_LCD_W * NC_LCD_STRIP * 2u;
    esp_lcd_panel_io_color_trans_done_cb_t done = NULL;

    backlight_init();
#if NC_LCD_DRV_WAITS
    s_done = xSemaphoreCreateBinary();
    if (s_done == NULL) {
        ESP_LOGE(TAG, "no memory for the strip's semaphore");
        return false;
    }
    done = strip_done;
#endif
    s_strip = heap_caps_malloc(strip_bytes,
                               MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (s_strip == NULL) {
        ESP_LOGE(TAG, "no memory for the strip");
        return false;
    }
    s_ready = nc_lcd_drv_init(cfg, strip_bytes, done);
    return s_ready;
}

void nc_lcd_size(int *w, int *h)
{
    if (w != NULL) {
        *w = s_w;
    }
    if (h != NULL) {
        *h = s_h;
    }
}

#if defined(NC_LCD_TURNS) && NC_LCD_TURNS
bool nc_lcd_turn(unsigned turn)
{
    static const uint8_t k_madctl[4] = {
        NC_LCD_MADCTL_NONE, NC_LCD_MADCTL_LEFT, NC_LCD_MADCTL_RIGHT,
        NC_LCD_MADCTL_BOTTOM,
    };
    if (!s_ready || turn > 3u) {
        return false;
    }
    const bool land = turn == 1u || turn == 2u;
    if (!nc_lcd_drv_turn(k_madctl[turn], land)) {
        ESP_LOGW(TAG, "the turn %u was refused", turn);
        return false;
    }
    s_w = land ? NC_LCD_H : NC_LCD_W;
    s_h = land ? NC_LCD_W : NC_LCD_H;
    return true;
}
#endif

#if NC_BOARD_LCD == NC_LCD_JD9853
bool nc_lcd_sleep(void)
{
    if (!s_ready) {
        return false;
    }
    s_ready = false;    /* no flush after it */
    return nc_lcd_drv_sleep();
}
#endif

bool nc_lcd_flush_rect(const uint16_t *fb, int x, int y, int w, int h)
{
    if (!s_ready || fb == NULL) {
        return false;
    }
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > s_w) {
        w = s_w - x;
    }
    if (y + h > s_h) {
        h = s_h - y;
    }
    if (w <= 0 || h <= 0) {
        return true;
    }
#if NC_LCD_DRV_WAITS
    /* A strip of the flush before that timed out may still be on the
     * wire: s_strip is not written before its end is taken.  A late end
     * taken here cannot then count as the end of a strip of this flush. */
    if (s_busy) {
        if (xSemaphoreTake(s_done, pdMS_TO_TICKS(NC_LCD_LATE_MS)) != pdTRUE) {
            ESP_LOGW(TAG, "the strip before has not gone: frame skipped");
            return false;
        }
        s_busy = false;
    }
#endif
    /* As many of the rectangle's rows as the bounce buffer holds: it holds
     * NC_LCD_STRIP rows of the portrait width in either turn. */
    const int per = (NC_LCD_W * NC_LCD_STRIP) / w;
    for (int row = y; row < y + h; row += per) {
        const int rows = (y + h - row < per) ? y + h - row : per;
        /* Before the buffer is written: on the ILI9341V the window's
         * commands wait here for the strip before to leave it. */
        if (!nc_lcd_drv_begin(x, row, x + w, row + rows)) {
            ESP_LOGW(TAG, "the window at row %d was refused", row);
            return false;
        }
        uint16_t *dst = s_strip;
        for (int r = 0; r < rows; ++r) {
            const uint16_t *src = fb + (size_t)(row + r) * (size_t)s_w
                                  + (size_t)x;
            for (int i = 0; i < w; ++i) {
                *dst++ = (uint16_t)((src[i] >> 8) | (src[i] << 8));
            }
        }
        if (!nc_lcd_drv_send(x, row, x + w, row + rows, s_strip)) {
            ESP_LOGW(TAG, "a strip at row %d was refused", row);
            return false;
        }
#if NC_LCD_DRV_WAITS
        s_busy = true;
        if (xSemaphoreTake(s_done, pdMS_TO_TICKS(NC_LCD_STRIP_TIMEOUT_MS))
            != pdTRUE) {
            ESP_LOGW(TAG, "a strip at row %d did not go", row);
            return false;   /* s_busy stays: the next flush waits for it */
        }
        s_busy = false;
#endif
    }
    return true;
}

#endif /* NC_BOARD_LCD != NC_LCD_NONE */
