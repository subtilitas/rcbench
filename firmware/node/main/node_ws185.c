/**
 * @file node_ws185.c
 * @brief The Waveshare ESP32-S3-Touch-LCD-1.85's bring-up (node.h): the
 *        power latch, the TCA9554 expander and the resets it drives, the
 *        ST77916 display with its backlight, and the boot face with the
 *        angle role's readout and the power's messages.
 *
 * Start order (nc_board_ws185.h): IO7 high first in app_main()
 * (node_ws185_hold()); then, before the role starts, the expander on the
 * main I2C bus (IO11, IO10): P0 (touch reset), P1 (display reset) and P2
 * (microSD chip select) made outputs, high; P1 low 10ms, high, 120ms
 * wait; P0 low 10ms, high, 50ms wait.  The bus is deleted afterwards: the
 * power role sets up its own on the same pins, and the expander keeps its
 * outputs.  The display takes the ST77916 set-up of the node core
 * (st77916_init.h), a frame of 360 x 360 pixels in PSRAM is cleared and
 * sent, and the backlight goes to 100%.  The faces, from the boot face on,
 * and the touch controller (CST816 on IO1, IO3) are node_rdisp.c's, which
 * draws into the same frame (node_ws185_frame()).
 *
 * The `ws185` task polls every 20ms and draws the boot face again, at
 * most every 100ms, when a line changes: the BLE name, which the face
 * shows once the host knows its address; in the angle role the angle in
 * the large line and the axis, its quality and UNCAL in the version's
 * row (node_ang_view()); a power message of node_ws185_pwr.c over all of
 * it (the switch-off's warning and choice, BATTERY EMPTY, ON USB); and
 * BATTERY LOW in the version's row every other 2s under 3.50V.  The PWR
 * key, the backlight, AUTO OFF and the cutoff are node_ws185_pwr.c's.
 *
 * The round GUI (node_rdisp.c) draws in the power role and while its
 * SETUP is open in the angle role (node_disp_owns_screen()); this face
 * draws otherwise: the angle role's readout, and a power message in
 * either role, which comes first.  One mutex (node_ws185_lcd_take())
 * keeps the two from drawing into the frame or flushing at once.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if CONFIG_RCNODE_BOARD_WS185

#include <string.h>

#include "driver/i2c_master.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "dk518_face.h"
#include "gfx.h"
#include "nc_lcd.h"
#include "nc_power.h"
#include "st77916_init.h"
#include "tca9554.h"
#include "ui_theme.h"

/** @brief The log's tag. */
static const char *TAG = "ws185";

/** @brief The expander's bus clock, Hz. */
#define EXIO_HZ 400000u
/** @brief One expander transaction's timeout, ms. */
#define EXIO_TIMEOUT_MS 20
/** @brief The task's period, ms. */
#define POLL_MS 20u
/** @brief The face is drawn again at most this often, ms. */
#define DRAW_MS 100u
/** @brief BATTERY LOW and the version's row take turns this long, ms. */
#define LOW_BLINK_MS 2000u
/** @brief The version's row: its top, height and font (dk518_boot.c). @{ */
#define ROW2_Y 270  /**< top row */
#define ROW2_H 24   /**< height */
/** @} */
/** @brief The task's stack, bytes. */
#define TASK_STACK 4096u

/** @brief The frame, NC_LCD_SIZE x NC_LCD_SIZE RGB565 in PSRAM; NULL
 *         without PSRAM or without a display. */
static gfx_color_t *s_fb;
/** @brief One task at a time in the frame and on the display's bus:
 *         this file's face and node_rdisp.c's faces. */
static SemaphoreHandle_t s_lcd;
/** @brief What the boot face shows: its three lines that change. */
typedef struct {
    char title[DK518_BOOT_TITLE_MAX + 1u];  /**< the large line */
    char line1[RCNODE_NAME_MAX + 1u];       /**< the name's line */
    char line2[DK518_BOOT_TEXT_MAX + 1u];   /**< the version's row */
} face_t;
/** @brief The face on the display. */
static face_t s_shown;

void node_ws185_hold(void)
{
    nc_power_hold();
}

uint16_t *node_ws185_frame(void)
{
    return s_fb;
}

