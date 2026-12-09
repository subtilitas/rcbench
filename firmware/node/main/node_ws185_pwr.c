/**
 * @file node_ws185_pwr.c
 * @brief The touch-face boards' power in both roles (node.h): the key,
 *        the backlight's dimming, AUTO OFF, the low-cell cutoff and the
 *        off.  The decisions are shared/ncore's (ncore_latch.h); this file
 *        reads the key, applies the backlight, ends the link and releases
 *        the latch, or on a board without one goes into deep sleep.
 *
 * The Waveshare ESP32-S3-Touch-LCD-1.85: the PWR key (IO6), the latch on
 * IO7, as below.  The Waveshare ESP32-C6-Touch-LCD-1.47 has no latch and
 * no power key (nc_board_c6147.h): its BOOT key (GPIO9, low while pressed)
 * is the latch's key, and its off is deep sleep with no wake source: the
 * RST key starts it again, on the cell and on USB alike, so it never shows
 * ON USB.
 *
 * The `latch` task steps every NCORE_LATCH_STEP_MS (20ms) with the key
 * (IO6, low while pressed), the link, the console's hold, a running
 * update, the cell reading the `node` task hands over once a second
 * (node_ws185_bat()) and an OFF from the panel or the console
 * (node_ws185_off()).  The cutoff: under 3.30V three readings in a row,
 * BATTERY EMPTY for 2s, the link ends, IO7 goes low.  On USB the board
 * runs on after the release (the board's power path): the task finds it
 * still running 500ms later, logs it, shows ON USB: UNPLUG TO SWITCH OFF
 * and blanks after 5s; a key press restarts the node.
 *
 * The touch zones' reads come from `disp` (node_ws185_touch()): a touch
 * counts as activity for dimming and AUTO OFF, the choice OFF / KEEP ON
 * opens on KEEP ON and a side tap moves its focus or, on the 1.85's
 * bench-style screens, a tap on OFF or KEEP ON answers it
 * (node_ws185_pick(), ncore_latch.h).  The
 * LED strip on IO44 gets its all-off frame (node_strip_off(), at most
 * about 80ms) before the latch is released, so a strip on a 5V that stays
 * does not stay lit.
 *
 * The PWR key held 10s unbinds: the `node` task tells the linked panel to
 * forget the node and ends the link (node_unbind()).
 *
 * AUTO OFF (0, 5, 10, 30min, default 10min) and DIM AFTER (0, 10, 30,
 * 60s, default 30s) live in NVS namespace "latch", keys "autooff" and
 * "dim"; the console's `power` and the round SETUP set them.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if NODE_BOARD_TFACE

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_console.h"
#include "esp_sleep.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "devota.h"
#include "nc_console.h"
#include "nc_lcd.h"
#include "nc_nvs.h"
#include "nc_power.h"
#include "ncore_latch.h"

/** @brief The log's tag. */
static const char *TAG = "power";

/** @brief The task's stack, bytes. */
#define TASK_STACK 3072u
/** @brief A cell reading waits in s_bat with this bit: a new one. */
#define BAT_NEW 0x10000u

/** @brief NVS records. @{ */
static const ncore_rec_t k_rec_off = { "latch", "autooff", NCORE_REC_U8,
                                       0u };  /**< AUTO OFF, min */
static const ncore_rec_t k_rec_dim = { "latch", "dim", NCORE_REC_U8, 0u };
                                              /**< DIM AFTER, s */
/** @} */

static atomic_uint s_bat = NCORE_BAT_ERR; /**< the last reading, BAT_NEW */
static atomic_bool s_off;                 /**< an OFF waits */
static atomic_bool s_touch;               /**< a touch since the last step */
static atomic_int  s_turns;               /**< detents since the last step */
static atomic_uint s_pick;                /**< NCORE_PICK_* tapped */
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards below */
static ncore_latch_cfg_t s_cfg;           /**< the values */
static ncore_latch_out_t s_out;           /**< the last step's output */
static uint8_t s_auto_off = NCORE_AUTO_OFF_MIN_DEFAULT; /**< min */
static uint8_t s_dim = NCORE_DIM_S_DEFAULT;             /**< s */

void node_ws185_bat(uint16_t mv)
{
    atomic_store(&s_bat, (unsigned)mv | BAT_NEW);
}

void node_ws185_touch(bool down, int32_t turns)
{
    if (down) {
        atomic_store(&s_touch, true);
    }
    if (turns != 0) {
        atomic_fetch_add(&s_turns, (int)turns);
    }
}

