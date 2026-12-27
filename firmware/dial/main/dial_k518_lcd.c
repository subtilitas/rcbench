/**
 * @file
 * @brief The Guition JC3636K518C's frame and boot face on the node core's
 *        ST77916 display (firmware/nodecore, nc_lcd.h, st77916.c).
 *
 * The panel takes the vendor's set-up (the node core's st77916_init.h),
 * handed to the core's ST77916 driver.  The frame is 360 x 360 RGB565 pixels, 259,200
 * bytes in PSRAM; the core sends it as strips of 20 rows through a
 * DMA-capable (direct memory access) bounce buffer of 14,400 bytes in
 * internal RAM.
 *
 * The faces are drawn into the frame by dial_k518_screen.c, which sends it
 * with dial_k518_send(); the boot face (shared/dial, dk518_face.h), the BLE
 * name and the firmware version, is drawn here at the start and by
 * dial_k518_boot().  The M5Stack Dial's 240 x 240 faces and their flush
 * calls are not used on this board.  A boot face that did not go whole is
 * drawn and sent again at the next call.
 *
 * dial_k518_lcd_sleep() ends it before deep sleep: it waits for the face
 * task's frame, puts the display to sleep (nc_lcd_sleep()), after which no
 * frame goes, and holds the backlight's pin low.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "dial.h"
#include "dk518_face.h"

#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nc_lcd.h"
#include "st77916_init.h"

/** @brief The log's tag. */
static const char *TAG = "lcd";
/** @brief The frame, in PSRAM; NULL without a display. */
static gfx_color_t *s_fb;
/** @brief The display took its set-up. */
static bool s_ready;
/** @brief The display's owner: the face task for a frame, the task that
 *         switches the K518 off for the shutdown. */
static SemaphoreHandle_t s_lcd_lock;
/** @brief How long the shutdown waits for a frame on the wire, ms: 18
 *         strips at NC_LCD_STRIP_TIMEOUT_MS each are 900ms. */
#define LCD_OFF_WAIT_MS 2000u
/** @brief The BLE name the boot face shows; "" before the first draw. */
static char s_shown[DK_NAME_MAX + 1u];

void dial_lcd_backlight(unsigned pct)
{
    nc_lcd_backlight(pct);
}

gfx_color_t *dial_k518_frame(void)
{
    return s_ready ? s_fb : NULL;
}

bool dial_k518_send(void)
{
    if (!s_ready) {
        return false;
    }
    xSemaphoreTake(s_lcd_lock, portMAX_DELAY);
    const bool ok = nc_lcd_flush_rect(s_fb, 0, 0, DK518_SIZE, DK518_SIZE);
    xSemaphoreGive(s_lcd_lock);
    return ok;
}

bool dial_k518_boot(bool force)
{
    char name[sizeof s_shown];
    if (!s_ready) {
        return false;
    }
    strncpy(name, dial_ble_name(), sizeof name - 1u);
    name[sizeof name - 1u] = '\0';
    if (!force && strcmp(name, s_shown) == 0) {
        return false;
    }
    s_shown[0] = '\0';
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, DK518_SIZE, DK518_SIZE, 0);
    const dk518_boot_t b = { .name = name,
                             .version = esp_app_get_description()->version };
    if (dk518_boot_draw(&c, &b) && dial_k518_send()) {
        memcpy(s_shown, name, sizeof s_shown);
    }
    return true;
}

bool dial_lcd_init(void)
{
    const nc_lcd_cfg_t cfg = {
        .init_cmds = k_st77916_init,
        .init_n = sizeof k_st77916_init / sizeof k_st77916_init[0],
    };
    s_fb = heap_caps_malloc((size_t)DK518_SIZE * DK518_SIZE
                                * sizeof(gfx_color_t), MALLOC_CAP_SPIRAM);
    s_lcd_lock = xSemaphoreCreateMutex();
    if (s_fb == NULL || s_lcd_lock == NULL) {
        ESP_LOGE(TAG, "no memory for the frame (PSRAM)");
        return false;
    }
    s_ready = nc_lcd_init(&cfg);
    if (!s_ready) {
        return false;
    }
    (void)dial_k518_boot(true);
    return true;
}

void dial_lcd_flush_rect(const uint16_t *fb, int x, int y, int w, int h)
{
    /* The M5Stack Dial's frame: not used on this board. */
    (void)fb;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
}

void dial_lcd_flush(const uint16_t *fb, int y0, int y1)
{
    (void)fb;
    (void)y0;
    (void)y1;
}

void dial_k518_lcd_sleep(void)
{
    /* The face task may be sending a frame: one task at a time drives the
     * display's SPI device. */
    if (s_ready) {
        if (xSemaphoreTake(s_lcd_lock, pdMS_TO_TICKS(LCD_OFF_WAIT_MS))
            == pdTRUE) {
            if (!nc_lcd_sleep()) {
                ESP_LOGW(TAG, "the ST77916 did not take its sleep");
            }
            xSemaphoreGive(s_lcd_lock);
        } else {
            ESP_LOGW(TAG, "a frame held the display %ums: the ST77916 stays "
                          "awake",
                     (unsigned)LCD_OFF_WAIT_MS);
            nc_lcd_backlight(0u);
        }
    }
    /* A digital pad loses its level in deep sleep unless it is held. */
    gpio_set_level(DIAL_PIN_LCD_BL, 0);
    gpio_set_direction(DIAL_PIN_LCD_BL, GPIO_MODE_OUTPUT);
    gpio_hold_en(DIAL_PIN_LCD_BL);
    gpio_deep_sleep_hold_en();
}