bool node_ws185_power_msg(void)
{
    ncore_latch_out_t p;
    node_ws185_pwr_view(&p);
    return p.msg != NCORE_LM_NONE;
}

void node_ws185_lcd_take(void)
{
    if (s_lcd != NULL) {
        (void)xSemaphoreTake(s_lcd, portMAX_DELAY);
    }
}

void node_ws185_lcd_give(void)
{
    if (s_lcd != NULL) {
        (void)xSemaphoreGive(s_lcd);
    }
}
/**
 * @brief Send one expander register write.
 * @param dev the expander
 * @param w   the write
 * @return true when the part acknowledged it
 */
static bool exio_send(i2c_master_dev_handle_t dev, const tca9554_wr_t *w)
{
    const uint8_t b[2] = { w->reg, w->val };
    return i2c_master_transmit(dev, b, sizeof b, EXIO_TIMEOUT_MS) == ESP_OK;
}

/**
 * @brief Pulse one expander output low, then wait.
 * @param dev     the expander
 * @param t       its state
 * @param pin     the pin
 * @param low_ms  the pulse, ms
 * @param wait_ms the wait after it, ms
 * @return true when both writes were acknowledged
 */
static bool exio_pulse(i2c_master_dev_handle_t dev, tca9554_t *t,
                       unsigned pin, uint32_t low_ms, uint32_t wait_ms)
{
    tca9554_wr_t w;
    bool ok = tca9554_level(t, pin, false, &w) && exio_send(dev, &w);
    vTaskDelay(pdMS_TO_TICKS(low_ms));
    ok = tca9554_level(t, pin, true, &w) && exio_send(dev, &w) && ok;
    vTaskDelay(pdMS_TO_TICKS(wait_ms));
    return ok;
}

/**
 * @brief The expander's outputs and the two resets, on a bus of its own
 *        that is deleted afterwards.
 * @return true when the expander acknowledged every write
 */
static bool exio_resets(void)
{
    i2c_master_bus_config_t bc;
    memset(&bc, 0, sizeof bc);
    bc.i2c_port = -1;
    bc.sda_io_num = NC_PIN_SDA;
    bc.scl_io_num = NC_PIN_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_new_master_bus(&bc, &bus) != ESP_OK) {
        ESP_LOGE(TAG, "the I2C bus on IO%d/IO%d did not start", NC_PIN_SDA,
                 NC_PIN_SCL);
        return false;
    }
    i2c_device_config_t dc;
    memset(&dc, 0, sizeof dc);
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = NC_EXIO_ADDR;
    dc.scl_speed_hz = EXIO_HZ;
    i2c_master_dev_handle_t dev = NULL;
    bool ok = i2c_master_bus_add_device(bus, &dc, &dev) == ESP_OK;
    if (ok) {
        tca9554_t t;
        tca9554_wr_t w;
        tca9554_init(&t);
        const uint8_t outs = (uint8_t)((1u << NC_EXIO_TP_RST)
                                       | (1u << NC_EXIO_LCD_RST)
                                       | (1u << NC_EXIO_SD_CS));
        ok = tca9554_outputs(&t, outs, &w) && exio_send(dev, &w);
        ok = exio_pulse(dev, &t, NC_EXIO_LCD_RST, 10u, 120u) && ok;
        ok = exio_pulse(dev, &t, NC_EXIO_TP_RST, 10u, 50u) && ok;
        (void)i2c_master_bus_rm_device(dev);
    }
    (void)i2c_del_master_bus(bus);
    if (!ok) {
        ESP_LOGE(TAG, "the TCA9554 at 0x%02X did not answer",
                 (unsigned)NC_EXIO_ADDR);
    }
    return ok;
}

/**
 * @brief Copy a text, cut to fit.
 * @param d the destination
 * @param n its size, 1 or more
 * @param t the text
 */
static void put(char *d, size_t n, const char *t)
{
    const size_t len = strnlen(t, n - 1u);
    memcpy(d, t, len);
    d[len] = '\0';
}

/**
 * @brief The face as now: the role's lines, a power message over them.
 * @param f   receives it
 * @param now the time, ms
 */