void node_ws185_pick(bool off)
{
    atomic_store(&s_pick, off ? NCORE_PICK_OFF : NCORE_PICK_KEEP);
}

void node_ws185_off(void)
{
    atomic_store(&s_off, true);
}

void node_ws185_pwr_view(ncore_latch_out_t *o)
{
    taskENTER_CRITICAL(&s_mux);
    *o = s_out;
    taskEXIT_CRITICAL(&s_mux);
}

bool node_board_power_msg(void)
{
    ncore_latch_out_t p;
    node_ws185_pwr_view(&p);
    return p.msg != NCORE_LM_NONE;
}

/**
 * @brief Log why the latch goes.
 * @param c NCORE_LC_*
 */
static void log_off(ncore_lcause_t c)
{
    ESP_LOGW(TAG, "off: %s; %s",
             c == NCORE_LC_CUTOFF ? "the cell under 3.30V three readings"
                                    " in a row"
             : c == NCORE_LC_AUTO ? "AUTO OFF ran out"
             : c == NCORE_LC_KEY ? "the key's choice"
                                 : "OFF from the panel or the console",
             NC_BOARD_LATCH ? "the latch released, on the cell the board"
                              " goes dark"
                            : "deep sleep, the RST key starts the node");
}

#if !NC_BOARD_LATCH
/** @brief Time for the disconnect to reach the central before the sleep,
 *         ms. */
#define SLEEP_STOP_MS 200u

/**
 * @brief The off of a board without a latch: the backlight dark, the link
 *        ended, the role's sensor and the board's parts at their lowest
 *        current, deep sleep with no
 *        wake source.  Does not return.
 */
static void sleep_off(void)
{
    nc_lcd_backlight(0u);
    node_ble_stop();
    vTaskDelay(pdMS_TO_TICKS(SLEEP_STOP_MS));
    node_role->sleep();
#if CONFIG_RCNODE_BOARD_C6147
    node_board_sleep();
#endif
    esp_deep_sleep_start();
}
#endif

/**
 * @brief The `latch` task.
 * @param arg unused
 */
static void latch_task(void *arg)
{
    (void)arg;
    ncore_latch_t l;
    ncore_latch_init(&l, (uint32_t)(node_us() / 1000u));
    uint8_t lit = 255u;
    ncore_lmsg_t was = NCORE_LM_NONE;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(NCORE_LATCH_STEP_MS));
        const unsigned bat = atomic_exchange(&s_bat, NCORE_BAT_ERR);
        const ncore_latch_in_t in = {
            .now_ms = (uint32_t)(node_us() / 1000u),
            .key = gpio_get_level(NC_PIN_PWR_KEY) == 0,
            .turns = (int32_t)atomic_exchange(&s_turns, 0),
            .touch = atomic_exchange(&s_touch, false),
            .link = node_ble_linked(),
            .stay = node_staying(),
            .update = devota_active(),
            .bat_new = (bat & BAT_NEW) != 0u,
            .bat_mv = (uint16_t)(bat & 0xFFFFu),
            .off = atomic_exchange(&s_off, false),
            .pick = (uint8_t)atomic_exchange(&s_pick, NCORE_PICK_NONE),
        };
        ncore_latch_out_t out;
        taskENTER_CRITICAL(&s_mux);
        const ncore_latch_cfg_t cfg = s_cfg;
        taskEXIT_CRITICAL(&s_mux);
        ncore_latch_step(&l, &cfg, &in, &out);
        if (out.end_link) {
            node_ble_stop();
        }
        if (out.unbind) {
            ESP_LOGI(TAG, "PWR held 10s: unbind");
            node_unbind();
        }
        if (out.release) {
            log_off(ncore_latch_cause(&l));
            node_strip_off();   /* the all-off frame, sent and waited for */
#if NC_BOARD_LATCH
            nc_power_release();
#else
            sleep_off();        /* does not return */
#endif
        }
        if (out.msg == NCORE_LM_ON_USB && was != NCORE_LM_ON_USB) {
            ESP_LOGW(TAG, "still running 500ms after the release: on USB,"
                     " which keeps the board on; unplug to switch off, a"
                     " PWR press restarts");
        }
        if (out.restart) {
            ESP_LOGI(TAG, "PWR pressed after the off: restart");
            esp_restart();
        }
        if (out.backlight != lit) {
            lit = out.backlight;
            nc_lcd_backlight(lit);
        }
        was = out.msg;
        taskENTER_CRITICAL(&s_mux);
        s_out = out;
        taskEXIT_CRITICAL(&s_mux);
    }
}