static void compose(face_t *f, uint32_t now)
{
    memset(f, 0, sizeof *f);
    ncore_latch_out_t p;
    node_ws185_pwr_view(&p);
    ncore_latch_text_t t;
    node_ang_view_t a;
    const bool ang = node_ang_view(&a);
    const char *title = ang ? a.angle
                        : node_role->role == RCNODE_ROLE_ANGLE ? "ANGLE"
                                                               : "POWER";
    const char *line1 = node_ble_name();
    char ver[DK518_BOOT_TEXT_MAX + 1u];
    ver[0] = 'v';
    put(ver + 1, sizeof ver - 1u, esp_app_get_description()->version);
    const char *line2 = ang ? a.hint : ver;
    if (ncore_latch_text(&p, true, &t)) {
        title = t.title;
        line1 = t.line1;
        line2 = t.line2;
    } else if (p.low && (now / LOW_BLINK_MS) % 2u == 1u) {
        line2 = "BATTERY LOW";
    }
    put(f->title, sizeof f->title, title);
    put(f->line1, sizeof f->line1, line1);
    put(f->line2, sizeof f->line2, line2);
}

/**
 * @brief Draw the boot face with @p f and send it.
 * @param f what it shows
 */
static void boot_face(const face_t *f)
{
    if (s_fb == NULL) {
        return;
    }
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, NC_LCD_SIZE, NC_LCD_SIZE, 0);
    const dk518_boot_t b = {
        .name = f->line1,
        .version = NULL,
        .board = "WAVESHARE 1.85",
        .title = f->title,
    };
    if (!dk518_boot_draw(&c, &b)) {
        return;
    }
    /* The version's row carries the role's or the power's second line. */
    const gfx_rect_t row = { 0, ROW2_Y, NC_LCD_SIZE, ROW2_H };
    gfx_text_in(&c, row, f->line2, &gfx_font_12x24,
                dk518_color((uint8_t)UI_C_TEXT_DIM, 255u), 1,
                GFX_ALIGN_CENTER);
    if (nc_lcd_flush_rect(s_fb, 0, 0, NC_LCD_SIZE, NC_LCD_SIZE)) {
        s_shown = *f;
    }
}

/**
 * @brief The `ws185` task: the boot face's lines.
 * @param arg unused
 */
static void ws185_task(void *arg)
{
    (void)arg;
    uint32_t drawn = 0u;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
        const uint32_t now = (uint32_t)(node_us() / 1000u);
        node_ws185_lcd_take();
        if (node_disp_owns_screen()) {
            memset(&s_shown, 0, sizeof s_shown);  /* node_rdisp.c's faces */
        } else {
            face_t f;
            compose(&f, now);
            if (now - drawn >= DRAW_MS
                && memcmp(&f, &s_shown, sizeof f) != 0) {
                drawn = now;
                boot_face(&f);
            }
        }
        node_ws185_lcd_give();
    }
}

void node_ws185_start(void)
{
    const bool exio = exio_resets();
    const nc_lcd_cfg_t cfg = {
        .init_cmds = k_st77916_init,
        .init_n = sizeof k_st77916_init / sizeof k_st77916_init[0],
    };
    s_lcd = xSemaphoreCreateMutex();
    s_fb = heap_caps_malloc((size_t)NC_LCD_SIZE * NC_LCD_SIZE
                                * sizeof(gfx_color_t), MALLOC_CAP_SPIRAM);
    if (s_fb == NULL) {
        ESP_LOGE(TAG, "no memory for the frame (PSRAM): no display");
    } else if (!exio || !nc_lcd_init(&cfg)) {
        ESP_LOGE(TAG, "the display did not start");
        heap_caps_free(s_fb);
        s_fb = NULL;
    } else {
        face_t f;
        compose(&f, (uint32_t)(node_us() / 1000u));
        boot_face(&f);
        nc_lcd_backlight(100u);
    }
    node_ws185_pwr_start();   /* the cutoff runs even without a display */
    ESP_LOGI(TAG, "%s: expander %s, display %s", NC_BOARD_NAME,
             exio ? "up" : "silent", s_fb != NULL ? "up" : "off");
    if (xTaskCreate(ws185_task, "ws185", TASK_STACK, NULL, 3, NULL)
        != pdPASS) {
        ESP_LOGE(TAG, "no memory for the ws185 task");
    }
}

#endif /* CONFIG_RCNODE_BOARD_WS185 */