/** @brief Build the values from the settings in force. */
static void apply(void)
{
    ncore_latch_cfg_t c;
    ncore_latch_cfg(&c, s_auto_off, s_dim, true);
    taskENTER_CRITICAL(&s_mux);
    s_cfg = c;
    taskEXIT_CRITICAL(&s_mux);
}

void node_ws185_pwr_start(void)
{
    const gpio_config_t key = {
        .pin_bit_mask = 1ull << NC_PIN_PWR_KEY,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    (void)gpio_config(&key);
    uint8_t v = 0u;
    if (ncore_load(&nc_nvs, &k_rec_off, &v, sizeof v) && ncore_auto_off_ok(v)) {
        s_auto_off = v;
    }
    if (ncore_load(&nc_nvs, &k_rec_dim, &v, sizeof v) && ncore_dim_ok(v)) {
        s_dim = v;
    }
    apply();
    ESP_LOGI(TAG, "AUTO OFF %umin, DIM AFTER %us (0: never); cutoff 3.30V"
             " x3", (unsigned)s_auto_off, (unsigned)s_dim);
    if (xTaskCreate(latch_task, "latch", TASK_STACK, NULL, 5, NULL)
        != pdPASS) {
        ESP_LOGE(TAG, "no memory for the latch task: no cutoff, no PWR key");
    }
}

/**
 * @brief Keep one setting.
 * @param r   the record
 * @param v   the value
 * @param dst the value in force
 * @return 0 when kept
 */
static int keep(const ncore_rec_t *r, uint8_t v, uint8_t *dst)
{
    *dst = v;
    apply();
    const bool ok = ncore_save(&nc_nvs, r, &v, sizeof v);
    printf("%s %u%s\n", r->key, (unsigned)v, ok ? "" : " (not kept: NVS"
           " refused)");
    return ok ? 0 : 1;
}

void node_ws185_pwr_get(uint8_t *auto_off, uint8_t *dim)
{
    taskENTER_CRITICAL(&s_mux);
    *auto_off = s_auto_off;
    *dim = s_dim;
    taskEXIT_CRITICAL(&s_mux);
}

bool node_ws185_pwr_set(uint8_t auto_off, uint8_t dim)
{
    if (!ncore_auto_off_ok(auto_off) || !ncore_dim_ok(dim)) {
        return false;
    }
    taskENTER_CRITICAL(&s_mux);
    const bool same = auto_off == s_auto_off && dim == s_dim;
    s_auto_off = auto_off;
    s_dim = dim;
    taskEXIT_CRITICAL(&s_mux);
    if (same) {
        return true;
    }
    apply();
    const bool a = ncore_save(&nc_nvs, &k_rec_off, &auto_off, sizeof auto_off);
    const bool d = ncore_save(&nc_nvs, &k_rec_dim, &dim, sizeof dim);
    ESP_LOGI(TAG, "AUTO OFF %umin, DIM AFTER %us%s", (unsigned)auto_off,
             (unsigned)dim, a && d ? "" : " (not kept: NVS refused)");
    return a && d;
}

/**
 * @brief The console's `power`: power autooff 0|5|10|30, power dim
 *        0|10|30|60.
 * @param argc words
 * @param argv the words
 * @return 0 on success
 */
static int cmd_power(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "autooff") == 0) {
        const int v = atoi(argv[2]);
        if (v >= 0 && v <= 255 && ncore_auto_off_ok((uint8_t)v)) {
            return keep(&k_rec_off, (uint8_t)v, &s_auto_off);
        }
    } else if (argc == 3 && strcmp(argv[1], "dim") == 0) {
        const int v = atoi(argv[2]);
        if (v >= 0 && v <= 255 && ncore_dim_ok((uint8_t)v)) {
            return keep(&k_rec_dim, (uint8_t)v, &s_dim);
        }
    } else if (argc == 1) {
        ncore_latch_out_t o;
        node_ws185_pwr_view(&o);
        printf("AUTO OFF %umin, DIM AFTER %us, backlight %u%%, cell %s\n",
               (unsigned)s_auto_off, (unsigned)s_dim, (unsigned)o.backlight,
               o.low ? "LOW" : "ok");
        return 0;
    }
    printf("power | power autooff 0|5|10|30 | power dim 0|10|30|60\n");
    return 1;
}

void node_ws185_console_register(void)
{
    static const esp_console_cmd_t cmd = {
        .command = "power",
        .help = "AUTO OFF in min, DIM AFTER in s: power autooff 10, power dim 30",
        .func = cmd_power,
    };
    nc_console_add(&cmd, 1u);
}

#endif /* NODE_BOARD_TFACE */
